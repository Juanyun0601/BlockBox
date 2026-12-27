/**
 * @file   MainWindowDrop.cpp
 * @brief  万能拖：主窗口的拖放识别、一次汇总确认与分发
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 拖进来的东西先由 UniversalDrop 识别成 Item，然后：
 *   · 所有类型合并成「一张清单」只确认一次，不再按类型连着弹好几个框
 *   · 拖到哪张实例卡片上就装进哪台；记住过的实例可以跳过确认（按住 Ctrl 例外）
 *   · 装之前先看一眼：模组和实例的加载器 / 版本对不对、会不会覆盖同名文件
 *   · 装完给一条带「撤销」的提示：删掉新文件、把被覆盖的旧文件放回去
 *   · 服务器列表（servers.dat）、配置包（config/）、崩溃日志、图片也认得
 */
#include "mainwindow.h"

#include "components/AppInputDialog.h"
#include "components/AppMessageBox.h"
#include "components/FileDropOverlay.h"
#include "components/InstanceSelectDialog.h"
#include "components/NotificationManager.h"
#include "components/UniversalDropDialog.h"
#include "pages/AddAccountPage.h"
#include "pages/InstanceSelectPage.h"
#include "pages/ModpackImportPage.h"
#include "pages/PluginPage.h"
#include "platform.h"
#include "utils/DownloadTaskManager.h"
#include "utils/Safety.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"
#include "utils/Saves/DataPackManager.h"
#include "utils/ServersDatIO.h"
#include "utils/SettingsManager.h"
#include "utils/UpdateChecker.h"
#include "utils/drop/DropInspect.h"
#include "utils/drop/DropUndo.h"
#include "utils/drop/UniversalDrop.h"
#include "utils/links/LinkRouter.h"
#include "utils/net/Download.h"
#include "utils/net/NetJob.h"
#include "utils/net/NetworkAccess.h"
#include "utils/plugin/PluginManager.h"
#include "utils/plugin/PluginSafetyGuard.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeData>
#include <QProcess>
#include <QSet>
#include <QUrl>

namespace {

/** 界面编辑模式的内部拖拽：绝不能走文件拖放的识别/覆盖层 */
bool isUiEditDrag(const QMimeData *mime)
{
    return mime && mime->hasFormat(QString::fromLatin1(UiDragDrop::mimeType()));
}

/** 「上次装进哪个实例」和「以后不再询问」两个设置键 */
const char *kDropLastInstance = "universalDrop/lastInstance";
const char *kDropSkipConfirm = "universalDrop/skipConfirm";

/** 实例显示名 */
QString instanceNameOf(const QString &instancePath)
{
    const QString name = QFileInfo(instancePath).fileName();
    return name.isEmpty() ? QCoreApplication::translate("MainWindow", "实例") : name;
}

/** 递归复制目录（目标已存在时覆盖同名文件） */
bool copyDirectory(const QString &srcPath, const QString &dstPath, QString *error = nullptr)
{
    QDir srcDir(srcPath);
    if (!srcDir.exists()) {
        if (error)
            *error = QCoreApplication::translate("MainWindow", "源目录不存在");
        return false;
    }

    if (!QDir().mkpath(dstPath)) {
        if (error)
            *error = QCoreApplication::translate("MainWindow", "无法创建目录");
        return false;
    }

    const QFileInfoList entries =
        srcDir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        const QString dst = dstPath + QLatin1Char('/') + entry.fileName();
        if (entry.isDir()) {
            if (!copyDirectory(entry.absoluteFilePath(), dst, error))
                return false;
        } else {
            if (QFile::exists(dst) && !QFile::remove(dst)) {
                if (error)
                    *error = QCoreApplication::translate("MainWindow", "无法覆盖 %1").arg(entry.fileName());
                return false;
            }
            if (!QFile::copy(entry.absoluteFilePath(), dst)) {
                if (error)
                    *error = QCoreApplication::translate("MainWindow", "无法复制 %1").arg(entry.fileName());
                return false;
            }
        }
    }
    return true;
}

/** 同步解压 zip（Windows 用系统自带的 Expand-Archive，其它平台用 unzip） */
bool extractZipArchive(const QString &zipPath, const QString &destDir, QString *error)
{
    if (!QDir().mkpath(destDir)) {
        if (error)
            *error = QCoreApplication::translate("MainWindow", "无法创建解压目录");
        return false;
    }

    auto runProcess = [](const QString &program, const QStringList &arguments) {
        QProcess process;
        process.setProgram(program);
        process.setArguments(arguments);
        process.start();
        if (!process.waitForStarted(10000))
            return false;
        if (!process.waitForFinished(180000)) {
            process.kill();
            return false;
        }
        return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    };

#ifdef Q_OS_WIN
    const QString command =
        QStringLiteral("Expand-Archive -LiteralPath '%1' -DestinationPath '%2' -Force")
            .arg(Safety::psQuote(zipPath), Safety::psQuote(destDir));
    if (runProcess(QStringLiteral("powershell"),
                   {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), command}))
        return true;
#else
    if (runProcess(QStringLiteral("unzip"),
                   {QStringLiteral("-o"), zipPath, QStringLiteral("-d"), destDir}))
        return true;
#endif

    // 系统解压组件不可用时再试 7z
    if (runProcess(QStringLiteral("7z"),
                   {QStringLiteral("x"), QStringLiteral("-y"),
                    QStringLiteral("-o") + destDir, zipPath}))
        return true;

    if (error)
        *error = QCoreApplication::translate("MainWindow", "解压失败：系统没有可用的解压组件");
    return false;
}

/** 存档压缩包解压后，真正带 level.dat 的那一层（兼容包里套一层文件夹） */
QString findWorldRoot(const QString &extractedDir)
{
    if (QFile::exists(extractedDir + QStringLiteral("/level.dat")))
        return extractedDir;

    QDir dir(extractedDir);
    const QFileInfoList children =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    QString found;
    for (const QFileInfo &child : children) {
        if (QFile::exists(child.absoluteFilePath() + QStringLiteral("/level.dat"))) {
            if (!found.isEmpty())
                return extractedDir; // 多个候选：不要乱猜
            found = child.absoluteFilePath();
        }
    }
    return found.isEmpty() ? QString() : found;
}

/** 下载直链到本地文件（走 MultiMC net 层，带镜像回退） */
void downloadUrlToFile(QObject *context, const QString &url, const QString &destPath,
                       const std::function<void(bool, const QString &)> &onDone,
                       const std::function<void(qint64, qint64)> &onProgress)
{
    auto download = Net::Download::makeFile(QUrl(url), destPath);
    auto job = NetJob::Ptr(new NetJob(QFileInfo(destPath).fileName(),
                                      Net::networkAccessManager()));
    job->addNetAction(download);

    if (onProgress) {
        QObject::connect(download.get(), &NetAction::netActionProgress, context,
                         [onProgress](int, qint64 received, qint64 total) {
                             onProgress(received, total);
                         });
    }

    QObject::connect(job.get(), &Task::finished, context, [job, onDone]() {
        if (onDone)
            onDone(job->wasSuccessful(), job->failReason());
    }, Qt::SingleShotConnection);

    job->start();
}

/** 拖入项按「要做什么」分好组 */
struct DropGroups
{
    QList<UniversalDrop::Item> javaContent;
    QList<UniversalDrop::Item> versions;
    QList<UniversalDrop::Item> plugins;
    QList<UniversalDrop::Item> modpacks;
    QList<UniversalDrop::Item> loaderInstallers;
    QList<UniversalDrop::Item> gameFolders;
    QList<UniversalDrop::Item> quickLaunches;
    QList<UniversalDrop::Item> authLinks;
    QList<UniversalDrop::Item> contentLinks;
    QList<UniversalDrop::Item> directLinks;
    QList<UniversalDrop::Item> projections;
    QList<UniversalDrop::Item> serverLists;
    QList<UniversalDrop::Item> configBundles;
    QList<UniversalDrop::Item> crashLogs;
    QList<UniversalDrop::Item> images;
    QList<UniversalDrop::Item> bedrockPacks;
    QList<UniversalDrop::Item> updates;
    QStringList unknownNames;
};

DropGroups groupDroppedItems(const QList<UniversalDrop::Item> &items)
{
    DropGroups groups;
    for (const UniversalDrop::Item &item : items) {
        switch (item.kind) {
        case UniversalDrop::Kind::JavaMod:
        case UniversalDrop::Kind::ResourcePack:
        case UniversalDrop::Kind::ShaderPack:
        case UniversalDrop::Kind::World:
        case UniversalDrop::Kind::DataPack:
            groups.javaContent.append(item);
            break;
        case UniversalDrop::Kind::Version:          groups.versions.append(item); break;
        case UniversalDrop::Kind::Plugin:           groups.plugins.append(item); break;
        case UniversalDrop::Kind::Modpack:          groups.modpacks.append(item); break;
        case UniversalDrop::Kind::LoaderInstaller:  groups.loaderInstallers.append(item); break;
        case UniversalDrop::Kind::GameFolder:       groups.gameFolders.append(item); break;
        case UniversalDrop::Kind::QuickLaunch:      groups.quickLaunches.append(item); break;
        case UniversalDrop::Kind::AuthServerLink:   groups.authLinks.append(item); break;
        case UniversalDrop::Kind::ContentLink:      groups.contentLinks.append(item); break;
        case UniversalDrop::Kind::DirectLink:       groups.directLinks.append(item); break;
        case UniversalDrop::Kind::Projection:       groups.projections.append(item); break;
        case UniversalDrop::Kind::ServerList:       groups.serverLists.append(item); break;
        case UniversalDrop::Kind::ConfigBundle:     groups.configBundles.append(item); break;
        case UniversalDrop::Kind::CrashLog:         groups.crashLogs.append(item); break;
        case UniversalDrop::Kind::Image:            groups.images.append(item); break;
        case UniversalDrop::Kind::BedrockResource:  groups.bedrockPacks.append(item); break;
        case UniversalDrop::Kind::UpdatePackage:    groups.updates.append(item); break;
        case UniversalDrop::Kind::Unknown:
            groups.unknownNames.append(item.displayName);
            break;
        }
    }
    return groups;
}

