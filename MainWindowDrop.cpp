/**
 * @file   MainWindowDrop.cpp
 * @brief  万能拖：主窗口的拖放识别、确认与分发
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 拖进来的东西先由 UniversalDrop 识别成 Item，再由 handleUniversalDrop 按
 * 类型分组处理：
 *   · Java 资源（模组 / 资源包 / 光影 / 存档 / 数据包）→ 问一句后装进当前实例
 *   · 方块盒子插件 / 整合包 / 快捷启动 / 更新包 → 走各自原来的导入流程
 *   · 版本文件 / 整个游戏目录 → 装成新实例或注册实例文件夹
 *   · 网页链接 / 认证服务器地址 → 打开对应页面或第三方登录
 *   · 直链 → 下载到临时目录，识别出类型后再走上面同一条链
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
#include "utils/Saves/DataPackManager.h"
#include "utils/SettingsManager.h"
#include "utils/UpdateChecker.h"
#include "utils/drop/UniversalDrop.h"
#include "utils/links/LinkRouter.h"
#include "utils/net/Download.h"
#include "utils/net/NetJob.h"
#include "utils/net/NetworkAccess.h"
#include "utils/plugin/PluginManager.h"
#include "utils/plugin/PluginSafetyGuard.h"

#include <QApplication>
#include <QDateTime>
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
#include <QUrl>

namespace {

/** 递归复制目录（目标已存在时覆盖同名文件） */
bool copyDirectory(const QString &srcPath, const QString &dstPath, QString *error = nullptr)
{
    QDir srcDir(srcPath);
    if (!srcDir.exists()) {
        if (error)
            *error = QObject::tr("源目录不存在");
        return false;
    }

    if (!QDir().mkpath(dstPath)) {
        if (error)
            *error = QObject::tr("无法创建目录");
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
                    *error = QObject::tr("无法覆盖 %1").arg(entry.fileName());
                return false;
            }
            if (!QFile::copy(entry.absoluteFilePath(), dst)) {
                if (error)
                    *error = QObject::tr("无法复制 %1").arg(entry.fileName());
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
            *error = QObject::tr("无法创建解压目录");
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
        *error = QObject::tr("解压失败：系统没有可用的解压组件");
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

    const QList<UniversalDrop::Item> items = UniversalDrop::classifyMime(event->mimeData());
    if (items.isEmpty()) {
        m_pendingDropItems.clear();
        if (m_dropOverlay && m_dropOverlay->isActive())
            m_dropOverlay->deactivate();
        event->ignore();
        return;
    }

    // 识别不出来的类型也接住：松手后至少会告诉用户支持哪些文件，
    // 而不是拖进来毫无反应
    m_pendingDropItems = items;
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
    if (!m_pendingDropItems.isEmpty() && m_dropOverlay && m_dropOverlay->isActive()) {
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
    if (m_dropOverlay && m_dropOverlay->isActive())
        m_dropOverlay->deactivate();
    event->ignore();
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    if (m_dropOverlay && m_dropOverlay->isActive())
        m_dropOverlay->deactivate();
    m_pendingDropItems.clear();
    QMainWindow::dragLeaveEvent(event);
}

void MainWindow::dropEvent(QDropEvent *event)
{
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

    event->acceptProposedAction();
    executeUniversalDropItems(items, QString());
}

QString MainWindow::universalDropOverlayText(const QList<UniversalDrop::Item> &items) const
{
    if (items.isEmpty())
        return tr("释放以导入文件");

    QStringList kinds;
    int javaContentCount = 0;
    for (const UniversalDrop::Item &item : items) {
        if (item.kind == UniversalDrop::Kind::Unknown)
            continue;
        const QString name = UniversalDrop::kindName(item.kind);
        if (!kinds.contains(name))
            kinds.append(name);
        if (UniversalDrop::isJavaContent(item.kind))
            ++javaContentCount;
    }

    if (kinds.isEmpty())
        return tr("松开后查看支持哪些文件类型");

    if (javaContentCount > 0 && !m_currentInstancePath.isEmpty()) {
        return tr("松开以安装到当前实例（%1）：%2")
            .arg(QFileInfo(m_currentInstancePath).fileName(), kinds.join(QStringLiteral("、")));
    }
    return tr("松开以导入：%1").arg(kinds.join(QStringLiteral("、")));
}

// ============================================================================
// 分发
// ============================================================================

void MainWindow::executeUniversalDropItems(const QList<UniversalDrop::Item> &items,
                                           const QString &text)
{
    Q_UNUSED(text);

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
    QList<UniversalDrop::Item> bedrockPacks;
    QList<UniversalDrop::Item> updates;
    QStringList unknownNames;

    for (const UniversalDrop::Item &item : items) {
        switch (item.kind) {
        case UniversalDrop::Kind::JavaMod:
        case UniversalDrop::Kind::ResourcePack:
        case UniversalDrop::Kind::ShaderPack:
        case UniversalDrop::Kind::World:
        case UniversalDrop::Kind::DataPack:
            javaContent.append(item);
            break;
        case UniversalDrop::Kind::Version:          versions.append(item); break;
        case UniversalDrop::Kind::Plugin:           plugins.append(item); break;
        case UniversalDrop::Kind::Modpack:          modpacks.append(item); break;
        case UniversalDrop::Kind::LoaderInstaller:  loaderInstallers.append(item); break;
        case UniversalDrop::Kind::GameFolder:       gameFolders.append(item); break;
        case UniversalDrop::Kind::QuickLaunch:      quickLaunches.append(item); break;
        case UniversalDrop::Kind::AuthServerLink:   authLinks.append(item); break;
        case UniversalDrop::Kind::ContentLink:      contentLinks.append(item); break;
        case UniversalDrop::Kind::DirectLink:       directLinks.append(item); break;
        case UniversalDrop::Kind::Projection:       projections.append(item); break;
        case UniversalDrop::Kind::BedrockResource:  bedrockPacks.append(item); break;
        case UniversalDrop::Kind::UpdatePackage:    updates.append(item); break;
        case UniversalDrop::Kind::Unknown:
            unknownNames.append(item.displayName);
            break;
        }
    }

    // ── Java 资源：先问装到哪个实例 ─────────────────────────────────────
    if (!javaContent.isEmpty())
        installDroppedJavaContent(javaContent);

    // ── 版本文件 / 整个游戏目录 ─────────────────────────────────────────
    if (!versions.isEmpty())
        installDroppedVersions(versions);

    if (!gameFolders.isEmpty()) {
        QStringList folders;
        QStringList names;
        for (const UniversalDrop::Item &item : gameFolders) {
            folders.append(item.location);
            names.append(item.displayName);
        }

        UniversalDropDialog::Request request;
        request.title = tr("添加游戏目录");
        request.summary = tr("这些目录会作为实例文件夹加入方块盒子，里面的版本可以直接启动。");
        request.primaryText = tr("添加");
        for (const QString &name : names) {
            UniversalDropDialog::Row row;
            row.title = name;
            row.detail = tr("实例文件夹");
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request))
            addDroppedGameFolders(folders);
    }

    // ── 基岩版资源：问一句后沿用原来的安装逻辑 ──────────────────────────
    if (!bedrockPacks.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("安装基岩版资源");
        request.summary = tr("资源包 / 地图会装进当前基岩版实例，启动游戏后即可使用。");
        request.primaryText = tr("安装");
        for (const UniversalDrop::Item &item : bedrockPacks) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = tr("基岩版资源");
            request.rows.append(row);
        }
        QStringList files;
        for (const UniversalDrop::Item &item : bedrockPacks)
            files.append(item.location);
        if (UniversalDropDialog::confirm(this, request))
            installDroppedBedrockPacks(files);
    }

    // ── 插件 ────────────────────────────────────────────────────────────
    if (!plugins.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("添加方块盒子插件");
        request.summary = tr("插件会复制到方块盒子的插件目录；导入前还会检查它声明的权限和脚本。");
        request.primaryText = tr("添加");
        for (const UniversalDrop::Item &item : plugins) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = tr("插件");
            request.rows.append(row);
        }
        QStringList files;
        for (const UniversalDrop::Item &item : plugins)
            files.append(item.location);
        if (UniversalDropDialog::confirm(this, request))
            importPluginsWithTrust(files);
    }

    // ── 加载器安装器：不能塞进 mods/，给出正确入口 ──────────────────────
    if (!loaderInstallers.isEmpty()) {
        QStringList names;
        for (const UniversalDrop::Item &item : loaderInstallers)
            names.append(item.displayName);
        AppMessageBox::information(
            this, tr("这是加载器安装器"),
            tr("检测到加载器安装器：\n%1\n\n"
               "它不能当作模组放进 mods/。请到「资源 > 安装新实例」选好游戏版本后，"
               "在加载器列表里安装对应的 Forge / Fabric / NeoForge / OptiFine。")
                .arg(names.join(QStringLiteral("\n"))));
    }

    // ── 整合包：交给整合包导入页，让用户核对后再装 ──────────────────────
    if (!modpacks.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("安装整合包");
        request.summary = tr("将打开整合包导入页，你可以核对名称、游戏版本后再点安装。");
        request.primaryText = tr("打开导入页");
        for (const UniversalDrop::Item &item : modpacks) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = tr("整合包");
            request.rows.append(row);
        }
        if (modpacks.size() > 1) {
            UniversalDropDialog::Row extra;
            extra.title = tr("一次只打开一个整合包");
            extra.detail = tr("其余 %1 个请装完后再拖一次").arg(modpacks.size() - 1);
            request.rows.append(extra);
        }
        if (UniversalDropDialog::confirm(this, request)) {
            showModpackImportPage();
            if (m_modpackImportPage)
                m_modpackImportPage->loadModpackFile(modpacks.first().location);
        }
    }

    // ── 桌面快捷启动 ────────────────────────────────────────────────────
    if (!quickLaunches.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("打开快捷启动");
        request.summary = tr("这是方块盒子的桌面快捷启动文件，打开后会按里面记录的实例 / 存档 / 服务器直接启动。");
        request.primaryText = tr("启动");
        for (const UniversalDrop::Item &item : quickLaunches) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = item.note;
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request)) {
            handleExternalQuickLaunchFile(quickLaunches.first().location);
            if (quickLaunches.size() > 1)
                NotificationManager::showInfo(this, tr("一次只启动一个快捷启动，其余 %1 个请稍后再拖。")
                                                         .arg(quickLaunches.size() - 1));
        }
    }

    // ── 第三方认证服务器 ────────────────────────────────────────────────
    if (!authLinks.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("第三方账户登录");
        request.summary = tr("检测到 authlib-injector / Yggdrasil 认证服务器地址，"
                             "可以用它登录游戏账户（会记住这台服务器）。");
        request.primaryText = tr("去登录");
        for (const UniversalDrop::Item &item : authLinks) {
            UniversalDropDialog::Row row;
            row.title = item.location;
            row.detail = tr("认证服务器");
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request))
            openAddAccountPageWithAuthServer(authLinks.first().location);
    }

    // ── 普通网页链接：交给 LinkRouter（能识别的资源页 / 帖子留在软件里）──
    if (!contentLinks.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("打开链接");
        request.summary = tr("资源页、论坛帖子和一键加入链接会在方块盒子里打开；"
                             "其它链接交给系统浏览器。");
        request.primaryText = tr("打开");
        for (const UniversalDrop::Item &item : contentLinks) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = item.location;
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request)) {
            LinkRouter::instance()->open(QUrl(contentLinks.first().location), this);
            if (contentLinks.size() > 1)
                NotificationManager::showInfo(this, tr("一次只打开一个链接，其余 %1 个请稍后再拖。")
                                                         .arg(contentLinks.size() - 1));
        }
    }

    // ── 直链：先下载，识别出文件类型后再走同一条链 ──────────────────────
    if (!directLinks.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("下载并安装");
        request.summary = tr("先下载到临时目录，识别出文件类型后再问你要装到哪里。");
        request.primaryText = tr("下载");
        for (const UniversalDrop::Item &item : directLinks) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = item.location;
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request))
            downloadDropLink(directLinks.first());
        else if (directLinks.size() > 1)
            NotificationManager::showInfo(this, tr("一次只下载一个链接，其余请稍后再拖。"));
    }

    // ── 投影：直接在投影编辑器里打开 ────────────────────────────────────
    if (!projections.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("打开投影");
        request.summary = tr("将在方块盒子的投影编辑器里打开这份投影，可以 3D 预览、分层查看。");
        request.primaryText = tr("打开");
        for (const UniversalDrop::Item &item : projections) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = tr("投影");
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request))
            openProjectionEditorWithFile(projections.first().location);
    }

    // ── 更新包放最后：安装过程可能要求重启 ──────────────────────────────
    if (!updates.isEmpty()) {
        UniversalDropDialog::Request request;
        request.title = tr("安装方块盒子更新");
        request.summary = tr("安装包会更新方块盒子本身，账户、设置、收藏和存档都不受影响。");
        request.primaryText = tr("安装");
        for (const UniversalDrop::Item &item : updates) {
            UniversalDropDialog::Row row;
            row.title = item.displayName;
            row.detail = tr("更新包");
            request.rows.append(row);
        }
        if (UniversalDropDialog::confirm(this, request))
            UpdateChecker::instance()->installExternalPackage(this, updates.first().location);
    }

    if (!unknownNames.isEmpty() && items.size() == unknownNames.size()) {
        AppMessageBox::information(
            this, tr("暂不支持这种文件"),
            tr("没有识别出可执行的导入动作：\n%1\n\n"
               "支持模组、资源包、光影包、存档、数据包、整合包、方块盒子插件、"
               "游戏版本文件、基岩版资源、投影，以及资源页 / 认证服务器链接。")
                .arg(unknownNames.join(QStringLiteral("\n"))));
    }
}

