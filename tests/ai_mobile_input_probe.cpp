/**
 * @file   ai_mobile_input_probe.cpp
 * @brief  手机端 AI 助手页底部输入区视觉探针
 *
 * 手机端 AI 页不再把输入卡片收进弹窗，而是像电脑端一样贴在页面底部，
 * 工具行在窄屏下拆成两行（选择框一行、图标一行）。本探针按手机上的
 * 实际可用宽度（侧边栏 76px 后的内容区）复刻这套控件树与 objectName，
 * 加载真实 style.qss（token 解析后）渲染截图，确认不溢出、不挤压：
 *   ai_mobile_input_wide.png   手机横屏可用宽（约 578px）
 *   ai_mobile_input_narrow.png 更窄的安全余量（约 480px）
 *   ai_mobile_input_dark.png   深色主题
 */
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include <cstdio>

namespace {

// 与 ThemeManager::buildTokenTable 一致的浅/深主题 token 表
QString resolveTokens(QString style, bool dark)
{
    struct KV { const char *k; const char *v; };
    const char *primary = "#2E7D32";

    QVector<KV> t;
    if (!dark) {
        t = {
            {"@BG_BASE@", "#f5f5f5"}, {"@BG_CARD@", "#ffffff"},
            {"@BG_CONTENT@", "#fafafa"}, {"@BG_MUTED@", "#f8f9fa"},
            {"@BG_HOVER@", "#eaeaea"}, {"@BG_PRESSED@", "#e0e0e0"},
            {"@BG_TRACK@", "#e8e8e8"}, {"@BG_TAB@", "#f0f0f0"},
            {"@BG_DISABLED@", "#d5d7db"}, {"@BG_MSG@", "#edf0f4"},
            {"@BORDER@", "#e8eaed"}, {"@BORDER_STRONG@", "#dadce0"},
            {"@BORDER_HOVER@", "#bdbdbd"}, {"@BORDER_DASHED@", "#c4c7c5"},
            {"@BORDER_DISABLED@", "#b0b0b0"}, {"@BORDER_LIGHT@", "#f0f1f3"},
            {"@TEXT_SECONDARY@", "#666666"}, {"@TEXT_TERTIARY@", "#888888"},
            {"@TEXT_DISABLED@", "#bbbbbb"}, {"@TEXT_PRIMARY@", "#333333"},
            {"@PRIMARY_BG@", "#e8f5e9"}, {"@TEXT_ACCENT@", "#1b5e20"},
            {"@BG_GLASS@", "rgba(255, 255, 255, 0.65)"},
            {"@BLACK_RGBA_0.06@", "rgba(0, 0, 0, 0.06)"},
            {"@BLACK_RGBA_0.13@", "rgba(0, 0, 0, 0.13)"},
            {"@BLACK_RGBA_0.25@", "rgba(0, 0, 0, 0.25)"},
        };
    } else {
        t = {
            {"@BG_BASE@", "#1a1a1a"}, {"@BG_CARD@", "#2d2d2d"},
            {"@BG_CONTENT@", "#1f1f1f"}, {"@BG_MUTED@", "#2d2d2d"},
            {"@BG_HOVER@", "#3d3d3d"}, {"@BG_PRESSED@", "#4a4a4a"},
            {"@BG_TRACK@", "#4a4a4a"}, {"@BG_TAB@", "#252525"},
            {"@BG_DISABLED@", "#3d3d3d"}, {"@BG_MSG@", "#1a1a1a"},
            {"@BORDER@", "#3a3a3a"}, {"@BORDER_STRONG@", "#3a3a3a"},
            {"@BORDER_HOVER@", "#444444"}, {"@BORDER_DASHED@", "#555555"},
            {"@BORDER_DISABLED@", "#444444"}, {"@BORDER_LIGHT@", "#444444"},
            {"@TEXT_SECONDARY@", "#b0b0b0"}, {"@TEXT_TERTIARY@", "#808080"},
            {"@TEXT_DISABLED@", "#808080"}, {"@TEXT_PRIMARY@", "#e6e6e6"},
            {"@PRIMARY_BG@", "#2d4d2d"}, {"@TEXT_ACCENT@", "#66bb6a"},
            {"@BG_GLASS@", "rgba(32, 32, 32, 0.86)"},
            {"@BLACK_RGBA_0.06@", "rgba(255, 255, 255, 0.08)"},
            {"@BLACK_RGBA_0.13@", "rgba(255, 255, 255, 0.15)"},
            {"@BLACK_RGBA_0.25@", "rgba(255, 255, 255, 0.25)"},
        };
    }
    for (const auto &kv : t)
        style.replace(QLatin1String(kv.k), QLatin1String(kv.v));

    const QColor pc{QLatin1String(primary)};
    const auto rgba = [&](const QString &a) {
        return QStringLiteral("rgba(%1, %2, %3, %4)")
            .arg(pc.red()).arg(pc.green()).arg(pc.blue()).arg(a);
    };
    static const struct { const char *k; QString v; } dyn[] = {
        {"@PRIMARY@", pc.name()},
        {"@PRIMARY_HOVER@", pc.darker(110).name()},
        {"@PRIMARY_PRESSED@", pc.darker(125).name()},
        {"@PRIMARY_BG@", dark ? QStringLiteral("#2d4d2d")
                               : pc.lighter(180).name()},
        {"@PRIMARY_RGBA_12@", rgba(QStringLiteral("12"))},
        {"@PRIMARY_RGBA_20@", rgba(QStringLiteral("0.2"))},
        {"@PRIMARY_RGBA_38@", rgba(QStringLiteral("38"))},
        {"@TEXT_ON_PRIMARY@", QStringLiteral("#ffffff")},
        {"@SUCCESS@", QStringLiteral("#10B981")},
        {"@WARNING_TEXT@", QStringLiteral("#e65100")},
        {"@WARNING_TEXT_DARK@", QStringLiteral("#856404")},
    };
    for (const auto &kv : dyn)
        style.replace(QLatin1String(kv.k), kv.v);

    static const QRegularExpression re(QStringLiteral("@([A-Z0-9_.]+)@"));
    style.replace(re, QStringLiteral("#ececec"));
    return style;
}

/**
 * 复刻 AiChatPage::rebuildToolsRows 的窄屏分支：
 * 第一行四个选择框（96/92/86/92），第二行图标 + 发送（与电脑端同一套图标）
 */
QWidget *buildInputPanel(QWidget *parent)
{
    auto *panel = new QWidget(parent);
    panel->setObjectName(QStringLiteral("aiChatInputPanel"));

    auto *inputLayout = new QVBoxLayout(panel);
    inputLayout->setContentsMargins(16, 10, 16, 14);
    inputLayout->setSpacing(8);

    auto *chips = new QWidget(panel);
    chips->setObjectName(QStringLiteral("aiChatRefChipsWidget"));
    auto *chipsLayout = new QHBoxLayout(chips);
    chipsLayout->setContentsMargins(0, 0, 0, 0);
    chipsLayout->setSpacing(6);
    chipsLayout->addStretch();
    chips->setVisible(false);
    inputLayout->addWidget(chips);

    auto *inputBox = new QFrame(panel);
    inputBox->setObjectName(QStringLiteral("aiChatInputBox"));
    auto *ibl = new QVBoxLayout(inputBox);
    ibl->setContentsMargins(12, 8, 8, 8);
    ibl->setSpacing(4);

    auto *edit = new QTextEdit(inputBox);
    edit->setObjectName(QStringLiteral("aiChatInputEdit"));
    edit->setPlaceholderText(QStringLiteral("输入消息，问问 AI"));
    edit->setMaximumHeight(100);
    edit->setAcceptRichText(false);
    edit->setFrameShape(QFrame::NoFrame);
    ibl->addWidget(edit);

    auto *tools = new QWidget(inputBox);
    tools->setObjectName(QStringLiteral("aiChatToolsArea"));
    auto *toolsOuter = new QVBoxLayout(tools);
    toolsOuter->setContentsMargins(0, 0, 0, 0);
    toolsOuter->setSpacing(2);

    auto *selectors = new QHBoxLayout();
    selectors->setSpacing(6);

    // 与 AiChatPage::rebuildToolsRows 的手机端分支一致：
    // 最小宽度 + 按比例拉伸（3:2:2:2），多余空间由尾部 stretch 与四个选择框分摊
    const auto relax = [](QWidget *w, int minWidth) {
        w->setMinimumWidth(minWidth);
        w->setMaximumWidth(QWIDGETSIZE_MAX);
        w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    };

    auto *modelBtn = new QPushButton(QStringLiteral("DeepSeek Chat"), tools);
    modelBtn->setObjectName(QStringLiteral("aiChatModelBtn"));
    modelBtn->setFlat(true);
    modelBtn->setFixedHeight(28);
    relax(modelBtn, 96);
    selectors->addWidget(modelBtn, 3);

    auto *wsBtn = new QPushButton(QStringLiteral("工作区: 不选"), tools);
    wsBtn->setObjectName(QStringLiteral("aiChatWorkspaceBtn"));
    wsBtn->setFlat(true);
    wsBtn->setFixedHeight(28);
    relax(wsBtn, 92);
    selectors->addWidget(wsBtn, 2);

    auto *effort = new QComboBox(tools);
    effort->setObjectName(QStringLiteral("aiChatThinkingEffortCombo"));
    effort->addItems({QStringLiteral("思考: 关闭"), QStringLiteral("思考: 低"),
                      QStringLiteral("思考: 中"), QStringLiteral("思考: 高")});
    effort->setCurrentIndex(2);
    effort->setFixedHeight(28);
    relax(effort, 86);
    selectors->addWidget(effort, 2);

    auto *perm = new QComboBox(tools);
    perm->setObjectName(QStringLiteral("aiChatPermissionCombo"));
    perm->addItems({QStringLiteral("权限: 全部确认"), QStringLiteral("权限: 关键确认"),
                    QStringLiteral("权限: 完全访问")});
    perm->setCurrentIndex(0);
    perm->setFixedHeight(28);
    relax(perm, 92);
    selectors->addWidget(perm, 3);

    toolsOuter->addLayout(selectors);

    auto *icons = new QHBoxLayout();
    icons->setSpacing(2);
    icons->addStretch();
    const char *iconTexts[] = {"引", "优", "词", "技"};
    for (const char *text : iconTexts) {
        auto *b = new QPushButton(QLatin1String(text), tools);
        b->setObjectName(QStringLiteral("aiChatToolIconBtn"));
        b->setFlat(true);
        b->setFixedSize(30, 30);
        icons->addWidget(b);
    }
    auto *sendBtn = new QPushButton(tools);
    sendBtn->setObjectName(QStringLiteral("aiChatSendBtn"));
    sendBtn->setFixedSize(32, 32);
    icons->addWidget(sendBtn, 0, Qt::AlignVCenter);
    toolsOuter->addLayout(icons);

    ibl->addWidget(tools);
    inputLayout->addWidget(inputBox);
    return panel;
}

QWidget *makeWindowContent(QWidget *parent)
{
    auto *root = new QWidget(parent);
    auto *v = new QVBoxLayout(root);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);