/** 单个拖入项的处理标题 */
QString dropTitleFor(UniversalDrop::Kind kind, int count)
{
    switch (kind) {
    case UniversalDrop::Kind::UpdatePackage:   return QCoreApplication::translate("MainWindow", "安装方块盒子更新");
    case UniversalDrop::Kind::Plugin:          return QCoreApplication::translate("MainWindow", "添加方块盒子插件");
    case UniversalDrop::Kind::Modpack:         return QCoreApplication::translate("MainWindow", "安装整合包");
    case UniversalDrop::Kind::LoaderInstaller: return QCoreApplication::translate("MainWindow", "这是加载器安装器");
    case UniversalDrop::Kind::GameFolder:      return QCoreApplication::translate("MainWindow", "添加游戏目录");
    case UniversalDrop::Kind::QuickLaunch:     return QCoreApplication::translate("MainWindow", "打开快捷启动");
    case UniversalDrop::Kind::AuthServerLink:  return QCoreApplication::translate("MainWindow", "第三方账户登录");
    case UniversalDrop::Kind::ContentLink:     return QCoreApplication::translate("MainWindow", "打开链接");
    case UniversalDrop::Kind::DirectLink:      return QCoreApplication::translate("MainWindow", "下载并安装");
    case UniversalDrop::Kind::Projection:      return QCoreApplication::translate("MainWindow", "打开投影");
    case UniversalDrop::Kind::Version:         return QCoreApplication::translate("MainWindow", "安装新版本");
    case UniversalDrop::Kind::BedrockResource: return QCoreApplication::translate("MainWindow", "安装基岩版资源");
    case UniversalDrop::Kind::ServerList:      return QCoreApplication::translate("MainWindow", "导入服务器列表");
    case UniversalDrop::Kind::ConfigBundle:    return QCoreApplication::translate("MainWindow", "安装配置包");
    case UniversalDrop::Kind::CrashLog:        return QCoreApplication::translate("MainWindow", "分析崩溃日志");
    case UniversalDrop::Kind::Image:           return QCoreApplication::translate("MainWindow", "打开图片");
    default:
        return count > 1 ? QCoreApplication::translate("MainWindow", "安装 %1 个资源").arg(count) : QCoreApplication::translate("MainWindow", "安装到当前实例");
    }
}

/** 主按钮文字 */
QString dropPrimaryTextFor(UniversalDrop::Kind kind, int count)
{
    switch (kind) {
    case UniversalDrop::Kind::Plugin:
    case UniversalDrop::Kind::GameFolder:      return QCoreApplication::translate("MainWindow", "添加");
    case UniversalDrop::Kind::Modpack:         return QCoreApplication::translate("MainWindow", "打开导入页");
    case UniversalDrop::Kind::QuickLaunch:     return QCoreApplication::translate("MainWindow", "启动");
    case UniversalDrop::Kind::AuthServerLink:  return QCoreApplication::translate("MainWindow", "去登录");
    case UniversalDrop::Kind::ContentLink:     return QCoreApplication::translate("MainWindow", "打开");
    case UniversalDrop::Kind::Projection:      return QCoreApplication::translate("MainWindow", "打开");
    case UniversalDrop::Kind::CrashLog:        return QCoreApplication::translate("MainWindow", "查看分析");
    case UniversalDrop::Kind::Image:           return QCoreApplication::translate("MainWindow", "打开");
    case UniversalDrop::Kind::LoaderInstaller: return QCoreApplication::translate("MainWindow", "查看说明");
    case UniversalDrop::Kind::DirectLink:      return QCoreApplication::translate("MainWindow", "下载");
    default:
        return count > 1 ? QCoreApplication::translate("MainWindow", "全部处理") : QCoreApplication::translate("MainWindow", "安装");
    }
}

/** 把 srcRoot 下的文件逐个铺进 dstRoot（覆盖前备份、成功后记账） */
int copyTreeWithUndo(const QString &srcRoot, const QString &dstRoot, DropUndo::Session *undo,
                     QStringList &failures, const QString &label)
{
    int copied = 0;
    QDirIterator it(srcRoot, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    const QDir srcDir(srcRoot);

    while (it.hasNext()) {
        const QString source = it.next();
        const QFileInfo info(source);
        if (!info.isFile())
            continue;

        const QString relative = srcDir.relativeFilePath(source);
        const QString dest = dstRoot + QLatin1Char('/') + relative;
        if (relative.isEmpty() || relative.startsWith(QStringLiteral(".."))
            || !Safety::isPathInside(dstRoot, dest)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：文件名不合法（%2）").arg(label, relative));
            continue;
        }
        if (!QDir().mkpath(QFileInfo(dest).absolutePath())) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：无法创建目录 %2").arg(label, relative));
            continue;
        }

        if (QFile::exists(dest)) {
            QString backupError;
            if (undo && !DropUndo::backupExisting(*undo, dest, &backupError)) {
                failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(label, backupError));
                continue;
            }
        }

        if (QFile::copy(source, dest)) {
            if (undo)
                DropUndo::noteCreated(*undo, dest);
            ++copied;
        } else {
            if (undo)
                DropUndo::restoreOne(*undo, dest);
            failures.append(QCoreApplication::translate("MainWindow", "%1：%2 复制失败").arg(label, relative));
        }
    }
    return copied;
}

} // namespace

// ============================================================================
// 预览：拖进窗口时先识别，能处理的才显示覆盖层
// ============================================================================

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()) {
        QMainWindow::dragEnterEvent(event);
        return;
    }

    // 编辑模式下不激活文件拖放；界面编辑自己的拖拽也绝不能被识别成拖文件
    if (UiLayoutStore::instance()->isEditMode() || isUiEditDrag(event->mimeData())) {
        m_pendingDropItems.clear();
        m_dropTargetInstance.clear();
        if (m_dropOverlay && m_dropOverlay->isActive())
            m_dropOverlay->deactivate();
        event->ignore();
        return;
    }

    const QList<UniversalDrop::Item> items = UniversalDrop::classifyMime(event->mimeData());
    if (items.isEmpty()) {
        m_pendingDropItems.clear();
        m_dropTargetInstance.clear();
        if (m_dropOverlay && m_dropOverlay->isActive())
            m_dropOverlay->deactivate();
        event->ignore();
        return;
    }

    // 识别不出来的类型也接住：松手后至少会告诉用户支持哪些文件，
    // 而不是拖进来毫无反应
    m_pendingDropItems = items;
    m_dropTargetInstance = dropInstanceUnderCursor(mapToGlobal(event->position().toPoint()));
    event->acceptProposedAction();

    if (!m_dropOverlay) {
        m_dropOverlay = new FileDropOverlay(this);
        m_dropOverlay->setGeometry(rect());
    }
    m_dropOverlay->setGeometry(rect());
    m_dropOverlay->activate(items.size());
    m_dropOverlay->updatePreview(universalDropOverlayText(items));
}

void MainWindow::dragMoveEvent(QDragMoveEvent *event)
{
    if (UiLayoutStore::instance()->isEditMode()
        || (event->mimeData() && isUiEditDrag(event->mimeData()))) {
        m_pendingDropItems.clear();
        m_dropTargetInstance.clear();
        if (m_dropOverlay && m_dropOverlay->isActive())
            m_dropOverlay->deactivate();
        event->ignore();
        return;
    }

    const QString previousTarget = m_dropTargetInstance;
    if (event->mimeData())
        m_dropTargetInstance = dropInstanceUnderCursor(mapToGlobal(event->position().toPoint()));

    if (!m_pendingDropItems.isEmpty() && m_dropOverlay && m_dropOverlay->isActive()) {
        // 在实例卡片之间移动时，覆盖层文案跟着说「会装进哪一台」
        if (previousTarget != m_dropTargetInstance && !m_pendingDropItems.isEmpty())
            m_dropOverlay->updatePreview(universalDropOverlayText(m_pendingDropItems));
        event->acceptProposedAction();
        return;
    }

    if (event->mimeData()) {
        const QList<UniversalDrop::Item> items = UniversalDrop::classifyMime(event->mimeData());
        if (!items.isEmpty()) {
            m_pendingDropItems = items;
            event->acceptProposedAction();
            if (!m_dropOverlay) {
                m_dropOverlay = new FileDropOverlay(this);
                m_dropOverlay->setGeometry(rect());
            }
            m_dropOverlay->setGeometry(rect());
            if (!m_dropOverlay->isActive())
                m_dropOverlay->activate(items.size());
            m_dropOverlay->updatePreview(universalDropOverlayText(items));
            return;
        }
    }

    m_pendingDropItems.clear();
    m_dropTargetInstance.clear();
    if (m_dropOverlay && m_dropOverlay->isActive())
        m_dropOverlay->deactivate();
    event->ignore();
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    if (m_dropOverlay && m_dropOverlay->isActive())
        m_dropOverlay->deactivate();
    m_pendingDropItems.clear();
    m_dropTargetInstance.clear();
    QMainWindow::dragLeaveEvent(event);
}

