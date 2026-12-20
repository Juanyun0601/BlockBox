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
#include "utils/horizon/HorizonHealth.h"
#include "utils/horizon/HorizonPaths.h"

RustInstanceLogPage::RustInstanceLogPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 16, 24, 16);
    outer->setSpacing(12);

    // 标签栏 + 操作按钮（和 Java 版日志页同一条头部）
    QHBoxLayout *header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(10);

    m_tabBar = new QTabBar(this);
    m_tabBar->setObjectName(QStringLiteral("instanceLogTabBar"));
    m_tabBar->addTab(tr("游戏日志"));
    m_tabBar->addTab(tr("启动日志"));
    header->addWidget(m_tabBar);
    header->addStretch();

    m_lineCountLabel = new QLabel(this);
    m_lineCountLabel->setObjectName(QStringLiteral("logLineCountLabel"));
    header->addWidget(m_lineCountLabel);

    auto makeBtn = [&](const QString &text, const QString &objectName) {
        QPushButton *btn = new QPushButton(text, this);
        btn->setObjectName(objectName);
        btn->setCursor(Qt::PointingHandCursor);
        return btn;
    };

    QPushButton *refreshBtn = makeBtn(tr("刷新"), QStringLiteral("browseBtn"));
    connect(refreshBtn, &QPushButton::clicked, this, &RustInstanceLogPage::refresh);
    header->addWidget(refreshBtn);

    QPushButton *openLogDirBtn = makeBtn(tr("打开日志文件夹"), QStringLiteral("browseBtn"));
    connect(openLogDirBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        const QString dir = HorizonPaths::logsDir(m_instanceId);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    header->addWidget(openLogDirBtn);

    QPushButton *openCrashDirBtn = makeBtn(tr("崩溃报告"), QStringLiteral("browseBtn"));
    connect(openCrashDirBtn, &QPushButton::clicked, this, [this]() {
        if (m_instanceId.isEmpty())
            return;
        const QString dir = HorizonPaths::crashReportsDir(m_instanceId);
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    header->addWidget(openCrashDirBtn);

    QPushButton *diagBtn = makeBtn(tr("复制诊断"), QStringLiteral("browseBtn"));
    connect(diagBtn, &QPushButton::clicked, this, &RustInstanceLogPage::copyDiagnostics);
    header->addWidget(diagBtn);

    outer->addLayout(header);

    m_crashLabel = new QLabel(this);
    m_crashLabel->setWordWrap(true);
    m_crashLabel->setStyleSheet(QStringLiteral("color:#EF4444;"));
    m_crashLabel->hide();
    outer->addWidget(m_crashLabel);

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
    outer->addWidget(m_stack, 1);

    connect(m_tabBar, &QTabBar::currentChanged, this, &RustInstanceLogPage::onTabChanged);
    onTabChanged(0);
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
        m_launchLog = readLogFile(HorizonPaths::logsDir(m_instanceId)
                                      + QStringLiteral("/blockbox-horizon.log"),
                                  600);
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
