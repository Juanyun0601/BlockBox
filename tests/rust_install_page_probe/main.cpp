/**
 * @file   main.cpp
 * @brief  Rust 版「安装新实例」页视觉探针：渲染真实 RustEditionPage + 真实 style.qss
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 用法：
 *   rust_install_page_probe.exe <输出目录>
 * 依次渲染浅色 / 深色两套配色的安装页截图。
 *
 * QSS 用的是仓库里真实的 styles/style.qss（经 resources_data.qrc 里的副本），
 * 只把 @TOKEN@ 占位符换成探针自己的调色板 —— 版式、圆角、间距与线上完全一致。
 */

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFont>
#include <QHash>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#include "fake/utils/ThemeManager.h"
#include "pages/RustEditionPage.h"
#include "utils/DownloadTaskManager.h"

bool ThemeManager::s_dark = false;

namespace {

QHash<QString, QString> palette(bool dark)
{
    QHash<QString, QString> p;
    p[QStringLiteral("PRIMARY")] = dark ? QStringLiteral("#4ADE80") : QStringLiteral("#2E7D32");
    p[QStringLiteral("PRIMARY_DARK")] = dark ? QStringLiteral("#22C55E") : QStringLiteral("#1B5E20");
    p[QStringLiteral("PRIMARY_HOVER")] = dark ? QStringLiteral("#86EFAC") : QStringLiteral("#256428");
    p[QStringLiteral("PRIMARY_LIGHT")] = dark ? QStringLiteral("#86EFAC") : QStringLiteral("#4CAF50");
    p[QStringLiteral("PRIMARY_MEDIUM")] = dark ? QStringLiteral("#4ADE80") : QStringLiteral("#388E3C");
    p[QStringLiteral("PRIMARY_PRESSED")] = dark ? QStringLiteral("#16A34A") : QStringLiteral("#1B5E20");
    p[QStringLiteral("PRIMARY_TEXT")] = dark ? QStringLiteral("#BBF7D0") : QStringLiteral("#1B5E20");
    p[QStringLiteral("PRIMARY_BG")] = dark ? QStringLiteral("#14301F") : QStringLiteral("#E8F5E9");
    p[QStringLiteral("PRIMARY_BG_SOFT")] = dark ? QStringLiteral("#102619") : QStringLiteral("#F1F8F2");
    p[QStringLiteral("ACCENT_TEXT")] = dark ? QStringLiteral("#86EFAC") : QStringLiteral("#2E7D32");
    p[QStringLiteral("ACCENT_TEXT_LIGHT")] = dark ? QStringLiteral("#BBF7D0") : QStringLiteral("#388E3C");
    p[QStringLiteral("ACCENT_TEXT_MEDIUM")] = dark ? QStringLiteral("#4ADE80") : QStringLiteral("#2E7D32");
    p[QStringLiteral("TEXT_PRIMARY")] = dark ? QStringLiteral("#E5E7EB") : QStringLiteral("#1F2937");
    p[QStringLiteral("TEXT_SECONDARY")] = dark ? QStringLiteral("#9CA3AF") : QStringLiteral("#4B5563");
    p[QStringLiteral("TEXT_TERTIARY")] = dark ? QStringLiteral("#6B7280") : QStringLiteral("#6B7280");
    p[QStringLiteral("TEXT_DISABLED")] = dark ? QStringLiteral("#4B5563") : QStringLiteral("#9CA3AF");
    p[QStringLiteral("TEXT_ON_PRIMARY")] = QStringLiteral("#FFFFFF");
    p[QStringLiteral("TEXT_ACCENT")] = dark ? QStringLiteral("#86EFAC") : QStringLiteral("#2E7D32");
    p[QStringLiteral("PLACEHOLDER")] = dark ? QStringLiteral("#6B7280") : QStringLiteral("#9CA3AF");
    p[QStringLiteral("BG_BASE")] = dark ? QStringLiteral("#111827") : QStringLiteral("#F5F7F5");
    p[QStringLiteral("BG_CARD")] = dark ? QStringLiteral("#1F2430") : QStringLiteral("#FFFFFF");
    p[QStringLiteral("BG_CARD_GLASS")] = dark ? QStringLiteral("rgba(31, 36, 48, 220)")
                                              : QStringLiteral("rgba(255, 255, 255, 220)");
    p[QStringLiteral("BG_CONTENT")] = dark ? QStringLiteral("#252A36") : QStringLiteral("#FAFAFA");
    p[QStringLiteral("BG_CONTENT_GLASS")] = p[QStringLiteral("BG_CONTENT")];
    p[QStringLiteral("BG_SECONDARY")] = dark ? QStringLiteral("#1B2029") : QStringLiteral("#F3F4F6");
    p[QStringLiteral("BG_MUTED")] = dark ? QStringLiteral("#2A303C") : QStringLiteral("#EEF1EE");
    p[QStringLiteral("BG_HOVER")] = dark ? QStringLiteral("#303747") : QStringLiteral("#EDF2ED");
    p[QStringLiteral("BG_PRESSED")] = dark ? QStringLiteral("#3A4254") : QStringLiteral("#E2EAE2");
    p[QStringLiteral("BG_DISABLED")] = dark ? QStringLiteral("#242A35") : QStringLiteral("#F3F4F6");
    p[QStringLiteral("BG_TAB")] = dark ? QStringLiteral("#222834") : QStringLiteral("#FAFAFA");
    p[QStringLiteral("BG_TRACK")] = dark ? QStringLiteral("#2A303C") : QStringLiteral("#E5E7EB");
    p[QStringLiteral("BG_GLASS")] = dark ? QStringLiteral("rgba(24, 28, 36, 200)")
                                         : QStringLiteral("rgba(255, 255, 255, 200)");
    p[QStringLiteral("BG_GLASS_TASKBAR")] = p[QStringLiteral("BG_GLASS")];
    p[QStringLiteral("BG_MSG")] = dark ? QStringLiteral("#252A36") : QStringLiteral("#FFFFFF");
    p[QStringLiteral("BORDER")] = dark ? QStringLiteral("#333B4A") : QStringLiteral("#E5E7EB");
    p[QStringLiteral("BORDER_DEFAULT")] = p[QStringLiteral("BORDER")];
    p[QStringLiteral("BORDER_LIGHT")] = dark ? QStringLiteral("#2C3340") : QStringLiteral("#F0F2F0");
    p[QStringLiteral("BORDER_HOVER")] = dark ? QStringLiteral("#4B5563") : QStringLiteral("#D1D5DB");
    p[QStringLiteral("BORDER_STRONG")] = dark ? QStringLiteral("#4B5563") : QStringLiteral("#D1D5DB");
    p[QStringLiteral("BORDER_DISABLED")] = dark ? QStringLiteral("#2C3340") : QStringLiteral("#E5E7EB");
    p[QStringLiteral("BORDER_DASHED")] = p[QStringLiteral("BORDER")];
    p[QStringLiteral("BORDER_GLASS_TASKBAR")] = p[QStringLiteral("BORDER")];
    p[QStringLiteral("SUCCESS")] = dark ? QStringLiteral("#4ADE80") : QStringLiteral("#16A34A");
    p[QStringLiteral("WARNING")] = dark ? QStringLiteral("#FBBF24") : QStringLiteral("#D97706");
    p[QStringLiteral("WARNING_TEXT")] = dark ? QStringLiteral("#FDE68A") : QStringLiteral("#92400E");
    p[QStringLiteral("WARNING_TEXT_DARK")] = dark ? QStringLiteral("#FBBF24") : QStringLiteral("#B45309");
    p[QStringLiteral("WARNING_BG")] = dark ? QStringLiteral("#3A2E14") : QStringLiteral("#FEF3C7");
    p[QStringLiteral("WARNING_BORDER")] = dark ? QStringLiteral("#5C4818") : QStringLiteral("#FDE68A");
    p[QStringLiteral("WARNING_HOVER")] = p[QStringLiteral("WARNING_TEXT")];
    p[QStringLiteral("DANGER")] = dark ? QStringLiteral("#F87171") : QStringLiteral("#DC2626");
    p[QStringLiteral("DANGER_TEXT")] = dark ? QStringLiteral("#FCA5A5") : QStringLiteral("#B91C1C");
    p[QStringLiteral("DANGER_BG")] = dark ? QStringLiteral("#3A1D1D") : QStringLiteral("#FEF2F2");
    p[QStringLiteral("DANGER_BORDER")] = dark ? QStringLiteral("#5C2B2B") : QStringLiteral("#FECACA");
    p[QStringLiteral("DANGER_HOVER")] = p[QStringLiteral("DANGER")];
    p[QStringLiteral("DANGER_PRESSED")] = p[QStringLiteral("DANGER_TEXT")];
    p[QStringLiteral("DANGER_LIGHT")] = p[QStringLiteral("DANGER_BG")];
    p[QStringLiteral("INFO")] = dark ? QStringLiteral("#60A5FA") : QStringLiteral("#2563EB");
    p[QStringLiteral("INFO_BG")] = dark ? QStringLiteral("#1E2A3D") : QStringLiteral("#EFF6FF");
    p[QStringLiteral("INFO_BG_SOFT")] = dark ? QStringLiteral("#1A2436") : QStringLiteral("#F5F9FF");
    p[QStringLiteral("INFO_BORDER_LIGHT")] = dark ? QStringLiteral("#2B3B55") : QStringLiteral("#DBEAFE");
    p[QStringLiteral("INFO_HOVER")] = p[QStringLiteral("INFO")];
    p[QStringLiteral("INFO_DARK")] = p[QStringLiteral("INFO")];
    p[QStringLiteral("LINK")] = p[QStringLiteral("INFO")];
    p[QStringLiteral("LINK_HOVER")] = p[QStringLiteral("INFO")];
    p[QStringLiteral("CODE_BG")] = dark ? QStringLiteral("#1B2029") : QStringLiteral("#F6F8FA");
    p[QStringLiteral("CODE_BORDER")] = p[QStringLiteral("BORDER")];
    p[QStringLiteral("CODE_TEXT")] = p[QStringLiteral("TEXT_PRIMARY")];
    p[QStringLiteral("EDITOR_BG")] = p[QStringLiteral("BG_CONTENT")];
    p[QStringLiteral("EDITOR_BG_ALT")] = p[QStringLiteral("BG_SECONDARY")];
    p[QStringLiteral("EDITOR_BORDER")] = p[QStringLiteral("BORDER")];
    p[QStringLiteral("EDITOR_TEXT")] = p[QStringLiteral("TEXT_PRIMARY")];

    // 主色 / 黑白透明度类占位符按字号统一算一遍
    const QColor primary(p[QStringLiteral("PRIMARY")]);
    const QRegularExpression alphaRe(QStringLiteral("^PRIMARY_RGBA_([0-9]+)$"));
    for (const QString &key : {
             QStringLiteral("PRIMARY_RGBA_8"), QStringLiteral("PRIMARY_RGBA_10"),
             QStringLiteral("PRIMARY_RGBA_12"), QStringLiteral("PRIMARY_RGBA_15"),
             QStringLiteral("PRIMARY_RGBA_16"), QStringLiteral("PRIMARY_RGBA_18"),
             QStringLiteral("PRIMARY_RGBA_20"), QStringLiteral("PRIMARY_RGBA_26"),
             QStringLiteral("PRIMARY_RGBA_30"), QStringLiteral("PRIMARY_RGBA_31"),
             QStringLiteral("PRIMARY_RGBA_38"), QStringLiteral("PRIMARY_RGBA_40"),
             QStringLiteral("PRIMARY_RGBA_51"), QStringLiteral("PRIMARY_RGBA_64"),
             QStringLiteral("PRIMARY_RGBA_102")}) {
        const QRegularExpressionMatch m = alphaRe.match(key);
        const int alpha = m.hasMatch() ? m.captured(1).toInt() : 18;
        p[key] = QStringLiteral("rgba(%1, %2, %3, %4)")
                     .arg(primary.red())
                     .arg(primary.green())
                     .arg(primary.blue())
                     .arg(alpha);
    }
    p[QStringLiteral("INFO_RGBA_20")] = QStringLiteral("rgba(37, 99, 235, 20)");
    p[QStringLiteral("INFO_RGBA_51")] = QStringLiteral("rgba(37, 99, 235, 51)");
    p[QStringLiteral("DANGER_RGBA_38")] = QStringLiteral("rgba(220, 38, 38, 38)");
    p[QStringLiteral("WARNING_RGBA_26")] = QStringLiteral("rgba(217, 119, 6, 26)");
    p[QStringLiteral("BLACK_RGBA_31")] = QStringLiteral("rgba(0, 0, 0, 31)");
    p[QStringLiteral("BLACK_RGBA_64")] = QStringLiteral("rgba(0, 0, 0, 64)");
    p[QStringLiteral("WHITE_RGBA_30")] = QStringLiteral("rgba(255, 255, 255, 30)");
    // 带小数的透明度占位符（@BLACK_RGBA_0.06@ 这类，Qt 解析器碰到没替换掉的就整段丢弃）
    p[QStringLiteral("BLACK_RGBA_0.06")] = QStringLiteral("rgba(0, 0, 0, 15)");
    p[QStringLiteral("BLACK_RGBA_0.12")] = QStringLiteral("rgba(0, 0, 0, 31)");
    p[QStringLiteral("BLACK_RGBA_0.13")] = QStringLiteral("rgba(0, 0, 0, 33)");
    p[QStringLiteral("BLACK_RGBA_0.18")] = QStringLiteral("rgba(0, 0, 0, 46)");
    p[QStringLiteral("BLACK_RGBA_0.25")] = QStringLiteral("rgba(0, 0, 0, 64)");
    p[QStringLiteral("BLACK_RGBA_0.32")] = QStringLiteral("rgba(0, 0, 0, 82)");
    p[QStringLiteral("LINK_RGBA_0.10")] = QStringLiteral("rgba(37, 99, 235, 26)");
    return p;
}

/** 把真实 QSS 的占位符换成调色板里的颜色 */
QString renderStyleSheet(bool dark)
{
    QFile file(QStringLiteral(":/styles/style.qss"));
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    QString qss = QString::fromUtf8(file.readAll());

    const QHash<QString, QString> colors = palette(dark);
    static const QRegularExpression tokenRe(QStringLiteral("@([A-Z0-9_.]+)@"));
    QString out;
    out.reserve(qss.size());
    int last = 0;
    auto it = tokenRe.globalMatch(qss);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += qss.mid(last, m.capturedStart() - last);
        out += colors.value(m.captured(1), dark ? QStringLiteral("#6B7280")
                                                : QStringLiteral("#9CA3AF"));
        last = m.capturedEnd();
    }
    out += qss.mid(last);
    return out;
}