void MainWindow::dropEvent(QDropEvent *event)
{
    if (UiLayoutStore::instance()->isEditMode()
        || (event->mimeData() && isUiEditDrag(event->mimeData()))) {
        if (m_dropOverlay && m_dropOverlay->isActive())
            m_dropOverlay->deactivate();
        m_pendingDropItems.clear();
        m_dropTargetInstance.clear();
        event->ignore();
        return;
    }

    if (m_dropOverlay && m_dropOverlay->isActive())
        m_dropOverlay->deactivate();
    m_pendingDropItems.clear();

    if (!event->mimeData()) {
        event->ignore();
        return;
    }

    // 直接按 mime 重新识别：dragMove 期间的列表可能已经过期
    const QList<UniversalDrop::Item> items = UniversalDrop::classifyMime(event->mimeData());
    if (items.isEmpty()) {
        event->ignore();
        return;
    }

    // 落点决定装进哪台实例；Ctrl 强制走确认框（不被「记住选择」跳过）
    m_dropTargetInstance = dropInstanceUnderCursor(mapToGlobal(event->position().toPoint()));
    m_dropForceDialog = event->modifiers().testFlag(Qt::ControlModifier);

    event->acceptProposedAction();
    executeUniversalDropItems(items, QString());

    m_dropTargetInstance.clear();
    m_dropForceDialog = false;
}

QString MainWindow::universalDropOverlayText(const QList<UniversalDrop::Item> &items) const
{
    if (items.isEmpty())
        return QCoreApplication::translate("MainWindow", "释放以导入文件");

    QStringList kinds;
    int instanceCount = 0;
    for (const UniversalDrop::Item &item : items) {
        if (item.kind == UniversalDrop::Kind::Unknown)
            continue;
        const QString name = UniversalDrop::kindName(item.kind);
        if (!kinds.contains(name))
            kinds.append(name);
        if (UniversalDrop::needsInstance(item.kind))
            ++instanceCount;
    }

    if (kinds.isEmpty())
        return QCoreApplication::translate("MainWindow", "松开后查看支持哪些文件类型");

    const QString hovered = m_dropTargetInstance.isEmpty()
                                ? QString()
                                : instanceNameOf(m_dropTargetInstance);
    if (!hovered.isEmpty() && instanceCount > 0) {
        return QCoreApplication::translate("MainWindow", "松开以装进实例「%1」：%2")
            .arg(hovered, kinds.join(QStringLiteral("、")));
    }
    if (instanceCount > 0 && !m_currentInstancePath.isEmpty()) {
        return QCoreApplication::translate("MainWindow", "松开以安装到当前实例（%1）：%2")
            .arg(QFileInfo(m_currentInstancePath).fileName(),
                 kinds.join(QStringLiteral("、")));
    }
    return QCoreApplication::translate("MainWindow", "松开以导入：%1").arg(kinds.join(QStringLiteral("、")));
}

QString MainWindow::dropInstanceUnderCursor(const QPoint &globalPos) const
{
    if (!m_instanceSelectPage || !m_instanceSelectPage->isVisible())
        return QString();
    return m_instanceSelectPage->instancePathAtGlobalPos(globalPos);
}

// ============================================================================
// 设置：记住目标实例
// ============================================================================

void MainWindow::rememberDropTarget(const QString &instancePath, bool skipConfirm)
{
    if (instancePath.isEmpty())
        return;
    SettingsManager *settings = SettingsManager::instance();
    settings->setProperty(QString::fromLatin1(kDropLastInstance), instancePath);
    settings->setProperty(QString::fromLatin1(kDropSkipConfirm), skipConfirm);
}

QString MainWindow::rememberedDropTarget() const
{
    const QString path = SettingsManager::instance()
                             ->getProperty(QString::fromLatin1(kDropLastInstance))
                             .toString();
    if (path.isEmpty() || !QDir(path).exists())
        return QString();
    return path;
}

// ============================================================================
// 分发：所有类型合并成一张清单，确认一次
// ============================================================================

