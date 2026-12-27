/**
 * @file   RustInstanceLogPage.cpp
 * @brief  Rust 版实例的日志与诊断页实现（版式对齐 Java 版 InstanceLogPage）
 * @author BlockBox Team
 * @date   2026-12-18
 */
#include "RustInstanceLogPage.h"

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabBar>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>

#include "components/NotificationManager.h"
#include "utils/horizon/HorizonAndroidApp.h"
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonPaths.h"

RustInstanceLogPage::RustInstanceLogPage(QWidget *parent)
    : QWidget(parent)
{
    m_outerLayout = new QVBoxLayout(this);
    m_outerLayout->setContentsMargins(24, 16, 24, 16);
    m_outerLayout->setSpacing(12);

    // 第一行：日志类型标签 + 行数（和 Java 版日志页同一套头部，按钮另起一行以适配窄窗）
    QHBoxLayout *tabRow = new QHBoxLayout();
    tabRow->setContentsMargins(0, 0, 0, 0);
    tabRow->setSpacing(10);

    m_tabBar = new QTabBar(this);
    m_tabBar->setObjectName(QStringLiteral("instanceLogTabBar"));
    m_tabBar->addTab(tr("游戏日志"));
    m_tabBar->addTab(tr("启动日志"));
    tabRow->addWidget(m_tabBar);
    tabRow->addStretch();

    m_lineCountLabel = new QLabel(this);
    m_lineCountLabel->setObjectName(QStringLiteral("logLineCountLabel"));
    tabRow->addWidget(m_lineCountLabel);
    m_outerLayout->addLayout(tabRow);

    // 第二行：操作按钮
    QHBoxLayout *actionRow = new QHBoxLayout();
    actionRow->setContentsMargins(0, 0, 0, 0);
    actionRow->setSpacing(6);

    auto makeBtn = [&](const QString &text, const QString &objectName) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setObjectName(objectName);
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };

    QPushButton *refreshBtn = makeBtn(tr("刷新"), QStringLiteral("browseBtn"));
    connect(refreshBtn, &QPushButton::clicked, this, &RustInstanceLogPage::refresh);
    actionRow->addWidget(refreshBtn);

    QPushButton *openLogDirBtn = makeBtn(tr("打开日志文件夹"), QStringLiteral("browseBtn"));
    connect(openLogDirBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        const QString dir = HorizonPaths::logsDir(m_instanceId);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    actionRow->addWidget(openLogDirBtn);

    QPushButton *openCrashDirBtn = makeBtn(tr("崩溃报告"), QStringLiteral("browseBtn"));
    connect(openCrashDirBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        const QString dir = HorizonPaths::crashReportsDir(m_instanceId);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    actionRow->addWidget(openCrashDirBtn);

    QPushButton *diagBtn = makeBtn(tr("复制诊断"), QStringLiteral("browseBtn"));
    connect(diagBtn, &QPushButton::clicked, this, &RustInstanceLogPage::copyDiagnostics);
    actionRow->addWidget(diagBtn);
    actionRow->addStretch();
    m_outerLayout->addLayout(actionRow);

    m_crashLabel = new QLabel(this);
    m_crashLabel->setWordWrap(true);
    m_crashLabel->setStyleSheet(QStringLiteral("color:#EF4444;"));
    m_crashLabel->hide();
    m_outerLayout->addWidget(m_crashLabel);

    m_stack = new QStackedWidget(this);
    const QFont logFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    auto makeView = [&]() {
        QPlainTextEdit *view = new QPlainTextEdit(m_stack);
        view->setObjectName(QStringLiteral("instanceLogTextEdit"));
        view->setReadOnly(true);
        view->setLineWrapMode(QPlainTextEdit::NoWrap);
        view->setFont(logFont);
        view->setPlaceholderText(tr("这个实例还没有日志，启动一次游戏后再来看看。"));
        return view;
    };
    m_gameLogView = makeView();
    m_launchLogView = makeView();
    m_stack->addWidget(m_gameLogView);
    m_stack->addWidget(m_launchLogView);
    m_outerLayout->addWidget(m_stack, 1);

    connect(m_tabBar, &QTabBar::currentChanged, this, &RustInstanceLogPage::onTabChanged);
    onTabChanged(0);
}

void RustInstanceLogPage::setCompactMode(bool compact)
{
    m_compact = compact;
    if (m_outerLayout) {
        m_outerLayout->setContentsMargins(compact ? 10 : 24, compact ? 8 : 16,
                                          compact ? 10 : 24, compact ? 8 : 16);
    }
}

QString RustInstanceLogPage::readLogFile(const QString &path, int maxLines) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QString();
    QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    if (lines.size() > maxLines)
        lines = lines.mid(lines.size() - maxLines);
    return lines.join(QLatin1Char('\n'));
}