void shoot(const QString &outDir, const QString &name, bool dark)
{
    ThemeManager::setProbeDark(dark);
    qApp->setStyleSheet(renderStyleSheet(dark));

    RustEditionPage page;
    page.resize(1180, 980);
    page.showSection(RustEditionPage::Section::Builds);
    page.show();
    page.refresh();   // 走一遍真实的刷新：运行时探测、版本清单、26.3 目录识别
    QApplication::processEvents();
    QApplication::processEvents();

    const QString path = outDir + QLatin1Char('/') + name;
    if (page.grab().save(path))
        QTextStream(stdout) << "saved " << path << Qt::endl;
    else
        QTextStream(stderr) << "failed " << path << Qt::endl;
}

// ── 真的点一次「安装」：走页面的安装按钮，真实下载、真实建实例 ──
bool runInstall(const QString &outDir)
{
    QTextStream out(stdout);
    ThemeManager::setProbeDark(false);
    qApp->setStyleSheet(renderStyleSheet(false));

    RustEditionPage page;
    page.resize(1180, 1000);
    page.showSection(RustEditionPage::Section::Builds);
    page.show();
    page.refresh();

    auto *buildCombo = page.findChild<QComboBox *>(QStringLiteral("rustInstallBuildCombo"));
    auto *gameCombo = page.findChild<QComboBox *>(QStringLiteral("rustInstallGameVersionCombo"));
    auto *nameEdit = page.findChild<QLineEdit *>(QStringLiteral("loaderInstanceNameEdit"));
    auto *installBtn = page.findChild<QPushButton *>(QStringLiteral("installButton"));
    if (!buildCombo || !gameCombo || !nameEdit || !installBtn) {
        out << "控件没找到：combo=" << (buildCombo != nullptr) << " game=" << (gameCombo != nullptr)
            << " name=" << (nameEdit != nullptr) << " btn=" << (installBtn != nullptr) << Qt::endl;
        return false;
    }
    out << "我的世界游戏版本下拉：" << gameCombo->currentText() << Qt::endl;

    // 等版本清单（页面 refresh 会去拉官方目录）
    QElapsedTimer waitCatalog;
    waitCatalog.start();
    while (buildCombo->currentData().toString().isEmpty() && waitCatalog.elapsed() < 60000) {
        QApplication::processEvents();
        QThread::msleep(100);
    }
    out << "版本下拉共 " << buildCombo->count() << " 项，当前：" << buildCombo->currentText() << Qt::endl;
    out << "实例名称：" << nameEdit->text() << " · 安装按钮可用：" << installBtn->isEnabled() << Qt::endl;
    if (buildCombo->currentData().toString().isEmpty()) {
        out << "版本清单没读到，无法继续" << Qt::endl;
        return false;
    }

    installBtn->click();
    QApplication::processEvents();
    page.grab().save(outDir + QStringLiteral("/rust_install_running_start.png"));

    // 盯任务进度，顺便在几个进度点截一张图
    DownloadTaskManager *tasks = DownloadTaskManager::instance();
    QString taskId;
    for (const DownloadTask &task : tasks->getAllTasks()) {
        if (task.type == TaskType::RustInstall)
            taskId = task.taskId;
    }
    out << "任务：" << taskId << Qt::endl;
    if (taskId.isEmpty())
        return false;

    int lastBucket = -1;
    QElapsedTimer runTimer;
    runTimer.start();
    while (runTimer.elapsed() < 45 * 60 * 1000) {
        QApplication::processEvents();
        const DownloadTask task = tasks->getTaskCopy(taskId);
        const int bucket = task.progress / 10;
        if (bucket != lastBucket) {
            lastBucket = bucket;
            out << "进度 " << task.progress << "% · " << task.statusMessage << " · "
                << task.currentStep << Qt::endl;
            const QString shot = outDir
                                 + QStringLiteral("/rust_install_running_%1.png").arg(task.progress);
            page.grab().save(shot);
        }
        if (task.status == DownloadTaskStatus::Completed
            || task.status == DownloadTaskStatus::Failed
            || task.status == DownloadTaskStatus::Cancelled) {
            out << "任务结束：状态 " << static_cast<int>(task.status) << " · " << task.statusMessage
                << Qt::endl;
            break;
        }
        QThread::msleep(200);
    }

    const DownloadTask finalTask = tasks->getTaskCopy(taskId);
    page.grab().save(outDir + QStringLiteral("/rust_install_running_done.png"));
    const bool ok = finalTask.status == DownloadTaskStatus::Completed;
    out << (ok ? "安装成功" : "安装未完成") << "：" << finalTask.statusMessage << Qt::endl;
    return ok;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPixelSize(14);
    app.setFont(font);

    QString outDir = QDir::currentPath();
    QString mode = QStringLiteral("shot");
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--install"))
            mode = QStringLiteral("install");
        else if (!arg.startsWith(QLatin1String("--")))
            outDir = arg;
    }
    QDir().mkpath(outDir);

    if (mode == QStringLiteral("install"))
        return runInstall(outDir) ? 0 : 1;

    shoot(outDir, QStringLiteral("rust_install_light.png"), false);
    shoot(outDir, QStringLiteral("rust_install_dark.png"), true);
    return 0;
}