void MainWindow::executeUniversalDropItems(const QList<UniversalDrop::Item> &items,
                                           const QString &text)
{
    Q_UNUSED(text);
    if (items.isEmpty())
        return;

    const DropGroups groups = groupDroppedItems(items);

    // 全是不认识的文件：直接说清楚支持什么，不弹确认框
    if (groups.unknownNames.size() == items.size()) {
        AppMessageBox::information(
            this, QCoreApplication::translate("MainWindow", "暂不支持这种文件"),
            QCoreApplication::translate("MainWindow", "没有识别出可执行的导入动作：\n%1\n\n"
               "支持模组、资源包、光影包、存档、数据包、整合包、方块盒子插件、"
               "游戏版本文件、基岩版资源、投影、服务器列表（servers.dat）、配置包、"
               "崩溃日志和图片，以及资源页 / 认证服务器链接。")
                .arg(groups.unknownNames.join(QStringLiteral("\n"))));
        return;
    }

    const bool needsInstance = !groups.javaContent.isEmpty()
                               || !groups.serverLists.isEmpty()
                               || !groups.configBundles.isEmpty();

    // ── 目标实例：拖到的卡片 > 记住的实例 > 当前实例 ──────────────────
    QString target = m_dropTargetInstance;
    if (!target.isEmpty() && !QDir(target).exists())
        target.clear();
    if (target.isEmpty())
        target = rememberedDropTarget();
    if (target.isEmpty())
        target = m_currentInstancePath;

    if (needsInstance && (target.isEmpty() || !QDir(target).exists())) {
        target = InstanceSelectDialog::selectInstance(this);
        if (target.isEmpty())
            return;
    }

    const QString targetName = target.isEmpty() ? QCoreApplication::translate("MainWindow", "当前实例") : instanceNameOf(target);

    // ── 预检：每一行会发生什么，有没有要提醒的 ─────────────────────────
    QList<UniversalDropDialog::Row> rows;
    QStringList warnings;
    bool hasConflict = false;

    const auto addRow = [&rows](const UniversalDrop::Item &item, const QString &detail,
                                int severity = 0) {
        rows.append({item.displayName, detail, severity});
    };

    // Java 资源：模组查加载器 / 版本，文件查会不会覆盖
    bool hasMod = false;
    QStringList droppedModIds;
    for (const UniversalDrop::Item &item : groups.javaContent) {
        const QString folder = UniversalDrop::targetFolder(item.kind);
        int severity = 0;
        QStringList itemWarnings;

        if (item.kind == UniversalDrop::Kind::JavaMod) {
            hasMod = true;
            const DropInspect::ModMeta meta = DropInspect::readModMeta(item.location);
            if (meta.ok) {
                const QString mismatch = DropInspect::loaderMismatch(meta, instanceLoaderOf(target));
                if (!mismatch.isEmpty())
                    itemWarnings.append(mismatch);

                const QString mcVersion = instanceVersionOf(target);
                if (!meta.mcRange.isEmpty() && !mcVersion.isEmpty()
                    && !DropInspect::versionRangeAllows(meta.mcRange, mcVersion)) {
                    itemWarnings.append(
                        QCoreApplication::translate("MainWindow", "它声明适用于 %1，当前实例是 %2，装进去可能启动不了")
                            .arg(meta.mcRange, mcVersion));
                }

                if (!meta.modId.isEmpty()) {
                    if (droppedModIds.contains(meta.modId)) {
                        itemWarnings.append(
                            QCoreApplication::translate("MainWindow", "同一个模组（%1）拖了多个版本，建议只留最新的一个")
                                .arg(meta.modId));
                    } else {
                        droppedModIds.append(meta.modId);
                    }
                }
            }
        }

        QString detail;
        if (item.kind == UniversalDrop::Kind::World) {
            detail = QCoreApplication::translate("MainWindow", "世界存档 → saves/ · 实例 %1").arg(targetName);
            const QString destDir = dropResourceDir(target, folder) + QLatin1Char('/')
                                    + Safety::safeFileName(
                                          QFileInfo(item.location).isDir()
                                              ? QFileInfo(item.location).fileName()
                                              : QFileInfo(item.location).completeBaseName(),
                                          QStringLiteral("world"));
            if (QDir(destDir).exists()) {
                detail += QCoreApplication::translate("MainWindow", " · 将覆盖同名存档");
                hasConflict = true;
                severity = 1;
            }
        } else if (item.kind == UniversalDrop::Kind::DataPack) {
            detail = QCoreApplication::translate("MainWindow", "数据包 → 选定存档的 datapacks/（安装时选择存档）");
        } else {
            detail = QCoreApplication::translate("MainWindow", "%1 → %2/ · 实例 %3")
                         .arg(UniversalDrop::kindName(item.kind), folder, targetName);
            const QString dest = dropResourceDir(target, folder) + QLatin1Char('/')
                                 + QFileInfo(item.location).fileName();
            if (QFile::exists(dest)) {
                detail += QCoreApplication::translate("MainWindow", " · 将覆盖同名文件");
                hasConflict = true;
                severity = 1;
            }
        }

        if (!itemWarnings.isEmpty()) {
            severity = 1;
            for (const QString &warning : itemWarnings)
                warnings.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, warning));
            detail += QStringLiteral(" ⚠");
        }

        addRow(item, detail, severity);
    }

    if (hasMod && instanceLoaderOf(target).isEmpty()) {
        warnings.append(QCoreApplication::translate("MainWindow", "实例「%1」没有检测到模组加载器（Forge / Fabric / NeoForge），"
                           "模组可能要装好加载器才会生效")
                            .arg(targetName));
    }

    for (const UniversalDrop::Item &item : groups.serverLists) {
        const QList<ServersDatIO::Entry> entries = ServersDatIO::read(item.location);
        addRow(item,
               QCoreApplication::translate("MainWindow", "服务器列表 → 实例「%1」的多人游戏列表（%2 台服务器）")
                   .arg(targetName)
                   .arg(entries.size()),
               entries.isEmpty() ? 1 : 0);
        if (entries.isEmpty())
            warnings.append(QCoreApplication::translate("MainWindow", "%1：没有读出服务器，可能不是 servers.dat").arg(item.displayName));
    }

    for (const UniversalDrop::Item &item : groups.configBundles) {
        const QStringList entries = DropInspect::configEntries(item.location);
        addRow(item,
               QCoreApplication::translate("MainWindow", "配置包 → 实例「%1」的 config/（%2 个文件，同名会被替换）")
                   .arg(targetName)
                   .arg(entries.size()),
               entries.isEmpty() ? 1 : 0);
        if (entries.isEmpty())
            warnings.append(QCoreApplication::translate("MainWindow", "%1：压缩包里没找到 config/ 目录").arg(item.displayName));
    }

    for (const UniversalDrop::Item &item : groups.versions)
        addRow(item, QCoreApplication::translate("MainWindow", "游戏版本 → 游戏目录 versions/ 下的新实例"), 0);

    for (const UniversalDrop::Item &item : groups.gameFolders)
        addRow(item, QCoreApplication::translate("MainWindow", "游戏目录 → 注册成实例文件夹，里面的版本可以直接启动"), 0);

    for (const UniversalDrop::Item &item : groups.bedrockPacks)
        addRow(item, QCoreApplication::translate("MainWindow", "基岩版资源 → 当前基岩版实例"), 0);

    for (const UniversalDrop::Item &item : groups.plugins)
        addRow(item, QCoreApplication::translate("MainWindow", "插件 → 插件列表（导入前会检查权限和脚本）"), 0);

    for (const UniversalDrop::Item &item : groups.modpacks) {
        addRow(item, QCoreApplication::translate("MainWindow", "整合包 → 打开导入页，核对名称和版本后再安装"), 0);
        if (groups.modpacks.size() > 1)
            warnings.append(QCoreApplication::translate("MainWindow", "一次只处理一个整合包，其余请装完后再拖一次"));
    }

    for (const UniversalDrop::Item &item : groups.quickLaunches)
        addRow(item, QCoreApplication::translate("MainWindow", "快捷启动 → %1").arg(item.note.isEmpty()
                                                 ? QCoreApplication::translate("MainWindow", "按记录启动实例 / 存档 / 服务器")
                                                 : item.note),
               0);

    for (const UniversalDrop::Item &item : groups.authLinks)
        addRow(item, QCoreApplication::translate("MainWindow", "认证服务器 → 打开第三方登录并填好地址（%1）").arg(item.location), 0);

    for (const UniversalDrop::Item &item : groups.contentLinks)
        addRow(item, QCoreApplication::translate("MainWindow", "网页链接 → 在方块盒子里打开（识别不了就交给浏览器）"), 0);

    for (const UniversalDrop::Item &item : groups.directLinks)
        addRow(item, QCoreApplication::translate("MainWindow", "下载链接 → 先下载，识别出类型后再接着安装"), 0);

    for (const UniversalDrop::Item &item : groups.projections)
        addRow(item, QCoreApplication::translate("MainWindow", "投影 → 投影编辑器（3D 预览、分层查看）"), 0);

    for (const UniversalDrop::Item &item : groups.crashLogs)
        addRow(item, QCoreApplication::translate("MainWindow", "崩溃日志 → 离线分析原因并给出处理建议"), 0);

    for (const UniversalDrop::Item &item : groups.images)
        addRow(item, QCoreApplication::translate("MainWindow", "图片 → 用系统看图器打开"), 0);

    for (const UniversalDrop::Item &item : groups.loaderInstallers) {
        addRow(item, QCoreApplication::translate("MainWindow", "不能当作模组放进 mods/：要到「资源 > 安装新实例」里装加载器"), 1);
    }

    for (const QString &name : groups.unknownNames)
        rows.append({name, QCoreApplication::translate("MainWindow", "没有识别出可以执行的动作"), 1});

    // ── 要不要问：拖到卡片上 / 记住过选择，且没有任何提醒时直接装 ─────
    const bool onlyJava = !groups.javaContent.isEmpty()
                          && groups.javaContent.size() == items.size();
    const bool droppedOnCard = !m_dropTargetInstance.isEmpty()
                               && QDir(m_dropTargetInstance).exists();
    const bool skipRemembered =
        SettingsManager::instance()->getProperty(QString::fromLatin1(kDropSkipConfirm)).toBool()
        && !target.isEmpty() && target == rememberedDropTarget();

    const bool canSkipDialog = onlyJava && !target.isEmpty() && !m_dropForceDialog
                               && (droppedOnCard || skipRemembered)
                               && warnings.isEmpty() && !hasConflict;

    if (!canSkipDialog) {
        UniversalDropDialog::Request request;
        if (onlyJava) {
            request.title = groups.javaContent.size() == 1
                                ? QCoreApplication::translate("MainWindow", "安装到当前实例")
                                : QCoreApplication::translate("MainWindow", "安装 %1 个资源到当前实例").arg(groups.javaContent.size());
        } else if (items.size() > 1) {
            request.title = QCoreApplication::translate("MainWindow", "处理 %1 个拖入项").arg(items.size());
        } else {
            request.title = dropTitleFor(items.first().kind, items.size());
        }

        // 一句「会一起处理什么」
        QStringList parts;
        if (!groups.javaContent.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个资源").arg(groups.javaContent.size()));
        if (!groups.serverLists.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 份服务器列表").arg(groups.serverLists.size()));
        if (!groups.configBundles.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个配置包").arg(groups.configBundles.size()));
        if (!groups.versions.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个游戏版本").arg(groups.versions.size()));
        if (!groups.plugins.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个插件").arg(groups.plugins.size()));
        if (!groups.modpacks.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个整合包").arg(groups.modpacks.size()));
        if (!groups.crashLogs.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 份崩溃日志").arg(groups.crashLogs.size()));
        if (!groups.contentLinks.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个链接").arg(groups.contentLinks.size()));
        if (!groups.directLinks.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个下载链接").arg(groups.directLinks.size()));
        if (!groups.images.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 张图片").arg(groups.images.size()));
        if (!groups.quickLaunches.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个快捷启动").arg(groups.quickLaunches.size()));
        if (!groups.projections.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 份投影").arg(groups.projections.size()));
        if (!groups.bedrockPacks.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个基岩版资源").arg(groups.bedrockPacks.size()));
        if (!groups.gameFolders.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个游戏目录").arg(groups.gameFolders.size()));
        if (!groups.authLinks.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个认证服务器").arg(groups.authLinks.size()));
        if (!groups.updates.isEmpty())
            parts.append(QCoreApplication::translate("MainWindow", "%1 个更新包").arg(groups.updates.size()));

        if (parts.isEmpty())
            request.summary = QCoreApplication::translate("MainWindow", "下面这些内容会按各自的方式处理。");
        else if (onlyJava)
            request.summary = QCoreApplication::translate("MainWindow", "文件会放进实例对应的文件夹；同名文件会被替换。");
        else
            request.summary = QCoreApplication::translate("MainWindow", "会一起处理：%1。").arg(parts.join(QStringLiteral("、")));

        request.primaryText = dropPrimaryTextFor(items.first().kind, items.size());
        request.rows = rows;
        if (needsInstance && !target.isEmpty()) {
            request.instancePath = target;
            request.allowChooseInstance = true;
        }
        if (!warnings.isEmpty()) {
            QStringList shown = warnings.mid(0, 4);
            if (warnings.size() > 4)
                shown.append(QCoreApplication::translate("MainWindow", "…另有 %1 条提醒").arg(warnings.size() - 4));
            request.warning = shown.join(QStringLiteral("\n"));
        }
        if (onlyJava) {
            request.checkboxText =
                QCoreApplication::translate("MainWindow", "以后拖入同类文件就直接装进这个实例，不再询问（按住 Ctrl 拖入可重新选择）");
            request.checkboxChecked = skipRemembered;
            request.hint = QCoreApplication::translate("MainWindow", "提示：把文件直接拖到实例卡片上松开，就会装进那一台。");
        }

        bool remember = false;
        if (!UniversalDropDialog::confirm(this, request, &target, &remember))
            return;
        if (needsInstance && !target.isEmpty())
            rememberDropTarget(target, remember);
    }

    // ── 执行 ────────────────────────────────────────────────────────────
    auto undo = std::make_shared<DropUndo::Session>(DropUndo::start(target));
    int installed = 0;
    QStringList failures;
    QStringList notes;

    if (!groups.javaContent.isEmpty())
        applyDroppedJavaContent(groups.javaContent, target, undo.get(), installed, failures);

    if (!groups.serverLists.isEmpty())
        applyDroppedServerLists(groups.serverLists, target, undo.get(), installed, failures, notes);

    if (!groups.configBundles.isEmpty())
        applyDroppedConfigBundles(groups.configBundles, target, undo.get(), installed, failures);

    if (!groups.versions.isEmpty())
        applyDroppedVersions(groups.versions, undo.get(), installed, failures);

    if (!groups.gameFolders.isEmpty()) {
        QStringList folders;
        for (const UniversalDrop::Item &item : groups.gameFolders)
            folders.append(item.location);
        addDroppedGameFolders(folders);
        installed += folders.size();
    }

    if (!groups.bedrockPacks.isEmpty()) {
        QStringList files;
        for (const UniversalDrop::Item &item : groups.bedrockPacks)
            files.append(item.location);
        installDroppedBedrockPacks(files);
        installed += files.size();
    }

    if (!groups.plugins.isEmpty()) {
        QStringList files;
        for (const UniversalDrop::Item &item : groups.plugins)
            files.append(item.location);
        importPluginsWithTrust(files);
        installed += files.size();
    }

    if (!groups.modpacks.isEmpty()) {
        showModpackImportPage();
        if (m_modpackImportPage)
            m_modpackImportPage->loadModpackFile(groups.modpacks.first().location);
        if (groups.modpacks.size() > 1)
            notes.append(QCoreApplication::translate("MainWindow", "其余 %1 个整合包请装完后再拖一次").arg(groups.modpacks.size() - 1));
    }

    if (!groups.quickLaunches.isEmpty()) {
        handleExternalQuickLaunchFile(groups.quickLaunches.first().location);
        if (groups.quickLaunches.size() > 1)
            notes.append(QCoreApplication::translate("MainWindow", "一次只启动一个快捷启动，其余 %1 个请稍后再拖")
                             .arg(groups.quickLaunches.size() - 1));
    }

    if (!groups.authLinks.isEmpty())
        openAddAccountPageWithAuthServer(groups.authLinks.first().location);

    if (!groups.contentLinks.isEmpty()) {
        LinkRouter::instance()->open(QUrl(groups.contentLinks.first().location), this);
        if (groups.contentLinks.size() > 1)
            notes.append(QCoreApplication::translate("MainWindow", "一次只打开一个链接，其余 %1 个请稍后再拖")
                             .arg(groups.contentLinks.size() - 1));
    }

    if (!groups.directLinks.isEmpty()) {
        downloadDropLink(groups.directLinks.first());
        notes.append(QCoreApplication::translate("MainWindow", "已开始下载 %1").arg(groups.directLinks.first().displayName));
        if (groups.directLinks.size() > 1)
            notes.append(QCoreApplication::translate("MainWindow", "一次只下载一个链接，其余请稍后再拖"));
    }

    if (!groups.projections.isEmpty()) {
        openProjectionEditorWithFile(groups.projections.first().location);
        if (groups.projections.size() > 1)
            notes.append(QCoreApplication::translate("MainWindow", "一次只打开一份投影，其余 %1 份请稍后再拖")
                             .arg(groups.projections.size() - 1));
    }

    for (const UniversalDrop::Item &item : groups.crashLogs)
        showDroppedCrashLog(item);

    if (!groups.images.isEmpty())
        openDroppedImage(groups.images.first());

    if (!groups.loaderInstallers.isEmpty()) {
        QStringList names;
        for (const UniversalDrop::Item &item : groups.loaderInstallers)
            names.append(item.displayName);
        AppMessageBox::information(
            this, QCoreApplication::translate("MainWindow", "这是加载器安装器"),
            QCoreApplication::translate("MainWindow", "检测到加载器安装器：\n%1\n\n"
               "它不能当作模组放进 mods/。请到「资源 > 安装新实例」选好游戏版本后，"
               "在加载器列表里安装对应的 Forge / Fabric / NeoForge / OptiFine。")
                .arg(names.join(QStringLiteral("\n"))));
    }

    // 更新包最后：安装过程可能要求重启
    if (!groups.updates.isEmpty()) {
        UpdateChecker::instance()->installExternalPackage(this, groups.updates.first().location);
        installed += 1;
    }

    if (undo->isEmpty())
        DropUndo::discard(*undo);

    // ── 结果 ────────────────────────────────────────────────────────────
    QString doneText;
    if (canSkipDialog && installed > 0) {
        doneText = QCoreApplication::translate("MainWindow", "已把 %1 个资源装进实例「%2」（想换实例可以按住 Ctrl 再拖一次）")
                       .arg(installed)
                       .arg(targetName);
    } else if (installed > 0) {
        doneText = items.size() == 1
                       ? QCoreApplication::translate("MainWindow", "已处理「%1」").arg(items.first().displayName)
                       : QCoreApplication::translate("MainWindow", "已处理 %1 个拖入项").arg(installed);
    }
    if (!notes.isEmpty())
        doneText += (doneText.isEmpty() ? QString() : QStringLiteral("；"))
                    + notes.join(QStringLiteral("；"));

    if (!failures.isEmpty()) {
        QStringList failureLines = failures.mid(0, 8);
        if (failures.size() > 8)
            failureLines.append(QCoreApplication::translate("MainWindow", "…还有 %1 项失败").arg(failures.size() - 8));

        if (installed == 0 && doneText.isEmpty()) {
            AppMessageBox::warning(this, QCoreApplication::translate("MainWindow", "处理失败"), failureLines.join(QStringLiteral("\n")));
        } else {
            const QString text = QCoreApplication::translate("MainWindow", "%1\n%2 项失败：\n%3")
                                     .arg(doneText.isEmpty() ? QCoreApplication::translate("MainWindow", "部分内容没有处理成功") : doneText)
                                     .arg(failures.size())
                                     .arg(failureLines.join(QStringLiteral("\n")));
            if (!undo->isEmpty()) {
                NotificationManager::showAction(
                    this, NotificationCard::Info, text, QCoreApplication::translate("MainWindow", "撤销"),
                    [this, undo]() { undoDroppedInstall(*undo); }, 15000);
            } else {
                NotificationManager::showInfo(this, text, 12000);
            }
        }
    } else if (!doneText.isEmpty()) {
        if (!undo->isEmpty()) {
            NotificationManager::showAction(
                this, NotificationCard::Success, doneText, QCoreApplication::translate("MainWindow", "撤销"),
                [this, undo]() { undoDroppedInstall(*undo); }, 15000);
        } else {
            NotificationManager::showSuccess(this, doneText, 7000);
        }
    }
}

// ============================================================================
// Java 资源 → 指定实例
// ============================================================================

QString MainWindow::dropGameRootForInstance(const QString &instancePath) const
{
    if (!instancePath.isEmpty()) {
        QDir parent(instancePath);
        if (parent.cdUp() && parent.dirName().compare(QStringLiteral("versions"),
                                                     Qt::CaseInsensitive) == 0) {
            parent.cdUp();
            return parent.absolutePath();
        }
        if (QDir(instancePath + QStringLiteral("/versions")).exists())
            return instancePath;
    }
    return Platform::getMinecraftDirectory();
}

QString MainWindow::dropResourceDir(const QString &instancePath, const QString &subDir) const
{
    if (instancePath.isEmpty() || subDir.isEmpty())
        return QString();

    const QString isolated = instancePath + QLatin1Char('/') + subDir;
    if (QDir(isolated).exists())
        return isolated;

    QDir parentDir(instancePath);
    if (parentDir.cdUp()) {
        const QString shared = parentDir.absoluteFilePath(subDir);
        if (QDir(shared).exists())
            return shared;
    }
    return isolated;
}

void MainWindow::applyDroppedJavaContent(const QList<UniversalDrop::Item> &items,
                                         const QString &targetInstance, DropUndo::Session *undo,
                                         int &installed, QStringList &failures)
{
    if (items.isEmpty())
        return;

    if (m_bedrockEdition) {
        failures.append(QCoreApplication::translate("MainWindow", "当前处于基岩版模式，Java 版的模组 / 资源包 / 存档不能直接装"));
        return;
    }

    if (targetInstance.isEmpty()) {
        failures.append(QCoreApplication::translate("MainWindow", "没有选择目标实例"));
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);

    for (const UniversalDrop::Item &item : items) {
        if (item.kind == UniversalDrop::Kind::DataPack) {
            QApplication::restoreOverrideCursor();
            const bool ok = installDroppedDataPack(item, targetInstance);
            QApplication::setOverrideCursor(Qt::WaitCursor);
            if (ok)
                ++installed;
            else
                failures.append(item.displayName);
            continue;
        }

        const QString subDir = UniversalDrop::targetFolder(item.kind);
        const QString targetDir = dropResourceDir(targetInstance, subDir);
        if (!QDir().mkpath(targetDir)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：无法创建目录").arg(item.displayName));
            continue;
        }

        const QFileInfo sourceInfo(item.location);

        if (item.kind == UniversalDrop::Kind::World) {
            // 存档：目录直接复制；压缩包先解压再复制
            QApplication::restoreOverrideCursor();
            QString error;
            QString worldRoot = item.location;
            QString worldName = sourceInfo.completeBaseName();
            QString tempDir;

            if (sourceInfo.isDir()) {
                worldName = sourceInfo.fileName();
            } else if (sourceInfo.suffix().compare(QStringLiteral("zip"), Qt::CaseInsensitive) == 0) {
                tempDir = Platform::getDataDirectory() + QStringLiteral("/drop_cache/world_")
                          + QString::number(QDateTime::currentMSecsSinceEpoch());
                if (!extractZipArchive(item.location, tempDir, &error)) {
                    failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, error));
                    QDir(tempDir).removeRecursively();
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    continue;
                }
                worldRoot = findWorldRoot(tempDir);
                if (worldRoot.isEmpty()) {
                    failures.append(QCoreApplication::translate("MainWindow", "%1：压缩包里没有找到 level.dat，可能不是存档")
                                        .arg(item.displayName));
                    QDir(tempDir).removeRecursively();
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    continue;
                }
                // 压缩包里套了一层世界文件夹时，优先用那一层的名字
                const QFileInfo worldRootInfo(worldRoot);
                if (QDir::cleanPath(worldRootInfo.absoluteFilePath())
                    != QDir::cleanPath(QDir(tempDir).absolutePath())) {
                    worldName = worldRootInfo.fileName();
                }
            } else {
                failures.append(QCoreApplication::translate("MainWindow", "%1：不是存档目录或压缩包").arg(item.displayName));
                QApplication::setOverrideCursor(Qt::WaitCursor);
                continue;
            }

            const QString destDir = targetDir + QLatin1Char('/')
                                    + Safety::safeFileName(worldName, QStringLiteral("world"));
            if (!Safety::isPathInside(targetDir, destDir)
                || QDir::cleanPath(destDir) == QDir::cleanPath(targetDir)) {
                failures.append(QCoreApplication::translate("MainWindow", "%1：存档名称非法").arg(item.displayName));
                if (!tempDir.isEmpty())
                    QDir(tempDir).removeRecursively();
                QApplication::setOverrideCursor(Qt::WaitCursor);
                continue;
            }

            // 统一确认框里已经提示过「会覆盖同名存档」，这里先整份备份，撤销时能还原
            if (QDir(destDir).exists()) {
                QString backupError;
                if (undo && !DropUndo::backupExisting(*undo, destDir, &backupError)) {
                    failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, backupError));
                    if (!tempDir.isEmpty())
                        QDir(tempDir).removeRecursively();
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    continue;
                }
            }

            if (copyDirectory(worldRoot, destDir, &error)) {
                ++installed;
                if (undo)
                    DropUndo::noteCreated(*undo, destDir);
            } else {
                if (undo)
                    DropUndo::restoreOne(*undo, destDir);
                failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, error));
            }

            if (!tempDir.isEmpty())
                QDir(tempDir).removeRecursively();
            QApplication::setOverrideCursor(Qt::WaitCursor);
            continue;
        }

        // 模组 / 资源包 / 光影包：单文件复制，同名先备份再替换
        const QString destPath = targetDir + QLatin1Char('/') + sourceInfo.fileName();
        if (!Safety::isPathInside(targetDir, destPath)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：文件名非法").arg(item.displayName));
            continue;
        }
        if (QFileInfo(destPath).absoluteFilePath() == sourceInfo.absoluteFilePath()) {
            ++installed; // 拖的是实例里已有的文件，视为已就位
            continue;
        }

        if (QFile::exists(destPath)) {
            QString backupError;
            if (undo && !DropUndo::backupExisting(*undo, destPath, &backupError)) {
                failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, backupError));
                continue;
            }
        }

        if (QFile::copy(item.location, destPath)) {
            ++installed;
            if (undo)
                DropUndo::noteCreated(*undo, destPath);
        } else {
            if (undo)
                DropUndo::restoreOne(*undo, destPath);
            failures.append(QCoreApplication::translate("MainWindow", "%1：复制失败").arg(item.displayName));
        }
    }

    QApplication::restoreOverrideCursor();
}

bool MainWindow::installDroppedDataPack(const UniversalDrop::Item &item,
                                        const QString &instancePath)
{
    // 数据包按存档生效：先让用户选装到哪个存档，也可以只放进实例的数据包库
    QStringList worlds;
    const QString savesDir = dropResourceDir(instancePath, QStringLiteral("saves"));
    QDir saves(savesDir);
    if (saves.exists()) {
        const QFileInfoList children =
            saves.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo &child : children) {
            if (QFile::exists(child.absoluteFilePath() + QStringLiteral("/level.dat")))
                worlds.append(child.fileName());
        }
    }

    const QString libraryChoice = QCoreApplication::translate("MainWindow", "只放入实例数据包库（进存档后自己启用）");
    QString choice;
    if (worlds.isEmpty()) {
        choice = libraryChoice;
    } else {
        QStringList options = worlds;
        options.append(libraryChoice);
        bool ok = false;
        choice = AppInputDialog::getItem(
            this, QCoreApplication::translate("MainWindow", "安装数据包"),
            QCoreApplication::translate("MainWindow", "数据包要装进某个存档才会生效，选择目标存档："),
            options, 0, false, &ok);
        if (!ok)
            return false;
    }

    if (choice == libraryChoice) {
        const QString libraryDir = instancePath + QStringLiteral("/datapacks");
        if (!QDir().mkpath(libraryDir))
            return false;
        const QString dest = libraryDir + QLatin1Char('/') + QFileInfo(item.location).fileName();
        if (!Safety::isPathInside(libraryDir, dest))
            return false;
        if (QFile::exists(dest) && !QFile::remove(dest))
            return false;
        const bool ok = QFile::copy(item.location, dest);
        if (ok) {
            NotificationManager::showInfo(
                this, QCoreApplication::translate("MainWindow", "已放入实例数据包库；进入存档后在「数据包管理」里启用即可。"), 7000);
        }
        return ok;
    }

    QString destName;
    QString error;
    if (!DataPackManager::importPack(savesDir + QLatin1Char('/') + choice,
                                     item.location, &destName, &error)) {
        AppMessageBox::warning(this, QCoreApplication::translate("MainWindow", "数据包安装失败"), error);
        return false;
    }
    NotificationManager::showSuccess(
        this, QCoreApplication::translate("MainWindow", "已把数据包装进存档「%1」，进游戏即可生效。").arg(choice), 7000);
    return true;
}

// ============================================================================
// 服务器列表 / 配置包
// ============================================================================

void MainWindow::applyDroppedServerLists(const QList<UniversalDrop::Item> &items,
                                         const QString &instancePath, DropUndo::Session *undo,
                                         int &installed, QStringList &failures, QStringList &notes)
{
    if (items.isEmpty() || instancePath.isEmpty())
        return;

    const QStringList candidates = ServersDatIO::candidatePaths(instancePath);
    if (candidates.isEmpty()) {
        failures.append(QCoreApplication::translate("MainWindow", "找不到这台实例的 servers.dat 位置"));
        return;
    }

    // 游戏实际在用的那个文件优先；都没有就用版本目录里的
    QString targetPath = ServersDatIO::existingPath(candidates);
    if (targetPath.isEmpty())
        targetPath = candidates.first();

    const bool existedBefore = QFile::exists(targetPath);
    QSet<QString> known;
    const QList<ServersDatIO::Entry> existing = ServersDatIO::read(targetPath);
    for (const ServersDatIO::Entry &entry : existing)
        known.insert(ServersDatIO::addressKey(entry.host, entry.port));

    bool backedUp = false;
    int added = 0;

    for (const UniversalDrop::Item &item : items) {
        const QList<ServersDatIO::Entry> servers = ServersDatIO::read(item.location);
        if (servers.isEmpty()) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：没有读出服务器").arg(item.displayName));
            continue;
        }

        if (!backedUp && existedBefore) {
            QString backupError;
            if (undo && !DropUndo::backupExisting(*undo, targetPath, &backupError)) {
                failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, backupError));
                continue;
            }
            backedUp = true;
        }

        bool ok = true;
        for (const ServersDatIO::Entry &server : servers) {
            if (!ServersDatIO::upsert(targetPath, server)) {
                failures.append(QCoreApplication::translate("MainWindow", "%1：写入 %2 失败").arg(item.displayName, server.name));
                ok = false;
                continue;
            }
            const QString key = ServersDatIO::addressKey(server.host, server.port);
            if (!known.contains(key)) {
                known.insert(key);
                ++added;
            }
        }

        if (ok) {
            ++installed;
            if (!existedBefore && undo)
                DropUndo::noteCreated(*undo, targetPath);
        }
    }

    if (added > 0)
        notes.append(QCoreApplication::translate("MainWindow", "已加入 %1 台服务器，进游戏「多人游戏」里就能看到").arg(added));
}

void MainWindow::applyDroppedConfigBundles(const QList<UniversalDrop::Item> &items,
                                           const QString &instancePath, DropUndo::Session *undo,
                                           int &installed, QStringList &failures)
{
    if (items.isEmpty() || instancePath.isEmpty())
        return;

    for (const UniversalDrop::Item &item : items) {
        const QString tempDir = Platform::getDataDirectory() + QStringLiteral("/drop_cache/config_")
                                + QString::number(QDateTime::currentMSecsSinceEpoch());
        QString error;

        QApplication::setOverrideCursor(Qt::WaitCursor);
        const bool extracted = extractZipArchive(item.location, tempDir, &error);
        QApplication::restoreOverrideCursor();
        if (!extracted) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：%2").arg(item.displayName, error));
            QDir(tempDir).removeRecursively();
            continue;
        }

        int copied = 0;
        for (const QString &sub : {QStringLiteral("config"), QStringLiteral("defaultconfigs")}) {
            const QString srcRoot = tempDir + QLatin1Char('/') + sub;
            if (!QDir(srcRoot).exists())
                continue;
            copied += copyTreeWithUndo(srcRoot, instancePath + QLatin1Char('/') + sub, undo,
                                       failures, item.displayName);
        }
        QDir(tempDir).removeRecursively();

        if (copied > 0)
            ++installed;
        else
            failures.append(QCoreApplication::translate("MainWindow", "%1：压缩包里没有找到可用的配置").arg(item.displayName));
    }
}

// ============================================================================
// 版本文件 / 游戏目录
// ============================================================================

void MainWindow::applyDroppedVersions(const QList<UniversalDrop::Item> &items,
                                      DropUndo::Session *undo, int &installed,
                                      QStringList &failures)
{
    if (items.isEmpty())
        return;

    const QString gameRoot = dropGameRootForInstance(m_currentInstancePath);
    const QString versionsDir = gameRoot + QStringLiteral("/versions");
    if (!QDir().mkpath(versionsDir)) {
        failures.append(QCoreApplication::translate("MainWindow", "无法创建版本目录：%1").arg(QDir::toNativeSeparators(versionsDir)));
        return;
    }

    struct PendingVersion
    {
        QString jsonPath;
        QString jarPath;
        QString sourceDir;
        QString versionId;
    };
    QList<PendingVersion> pending;

    for (const UniversalDrop::Item &item : items) {
        PendingVersion entry;
        const QFileInfo info(item.location);
        if (info.isDir()) {
            entry.sourceDir = item.location;
            const QString ownJson =
                info.absoluteFilePath() + QLatin1Char('/') + info.fileName() + QStringLiteral(".json");
            if (QFile::exists(ownJson)) {
                entry.jsonPath = ownJson;
            } else {
                const QFileInfoList jsons = QDir(item.location).entryInfoList(
                    {QStringLiteral("*.json")}, QDir::Files | QDir::NoDotAndDotDot);
                for (const QFileInfo &json : jsons) {
                    if (json.fileName().compare(QStringLiteral("manifest.json"),
                                                Qt::CaseInsensitive) != 0) {
                        entry.jsonPath = json.absoluteFilePath();
                        break;
                    }
                }
            }
        } else if (info.suffix().compare(QStringLiteral("json"), Qt::CaseInsensitive) == 0) {
            entry.jsonPath = item.location;
            if (!item.companions.isEmpty())
                entry.jarPath = item.companions.first();
        }

        if (entry.jsonPath.isEmpty()) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：没有找到版本 JSON").arg(item.displayName));
            continue;
        }

        QString id;
        QFile jsonFile(entry.jsonPath);
        if (jsonFile.open(QIODevice::ReadOnly)) {
            const QJsonObject obj = QJsonDocument::fromJson(jsonFile.readAll()).object();
            id = obj.value(QStringLiteral("id")).toString().trimmed();
            jsonFile.close();
        }
        if (id.isEmpty())
            id = QFileInfo(entry.jsonPath).completeBaseName();

        entry.versionId = Safety::safeFileName(id, QStringLiteral("新版本"));

        // 同名版本已存在时留一份新的，别把用户原来的实例覆盖掉
        QString uniqueName = entry.versionId;
        int suffix = 2;
        while (QDir(versionsDir + QLatin1Char('/') + uniqueName).exists()) {
            uniqueName = QStringLiteral("%1 (%2)").arg(entry.versionId).arg(suffix++);
            if (suffix > 999)
                break;
        }
        entry.versionId = uniqueName;
        pending.append(entry);
    }

    if (pending.isEmpty()) {
        if (failures.isEmpty())
            failures.append(QCoreApplication::translate("MainWindow", "没有从拖入的内容里找到可用的版本 JSON"));
        return;
    }

    QString lastInstalled;
    QApplication::setOverrideCursor(Qt::WaitCursor);

    for (const PendingVersion &entry : pending) {
        const QString versionDir = versionsDir + QLatin1Char('/') + entry.versionId;
        if (!QDir().mkpath(versionDir)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：无法创建版本目录").arg(entry.versionId));
            continue;
        }

        // 写入版本 JSON，并把 id 改成目录名，避免版本列表和 JSON 对不上
        QFile sourceJson(entry.jsonPath);
        if (!sourceJson.open(QIODevice::ReadOnly)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：无法读取版本 JSON").arg(entry.versionId));
            continue;
        }
        QJsonObject obj = QJsonDocument::fromJson(sourceJson.readAll()).object();
        sourceJson.close();
        obj[QStringLiteral("id")] = entry.versionId;

        QFile destJson(versionDir + QLatin1Char('/') + entry.versionId + QStringLiteral(".json"));
        if (!destJson.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            failures.append(QCoreApplication::translate("MainWindow", "%1：无法写入版本 JSON").arg(entry.versionId));
            continue;
        }
        destJson.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
        destJson.close();

        // 客户端 jar：优先用拖进来时配对的，其次找版本目录里的同名 jar
        QString jarPath = entry.jarPath;
        if (jarPath.isEmpty() && !entry.sourceDir.isEmpty()) {
            const QDir sourceDir(entry.sourceDir);
            const QStringList candidates = {
                sourceDir.absoluteFilePath(sourceDir.dirName() + QStringLiteral(".jar")),
                sourceDir.absoluteFilePath(
                    QFileInfo(entry.jsonPath).completeBaseName() + QStringLiteral(".jar")),
            };
            for (const QString &candidate : candidates) {
                if (QFile::exists(candidate)) {
                    jarPath = candidate;
                    break;
                }
            }
            if (jarPath.isEmpty()) {
                const QFileInfoList jars = sourceDir.entryInfoList(
                    {QStringLiteral("*.jar")}, QDir::Files | QDir::NoDotAndDotDot);
                if (!jars.isEmpty())
                    jarPath = jars.first().absoluteFilePath();
            }
        }
        if (jarPath.isEmpty()) {
            // 只拖了版本 JSON：同目录里如果有同名 jar，也一起带上
            const QString sibling = QFileInfo(entry.jsonPath).absolutePath() + QLatin1Char('/')
                                    + QFileInfo(entry.jsonPath).completeBaseName()
                                    + QStringLiteral(".jar");
            if (QFile::exists(sibling))
                jarPath = sibling;
        }

        if (!jarPath.isEmpty() && QFile::exists(jarPath)) {
            const QString destJar =
                versionDir + QLatin1Char('/') + entry.versionId + QStringLiteral(".jar");
            if (QFile::exists(destJar))
                QFile::remove(destJar);
            if (!QFile::copy(jarPath, destJar))
                failures.append(QCoreApplication::translate("MainWindow", "%1：客户端 jar 复制失败").arg(entry.versionId));
        }

        ++installed;
        if (undo)
            DropUndo::noteCreated(*undo, versionDir);
        lastInstalled = versionDir;
    }

    QApplication::restoreOverrideCursor();

    // 实例列表刷新：新版本目录就在 versions/ 下，重新扫一遍即可出现
    if (m_instanceSelectPage) {
        m_instanceSelectPage->loadInstances();
        m_instanceSelectPage->updateInstanceList();
    }

    if (!lastInstalled.isEmpty())
        updateCurrentInstance(lastInstalled);
}