void RustInstanceLogPage::setInstanceId(const QString &instanceId)
{
    if (m_instanceId == instanceId)
        return;
    m_instanceId = instanceId;
    refresh();
}

void RustInstanceLogPage::onTabChanged(int index)
{
    if (m_stack)
        m_stack->setCurrentIndex(index);
    updateLineCount();
}

void RustInstanceLogPage::updateLineCount()
{
    if (!m_lineCountLabel)
        return;
    QPlainTextEdit *view = (m_tabBar && m_tabBar->currentIndex() == 1) ? m_launchLogView
                                                                       : m_gameLogView;
    const int lines = view ? view->document()->blockCount() : 0;
    m_lineCountLabel->setText(tr("%1 行").arg(lines));
}

void RustInstanceLogPage::refresh()
{
    if (!m_gameLogView || !m_launchLogView)
        return;
    if (m_instanceId.isEmpty()) {
        m_gameLog.clear();
        m_launchLog.clear();
        m_crashLabel->hide();
    } else {
        const QString crash = HorizonHealth::newestCrashReason(m_instanceId);
        if (crash.isEmpty()) {
            m_crashLabel->hide();
        } else {
            m_crashLabel->setText(tr("最近一次崩溃：%1").arg(crash));
            m_crashLabel->show();
        }

        m_gameLog = HorizonHealth::latestLogTail(m_instanceId, 600);
        if (HorizonAndroidApp::isAndroidRuntime()) {
            // Starling 启动器的日志在私有目录 launcher/logs；游戏日志仍在实例的 logs 下。
            m_launchLog = readLogFile(HorizonAndroidApp::privateFolder()
                                          + QStringLiteral("/launcher/logs/latest.log"),
                                      600);
        } else {
            m_launchLog = readLogFile(HorizonPaths::logsDir(m_instanceId)
                                          + QStringLiteral("/blockbox-horizon.log"),
                                      600);
        }
    }
    applyFilterToViews();
}

void RustInstanceLogPage::applyPageFilter(const QString &query)
{
    m_filterQuery = query.trimmed();
    applyFilterToViews();
}

void RustInstanceLogPage::applyFilterToViews()
{
    auto filtered = [this](const QString &text) {
        if (m_filterQuery.isEmpty())
            return text;
        QStringList kept;
        for (const QString &line : text.split(QLatin1Char('\n'))) {
            if (line.contains(m_filterQuery, Qt::CaseInsensitive))
                kept << line;
        }
        return kept.join(QLatin1Char('\n'));
    };
    if (m_gameLogView) {
        m_gameLogView->setPlainText(filtered(m_gameLog));
        m_gameLogView->moveCursor(QTextCursor::End);
    }
    if (m_launchLogView) {
        m_launchLogView->setPlainText(filtered(m_launchLog));
        m_launchLogView->moveCursor(QTextCursor::End);
    }
    updateLineCount();
}

void RustInstanceLogPage::copyDiagnostics()
{
    if (m_instanceId.isEmpty())
        return;
    QApplication::clipboard()->setText(HorizonHealth::diagnostics(m_instanceId));
    NotificationManager::showSuccess(this, tr("诊断信息已复制，可以直接粘贴给开发者。"));
}