// ============================================================================
// Java 资源 → 当前实例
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

void MainWindow::installDroppedJavaContent(const QList<UniversalDrop::Item> &items)
{
    if (items.isEmpty())
        return;

    if (m_bedrockEdition) {
        AppMessageBox::information(
            this, tr("这是 Java 版资源"),
            tr("当前处于基岩版模式，模组 / 资源包 / 存档这些 Java 版资源不能直接装进基岩版实例。\n"
               "请先切换到 Java 版模式，或在「资源 > 安装新实例」里装一个 Java 版实例。"));
        return;
    }

    QString targetInstance = m_currentInstancePath;
    if (targetInstance.isEmpty()) {
        targetInstance = InstanceSelectDialog::selectInstance(this);
        if (targetInstance.isEmpty())
            return;
    }

    UniversalDropDialog::Request request;
    request.title = items.size() == 1
                        ? tr("安装到当前实例")
                        : tr("安装 %1 个资源到当前实例").arg(items.size());
    request.summary = tr("文件会放进实例对应的文件夹；同名文件会被替换，"
                         "存档同名时会在安装前再确认一次。");
    request.primaryText = tr("安装");
    request.instancePath = targetInstance;
    request.allowChooseInstance = true;

    bool hasMod = false;
    for (const UniversalDrop::Item &item : items) {
        UniversalDropDialog::Row row;
        row.title = item.displayName;

        const QString folder = UniversalDrop::targetFolder(item.kind);
        QString detail = QStringLiteral("%1 → %2/")
                             .arg(UniversalDrop::kindName(item.kind), folder);

        if (item.kind == UniversalDrop::Kind::World) {
            const QString worldDir = dropResourceDir(targetInstance, folder)
                                     + QLatin1Char('/') + QFileInfo(item.location).completeBaseName();
            if (QDir(worldDir).exists())
                detail += tr("　已存在同名存档");
        } else {
            QString fileName = QFileInfo(item.location).fileName();
            if (item.kind == UniversalDrop::Kind::DataPack) {
                detail = tr("数据包 → 选定的存档 datapacks/");
            } else {
                const QString dest = dropResourceDir(targetInstance, folder)
                                     + QLatin1Char('/') + fileName;
                if (QFile::exists(dest))
                    detail += tr("　将覆盖同名文件");
            }
        }

        row.detail = detail;
        request.rows.append(row);
        if (item.kind == UniversalDrop::Kind::JavaMod)
            hasMod = true;
    }

    if (hasMod && m_currentInstanceLoader.isEmpty()) {
        request.warning = tr("当前实例没有检测到模组加载器（Forge / Fabric / NeoForge），"
                             "模组可能需要先安装加载器才会生效。");
    }

    if (!UniversalDropDialog::confirm(this, request, &targetInstance))
        return;

    int installed = 0;
    QStringList failures;
    QStringList installedPaths;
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
            failures.append(item.displayName + tr("（无法创建目录）"));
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
            bool ok = true;

            if (sourceInfo.isDir()) {
                worldName = sourceInfo.fileName();
            } else if (sourceInfo.suffix().compare(QStringLiteral("zip"), Qt::CaseInsensitive) == 0) {
                tempDir = Platform::getDataDirectory() + QStringLiteral("/drop_cache/world_")
                          + QString::number(QDateTime::currentMSecsSinceEpoch());
                if (!extractZipArchive(item.location, tempDir, &error)) {
                    failures.append(item.displayName + QStringLiteral("：") + error);
                    QDir(tempDir).removeRecursively();
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    continue;
                }
                worldRoot = findWorldRoot(tempDir);
                if (worldRoot.isEmpty()) {
                    failures.append(item.displayName + QStringLiteral("：")
                                    + tr("压缩包里没有找到 level.dat，可能不是存档"));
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
                failures.append(item.displayName + QStringLiteral("：") + tr("不是存档目录或压缩包"));
                QApplication::setOverrideCursor(Qt::WaitCursor);
                continue;
            }

            const QString destDir = targetDir + QLatin1Char('/')
                                    + Safety::safeFileName(worldName, QStringLiteral("world"));
            if (!Safety::isPathInside(targetDir, destDir)
                || QDir::cleanPath(destDir) == QDir::cleanPath(targetDir)) {
                failures.append(item.displayName + QStringLiteral("：") + tr("存档名称非法"));
                if (!tempDir.isEmpty())
                    QDir(tempDir).removeRecursively();
                QApplication::setOverrideCursor(Qt::WaitCursor);
                continue;
            }

            if (QDir(destDir).exists()) {
                const auto answer = AppMessageBox::question(
                    this, tr("存档已存在"),
                    tr("实例里已经有同名存档「%1」，要覆盖它吗？\n覆盖后原来的存档内容无法恢复。")
                        .arg(QFileInfo(destDir).fileName()),
                    AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
                if (answer != AppMessageBox::Yes) {
                    if (!tempDir.isEmpty())
                        QDir(tempDir).removeRecursively();
                    QApplication::setOverrideCursor(Qt::WaitCursor);
                    continue;
                }
                QDir(destDir).removeRecursively();
            }

            if (ok && copyDirectory(worldRoot, destDir, &error)) {
                ++installed;
                installedPaths.append(destDir);
            } else {
                failures.append(item.displayName + QStringLiteral("：")
                                + (error.isEmpty() ? tr("复制失败") : error));
            }

            if (!tempDir.isEmpty())
                QDir(tempDir).removeRecursively();
            QApplication::setOverrideCursor(Qt::WaitCursor);
            continue;
        }

        // 模组 / 资源包 / 光影包：单文件复制，同名直接替换
        const QString destPath = targetDir + QLatin1Char('/') + sourceInfo.fileName();
        if (!Safety::isPathInside(targetDir, destPath)) {
            failures.append(item.displayName + QStringLiteral("：") + tr("文件名非法"));
            continue;
        }
        if (QFileInfo(destPath).absoluteFilePath() == sourceInfo.absoluteFilePath()) {
            ++installed; // 拖的是实例里已有的文件，视为已就位
            continue;
        }
        if (QFile::exists(destPath) && !QFile::remove(destPath)) {
            failures.append(item.displayName + QStringLiteral("：") + tr("无法覆盖同名文件"));
            continue;
        }
        if (QFile::copy(item.location, destPath)) {
            ++installed;
            installedPaths.append(destPath);
        } else {
            failures.append(item.displayName + QStringLiteral("：") + tr("复制失败"));
        }
    }

    QApplication::restoreOverrideCursor();

    if (installed == items.size()) {
        NotificationManager::showSuccess(
            this, items.size() == 1
                      ? tr("已安装到实例「%1」")
                            .arg(QFileInfo(targetInstance).fileName())
                      : tr("已将 %1 个资源安装到实例「%2」")
                            .arg(installed)
                            .arg(QFileInfo(targetInstance).fileName()),
            7000);
    } else if (installed > 0) {
        NotificationManager::showInfo(
            this, tr("已安装 %1 个，%2 个失败：\n%3")
                      .arg(installed)
                      .arg(failures.size())
                      .arg(failures.join(QStringLiteral("\n"))),
            9000);
    } else if (!failures.isEmpty()) {
        AppMessageBox::warning(this, tr("安装失败"), failures.join(QStringLiteral("\n")));
    }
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

    const QString libraryChoice = tr("只放入实例数据包库（进存档后自己启用）");
    QString choice;
    if (worlds.isEmpty()) {
        choice = libraryChoice;
    } else {
        QStringList options = worlds;
        options.append(libraryChoice);
        bool ok = false;
        choice = AppInputDialog::getItem(
            this, tr("安装数据包"),
            tr("数据包要装进某个存档才会生效，选择目标存档："),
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
                this, tr("已放入实例数据包库；进入存档后在「数据包管理」里启用即可。"), 7000);
        }
        return ok;
    }

    QString destName;
    QString error;
    if (!DataPackManager::importPack(savesDir + QLatin1Char('/') + choice,
                                     item.location, &destName, &error)) {
        AppMessageBox::warning(this, tr("数据包安装失败"), error);
        return false;
    }
    NotificationManager::showSuccess(
        this, tr("已把数据包装进存档「%1」，进游戏即可生效。").arg(choice), 7000);
    return true;
}