void MainWindow::addDroppedGameFolders(const QStringList &folders)
{
    if (folders.isEmpty())
        return;

    int added = 0;
    QList<InstanceFolderInfo> existing = SettingsManager::instance()->getInstanceFolders();
    for (const QString &folder : folders) {
        const QFileInfo info(folder);
        bool already = false;
        for (const InstanceFolderInfo &item : existing) {
            if (QFileInfo(item.path).absoluteFilePath() == info.absoluteFilePath()) {
                already = true;
                break;
            }
        }
        if (already)
            continue;

        SettingsManager::instance()->addInstanceFolder(
            info.fileName().isEmpty() ? QCoreApplication::translate("MainWindow", "游戏目录") : info.fileName(),
            info.absoluteFilePath(), false);
        ++added;
    }

    if (m_instanceSelectPage) {
        m_instanceSelectPage->reloadFolders();
        m_instanceSelectPage->loadInstances();
        m_instanceSelectPage->updateInstanceList();
    }

    if (added > 0)
        NotificationManager::showSuccess(this, QCoreApplication::translate("MainWindow", "已添加 %1 个实例文件夹").arg(added));
    else
        NotificationManager::showInfo(this, QCoreApplication::translate("MainWindow", "这些游戏目录已经在实例列表里了"));
}