    auto *msgArea = new QScrollArea(root);
    msgArea->setObjectName(QStringLiteral("aiChatMessageArea"));
    msgArea->setWidgetResizable(true);
    msgArea->setFrameShape(QFrame::NoFrame);
    auto *msg = new QWidget;
    auto *ml = new QVBoxLayout(msg);
    ml->setContentsMargins(16, 16, 16, 16);
    auto *bubble = new QFrame;
    bubble->setObjectName(QStringLiteral("aiChatAiBubble"));
    bubble->setMinimumHeight(50);
    ml->addWidget(bubble);
    ml->addStretch();
    msgArea->setWidget(msg);
    v->addWidget(msgArea, 1);

    v->addWidget(buildInputPanel(root));
    return root;
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    QFile f(QStringLiteral("D:/BlockBox/C-BlockBox/styles/style.qss"));
    if (!f.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "cannot open style.qss\n");
        return 2;
    }
    const QString raw = QString::fromUtf8(f.readAll());

    struct Shot { const char *name; int width; bool dark; };
    const Shot shots[] = {
        {"ai_mobile_input_wide.png", 578, false},
        {"ai_mobile_input_narrow.png", 480, false},
        {"ai_mobile_input_dark.png", 578, true},
    };

    for (const Shot &s : shots) {
        qApp->setStyleSheet(resolveTokens(raw, s.dark));

        QWidget win;
        win.setFixedSize(s.width, 320);
        auto *rootLayout = new QVBoxLayout(&win);
        rootLayout->setContentsMargins(0, 0, 0, 0);
        rootLayout->addWidget(makeWindowContent(&win));

        win.show();
        app.processEvents();

        // 溢出检测：输入卡片与工具行的实际宽度不能超过窗口
        const int boxW = win.findChild<QFrame *>(QStringLiteral("aiChatInputBox"))->width();
        const int toolsW = win.findChild<QWidget *>(QStringLiteral("aiChatToolsArea"))->sizeHint().width();
        std::fprintf(stderr, "[fit] win=%d inputBox=%d toolsHint=%d\n", s.width, boxW, toolsW);

        const QString out = QStringLiteral("D:/BlockBox/_out/") + QLatin1String(s.name);
        const bool ok = win.grab().save(out);
        std::fprintf(stderr, "[%s] %s\n", ok ? "ok" : "FAIL", qUtf8Printable(out));
        win.close();
    }

    QTimer::singleShot(100, &app, &QCoreApplication::quit);
    return app.exec();
}