// ============================================================================
// 版本文件 / 游戏目录
// ============================================================================

void MainWindow::installDroppedVersions(const QList<UniversalDrop::Item> &items)
{
    if (items.isEmpty())
        return;

    const QString gameRoot = dropGameRootForInstance(m_currentInstancePath);
    const QString versionsDir = gameRoot + QStringLiteral("/versions");
    if (!QDir().mkpath(versionsDir)) {
        AppMessageBox::warning(this, tr("安装版本"),
                               tr("无法创建版本目录：\n%1")
                                   .arg(QDir::toNativeSeparators(versionsDir)));
        return;
    }

    UniversalDropDialog::Request request;
    request.title = items.size() == 1 ? tr("安装新版本")
                                      : tr("安装 %1 个新版本").arg(items.size());
    request.summary = tr("版本文件会放进游戏目录的 versions/ 下，成为新的实例"
                         "（只带版本 JSON 和客户端 jar，模组等其它文件不会跟着复制）。"
                         "缺少库文件时，启动失败后可以让启动器补全再重试。");
    request.primaryText = tr("安装");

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
        request.rows.append({QFileInfo(entry.jsonPath).fileName(),
                             tr("版本 %1 → versions/%2").arg(id, uniqueName)});
        pending.append(entry);
    }

    if (pending.isEmpty()) {
        AppMessageBox::warning(this, tr("安装版本"),
                               tr("没有从拖入的内容里找到可用的版本 JSON。"));
        return;
    }

    if (!UniversalDropDialog::confirm(this, request))
        return;

    QString lastInstalled;
    QStringList failures;
    QApplication::setOverrideCursor(Qt::WaitCursor);

    for (const PendingVersion &entry : pending) {
        const QString versionDir = versionsDir + QLatin1Char('/') + entry.versionId;
        if (!QDir().mkpath(versionDir)) {
            failures.append(entry.versionId + QStringLiteral("：") + tr("无法创建版本目录"));
            continue;
        }

        // 写入版本 JSON，并把 id 改成目录名，避免版本列表和 JSON 对不上
        QFile sourceJson(entry.jsonPath);
        if (!sourceJson.open(QIODevice::ReadOnly)) {
            failures.append(entry.versionId + QStringLiteral("：") + tr("无法读取版本 JSON"));
            continue;
        }
        QJsonObject obj = QJsonDocument::fromJson(sourceJson.readAll()).object();
        sourceJson.close();
        obj[QStringLiteral("id")] = entry.versionId;

        QFile destJson(versionDir + QLatin1Char('/') + entry.versionId + QStringLiteral(".json"));
        if (!destJson.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            failures.append(entry.versionId + QStringLiteral("：") + tr("无法写入版本 JSON"));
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
                failures.append(entry.versionId + QStringLiteral("：") + tr("客户端 jar 复制失败"));
        }

        lastInstalled = versionDir;
    }

    QApplication::restoreOverrideCursor();

    // 实例列表刷新：新版本目录就在 versions/ 下，重新扫一遍即可出现
    if (m_instanceSelectPage) {
        m_instanceSelectPage->loadInstances();
        m_instanceSelectPage->updateInstanceList();
    }

    if (!lastInstalled.isEmpty()) {
        updateCurrentInstance(lastInstalled);
        NotificationManager::showSuccess(
            this, tr("新版本已添加；如果缺少库文件，启动器会在启动失败后提示补全并重试。"), 9000);
    } else if (!failures.isEmpty()) {
        AppMessageBox::warning(this, tr("安装版本失败"), failures.join(QStringLiteral("\n")));
    }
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
            info.fileName().isEmpty() ? tr("游戏目录") : info.fileName(),
            info.absoluteFilePath(), false);
        ++added;
    }

    if (m_instanceSelectPage) {
        m_instanceSelectPage->reloadFolders();
        m_instanceSelectPage->loadInstances();
        m_instanceSelectPage->updateInstanceList();
    }

    if (added > 0)
        NotificationManager::showSuccess(this, tr("已添加 %1 个实例文件夹").arg(added));
    else
        NotificationManager::showInfo(this, tr("这些游戏目录已经在实例列表里了"));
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
        AppMessageBox::warning(this, tr("下载失败"), tr("无法创建临时目录"));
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
                                  tr("下载中：%1").arg(fileName));
    taskManager->updateTaskCurrentFile(taskId, fileName);
    taskManager->updateTaskStage(taskId, DownloadStage::ClientJar, 0);

    downloadUrlToFile(
        this, item.location, destPath,
        [this, taskId, destPath, fileName](bool success, const QString &error) {
            DownloadTaskManager *manager = DownloadTaskManager::instance();
            if (!success) {
                manager->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                          error.isEmpty() ? tr("下载失败") : error);
                AppMessageBox::warning(
                    this, tr("下载失败"),
                    tr("无法下载这个链接：\n%1\n\n%2")
                        .arg(QFileInfo(destPath).fileName(), error));
                return;
            }

            manager->updateTaskStage(taskId, DownloadStage::Completed, 100);
            manager->updateTaskProgressPercent(taskId, 100);
            manager->updateTaskStatus(taskId, DownloadTaskStatus::Completed, tr("下载完成"));

            const UniversalDrop::Item downloaded = UniversalDrop::classifyPath(destPath);
            if (downloaded.kind == UniversalDrop::Kind::Unknown) {
                AppMessageBox::information(
                    this, tr("下载完成"),
                    tr("文件已下载到：\n%1\n\n但没有识别出可以执行的导入动作，"
                       "可能这个链接不是模组 / 资源包 / 整合包。")
                        .arg(QDir::toNativeSeparators(destPath)));
                return;
            }

            NotificationManager::showSuccess(
                this, tr("%1 下载完成，接着选择要装到哪里").arg(fileName), 5000);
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
                          + (info.loadError.isEmpty() ? tr("无法读取插件清单")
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
        summary += tr("成功导入 %1 个插件。").arg(okCount);
    if (refuseCount > 0)
        summary += tr("\n已拒绝 %1 个插件。").arg(refuseCount);
    if (!errors.isEmpty())
        summary += tr("\n失败项:\n%1").arg(errors.join(QStringLiteral("\n")));

    if (okCount == files.size() && refuseCount == 0) {
        AppMessageBox::information(this, tr("导入成功"), summary);
    } else if (okCount > 0 || refuseCount > 0) {
        AppMessageBox::information(this, tr("导入完成"), summary);
    } else {
        AppMessageBox::warning(this, tr("导入完成"), summary);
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