// ============================================================================
// 崩溃日志 / 图片 / 撤销
// ============================================================================

void MainWindow::showDroppedCrashLog(const UniversalDrop::Item &item)
{
    const DropInspect::CrashSummary summary = DropInspect::summarizeCrashLog(item.location);

    QStringList lines;
    if (summary.ok) {
        lines.append(QCoreApplication::translate("MainWindow", "看起来是：%1").arg(summary.title));
        if (!summary.cause.isEmpty())
            lines.append(QCoreApplication::translate("MainWindow", "\n可能原因：%1").arg(summary.cause));
        if (!summary.solution.isEmpty())
            lines.append(QCoreApplication::translate("MainWindow", "\n建议：%1").arg(summary.solution));
        if (!summary.evidence.isEmpty()) {
            lines.append(QCoreApplication::translate("MainWindow", "\n命中的日志：\n%1")
                             .arg(summary.evidence.mid(0, 4).join(QStringLiteral("\n"))));
        }
    } else {
        lines.append(QCoreApplication::translate("MainWindow", "这份日志里没有匹配到已知的崩溃特征，可以打开完整日志自己看看。"));
    }
    lines.append(QCoreApplication::translate("MainWindow", "\n日志位置：%1").arg(QDir::toNativeSeparators(item.location)));

    AppMessageBox::information(this, QCoreApplication::translate("MainWindow", "崩溃日志分析"), lines.join(QString()));
}

void MainWindow::openDroppedImage(const UniversalDrop::Item &item)
{
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(item.location))) {
        NotificationManager::showError(this, QCoreApplication::translate("MainWindow", "打不开这张图片：%1")
                                                 .arg(QFileInfo(item.location).fileName()));
    }
}

void MainWindow::undoDroppedInstall(const DropUndo::Session &session)
{
    QStringList removed;
    QStringList restored;
    QString error;

    if (!DropUndo::undo(session, &removed, &restored, &error)) {
        NotificationManager::showError(
            this, QCoreApplication::translate("MainWindow", "撤销没有全部完成：%1").arg(error.isEmpty() ? QCoreApplication::translate("MainWindow", "文件被占用") : error), 10000);
        return;
    }

    if (removed.isEmpty() && restored.isEmpty()) {
        NotificationManager::showInfo(this, QCoreApplication::translate("MainWindow", "这次拖入没有留下需要撤销的改动"), 6000);
        return;
    }

    QStringList parts;
    if (!restored.isEmpty())
        parts.append(QCoreApplication::translate("MainWindow", "还原了 %1 项原有文件").arg(restored.size()));
    if (!removed.isEmpty())
        parts.append(QCoreApplication::translate("MainWindow", "移除了 %1 项新装的").arg(removed.size()));
    NotificationManager::showSuccess(
        this, QCoreApplication::translate("MainWindow", "已撤销这次拖入：%1").arg(parts.join(QStringLiteral("，"))), 9000);
}

// ============================================================================
// 链接 / 直链
// ============================================================================

void MainWindow::downloadDropLink(const UniversalDrop::Item &item)
{
    QUrl url(item.location);
    QString fileName = url.fileName();
    if (fileName.isEmpty() || fileName.contains(QLatin1Char('?')))
        fileName = QStringLiteral("download");
    fileName = Safety::safeFileName(fileName, QStringLiteral("download"));
    if (QFileInfo(fileName).suffix().isEmpty())
        fileName += QStringLiteral(".bin");

    const QString cacheDir = Platform::getDataDirectory() + QStringLiteral("/drop_cache");
    if (!QDir().mkpath(cacheDir)) {
        AppMessageBox::warning(this, QCoreApplication::translate("MainWindow", "下载失败"), QCoreApplication::translate("MainWindow", "无法创建临时目录"));
        return;
    }

    QString destPath = cacheDir + QLatin1Char('/') + fileName;
    if (QFile::exists(destPath)) {
        const QString base = QFileInfo(fileName).completeBaseName();
        const QString suffix = QFileInfo(fileName).suffix();
        destPath = cacheDir + QLatin1Char('/') + base + QStringLiteral("_")
                   + QString::number(QDateTime::currentMSecsSinceEpoch())
                   + QLatin1Char('.') + suffix;
    }

    DownloadTaskManager *taskManager = DownloadTaskManager::instance();
    const QString taskId = taskManager->addTaskWithType(
        fileName, cacheDir, QString(), QStringList(), TaskType::DirectDownload);
    taskManager->updateTaskStatus(taskId, DownloadTaskStatus::Downloading,
                                  QCoreApplication::translate("MainWindow", "下载中：%1").arg(fileName));
    taskManager->updateTaskCurrentFile(taskId, fileName);
    taskManager->updateTaskStage(taskId, DownloadStage::ClientJar, 0);

    downloadUrlToFile(
        this, item.location, destPath,
        [this, taskId, destPath, fileName](bool success, const QString &error) {
            DownloadTaskManager *manager = DownloadTaskManager::instance();
            if (!success) {
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                          error.isEmpty() ? QCoreApplication::translate("MainWindow", "下载失败") : error);
                AppMessageBox::warning(
                    this, QCoreApplication::translate("MainWindow", "下载失败"),
                    QCoreApplication::translate("MainWindow", "无法下载这个链接：\n%1\n\n%2")
                        .arg(QFileInfo(destPath).fileName(), error));
                return;
            }

            manager->updateTaskStage(taskId, DownloadStage::Completed, 100);
            manager->updateTaskProgressPercent(taskId, 100);
            manager->updateTaskStatus(taskId, DownloadTaskStatus::Completed, QCoreApplication::translate("MainWindow", "下载完成"));

            const UniversalDrop::Item downloaded = UniversalDrop::classifyPath(destPath);
            if (downloaded.kind == UniversalDrop::Kind::Unknown) {
                AppMessageBox::information(
                    this, QCoreApplication::translate("MainWindow", "下载完成"),
                    QCoreApplication::translate("MainWindow", "文件已下载到：\n%1\n\n但没有识别出可以执行的导入动作，"
                       "可能这个链接不是模组 / 资源包 / 整合包。")
                        .arg(QDir::toNativeSeparators(destPath)));
                return;
            }

            NotificationManager::showSuccess(
                this, QCoreApplication::translate("MainWindow", "%1 下载完成，接着选择要装到哪里").arg(fileName), 5000);
            executeUniversalDropItems({downloaded}, QString());
        },
        [taskId, fileName](qint64 received, qint64 total) {
            DownloadTaskManager *manager = DownloadTaskManager::instance();
            manager->updateTaskFileProgress(taskId, fileName, received, total);
            if (total > 0) {
                const int percent = qBound(0, static_cast<int>(received * 100 / total), 100);
                manager->updateTaskProgressPercent(taskId, percent);
            }
        });
}

// ============================================================================
// 插件导入（文件对话框与拖放共用）
// ============================================================================

void MainWindow::importPluginsWithTrust(const QStringList &files)
{
    if (files.isEmpty())
        return;

    PluginManager *pm = PluginManager::instance();
    int okCount = 0;
    int refuseCount = 0;
    QStringList errors;

    for (const QString &file : files) {
        // 添加插件前信任确认：读取包内清单 + 扫描脚本，确认后才导入
        const PluginInfo info = pm->inspectPluginFile(file);
        if (!info.loaded) {
            errors << QFileInfo(file).fileName() + QStringLiteral(": ")
                          + (info.loadError.isEmpty() ? QCoreApplication::translate("MainWindow", "无法读取插件清单")
                                                      : info.loadError);
            continue;
        }

        const QString scriptsContent = pm->collectScriptsContent(file);
        const bool trusted = PluginSafetyGuard::confirmBeforeInstall(
            this, info.name, info.author, info.version, info.permissions,
            PluginSafetyGuard::RiskMedium,
            QString(),   // 顶层清单暂无风险说明字段，风险由扫描/权限综合判定
            scriptsContent);
        if (!trusted) {
            ++refuseCount;
            continue;
        }

        QString error;
        if (pm->importPlugin(file, &error))
            ++okCount;
        else
            errors << QFileInfo(file).fileName() + QStringLiteral(": ") + error;
    }

    if (okCount > 0) {
        refreshPluginNav();
        if (m_pluginPage)
            m_pluginPage->showOverview();
    }

    QString summary;
    if (okCount > 0)
        summary += QCoreApplication::translate("MainWindow", "成功导入 %1 个插件。").arg(okCount);
    if (refuseCount > 0)
        summary += QCoreApplication::translate("MainWindow", "\n已拒绝 %1 个插件。").arg(refuseCount);
    if (!errors.isEmpty())
        summary += QCoreApplication::translate("MainWindow", "\n失败项:\n%1").arg(errors.join(QStringLiteral("\n")));

    if (okCount == files.size() && refuseCount == 0) {
        AppMessageBox::information(this, QCoreApplication::translate("MainWindow", "导入成功"), summary);
    } else if (okCount > 0 || refuseCount > 0) {
        AppMessageBox::information(this, QCoreApplication::translate("MainWindow", "导入完成"), summary);
    } else {
        AppMessageBox::warning(this, QCoreApplication::translate("MainWindow", "导入完成"), summary);
    }
}

// ============================================================================
// 第三方账户
// ============================================================================

void MainWindow::openAddAccountPageWithAuthServer(const QString &serverUrl)
{
    openAddAccountPage();
    if (m_addAccountPage)
        m_addAccountPage->openThirdPartyLogin(serverUrl);
}
