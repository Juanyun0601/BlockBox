/**
 * @file   OnboardingWizard.cpp
 * @brief  新手引导页面实现（首次运行 7 步配置，整页展示）
 * @author BlockBox Team
 * @date   2026-08-13
 *
 * 步骤：
 *   0. 语言设置（多语言页面，选定语言前展示多语提示）
 *   1. 使用协议（阅读并勾选同意后才能继续；不同意无法进下一步，也不能跳过引导）
 *   2. 下载源选择【仅选择繁體中文时出现，由用户决定官方源 / BMCL 镜像源】
 *   3. 引导方式（手动填写 / 从现有启动器导入 / 跳过）
 *   4. 分支 A：导入启动器
 *      桌面：PCL / PCL CE、HMCL、MultiMC、BaKa XL
 *      安卓：FCL、Zalith Launcher 2（ZL2）、PojavLauncher、本机其他游戏目录
 *      分支 B：账户管理（微软 / 离线 / 正版）
 *   5. Java 运行时管理（轻量扫描 + 官方下载入口）【仅手动填写】
 *   6. 实例文件夹管理（添加 / 默认）【仅手动填写】
 *   7. 样式设置（主题 / 背景 / 强调色）
 *   8. 登录方块盒子账户（左栏扫码 + 右栏登录卡：登录 / 注册 / 找回密码，
 *      与论坛账户页登录卡同款样式，可跳过）
 * 完成页：汇总本次引导完成的配置
 * 说明：从现有启动器导入时自动带回 Java 与实例文件夹，故跳过第 5、6 步。
 *   导入流程：语言 → 使用协议 → [下载源] → 引导方式 → 导入启动器 → 样式设置 → 登录账户 → 完成。
 *   安卓这套启动器的账户存在各自的应用私有目录里，系统不允许别的应用读取，
 *   所以安卓端导入只带游戏目录与版本，账户需要在方块盒子里重新登录。
 * 下载源联动：选择非中文（English / Español）时自动切到官方源；选择繁體中文时
 *   插入「下载源选择」步骤，由用户自行决定。
 *
 * 全部样式位于 styles/style.qss Section 50（obw 前缀 objectName），
 * 跟随全局主题（浅色 / 深色 / 强调色）实时刷新；登录步骤的登录卡复用
 * 论坛账户页的 fb 前缀样式，配色与那页保持一致。
 */

#include "OnboardingWizard.h"

#include "components/AppColorDialog.h"
#include "components/OutlinedLabel.h"
#include "MicrosoftLoginDialog.h"

#include "layouts/FlowLayout.h"

#include "utils/RuntimeDependencyManager.h"
#include "utils/MobileGraphicsSettings.h"
#include "utils/android/AndroidGraphicsLayer.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QFontMetrics>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QPalette>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPixmap>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSet>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

#include "components/CustomCheckBox.h"
#include "components/UserAgreementDialog.h"
#include "utils/BackgroundManager.h"
#include "utils/ForumAccountService.h"
#include "utils/GameLauncher.h"
#include "utils/JavaDownloader.h"
#include "utils/JavaScanWorker.h"
#include "utils/LauncherImporter.h"
#include "components/MigrationWizardDialog.h"
#include "utils/LanguageManager.h"
#include "utils/QrCode.h"
#include "utils/RuntimeDependencyManager.h"
#include "utils/SettingsManager.h"
#include "utils/ThemeManager.h"
#include "utils/AppVersion.h"

#include <QGraphicsOpacityEffect>
#include <QSysInfo>

namespace {
// Java 路径标签中间省略
class ObwJavaPathElideFilter : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if (event->type() == QEvent::Resize) {
            auto *label = qobject_cast<QLabel *>(obj);
            if (label && label->width() > 40) {
                const QString full = label->property("fullPath").toString();
                const QString elided = QFontMetrics(label->font())
                                           .elidedText(full, Qt::ElideMiddle,
                                                       label->width() - 4);
                if (elided != label->text())
                    label->setText(elided);
            }
        }
        return QObject::eventFilter(obj, event);
    }
};

/// 在下载目录里查找 bin/java(.exe)：解压后的目录层级由压缩包决定，逐层向下找
QString findJavaExecutableIn(const QString &dir)
{
    if (dir.isEmpty())
        return QString();

#ifdef Q_OS_WIN
    const QString javaName = QStringLiteral("java.exe");
#else
    const QString javaName = QStringLiteral("java");
#endif

    const QString direct = dir + QStringLiteral("/bin/") + javaName;
    if (QFileInfo(direct).isFile())
        return direct;

    const QFileInfoList children = QDir(dir).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &child : children) {
        const QString found = findJavaExecutableIn(child.absoluteFilePath());
        if (!found.isEmpty())
            return found;
    }
    return QString();
}

/// 中文环境优先走国内镜像，其余走官方源（与「设置 > Java 下载」的默认选择一致）
QString javaDownloadMirrorId()
{
    const LanguageManager::Language lang = LanguageManager::instance()->currentLanguage();
    return (lang == LanguageManager::Chinese || lang == LanguageManager::ChineseTraditional)
               ? QStringLiteral("tuna")
               : QStringLiteral("official");
}

/**
 * 手机端（Android / 鸿蒙）不摆「左栏扫码」：拿自己的屏幕扫自己的码没有意义，
 * 桌面端才需要手机来扫。与论坛账户页的登录卡保持同一套规则。
 */
#if defined(Q_OS_ANDROID) || defined(Q_OS_OHOS) || defined(Q_OS_HARMONY)
constexpr bool kObwMobileLoginPlatform = true;
#else
constexpr bool kObwMobileLoginPlatform = false;
#endif

/** 手机上显示的设备名：只报系统 + 软件 + 版本，不把主机名之类更私密的信息传出去 */
QString obwQrDeviceName()
{
    QString system = QSysInfo::prettyProductName().trimmed();
    if (system.isEmpty())
        system = QSysInfo::kernelType().trimmed();   // 精简发行版上可能拿不到完整产品名
    if (system.isEmpty())
        system = QObject::tr("电脑");
    return QObject::tr("%1 · 方块盒子 %2").arg(system, AppVersion::current());
}

/**
 * 登录卡的表单字段：标签在上，控件在下（对照论坛账户页登录卡的同款字段）
 * @param headerExtra 可选：与标签同一行、靠右的小控件（密码栏的「忘记密码？」）
 */
QWidget *obwLoginField(const QString &labelText, QWidget *editor, QWidget *parent,
                       QWidget *headerExtra = nullptr)
{
    auto *field = new QWidget(parent);
    auto *layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *label = new QLabel(labelText, field);
    label->setObjectName(QStringLiteral("fbFieldLabel"));
    if (headerExtra) {
        auto *headerRow = new QHBoxLayout();
        headerRow->setContentsMargins(0, 0, 0, 0);
        headerRow->setSpacing(8);
        headerRow->addWidget(label);
        headerRow->addStretch(1);
        headerRow->addWidget(headerExtra);
        layout->addLayout(headerRow);
    } else {
        layout->addWidget(label);
    }
    layout->addWidget(editor);
    return field;
}

/**
 * 登录卡里按主题切换显隐的字段块：上边距放在自己身上，
 * 隐藏时不会在卡片里多留一段空白（与论坛账户页登录卡一致）。
 */
QWidget *obwLoginFieldBlock(QWidget *parent, QWidget *content, int topMargin = 12)
{
    auto *block = new QWidget(parent);
    auto *layout = new QVBoxLayout(block);
    layout->setContentsMargins(0, topMargin, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(content);
    return block;
}

/**
 * 注册密码强度的粗算（与论坛账户页登录卡同一套规则）：
 * 长度打底、字符种类加成；太短 / 单字符重复 / 连续递增 / 常见弱口令直接判弱。
 * 返回 0（空）/ 1 弱 / 2 一般 / 3 强 / 4 很强。
 */
int obwLoginPasswordScore(const QString &password, const QString &username)
{
    if (password.isEmpty())
        return 0;

    const int length = password.size();
    int lower = 0;
    int upper = 0;
    int digit = 0;
    int symbol = 0;
    for (const QChar ch : password) {
        if (ch.isLower())
            ++lower;
        else if (ch.isUpper())
            ++upper;
        else if (ch.isDigit())
            ++digit;
        else
            ++symbol;
    }
    const int classes = (lower > 0 ? 1 : 0) + (upper > 0 ? 1 : 0) + (digit > 0 ? 1 : 0)
                        + (symbol > 0 ? 1 : 0);

    // 同一个字符复制到底（aaaaaa）或整段等步长（123456 / abcdef）：再长也是白搭
    if (length < 6)
        return 1;
    bool repeated = true;
    for (int i = 1; i < length; ++i) {
        if (password.at(i) != password.at(0)) {
            repeated = false;
            break;
        }
    }
    bool uniformStep = true;
    const int step = int(password.at(1).unicode()) - int(password.at(0).unicode());
    for (int i = 2; i < length; ++i) {
        if (int(password.at(i).unicode()) - int(password.at(i - 1).unicode()) != step) {
            uniformStep = false;
            break;
        }
    }
    if (repeated || uniformStep)
        return 1;

    // 论坛上最常被撞库的那些
    static const QSet<QString> weakPasswords = {
        QStringLiteral("123456"),    QStringLiteral("1234567"),    QStringLiteral("12345678"),
        QStringLiteral("123456789"), QStringLiteral("111111"),     QStringLiteral("000000"),
        QStringLiteral("666666"),    QStringLiteral("888888"),     QStringLiteral("123123"),
        QStringLiteral("abc123"),    QStringLiteral("abc123456"),  QStringLiteral("a123456"),
        QStringLiteral("qwerty"),    QStringLiteral("qwertyuiop"), QStringLiteral("password"),
        QStringLiteral("passw0rd"),  QStringLiteral("admin"),      QStringLiteral("admin123"),
        QStringLiteral("iloveyou"),  QStringLiteral("woaini"),     QStringLiteral("woaini1314"),
        QStringLiteral("5201314"),   QStringLiteral("!@#$%^&*"),
    };
    if (weakPasswords.contains(password.toLower()))
        return 1;

    // 长度打底，字符种类往上加
    int score = 1;
    if (length >= 8)
        score = 2;
    if (length >= 12)
        score = 3;
    if (length >= 16)
        score = 4;
    if (classes >= 3)
        ++score;
    if (classes >= 4)
        ++score;
    // 只用一种字符（纯数字 / 纯小写）最多算一般
    if (classes == 1)
        score = qMin(score, 2);
    // 拿用户名当密码、或在密码里带着用户名：降一级
    const QString name = username.trimmed().toLower();
    if (name.size() >= 2 && password.toLower().contains(name))
        score = qMin(score, 2);

    return qBound(1, score, 4);
}

/**
 * 把扫码地址画成引导登录卡左栏用的二维码（与论坛账户页扫码栏同一套定制外观）：
 * 圆角模块 + 品牌渐变 + 中心方块徽标。圆角、徽标都控制在纠错余量内，扫码识别率不受影响。
 */
QPixmap obwLoginQrPixmap(const QString &scanUrl)
{
    // 显示尺寸 214，按两倍出图：高分屏上模块边缘、圆角和中间的徽标都清楚
    constexpr int kDisplaySize = 214;
    const int pixelSize = kDisplaySize * 2;

    QrCode::Style style;
    style.light = QColor(0xFF, 0xFF, 0xFF);
    // 白底深模块是扫码的硬要求，不跟随深色模式；主题色太浅时退回近黑
    const QColor accent(ThemeManager::instance()->currentThemeColor());
    const qreal luminance =
        0.2126 * accent.redF() + 0.7152 * accent.greenF() + 0.0722 * accent.blueF();
    style.dark = (accent.isValid() && luminance <= 0.42) ? accent : QColor(0x1A, 0x1A, 0x1A);
    // 渐变终点：主色压暗一档、色相往青绿偏一点，像有光从左上打过来
    QColor end = style.dark.darker(140);
    if (end.hue() >= 0)
        end.setHsv((end.hue() + 10) % 360, end.saturation(), end.value());
    style.dark2 = end;
    style.moduleRadius = 0.34;
    style.eyeRadius = 0.36;
    style.emblemModules = 7;

    QString error;
    const QImage image = QrCode::renderStyled(scanUrl, pixelSize, style, &error);
    if (image.isNull())
        return QPixmap();

    QPixmap pixmap = QPixmap::fromImage(image);
    pixmap.setDevicePixelRatio(double(pixelSize) / double(kDisplaySize));
    return pixmap;
}
} // namespace

OnboardingWizard::OnboardingWizard(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("OnboardingWizard"));
    // 独立页面：不再自己开窗，尺寸由主窗口页面栈决定（铺满内容区）
    // 当前语言为繁體中文时，引导中插入「下载源选择」步骤（切换语言重启后同样命中）。
    m_hasDlSourceStep = (LanguageManager::instance()->currentLanguage()
                         == LanguageManager::ChineseTraditional);
    initUI();
}

/* ============================================================
 * UI 骨架：页面容器（stepper + stack + footer）
 * ============================================================ */
void OnboardingWizard::initUI()
{
    // 页面主容器：铺满内容区（小屏时由中间的滚动区兜底，不再把整页撑出屏幕）
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("OnboardingWizardCard"));
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    card->setMinimumSize(0, 0);

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(0);

    buildStepper(card);                    // 步骤条（页首不再放标题）
    cardLayout->addWidget(m_stepperWidget, 0);

    m_stack = new QStackedWidget(card);
    m_stack->setObjectName(QStringLiteral("obwStack"));

    buildStep0();
    buildStepAgreement();
    buildStepDlSource();
    buildStep1();
    buildStep2Import();
    buildStep2Manual();
    buildStep3();
    buildStep4();
    buildStep5();
    buildStepLogin();
    buildDonePage();
    // 图形层页固定放在最后（stack 11）：它只在这一步才用到，放末尾不影响已有页序
    buildStepGraphics();

    // stack 页面顺序固定：0 语言 1 使用协议 2 下载源 3 引导 4 导入 5 账户 6 Java
    // 7 文件夹 8 样式 9 登录 10 完成 11 图形层（仅安卓）
    m_pages.clear();
    for (int i = 0; i < m_stack->count(); ++i)
        m_pages.append(m_stack->widget(i));

    // 中间步骤内容包进滚动区：手机上 0.6 缩放后卡片高度不足时，
    // 头部 / 步骤条 / 底部「上一步 / 下一步」始终固定可见，中间内容滚动查看，
    // 不再把底部按钮挤出屏幕（原 430 最小高度会让卡片内部最小高度超过屏幕）
    QScrollArea *stackScroll = new QScrollArea(card);
    stackScroll->setObjectName(QStringLiteral("obwStackScroll"));
    stackScroll->setWidgetResizable(true);
    stackScroll->setFrameShape(QFrame::NoFrame);
    stackScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    stackScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    stackScroll->setWidget(m_stack);
    cardLayout->addWidget(stackScroll, 1);

    QWidget *footer = buildFooter(card);
    cardLayout->addWidget(footer, 0);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->setSpacing(0);
    main->addWidget(card, 1);

    // 初始化状态
    m_currentStep = 0;
    showStep(0);
}

/* ============================================================
 * 步骤条（节点 + 连接线，整体水平居中，状态由 syncStepper 驱动）
 * ============================================================ */
void OnboardingWizard::buildStepper(QWidget *parent)
{
    m_stepperWidget = new QWidget(parent);
    m_stepperWidget->setObjectName(QStringLiteral("obwStepper"));
    // 圆点 34 + 间距 3 + 标签 ~18 ≈ 55，再加上下留白；过矮会把步骤文字裁掉。
    // 页首的标题行已去掉，这里多留一点上边距，避免步骤条贴着顶栏
    m_stepperWidget->setFixedHeight(86);

    QHBoxLayout *lay = new QHBoxLayout(m_stepperWidget);
    lay->setContentsMargins(32, 20, 32, 12);
    // 9 个节点后整条会更长：间距与连接线略收一点，1200 宽的最小窗口里也放得下
    lay->setSpacing(8);

    const QStringList labels = {
        tr("\u8BED\u8A00\u8BBE\u7F6E"),      // 语言设置
        tr("\u4F7F\u7528\u534F\u8BAE"),      // 使用协议
        tr("\u4E0B\u8F7D\u6E90"),            // 下载源（仅繁體中文显示）
        tr("\u5F15\u5BFC\u65B9\u5F0F"),      // 引导方式
        tr("\u8D26\u6237\u00B7\u5BFC\u5165"), // 账户·导入
        tr("Java \u7BA1\u7406"),             // Java 管理
        tr("\u56FE\u5F62\u5C42"),            // 图形层（仅安卓显示，紧跟 Java）
        tr("\u5B9E\u4F8B\u6587\u4EF6\u5939"), // 实例文件夹
        tr("\u6837\u5F0F\u8BBE\u7F6E"),      // 样式设置
        tr("\u767B\u5F55\u8D26\u6237"),      // 登录账户
    };

    m_stepNodes.clear();
    m_stepDots.clear();
    m_stepLabels.clear();
    m_stepLines.clear();

    // 两侧等分拉伸，使步骤组在宽卡片内居中（隐藏部分步骤后仍保持居中）
    lay->addStretch(1);
    for (int i = 0; i < labels.size(); ++i) {
        if (i > 0) {
            QFrame *line = new QFrame(m_stepperWidget);
            line->setObjectName(QStringLiteral("obwStepLine"));
            line->setFixedSize(44, 3);
            lay->addWidget(line, 0, Qt::AlignVCenter);
            m_stepLines.append(line);
        }

        QWidget *node = new QWidget(m_stepperWidget);
        node->setObjectName(QStringLiteral("obwStepNode"));
        QVBoxLayout *nLay = new QVBoxLayout(node);
        nLay->setContentsMargins(2, 0, 2, 0);
        nLay->setSpacing(4);
        nLay->setAlignment(Qt::AlignCenter);

        QLabel *dot = new QLabel(QString::number(i + 1), node);
        dot->setObjectName(QStringLiteral("obwStepDot"));
        dot->setFixedSize(34, 34);
        dot->setAlignment(Qt::AlignCenter);
        nLay->addWidget(dot, 0, Qt::AlignHCenter);

        QLabel *label = new QLabel(labels.at(i), node);
        label->setObjectName(QStringLiteral("obwStepLabel"));
        nLay->addWidget(label, 0, Qt::AlignHCenter);

        lay->addWidget(node, 0, Qt::AlignVCenter);
        m_stepNodes.append(node);
        m_stepDots.append(dot);
        m_stepLabels.append(label);
    }
    lay->addStretch(1);
}

/* ============================================================
 * 底部导航
 * ============================================================ */
QWidget *OnboardingWizard::buildFooter(QWidget *parent)
{
    QFrame *footer = new QFrame(parent);
    footer->setObjectName(QStringLiteral("obwFooter"));
    footer->setFixedHeight(68);

    QHBoxLayout *lay = new QHBoxLayout(footer);
    lay->setContentsMargins(28, 12, 28, 12);
    lay->setSpacing(10);

    m_footerHint = new QLabel(tr("\u9009\u62E9\u4E00\u4E2A\u5F15\u5BFC\u65B9\u5F0F\u5F00\u59CB"), footer);
    m_footerHint->setObjectName(QStringLiteral("obwFooterHint"));
    lay->addWidget(m_footerHint);
    lay->addStretch();

    m_prevBtn = new QPushButton(tr("\u4E0A\u4E00\u6B65"), footer);
    m_prevBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    m_prevBtn->setCursor(Qt::PointingHandCursor);
    m_prevBtn->setVisible(false);
    // 跳过引导：页首不再放标题/跳过行，改为贴着「下一步」左侧的次要入口
    m_skipBtn = new QPushButton(tr("\u8DF3\u8FC7\u5F15\u5BFC"), footer);
    m_skipBtn->setObjectName(QStringLiteral("obwSkipBtn"));
    m_skipBtn->setCursor(Qt::PointingHandCursor);
    m_nextBtn = new QPushButton(tr("\u4E0B\u4E00\u6B65"), footer);
    m_nextBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    m_nextBtn->setCursor(Qt::PointingHandCursor);
    connect(m_prevBtn, &QPushButton::clicked, this, &OnboardingWizard::onPrevClicked);
    connect(m_skipBtn, &QPushButton::clicked, this, &OnboardingWizard::onSkipClicked);
    connect(m_nextBtn, &QPushButton::clicked, this, &OnboardingWizard::onNextClicked);
    lay->addWidget(m_prevBtn);
    lay->addWidget(m_skipBtn);
    lay->addWidget(m_nextBtn);

    return footer;
}

/* ============================================================
 * Step0 语言设置（多语言页面）
 * ============================================================ */
void OnboardingWizard::buildStep0()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage0"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    // 标题：选定语言前以多语言展示
    OutlinedLabel *title = new OutlinedLabel(
        tr("\u9009\u62E9\u8BED\u8A00") + QStringLiteral("  \u00B7  Select Language  \u00B7  \u3053\u3068\u3070\u3092\u9078\u629E"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    title->setWordWrap(false);
    title->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    title->setFixedHeight(34);
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u9009\u62E9\u4F60\u559C\u6B22\u7684\u8BED\u8A00\uFF0C\u968F\u65F6\u53EF\u5728\u8BBE\u7F6E\u4E2D\u4FEE\u6539\u3002")
        + QStringLiteral("  Choose your preferred language.  \u4F60\u53EF\u4EE5\u968F\u65F6\u66F4\u6539\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    // 语言卡片：简体中文 / 繁體中文 / English / Español（母语名，未选定语言前用原生文字标识）
    QHBoxLayout *cards = new QHBoxLayout();
    cards->setSpacing(14);

    struct LangDef { LanguageManager::Language lang; QString nativeName; QString meta; QString icon; };
    const QVector<LangDef> defs = {
        { LanguageManager::Chinese,
          QStringLiteral("\u7B80\u4F53\u4E2D\u6587"),           // 简体中文
          QStringLiteral("Simplified Chinese"), QStringLiteral("\u4E2D") },
        { LanguageManager::ChineseTraditional,
          QStringLiteral("\u7E41\u9AD4\u4E2D\u6587"),           // 繁體中文
          QStringLiteral("Traditional Chinese"), QStringLiteral("\u6F22") },
        { LanguageManager::English,
          QStringLiteral("English"), QStringLiteral("English"), QStringLiteral("EN") },
        { LanguageManager::Spanish,
          QStringLiteral("Espa\u00F1ol"), QStringLiteral("Spanish"), QStringLiteral("ES") },
        { LanguageManager::Japanese,
          QStringLiteral("\u65E5\u672C\u8A9E"),                 // 日本語
          QStringLiteral("Japanese"), QStringLiteral("JA") },
        { LanguageManager::Russian,
          QStringLiteral("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"), // Русский
          QStringLiteral("Russian"), QStringLiteral("RU") },
    };

    QButtonGroup *group = new QButtonGroup(this);
    group->setExclusive(true);
    for (int i = 0; i < defs.size(); ++i) {
        const LangDef &def = defs.at(i);
        QPushButton *card = new QPushButton(page);
        card->setObjectName(QStringLiteral("obwMethodCard")); // 复用引导方式卡片样式
        card->setCheckable(true);
        card->setCursor(Qt::PointingHandCursor);
        card->setMinimumHeight(140);
        card->setMaximumHeight(160);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        QVBoxLayout *clay = new QVBoxLayout(card);
        clay->setContentsMargins(18, 20, 18, 18);
        clay->setSpacing(6);

        QLabel *icon = new QLabel(def.icon, card);
        icon->setObjectName(QStringLiteral("obwMethodIcon"));
        icon->setFixedSize(46, 46);
        icon->setAlignment(Qt::AlignCenter);
        // 默认/悬停/选中底色全部由 QSS Section 50 控制（内联样式会压过后代选择器）
        clay->addWidget(icon, 0, Qt::AlignHCenter);
        clay->addSpacing(4);

        QLabel *name = new QLabel(def.nativeName, card);
        name->setObjectName(QStringLiteral("obwMethodName"));
        name->setAlignment(Qt::AlignHCenter);
        clay->addWidget(name);

        // 不随安装包内置的语言标一句「需下载」，选中后先取语言包再重启
        QLabel *meta = new QLabel(def.meta
                                      + (LanguageManager::isInstalled(def.lang)
                                             ? QString()
                                             : QStringLiteral(" \u00B7 ") + tr("需下载")),
                                  card);
        meta->setObjectName(QStringLiteral("obwMethodDesc"));
        meta->setAlignment(Qt::AlignHCenter);
        meta->setWordWrap(true);
        clay->addWidget(meta);
        clay->addStretch();

        m_languageCards.append(card);
        group->addButton(card, i);
        cards->addWidget(card, 1);
    }

    connect(group, &QButtonGroup::idClicked, this, &OnboardingWizard::onPickLanguage);

    // 语言包下载进度 / 结果：下好之后直接重启应用，重启即完成切换
    LanguageManager *langManager = LanguageManager::instance();
    connect(langManager, &LanguageManager::languagePackDownloadProgress, this,
            [this](LanguageManager::Language lang, qint64 received, qint64 total) {
        if (!m_languagePackDownloading || static_cast<int>(lang) != m_languagePackLangIndex)
            return;
        const QString name = LanguageManager::nativeName(lang);
        if (total > 0)
            m_footerHint->setText(tr("\u6B63\u5728\u4E0B\u8F7D\u300C%1\u300D\u8BED\u8A00\u5305\u2026 %2%")
                                      .arg(name)
                                      .arg(qBound(0, static_cast<int>(received * 100 / total), 100)));
        else
            m_footerHint->setText(tr("\u6B63\u5728\u4E0B\u8F7D\u300C%1\u300D\u8BED\u8A00\u5305\u2026").arg(name));
    });
    connect(langManager, &LanguageManager::languagePackDownloadFinished, this,
            [this](LanguageManager::Language lang) {
        if (!m_languagePackDownloading || static_cast<int>(lang) != m_languagePackLangIndex)
            return;
        const int langIndex = m_languagePackLangIndex;
        m_languagePackDownloading = false;
        m_languagePackLangIndex = -1;
        m_nextBtn->setEnabled(true);
        m_prevBtn->setEnabled(true);
        m_skipBtn->setEnabled(true);
        requestLanguageRestart(langIndex);
    });
    connect(langManager, &LanguageManager::languagePackDownloadFailed, this,
            [this](LanguageManager::Language lang, const QString &error) {
        if (!m_languagePackDownloading || static_cast<int>(lang) != m_languagePackLangIndex)
            return;
        m_languagePackDownloading = false;
        m_languagePackLangIndex = -1;
        m_nextBtn->setEnabled(true);
        m_prevBtn->setEnabled(true);
        m_skipBtn->setEnabled(true);
        m_footerHint->setText(
            tr("\u8BED\u8A00\u5305\u4E0B\u8F7D\u5931\u8D25\uFF1A%1\uFF0C\u53EF\u4EE5\u91CD\u65B0\u70B9\u4E00\u6B21\u8BE5\u8BED\u8A00\u91CD\u8BD5\u3002")
                .arg(error));
    });
    lay->addLayout(cards);

    QLabel *tip = new QLabel(
        tr("\u672A\u9009\u62E9\u65F6\u9ED8\u8BA4\u4F7F\u7528\u4E2D\u6587\uFF0C\u540E\u7EED\u53EF\u5728\u300C\u8BBE\u7F6E > \u8BED\u8A00\u300D\u4E2D\u4FEE\u6539\u3002"), page);
    tip->setObjectName(QStringLiteral("obwTip"));
    tip->setWordWrap(true);
    tip->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    lay->addWidget(tip);
    lay->addStretch(1);

    // 默认勾选当前语言
    LanguageManager *lm = LanguageManager::instance();
    const int curIdx = static_cast<int>(lm->currentLanguage());
    if (curIdx >= 0 && curIdx < m_languageCards.size())
        m_languageCards.at(curIdx)->setChecked(true);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step1 使用协议（阅读并勾选同意后才能继续）
 * ============================================================ */
void OnboardingWizard::buildStepAgreement()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPageAgreement"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("使用协议与隐私政策"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("开始使用方块盒子前，请阅读并同意以下条款。未勾选同意将无法进入下一步。"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    // 两份文档的入口：点「查看全文」在弹窗里读完整条款
    auto makeDocRow = [this, page](const QString &name, const QString &summary,
                                   UserAgreementDialog::Document document) {
        QFrame *row = new QFrame(page);
        row->setObjectName(QStringLiteral("obwAgreementDocRow"));
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(16, 12, 14, 12);
        rowLayout->setSpacing(12);

        QVBoxLayout *textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(3);

        QLabel *nameLabel = new QLabel(name, row);
        nameLabel->setObjectName(QStringLiteral("obwAgreementDocName"));
        textLayout->addWidget(nameLabel);

        QLabel *summaryLabel = new QLabel(summary, row);
        summaryLabel->setObjectName(QStringLiteral("obwAgreementDocSummary"));
        summaryLabel->setWordWrap(true);
        textLayout->addWidget(summaryLabel);
        rowLayout->addLayout(textLayout, 1);

        QPushButton *viewButton = new QPushButton(tr("查看全文"), row);
        viewButton->setObjectName(QStringLiteral("obwAgreementDocLink"));
        viewButton->setCursor(Qt::PointingHandCursor);
        viewButton->setFlat(true);
        connect(viewButton, &QPushButton::clicked, this, [this, document]() {
            UserAgreementDialog::showDocument(document, this);
        });
        rowLayout->addWidget(viewButton, 0, Qt::AlignVCenter);
        return row;
    };

    lay->addWidget(makeDocRow(tr("《方块盒子使用协议》"),
                              tr("软件许可、账号使用、社区内容与免责说明。"),
                              UserAgreementDialog::TermsOfUse));
    lay->addWidget(makeDocRow(tr("《方块盒子隐私政策》"),
                              tr("我们收集哪些信息、如何使用与保护，以及你可以行使的权利。"),
                              UserAgreementDialog::PrivacyPolicy));
    lay->addSpacing(10);

    m_agreementCheck = new QCheckBox(
        tr("我已阅读并同意《方块盒子使用协议》和《方块盒子隐私政策》"), page);
    m_agreementCheck->setObjectName(QStringLiteral("obwAgreementCheck"));
    m_agreementCheck->setCursor(Qt::PointingHandCursor);
    connect(m_agreementCheck, &QCheckBox::toggled,
            this, &OnboardingWizard::onAgreementToggled);
    // 之前同意过的（例如从设置里再次打开引导）：直接勾上，点「下一步」即可通过
    m_agreementCheck->setChecked(
        UserAgreementDialog::isCurrentAccepted(UserAgreementDialog::FirstLaunch));
    lay->addWidget(m_agreementCheck);

    QLabel *note = new QLabel(
        tr("不同意协议将无法通过这一步，也就无法进入方块盒子。"), page);
    note->setObjectName(QStringLiteral("obwAgreementNote"));
    note->setWordWrap(true);
    lay->addWidget(note);
    lay->addStretch(1);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step2 下载源选择（仅選擇繁體中文时出现）
 * ============================================================ */
void OnboardingWizard::buildStepDlSource()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPageDlSource"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u4E0B\u8F7D\u6E90\u9009\u62E9"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u9009\u62E9\u6E38\u620F\u4E0E\u5404\u7C7B\u52A0\u8F7D\u5668\u7684\u4E0B\u8F7D\u6765\u6E90\u3002"
           "\u5B98\u65B9\u6E90\u5168\u7403\u7A33\u5B9A\uFF1BBMCL \u955C\u50CF\u6E90\u9488\u5BF9\u4E2D\u56FD\u5927\u9646\u7F51\u7EDC\u4F18\u5316\u3002"
           "\u968F\u65F6\u53EF\u5728\u300C\u8BBE\u7F6E > \u4E0B\u8F7D\u300D\u4E2D\u4FEE\u6539\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *cards = new QHBoxLayout();
    cards->setSpacing(14);

    QButtonGroup *group = new QButtonGroup(this);
    group->setExclusive(true);

    struct DlSourceDef { bool official; QString icon; QString name; QString meta; };
    const QVector<DlSourceDef> defs = {
        { true,  QStringLiteral("O"),
          tr("\u5B98\u65B9\u6E90"),
          tr("Mojang \u4E0E\u5404\u52A0\u8F7D\u5668\u5B98\u7F51\u76F4\u8FDE\uFF0C\u5168\u7403\u53EF\u7528\u3002") },
        { false, QStringLiteral("B"),
          tr("BMCL \u955C\u50CF\u6E90"),
          tr("\u9488\u5BF9\u4E2D\u56FD\u5927\u9646\u4F18\u5316\u7684\u955C\u50CF\uFF0C\u4E0B\u8F7D\u66F4\u5FEB\u3002") },
    };

    for (int i = 0; i < defs.size(); ++i) {
        const DlSourceDef &def = defs.at(i);
        QPushButton *card = new QPushButton(page);
        card->setObjectName(QStringLiteral("obwMethodCard"));
        card->setCheckable(true);
        card->setCursor(Qt::PointingHandCursor);
        card->setMinimumHeight(190);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

        QVBoxLayout *clay = new QVBoxLayout(card);
        clay->setContentsMargins(18, 22, 18, 18);
        clay->setSpacing(8);

        QLabel *icon = new QLabel(def.icon, card);
        icon->setObjectName(QStringLiteral("obwMethodIcon"));
        icon->setFixedSize(50, 50);
        icon->setAlignment(Qt::AlignCenter);
        // 底色/字色由 QSS 控制，悬停与选中自动切换为渐变底白字
        clay->addWidget(icon, 0, Qt::AlignHCenter);
        clay->addSpacing(4);

        QLabel *name = new QLabel(def.name, card);
        name->setObjectName(QStringLiteral("obwMethodName"));
        name->setAlignment(Qt::AlignHCenter);
        clay->addWidget(name);

        QLabel *meta = new QLabel(def.meta, card);
        meta->setObjectName(QStringLiteral("obwMethodDesc"));
        meta->setAlignment(Qt::AlignHCenter);
        meta->setWordWrap(true);
        clay->addWidget(meta);
        clay->addStretch();

        group->addButton(card, i);
        cards->addWidget(card, 1);
    }
    lay->addLayout(cards, 1);

    QLabel *tip = new QLabel(
        tr("\u4EC5\u7E41\u9AD4\u4E2D\u6587\u7528\u6237\u9700\u8981\u5728\u6B64\u9009\u62E9\uFF0C"
           "\u5176\u4ED6\u8BED\u8A00\u4E0B\u5C06\u81EA\u52A8\u4F7F\u7528\u9002\u5408\u7684\u4E0B\u8F7D\u6E90\u3002"), page);
    tip->setObjectName(QStringLiteral("obwTip"));
    lay->addWidget(tip);

    // 默认勾选当前原版下载源（自动调度 / 备用线路先归到镜像一侧，用户可再改）
    const bool currentOfficial =
        SettingsManager::instance()->getDownloadSource() == DownloadSource::Official;
    if (QAbstractButton *btn = group->button(currentOfficial ? 0 : 1))
        btn->setChecked(true);

    connect(group, &QButtonGroup::idClicked,
            this, &OnboardingWizard::onPickDownloadSource);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step3 引导方式
 * ============================================================ */
void OnboardingWizard::buildStep1()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage1"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u6B22\u8FCE\u4F7F\u7528\u65B9\u5757\u76D2\u5B50\uFF01"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u9009\u62E9\u4E00\u79CD\u65B9\u5F0F\u5B8C\u6210\u57FA\u7840\u8BBE\u7F6E\uFF0C\u5F00\u59CB\u4F60\u7684 Minecraft \u4E4B\u65C5\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *cards = new QHBoxLayout();
    cards->setSpacing(14);

    QButtonGroup *group = new QButtonGroup(this);
    group->setExclusive(true);

    struct MethodDef { Method method; QString icon; QString name; QString desc; QString tag; };
    const QVector<MethodDef> defs = {
        { MethodManual,
          QStringLiteral("M"),
          tr("\u624B\u52A8\u586B\u5199"),
          tr("\u81EA\u5DF1\u914D\u7F6E\u8D26\u6237\u3001Java \u4E0E\u5B9E\u4F8B\u6587\u4EF6\u5939\uFF0C\u5B8C\u6574\u638C\u63A7\u6BCF\u4E00\u4E2A\u9009\u9879\u3002"),
          tr("\u9010\u6B65\u914D\u7F6E \u00B7 \u5B8C\u6574\u53EF\u63A7") },
        { MethodImport,
          QStringLiteral("I"),
          tr("\u4ECE\u73B0\u6709\u542F\u52A8\u5668\u5BFC\u5165"),
          LauncherImporter::isAndroidTarget()
              ? tr("\u81EA\u52A8\u8BC6\u522B\u624B\u673A\u91CC\u5DF2\u5B89\u88C5\u7684\u542F\u52A8\u5668\uFF0C\u4E00\u952E\u628A\u7248\u672C\u4E0E\u6E38\u620F\u76EE\u5F55\u5E26\u8FC7\u6765\u3002")
              : tr("\u81EA\u52A8\u8BC6\u522B\u7535\u8111\u4E0A\u5DF2\u5B89\u88C5\u7684\u542F\u52A8\u5668\uFF0C\u4E00\u952E\u8FC1\u79FB\u8D26\u6237\u4E0E\u7248\u672C\u3002"),
          LauncherImporter::isAndroidTarget()
              ? tr("\u652F\u6301 FCL \u00B7 ZL2 \u00B7 Pojav \u7B49")
              : tr("\u652F\u6301 PCL \u00B7 HMCL \u00B7 MultiMC \u7B49") },
        { MethodSkip,
          QStringLiteral("S"),
          tr("\u8DF3\u8FC7"),
          tr("\u76F4\u63A5\u8FDB\u5165\u542F\u52A8\u5668\uFF0C\u4F7F\u7528\u9ED8\u8BA4\u8BBE\u7F6E\uFF0C\u968F\u65F6\u53EF\u5728\u8BBE\u7F6E\u4E2D\u4FEE\u6539\u3002"),
          tr("\u7A0D\u540E\u518D\u8BF4 \u00B7 \u9ED8\u8BA4\u914D\u7F6E") },
    };

    for (const MethodDef &def : defs) {
        QPushButton *card = new QPushButton(page);
        card->setObjectName(QStringLiteral("obwMethodCard"));
        card->setCheckable(true);
        card->setCursor(Qt::PointingHandCursor);
        card->setMinimumHeight(190);
        card->setMaximumHeight(210);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        QVBoxLayout *clay = new QVBoxLayout(card);
        clay->setContentsMargins(22, 26, 22, 22);   // 对齐 HTML padding: 26px 22px 22px
        clay->setSpacing(8);

        // 选中时顶部 3px 渐变条（对应 HTML .ob-choose-card.selected::before）
        QFrame *topBar = new QFrame(card);
        topBar->setObjectName(QStringLiteral("obwMethodTopBar"));
        topBar->setFixedHeight(3);
        clay->addWidget(topBar);

        // 右上角对勾徽章（默认隐藏；选中时由 QButtonGroup::idClicked 控制显示）
        QLabel *check = new QLabel(QStringLiteral("\u2713"), card);
        check->setObjectName(QStringLiteral("obwMethodCheck"));
        check->setFixedSize(22, 22);
        check->setAlignment(Qt::AlignCenter);
        check->hide();
        check->move(0, 0); // 位置在首次显示时校正

        QLabel *icon = new QLabel(def.icon, card);
        icon->setObjectName(QStringLiteral("obwMethodIcon"));
        icon->setFixedSize(52, 52);
        icon->setAlignment(Qt::AlignCenter);
        // 默认/悬停/选中由 QSS 统一控制（内联样式会压过 QSS 后代选择器，导致选中不变渐变）
        clay->addWidget(icon, 0, Qt::AlignHCenter);
        clay->addSpacing(6);

        QLabel *name = new QLabel(def.name, card);
        name->setObjectName(QStringLiteral("obwMethodName"));
        name->setAlignment(Qt::AlignHCenter);
        clay->addWidget(name);

        QLabel *d = new QLabel(def.desc, card);
        d->setObjectName(QStringLiteral("obwMethodDesc"));
        d->setWordWrap(true);
        d->setAlignment(Qt::AlignHCenter);
        clay->addWidget(d);

        QLabel *tag = new QLabel(def.tag, card);
        tag->setObjectName(QStringLiteral("obwMethodTag"));
        // tag 胶囊：HBox 居中保证宽度自适应内容
        QHBoxLayout *tagRow = new QHBoxLayout();
        tagRow->setContentsMargins(0, 0, 0, 0);
        tagRow->addStretch();
        tagRow->addWidget(tag);
        tagRow->addStretch();
        clay->addLayout(tagRow);
        clay->addStretch();

        m_methodChecks.append(check);
        m_methodCards[static_cast<int>(def.method)] = card;
        group->addButton(card, static_cast<int>(def.method));
        cards->addWidget(card, 1);
    }

    connect(group, &QButtonGroup::idClicked,
            this, &OnboardingWizard::onMethodPicked);

    // 选中时显示对应卡片的右上角对勾徽章（默认隐藏，对齐 HTML .ob-check-badge）
    connect(group, &QButtonGroup::idClicked, this, [this](int id) {
        for (int i = 0; i < m_methodChecks.size(); ++i)
            m_methodChecks.at(i)->setVisible(i == id);
    });

    lay->addLayout(cards);

    QLabel *tip = new QLabel(
        tr("\u65E0\u8BBA\u9009\u62E9\u54EA\u79CD\u65B9\u5F0F\uFF0C\u6240\u6709\u8BBE\u7F6E\u4E4B\u540E\u90FD\u53EF\u4EE5\u5728\u300C\u8BBE\u7F6E\u300D\u4E2D\u968F\u65F6\u4FEE\u6539\u3002"), page);
    tip->setWordWrap(true);
    tip->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    tip->setObjectName(QStringLiteral("obwTip"));
    lay->addWidget(tip);
    lay->addStretch(1);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step4 分支 A：导入启动器
 * ============================================================ */
void OnboardingWizard::buildStep2Import()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage2Import"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u5BFC\u5165\u73B0\u6709\u542F\u52A8\u5668"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    // 启动器列表随平台变化：桌面是 PCL / HMCL / MultiMC / BakaXL，
    // 安卓是 FCL / ZL2 / PojavLauncher / 本机其他目录
    const bool androidTarget = LauncherImporter::isAndroidTarget();
    m_launcherKeys = LauncherImporter::supportedKeys();

    QLabel *desc = new QLabel(
        androidTarget
            ? tr("\u6B63\u5728\u626B\u63CF\u624B\u673A\u5B58\u50A8\u91CC\u7684\u542F\u52A8\u5668\u4E0E\u6E38\u620F\u76EE\u5F55\uFF0C\u9009\u62E9\u8981\u5BFC\u5165\u7684\u6765\u6E90\uFF0C\u628A\u7248\u672C\u3001\u6E38\u620F\u76EE\u5F55\u4E0E\u80FD\u8BFB\u5230\u7684\u8D26\u6237\u5E26\u8FC7\u6765\u3002")
            : tr("\u6B63\u5728\u626B\u63CF\u4F60\u7684\u7535\u8111\uFF0C\u9009\u62E9\u8981\u5BFC\u5165\u7684\u542F\u52A8\u5668\uFF0C\u5C06\u8FC1\u79FB\u5176\u4E2D\u7684\u8D26\u6237\u3001\u7248\u672C\u3001Java\u3001\u7B2C\u4E09\u65B9\u767B\u5F55\u670D\u4E0E\u4E0B\u8F7D\u8BBE\u7F6E\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    struct LauncherDef {
        QString display, alias, desc, gradient;
        char letter;
    };
    const auto defFor = [](const QString &key) -> LauncherDef {
        if (key == QStringLiteral("fcl")) {
            return { QStringLiteral("FCL"), QStringLiteral("Fold Craft Launcher"),
                     tr("Fold Craft Launcher \u00B7 \u5B89\u5353\u4E0A\u6700\u5E38\u7528\u7684 Java \u7248\u542F\u52A8\u5668"),
                     QStringLiteral("#F59E0B,#B45309"), 'F' };
        }
        if (key == QStringLiteral("zl2")) {
            return { QStringLiteral("ZL2"), QStringLiteral("Zalith Launcher 2"),
                     tr("Zalith Launcher 2 \u00B7 \u57FA\u4E8E Pojav \u6838\u5FC3\u7684\u65B0\u7248\u542F\u52A8\u5668"),
                     QStringLiteral("#8B5CF6,#5B21B6"), 'Z' };
        }
        if (key == QStringLiteral("pojav")) {
            return { QStringLiteral("Pojav"), QStringLiteral("PojavLauncher"),
                     tr("PojavLauncher \u00B7 \u8001\u724C\u5B89\u5353\u542F\u52A8\u5668\uFF0C\u6E38\u620F\u76EE\u5F55\u5728 games/PojavLauncher"),
                     QStringLiteral("#0EA5E9,#0369A1"), 'P' };
        }
        if (key == QStringLiteral("other")) {
            return { QStringLiteral("\u5176\u4ED6\u76EE\u5F55"), QString(),
                     tr("\u624B\u52A8\u653E\u8FDB\u6765\u7684\u3001\u65E7\u542F\u52A8\u5668\u7559\u4E0B\u7684\u6E38\u620F\u76EE\u5F55\uFF0C\u81EA\u52A8\u627E\u51FA\u6765\u4E00\u8D77\u5BFC\u5165"),
                     QStringLiteral("#64748B,#334155"), 'O' };
        }
        if (key == QStringLiteral("pcl")) {
            return { QStringLiteral("PCL"), QStringLiteral("PCL CE"),
                     tr("Plain Craft Launcher \u00B7 \u56FD\u5185\u6700\u6D41\u884C\u7684\u8F7B\u91CF\u542F\u52A8\u5668"),
                     QStringLiteral("#F59E0B,#B45309"), 'P' };
        }
        if (key == QStringLiteral("hmcl")) {
            return { QStringLiteral("HMCL"), QStringLiteral("Hello Minecraft!"),
                     tr("Hello Minecraft! Launcher \u00B7 \u5F00\u6E90\u8DE8\u5E73\u53F0\u542F\u52A8\u5668"),
                     QStringLiteral("#6366F1,#4338CA"), 'H' };
        }
        if (key == QStringLiteral("multimc")) {
            return { QStringLiteral("MultiMC"), QStringLiteral("Prism"),
                     tr("MultiMC / Prism Launcher \u00B7 \u5F00\u6E90\u5B9E\u4F8B\u7BA1\u7406\u542F\u52A8\u5668"),
                     QStringLiteral("#10B981,#047857"), 'M' };
        }
        if (key == QStringLiteral("baka")) {
            return { QStringLiteral("BaKa XL"), QString(),
                     tr("BakaXL \u00B7 \u6CE8\u91CD\u6613\u7528\u6027\u7684\u542F\u52A8\u5668"),
                     QStringLiteral("#EC4899,#BE185D"), 'B' };
        }
        return { key, QString(), QString(), QStringLiteral("#64748B,#334155"), 'L' };
    };

    QHBoxLayout *cards = new QHBoxLayout();
    cards->setSpacing(14);
    cards->addStretch(0); // 两侧留白：卡片固定宽度后整体居中
    m_launcherCardsLayout = cards;
    m_launcherCards.clear();
    m_launcherActions.clear();
    m_launcherStatus.clear();
    m_launcherStatusText.clear();
    m_launcherImportBtn.clear();
    for (int i = 0; i < m_launcherKeys.size(); ++i) {
        const QString key = m_launcherKeys.at(i);
        const LauncherDef def = defFor(key);
        QFrame *card = new QFrame(page);
        card->setObjectName(QStringLiteral("obwLauncherCard"));
        card->setMinimumHeight(200);
        QVBoxLayout *clay = new QVBoxLayout(card);
        clay->setContentsMargins(20, 20, 20, 20);
        clay->setSpacing(8);

        QLabel *logo = new QLabel(QString(QChar(def.letter)), card);
        logo->setObjectName(QStringLiteral("obwLauncherLogo"));
        logo->setFixedSize(52, 52);
        logo->setAlignment(Qt::AlignCenter);
        logo->setStyleSheet(QStringLiteral(
            "background-color: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 %1, stop:1 %2);"
            "border-radius: 12px; color: #FFFFFF; font-size: 21px; font-weight: bold;")
            .arg(def.gradient.section(QLatin1Char(','), 0, 0),
                 def.gradient.section(QLatin1Char(','), 1, 1)));
        clay->addWidget(logo);
        clay->addSpacing(14);

        QHBoxLayout *nameLay = new QHBoxLayout();
        nameLay->setSpacing(8);
        QLabel *name = new QLabel(def.display, card);
        name->setObjectName(QStringLiteral("obwLauncherName"));
        nameLay->addWidget(name);
        if (!def.alias.isEmpty()) {
            QLabel *alias = new QLabel(QStringLiteral(" / ") + def.alias, card);
            alias->setObjectName(QStringLiteral("obwLauncherAlias"));
            nameLay->addWidget(alias);
        }
        nameLay->addStretch();
        clay->addLayout(nameLay);

        QLabel *d = new QLabel(def.desc, card);
        d->setObjectName(QStringLiteral("obwLauncherDesc"));
        d->setWordWrap(true);
        clay->addWidget(d);

        QFrame *statusBox = new QFrame(card);
        statusBox->setObjectName(QStringLiteral("obwLauncherStatusBox"));
        QHBoxLayout *statusLay = new QHBoxLayout(statusBox);
        statusLay->setSpacing(6);
        statusLay->setContentsMargins(10, 5, 10, 5);
        m_launcherStatus.append(new QLabel(QStringLiteral("\u25CF"), statusBox));
        QLabel *statusDot = m_launcherStatus.last();
        statusDot->setObjectName(QStringLiteral("obwLauncherStatus"));
        statusDot->setFixedSize(8, 8);
        statusDot->setAlignment(Qt::AlignCenter);
        m_launcherStatusText.append(new QLabel(statusBox));
        QLabel *statusText = m_launcherStatusText.last();
        statusText->setObjectName(QStringLiteral("obwLauncherStatusText"));
        statusText->setWordWrap(true); // 检测摘要可能换行
        // 预留两行高度：各张卡高度一致，检测结果不会把卡片撑得参差不齐
        statusText->setMinimumHeight(QFontMetrics(statusText->font()).lineSpacing() * 2 + 2);
        statusLay->addWidget(statusDot);
        statusLay->addWidget(statusText, 1);
        clay->addWidget(statusBox);

        // 首次检测放到页面显示后异步做（要扫盘，不能卡住向导打开）
        statusDot->setProperty("state", QStringLiteral("scanning"));
        statusText->setText(tr("\u6B63\u5728\u68C0\u6D4B\u2026"));

        QWidget *actions = new QWidget(card);
        m_launcherActions.append(actions);
        actions->setObjectName(QStringLiteral("obwLauncherActions"));
        QHBoxLayout *aLay = new QHBoxLayout(actions);
        aLay->setContentsMargins(0, 4, 0, 0);
        aLay->setSpacing(8);

        QPushButton *scanBtn = new QPushButton(tr("\u91CD\u65B0\u68C0\u6D4B"), actions);
        scanBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
        scanBtn->setCursor(Qt::PointingHandCursor);
        QPushButton *importBtn = new QPushButton(tr("\u5BFC\u5165"), actions);
        importBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
        importBtn->setCursor(Qt::PointingHandCursor);
        connect(scanBtn, &QPushButton::clicked, this, [this, key]() { onLauncherScan(key); });
        connect(importBtn, &QPushButton::clicked, this, [this, key]() { onLauncherImport(key); });
        m_launcherImportBtn.append(importBtn);
        importBtn->setEnabled(false);
        importBtn->setToolTip(tr("\u6B63\u5728\u68C0\u6D4B\u542F\u52A8\u5668\u2026"));
        aLay->addWidget(scanBtn, 1);
        aLay->addWidget(importBtn, 1);
        clay->addWidget(actions);
        clay->addStretch();

        m_launcherCards.append(card);
        cards->addWidget(card, 0);
    }
    cards->addStretch(0);
    lay->addLayout(cards, 1);

    // 页面构建完后异步检测（detectOne 内部有 30 秒缓存，多张卡只扫一次盘）
    QTimer::singleShot(0, this, [this]() { refreshLauncherCards(); });

    QLabel *tip = new QLabel(
        androidTarget
            ? tr("\u5BFC\u5165\u53EA\u4F1A\u8BFB\u53D6\u5E76\u63A5\u7BA1\u6E38\u620F\u76EE\u5F55\u3001\u7248\u672C\u4E0E\u8D26\u6237\u6587\u4EF6\uFF08\u6709\u7684\u8BDD\uFF09\uFF0C\u4E0D\u4F1A\u4FEE\u6539\u6216\u5220\u9664\u539F\u542F\u52A8\u5668\u7684\u6570\u636E\uFF1B\u624B\u673A\u4E0A\u9700\u8981\u7ED9\u65B9\u5757\u76D2\u5B50\u300C\u6240\u6709\u6587\u4EF6\u8BBF\u95EE\u300D\u6743\u9650\u624D\u8BFB\u5F97\u5230\u5176\u4ED6\u542F\u52A8\u5668\u7684\u76EE\u5F55\uFF1BZL2 \u82E5\u7528\u9ED8\u8BA4\u76EE\u5F55\uFF08Android/data \u5185\uFF09\u9700\u5148\u5728 ZL2 \u91CC\u6539\u5230\u5171\u4EAB\u5B58\u50A8\u3002")
            : tr("\u5BFC\u5165\u53EA\u4F1A\u8BFB\u53D6\u5E76\u63A5\u7BA1\u542F\u52A8\u5668\u91CC\u7684\u8D26\u6237\u3001\u7248\u672C\u3001Java\u3001\u767B\u5F55\u670D\u4E0E\u4E0B\u8F7D\u3001\u5185\u5B58\u8BBE\u7F6E\uFF0C\u4E0D\u4F1A\u4FEE\u6539\u6216\u5220\u9664\u539F\u542F\u52A8\u5668\u7684\u4EFB\u4F55\u6570\u636E\u3002"), page);
    tip->setObjectName(QStringLiteral("obwTip"));
    tip->setWordWrap(true);
    lay->addWidget(tip);

    // 一键导入不够细？引导页里也能直接打开高级迁移向导：按目录 / 账户 / Java 挑，或整份复制
    QHBoxLayout *advancedRow = new QHBoxLayout();
    advancedRow->setContentsMargins(0, 2, 0, 0);
    advancedRow->addStretch();
    QPushButton *advancedBtn = new QPushButton(tr("\u9AD8\u7EA7\u8FC1\u79FB\u5411\u5BFC\uFF08\u6311\u9009\u76EE\u5F55 / \u590D\u5236\uFF09"), page);
    advancedBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    advancedBtn->setCursor(Qt::PointingHandCursor);
    connect(advancedBtn, &QPushButton::clicked, this, [this]() {
        MigrationWizardDialog dialog(window());
        // 引导页本身就在首次启动流程里，没有「实例列表」这个来路，结果页别放会失效的按钮
        dialog.setOpenInstancesAvailable(false);
        dialog.exec();
        // 向导里可能已导入账户 / Java / 文件夹，回来刷新一遍卡片与列表
        refreshLauncherCards();
        refreshAccountList();
        refreshJavaList();
        refreshFolderList();
    });
    advancedRow->addWidget(advancedBtn);
    lay->addLayout(advancedRow);

    m_stack->addWidget(page);

    // 页面首次显示后按可用宽度定死每张卡的宽度
    QTimer::singleShot(0, this, [this]() { updateLauncherCardWidths(); });
}

void OnboardingWizard::updateLauncherCardWidths()
{
    if (!m_launcherCardsLayout || m_launcherCards.isEmpty())
        return;
    QWidget *page = m_launcherCardsLayout->parentWidget();
    if (!page)
        return;

    int available = page->width();
    if (QLayout *pageLayout = page->layout()) {
        const QMargins margins = pageLayout->contentsMargins();
        available -= margins.left() + margins.right();
    }
    if (available <= 0)
        return;

    // 目标宽度 236（各张卡固定等宽）；放不下时最小 190——横屏手机四张卡刚好排得下，
    // 按钮文字（「重新检测」「导入」）在这个宽度下也不会被截断
    const int spacing = m_launcherCardsLayout->spacing();
    int width = (available - spacing * (m_launcherCards.size() - 1)) / m_launcherCards.size();
    width = qBound(190, qMin(width, 236), 236);
    for (QWidget *card : std::as_const(m_launcherCards)) {
        if (card->width() != width)
            card->setFixedWidth(width);
    }
}

void OnboardingWizard::refreshLauncherCards()
{
    for (int i = 0; i < m_launcherKeys.size(); ++i)
        applyLauncherDetect(i, LauncherImporter::detectOne(m_launcherKeys.at(i)));
}

void OnboardingWizard::applyLauncherDetect(int idx, const LauncherDetect &det)
{
    QLabel *statusDot = m_launcherStatus.value(idx);
    QLabel *statusText = m_launcherStatusText.value(idx);
    if (idx < 0 || idx >= m_launcherKeys.size() || !statusDot || !statusText)
        return;
    const QString key = m_launcherKeys.at(idx);
    const bool found = det.detected;
    const bool imported = m_imported.contains(key);

    statusDot->setProperty("state", found ? QStringLiteral("found")
                                          : QStringLiteral("missing"));
    statusText->setProperty("state", found ? QStringLiteral("found")
                                           : QStringLiteral("missing"));
    // 卡片里只放两三行摘要，完整情况（目录、Java、登录服、下载源、内存）放 tooltip，避免撑破卡片
    QStringList brief;
    if (found) {
        if (det.accountCount > 0)
            brief << tr("%1 个账户").arg(det.accountCount);
        if (det.versionCount > 0)
            brief << tr("%1 个版本").arg(det.versionCount);
        if (det.accountCount <= 0 && det.versionCount <= 0)
            brief << (det.detail.isEmpty() ? tr("可导入") : det.detail);
    }
    statusText->setText(
        found ? ((imported ? tr("\u2713 \u5DF2\u5BFC\u5165") : tr("\u5DF2\u68C0\u6D4B\u5230"))
                     + (brief.isEmpty() ? QString() : QStringLiteral(" \u00B7 ") + brief.join(QStringLiteral(" \u00B7 "))))
              : tr("\u672A\u68C0\u6D4B\u5230\u5B89\u88C5"));

    {
        QStringList tip;
        if (found) {
            if (!det.detail.isEmpty())
                tip << det.detail;
            if (!det.dataDir.isEmpty())
                tip << tr("启动器目录：%1").arg(QDir::toNativeSeparators(det.dataDir));
            for (int i = 0; i < det.gameDirs.size(); ++i)
                tip << tr("游戏目录 %1：%2").arg(i + 1).arg(QDir::toNativeSeparators(det.gameDirs.at(i)));
            for (const QString &java : det.javaPaths)
                tip << tr("Java：%1").arg(QDir::toNativeSeparators(java));
            for (const LauncherAuthServer &server : det.authServers)
                tip << tr("第三方登录：%1（%2）").arg(server.name, server.url);
            if (det.downloadSource == 1)
                tip << tr("下载源：镜像");
            else if (det.downloadSource == 0)
                tip << tr("下载源：官方");
            if (det.downloadThreads > 0)
                tip << tr("下载线程：%1").arg(det.downloadThreads);
            if (det.javaMaxMemoryMb > 0)
                tip << tr("内存上限：%1 MB").arg(det.javaMaxMemoryMb);
            if (det.autoMemoryKnown && det.autoMemory)
                tip << tr("内存：自动分配");
        }
        statusText->setToolTip(tip.join(QLatin1Char('\n')));
    }

    QPushButton *importBtn = m_launcherImportBtn.value(idx);
    if (importBtn) {
        importBtn->setEnabled(found && !imported);
        if (imported)
            importBtn->setToolTip(tr("\u5DF2\u4ECE\u8BE5\u542F\u52A8\u5668\u5BFC\u5165\u5B8C\u6210"));
        else
            importBtn->setToolTip(
                found ? tr("\u5BFC\u5165\u8BE5\u542F\u52A8\u5668\u7684\u8D26\u6237\u3001\u7248\u672C\u3001Java\u3001\u767B\u5F55\u670D\u4E0E\u4E0B\u8F7D\u8BBE\u7F6E")
                      : tr("\u672A\u68C0\u6D4B\u5230\u8BE5\u542F\u52A8\u5668"));
    }

    for (QLabel *label : { statusDot, statusText }) {
        label->style()->unpolish(label);
        label->style()->polish(label);
    }
}

/* ============================================================
 * Step4 分支 B：账户管理
 * ============================================================ */
void OnboardingWizard::buildStep2Manual()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage2Manual"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u6DFB\u52A0\u8D26\u6237"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u767B\u5F55\u5FAE\u8F6F\u8D26\u53F7\u4F53\u9A8C\u5B8C\u6574\u6B63\u7248\u529F\u80FD\uFF0C\u6216\u4F7F\u7528\u79BB\u7EBF\u6A21\u5F0F\u5FEB\u901F\u5F00\u59CB\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    QPushButton *addBtn = new QPushButton(tr("\u6DFB\u52A0\u8D26\u6237"), page);
    addBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &OnboardingWizard::onToggleAddAccount);
    toolbar->addWidget(addBtn);
    QLabel *hint = new QLabel(tr("\u53EF\u6DFB\u52A0\u591A\u4E2A\u8D26\u6237\uFF0C\u6E38\u620F\u4E2D\u968F\u65F6\u5207\u6362"), page);
    hint->setObjectName(QStringLiteral("obwMutedText"));
    toolbar->addWidget(hint);
    toolbar->addStretch();
    lay->addLayout(toolbar);

    m_accountListWidget = new QWidget(page);
    m_accountListWidget->setObjectName(QStringLiteral("obwAccountList"));
    m_accountListWidget->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *listLay = new QVBoxLayout(m_accountListWidget);
    listLay->setContentsMargins(12, 12, 12, 12);
    listLay->setSpacing(8);
    // stretch=1 让 listWidget 占据 toolbar 与 panel 之间的中间区域，
    // 同时强制 vertical=Fixed 让 layout 不再把多余空间均匀分到 row 之间空隙
    // （否则实测 spacing 从 8 变 ~150+，卡片看起来"未置顶向下排列"）。
    lay->addWidget(m_accountListWidget, 1);
    {
        QSizePolicy sp = m_accountListWidget->sizePolicy();
        sp.setVerticalPolicy(QSizePolicy::Fixed);
        sp.setHorizontalPolicy(QSizePolicy::Expanding);
        m_accountListWidget->setSizePolicy(sp);
    }
    refreshAccountList();

    // 添加账户面板
    m_addAccountPanel = new QWidget(page);
    m_addAccountPanel->setObjectName(QStringLiteral("obwAccountPanel"));
    m_addAccountPanel->setVisible(false);
    QVBoxLayout *panelLay = new QVBoxLayout(m_addAccountPanel);
    panelLay->setContentsMargins(20, 14, 20, 14);
    panelLay->setSpacing(10);

    QHBoxLayout *tabs = new QHBoxLayout();
    tabs->setSpacing(6);
    QButtonGroup *tabGroup = new QButtonGroup(this);
    tabGroup->setExclusive(true);
    const QStringList tabNames = { tr("\u5FAE\u8F6F\u767B\u5F55"), tr("\u79BB\u7EBF\u6A21\u5F0F"), tr("\u6B63\u7248\u767B\u5F55") };
    QPushButton *tabBtns[3] = {nullptr, nullptr, nullptr};
    for (int i = 0; i < 3; ++i) {
        QPushButton *tab = new QPushButton(tabNames.at(i), m_addAccountPanel);
        tab->setObjectName(QStringLiteral("obwAccountTab"));
        tab->setCheckable(true);
        tab->setCursor(Qt::PointingHandCursor);
        tabGroup->addButton(tab, i);
        tabs->addWidget(tab);
        tabBtns[i] = tab;
    }
    tabs->addStretch();
    panelLay->addLayout(tabs);

    // 微软登录表单
    m_formMicrosoft = new QWidget(m_addAccountPanel);
    m_formMicrosoft->setObjectName(QStringLiteral("obwFormMicrosoft"));
    QVBoxLayout *mForm = new QVBoxLayout(m_formMicrosoft);
    mForm->setContentsMargins(0, 4, 0, 0);
    mForm->setSpacing(8);
    QPushButton *msLogin = new QPushButton(tr("\u4F7F\u7528\u5FAE\u8F6F\u8D26\u6237\u767B\u5F55"), m_formMicrosoft);
    msLogin->setObjectName(QStringLiteral("obwBtnPrimary"));
    msLogin->setCursor(Qt::PointingHandCursor);
    connect(msLogin, &QPushButton::clicked, this, [this]() {
        auto *loginDialog = new MicrosoftLoginDialog(this);
        connect(loginDialog, &MicrosoftLoginDialog::loginSucceeded,
                this, [this, loginDialog](const QString &username, const QString &accessToken,
                                          const QString &refreshToken, const QString &uuid) {
                    SettingsManager *sm = SettingsManager::instance();
                    if (sm) {
                        const bool firstAccount = sm->getAccounts().isEmpty();
                        sm->addMicrosoftAccount(username, accessToken, refreshToken, uuid,
                                                QString(), firstAccount);
                        if (sm->accountExists(username)) {
                            if (m_addAccountPanel)
                                m_addAccountPanel->setVisible(false);
                            refreshAccountList();
                            m_footerHint->setText(tr("已添加微软正版账户「%1」").arg(username));
                        } else {
                            m_footerHint->setText(tr("微软正版账户保存失败：请检查启动器所在文件夹的写入权限。"));
                        }
                    }
                    loginDialog->deleteLater();
                });
        connect(loginDialog, &MicrosoftLoginDialog::loginFailed,
                this, [this, loginDialog](const QString &message) {
                    m_footerHint->setText(message.isEmpty()
                                              ? tr("微软登录失败")
                                              : tr("微软登录失败：%1").arg(message));
                    loginDialog->deleteLater();
                });
        connect(loginDialog, &MicrosoftLoginDialog::loginCanceled,
                this, [this, loginDialog]() {
                    m_footerHint->setText(tr("已取消微软登录"));
                    loginDialog->deleteLater();
                });
        loginDialog->startLogin();
        loginDialog->exec();
    });
    mForm->addWidget(msLogin);
    QLabel *msHint = new QLabel(
        tr("点下面的按钮会打开微软登录页，按页面提示输入验证码完成登录，登录成功后自动添加正版账户。"), m_formMicrosoft);
    msHint->setObjectName(QStringLiteral("obwMutedText"));
    msHint->setWordWrap(true);
    mForm->addWidget(msHint);
    panelLay->addWidget(m_formMicrosoft);

    // 离线表单
    m_formOffline = new QWidget(m_addAccountPanel);
    m_formOffline->setObjectName(QStringLiteral("obwFormOffline"));
    m_formOffline->setVisible(false);
    QVBoxLayout *oForm = new QVBoxLayout(m_formOffline);
    oForm->setContentsMargins(0, 4, 0, 0);
    oForm->setSpacing(8);
    QLabel *fieldLabel = new QLabel(tr("\u6E38\u620F\u6635\u79F0"), m_formOffline);
    fieldLabel->setObjectName(QStringLiteral("obwFieldLabel"));
    oForm->addWidget(fieldLabel);
    m_offlineNameInput = new QLineEdit(m_formOffline);
    m_offlineNameInput->setObjectName(QStringLiteral("obwInput"));
    m_offlineNameInput->setPlaceholderText(tr("\u8F93\u5165\u6635\u79F0\uFF0C\u4F8B\u5982\uFF1ASteve"));
    m_offlineNameInput->setMaxLength(16);
    oForm->addWidget(m_offlineNameInput);
    QHBoxLayout *oBtns = new QHBoxLayout();
    oBtns->addStretch();
    QPushButton *offCancel = new QPushButton(tr("\u53D6\u6D88"), m_formOffline);
    offCancel->setObjectName(QStringLiteral("obwBtnSecondary"));
    offCancel->setCursor(Qt::PointingHandCursor);
    QPushButton *offAdd = new QPushButton(tr("\u6DFB\u52A0\u79BB\u7EBF\u8D26\u6237"), m_formOffline);
    offAdd->setObjectName(QStringLiteral("obwBtnPrimary"));
    offAdd->setCursor(Qt::PointingHandCursor);
    connect(offCancel, &QPushButton::clicked, this, &OnboardingWizard::onToggleAddAccount);
    connect(offAdd, &QPushButton::clicked, this, &OnboardingWizard::onAddOfflineAccount);
    oBtns->addWidget(offCancel);
    oBtns->addWidget(offAdd);
    oForm->addLayout(oBtns);
    panelLay->addWidget(m_formOffline);

    // 正版登录表单
    m_formLegacy = new QWidget(m_addAccountPanel);
    m_formLegacy->setObjectName(QStringLiteral("obwFormLegacy"));
    m_formLegacy->setVisible(false);
    QVBoxLayout *lForm = new QVBoxLayout(m_formLegacy);
    lForm->setContentsMargins(0, 4, 0, 0);
    lForm->setSpacing(8);
    QLabel *legacyHint = new QLabel(
        tr("\u65E7\u7248 Mojang \u8D26\u6237\u767B\u5F55\uFF0C\u9002\u7528\u4E8E 2020 \u5E74\u524D\u521B\u5EFA\u7684\u8D26\u6237\u3002"), m_formLegacy);
    legacyHint->setObjectName(QStringLiteral("obwMutedText"));
    legacyHint->setWordWrap(true);
    lForm->addWidget(legacyHint);
    QPushButton *legacyLogin = new QPushButton(tr("\u6B63\u7248\u767B\u5F55"), m_formLegacy);
    legacyLogin->setObjectName(QStringLiteral("obwBtnPrimary"));
    legacyLogin->setCursor(Qt::PointingHandCursor);
    connect(legacyLogin, &QPushButton::clicked, this, [this]() {
        m_footerHint->setText(tr("\u65E7\u7248\u6B63\u7248\u8D26\u6237\u9A8C\u8BC1\u5C06\u5728\u5B8C\u6210\u5F15\u5BFC\u540E\u63D0\u4F9B\u3002"));
    });
    lForm->addWidget(legacyLogin);
    panelLay->addWidget(m_formLegacy);

    lay->addWidget(m_addAccountPanel);
    lay->addStretch(1);

    connect(tabGroup, &QButtonGroup::idClicked,
            this, &OnboardingWizard::onSwitchAccountTab);
    tabBtns[0]->setChecked(true);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step5 Java 管理
 * ============================================================ */
void OnboardingWizard::buildStep3()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage3"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("Java \u8FD0\u884C\u65F6\u7BA1\u7406"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("Minecraft \u4F9D\u8D56 Java \u8FD0\u884C\u3002\u626B\u63CF\u672C\u673A\u5DF2\u5B89\u88C5\u7684 Java\uFF0C\u6216\u76F4\u63A5\u4E0B\u8F7D\u5B98\u65B9\u7248\u672C\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    m_scanJavaBtn = new QPushButton(tr("\u626B\u63CF\u672C\u673A Java"), page);
    m_scanJavaBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    m_scanJavaBtn->setCursor(Qt::PointingHandCursor);
    connect(m_scanJavaBtn, &QPushButton::clicked, this, &OnboardingWizard::onScanJava);
    toolbar->addWidget(m_scanJavaBtn);
    m_scanJavaText = new QLabel(
        tr("\u5C1A\u672A\u626B\u63CF \u00B7 \u5DF2\u6709 %1 \u4E2A\u8FD0\u884C\u65F6")
            .arg(SettingsManager::instance()->getJavaInstallations().size()), page);
    m_scanJavaText->setObjectName(QStringLiteral("obwMutedText"));
    toolbar->addWidget(m_scanJavaText);
    toolbar->addStretch();
    lay->addLayout(toolbar);

    QLabel *secTitle = makeSectionTitle(tr("\u5DF2\u5B89\u88C5\u7684 Java"));
    lay->addWidget(secTitle);

    QScrollArea *scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("obwScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMaximumHeight(180);
    m_javaListWidget = new QWidget(scroll);
    m_javaListWidget->setObjectName(QStringLiteral("obwJavaList"));
    m_javaListWidget->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *jList = new QVBoxLayout(m_javaListWidget);
    jList->setContentsMargins(10, 10, 10, 10);
    jList->setSpacing(8);
    scroll->setWidget(m_javaListWidget);
    lay->addWidget(scroll, 1);

    QLabel *dlTitle = makeSectionTitle(tr("\u4E0B\u8F7D Java\uFF08\u5B98\u65B9\u6E90\uFF09"));
    lay->addWidget(dlTitle);

    QHBoxLayout *dlCards = new QHBoxLayout();
    dlCards->setSpacing(12);
    struct DlInfo { int major; QString ver; QString tag; QString size; };
    const QVector<DlInfo> dlInfos = {
        { 8,  QStringLiteral("Java 8"),  tr("\u517C\u5BB9 1.7 \u2013 1.16"),  QStringLiteral("JRE \u00B7 87 MB") },
        { 17, QStringLiteral("Java 17"), tr("\u517C\u5BB9 1.17 \u2013 1.20"), QStringLiteral("JRE \u00B7 176 MB") },
        { 21, QStringLiteral("Java 21"), tr("\u517C\u5BB9 1.20.5+"),          QStringLiteral("JRE \u00B7 190 MB") },
        { 24, QStringLiteral("Java 24"), tr("\u6700\u65B0\u7248\u672C"),      QStringLiteral("JRE \u00B7 200 MB") },
    };
    for (const DlInfo &info : dlInfos) {
        QFrame *dlCard = new QFrame(page);
        dlCard->setObjectName(QStringLiteral("obwDlCard"));
        QVBoxLayout *dLay = new QVBoxLayout(dlCard);
        dLay->setContentsMargins(10, 12, 10, 10);
        dLay->setSpacing(2);
        QLabel *ver = new QLabel(info.ver, dlCard);
        ver->setObjectName(QStringLiteral("obwDlVer"));
        ver->setAlignment(Qt::AlignCenter);
        dLay->addWidget(ver);
        QLabel *tag = new QLabel(info.tag, dlCard);
        tag->setObjectName(QStringLiteral("obwDlTag"));
        tag->setAlignment(Qt::AlignCenter);
        dLay->addWidget(tag);
        QLabel *size = new QLabel(info.size, dlCard);
        size->setObjectName(QStringLiteral("obwDlSize"));
        size->setAlignment(Qt::AlignCenter);
        dLay->addWidget(size);
        QPushButton *dlBtn = new QPushButton(tr("\u4E0B\u8F7D"), dlCard);
        dlBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
        dlBtn->setCursor(Qt::PointingHandCursor);
        const int major = info.major;
        connect(dlBtn, &QPushButton::clicked, this, [this, major]() {
            // 用户重新点击：允许再次走「镜像源失败就回落官方源」的重试
            m_javaDlRetried = false;
            startJavaDownload(major);
        });
        dLay->addWidget(dlBtn);
        m_javaDlButtons.append(dlBtn);
        dlCards->addWidget(dlCard, 1);
    }
    lay->addLayout(dlCards);

    // 下载进度 / 结果提示（原来这里的按钮只写一行「请去设置里下载」的提示，等于点了没反应）
    m_javaDlStatusLabel = new QLabel(
        tr("\u70B9\u51FB\u4E0A\u65B9\u300C\u4E0B\u8F7D\u300D\u5373\u53EF\u76F4\u63A5\u5B89\u88C5 Java\uFF0C\u5B89\u88C5\u5B8C\u6210\u540E\u4F1A\u81EA\u52A8\u52A0\u5165\u4E0A\u65B9\u5217\u8868\u3002"),
        page);
    m_javaDlStatusLabel->setObjectName(QStringLiteral("hintLabel"));
    m_javaDlStatusLabel->setWordWrap(true);
    lay->addWidget(m_javaDlStatusLabel);

    // 接线 Java 下载器：进度、失败与解压完成都要能反馈到本页
    if (!m_javaDownloaderWired) {
        JavaDownloader *downloader = JavaDownloader::instance();
        if (downloader) {
            connect(downloader, &JavaDownloader::versionListFetched,
                    this, &OnboardingWizard::onJavaVersionListFetched);
            connect(downloader, &JavaDownloader::fetchError,
                    this, &OnboardingWizard::onJavaFetchError);
            connect(downloader, &JavaDownloader::downloadProgress,
                    this, &OnboardingWizard::onJavaDownloadProgress);
            connect(downloader, &JavaDownloader::downloadBytesProgress,
                    this, &OnboardingWizard::onJavaDownloadBytesProgress);
            connect(downloader, &JavaDownloader::downloadFailed,
                    this, &OnboardingWizard::onJavaDownloadFailed);
            connect(downloader, &JavaDownloader::extractCompleted,
                    this, &OnboardingWizard::onJavaExtractCompleted);
            connect(downloader, &JavaDownloader::extractFailed,
                    this, &OnboardingWizard::onJavaExtractFailed);
            m_javaDownloaderWired = true;
        }
    }

    m_stack->addWidget(page);
    refreshJavaList();
}

/* ============================================================
 * Step6 实例文件夹
 * ============================================================ */
void OnboardingWizard::buildStep4()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage4"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u5B9E\u4F8B\u6587\u4EF6\u5939\u7BA1\u7406"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u6E38\u620F\u5B9E\u4F8B\u4F1A\u4FDD\u5B58\u5728\u5B9E\u4F8B\u6587\u4EF6\u5939\u4E2D\uFF0C\u53EF\u8BBE\u7F6E\u4E00\u4E2A\u9ED8\u8BA4\u4F4D\u7F6E\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *toolbar = new QHBoxLayout();
    toolbar->setSpacing(10);
    QPushButton *addBtn = new QPushButton(tr("\u6DFB\u52A0\u6587\u4EF6\u5939"), page);
    addBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    addBtn->setCursor(Qt::PointingHandCursor);
    connect(addBtn, &QPushButton::clicked, this, &OnboardingWizard::onToggleAddFolder);
    toolbar->addWidget(addBtn);
    QLabel *hint = new QLabel(tr("\u65B0\u5B9E\u4F8B\u9ED8\u8BA4\u521B\u5EFA\u5728\u6807\u6CE8\u300C\u9ED8\u8BA4\u300D\u7684\u6587\u4EF6\u5939\u4E2D"), page);
    hint->setObjectName(QStringLiteral("obwMutedText"));
    toolbar->addWidget(hint);
    toolbar->addStretch();
    lay->addLayout(toolbar);

    m_folderListWidget = new QWidget(page);
    m_folderListWidget->setObjectName(QStringLiteral("obwFolderList"));
    m_folderListWidget->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *fList = new QVBoxLayout(m_folderListWidget);
    fList->setContentsMargins(12, 12, 12, 12);
    fList->setSpacing(8);
    // 同 m_accountListWidget：stretch=0 + vertical=Fixed（见 buildStep2Manual 注释）
    lay->addWidget(m_folderListWidget, 0);
    {
        QSizePolicy sp = m_folderListWidget->sizePolicy();
        sp.setVerticalPolicy(QSizePolicy::Fixed);
        sp.setHorizontalPolicy(QSizePolicy::Expanding);
        m_folderListWidget->setSizePolicy(sp);
    }
    refreshFolderList();

    // 添加文件夹面板
    m_addFolderPanel = new QWidget(page);
    m_addFolderPanel->setObjectName(QStringLiteral("obwFolderPanel"));
    m_addFolderPanel->setVisible(false);
    QVBoxLayout *pLay = new QVBoxLayout(m_addFolderPanel);
    pLay->setContentsMargins(20, 14, 20, 14);
    pLay->setSpacing(8);

    QLabel *panelTitle = new QLabel(tr("\u65B0\u5EFA\u5B9E\u4F8B\u6587\u4EF6\u5939"), m_addFolderPanel);
    panelTitle->setObjectName(QStringLiteral("obwSectionTitleLabel"));
    pLay->addWidget(panelTitle);

    QLabel *nameLabel = new QLabel(tr("\u6587\u4EF6\u5939\u540D\u79F0"), m_addFolderPanel);
    nameLabel->setObjectName(QStringLiteral("obwFieldLabel"));
    pLay->addWidget(nameLabel);
    m_newFolderName = new QLineEdit(m_addFolderPanel);
    m_newFolderName->setObjectName(QStringLiteral("obwInput"));
    m_newFolderName->setPlaceholderText(tr("\u4F8B\u5982\uFF1A\u5149\u5F71\u6574\u5408\u5305\u5E93"));
    pLay->addWidget(m_newFolderName);

    QLabel *pathLabel = new QLabel(tr("\u8DEF\u5F84"), m_addFolderPanel);
    pathLabel->setObjectName(QStringLiteral("obwFieldLabel"));
    pLay->addWidget(pathLabel);
    QHBoxLayout *pathRow = new QHBoxLayout();
    pathRow->setSpacing(8);
    m_newFolderPath = new QLineEdit(m_addFolderPanel);
    m_newFolderPath->setObjectName(QStringLiteral("obwInput"));
    m_newFolderPath->setText(QDir::homePath() + QStringLiteral("/.minecraft/instances"));
    pathRow->addWidget(m_newFolderPath, 1);
    QPushButton *browseBtn = new QPushButton(tr("\u6D4F\u89C8\u2026"), m_addFolderPanel);
    browseBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    browseBtn->setCursor(Qt::PointingHandCursor);
    connect(browseBtn, &QPushButton::clicked, this, [this]() {
        m_footerHint->setText(tr("\u6587\u4EF6\u5939\u9009\u62E9\u5668\u5C06\u5728\u5B8C\u6210\u5F15\u5BFC\u540E\u63D0\u4F9B\uFF0C\u53EF\u624B\u52A8\u8F93\u5165\u8DEF\u5F84\u3002"));
    });
    pathRow->addWidget(browseBtn);
    pLay->addLayout(pathRow);

    QHBoxLayout *btns = new QHBoxLayout();
    btns->addStretch();
    QPushButton *cancelBtn = new QPushButton(tr("\u53D6\u6D88"), m_addFolderPanel);
    cancelBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    QPushButton *createBtn = new QPushButton(tr("\u521B\u5EFA\u5E76\u6DFB\u52A0"), m_addFolderPanel);
    createBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    createBtn->setCursor(Qt::PointingHandCursor);
    connect(cancelBtn, &QPushButton::clicked, this, &OnboardingWizard::onToggleAddFolder);
    connect(createBtn, &QPushButton::clicked, this, &OnboardingWizard::onAddFolder);
    btns->addWidget(cancelBtn);
    btns->addWidget(createBtn);
    pLay->addLayout(btns);

    lay->addWidget(m_addFolderPanel);

    m_stack->addWidget(page);
}

/* ============================================================
 * Step7 样式设置
 * ============================================================ */
void OnboardingWizard::buildStep5()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPage5"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u4E2A\u6027\u5316\u5916\u89C2"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("\u9009\u62E9\u4E3B\u9898\u3001\u80CC\u666F\u4E0E\u5F3A\u8C03\u8272\uFF0C\u8BA9\u65B9\u5757\u76D2\u5B50\u770B\u8D77\u6765\u50CF\u4F60\u7684\u542F\u52A8\u5668\u3002\u6240\u6709\u8C03\u6574\u5B9E\u65F6\u751F\u6548\u3002"), page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    QHBoxLayout *cols = new QHBoxLayout();
    cols->setSpacing(14);

    // 左列：主题 + 背景
    QVBoxLayout *leftCol = new QVBoxLayout();
    leftCol->setSpacing(14);

    QFrame *themeBlock = new QFrame(page);
    themeBlock->setObjectName(QStringLiteral("obwStyleBlock"));
    QVBoxLayout *tLay = new QVBoxLayout(themeBlock);
    tLay->setContentsMargins(18, 14, 18, 14);
    tLay->setSpacing(10);
    QLabel *tTitle = new QLabel(tr("\u4E3B\u9898\u6A21\u5F0F"), themeBlock);
    tTitle->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    tLay->addWidget(tTitle);

    QHBoxLayout *themeRow = new QHBoxLayout();
    themeRow->setSpacing(12);
    const QStringList themeNames = { tr("\u6D45\u8272"), tr("\u6DF1\u8272") };
    QButtonGroup *themeGroup = new QButtonGroup(this);
    themeGroup->setExclusive(true);
    for (int i = 0; i < 2; ++i) {
        // 主题卡片：顶部 mini UI 缩略图 + 底部标签
        QPushButton *card = new QPushButton(themeBlock);
        card->setObjectName(QStringLiteral("obwThemeCard"));
        card->setCheckable(true);
        card->setCursor(Qt::PointingHandCursor);
        card->setMinimumHeight(112);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        card->setFlat(true);

        QVBoxLayout *cLay = new QVBoxLayout(card);
        cLay->setContentsMargins(8, 8, 8, 8);
        cLay->setSpacing(6);

        // mini UI 预览（对应 HTML .theme-preview：顶栏 + 侧栏 + 内容行）
        QWidget *preview = new QWidget(card);
        preview->setObjectName(QStringLiteral("obwThemePreview"));
        preview->setProperty("mode", i == 0 ? QStringLiteral("light") : QStringLiteral("dark"));
        preview->setFixedHeight(72);
        preview->setMinimumHeight(72);
        preview->setMaximumHeight(72);
        QVBoxLayout *pLay = new QVBoxLayout(preview);
        pLay->setContentsMargins(6, 5, 6, 5);
        pLay->setSpacing(5);

        QHBoxLayout *bar = new QHBoxLayout();
        bar->setSpacing(4);
        for (int c = 0; c < 3; ++c) {
            QLabel *dot = new QLabel(preview);
            dot->setObjectName(QStringLiteral("obwPreviewDot"));
            dot->setFixedSize(8, 8);
            bar->addWidget(dot);
        }
        bar->addStretch();
        pLay->addLayout(bar);

        QHBoxLayout *body = new QHBoxLayout();
        body->setSpacing(6);
        QLabel *side = new QLabel(preview);
        side->setObjectName(QStringLiteral("obwPreviewSide"));
        side->setFixedSize(28, 44);
        body->addWidget(side);
        // 用 QWidget 容器避免嵌套 layout 引用问题
        QWidget *mainContainer = new QWidget(preview);
        QVBoxLayout *main = new QVBoxLayout(mainContainer);
        main->setContentsMargins(0, 0, 0, 0);
        main->setSpacing(5);
        QLabel *line1 = new QLabel(mainContainer);
        line1->setObjectName(QStringLiteral("obwPreviewLine"));
        line1->setFixedHeight(8);
        QLabel *line2 = new QLabel(mainContainer);
        line2->setObjectName(QStringLiteral("obwPreviewLine"));
        line2->setFixedSize(54, 8);
        QLabel *accent = new QLabel(mainContainer);
        accent->setObjectName(QStringLiteral("obwPreviewAccent"));
        accent->setFixedHeight(8);
        main->addWidget(line1);
        main->addWidget(line2);
        main->addWidget(accent);
        body->addWidget(mainContainer, 1);
        pLay->addLayout(body, 1);

        cLay->addWidget(preview);

        QLabel *label = new QLabel(themeNames.at(i), card);
        label->setObjectName(QStringLiteral("obwThemeCardLabel"));
        label->setAlignment(Qt::AlignCenter);
        cLay->addWidget(label);

        themeGroup->addButton(card, i);
        themeRow->addWidget(card, 1);
    }
    tLay->addLayout(themeRow);
    connect(themeGroup, &QButtonGroup::idClicked, this,
            [this](int idx) { onPickTheme(idx == 1); });
    const bool isDark = (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme);
    if (isDark) {
        themeGroup->button(1)->setChecked(true);
    } else {
        themeGroup->button(0)->setChecked(true);
    }
    leftCol->addWidget(themeBlock);

    QFrame *bgBlock = new QFrame(page);
    bgBlock->setObjectName(QStringLiteral("obwStyleBlock"));
    QVBoxLayout *bLay = new QVBoxLayout(bgBlock);
    bLay->setContentsMargins(18, 14, 18, 14);
    bLay->setSpacing(10);
    QLabel *bTitle = new QLabel(tr("\u7A97\u53E3\u80CC\u666F"), bgBlock);
    bTitle->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    bLay->addWidget(bTitle);

    // ── 三种背景模式：经典 / 纯色 / 图片（并排 tab 卡片） ──
    QHBoxLayout *modeRow = new QHBoxLayout();
    modeRow->setSpacing(8);
    QButtonGroup *bgGroup = new QButtonGroup(this);
    bgGroup->setExclusive(true);
    struct BgModeDef { QString name; QString hint; QString icon; };
    const QVector<BgModeDef> modeDefs = {
        { tr("\u7ECF\u5178"), tr("\u9ED8\u8BA4\u6E10\u53D8\u80CC\u666F"), QStringLiteral("\u25C6") },
        { tr("\u7EAF\u8272"), tr("\u5355\u8272\u80CC\u666F"), QStringLiteral("\u25CF") },
        { tr("\u56FE\u7247"), tr("\u81EA\u5B9A\u4E49\u56FE\u7247"), QStringLiteral("\u25A3") },
        { tr("\u6D41\u5149"), tr("\u52A8\u6001\u6D41\u5149\u80CC\u666F"), QStringLiteral("\u2726") },
        { tr("\u65CB\u8F6C"), tr("\u65CB\u8F6C\u5168\u666F\u80CC\u666F"), QStringLiteral("\u21BB") },
    };
    for (int i = 0; i < modeDefs.size(); ++i) {
        QPushButton *modeBtn = new QPushButton(bgBlock);
        modeBtn->setObjectName(QStringLiteral("obwBgModeBtn"));
        modeBtn->setCheckable(true);
        modeBtn->setCursor(Qt::PointingHandCursor);
        modeBtn->setFlat(true);
        modeBtn->setMinimumHeight(68);
        modeBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        QVBoxLayout *mLay = new QVBoxLayout(modeBtn);
        mLay->setContentsMargins(6, 8, 6, 8);
        mLay->setSpacing(2);
        QLabel *iconL = new QLabel(modeDefs.at(i).icon, modeBtn);
        iconL->setObjectName(QStringLiteral("obwBgModeIcon"));
        iconL->setAlignment(Qt::AlignCenter);
        mLay->addWidget(iconL);
        QLabel *nameL = new QLabel(modeDefs.at(i).name, modeBtn);
        nameL->setObjectName(QStringLiteral("obwBgModeName"));
        nameL->setAlignment(Qt::AlignCenter);
        mLay->addWidget(nameL);
        QLabel *hintL = new QLabel(modeDefs.at(i).hint, modeBtn);
        hintL->setObjectName(QStringLiteral("obwBgModeHint"));
        hintL->setAlignment(Qt::AlignCenter);
        mLay->addWidget(hintL);

        bgGroup->addButton(modeBtn, i);
        modeRow->addWidget(modeBtn, 1);
    }
    bLay->addLayout(modeRow);
    connect(bgGroup, &QButtonGroup::idClicked, this, [this](int idx) {
        onPickBg(idx);
        if (m_bgSubStack)
            m_bgSubStack->setCurrentIndex(idx);
    });

    // ── 背景子项区（随模式切换） ──
    m_bgSubStack = new QStackedWidget(bgBlock);
    m_bgSubStack->setObjectName(QStringLiteral("obwBgSubStack"));

    // 子项 0：经典 —— 说明
    {
        QWidget *classicPage = new QWidget(m_bgSubStack);
        QVBoxLayout *cpLay = new QVBoxLayout(classicPage);
        cpLay->setContentsMargins(4, 2, 4, 2);
        QLabel *classicDesc = new QLabel(
            tr("\u4F7F\u7528\u7ECF\u5178\u7684\u6E10\u53D8\u80CC\u666F\uFF0C\u7B80\u6D01\u8212\u9002\uFF0C\u9002\u5408\u5927\u591A\u6570\u4EBA\u3002"),
            classicPage);
        classicDesc->setObjectName(QStringLiteral("obwBgSubDesc"));
        classicDesc->setWordWrap(true);
        cpLay->addWidget(classicDesc);
        m_bgSubStack->addWidget(classicPage);
    }

    // 子项 1：纯色 —— 预设色 + 自定义
    {
        QWidget *solidPage = new QWidget(m_bgSubStack);
        QVBoxLayout *spLay = new QVBoxLayout(solidPage);
        spLay->setContentsMargins(4, 2, 4, 2);
        spLay->setSpacing(8);

        QHBoxLayout *colorRow = new QHBoxLayout();
        colorRow->setSpacing(10);
        QButtonGroup *colorGroup = new QButtonGroup(this);
        colorGroup->setExclusive(true);
        const QStringList presetColors = {
            QStringLiteral("#10B981"), QStringLiteral("#6366F1"),
            QStringLiteral("#EC4899"), QStringLiteral("#F59E0B"),
            QStringLiteral("#06B6D4"), QStringLiteral("#64748B"),
        };
        for (int i = 0; i < presetColors.size(); ++i) {
            QPushButton *sw = new QPushButton(solidPage);
            sw->setObjectName(QStringLiteral("obwColorSwatch"));
            sw->setFixedSize(30, 30);
            sw->setCheckable(true);
            sw->setCursor(Qt::PointingHandCursor);
            sw->setProperty("hex", presetColors.at(i));
            const QString hex = presetColors.at(i);
            sw->setStyleSheet(QStringLiteral(
                "background-color: %1; border-radius: 14px;"
                "border: 2px solid transparent; color: #FFFFFF; font-size: 12px; font-weight: 800;")
                .arg(hex));
            colorGroup->addButton(sw, i);
            m_colorSwatches.append(sw);
            colorRow->addWidget(sw);
            connect(sw, &QPushButton::toggled, this, [this, sw, hex](bool on) {
                sw->setText(on ? QStringLiteral("\u2713") : QString());
                sw->setStyleSheet(QStringLiteral(
                    "background-color: %1; border-radius: 15px;"
                    "border: 2px solid %2; color: #FFFFFF; font-size: 13px; font-weight: 800;")
                    .arg(hex, on ? QStringLiteral("#FFFFFF") : QStringLiteral("rgba(255,255,255,0.35)")));
            });
        }
        colorRow->addStretch();
        spLay->addLayout(colorRow);

        QPushButton *customBtn = new QPushButton(tr("\u81EA\u5B9A\u4E49\u989C\u8272\u2026"), solidPage);
        customBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
        customBtn->setCursor(Qt::PointingHandCursor);
        connect(customBtn, &QPushButton::clicked, this, [this]() {
            const QColor cur = QColor(BackgroundManager::instance()->solidColor());
            // 应用内嵌颜色弹窗：原生 QColorDialog 在手机上以独立系统小窗口弹出，
            // 遮罩盖不满、缩放错位（与 beta8 修过的弹窗问题同类）
            const QColor c = AppColorDialog::getColor(cur.isValid() ? cur : QColor(QStringLiteral("#10B981")),
                                                    this, tr("\u9009\u62E9\u80CC\u666F\u989C\u8272"));
            if (!c.isValid())
                return;
            onPickSolidColor(c.name());
            // 若与预设色匹配则同步选中色块，否则取消全部选中
            bool matched = false;
            for (int i = 0; i < m_colorSwatches.size(); ++i) {
                const QString hex = m_colorSwatches.at(i)->property("hex").toString();
                const bool on = hex.compare(c.name(), Qt::CaseInsensitive) == 0;
                m_colorSwatches.at(i)->setChecked(on);
                if (on)
                    matched = true;
            }
            Q_UNUSED(matched);
        });
        spLay->addWidget(customBtn, 0, Qt::AlignLeft);
        m_bgSubStack->addWidget(solidPage);
    }

    // 子项 2：图片 —— 预览 + 路径 + 浏览
    {
        QWidget *imagePage = new QWidget(m_bgSubStack);
        QHBoxLayout *ipLay = new QHBoxLayout(imagePage);
        ipLay->setContentsMargins(4, 2, 4, 2);
        ipLay->setSpacing(10);

        m_imagePreview = new QLabel(imagePage);
        m_imagePreview->setObjectName(QStringLiteral("obwImagePreview"));
        m_imagePreview->setFixedSize(104, 64);
        m_imagePreview->setAlignment(Qt::AlignCenter);
        m_imagePreview->setText(tr("\u672A\u9009\u62E9\u56FE\u7247"));
        ipLay->addWidget(m_imagePreview);

        QWidget *imgInfo = new QWidget(imagePage);
        QVBoxLayout *iiLay = new QVBoxLayout(imgInfo);
        iiLay->setContentsMargins(0, 0, 0, 0);
        iiLay->setSpacing(6);
        m_imagePathLabel = new QLabel(tr("\u9009\u62E9\u4E00\u5F20\u56FE\u7247\u4F5C\u4E3A\u542F\u52A8\u5668\u80CC\u666F"), imgInfo);
        m_imagePathLabel->setObjectName(QStringLiteral("obwBgPathLabel"));
        m_imagePathLabel->setWordWrap(true);
        iiLay->addWidget(m_imagePathLabel);
        QPushButton *browseBtn = new QPushButton(tr("\u9009\u62E9\u56FE\u7247\u2026"), imgInfo);
        browseBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
        browseBtn->setCursor(Qt::PointingHandCursor);
        connect(browseBtn, &QPushButton::clicked, this, &OnboardingWizard::onBrowseImage);
        iiLay->addWidget(browseBtn);
        ipLay->addWidget(imgInfo, 1);
        m_bgSubStack->addWidget(imagePage);
    }

    // 子项 3：流光 —— 动态流光背景说明
    {
        QWidget *flowPage = new QWidget(m_bgSubStack);
        QVBoxLayout *fpLay = new QVBoxLayout(flowPage);
        fpLay->setContentsMargins(4, 2, 4, 2);
        QLabel *flowDesc = new QLabel(
            tr("\u4F7F\u7528\u52A8\u6001\u6D41\u5149\u80CC\u666F\uFF0C\u5F69\u8272\u5149\u6591\u7F13\u6162\u6F02\u79FB\uFF0C\u4EA4\u9523\u6253\u626B\u7684\u5149\u675F\u589E\u6DFB\u6D3B\u529B\u3002"),
            flowPage);
        flowDesc->setObjectName(QStringLiteral("obwBgSubDesc"));
        flowDesc->setWordWrap(true);
        fpLay->addWidget(flowDesc);
        m_bgSubStack->addWidget(flowPage);
    }

    // 子项 4：旋转 —— 旋转全景背景说明 + 选图
    {
        QWidget *rotatePage = new QWidget(m_bgSubStack);
        QVBoxLayout *rpLay = new QVBoxLayout(rotatePage);
        rpLay->setContentsMargins(4, 2, 4, 2);
        rpLay->setSpacing(8);
        QLabel *rotateDesc = new QLabel(
            tr("\u80CC\u666F\u56FE\u7247\u5C06\u7F13\u6162\u65CB\u8F6C\uFF0C\u5982\u300A\u6211\u7684\u4E16\u754C\u300B\u542F\u52A8\u754C\u9762\u822C\u6C89\u6D78\uFF0C\u65CB\u8F6C\u4F7F\u7528\u300C\u56FE\u7247\u300D\u6A21\u5F0F\u4E2D\u9009\u62E9\u7684\u56FE\u7247\u3002"),
            rotatePage);
        rotateDesc->setObjectName(QStringLiteral("obwBgSubDesc"));
        rotateDesc->setWordWrap(true);
        rpLay->addWidget(rotateDesc);
        QPushButton *rotateBrowse = new QPushButton(tr("\u9009\u62E9\u56FE\u7247\u2026"), rotatePage);
        rotateBrowse->setObjectName(QStringLiteral("obwBtnSecondary"));
        rotateBrowse->setCursor(Qt::PointingHandCursor);
        connect(rotateBrowse, &QPushButton::clicked, this, [this]() {
            const QString path = QFileDialog::getOpenFileName(
                this, tr("\u9009\u62E9\u80CC\u666F\u56FE\u7247"), QDir::homePath(),
                tr("\u56FE\u7247\u6587\u4EF6 (*.png *.jpg *.jpeg *.bmp *.webp)"));
            if (path.isEmpty())
                return;
            BackgroundManager *bg = BackgroundManager::instance();
            bg->setMode(BackgroundManager::Rotating);
            bg->setImagePath(path);
            bg->saveToSettings();
            updateImagePreview(path);
            m_footerHint->setText(tr("\u65CB\u8F6C\u80CC\u666F\u56FE\u7247\u5DF2\u5E94\u7528\u3002"));
        });
        rpLay->addWidget(rotateBrowse, 0, Qt::AlignLeft);
        m_bgSubStack->addWidget(rotatePage);
    }

    bLay->addWidget(m_bgSubStack);

    // ── 初始化：同步 BackgroundManager 当前状态 ──
    {
        BackgroundManager *bgm = BackgroundManager::instance();
        switch (bgm->currentMode()) {
        case BackgroundManager::SolidColor: {
            bgGroup->button(1)->setChecked(true);
            m_bgSubStack->setCurrentIndex(1);
            const QString cur = bgm->solidColor();
            for (int i = 0; i < m_colorSwatches.size(); ++i) {
                const QString hex = m_colorSwatches.at(i)->property("hex").toString();
                m_colorSwatches.at(i)->setChecked(hex.compare(cur, Qt::CaseInsensitive) == 0);
            }
            break;
        }
        case BackgroundManager::Image: {
            bgGroup->button(2)->setChecked(true);
            m_bgSubStack->setCurrentIndex(2);
            updateImagePreview(bgm->imagePath());
            break;
        }
        case BackgroundManager::FlowLight: {
            bgGroup->button(3)->setChecked(true);
            m_bgSubStack->setCurrentIndex(3);
            break;
        }
        case BackgroundManager::Rotating: {
            bgGroup->button(4)->setChecked(true);
            m_bgSubStack->setCurrentIndex(4);
            updateImagePreview(bgm->imagePath());
            break;
        }
        case BackgroundManager::Classic:
        default:
            bgGroup->button(0)->setChecked(true);
            m_bgSubStack->setCurrentIndex(0);
            break;
        }
    }
    leftCol->addWidget(bgBlock);
    cols->addLayout(leftCol, 1);

    // 右列：强调色 + 界面细节
    QVBoxLayout *rightCol = new QVBoxLayout();
    rightCol->setSpacing(14);

    QFrame *accentBlock = new QFrame(page);
    accentBlock->setObjectName(QStringLiteral("obwStyleBlock"));
    QVBoxLayout *aLay = new QVBoxLayout(accentBlock);
    aLay->setContentsMargins(18, 14, 18, 14);
    aLay->setSpacing(10);
    QLabel *aTitle = new QLabel(tr("\u5F3A\u8C03\u8272"), accentBlock);
    aTitle->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    aLay->addWidget(aTitle);

    // 色板直接用「设置 > 界面 > 主题色」的同一份预设（ThemeManager::presetColors），
    // 不再在引导里另藏一套写死的颜色：两边选项一致，当前主题色也永远能找到对应色块。
    const QList<ThemeManager::PresetColor> accentPresets =
        ThemeManager::instance()->presetColors();

    // 16 个色块一行放不下（窄窗口 / 手机上更明显），用流式布局自动换行
    FlowLayout *swatchRow = new FlowLayout(nullptr, 0, 10, 10);
    QButtonGroup *accentGroup = new QButtonGroup(this);
    accentGroup->setExclusive(true);
    for (int i = 0; i < accentPresets.size(); ++i) {
        const ThemeManager::PresetColor preset = accentPresets.at(i);
        QPushButton *swatch = new QPushButton(accentBlock);
        swatch->setObjectName(QStringLiteral("obwAccentSwatch"));
        swatch->setFixedSize(32, 32);
        swatch->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        swatch->setCursor(Qt::PointingHandCursor);
        swatch->setCheckable(true);
        swatch->setFlat(true);
        swatch->setToolTip(preset.name + QStringLiteral(" \u00B7 ") + preset.color);
        swatch->setProperty("accentHex", preset.color);
        accentGroup->addButton(swatch, i);
        swatchRow->addWidget(swatch);
    }
    aLay->addLayout(swatchRow);

    m_accentNameLabel = new QLabel(accentBlock);
    m_accentNameLabel->setObjectName(QStringLiteral("obwAccentName"));
    m_accentNameLabel->setWordWrap(true);
    aLay->addWidget(m_accentNameLabel);

    // 色块样式的唯一出口：底色固定为预设色，对勾与描边取对勾在底色上看得清的颜色，
    // 免得白/黄/天蓝这类浅色块上「白对勾看不见」、深色块上又「黑对勾看不见」。
    const auto readableOn = [](const QColor &bg) -> QColor {
        // 相对亮度决定取深色还是白色对勾（0.23 是白/深两色对比度相等的分界）
        const auto toLinear = [](int v) {
            const double c = v / 255.0;
            return c <= 0.03928 ? c / 12.92 : qPow((c + 0.055) / 1.055, 2.4);
        };
        const double lum = 0.2126 * toLinear(bg.red()) + 0.7152 * toLinear(bg.green())
                           + 0.0722 * toLinear(bg.blue());
        return lum > 0.23 ? QColor(QStringLiteral("#1F2937"))
                          : QColor(QStringLiteral("#FFFFFF"));
    };
    // 对勾用 U+2713（U+2714 在 Windows 会被彩色 emoji 字体接管，固定渲染成紫色，
    // 怎么设 color 都不变；U+2713 才会吃 QSS 的 color），颜色按底色明暗取深/白
    const auto applySwatchStyle = [readableOn](QPushButton *swatch, bool on) {
        const QString hex = swatch->property("accentHex").toString();
        const QColor ink = readableOn(QColor(hex));
        const QString inkHex = ink.name();
        const bool lightSwatch = inkHex.compare(QStringLiteral("#ffffff"),
                                                Qt::CaseInsensitive) != 0;
        const QString border = on ? inkHex
                                  : (lightSwatch ? QStringLiteral("rgba(0,0,0,0.20)")
                                                 : QStringLiteral("rgba(255,255,255,0.35)"));
        swatch->setText(on ? QStringLiteral("\u2713") : QString());
        swatch->setStyleSheet(QStringLiteral(
            "background-color: %1; border-radius: 16px;"
            "border: 2px solid %2; color: %3; font-size: 13px; font-weight: 800;")
            .arg(hex, border, inkHex));
    };

    // 选中色块显示对勾（内联 QSS 无法写 :checked，用代码切换）
    for (int i = 0; i < accentPresets.size(); ++i) {
        QPushButton *swatch = qobject_cast<QPushButton *>(accentGroup->button(i));
        if (!swatch)
            continue;
        applySwatchStyle(swatch, false);
        connect(swatch, &QPushButton::toggled, this, [applySwatchStyle, swatch](bool on) {
            applySwatchStyle(swatch, on);
        });
    }
    connect(accentGroup, &QButtonGroup::idClicked, this,
            [this, accentPresets](int idx) {
                if (idx < 0 || idx >= accentPresets.size())
                    return;
                onPickAccent(accentPresets.at(idx).color);
            });
    // 自定义色（不在预设里）不点亮任何色块，只在下方标出实际色值，
    // 避免像以前那样被回落到第 0 格、把一个不是当前色的色块标成「当前强调色」
    m_accentGroup = accentGroup;
    syncAccentSelection();
    rightCol->addWidget(accentBlock);

    QFrame *detailBlock = new QFrame(page);
    detailBlock->setObjectName(QStringLiteral("obwStyleBlock"));
    QVBoxLayout *dLay = new QVBoxLayout(detailBlock);
    dLay->setContentsMargins(18, 14, 18, 14);
    dLay->setSpacing(6);
    QLabel *dTitle = new QLabel(tr("\u754C\u9762\u7EC6\u8282"), detailBlock);
    dTitle->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    dLay->addWidget(dTitle);

    CustomCheckBox *fps = new CustomCheckBox(tr("\u542F\u52A8\u6E38\u620F\u65F6\u663E\u793A FPS"), detailBlock);
    fps->setChecked(true);
    CustomCheckBox *glass = new CustomCheckBox(tr("\u73BB\u7483\u62DF\u6001\u6548\u679C"), detailBlock);
    glass->setChecked(true);
    CustomCheckBox *anim = new CustomCheckBox(tr("\u5E73\u6ED1\u52A8\u753B"), detailBlock);
    anim->setChecked(true);
    dLay->addWidget(fps);
    dLay->addWidget(glass);
    dLay->addWidget(anim);
    rightCol->addWidget(detailBlock);
    cols->addLayout(rightCol, 1);

    lay->addLayout(cols, 1);

    m_stack->addWidget(page);
}

/* ============================================================
 * 安卓专属步骤：安装图形层
 * 手机只有 OpenGL ES，电脑版 Minecraft 要靠图形层（窗口层 libglfw.so + GL 翻译层
 * + LWJGL 原生库）把画面翻译过来。图形层不再随安装包内置，这一页让用户第一次
 * 就知道这回事，并当场从依赖清单下载安装。
 * ============================================================ */
void OnboardingWizard::buildStepGraphics()
{
    if (!AndroidGraphicsLayer::isSupported()) {
        return;   // 桌面 / 鸿蒙没有这一步
    }

    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPageGraphics"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(32, 20, 32, 16);
    lay->setSpacing(10);

    OutlinedLabel *title = new OutlinedLabel(tr("\u5B89\u88C5\u56FE\u5F62\u5C42"), page);
    title->setObjectName(QStringLiteral("obwPageTitle"));
    lay->addWidget(title);

    QLabel *desc = new QLabel(
        tr("手机只有 OpenGL ES，电脑版《我的世界》要跑起来，得先把画面翻译成手机能画的样子。"
           "这一层叫图形层，不随方块盒子安装包内置，第一次用到时在这里下载安装，"
           "装好后启动游戏会自动用它。"),
        page);
    desc->setObjectName(QStringLiteral("obwPageDesc"));
    desc->setWordWrap(true);
    lay->addWidget(desc);
    lay->addSpacing(8);

    // ── 状态卡 ──
    QFrame *statusBlock = new QFrame(page);
    statusBlock->setObjectName(QStringLiteral("obwStyleBlock"));
    QVBoxLayout *sLay = new QVBoxLayout(statusBlock);
    sLay->setContentsMargins(18, 14, 18, 14);
    sLay->setSpacing(8);

    QLabel *statusTitle = new QLabel(tr("\u56FE\u5F62\u5C42\u72B6\u6001"), statusBlock);
    statusTitle->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    sLay->addWidget(statusTitle);

    m_obGfxStatus = new QLabel(tr("\u6B63\u5728\u68C0\u6D4B\u2026"), statusBlock);
    m_obGfxStatus->setObjectName(QStringLiteral("obwJavaVer"));
    m_obGfxStatus->setWordWrap(true);
    sLay->addWidget(m_obGfxStatus);

    m_obGfxDetail = new QLabel(QString(), statusBlock);
    m_obGfxDetail->setObjectName(QStringLiteral("obwJavaPath"));
    m_obGfxDetail->setWordWrap(true);
    m_obGfxDetail->setTextInteractionFlags(Qt::TextSelectableByMouse);
    sLay->addWidget(m_obGfxDetail);

    m_obGfxProgress = new QLabel(QString(), statusBlock);
    m_obGfxProgress->setObjectName(QStringLiteral("obwJavaPath"));
    m_obGfxProgress->setWordWrap(true);
    sLay->addWidget(m_obGfxProgress);

    // ── 渲染层 ──
    QHBoxLayout *renderRow = new QHBoxLayout();
    renderRow->setSpacing(10);
    QLabel *renderLabel = new QLabel(tr("\u6E32\u67D3\u5C42"), statusBlock);
    renderLabel->setObjectName(QStringLiteral("obwStyleBlockTitle"));
    renderRow->addWidget(renderLabel);
    m_obGfxRendererCombo = new QComboBox(statusBlock);
    m_obGfxRendererCombo->addItem(tr("\u81EA\u52A8\uFF08\u63A8\u8350\uFF09"),
                                  static_cast<int>(MobileGraphicsSettings::Renderer::Auto));
    m_obGfxRendererCombo->addItem(tr("GL4ES\uFF08\u8001\u7248\u672C\uFF09"),
                                  static_cast<int>(MobileGraphicsSettings::Renderer::Gl4es));
    m_obGfxRendererCombo->addItem(tr("MobileGlues\uFF08\u65B0\u7248 / \u5149\u5F71\uFF09"),
                                  static_cast<int>(MobileGraphicsSettings::Renderer::MobileGlues));
    m_obGfxRendererCombo->setCurrentIndex(
        m_obGfxRendererCombo->findData(static_cast<int>(MobileGraphicsSettings::renderer())));
    renderRow->addWidget(m_obGfxRendererCombo, 1);
    sLay->addLayout(renderRow);

    QLabel *renderHint = new QLabel(
        tr("不确定就选自动：1.17 以后的版本用 MobileGlues，更早的版本用 GL4ES。"), statusBlock);
    renderHint->setObjectName(QStringLiteral("obwJavaPath"));
    renderHint->setWordWrap(true);
    sLay->addWidget(renderHint);

    // ── 按钮 ──
    QHBoxLayout *actions = new QHBoxLayout();
    actions->setSpacing(10);
    m_obGfxPrimaryBtn = new QPushButton(tr("\u4E0B\u8F7D\u5E76\u5B89\u88C5\u56FE\u5F62\u5C42"), statusBlock);
    m_obGfxPrimaryBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    m_obGfxPrimaryBtn->setCursor(Qt::PointingHandCursor);
    QPushButton *redetectBtn = new QPushButton(tr("\u91CD\u65B0\u68C0\u6D4B"), statusBlock);
    redetectBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    redetectBtn->setCursor(Qt::PointingHandCursor);
    actions->addWidget(m_obGfxPrimaryBtn);
    actions->addWidget(redetectBtn);
    actions->addStretch();
    sLay->addLayout(actions);

    lay->addWidget(statusBlock);
    lay->addStretch();

    connect(m_obGfxRendererCombo, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!m_obGfxRendererCombo)
            return;
        MobileGraphicsSettings::setRenderer(static_cast<MobileGraphicsSettings::Renderer>(
            m_obGfxRendererCombo->currentData().toInt()));
        refreshOnboardingGraphics();
    });
    connect(redetectBtn, &QPushButton::clicked, this, [this]() {
        if (m_obGfxProgress)
            m_obGfxProgress->clear();
        m_obGfxNotice.clear();
        if (RuntimeDependencyManager *deps = RuntimeDependencyManager::instance()) {
            if (!deps->isChecking())
                deps->checkForUpdates(this, true);
        }
        refreshOnboardingGraphics();
    });
    connect(m_obGfxPrimaryBtn, &QPushButton::clicked, this,
            &OnboardingWizard::installOnboardingGraphics);

    m_stack->addWidget(page);
    m_graphicsPage = page;

    // 图形层包的下载进度 / 结果：只接一次，且只认图形层那几项，
    // 免得用户在这一页时被 Java 运行环境的安装进度串台
    if (RuntimeDependencyManager *deps = RuntimeDependencyManager::instance()) {
        connect(deps, &RuntimeDependencyManager::installProgress, this,
                [this, deps](const QString &id, int percent, const QString &stage) {
            if (deps->dependencyById(id).kind.compare(QStringLiteral("graphics"),
                                                      Qt::CaseInsensitive) != 0)
                return;
            if (m_obGfxProgress) {
                m_obGfxProgress->setText(stage +
                    (percent > 0 ? QStringLiteral(" (%1%)").arg(percent) : QString()));
            }
        });
        connect(deps, &RuntimeDependencyManager::installFinished, this,
                [this, deps](const QString &id, bool success, const QString &message) {
            if (deps->dependencyById(id).kind.compare(QStringLiteral("graphics"),
                                                      Qt::CaseInsensitive) != 0)
                return;
            m_obGfxBusy = false;
            if (m_obGfxProgress) {
                m_obGfxProgress->setText(success
                    ? tr("\u56FE\u5F62\u5C42\u5B89\u88C5\u5B8C\u6210")
                    : message);
            }
            MobileGraphicsSettings::setOnboardingAcknowledged(true);
            refreshOnboardingGraphics();
        });
        connect(deps, &RuntimeDependencyManager::checkStarted, this,
                [this]() { refreshOnboardingGraphics(); });
        connect(deps, &RuntimeDependencyManager::dependenciesChanged, this,
                [this]() { refreshOnboardingGraphics(); });
        // 清单查完：如果用户点了「下载并安装图形层」但还没拿到清单，这里接着开始下载
        connect(deps, &RuntimeDependencyManager::checkFinished, this,
                [this, deps](bool success, const QString &message) {
            if (!m_graphicsPage)
                return;
            if (m_obGfxAutoInstall) {
                m_obGfxAutoInstall = false;
                QString installId;
                for (const RuntimeDependency &dependency : deps->dependencies()) {
                    if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) == 0
                        && dependency.isDownloadable() && dependency.isPending()) {
                        installId = dependency.id;
                        break;
                    }
                }
                if (!installId.isEmpty()) {
                    deps->install(installId);
                    return;
                }
                m_obGfxBusy = false;
                if (!success)
                    m_obGfxNotice = tr("获取图形层清单失败：%1").arg(message);
                else
                    m_obGfxNotice = tr("图形层包还没发布，暂时装不了；可以先继续，"
                                       "之后到「设置 → 图形层」重试。");
            }
            refreshOnboardingGraphics();
        });
    }

    refreshOnboardingGraphics();
}

void OnboardingWizard::refreshOnboardingGraphics()
{
    if (!m_graphicsPage || !m_obGfxStatus) {
        return;
    }

    const AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();
    if (layer.ready) {
        m_obGfxStatus->setText(tr("\u5DF2\u5C31\u7EEA\uFF1A%1").arg(layer.rendererName));
    } else {
        m_obGfxStatus->setText(tr("\u4E0D\u53EF\u7528\uFF1A%1").arg(layer.detail));
    }
    m_obGfxDetail->setText(layer.dir.isEmpty()
        ? tr("还没下载图形层包，点下面的按钮安装。")
        : tr("\u4F4D\u7F6E\uFF1A%1").arg(layer.dir));

    RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
    bool downloadable = false;
    bool hasGraphicsEntry = false;
    bool graphicsKnownUnavailable = false;
    QString pendingText;
    QString unavailableNote;
    const bool checking = deps && deps->isChecking();
    if (deps) {
        for (const RuntimeDependency &dependency : deps->dependencies()) {
            if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) != 0)
                continue;
            hasGraphicsEntry = true;
            if (dependency.isDownloadable() && dependency.isPending()) {
                downloadable = true;
                pendingText = tr("可安装图形层 %1（%2）")
                                  .arg(dependency.version, dependency.downloadSizeText());
                break;
            }
            if (!dependency.available) {
                graphicsKnownUnavailable = true;
                if (unavailableNote.isEmpty()) {
                    unavailableNote = dependency.note.isEmpty()
                        ? tr("图形层包尚未发布，暂时装不了")
                        : dependency.note;
                }
            }
        }
    }

    const bool installing = m_obGfxBusy || (deps && deps->isInstalling());
    if (m_obGfxPrimaryBtn) {
        m_obGfxPrimaryBtn->setEnabled(!installing);
        if (checking)
            m_obGfxPrimaryBtn->setText(tr("正在获取图形层清单…"));
        else if (downloadable)
            m_obGfxPrimaryBtn->setText(tr("下载并安装图形层"));
        else if (layer.ready)
            m_obGfxPrimaryBtn->setText(tr("重新加载图形层"));
        else if (hasGraphicsEntry && graphicsKnownUnavailable)
            m_obGfxPrimaryBtn->setText(tr("图形层包尚未发布"));
        else
            m_obGfxPrimaryBtn->setText(tr("下载并安装图形层"));
    }
    if (m_obGfxProgress && !installing) {
        if (!m_obGfxNotice.isEmpty())
            m_obGfxProgress->setText(m_obGfxNotice);
        else if (checking)
            m_obGfxProgress->setText(tr("正在获取图形层清单…"));
        else if (downloadable)
            m_obGfxProgress->setText(pendingText);
        else if (layer.ready)
            m_obGfxProgress->setText(tr("已装好，可以直接下一步。"));
        else if (graphicsKnownUnavailable)
            m_obGfxProgress->setText(unavailableNote);
        else
            m_obGfxProgress->setText(tr("点下面的按钮下载图形层包。"));
    }
}

void OnboardingWizard::installOnboardingGraphics()
{
    if (m_obGfxBusy || !m_graphicsPage)
        return;
    m_obGfxNotice.clear();

    RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
    QString installId;
    bool hasGraphicsEntry = false;
    if (deps) {
        for (const RuntimeDependency &dependency : deps->dependencies()) {
            if (dependency.kind.compare(QStringLiteral("graphics"), Qt::CaseInsensitive) != 0)
                continue;
            hasGraphicsEntry = true;
            if (dependency.isDownloadable() && dependency.isPending()) {
                installId = dependency.id;
                break;
            }
        }
        // 清单还没拿到 / 还在查：查完后由 checkFinished 接着自动开始下载
        if (installId.isEmpty() && (!hasGraphicsEntry || deps->isChecking())) {
            m_obGfxBusy = true;
            m_obGfxAutoInstall = true;
            if (m_obGfxProgress)
                m_obGfxProgress->setText(tr("正在获取图形层清单…"));
            if (!deps->isChecking())
                deps->checkForUpdates(this, true);
            refreshOnboardingGraphics();
            return;
        }
    }

    if (!installId.isEmpty() && deps) {
        // 有可下载的图形层包：走依赖通道下载，进度由任务栏与这里的状态行一起显示
        m_obGfxBusy = true;
        if (m_obGfxProgress)
            m_obGfxProgress->setText(tr("正在准备下载图形层包…"));
        deps->install(installId);
        refreshOnboardingGraphics();
        return;
    }

    // 没有可下载的包（例如已装最新版）：就地把现有图形层加载一遍确认能用
    AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();
    QString error;
    const bool ok = AndroidGraphicsLayer::prepare(layer, &error);
    m_obGfxBusy = false;
    if (!ok) {
        m_obGfxNotice = tr("加载失败：%1").arg(error.isEmpty() ? layer.detail : error);
    }
    if (m_obGfxProgress && ok) {
        m_obGfxProgress->setText(tr("已用 %1 加载成功，可以进游戏了").arg(layer.rendererName));
    }
    MobileGraphicsSettings::setOnboardingAcknowledged(true);
    refreshOnboardingGraphics();
}

/* ============================================================
 * 登录步骤（样式之后、完成页之前）
 * 左栏扫码登录 + 右栏登录卡（登录 / 注册 / 找回密码三套表单），objectName 与
 * 论坛账户页登录卡一致（fb 前缀），配色也用同一套，看着就是原来的登录页；
 * 已登录（包括刚在引导里登录成功）换成已登录卡，不想登录就点「跳过登录」。
 * ============================================================ */
void OnboardingWizard::buildStepLogin()
{
    m_loginPage = new QWidget(m_stack);
    m_loginPage->setObjectName(QStringLiteral("obwPageLogin"));
    QVBoxLayout *lay = new QVBoxLayout(m_loginPage);
    lay->setContentsMargins(32, 18, 32, 16);
    lay->setSpacing(10);

    // 这一步不再摆页面级标题 / 说明：登录卡自己带标题（登录 / 注册 / 找回密码），
    // 和论坛账户页的登录卡一样，卡片本身就是这一页的重点，也省下注册表单要用的高度

    // 左右两栏：电脑端左边是扫码登录，右边是账号密码登录卡；手机端左栏整块不建
    // （拿自己的屏幕扫自己的码没有意义）
    m_loginColumns = new QWidget(m_loginPage);
    QHBoxLayout *columns = new QHBoxLayout(m_loginColumns);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(18);
    columns->addStretch();

    if (!kObwMobileLoginPlatform) {
        // ── 左栏：扫码登录 ──
        // 二维码的申请与轮询都在 ForumAccountService 里，本栏只负责画图和换文案
        m_loginQrPanel = new QFrame(m_loginColumns);
        m_loginQrPanel->setObjectName(QStringLiteral("fbAuthQrPanel"));
        m_loginQrPanel->setFixedWidth(272);
        auto *qrLayout = new QVBoxLayout(m_loginQrPanel);
        qrLayout->setContentsMargins(20, 24, 20, 20);
        qrLayout->setSpacing(10);

        auto *qrTitle = new QLabel(tr("扫码登录"), m_loginQrPanel);
        qrTitle->setObjectName(QStringLiteral("fbAuthQrTitle"));
        qrTitle->setAlignment(Qt::AlignCenter);
        qrLayout->addWidget(qrTitle);

        // 二维码固定白底：深色模式下也不反色，不然手机扫不出来
        m_loginQrImage = new QLabel(m_loginQrPanel);
        m_loginQrImage->setObjectName(QStringLiteral("fbAuthQrImage"));
        // 图片自带 4 个模块的静区，所以这里不再额外留 padding
        m_loginQrImage->setFixedSize(214, 214);
        m_loginQrImage->setAlignment(Qt::AlignCenter);
        m_loginQrImage->setWordWrap(true);
        m_loginQrImage->setText(tr("正在获取二维码…"));
        qrLayout->addWidget(m_loginQrImage, 0, Qt::AlignHCenter);

        m_loginQrStatus = new QLabel(tr("用手机端方块盒子扫一扫"), m_loginQrPanel);
        m_loginQrStatus->setObjectName(QStringLiteral("fbAuthQrStatus"));
        m_loginQrStatus->setAlignment(Qt::AlignCenter);
        m_loginQrStatus->setWordWrap(true);
        qrLayout->addWidget(m_loginQrStatus);

        m_loginQrDetail = new QLabel(m_loginQrPanel);
        m_loginQrDetail->setObjectName(QStringLiteral("fbNote"));
        m_loginQrDetail->setAlignment(Qt::AlignCenter);
        m_loginQrDetail->setWordWrap(true);
        qrLayout->addWidget(m_loginQrDetail);

        m_loginQrCountdown = new QLabel(m_loginQrPanel);
        m_loginQrCountdown->setObjectName(QStringLiteral("fbNote"));
        m_loginQrCountdown->setAlignment(Qt::AlignCenter);
        qrLayout->addWidget(m_loginQrCountdown);

        m_loginQrRefresh = new QPushButton(tr("刷新二维码"), m_loginQrPanel);
        m_loginQrRefresh->setObjectName(QStringLiteral("fbBtnGhost"));
        m_loginQrRefresh->setFixedHeight(32);
        m_loginQrRefresh->setCursor(Qt::PointingHandCursor);
        m_loginQrRefresh->hide();
        connect(m_loginQrRefresh, &QPushButton::clicked, this, &OnboardingWizard::startLoginQr);
        qrLayout->addWidget(m_loginQrRefresh, 0, Qt::AlignHCenter);

        qrLayout->addStretch(1);

        m_loginQrFoot =
            new QLabel(tr("扫完在手机上点「确认登录」，这台电脑就直接登录好了"), m_loginQrPanel);
        m_loginQrFoot->setObjectName(QStringLiteral("fbNote"));
        m_loginQrFoot->setAlignment(Qt::AlignCenter);
        m_loginQrFoot->setWordWrap(true);
        qrLayout->addWidget(m_loginQrFoot);

        m_loginQrTimer = new QTimer(m_loginQrPanel);
        m_loginQrTimer->setInterval(1000);
        connect(m_loginQrTimer, &QTimer::timeout, this, &OnboardingWizard::tickLoginQrCountdown);

        columns->addWidget(m_loginQrPanel);
    }

    // ── 右栏：登录 / 注册 / 找回密码卡 ──
    // 结构照论坛账户页的登录卡：标题 → 说明 → 登录 / 注册页签 → 错误条 →
    // 登录 / 注册表单（或找回密码表单）→ 协议提示；找回密码时页签与扫码栏一起收起
    m_loginCard = new QFrame(m_loginColumns);
    m_loginCard->setObjectName(QStringLiteral("fbAuthCard"));
    m_loginCard->setFixedWidth(430);
    auto *cardLay = new QVBoxLayout(m_loginCard);
    cardLay->setContentsMargins(26, 20, 26, 18);
    cardLay->setSpacing(0);

    m_loginTitle = new QLabel(tr("登录方块盒子账户"), m_loginCard);
    m_loginTitle->setObjectName(QStringLiteral("fbAuthTitle"));
    m_loginTitle->setWordWrap(true);
    cardLay->addWidget(m_loginTitle);

    cardLay->addSpacing(4);
    m_loginSub = new QLabel(tr("用你的方块盒子账号发帖、评论、收藏。"), m_loginCard);
    m_loginSub->setObjectName(QStringLiteral("fbAuthSub"));
    m_loginSub->setWordWrap(true);
    cardLay->addWidget(m_loginSub);
    cardLay->addSpacing(14);

    // ── 登录 / 注册 页签（找回密码时整块收起）──
    m_loginTabsHost = new QWidget(m_loginCard);
    {
        auto *tabsWrap = new QVBoxLayout(m_loginTabsHost);
        // 下边距放在自己身上：切到找回密码时整块隐藏，不会多留一段空白
        tabsWrap->setContentsMargins(0, 0, 0, 14);
        tabsWrap->setSpacing(0);

        auto *tabsTrack = new QWidget(m_loginTabsHost);
        tabsTrack->setObjectName(QStringLiteral("fbAuthTabs"));
        auto *tabsLayout = new QHBoxLayout(tabsTrack);
        tabsLayout->setContentsMargins(4, 4, 4, 4);
        tabsLayout->setSpacing(4);

        const QStringList paneLabels = {tr("登录"), tr("注册")};
        for (int i = 0; i < paneLabels.size(); ++i) {
            auto *tab = new QPushButton(paneLabels.at(i), tabsTrack);
            tab->setObjectName(QStringLiteral("fbAuthTab"));
            tab->setCheckable(true);
            tab->setAutoExclusive(true);
            tab->setChecked(i == 0);
            tab->setCursor(Qt::PointingHandCursor);
            tab->setFixedHeight(34);
            connect(tab, &QPushButton::clicked, this, [this, i]() { onLoginTabClicked(i); });
            tabsLayout->addWidget(tab, 1);
            m_loginTabButtons.append(tab);
        }
        tabsWrap->addWidget(tabsTrack);
    }
    cardLay->addWidget(m_loginTabsHost);

    m_loginError = new QLabel(m_loginCard);
    m_loginError->setObjectName(QStringLiteral("fbError"));
    m_loginError->setWordWrap(true);
    m_loginError->hide();
    cardLay->addWidget(m_loginError);
    cardLay->addSpacing(12);

    m_loginFormHost = new QWidget(m_loginCard);
    auto *formLay = new QVBoxLayout(m_loginFormHost);
    formLay->setContentsMargins(0, 0, 0, 0);
    formLay->setSpacing(0);

    m_loginNameEdit = new QLineEdit(m_loginFormHost);
    m_loginNameEdit->setObjectName(QStringLiteral("fbInput"));
    m_loginNameEdit->setPlaceholderText(tr("中文、字母、数字，2–20 位"));
    m_loginNameEdit->setMaxLength(20);
    formLay->addWidget(obwLoginField(tr("用户名"), m_loginNameEdit, m_loginFormHost));
    formLay->addSpacing(12);

    m_loginPassEdit = new QLineEdit(m_loginFormHost);
    m_loginPassEdit->setObjectName(QStringLiteral("fbInput"));
    m_loginPassEdit->setEchoMode(QLineEdit::Password);
    m_loginPassEdit->setPlaceholderText(tr("至少 6 位"));
    // 论坛服务端最多收 72 位，这里先挡住，免得到提交时才被打回
    m_loginPassEdit->setMaxLength(72);
    // 密码栏右侧那行小字：忘记密码不占第三步，点了在同一张卡里换成找回表单
    m_loginForgotBtn = new QPushButton(tr("忘记密码？"), m_loginFormHost);
    m_loginForgotBtn->setObjectName(QStringLiteral("fbLink"));
    m_loginForgotBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginForgotBtn, &QPushButton::clicked, this, &OnboardingWizard::openLoginRecover);
    formLay->addWidget(obwLoginField(tr("密码"), m_loginPassEdit, m_loginFormHost, m_loginForgotBtn));

    // ── 注册用：密码强度（登录时整块收起）──
    // 四段小条 + 右侧等级文字 + 一句建议，跟着密码框内容实时刷新
    m_loginPwStrengthField = new QWidget(m_loginFormHost);
    {
        auto *strengthLayout = new QVBoxLayout(m_loginPwStrengthField);
        // 上边距放在自己身上：登录时整块隐藏，不会多留一段空白
        strengthLayout->setContentsMargins(0, 6, 0, 0);
        strengthLayout->setSpacing(6);

        auto *meterRow = new QHBoxLayout();
        meterRow->setContentsMargins(0, 0, 0, 0);
        meterRow->setSpacing(6);
        for (int i = 0; i < 4; ++i) {
            auto *seg = new QFrame(m_loginPwStrengthField);
            seg->setObjectName(QStringLiteral("fbPwSeg"));
            seg->setFixedHeight(5);
            seg->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            seg->setProperty("on", false);
            seg->setProperty("tone", QStringLiteral("weak"));
            meterRow->addWidget(seg, 1);
            m_loginPwStrengthSegs.append(seg);
        }
        m_loginPwStrengthLabel = new QLabel(m_loginPwStrengthField);
        m_loginPwStrengthLabel->setObjectName(QStringLiteral("fbPwStrengthLabel"));
        m_loginPwStrengthLabel->setMinimumWidth(48);
        m_loginPwStrengthLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        meterRow->addWidget(m_loginPwStrengthLabel, 0);
        strengthLayout->addLayout(meterRow);

        m_loginPwStrengthNote = new QLabel(m_loginPwStrengthField);
        m_loginPwStrengthNote->setObjectName(QStringLiteral("fbPwStrengthNote"));
        m_loginPwStrengthNote->setWordWrap(true);
        strengthLayout->addWidget(m_loginPwStrengthNote);

        m_loginPwStrengthField->hide();
        formLay->addWidget(m_loginPwStrengthField);
    }
    connect(m_loginPassEdit, &QLineEdit::textChanged, this,
            [this]() { updateLoginPasswordStrength(); });
    // 用户名也算进强度判断（拿用户名当密码会降一级），所以用户名变了也要刷新
    connect(m_loginNameEdit, &QLineEdit::textChanged, this,
            [this]() { updateLoginPasswordStrength(); });
    updateLoginPasswordStrength();

    // ── 注册用：确认密码 ──
    m_loginConfirmEdit = new QLineEdit(m_loginFormHost);
    m_loginConfirmEdit->setObjectName(QStringLiteral("fbInput"));
    m_loginConfirmEdit->setEchoMode(QLineEdit::Password);
    m_loginConfirmEdit->setPlaceholderText(tr("再输一次"));
    m_loginConfirmEdit->setMaxLength(72);
    m_loginConfirmField =
        obwLoginFieldBlock(m_loginFormHost,
                           obwLoginField(tr("确认密码"), m_loginConfirmEdit, m_loginFormHost));
    m_loginConfirmField->hide();
    formLay->addWidget(m_loginConfirmField);

    // ── 注册用：邮箱 + 邮箱验证码（论坛要求注册就验证邮箱时才露出来） ──
    m_loginEmailEdit = new QLineEdit(m_loginFormHost);
    m_loginEmailEdit->setObjectName(QStringLiteral("fbInput"));
    m_loginEmailEdit->setPlaceholderText(tr("要收验证码，请填常用邮箱"));
    m_loginEmailEdit->setMaxLength(120);
    m_loginEmailField =
        obwLoginFieldBlock(m_loginFormHost,
                           obwLoginField(tr("邮箱"), m_loginEmailEdit, m_loginFormHost));
    m_loginEmailField->hide();
    formLay->addWidget(m_loginEmailField);

    m_loginCodeEdit = new QLineEdit(m_loginFormHost);
    m_loginCodeEdit->setObjectName(QStringLiteral("fbInput"));
    m_loginCodeEdit->setPlaceholderText(tr("邮箱收到的 6 位验证码"));
    m_loginCodeEdit->setMaxLength(6);
    m_loginCodeEdit->setFixedHeight(36);   // 与右侧「发送验证码」按钮等高

    m_loginSendCodeBtn = new QPushButton(tr("发送验证码"), m_loginFormHost);
    m_loginSendCodeBtn->setObjectName(QStringLiteral("fbBtnGhost"));
    m_loginSendCodeBtn->setFixedHeight(36);
    m_loginSendCodeBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginSendCodeBtn, &QPushButton::clicked, this,
            &OnboardingWizard::sendLoginEmailCode);

    m_loginCodeNote =
        new QLabel(tr("验证码 10 分钟内有效；没收到就看看垃圾邮件箱"), m_loginFormHost);
    m_loginCodeNote->setObjectName(QStringLiteral("fbNote"));
    m_loginCodeNote->setWordWrap(true);

    auto *codeRow = new QHBoxLayout();
    codeRow->setContentsMargins(0, 0, 0, 0);
    codeRow->setSpacing(8);
    codeRow->addWidget(m_loginCodeEdit, 1);
    codeRow->addWidget(m_loginSendCodeBtn);

    auto *codeHost = new QWidget(m_loginFormHost);
    auto *codeHostLayout = new QVBoxLayout(codeHost);
    codeHostLayout->setContentsMargins(0, 0, 0, 0);
    codeHostLayout->setSpacing(6);
    codeHostLayout->addLayout(codeRow);
    codeHostLayout->addWidget(m_loginCodeNote);

    m_loginCodeField =
        obwLoginFieldBlock(m_loginFormHost,
                           obwLoginField(tr("邮箱验证码"), codeHost, m_loginFormHost));
    m_loginCodeField->hide();
    formLay->addWidget(m_loginCodeField);

    // 注册 / 找回两处「发送验证码」共用一条 60 秒重发冷却
    m_loginCodeTimer = new QTimer(m_loginCard);
    m_loginCodeTimer->setInterval(1000);
    connect(m_loginCodeTimer, &QTimer::timeout, this, &OnboardingWizard::tickLoginCodeCooldown);

    formLay->addSpacing(16);
    m_loginSubmitBtn = new QPushButton(tr("登录"), m_loginFormHost);
    m_loginSubmitBtn->setObjectName(QStringLiteral("fbPrimaryBlock"));
    m_loginSubmitBtn->setFixedHeight(44);
    m_loginSubmitBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginSubmitBtn, &QPushButton::clicked, this, &OnboardingWizard::submitLogin);
    formLay->addWidget(m_loginSubmitBtn);
    formLay->addSpacing(8);

    // 登录前的协议提示：链接颜色跟随主题，换主题时由 applyLoginTheme 重写文案
    m_loginLegalNote = new QLabel(m_loginFormHost);
    m_loginLegalNote->setObjectName(QStringLiteral("fbNote"));
    m_loginLegalNote->setWordWrap(true);
    m_loginLegalNote->setAlignment(Qt::AlignCenter);
    m_loginLegalNote->setTextFormat(Qt::RichText);
    m_loginLegalNote->setTextInteractionFlags(Qt::TextBrowserInteraction);
    m_loginLegalNote->setOpenExternalLinks(false);
    connect(m_loginLegalNote, &QLabel::linkActivated, this, [](const QString &href) {
        if (href == QLatin1String("terms"))
            UserAgreementDialog::showDocument(UserAgreementDialog::TermsOfUse);
        else if (href == QLatin1String("privacy"))
            UserAgreementDialog::showDocument(UserAgreementDialog::PrivacyPolicy);
    });
    formLay->addWidget(m_loginLegalNote);
    cardLay->addWidget(m_loginFormHost);

    // ── 找回密码表单（对应论坛账户页的独立找回页，这里在同一张卡里换上来）──
    m_loginRecoverHost = new QWidget(m_loginCard);
    {
        auto *recLay = new QVBoxLayout(m_loginRecoverHost);
        recLay->setContentsMargins(0, 0, 0, 0);
        recLay->setSpacing(0);

        auto *recTip = new QLabel(
            tr("验证码 10 分钟内有效；没收到就翻翻垃圾邮件箱，有时候会被当成广告拦下来。"),
            m_loginRecoverHost);
        recTip->setObjectName(QStringLiteral("fbNote"));
        recTip->setWordWrap(true);
        recLay->addWidget(recTip);

        m_loginRecEmailEdit = new QLineEdit(m_loginRecoverHost);
        m_loginRecEmailEdit->setObjectName(QStringLiteral("fbInput"));
        m_loginRecEmailEdit->setPlaceholderText(tr("注册账号时填的那个邮箱"));
        m_loginRecEmailEdit->setMaxLength(120);
        recLay->addWidget(obwLoginFieldBlock(
            m_loginRecoverHost,
            obwLoginField(tr("注册邮箱"), m_loginRecEmailEdit, m_loginRecoverHost)));

        m_loginRecCodeEdit = new QLineEdit(m_loginRecoverHost);
        m_loginRecCodeEdit->setObjectName(QStringLiteral("fbInput"));
        m_loginRecCodeEdit->setPlaceholderText(tr("邮箱收到的 6 位验证码"));
        m_loginRecCodeEdit->setMaxLength(6);
        m_loginRecCodeEdit->setFixedHeight(36);

        m_loginRecSendCodeBtn = new QPushButton(tr("发送验证码"), m_loginRecoverHost);
        m_loginRecSendCodeBtn->setObjectName(QStringLiteral("fbBtnGhost"));
        m_loginRecSendCodeBtn->setFixedHeight(36);
        m_loginRecSendCodeBtn->setCursor(Qt::PointingHandCursor);
        connect(m_loginRecSendCodeBtn, &QPushButton::clicked, this,
                &OnboardingWizard::sendLoginRecoverCode);

        m_loginRecCodeNote =
            new QLabel(tr("点「发送验证码」，我们会把 6 位数字发到这个邮箱。"), m_loginRecoverHost);
        m_loginRecCodeNote->setObjectName(QStringLiteral("fbNote"));
        m_loginRecCodeNote->setWordWrap(true);

        auto *recCodeRow = new QHBoxLayout();
        recCodeRow->setContentsMargins(0, 0, 0, 0);
        recCodeRow->setSpacing(8);
        recCodeRow->addWidget(m_loginRecCodeEdit, 1);
        recCodeRow->addWidget(m_loginRecSendCodeBtn);

        auto *recCodeHost = new QWidget(m_loginRecoverHost);
        auto *recCodeHostLayout = new QVBoxLayout(recCodeHost);
        recCodeHostLayout->setContentsMargins(0, 0, 0, 0);
        recCodeHostLayout->setSpacing(6);
        recCodeHostLayout->addLayout(recCodeRow);
        recCodeHostLayout->addWidget(m_loginRecCodeNote);
        recLay->addWidget(obwLoginFieldBlock(
            m_loginRecoverHost,
            obwLoginField(tr("邮箱验证码"), recCodeHost, m_loginRecoverHost)));

        m_loginRecPassEdit = new QLineEdit(m_loginRecoverHost);
        m_loginRecPassEdit->setObjectName(QStringLiteral("fbInput"));
        m_loginRecPassEdit->setEchoMode(QLineEdit::Password);
        m_loginRecPassEdit->setPlaceholderText(tr("设置新密码，至少 6 位"));
        m_loginRecPassEdit->setMaxLength(72);
        recLay->addWidget(obwLoginFieldBlock(
            m_loginRecoverHost,
            obwLoginField(tr("新密码"), m_loginRecPassEdit, m_loginRecoverHost)));

        m_loginRecConfirmEdit = new QLineEdit(m_loginRecoverHost);
        m_loginRecConfirmEdit->setObjectName(QStringLiteral("fbInput"));
        m_loginRecConfirmEdit->setEchoMode(QLineEdit::Password);
        m_loginRecConfirmEdit->setPlaceholderText(tr("再输一次"));
        m_loginRecConfirmEdit->setMaxLength(72);
        recLay->addWidget(obwLoginFieldBlock(
            m_loginRecoverHost,
            obwLoginField(tr("确认新密码"), m_loginRecConfirmEdit, m_loginRecoverHost)));

        recLay->addSpacing(18);
        m_loginRecSubmitBtn = new QPushButton(tr("重设密码并登录"), m_loginRecoverHost);
        m_loginRecSubmitBtn->setObjectName(QStringLiteral("fbPrimaryBlock"));
        m_loginRecSubmitBtn->setFixedHeight(44);
        m_loginRecSubmitBtn->setCursor(Qt::PointingHandCursor);
        connect(m_loginRecSubmitBtn, &QPushButton::clicked, this, &OnboardingWizard::submitLogin);
        recLay->addWidget(m_loginRecSubmitBtn);

        recLay->addSpacing(14);
        auto *recBackRow = new QHBoxLayout();
        recBackRow->setContentsMargins(0, 0, 0, 0);
        recBackRow->addStretch();
        auto *recBackBtn = new QPushButton(tr("想起来了？返回登录"), m_loginRecoverHost);
        recBackBtn->setObjectName(QStringLiteral("fbLink"));
        recBackBtn->setCursor(Qt::PointingHandCursor);
        connect(recBackBtn, &QPushButton::clicked, this,
                [this]() { onLoginTabClicked(0); });
        recBackRow->addWidget(recBackBtn);
        recBackRow->addStretch();
        recLay->addLayout(recBackRow);
    }
    m_loginRecoverHost->hide();
    cardLay->addWidget(m_loginRecoverHost);

    // ── 已登录卡（登录成功后换上来）──
    m_loginDoneHost = new QWidget(m_loginCard);
    auto *doneLay = new QVBoxLayout(m_loginDoneHost);
    doneLay->setContentsMargins(0, 0, 0, 0);
    doneLay->setSpacing(8);
    doneLay->addStretch(1);
    m_loginDoneText = new QLabel(m_loginDoneHost);
    m_loginDoneText->setObjectName(QStringLiteral("fbNote"));
    m_loginDoneText->setAlignment(Qt::AlignCenter);
    m_loginDoneText->setWordWrap(true);
    doneLay->addWidget(m_loginDoneText);
    doneLay->addStretch(1);
    m_loginDoneHost->hide();
    cardLay->addWidget(m_loginDoneHost);

    columns->addWidget(m_loginCard);
    columns->addStretch();
    lay->addWidget(m_loginColumns);

    // ── 跳过登录：两栏下方居中，不想登录也能直接进完成页 ──
    QHBoxLayout *skipRow = new QHBoxLayout();
    skipRow->setContentsMargins(0, 0, 0, 0);
    skipRow->addStretch();
    m_loginSkipBtn = new QPushButton(tr("暂不登录，跳过"), m_loginPage);
    m_loginSkipBtn->setObjectName(QStringLiteral("fbLink"));
    m_loginSkipBtn->setCursor(Qt::PointingHandCursor);
    connect(m_loginSkipBtn, &QPushButton::clicked, this, &OnboardingWizard::goDone);
    skipRow->addWidget(m_loginSkipBtn);
    skipRow->addStretch();
    lay->addSpacing(4);
    lay->addLayout(skipRow);
    lay->addStretch(1);

    m_stack->addWidget(m_loginPage);

    // 登录服务的信号是全局的：这里只认自己发起的等待（扫码看 m_loginQrRunning，
    // 密码登录看 m_loginBusy），论坛账户页那边同时也在听同一批信号
    auto *service = ForumAccountService::instance();
    // 扫码登录：二维码到手就画上去，扫码 / 过期换文案，登录成功交给 userChanged 换已登录卡
    connect(service, &ForumAccountService::qrLoginStarted, this,
            [this](const QString &, const QString &scanUrl, int expiresIn) {
                if (!m_loginQrRunning)
                    return;
                m_loginQrRemaining = expiresIn > 0 ? expiresIn : 120;
                const QPixmap pixmap = obwLoginQrPixmap(scanUrl);
                if (pixmap.isNull()) {
                    showLoginQrFailure(tr("这张二维码没有加载成功"));
                    return;
                }
                m_loginQrImage->setToolTip(QString());
                m_loginQrImage->setGraphicsEffect(nullptr);
                m_loginQrImage->setPixmap(pixmap);
                m_loginQrStatus->setText(tr("请用手机端方块盒子，或用微信 / QQ 扫码"));
                m_loginQrDetail->clear();
                m_loginQrRefresh->hide();
                m_loginQrTimer->start();
                tickLoginQrCountdown();   // 先把倒计时写出来，别空一行
            });
    connect(service, &ForumAccountService::qrLoginStateChanged, this,
            [this](const QString &status, const QString &message) {
                if (!m_loginQrRunning)
                    return;
                if (status == QLatin1String("pending")) {
                    m_loginQrImage->setGraphicsEffect(nullptr);
                    m_loginQrStatus->setText(tr("请用手机端方块盒子扫一扫"));
                    m_loginQrDetail->clear();
                    m_loginQrRefresh->hide();
                    return;
                }
                if (status == QLatin1String("scanned")) {
                    // 这张码已经被扫了：压暗一下，省得旁边的人再对着它扫一遍
                    if (!m_loginQrImage->pixmap().isNull() && !m_loginQrImage->graphicsEffect()) {
                        auto *dim = new QGraphicsOpacityEffect(m_loginQrImage);
                        dim->setOpacity(0.32);
                        m_loginQrImage->setGraphicsEffect(dim);
                    }
                    m_loginQrStatus->setText(tr("已扫码，请在手机上确认登录"));
                    // message 是扫码人的昵称：一起显示，方便确认是不是自己扫的
                    const QString nickname = message.trimmed();
                    m_loginQrDetail->setText(nickname.isEmpty()
                                                 ? QString()
                                                 : tr("扫码人：%1").arg(nickname));
                    return;
                }
                if (status == QLatin1String("expired"))
                    showLoginQrFailure(message);
            });
    connect(service, &ForumAccountService::qrLoginFailed, this, [this](const QString &message) {
        if (m_loginQrRunning)
            showLoginQrFailure(message);
    });
    connect(service, &ForumAccountService::qrLoginSucceeded, this, [this](const ForumUser &) {
        m_loginQrRunning = false;
        m_loginQrTimer->stop();
        m_loginQrStatus->setText(tr("登录成功"));
    });

    // 登录 / 注册 / 重设密码：失败把错误亮出来，成功换已登录卡（userChanged 一起发）
    connect(service, &ForumAccountService::requestFailed, this,
            [this](const QString &message, int) {
                // 发邮箱验证码失败也走这条：先让按钮复位，再把错误摆出来
                const bool wasBusy = m_loginBusy || m_loginCodeBusy;
                m_loginBusy = false;
                m_loginCodeBusy = false;
                updateLoginCodeUi();
                if (!wasBusy)
                    return;   // 不是本卡发起的请求，别抢别人的错误提示
                setLoginPane(m_loginPane);   // 提交按钮文案 / 可用状态一起复位
                m_loginError->setText(message);
                m_loginError->show();
            });

    // 注册 / 找回的邮箱验证码：发出去后进入 60 秒重发冷却，两处按钮一起刷新
    connect(service, &ForumAccountService::registerEmailCodeSent, this, [this](int) {
        m_loginCodeBusy = false;
        m_loginCodeCooldown = 60;
        if (m_loginCodeTimer)
            m_loginCodeTimer->start();
        if (m_loginCodeNote)
            m_loginCodeNote->setText(tr("验证码已发送，10 分钟内有效；没收到就看看垃圾邮件箱"));
        updateLoginCodeUi();
        if (m_loginCodeEdit)
            m_loginCodeEdit->setFocus();
    });
    // 找回密码发码成功：顺带告诉用户这个邮箱对应哪个账号（忘了用户名的也能对上号）
    connect(service, &ForumAccountService::recoverEmailCodeSent, this,
            [this](int, const QString &username) {
                m_loginCodeBusy = false;
                m_loginCodeCooldown = 60;
                if (m_loginCodeTimer)
                    m_loginCodeTimer->start();
                if (m_loginRecCodeNote) {
                    m_loginRecCodeNote->setText(
                        username.isEmpty()
                            ? tr("验证码已发送，10 分钟内有效；没收到就看看垃圾邮件箱")
                            : tr("验证码已发到这个邮箱，账号是「%1」；10 分钟内有效。")
                                  .arg(username));
                }
                updateLoginCodeUi();
                if (m_loginRecCodeEdit)
                    m_loginRecCodeEdit->setFocus();
            });
    // 论坛的注册规矩（要不要邮箱验证）拿到后，注册表单立刻按新规矩换
    connect(service, &ForumAccountService::registerPolicyChanged, this,
            [this](bool emailRequired, bool) {
                m_loginRegisterEmailRequired = emailRequired;
                if (m_loginPane == 1)
                    setLoginPane(1);
            });
    connect(service, &ForumAccountService::userChanged, this,
            [this](const ForumUser &) { renderLoginIdentity(); });
    connect(service, &ForumAccountService::sessionExpired, this,
            [this]() { renderLoginIdentity(); });

    // 登录卡的配色跟随主题（浅色 / 深色 / 强调色），换主题时重刷
    if (ThemeManager::instance()) {
        connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
                [this](ThemeManager::ThemeType) { applyLoginTheme(); });
        connect(ThemeManager::instance(), &ThemeManager::themeColorChanged, this,
                [this](const QString &) { applyLoginTheme(); });
    }
    applyLoginTheme();
}

/* ============================================================
 * 登录步骤：状态与扫码细节
 * ============================================================ */
void OnboardingWizard::syncLoginStep()
{
    ForumAccountService *service = ForumAccountService::instance();
    if (!service->isLoggedIn()) {
        // 每次进这一步都从「登录」表单开始；顺便问一次论坛的注册规矩
        // （要不要邮箱验证），注册表单按结果决定露不露邮箱那几栏
        setLoginPane(0);
        service->fetchRegisterPolicy();
    }
    renderLoginIdentity();
    // 未登录才申请二维码；手机端没有扫码栏，什么都不用做
    if (!kObwMobileLoginPlatform && !service->isLoggedIn())
        startLoginQr();
}

void OnboardingWizard::renderLoginIdentity()
{
    ForumAccountService *service = ForumAccountService::instance();
    if (service->isLoggedIn()) {
        const ForumUser user = service->user();
        const QString name = user.displayName.isEmpty() ? user.username : user.displayName;
        m_loginTitle->setText(tr("登录成功"));
        m_loginSub->setText(tr("已登录账号 %1，发帖、评论、收藏都能用了。").arg(name));
        m_loginError->hide();
        // 三套表单（登录 / 注册 / 找回密码）一起收起来，只留已登录卡
        if (m_loginTabsHost)
            m_loginTabsHost->hide();
        m_loginFormHost->hide();
        if (m_loginRecoverHost)
            m_loginRecoverHost->hide();
        m_loginDoneText->setText(tr("想换账号？完成引导后到「社区论坛」的账号设置里退出登录即可。"));
        m_loginDoneHost->show();
        m_loginSkipBtn->hide();
        // 已经登录了，左栏那张码就没必要再摆着：整块收起来，让登录卡居中
        if (m_loginQrPanel)
            m_loginQrPanel->hide();
        stopLoginQr();
    } else {
        m_loginError->hide();
        m_loginDoneHost->hide();
        m_loginSkipBtn->show();
        if (m_loginQrPanel)
            m_loginQrPanel->show();
        setLoginPane(m_loginPane);
    }
}

/**
 * 登录卡里三套表单的切换：0 登录 / 1 注册 / 2 找回密码。
 * 找回密码时「登录 / 注册」页签与左栏扫码一起收起，卡片单独居中，与论坛账户页一致。
 */
void OnboardingWizard::setLoginPane(int pane)
{
    if (ForumAccountService::instance()->isLoggedIn()) {
        renderLoginIdentity();
        return;
    }

    m_loginPane = qBound(0, pane, 2);
    const bool registering = m_loginPane == 1;
    const bool recovering = m_loginPane == 2;

    for (int i = 0; i < m_loginTabButtons.size(); ++i)
        m_loginTabButtons.at(i)->setChecked(i == (registering ? 1 : 0));

    if (m_loginTabsHost)
        m_loginTabsHost->setVisible(!recovering);
    if (m_loginFormHost)
        m_loginFormHost->setVisible(!recovering);
    if (m_loginRecoverHost)
        m_loginRecoverHost->setVisible(recovering);
    if (m_loginQrPanel)
        m_loginQrPanel->setVisible(!recovering);

    if (m_loginTitle) {
        m_loginTitle->setText(recovering ? tr("找回密码")
                               : registering ? tr("注册方块盒子账户")
                                             : tr("登录方块盒子账户"));
    }
    if (m_loginSub) {
        m_loginSub->setText(
            recovering
                ? tr("忘了密码也不要紧：用注册时填的邮箱收验证码，重设之后直接登录。")
                : registering
                      ? (m_loginRegisterEmailRequired
                             ? tr("取个名字、填个邮箱验证一下，之后就能发帖和回复了。")
                             : tr("取个名字，之后就能发帖和回复了。"))
                      : tr("用你的方块盒子账号发帖、评论、收藏。"));
    }

    // 注册多出确认密码 / 邮箱 / 验证码，登录时收起；论坛没要求邮箱就只多一栏确认密码
    const bool needEmail = registering && m_loginRegisterEmailRequired;
    if (m_loginConfirmField)
        m_loginConfirmField->setVisible(registering);
    if (m_loginPwStrengthField)
        m_loginPwStrengthField->setVisible(registering);
    if (m_loginEmailField)
        m_loginEmailField->setVisible(needEmail);
    if (m_loginCodeField)
        m_loginCodeField->setVisible(needEmail);
    // 「忘记密码？」只在登录表单下露出来
    if (m_loginForgotBtn) {
        m_loginForgotBtn->setVisible(!registering);
        m_loginForgotBtn->setEnabled(!m_loginBusy);
    }

    if (m_loginSubmitBtn) {
        m_loginSubmitBtn->setEnabled(!m_loginBusy);
        m_loginSubmitBtn->setText(registering
                                      ? (m_loginBusy ? tr("注册中…") : tr("注册并登录"))
                                      : (m_loginBusy ? tr("登录中…") : tr("登录")));
    }
    if (m_loginRecSubmitBtn) {
        m_loginRecSubmitBtn->setEnabled(!m_loginBusy);
        m_loginRecSubmitBtn->setText(m_loginBusy ? tr("重设中…") : tr("重设密码并登录"));
    }
    for (QPushButton *tab : m_loginTabButtons)
        tab->setEnabled(!m_loginBusy);

    if (m_loginError && !m_loginError->text().isEmpty())
        m_loginError->hide();

    updateLoginPasswordStrength();
    updateLoginCodeUi();
}

void OnboardingWizard::updateLoginPasswordStrength()
{
    if (!m_loginPwStrengthLabel || !m_loginPwStrengthNote)
        return;

    const QString password = m_loginPassEdit ? m_loginPassEdit->text() : QString();
    const QString username = m_loginNameEdit ? m_loginNameEdit->text() : QString();
    const int score = obwLoginPasswordScore(password, username);

    static const char *const tones[] = {"weak", "fair", "good", "great"};
    const QString tone = score > 0 ? QString::fromLatin1(tones[score - 1])
                                   : QStringLiteral("empty");

    for (int i = 0; i < m_loginPwStrengthSegs.size(); ++i) {
        QFrame *seg = m_loginPwStrengthSegs.at(i);
        const bool on = (score > 0) && (i < score);
        if (seg->property("on").toBool() == on && seg->property("tone").toString() == tone)
            continue;
        seg->setProperty("on", on);
        seg->setProperty("tone", tone);
        // 动态属性变化不会自动重套样式表，这里手动刷一下，颜色才跟着换
        seg->style()->unpolish(seg);
        seg->style()->polish(seg);
        seg->update();
    }

    QString levelText;
    QString noteText;
    switch (score) {
    case 1:
        levelText = tr("弱");
        noteText = password.size() < 6
                       ? tr("还差 %1 位到 6 位底线，先加长一点。").arg(6 - password.size())
                       : tr("太简单了：再长一点，混上大写字母、数字和符号更安全。");
        break;
    case 2:
        levelText = tr("一般");
        noteText = tr("能用了，但不算牢靠：加到 12 位以上或加个符号会好很多。");
        break;
    case 3:
        levelText = tr("强");
        noteText = tr("已经不错了，再长一点就是很牢靠的密码。");
        break;
    case 4:
        levelText = tr("很强");
        noteText = tr("这个密码很牢靠，记得自己收好。");
        break;
    default:
        levelText = tr("强度");
        noteText = tr("长度至少 6 位，字母、数字和符号混着用更安全。");
        break;
    }

    m_loginPwStrengthLabel->setText(levelText);
    m_loginPwStrengthNote->setText(noteText);
    if (m_loginPwStrengthLabel->property("tone").toString() != tone) {
        m_loginPwStrengthLabel->setProperty("tone", tone);
        m_loginPwStrengthLabel->style()->unpolish(m_loginPwStrengthLabel);
        m_loginPwStrengthLabel->style()->polish(m_loginPwStrengthLabel);
        m_loginPwStrengthLabel->update();
    }
}

void OnboardingWizard::updateLoginCodeUi()
{
    auto refresh = [this](QPushButton *button, QLineEdit *edit) {
        if (!button)
            return;
        if (edit)
            edit->setEnabled(!m_loginCodeBusy);
        button->setEnabled(!m_loginCodeBusy && m_loginCodeCooldown <= 0);
        if (m_loginCodeBusy)
            button->setText(tr("发送中…"));
        else if (m_loginCodeCooldown > 0)
            button->setText(tr("重新发送(%1s)").arg(m_loginCodeCooldown));
        else
            button->setText(tr("发送验证码"));
    };
    refresh(m_loginSendCodeBtn, m_loginCodeEdit);
    refresh(m_loginRecSendCodeBtn, m_loginRecCodeEdit);
}

void OnboardingWizard::tickLoginCodeCooldown()
{
    if (m_loginCodeCooldown > 0)
        --m_loginCodeCooldown;
    if (m_loginCodeCooldown <= 0 && m_loginCodeTimer)
        m_loginCodeTimer->stop();
    updateLoginCodeUi();
}

void OnboardingWizard::onLoginTabClicked(int pane)
{
    // 提交中不换表单：按钮文案和错误提示都还等着这次请求的结果
    if (m_loginBusy)
        return;
    setLoginPane(pane);
}

void OnboardingWizard::openLoginRecover()
{
    if (m_loginBusy)
        return;
    setLoginPane(2);
    // 每次进来都从干净的表单开始，别把上一次的半截验证码 / 密码留在上面
    if (m_loginError) {
        m_loginError->clear();
        m_loginError->hide();
    }
    if (m_loginRecCodeEdit)
        m_loginRecCodeEdit->clear();
    if (m_loginRecPassEdit)
        m_loginRecPassEdit->clear();
    if (m_loginRecConfirmEdit)
        m_loginRecConfirmEdit->clear();
    if (m_loginRecEmailEdit)
        m_loginRecEmailEdit->setFocus();
}

// ── 登录卡：给邮箱发验证码（注册 / 找回各一个入口，共用一条冷却） ──

void OnboardingWizard::sendLoginEmailCode()
{
    if (m_loginCodeBusy || m_loginCodeCooldown > 0 || !m_loginEmailEdit)
        return;

    static const QRegularExpression mailPattern(
        QStringLiteral("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"));
    const QString email = m_loginEmailEdit->text().trimmed();
    if (!mailPattern.match(email).hasMatch()) {
        m_loginError->setText(tr("请先在邮箱那栏填一个正确的地址"));
        m_loginError->show();
        return;
    }

    m_loginError->hide();
    m_loginCodeBusy = true;
    updateLoginCodeUi();
    ForumAccountService::instance()->sendRegisterEmailCode(email);
}

void OnboardingWizard::sendLoginRecoverCode()
{
    if (m_loginCodeBusy || m_loginCodeCooldown > 0 || !m_loginRecEmailEdit)
        return;

    static const QRegularExpression mailPattern(
        QStringLiteral("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"));
    const QString email = m_loginRecEmailEdit->text().trimmed();
    if (!mailPattern.match(email).hasMatch()) {
        m_loginError->setText(tr("请先在邮箱那栏填一个正确的地址"));
        m_loginError->show();
        return;
    }

    m_loginError->hide();
    m_loginCodeBusy = true;
    updateLoginCodeUi();
    ForumAccountService::instance()->sendRecoverEmailCode(email);
}

void OnboardingWizard::submitLogin()
{
    if (m_loginBusy)
        return;

    const bool registering = m_loginPane == 1;
    const bool recovering = m_loginPane == 2;

    auto showError = [this](const QString &message) {
        m_loginError->setText(message);
        m_loginError->show();
    };

    static const QRegularExpression mailPattern(
        QStringLiteral("^[^\\s@]+@[^\\s@]+\\.[^\\s@]+$"));
    auto isSixDigits = [](const QString &code) {
        if (code.length() != 6)
            return false;
        for (const QChar ch : code) {
            if (!ch.isDigit())
                return false;
        }
        return true;
    };

    // ── 找回密码：邮箱 + 验证码 + 新密码 ──
    if (recovering) {
        const QString email = m_loginRecEmailEdit ? m_loginRecEmailEdit->text().trimmed() : QString();
        const QString code = m_loginRecCodeEdit ? m_loginRecCodeEdit->text().trimmed() : QString();
        const QString password = m_loginRecPassEdit ? m_loginRecPassEdit->text() : QString();

        if (!mailPattern.match(email).hasMatch()) {
            showError(tr("请填写注册时用的邮箱"));
            return;
        }
        if (!isSixDigits(code)) {
            showError(tr("请填邮箱收到的 6 位数字验证码，点「发送验证码」会发到上面填的邮箱"));
            return;
        }
        if (password.length() < 6) {
            showError(tr("新密码至少 6 位"));
            return;
        }
        if (password != (m_loginRecConfirmEdit ? m_loginRecConfirmEdit->text() : QString())) {
            showError(tr("两次输入的密码不一样"));
            return;
        }

        // 重设成功会直接登录：与密码登录共用同一份协议确认
        if (!UserAgreementDialog::ensureAccepted(UserAgreementDialog::ForumLogin, this)) {
            showError(tr("需要同意《方块盒子使用协议》和《方块盒子隐私政策》才能登录"));
            return;
        }

        m_loginError->hide();
        m_loginBusy = true;
        setLoginPane(2);   // 按钮换「重设中…」并禁用
        ForumAccountService::instance()->recoverAccount(email, code, password);
        return;
    }

    // ── 登录 / 注册：用户名 + 密码（注册还要确认密码、可能要邮箱验证码） ──
    const QString username = m_loginNameEdit->text().trimmed();
    const QString password = m_loginPassEdit->text();

    if (username.isEmpty()) {
        showError(tr("请输入用户名"));
        return;
    }
    if (password.length() < 6) {
        showError(tr("密码至少 6 位"));
        return;
    }

    QString email;
    QString code;
    if (registering) {
        if (password != (m_loginConfirmEdit ? m_loginConfirmEdit->text() : QString())) {
            showError(tr("两次输入的密码不一样"));
            return;
        }
        // 注册必须把邮箱验证过：格式和 6 位验证码先在本地挡一道，少跑一趟服务器
        if (m_loginRegisterEmailRequired) {
            email = m_loginEmailEdit ? m_loginEmailEdit->text().trimmed() : QString();
            code = m_loginCodeEdit ? m_loginCodeEdit->text().trimmed() : QString();
            if (!mailPattern.match(email).hasMatch()) {
                showError(tr("请填写正确的邮箱地址"));
                return;
            }
            if (!isSixDigits(code)) {
                showError(tr("请填邮箱收到的 6 位数字验证码，点「发送验证码」会发到上面填的邮箱"));
                return;
            }
        }
    }

    // 登录 / 注册前先确认使用协议与隐私政策；拒绝就停在这一步，不提交账号密码（与论坛账户页一致）
    if (!UserAgreementDialog::ensureAccepted(UserAgreementDialog::ForumLogin, this)) {
        showError(tr("需要同意《方块盒子使用协议》和《方块盒子隐私政策》才能登录"));
        return;
    }

    m_loginError->hide();
    m_loginBusy = true;
    setLoginPane(m_loginPane);   // 按钮换「登录中… / 注册中…」并禁用

    if (registering)
        ForumAccountService::instance()->registerAccount(username, password, email, code);
    else
        ForumAccountService::instance()->login(username, password);
}

void OnboardingWizard::startLoginQr()
{
    if (kObwMobileLoginPlatform)
        return;

    // 同一时间只等一张码：重开前先把上一张作废
    stopLoginQr();
    m_loginQrRunning = true;
    m_loginQrRemaining = 0;
    m_loginQrImage->setGraphicsEffect(nullptr);
    m_loginQrImage->setPixmap(QPixmap());
    m_loginQrImage->setText(tr("正在获取二维码…"));
    m_loginQrStatus->setText(tr("正在获取二维码…"));
    m_loginQrDetail->clear();
    m_loginQrCountdown->clear();
    m_loginQrRefresh->hide();
    ForumAccountService::instance()->startQrLogin(obwQrDeviceName());
}

void OnboardingWizard::stopLoginQr()
{
    if (m_loginQrTimer)
        m_loginQrTimer->stop();
    // 只有真在等码才向服务端取消，别把别的界面正在等的码顺手作废
    if (m_loginQrRunning)
        ForumAccountService::instance()->cancelQrLogin();
    m_loginQrRunning = false;
    m_loginQrRemaining = 0;
}

void OnboardingWizard::tickLoginQrCountdown()
{
    if (!m_loginQrCountdown)
        return;

    if (m_loginQrRemaining <= 0) {
        m_loginQrTimer->stop();
        m_loginQrCountdown->clear();
        return;
    }

    const QString remain = QStringLiteral("%1:%2")
                               .arg(m_loginQrRemaining / 60, 2, 10, QLatin1Char('0'))
                               .arg(m_loginQrRemaining % 60, 2, 10, QLatin1Char('0'));
    m_loginQrCountdown->setText(tr("二维码 %1 后失效").arg(remain));
    --m_loginQrRemaining;
    if (m_loginQrRemaining <= 0) {
        // 本地倒计时归零就先摆过期态，不等服务端下一次轮询回报
        m_loginQrTimer->stop();
        showLoginQrFailure(QString());
    }
}

void OnboardingWizard::showLoginQrFailure(const QString &detail)
{
    if (m_loginQrTimer)
        m_loginQrTimer->stop();
    m_loginQrRemaining = 0;
    m_loginQrRunning = false;
    if (m_loginQrCountdown)
        m_loginQrCountdown->clear();
    if (m_loginQrImage) {
        m_loginQrImage->setGraphicsEffect(nullptr);
        m_loginQrImage->setPixmap(QPixmap());
        m_loginQrImage->setText(tr("点「刷新二维码」重新获取"));
    }
    if (m_loginQrStatus)
        m_loginQrStatus->setText(tr("二维码已过期"));
    const QString reason = detail.trimmed();
    if (m_loginQrDetail)
        m_loginQrDetail->setText(reason.isEmpty() ? tr("刷新二维码再来一次") : reason);
    if (m_loginQrRefresh)
        m_loginQrRefresh->show();
    // 票据已经作废：让服务端也停掉那一轮没人要的轮询
    ForumAccountService::instance()->cancelQrLogin();
}

/**
 * 登录步骤页的样式：只收录登录卡用到的那部分 fb 选择器，配色值与论坛账户页
 * currentPalette() 同源（浅色 / 深色一套），换主题或主题色时整段重刷。
 */
void OnboardingWizard::applyLoginTheme()
{
    if (!m_loginPage)
        return;

    const bool dark = ThemeManager::instance()
                      && ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme;
    QString bgTint, card, line, line2, ink, ink2, ink3, brand, brandHover, brandSoft,
        brandLine, onBrand, danger, dangerSoft, warn;
    if (dark) {
        bgTint = QStringLiteral("#131b16");
        card = QStringLiteral("#151d18");
        line = QStringLiteral("#24312a");
        line2 = QStringLiteral("#2f4038");
        ink = QStringLiteral("#e7f0e9");
        ink2 = QStringLiteral("#a7baac");
        ink3 = QStringLiteral("#7d9184");
        brand = QStringLiteral("#66bb6a");
        brandHover = QStringLiteral("#7cc47f");
        brandSoft = QStringLiteral("rgba(102, 187, 106, 14%)");
        brandLine = QStringLiteral("rgba(102, 187, 106, 34%)");
        onBrand = QStringLiteral("#08210b");
        danger = QStringLiteral("#ef7c74");
        dangerSoft = QStringLiteral("rgba(198, 40, 40, 16%)");
        warn = QStringLiteral("#e0a94a");
    } else {
        bgTint = QStringLiteral("#eef6ed");
        card = QStringLiteral("#ffffff");
        line = QStringLiteral("#e4ece3");
        line2 = QStringLiteral("#d3e3d2");
        ink = QStringLiteral("#17251a");
        ink2 = QStringLiteral("#52665a");
        ink3 = QStringLiteral("#87998b");
        brand = QStringLiteral("#2e7d32");
        brandHover = QStringLiteral("#388e3c");
        brandSoft = QStringLiteral("rgba(46, 125, 50, 10%)");
        brandLine = QStringLiteral("rgba(46, 125, 50, 24%)");
        onBrand = QStringLiteral("#ffffff");
        danger = QStringLiteral("#c62828");
        dangerSoft = QStringLiteral("#fdecea");
        warn = QStringLiteral("#b26a00");
    }

    m_loginPage->setStyleSheet(QStringLiteral(R"QSS(
QFrame#fbAuthCard, QFrame#fbAuthQrPanel {
    background: %CARD%;
    border: 1px solid %LINE%;
    border-radius: 16px;
}
QLabel#fbAuthQrTitle { color: %INK%; font-size: 15px; font-weight: 800; }
QLabel#fbAuthQrImage {
    background: #ffffff;
    border: 1px solid %LINE%;
    border-radius: 12px;
    color: %INK3%;
    font-size: 12.5px;
    padding: 0px;
}
QLabel#fbAuthQrStatus { color: %INK2%; font-size: 13px; font-weight: 700; }
QLabel#fbAuthTitle { color: %INK%; font-size: 21px; font-weight: 800; }
QLabel#fbAuthSub { color: %INK3%; font-size: 13px; }
QWidget#fbAuthTabs {
    background: %BG_TINT%;
    border-radius: 15px;
}
QPushButton#fbAuthTab {
    background: transparent;
    color: %INK3%;
    border: 1px solid transparent;
    border-radius: 10px;
    font-size: 13.5px;
    font-weight: 700;
}
QPushButton#fbAuthTab:checked { background: %CARD%; color: %BRAND%; border-color: %LINE2%; }
QFrame#fbPwSeg { background: %LINE2%; border: none; border-radius: 3px; }
QFrame#fbPwSeg[on="true"][tone="weak"] { background: %DANGER%; }
QFrame#fbPwSeg[on="true"][tone="fair"] { background: %WARN%; }
QFrame#fbPwSeg[on="true"][tone="good"], QFrame#fbPwSeg[on="true"][tone="great"] { background: %BRAND%; }
QLabel#fbPwStrengthLabel { color: %INK3%; font-size: 12px; font-weight: 800; }
QLabel#fbPwStrengthLabel[tone="weak"] { color: %DANGER%; }
QLabel#fbPwStrengthLabel[tone="fair"] { color: %WARN%; }
QLabel#fbPwStrengthLabel[tone="good"], QLabel#fbPwStrengthLabel[tone="great"] { color: %BRAND%; }
QLabel#fbPwStrengthNote { color: %INK3%; font-size: 12px; }
QLabel#fbFieldLabel { color: %INK2%; font-size: 13px; font-weight: 700; }
QLabel#fbNote { color: %INK3%; font-size: 12.5px; }
QLabel#fbError {
    background: %DANGER_SOFT%;
    color: %DANGER%;
    border-radius: 10px;
    padding: 8px 12px;
    font-size: 12.5px;
}
QLineEdit#fbInput {
    background: %CARD%;
    color: %INK%;
    border: 1px solid %LINE2%;
    border-radius: 10px;
    padding: 8px 12px;
    font-size: 13.5px;
    selection-background-color: %BRAND%;
    selection-color: %ON_BRAND%;
}
QLineEdit#fbInput:hover { border-color: %BRAND_LINE%; }
QLineEdit#fbInput:focus { border-color: %BRAND%; background: %BG_TINT%; }
QLineEdit#fbInput:disabled { color: %INK3%; }
QPushButton#fbPrimaryBlock {
    background: %BRAND%;
    color: %ON_BRAND%;
    border: 1px solid transparent;
    border-radius: 22px;
    font-size: 14.5px;
    font-weight: 700;
}
QPushButton#fbPrimaryBlock:hover { background: %BRAND_HOVER%; }
QPushButton#fbPrimaryBlock:disabled { background: %LINE2%; color: %INK3%; }
QPushButton#fbBtnGhost {
    background: %CARD%;
    color: %INK2%;
    border: 1px solid %LINE2%;
    border-radius: 17px;
    padding: 0 14px;
    font-size: 13px;
    font-weight: 700;
}
QPushButton#fbBtnGhost:hover { border-color: %BRAND_LINE%; color: %BRAND%; }
QPushButton#fbBtnGhost:disabled { background: transparent; color: %INK3%; border-color: %LINE%; }
QPushButton#fbLink {
    background: transparent;
    color: %BRAND%;
    border: none;
    font-size: 13px;
    font-weight: 600;
    padding: 2px;
}
QPushButton#fbLink:hover { color: %BRAND_HOVER%; }
)QSS")
                                  .replace("%BG_TINT%", bgTint)
                                  .replace("%CARD%", card)
                                  .replace("%LINE2%", line2)
                                  .replace("%LINE%", line)
                                  .replace("%INK3%", ink3)
                                  .replace("%INK2%", ink2)
                                  .replace("%INK%", ink)
                                  .replace("%BRAND_HOVER%", brandHover)
                                  .replace("%BRAND_SOFT%", brandSoft)
                                  .replace("%BRAND_LINE%", brandLine)
                                  .replace("%BRAND%", brand)
                                  .replace("%ON_BRAND%", onBrand)
                                  .replace("%WARN%", warn)
                                  .replace("%DANGER_SOFT%", dangerSoft)
                                  .replace("%DANGER%", danger));

    // 协议提示里的链接颜色跟着主题走：换主题后重写一遍富文本
    if (m_loginLegalNote) {
        m_loginLegalNote->setText(
            tr("<div align=\"center\">登录或注册前需同意 <a href=\"terms\" style=\"color:%1;"
               "text-decoration:none;\">《方块盒子使用协议》</a>和 <a href=\"privacy\" "
               "style=\"color:%1;text-decoration:none;\">《方块盒子隐私政策》</a>。</div>")
                .arg(brand));
    }
}

/* ============================================================
 * 完成页
 * ============================================================ */
void OnboardingWizard::buildDonePage()
{
    QWidget *page = new QWidget(m_stack);
    page->setObjectName(QStringLiteral("obwPageDone"));
    QVBoxLayout *lay = new QVBoxLayout(page);
    lay->setContentsMargins(40, 32, 40, 20);
    lay->setSpacing(4);
    lay->addStretch();

    // 光环 104 + 对勾 80：圆角用边长一半；✔(U+2714) 在 Windows 会当彩色 emoji 渲染，
    // 必须用 U+2713 才能吃到 QSS 白色
    QWidget *halo = new QWidget(page);
    halo->setObjectName(QStringLiteral("obwDoneHalo"));
    halo->setFixedSize(104, 104);
    halo->setAttribute(Qt::WA_StyledBackground, true);
    QHBoxLayout *haloLay = new QHBoxLayout(halo);
    haloLay->setContentsMargins(0, 0, 0, 0);
    haloLay->setAlignment(Qt::AlignCenter);
    QLabel *icon = new QLabel(QStringLiteral("\u2713"), halo);
    icon->setObjectName(QStringLiteral("obwDoneIcon"));
    icon->setFixedSize(80, 80);
    icon->setAlignment(Qt::AlignCenter);
    haloLay->addWidget(icon);
    lay->addWidget(halo, 0, Qt::AlignHCenter);

    QLabel *doneTitle = new QLabel(tr("\u4E00\u5207\u5C31\u7EEA\uFF01"), page);
    doneTitle->setObjectName(QStringLiteral("obwDoneTitle"));
    doneTitle->setAlignment(Qt::AlignCenter);
    lay->addWidget(doneTitle);

    QLabel *doneDesc = new QLabel(
        tr("\u65B9\u5757\u76D2\u5B50\u5DF2\u5B8C\u6210\u57FA\u7840\u914D\u7F6E\uFF0C\u53EF\u4EE5\u5F00\u59CB\u5B89\u88C5\u4E0E\u73A9\u4F60\u7684\u7B2C\u4E00\u4E2A Minecraft \u5B9E\u4F8B\u4E86\u3002"), page);
    doneDesc->setObjectName(QStringLiteral("obwDoneDesc"));
    doneDesc->setAlignment(Qt::AlignCenter);
    doneDesc->setWordWrap(true);
    lay->addWidget(doneDesc);

    m_doneSummaryWidget = new QWidget(page);
    m_doneSummaryWidget->setObjectName(QStringLiteral("obwDoneSummary"));
    QHBoxLayout *sumLay = new QHBoxLayout(m_doneSummaryWidget);
    sumLay->setContentsMargins(0, 14, 0, 0);
    sumLay->setSpacing(8);
    sumLay->addStretch();
    lay->addWidget(m_doneSummaryWidget);
    lay->addStretch();

    QHBoxLayout *actions = new QHBoxLayout();
    actions->setSpacing(12);
    actions->addStretch();
    QPushButton *backBtn = new QPushButton(tr("\u8FD4\u56DE\u8BBE\u7F6E"), page);
    backBtn->setObjectName(QStringLiteral("obwBtnSecondary"));
    backBtn->setCursor(Qt::PointingHandCursor);
    m_doneBackBtn = backBtn;
    QPushButton *startBtn = new QPushButton(tr("\u5F00\u59CB\u4F7F\u7528\u65B9\u5757\u76D2\u5B50"), page);
    startBtn->setObjectName(QStringLiteral("obwBtnPrimary"));
    startBtn->setCursor(Qt::PointingHandCursor);
    // 页面没有「关闭」概念：交给主窗口决定回到哪一页（首页 / 设置）
    connect(backBtn, &QPushButton::clicked, this, &OnboardingWizard::backRequested);
    connect(startBtn, &QPushButton::clicked, this, &OnboardingWizard::finished);
    actions->addWidget(backBtn);
    actions->addWidget(startBtn);
    actions->addStretch();
    lay->addLayout(actions);

    m_stack->addWidget(page);
}

/* ============================================================
 * 步骤导航与状态
 * ============================================================ */
int OnboardingWizard::guideStep() const
{
    // 语言(0) → 使用协议(1) → [下载源] → 引导方式
    return m_hasDlSourceStep ? 3 : 2;
}

int OnboardingWizard::stackIndexForStep(int logicalStep) const
{
    // 语言恒为 stack 0，使用协议紧跟在语言之后（stack 1）
    if (logicalStep == 0)
        return 0;
    if (logicalStep == 1)
        return 1;
    // 下载源步骤仅在选择繁體中文时出现，位于 stack 2
    if (m_hasDlSourceStep && logicalStep == 2)
        return 2;

    const int guide = guideStep();
    if (logicalStep == guide)
        return 3;   // stack 3 引导

    if (m_method == MethodImport) {
        // 导入 → [图形层] → 样式 → 登录 → 完成
        if (logicalStep == guide + 1)
            return 4;   // stack 4 导入
        if (hasGraphicsStep() && logicalStep == guide + 2)
            return 11;  // stack 11 图形层
        const int tail = hasGraphicsStep() ? 3 : 2;
        if (logicalStep == guide + tail)
            return 8;   // stack 8 样式
        if (logicalStep == guide + tail + 1)
            return 9;   // stack 9 登录
        if (logicalStep == guide + tail + 2)
            return 10;  // stack 10 完成
    } else {
        // 账户 → Java → [图形层] → 文件夹 → 样式 → 登录 → 完成
        if (logicalStep == guide + 1)
            return 5;   // stack 5 账户
        if (logicalStep == guide + 2)
            return 6;   // stack 6 Java
        if (hasGraphicsStep() && logicalStep == guide + 3)
            return 11;  // stack 11 图形层
        const int tail = hasGraphicsStep() ? 4 : 3;
        if (logicalStep == guide + tail)
            return 7;   // stack 7 文件夹
        if (logicalStep == guide + tail + 1)
            return 8;   // stack 8 样式
        if (logicalStep == guide + tail + 2)
            return 9;   // stack 9 登录
        if (logicalStep == guide + tail + 3)
            return 10;  // stack 10 完成
    }
    return 0;
}

int OnboardingWizard::doneStep() const
{
    // 语言与使用协议各占一步；选择繁體中文时再多一步「下载源选择」，
    // 安卓再多一步「安装图形层」
    const int extra = (hasGraphicsStep() ? 1 : 0) + (m_hasDlSourceStep ? 1 : 0);
    if (m_method == MethodImport)
        return 6 + extra;
    return 8 + extra;
}

int OnboardingWizard::stepperProgress() const
{
    // 完成页（导入=6/7 / 手动=8/9）时全部可见步骤标记完成
    return qMin(m_currentStep, doneStep());
}

void OnboardingWizard::showStep(int logicalStep)
{
    if (logicalStep < 0 || logicalStep > doneStep())
        return;
    m_currentStep = logicalStep;
    // 离开登录步骤就不再等那张码（作废 + 停轮询），别让它一直在后台跑
    const QWidget *before = m_stack->currentWidget();
    m_stack->setCurrentIndex(stackIndexForStep(logicalStep));
    if (before != m_loginPage && m_stack->currentWidget() == m_loginPage)
        syncLoginStep();
    else if (before == m_loginPage && m_stack->currentWidget() != m_loginPage)
        stopLoginQr();
    // 走到图形层这一步：重新检测一次，并从依赖清单确认有没有图形层包可装
    if (m_graphicsPage && m_stack->currentWidget() == m_graphicsPage) {
        m_obGfxNotice.clear();
        refreshOnboardingGraphics();
        if (RuntimeDependencyManager *deps = RuntimeDependencyManager::instance()) {
            if (!deps->isChecking())
                deps->checkForUpdates(this, true);
        }
    }
    syncStepper();
    updateFooterState();
    // 进入导入页后再量一次宽度（此时页面已经真正完成布局）
    if (m_launcherCardsLayout && m_pages.size() > 4
        && m_stack->currentWidget() == m_pages.at(4)) {
        QTimer::singleShot(0, this, [this]() { updateLauncherCardWidths(); });
    }
}

void OnboardingWizard::syncStepper()
{
    const bool isImport = (m_method == MethodImport);
    const int progress = stepperProgress();

    // 账户/导入节点（node 4）标签按引导方式动态显示：手动 → 账户管理；导入 → 导入启动器
    if (m_stepLabels.size() >= 5) {
        m_stepLabels.at(4)->setText(isImport
                                        ? tr("\u5BFC\u5165\u542F\u52A8\u5668")
                                        : tr("\u8D26\u6237\u7BA1\u7406"));
    }

    // 可见节点：0 语言 / 1 使用协议 / 2 下载源（仅繁體中文）/ 3 引导方式 /
    //           4 账户·导入 / 5 Java / 6 图形层（仅安卓）/ 7 文件夹 / 8 样式 / 9 登录
    // 导入方式隐藏 Java(5) 与文件夹(7)，非繁体隐藏下载源(2)，非安卓隐藏图形层(6)
    QList<int> order;
    if (isImport) {
        order = m_hasDlSourceStep ? QList<int>{0, 1, 2, 3, 4} : QList<int>{0, 1, 3, 4};
        if (hasGraphicsStep())
            order << 6;
        order << 8 << 9;
    } else {
        order = m_hasDlSourceStep ? QList<int>{0, 1, 2, 3, 4} : QList<int>{0, 1, 3, 4};
        order << 5;
        if (hasGraphicsStep())
            order << 6;
        order << 7 << 8 << 9;
    }
    QSet<int> visible;
    for (int idx : order)
        visible.insert(idx);

    for (int i = 0; i < m_stepNodes.size(); ++i)
        m_stepNodes.at(i)->setVisible(visible.contains(i));

    // 手机上一屏放不下太多节点时只留序号圆点（文字会把整条撑出屏幕）
    const bool compactStepper = order.size() > 8 && AndroidGraphicsLayer::isSupported();
    for (int i = 0; i < m_stepLabels.size(); ++i)
        m_stepLabels.at(i)->setVisible(!compactStepper);
    for (int i = 0; i < m_stepLines.size(); ++i)
        m_stepLines.at(i)->setFixedWidth(compactStepper ? 22 : 44);

    // 连接线：相邻可见节点之间显示"起点节点之后"的那条线段
    // （导入方式跳过 Java/文件夹时，导入→样式之间仍保留一条连线，对齐 HTML 原型）
    QSet<int> visibleLines;
    for (int k = 0; k + 1 < order.size(); ++k) {
        const int from = order.at(k);
        if (from < m_stepLines.size())
            visibleLines.insert(from);
    }
    for (int i = 0; i < m_stepLines.size(); ++i)
        m_stepLines.at(i)->setVisible(visibleLines.contains(i));

    // 可见节点重排编号并按顺序标记状态
    int n = 0;
    for (int idx : order) {
        QLabel *dot = m_stepDots.at(idx);
        QLabel *label = m_stepLabels.at(idx);
        const bool done = progress > n;
        const bool active = progress == n;
        // 完成步骤显示对勾，进行中/待办显示序号
        dot->setText(done ? QStringLiteral("✓") : QString::number(n + 1));
        dot->setProperty("state", done ? QStringLiteral("done")
                                       : (active ? QStringLiteral("active") : QStringLiteral("todo")));
        label->setProperty("state", done ? QStringLiteral("done")
                                         : (active ? QStringLiteral("active") : QStringLiteral("off")));
        dot->style()->unpolish(dot);
        dot->style()->polish(dot);
        label->style()->unpolish(label);
        label->style()->polish(label);
        ++n;
    }
    // 可见节点之间的连接线
    n = 0;
    for (int i = 0; i < m_stepLines.size(); ++i) {
        if (!visibleLines.contains(i))
            continue;
        QFrame *line = m_stepLines.at(i);
        line->setProperty("state", progress > n ? QStringLiteral("done") : QStringLiteral("todo"));
        line->style()->unpolish(line);
        line->style()->polish(line);
        ++n;
    }
}

QLabel *OnboardingWizard::makeSectionTitle(const QString &text)
{
    QLabel *label = new QLabel(text, m_stack);
    label->setObjectName(QStringLiteral("obwSectionTitle"));
    return label;
}

void OnboardingWizard::updateFooterState()
{
    if (m_currentStep >= doneStep()) {
        m_prevBtn->setVisible(false);
        m_nextBtn->setVisible(false);
        return;
    }
    m_prevBtn->setVisible(m_currentStep != 0);
    m_nextBtn->setVisible(true);
    m_nextBtn->setEnabled(true);

    // 「跳过引导」会直接跳到完成页：还没同意协议时（语言步或协议步）不给这个入口，
    // 否则可以绕开协议页。已经同意过的用户重新打开引导时不受影响。
    const bool agreed = UserAgreementDialog::isCurrentAccepted(
        UserAgreementDialog::FirstLaunch);
    if (m_currentStep == 1)
        m_skipBtn->setVisible(false);
    else if (m_currentStep == 0)
        m_skipBtn->setVisible(agreed);
    else
        m_skipBtn->setVisible(true);

    // 最后一个配置步骤（完成页前一步）：手动为登录，导入为登录（跳过 Java/文件夹）
    const int lastConfig = doneStep() - 1;
    if (m_currentStep == 0) {
        m_nextBtn->setText(tr("\u4E0B\u4E00\u6B65"));
        m_footerHint->setText(tr("\u9009\u62E9\u8BED\u8A00\u540E\u5F00\u59CB\u5F15\u5BFC"));
    } else if (m_currentStep == 1) {
        // 使用协议：勾选同意后才能继续，不同意就停在这一步
        const bool checked = (m_agreementCheck && m_agreementCheck->isChecked());
        m_nextBtn->setEnabled(checked);
        m_nextBtn->setText(tr("\u4E0B\u4E00\u6B65"));
        m_footerHint->setText(checked
                                  ? tr("\u5DF2\u540C\u610F\u534F\u8BAE\uFF0C\u70B9\u51FB\u300C\u4E0B\u4E00\u6B65\u300D\u7EE7\u7EED")
                                  : tr("\u8BF7\u5148\u9605\u8BFB\u5E76\u52FE\u9009\u540C\u610F\u300A\u65B9\u5757\u76D2\u5B50\u4F7F\u7528\u534F\u8BAE\u300B\u548C\u300A\u9690\u79C1\u653F\u7B56\u300B"));
    } else if (m_currentStep == lastConfig) {
        // 登录步骤：登录 / 跳过都往完成页走
        m_nextBtn->setText(tr("\u5B8C\u6210"));
        m_footerHint->setText(tr("\u767B\u5F55\u6216\u8DF3\u8FC7\u767B\u5F55\uFF0C\u90FD\u53EF\u4EE5\u70B9\u300C\u5B8C\u6210\u300D\u8FDB\u5165\u65B9\u5757\u76D2\u5B50"));
    } else if (hasGraphicsStep()
               && m_currentStep == (m_method == MethodImport ? guideStep() + 2 : guideStep() + 3)) {
        // 安装图形层：没就绪也不拦人（设置里还能补），但要说清楚后果
        m_nextBtn->setText(tr("\u4E0B\u4E00\u6B65"));
        const AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();
        m_footerHint->setText(layer.ready
            ? tr("\u56FE\u5F62\u5C42\u5DF2\u5C31\u7EEA\uFF0C\u53EF\u4EE5\u7EE7\u7EED\u4E0B\u4E00\u6B65")
            : tr("\u56FE\u5F62\u5C42\u8FD8\u6CA1\u5C31\u7EEA\uFF0C\u73B0\u5728\u542F\u52A8\u6E38\u620F\u4F1A\u63D0\u793A\u7F3A\u5C11\u4EC0\u4E48"));
    } else {
        m_nextBtn->setText(tr("\u4E0B\u4E00\u6B65"));
        m_footerHint->setText(tr("\u70B9\u51FB\u300C\u4E0B\u4E00\u6B65\u300D\u7EE7\u7EED"));
    }
}

void OnboardingWizard::onAgreementToggled(bool checked)
{
    // 勾选即记下同意状态：之后重新进入引导不会再来一次，条款版本升级后会重新询问
    if (checked)
        UserAgreementDialog::markCurrentAccepted(UserAgreementDialog::FirstLaunch);

    // 页面构建阶段底部按钮还没建出来，只记录状态即可
    if (!m_nextBtn || m_currentStep != 1)
        return;
    m_nextBtn->setEnabled(checked);
    m_footerHint->setText(checked
                              ? tr("\u5DF2\u540C\u610F\u534F\u8BAE\uFF0C\u70B9\u51FB\u300C\u4E0B\u4E00\u6B65\u300D\u7EE7\u7EED")
                              : tr("\u8BF7\u5148\u9605\u8BFB\u5E76\u52FE\u9009\u540C\u610F\u300A\u65B9\u5757\u76D2\u5B50\u4F7F\u7528\u534F\u8BAE\u300B\u548C\u300A\u9690\u79C1\u653F\u7B56\u300B"));
}

void OnboardingWizard::onPickLanguage(int index)
{
    if (index < 0 || index >= m_languageCards.size())
        return;
    if (m_languagePackDownloading)
        return;   // 上一次的语言包还在下载，等它结束再换
    const LanguageManager::Language selected = static_cast<LanguageManager::Language>(index);
    // 非中文（English / Español / 日本語 / Русский）用户默认使用官方下载源；
    // 繁體中文由新增的「下载源选择」步骤由用户自行决定。
    if (selected != LanguageManager::Chinese && selected != LanguageManager::ChineseTraditional)
        setAllDownloadSourcesOfficial();
    // 与当前已加载语言相同则无需重启，留在向导内继续
    if (selected == LanguageManager::instance()->currentLanguage()) {
        m_footerHint->setText(tr("\u8BED\u8A00\u672A\u53D8\u66F4\uFF0C\u70B9\u51FB\u300C\u4E0B\u4E00\u6B65\u300D\u7EE7\u7EED\u3002"));
        return;
    }
    // 不随安装包内置的语言：先把语言包下好，下完再重启切换
    if (!LanguageManager::isInstalled(selected)) {
        startLanguagePackDownload(index);
        return;
    }
    requestLanguageRestart(index);
}

void OnboardingWizard::startLanguagePackDownload(int langIndex)
{
    if (m_languagePackDownloading)
        return;
    if (langIndex < 0 || langIndex >= m_languageCards.size())
        return;

    LanguageManager *langManager = LanguageManager::instance();
    m_languagePackDownloading = true;
    m_languagePackLangIndex = langIndex;
    m_nextBtn->setEnabled(false);
    m_prevBtn->setEnabled(false);
    m_skipBtn->setEnabled(false);
    m_footerHint->setText(tr("\u6B63\u5728\u4E0B\u8F7D\u300C%1\u300D\u8BED\u8A00\u5305\u2026")
                              .arg(LanguageManager::nativeName(
                                  static_cast<LanguageManager::Language>(langIndex))));
    langManager->downloadLanguagePack(static_cast<LanguageManager::Language>(langIndex));
}

void OnboardingWizard::setAllDownloadSourcesOfficial()
{
    SettingsManager *sm = SettingsManager::instance();
    sm->setDownloadSource(DownloadSource::Official);
    sm->setForgeDownloadSource(ForgeDownloadSource::Official);
    sm->setFabricDownloadSource(FabricDownloadSource::Official);
    sm->setOptiFineDownloadSource(OptiFineDownloadSource::Official);
    sm->setNeoForgeDownloadSource(NeoForgeDownloadSource::Official);
}

void OnboardingWizard::onPickDownloadSource(int index)
{
    const bool official = (index == 0);
    SettingsManager *sm = SettingsManager::instance();
    sm->setDownloadSource(official ? DownloadSource::Official : DownloadSource::BMCL);
    sm->setForgeDownloadSource(official ? ForgeDownloadSource::Official : ForgeDownloadSource::BMCL);
    sm->setFabricDownloadSource(official ? FabricDownloadSource::Official : FabricDownloadSource::BMCL);
    sm->setOptiFineDownloadSource(official ? OptiFineDownloadSource::Official : OptiFineDownloadSource::BMCL);
    sm->setNeoForgeDownloadSource(official ? NeoForgeDownloadSource::Official : NeoForgeDownloadSource::BMCL);
    m_footerHint->setText(official
                              ? tr("\u5DF2\u9009\u62E9\u5B98\u65B9\u6E90\u3002")
                              : tr("\u5DF2\u9009\u62E9 BMCL \u955C\u50CF\u6E90\u3002"));
}

void OnboardingWizard::requestLanguageRestart(int langIndex)
{
    // 仅持久化偏好（不调用 setLanguage，避免在已构建的页面上触发
    // LanguageChange 实时重译导致崩溃）；由主程序重启并在下次启动 loadLanguageSync() 应用。
    LanguageManager::instance()->setLanguagePreference(
        static_cast<LanguageManager::Language>(langIndex));
    m_footerHint->setText(tr("\u6B63\u5728\u91CD\u542F\u4EE5\u5E94\u7528\u8BED\u8A00\u2026"));
    // 由主窗口收到 restartRequested() 后启动新进程并退出当前进程。
    // 注意：此处不经过 goDone()，故不打 onboarding/completed 标记，下次启动会再次进入引导以继续。
    emit restartRequested();
}

void OnboardingWizard::onMethodPicked(int method)
{
    m_method = method;
    if (method == MethodSkip) {
        goDone();
        return;
    }
    syncStepper(); // 立即刷新步骤条第 4 步标签（账户管理 / 导入启动器）
    updateFooterState();
}

void OnboardingWizard::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // 将引导方式卡片右上角对勾徽章钉在卡片右上角内侧
    for (int i = 0; i < 3; ++i) {
        if (m_methodCards[i] && i < m_methodChecks.size()) {
            QLabel *check = m_methodChecks.at(i);
            check->move(m_methodCards[i]->width() - check->width() - 12, 12);
        }
    }
    // 窗口尺寸变化后重算启动器卡片的固定宽度（延迟一拍，等布局把页面宽度算完）
    if (m_launcherCardsLayout)
        QTimer::singleShot(0, this, [this]() { updateLauncherCardWidths(); });
}

void OnboardingWizard::onNextClicked()
{
    if (m_currentStep >= doneStep())
        return;
    // 使用协议步：没勾选同意就停在这里，不能进下一步
    if (m_currentStep == 1
        && !(m_agreementCheck && m_agreementCheck->isChecked())) {
        updateFooterState();
        m_footerHint->setText(
            tr("\u8BF7\u5148\u9605\u8BFB\u5E76\u52FE\u9009\u540C\u610F\u300A\u65B9\u5757\u76D2\u5B50\u4F7F\u7528\u534F\u8BAE\u300B\u548C\u300A\u9690\u79C1\u653F\u7B56\u300B"));
        return;
    }
    // 完成页前一步点击「完成」/「开始使用」，其余按流程线性前进
    if (m_currentStep == doneStep() - 1) {
        goDone();
        return;
    }
    showStep(m_currentStep + 1);
}

void OnboardingWizard::onPrevClicked()
{
    if (m_currentStep <= 0)
        return;
    // 引导方式的逻辑步骤（使用协议之后，繁體中文还多一步下载源）
    const int guide = guideStep();
    if (m_currentStep == 1) {
        showStep(0);  // 使用协议 / 下载源 / 引导方式 → 语言
        return;
    }
    // 手动流程：账户 / Java → 引导方式（便于重新选择引导方式）
    if (m_method == MethodManual
        && (m_currentStep == guide + 1 || m_currentStep == guide + 2)) {
        showStep(guide);
        return;
    }
    showStep(m_currentStep - 1);
}

void OnboardingWizard::onSkipClicked()
{
    goDone();
}

void OnboardingWizard::goDone()
{
    // 兜底：没同意使用协议就进不了完成页（例如外部调用直接跳完成）
    if (!UserAgreementDialog::isCurrentAccepted(UserAgreementDialog::FirstLaunch)) {
        showStep(1);
        return;
    }
    m_currentStep = doneStep();
    // 从登录步骤跳过来就不再等那张码（作废 + 停轮询）
    stopLoginQr();
    m_stack->setCurrentIndex(stackIndexForStep(m_currentStep));
    syncStepper();
    updateFooterState();

    // 到达完成页即标记引导完成（完成页上的"开始使用"/"返回设置"都不会再让引导重复）。
    // 语言切换走 requestLanguageRestart()->reject()，不经过这里，故不会标记完成，重启后继续引导。
    SettingsManager::instance()->setProperty("onboarding/completed", true);

    // 完成页汇总 chips
    if (m_doneSummaryWidget) {
        QLayout *oldLay = m_doneSummaryWidget->layout();
        if (oldLay) {
            while (QLayoutItem *item = oldLay->takeAt(0)) {
                if (QWidget *w = item->widget())
                    w->deleteLater();
                delete item;
            }
            delete oldLay;
        }
        QHBoxLayout *sum = new QHBoxLayout(m_doneSummaryWidget);
        sum->setContentsMargins(0, 14, 0, 0);
        sum->setSpacing(8);
        sum->addStretch();

        QStringList chips;
        if (m_method == MethodImport) {
            chips << (m_imported.isEmpty() ? tr("\u5BFC\u5165\uFF1A\u5DF2\u8DF3\u8FC7\u5BFC\u5165")
                                            : tr("\u5BFC\u5165\uFF1A%1 \u4E2A\u542F\u52A8\u5668").arg(m_imported.size()));
        } else if (m_method == MethodManual) {
            const int n = SettingsManager::instance()->getAccounts().size();
            chips << tr("\u8D26\u6237\uFF1A%1 \u4E2A").arg(n);
        }
        const int javaN = SettingsManager::instance()->getJavaInstallations().size();
        chips << tr("Java\uFF1A%1 \u4E2A\u8FD0\u884C\u65F6").arg(javaN);
        // 安卓的图形层：把最终用的那套渲染层也写进汇总，用户回头能对上
        if (AndroidGraphicsLayer::isSupported()) {
            const AndroidGraphicsLayer::Layer layer = AndroidGraphicsLayer::resolve();
            chips << (layer.ready
                          ? tr("\u56FE\u5F62\u5C42\uFF1A%1").arg(layer.rendererName)
                          : tr("\u56FE\u5F62\u5C42\uFF1A\u672A\u5C31\u7EEA"));
        }
        const int folderN = SettingsManager::instance()->getInstanceFolders().size();
        chips << tr("\u5B9E\u4F8B\u6587\u4EF6\u5939\uFF1A%1 \u4E2A").arg(folderN);
        chips << (ThemeManager::instance()->currentTheme() == ThemeManager::DarkTheme
                      ? tr("\u5916\u89C2\uFF1A\u6DF1\u8272\u4E3B\u9898")
                      : tr("\u5916\u89C2\uFF1A\u6D45\u8272\u4E3B\u9898"));
        // 登录步骤的结果也进汇总：已登录给账号名，没登录不提这茬
        if (ForumAccountService::instance()->isLoggedIn()) {
            const ForumUser user = ForumAccountService::instance()->user();
            const QString name = user.displayName.isEmpty() ? user.username : user.displayName;
            chips << tr("\u8BBA\u575B\u8D26\u6237\uFF1A\u5DF2\u767B\u5F55 %1").arg(name);
        }

        for (const QString &chip : chips) {
            QLabel *c = new QLabel(QStringLiteral("\u2713 ") + chip, m_doneSummaryWidget);
            c->setObjectName(QStringLiteral("obwDoneChip"));
            sum->addWidget(c);
        }
        sum->addStretch();
    }
    m_prevBtn->setVisible(false);
    m_nextBtn->setVisible(false);
    // 已经走完引导：完成页不再需要「跳过引导」，「返回设置」按进入来源决定
    m_skipBtn->setVisible(false);
    if (m_doneBackBtn)
        m_doneBackBtn->setVisible(m_doneBackAvailable);
    m_footerHint->setText(tr("\u5DF2\u5B8C\u6210\u5168\u90E8\u5F15\u5BFC"));
}

/* ============================================================
 * 再次进入本页（设置 → 新手引导）
 * ============================================================ */
void OnboardingWizard::resetToFirstStep()
{
    // 复位流程状态，回到第一步；底部按钮由 updateFooterState 恢复
    m_method = MethodManual;
    m_imported.clear();
    m_skipBtn->setVisible(true);
    // 协议勾选按已记录的同意状态重新摆一次（上次可能在协议页手动取消过勾选）
    if (m_agreementCheck) {
        QSignalBlocker blocker(m_agreementCheck);
        m_agreementCheck->setChecked(
            UserAgreementDialog::isCurrentAccepted(UserAgreementDialog::FirstLaunch));
    }
    showStep(0);
    // 上一次引导之后用户可能又改过账户 / Java / 实例文件夹，这里重新读一遍配置
    refreshAccountList();
    refreshJavaList();
    refreshFolderList();
    // 图形层可能在设置里换过渲染层 / 装了更新包：重新检测一次
    m_obGfxNotice.clear();
    m_obGfxAutoInstall = false;
    refreshOnboardingGraphics();
    // 主题色也可能在设置里改过：重新点亮强调色色板，避免停在上次引导时的选中项
    syncAccentSelection();
}

void OnboardingWizard::setReturnToSettingsAvailable(bool available)
{
    m_doneBackAvailable = available;
    if (m_doneBackBtn)
        m_doneBackBtn->setVisible(available);
}

/* ============================================================
 * Step4 导入启动器
 * ============================================================ */
void OnboardingWizard::onLauncherScan(const QString &key)
{
    const int idx = m_launcherKeys.indexOf(key);
    if (idx < 0)
        return;
    QLabel *statusDot = m_launcherStatus.value(idx);
    QLabel *statusText = m_launcherStatusText.value(idx);
    if (statusText)
        statusText->setText(tr("\u6B63\u5728\u626B\u63CF\u2026"));
    if (statusDot) {
        statusDot->setProperty("state", QStringLiteral("scanning"));
        statusDot->style()->unpolish(statusDot);
        statusDot->style()->polish(statusDot);
    }

    // 真实检测：读取数据目录
    QTimer::singleShot(150, this, [this, idx, key]() {
        applyLauncherDetect(idx, LauncherImporter::detectOne(key));
    });
}

void OnboardingWizard::onLauncherImport(const QString &key)
{
    if (m_imported.contains(key))
        return;
    const int idx = m_launcherKeys.indexOf(key);
    if (idx < 0)
        return;

    SettingsManager *sm = SettingsManager::instance();

    // 真实导入：账户 + 游戏目录 + Java + 内存
    // 账户数量按导入前后差值统计（同名账户会被自动去重，不能直接数解析结果）
    const int accountsBefore = sm->getAccounts().size();
    importAccountsFor(key);
    const int addedAccounts = sm->getAccounts().size() - accountsBefore;

    const LauncherImportResult r = LauncherImporter::importFrom(key);

    // 游戏目录注册成实例文件夹（已在列表里的不重复添加）
    const QList<InstanceFolderInfo> existingFolders = sm->getInstanceFolders();
    int addedFolders = 0;
    const auto registerFolder = [&](const QString &dir) {
        const QString absDir = QDir(dir).absolutePath();
        for (const InstanceFolderInfo &folder : existingFolders) {
            if (QDir(folder.path).absolutePath().compare(absDir, Qt::CaseInsensitive) == 0)
                return; // 已注册过
        }
        sm->addInstanceFolder(importedFolderName(key, dir), QDir::toNativeSeparators(absDir), false);
        ++addedFolders;
    };
    for (const QString &dir : r.instanceDirs)
        registerFolder(dir);
    if (!r.minecraftDir.isEmpty() && r.instanceDirs.isEmpty())
        registerFolder(r.minecraftDir);

    // Java：启动器里登记的全部运行时（合并去重，以前只带一个）
    int addedJavas = 0;
    for (const QString &javaExe : r.javaPaths) {
        if (importJavaPath(javaExe))
            ++addedJavas;
    }
    if (addedJavas == 0 && !r.javaPath.isEmpty() && importJavaPath(r.javaPath))
        ++addedJavas;

    // 第三方登录服务器（authlib-injector）：按地址去重
    int addedAuthServers = 0;
    {
        QStringList known;
        for (const AuthServerInfo &server : sm->getAuthServers())
            known << server.url.toLower();
        for (const LauncherAuthServer &server : r.authServers) {
            if (server.url.isEmpty() || known.contains(server.url.toLower()))
                continue;
            sm->addAuthServer(server.url, server.name);
            known << server.url.toLower();
            ++addedAuthServers;
        }
    }

    // 下载源 / 下载线程：启动器用镜像的话，方块盒子也跟着用镜像
    QString downloadSourceText;
    if (r.downloadSource == 0 || r.downloadSource == 1) {
        const bool bmcl = (r.downloadSource == 1);
        const DownloadSource source = bmcl ? DownloadSource::BMCL : DownloadSource::Official;
        sm->setDownloadSource(source);
        sm->setForgeDownloadSource(bmcl ? ForgeDownloadSource::BMCL : ForgeDownloadSource::Official);
        sm->setFabricDownloadSource(bmcl ? FabricDownloadSource::BMCL : FabricDownloadSource::Official);
        sm->setOptiFineDownloadSource(bmcl ? OptiFineDownloadSource::BMCL : OptiFineDownloadSource::Official);
        sm->setNeoForgeDownloadSource(bmcl ? NeoForgeDownloadSource::BMCL : NeoForgeDownloadSource::Official);
        downloadSourceText = bmcl ? tr("\u955C\u50CF") : tr("\u5B98\u65B9");
    }
    if (r.downloadThreads > 0)
        sm->setDownloadThreadCount(r.downloadThreads);

    // 内存：大小 + 是否自动分配
    if (r.javaMaxMemoryMb > 0)
        sm->setMaxMemory(r.javaMaxMemoryMb);
    if (r.javaMinMemoryMb > 0)
        sm->setMinMemory(r.javaMinMemoryMb);
    if (r.autoMemoryKnown)
        sm->setAutoMemoryEnabled(r.autoMemory);

    // 汇总本次真正新增的内容
    QStringList parts;
    if (addedAccounts > 0)
        parts << tr("%1 \u4E2A\u8D26\u6237").arg(addedAccounts);
    if (r.versionCount > 0)
        parts << tr("%1 \u4E2A\u7248\u672C").arg(r.versionCount);
    if (addedFolders > 0)
        parts << tr("%1 \u4E2A\u6E38\u620F\u76EE\u5F55").arg(addedFolders);
    if (addedJavas > 0)
        parts << tr("%1 \u4E2A Java").arg(addedJavas);
    if (addedAuthServers > 0)
        parts << tr("%1 \u4E2A\u767B\u5F55\u670D\u52A1\u5668").arg(addedAuthServers);
    if (!downloadSourceText.isEmpty())
        parts << tr("\u4E0B\u8F7D\u6E90\uFF1A%1").arg(downloadSourceText);
    if (r.javaMaxMemoryMb > 0 && r.autoMemoryKnown && r.autoMemory)
        parts << tr("\u5185\u5B58\u81EA\u52A8\u5206\u914D\uFF08\u4E0A\u9650 %1 MB\uFF09").arg(r.javaMaxMemoryMb);
    else if (r.javaMaxMemoryMb > 0)
        parts << tr("\u5185\u5B58 %1 MB").arg(r.javaMaxMemoryMb);
    // 安卓启动器的账户基本都在应用私有目录，读不到时明确告诉用户还要自己登录一次
    if ((key == QStringLiteral("fcl") || key == QStringLiteral("zl2")
         || key == QStringLiteral("pojav") || key == QStringLiteral("other"))
        && addedAccounts == 0)
        parts << tr("\u8D26\u6237\u9700\u5728\u300C\u8BBE\u7F6E \u2192 \u8D26\u6237\u7BA1\u7406\u300D\u91CC\u91CD\u65B0\u767B\u5F55");

    if (parts.isEmpty()) {
        // 什么都没拿到：保留按钮，用户可「重新检测」后再试
        m_footerHint->setText(tr("\u8BE5\u542F\u52A8\u5668\u91CC\u6CA1\u6709\u627E\u5230\u53EF\u5BFC\u5165\u7684\u8D26\u6237\u6216\u7248\u672C\uFF0C\u53EF\u5728\u540E\u9762\u7684\u6B65\u9AA4\u91CC\u624B\u52A8\u6DFB\u52A0"));
        return;
    }

    m_imported.append(key);
    // 只把「导入」按钮置灰，不改按钮文字/控件，各张卡宽度保持完全一致
    if (QPushButton *importBtn = m_launcherImportBtn.value(idx)) {
        importBtn->setEnabled(false);
        importBtn->setToolTip(tr("\u5DF2\u4ECE\u8BE5\u542F\u52A8\u5668\u5BFC\u5165\u5B8C\u6210"));
    }
    applyLauncherDetect(idx, LauncherImporter::detectOne(key));

    m_footerHint->setText(tr("\u5DF2\u4ECE %1 \u5BFC\u5165\uFF1A%2")
                              .arg(launcherDisplayName(key), parts.join(QStringLiteral(" \u00B7 "))));

    // 让后面的账户 / Java / 文件夹页立刻显示导入结果
    if (addedAccounts > 0)
        refreshAccountList();
    if (addedJavas > 0)
        refreshJavaList();
    if (addedFolders > 0)
        refreshFolderList();
}

bool OnboardingWizard::importJavaPath(const QString &javaExe)
{
    SettingsManager *sm = SettingsManager::instance();
    const QList<QPair<QString, QString>> existing = sm->getJavaInstallations();
    for (const auto &inst : existing) {
        if (inst.first.compare(javaExe, Qt::CaseInsensitive) == 0)
            return false; // 已存在
    }
    // 版本标签：优先取父目录名（如 jdk-17.0.2）；父目录是 bin 时再往上一层
    // （启动器自带的 runtime/java-runtime-delta/bin/java.exe 才不会显示成 "bin"）
    QDir javaDir = QFileInfo(javaExe).absoluteDir();
    if (javaDir.dirName().compare(QStringLiteral("bin"), Qt::CaseInsensitive) == 0 || javaDir.dirName().isEmpty())
        javaDir.cdUp();
    const QString name = javaDir.dirName();
    QList<QPair<QString, QString>> updated = existing;
    updated.append(qMakePair(javaExe, name));
    sm->setJavaInstallations(updated);
    return true;
}

QList<AccountInfo> OnboardingWizard::importAccountsFor(const QString &key)
{
    // 通过 LauncherImporter 解析账户并写入 SettingsManager（同名自动去重）
    const QList<AccountInfo> imported = LauncherImporter::importAccounts(key);
    SettingsManager *sm = SettingsManager::instance();
    const bool wasEmpty = sm->getAccounts().isEmpty();
    bool first = wasEmpty;
    for (const AccountInfo &acc : imported) {
        if (acc.username.isEmpty())
            continue;
        // 微软账户带着可用的访问令牌时才按正版账户导入，否则按离线账户
        if (acc.type.compare(QStringLiteral("microsoft"), Qt::CaseInsensitive) == 0
            && !acc.accessToken.isEmpty()) {
            sm->addMicrosoftAccount(acc.username, acc.accessToken, acc.refreshToken, acc.uuid,
                                    acc.skinUrl, first);
        } else {
            const QString type = acc.type.isEmpty() ? QStringLiteral("offline") : acc.type;
            sm->addAccount(acc.username, type, acc.serverUrl, first);
        }
        first = false;
    }
    return imported;
}

QString OnboardingWizard::launcherDisplayName(const QString &key) const
{
    if (key == QStringLiteral("pcl"))
        return QStringLiteral("PCL");
    if (key == QStringLiteral("hmcl"))
        return QStringLiteral("HMCL");
    if (key == QStringLiteral("multimc"))
        return QStringLiteral("MultiMC");
    if (key == QStringLiteral("baka"))
        return QStringLiteral("BakaXL");
    if (key == QStringLiteral("fcl"))
        return QStringLiteral("FCL");
    if (key == QStringLiteral("zl2"))
        return QStringLiteral("ZL2");
    if (key == QStringLiteral("pojav"))
        return QStringLiteral("PojavLauncher");
    if (key == QStringLiteral("other"))
        return tr("\u5176\u4ED6\u76EE\u5F55");
    return key;
}

QString OnboardingWizard::importedFolderName(const QString &key, const QString &dir) const
{
    // 实例文件夹显示名：启动器名 + 游戏目录所在目录名
    // （.minecraft 这类隐藏名往上取一级，如 D:\Minecraft\.minecraft → Minecraft）
    QDir d(dir);
    QString leaf = d.dirName();
    if (leaf.startsWith(QLatin1Char('.')) || leaf.isEmpty()) {
        QDir parent(d);
        if (parent.cdUp())
            leaf = parent.dirName();
    }
    if (leaf.isEmpty())
        leaf = launcherDisplayName(key);
    return tr("%1 \u5BFC\u5165 \u00B7 %2").arg(launcherDisplayName(key), leaf);
}

/* ============================================================
 * Step4 账户管理
 * ============================================================ */
void OnboardingWizard::refreshAccountList()
{
    if (!m_accountListWidget)
        return;
    QLayout *oldLay = m_accountListWidget->layout();
    if (oldLay) {
        while (QLayoutItem *item = oldLay->takeAt(0)) {
            if (QWidget *w = item->widget())
                w->deleteLater();
            delete item;
        }
        delete oldLay;
    }
    QVBoxLayout *listLay = new QVBoxLayout(m_accountListWidget);
    listLay->setContentsMargins(12, 12, 12, 12);
    listLay->setSpacing(8);

    const QList<AccountInfo> accounts = SettingsManager::instance()->getAccounts();
    if (accounts.isEmpty()) {
        QLabel *empty = new QLabel(tr("\u5C1A\u65E0\u8D26\u6237\uFF0C\u70B9\u51FB\u300C\u6DFB\u52A0\u8D26\u6237\u300D\u5F00\u59CB"), m_accountListWidget);
        empty->setObjectName(QStringLiteral("obwEmptyText"));
        empty->setAlignment(Qt::AlignCenter);
        listLay->addWidget(empty);
        return;
    }
    for (const AccountInfo &acc : accounts) {
        // 微软账户的类型存的可能是 "Microsoft"/"microsoft"，统一按不区分大小写判断，
        // 否则会被显示成离线账户
        const bool isMs = acc.type.compare(QStringLiteral("microsoft"), Qt::CaseInsensitive) == 0
                          || acc.type.contains(tr("\u5FAE\u8F6F"));
        addAccountRow(acc.username,
                      isMs ? tr("\u5FAE\u8F6F") : tr("\u79BB\u7EBF"),
                      isMs ? QStringLiteral("microsoft") : QStringLiteral("offline"),
                      isMs ? tr("Xbox \u6B63\u7248\u8D26\u6237 \u00B7 \u76AE\u80A4\u540C\u6B65")
                           : tr("\u79BB\u7EBF\u8D26\u6237 \u00B7 \u672C\u5730\u4F7F\u7528"),
                      acc.isDefault);
    }
}

void OnboardingWizard::addAccountRow(const QString &name, const QString &typeBadge,
                                     const QString &typeClass, const QString &meta,
                                     bool isDefault)
{
    if (!m_accountListWidget)
        return;
    // 背景/边框/圆角/悬停由 QSS Section 50 的 obwAccountItem 规则统一控制并实时跟随主题；
    // WA_StyledBackground 让普通 QWidget 也绘制样式表背景（行选择器必须匹配 QWidget）
    QWidget *row = new QWidget(m_accountListWidget);
    row->setObjectName(QStringLiteral("obwAccountItem"));
    row->setMinimumHeight(64);
    row->setMaximumHeight(64);
    row->setAttribute(Qt::WA_StyledBackground, true);

    QHBoxLayout *lay = new QHBoxLayout(row);
    lay->setContentsMargins(16, 12, 16, 12);
    lay->setSpacing(12);

    QLabel *avatar = new QLabel(name.isEmpty() ? QStringLiteral("?") : name.left(1).toUpper(), row);
    avatar->setObjectName(QStringLiteral("obwAccountAvatar"));
    avatar->setFixedSize(38, 38);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(
        typeClass == QStringLiteral("microsoft")
            ? QStringLiteral("background-color: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #60A5FA, stop:1 #2563EB); border-radius: 8px; color: #FFFFFF; font-weight: bold;")
            : QStringLiteral("background-color: qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #34D399, stop:1 #059669); border-radius: 8px; color: #FFFFFF; font-weight: bold;"));
    lay->addWidget(avatar);

    // info 容器（用 QWidget 避免跨级 layout 嵌套的 parent 歧义）
    QWidget *infoContainer = new QWidget(row);
    QVBoxLayout *infoLay = new QVBoxLayout(infoContainer);
    infoLay->setContentsMargins(0, 0, 0, 0);
    infoLay->setSpacing(2);

    // 名称行：用户名 + 徽章（同 HBox）
    QWidget *nameRow = new QWidget(infoContainer);
    QHBoxLayout *nameBox = new QHBoxLayout(nameRow);
    nameBox->setContentsMargins(0, 0, 0, 0);
    nameBox->setSpacing(8);
    QLabel *n = new QLabel(name, nameRow);
    n->setObjectName(QStringLiteral("obwAccountName"));
    nameBox->addWidget(n);
    QLabel *badge = new QLabel(typeBadge, nameRow);
    badge->setObjectName(isDefault ? QStringLiteral("obwBadgeDefault")
                                   : (typeClass == QStringLiteral("microsoft")
                                          ? QStringLiteral("obwBadgeMs")
                                          : QStringLiteral("obwBadgeOff")));
    nameBox->addWidget(badge);
    nameBox->addStretch();
    infoLay->addWidget(nameRow);

    QLabel *m = new QLabel(meta, infoContainer);
    m->setObjectName(QStringLiteral("obwAccountMeta"));
    infoLay->addWidget(m);

    lay->addWidget(infoContainer, 1);

    if (!isDefault) {
        QPushButton *setDefault = new QPushButton(tr("\u8BBE\u4E3A\u9ED8\u8BA4"), row);
        setDefault->setObjectName(QStringLiteral("obwBtnSecondary"));
        setDefault->setCursor(Qt::PointingHandCursor);
        connect(setDefault, &QPushButton::clicked, this, [this, name]() {
            SettingsManager::instance()->setDefaultAccount(name);
            refreshAccountList();
        });
        lay->addWidget(setDefault);
    }
    m_accountListWidget->layout()->addWidget(row);
}

void OnboardingWizard::onToggleAddAccount()
{
    if (!m_addAccountPanel)
        return;
    m_addAccountPanel->setVisible(!m_addAccountPanel->isVisible());
}

void OnboardingWizard::onSwitchAccountTab(int index)
{
    if (!m_formMicrosoft || !m_formOffline || !m_formLegacy)
        return;
    m_formMicrosoft->setVisible(index == 0);
    m_formOffline->setVisible(index == 1);
    m_formLegacy->setVisible(index == 2);
}

void OnboardingWizard::onAddOfflineAccount()
{
    if (!m_offlineNameInput)
        return;
    const QString name = m_offlineNameInput->text().trimmed();
    if (name.isEmpty()) {
        m_footerHint->setText(tr("\u8BF7\u8F93\u5165\u6E38\u620F\u6635\u79F0\u3002"));
        return;
    }
    SettingsManager *sm = SettingsManager::instance();
    if (!sm)
        return;
    // 类型与账户管理页保持一致（"离线"），否则后续启动会被当成未知类型账户；
    // 同时必须检查保存结果，磁盘写入失败时不能再提示添加成功。
    if (sm->accountExists(name)) {
        m_footerHint->setText(tr("\u8BE5\u7528\u6237\u540D\u5DF2\u5B58\u5728\u3002"));
        return;
    }
    const bool firstAccount = sm->getAccounts().isEmpty();
    if (!sm->addAccount(name, tr("\u79BB\u7EBF"), QString(), firstAccount)) {
        m_footerHint->setText(tr("\u79BB\u7EBF\u8D26\u6237\u4FDD\u5B58\u5931\u8D25\uFF1A\u8BF7\u68C0\u67E5\u542F\u52A8\u5668\u6240\u5728\u6587\u4EF6\u5939\u7684\u5199\u5165\u6743\u9650\u3002"));
        return;
    }
    m_offlineNameInput->clear();
    m_addAccountPanel->setVisible(false);
    refreshAccountList();
    m_footerHint->setText(tr("\u5DF2\u6DFB\u52A0\u79BB\u7EBF\u8D26\u6237\u300C%1\u300D").arg(name));
}

/* ============================================================
 * Step5 Java
 * ============================================================ */
void OnboardingWizard::refreshJavaList()
{
    if (!m_javaListWidget)
        return;
    QLayout *oldLay = m_javaListWidget->layout();
    if (oldLay) {
        while (QLayoutItem *item = oldLay->takeAt(0)) {
            if (QWidget *w = item->widget())
                w->deleteLater();
            delete item;
        }
        delete oldLay;
    }
    QVBoxLayout *listLay = new QVBoxLayout(m_javaListWidget);
    listLay->setContentsMargins(10, 10, 10, 10);
    listLay->setSpacing(8);
    // m_javaListWidget 是被 QScrollArea 包裹的，scroll 内容按 listWidget 实际高度展开

    const QList<QPair<QString, QString>> javas = SettingsManager::instance()->getJavaInstallations();
    if (javas.isEmpty()) {
        QLabel *empty = new QLabel(
            RuntimeDependencyManager::isSupportedPlatform()
                ? tr("尚未发现 Java，可到「设置 → 关于 → 运行依赖」一键安装运行环境。")
                : tr("尚未发现 Java，点击「扫描本机 Java」或下方下载。"), m_javaListWidget);
        empty->setObjectName(QStringLiteral("obwEmptyText"));
        empty->setAlignment(Qt::AlignCenter);
        listLay->addWidget(empty);
        return;
    }
    for (const auto &java : javas) {
        QWidget *row = new QWidget(m_javaListWidget);
        row->setObjectName(QStringLiteral("obwJavaItem"));
        row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        row->setFixedHeight(64);
        // 背景/边框/圆角由 QSS Section 50 的 obwJavaItem 规则统一控制（实时跟随主题）
        row->setAttribute(Qt::WA_StyledBackground, true);
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(16, 12, 16, 12);
        lay->setSpacing(12);

        QLabel *icon = new QLabel(QStringLiteral("\u2615"), row);
        icon->setObjectName(QStringLiteral("obwJavaIcon"));
        icon->setFixedSize(38, 38);
        icon->setAlignment(Qt::AlignCenter);
        lay->addWidget(icon);

        QVBoxLayout *info = new QVBoxLayout();
        info->setSpacing(2);
        QLabel *ver = new QLabel(java.second, row);
        ver->setObjectName(QStringLiteral("obwJavaVer"));
        info->addWidget(ver);
        QLabel *path = new QLabel(java.first, row);
        path->setObjectName(QStringLiteral("obwJavaPath"));
        path->setWordWrap(false);
        path->setMinimumWidth(0);
        path->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        path->setToolTip(java.first);
        path->setTextInteractionFlags(Qt::TextSelectableByMouse);
        path->setProperty("fullPath", java.first);
        path->installEventFilter(new ObwJavaPathElideFilter(path));
        info->addWidget(path);
        lay->addLayout(info, 1);

        QPushButton *locate = new QPushButton(tr("\u5B9A\u4F4D"), row);
        locate->setObjectName(QStringLiteral("obwBtnSecondary"));
        locate->setCursor(Qt::PointingHandCursor);
        connect(locate, &QPushButton::clicked, this, [java]() {
            QProcess::startDetached(QStringLiteral("explorer.exe"),
                                    QStringList()
                                        << QStringLiteral("/select,")
                                        << QDir::toNativeSeparators(java.first));
        });
        lay->addWidget(locate);
        listLay->addWidget(row);
    }
}

QList<QPair<QString, QString>> OnboardingWizard::lightJavaDetect() const
{
    // 与设置页「Java检测」共用同一套开源启动器通行检测
    // （环境变量 → 注册表 → 厂商目录 → 启动器运行时），避免两套逻辑结果不一致
    JavaScanWorker worker;
    return worker.runQuickScan();
}

void OnboardingWizard::onScanJava()
{
    if (m_scanningJava)
        return;
    m_scanningJava = true;
    m_scanJavaBtn->setEnabled(false);
    m_scanJavaBtn->setText(tr("\u626B\u63CF\u4E2D\u2026"));
    m_scanJavaText->setText(tr("\u6B63\u5728\u626B\u63CF\u5E38\u89C1\u5B89\u88C5\u8DEF\u5F84\u2026"));

    QTimer::singleShot(600, this, [this]() {
        const auto found = lightJavaDetect();
        QList<QPair<QString, QString>> merged =
            SettingsManager::instance()->getJavaInstallations();
        QSet<QString> seen;
        for (const auto &e : merged)
            seen.insert(e.first);
        int added = 0;
        for (const auto &j : found) {
            if (!seen.contains(j.first)) {
                merged.append(j);
                seen.insert(j.first);
                ++added;
            }
        }
        SettingsManager::instance()->setJavaInstallations(merged);
        refreshJavaList();
        m_scanningJava = false;
        m_scanJavaBtn->setEnabled(true);
        m_scanJavaBtn->setText(tr("\u626B\u63CF\u672C\u673A Java"));
        m_scanJavaText->setText(tr("\u626B\u63CF\u5B8C\u6210 \u00B7 \u5171 %1 \u4E2A\u8FD0\u884C\u65F6").arg(merged.size()));
        m_footerHint->setText(added > 0
                                  ? tr("\u65B0\u53D1\u73B0 %1 \u4E2A Java\uFF0C\u5DF2\u52A0\u5165\u5217\u8868\u3002").arg(added)
                                  : tr("\u672A\u53D1\u73B0\u65B0\u7684 Java\uFF0C\u53EF\u4E0B\u65B9\u4E0B\u8F7D\u3002"));
    });
}

/* ============================================================
 * Step5 Java 下载（向导内直接下载并安装）
 * ============================================================ */
void OnboardingWizard::startJavaDownload(int majorVersion, const QString &mirrorId)
{
#ifdef Q_OS_ANDROID
    // 安卓：Adoptium 等厂商没有 android 平台的安装包，桌面下载链路必然失败
    // （fetch 到空列表、兜底还会下到 bionic 跑不了的桌面 Linux JDK）。
    // 改走运行依赖通道：按设备芯片架构自动下载适配的 Java 运行环境
    Q_UNUSED(mirrorId);
    RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
    if (deps->isChecking() || deps->isInstalling()) {
        m_javaDlStatusLabel->setText(tr("已有运行环境安装任务在进行中，请稍候。"));
        return;
    }
    if (!m_runtimeDepsWired) {
        // 进度与完成只接一次，避免重复下载时信号叠加
        connect(deps, &RuntimeDependencyManager::installProgress, this,
                [this](const QString &, int percent, const QString &stage) {
            m_javaDlStatusLabel->setText(stage +
                (percent > 0 ? QStringLiteral(" (%1%)").arg(percent) : QString()));
        });
        connect(deps, &RuntimeDependencyManager::allInstallsFinished, this,
                [this](bool allSucceeded) {
            setJavaDownloadBusy(false);
            m_javaDlMajor = 0;
            if (allSucceeded) {
                m_javaDlStatusLabel->setText(tr("Java 运行环境安装完成，已加入上方列表。"));
                m_footerHint->setText(tr("Java 已就绪，可继续下一步。"));
            } else {
                m_javaDlStatusLabel->setText(tr("Java 运行环境安装失败，可稍后在设置里重试。"));
            }
            refreshJavaList();
        });
        m_runtimeDepsWired = true;
    }
    m_javaDlMajor = majorVersion;
    setJavaDownloadBusy(true);
    m_javaDlStatusLabel->setText(tr("正在获取适配安卓的 Java 运行环境…"));
    m_footerHint->setText(tr("正在下载 Java 运行环境，完成后会自动安装。"));
    auto *checkConnection = new QMetaObject::Connection;
    *checkConnection = connect(deps, &RuntimeDependencyManager::checkFinished, deps,
                               [this, deps, checkConnection](bool ok, const QString &message) {
        disconnect(*checkConnection);
        delete checkConnection;
        if (!ok) {
            setJavaDownloadBusy(false);
            m_javaDlStatusLabel->setText(tr("获取运行环境清单失败：%1").arg(message));
            return;
        }
        if (deps->pendingCount() <= 0) {
            setJavaDownloadBusy(false);
            m_javaDlMajor = 0;
            m_javaDlStatusLabel->setText(tr("运行环境已是最新，无需安装。"));
            return;
        }
        deps->installAll();
    });
    deps->checkForUpdates(this, true);
    return;
#endif
    JavaDownloader *downloader = JavaDownloader::instance();
    if (!downloader || !m_javaDlStatusLabel)
        return;

    const JavaDownloadStatus status = downloader->status();
    if (status == JavaDownloadStatus::FetchingBinaries ||
        status == JavaDownloadStatus::Downloading ||
        status == JavaDownloadStatus::Extracting) {
        m_javaDlStatusLabel->setText(
            tr("\u6B63\u5728\u5B89\u88C5 Java %1\uFF0C\u8BF7\u7B49\u5F85\u5F53\u524D\u4E0B\u8F7D\u5B8C\u6210\u3002")
                .arg(m_javaDlMajor > 0 ? QString::number(m_javaDlMajor) : QString()));
        return;
    }

    m_javaDlMajor = majorVersion;
    setJavaDownloadBusy(true);
    m_javaDlStatusLabel->setText(tr("\u6B63\u5728\u83B7\u53D6 Java %1 \u4E0B\u8F7D\u5730\u5740\u2026")
                                     .arg(majorVersion));
    m_footerHint->setText(tr("\u6B63\u5728\u4E0B\u8F7D Java %1\uFF0C\u5B8C\u6210\u540E\u4F1A\u81EA\u52A8\u5B89\u88C5\u3002")
                              .arg(majorVersion));

    downloader->fetchAvailableBinaries(
        QStringLiteral("adoptium"),
        mirrorId.isEmpty() ? javaDownloadMirrorId() : mirrorId,
        majorVersion);
}

void OnboardingWizard::setJavaDownloadBusy(bool busy)
{
    for (QPushButton *btn : m_javaDlButtons) {
        if (btn)
            btn->setEnabled(!busy);
    }
}

void OnboardingWizard::onJavaVersionListFetched(const QVector<JavaBinaryInfo> &binaries)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return; // 不是引导页发起的请求

    // 优先取 JRE（体积更小，启动游戏够用），否则取第一个可用包
    JavaBinaryInfo chosen;
    bool found = false;
    bool chosenIsJre = false;
    for (const JavaBinaryInfo &bin : binaries) {
        if (bin.downloadUrl.isEmpty())
            continue;
        const bool isJre = (bin.packageType.compare(QStringLiteral("jre"), Qt::CaseInsensitive) == 0);
        if (!found || (isJre && !chosenIsJre)) {
            chosen = bin;
            chosenIsJre = isJre;
            found = true;
        }
        if (isJre)
            break;
    }

    if (!found) {
        m_javaDlStatusLabel->setText(
            tr("\u672A\u627E\u5230\u9002\u5408\u5F53\u524D\u7CFB\u7EDF\u7684 Java %1\uFF0C\u8BF7\u7A0D\u540E\u91CD\u8BD5\u6216\u5230\u300C\u8BBE\u7F6E > Java \u4E0B\u8F7D\u300D\u624B\u52A8\u9009\u62E9\u3002")
                .arg(m_javaDlMajor));
        setJavaDownloadBusy(false);
        m_javaDlMajor = 0;
        return;
    }

    QString installDir;
    if (SettingsManager::instance())
        installDir = SettingsManager::instance()->getDefaultInstancePath();
    if (installDir.isEmpty())
        installDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (installDir.isEmpty())
        installDir = QDir::homePath();
    installDir += QStringLiteral("/java");
    QDir().mkpath(installDir);

    m_javaDlStatusLabel->setText(
        tr("\u6B63\u5728\u4E0B\u8F7D %1\uFF08%2\uFF09\u2026")
            .arg(chosen.versionName, chosen.distributionName));
    JavaDownloader::instance()->downloadAndExtract(chosen, installDir);
}

void OnboardingWizard::onJavaFetchError(const QString &error)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return;

    // 镜像源拿不到文件时回落官方源再试一次
    if (!m_javaDlRetried) {
        m_javaDlRetried = true;
        m_javaDlStatusLabel->setText(tr("\u955C\u50CF\u6E90\u4E0D\u53EF\u7528\uFF0C\u6B63\u5728\u6539\u7528\u5B98\u65B9\u6E90\u91CD\u8BD5\u2026"));
        startJavaDownload(m_javaDlMajor, QStringLiteral("official"));
        return;
    }

    m_javaDlStatusLabel->setText(tr("\u4E0B\u8F7D Java %1 \u5931\u8D25\uFF1A%2").arg(m_javaDlMajor).arg(error));
    m_footerHint->setText(
        tr("Java \u4E0B\u8F7D\u5931\u8D25\uFF0C\u53EF\u5728\u300C\u8BBE\u7F6E > Java \u4E0B\u8F7D\u300D\u91CD\u8BD5\u3002"));
    setJavaDownloadBusy(false);
    m_javaDlMajor = 0;
}

void OnboardingWizard::onJavaDownloadProgress(const QString &fileName, int percent)
{
    Q_UNUSED(fileName);
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return;
    m_javaDlStatusLabel->setText(
        tr("\u6B63\u5728\u4E0B\u8F7D Java %1\u2026 %2%").arg(m_javaDlMajor).arg(percent));
}

void OnboardingWizard::onJavaDownloadBytesProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel || bytesTotal <= 0)
        return;
    m_javaDlStatusLabel->setText(
        tr("\u6B63\u5728\u4E0B\u8F7D Java %1\u2026 %2 / %3 MB")
            .arg(m_javaDlMajor)
            .arg(bytesReceived / (1024.0 * 1024.0), 0, 'f', 1)
            .arg(bytesTotal / (1024.0 * 1024.0), 0, 'f', 1));
}

void OnboardingWizard::onJavaDownloadFailed(const QString &error)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return;

    // 镜像下载中断时同样回落官方源一次
    if (!m_javaDlRetried) {
        m_javaDlRetried = true;
        m_javaDlStatusLabel->setText(tr("\u4E0B\u8F7D\u4E2D\u65AD\uFF0C\u6B63\u5728\u6539\u7528\u5B98\u65B9\u6E90\u91CD\u8BD5\u2026"));
        startJavaDownload(m_javaDlMajor, QStringLiteral("official"));
        return;
    }

    m_javaDlStatusLabel->setText(tr("\u4E0B\u8F7D Java %1 \u5931\u8D25\uFF1A%2").arg(m_javaDlMajor).arg(error));
    m_footerHint->setText(
        tr("Java \u4E0B\u8F7D\u5931\u8D25\uFF0C\u53EF\u5728\u300C\u8BBE\u7F6E > Java \u4E0B\u8F7D\u300D\u91CD\u8BD5\u3002"));
    setJavaDownloadBusy(false);
    m_javaDlMajor = 0;
}

void OnboardingWizard::onJavaExtractCompleted(const QString &javaPath)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return;

    registerDownloadedJava(javaPath);
    m_javaDlStatusLabel->setText(
        tr("Java %1 \u5DF2\u5B89\u88C5\u5B8C\u6210\uFF1A%2").arg(m_javaDlMajor).arg(javaPath));
    m_footerHint->setText(tr("Java \u5B89\u88C5\u5B8C\u6210\uFF0C\u53EF\u4EE5\u7EE7\u7EED\u4E0B\u4E00\u6B65\u3002"));
    setJavaDownloadBusy(false);
    m_javaDlMajor = 0;
}

void OnboardingWizard::onJavaExtractFailed(const QString &error)
{
    if (m_javaDlMajor <= 0 || !m_javaDlStatusLabel)
        return;

    m_javaDlStatusLabel->setText(tr("\u5B89\u88C5 Java %1 \u5931\u8D25\uFF1A%2").arg(m_javaDlMajor).arg(error));
    m_footerHint->setText(
        tr("Java \u5B89\u88C5\u5931\u8D25\uFF0C\u53EF\u5728\u300C\u8BBE\u7F6E > Java \u4E0B\u8F7D\u300D\u91CD\u8BD5\u3002"));
    setJavaDownloadBusy(false);
    m_javaDlMajor = 0;
}

void OnboardingWizard::registerDownloadedJava(const QString &javaPath)
{
    SettingsManager *sm = SettingsManager::instance();
    if (!sm)
        return;

    const QString javaExe = findJavaExecutableIn(javaPath);
    if (javaExe.isEmpty()) {
        qWarning() << "[OnboardingWizard] 未在下载目录中找到 java 可执行文件:" << javaPath;
        return;
    }

    // 能识别出版本号就带上版本，识别失败也把路径登记进去，避免用户白下载一场
    QString versionLabel;
    GameLauncher::JavaInfo info;
    if (GameLauncher::instance() && GameLauncher::instance()->validateJavaPath(javaExe, info))
        versionLabel = info.version;
    if (versionLabel.isEmpty())
        versionLabel = QFileInfo(javaExe).absoluteDir().dirName();

    QList<QPair<QString, QString>> installations = sm->getJavaInstallations();
    for (const auto &inst : installations) {
        if (inst.first.compare(javaExe, Qt::CaseInsensitive) == 0) {
            refreshJavaList();
            return; // 已在列表中
        }
    }
    installations.append(qMakePair(javaExe, versionLabel));
    sm->setJavaInstallations(installations);
    refreshJavaList();
}

/* ============================================================
 * Step6 实例文件夹
 * ============================================================ */
void OnboardingWizard::refreshFolderList()
{
    if (!m_folderListWidget)
        return;
    QLayout *oldLay = m_folderListWidget->layout();
    if (oldLay) {
        while (QLayoutItem *item = oldLay->takeAt(0)) {
            if (QWidget *w = item->widget())
                w->deleteLater();
            delete item;
        }
        delete oldLay;
    }
    QVBoxLayout *listLay = new QVBoxLayout(m_folderListWidget);
    listLay->setContentsMargins(12, 12, 12, 12);
    listLay->setSpacing(8);

    const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
    if (folders.isEmpty()) {
        QLabel *empty = new QLabel(
            tr("\u5C1A\u65E0\u5B9E\u4F8B\u6587\u4EF6\u5939\uFF0C\u70B9\u51FB\u300C\u6DFB\u52A0\u6587\u4EF6\u5939\u300D\u521B\u5EFA\u3002"), m_folderListWidget);
        empty->setObjectName(QStringLiteral("obwEmptyText"));
        empty->setAlignment(Qt::AlignCenter);
        listLay->addWidget(empty);
        return;
    }
    for (const InstanceFolderInfo &f : folders) {
        QWidget *row = new QWidget(m_folderListWidget);
        row->setObjectName(QStringLiteral("obwFolderItem"));
        row->setMinimumHeight(64);
        row->setMaximumHeight(64);
        // 背景/边框/圆角由 QSS Section 50 的 obwFolderItem 规则统一控制（实时跟随主题）
        row->setAttribute(Qt::WA_StyledBackground, true);
        if (f.isDefault)
            row->setProperty("state", QStringLiteral("default"));
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(16, 14, 16, 14);
        lay->setSpacing(12);

        QLabel *icon = new QLabel(QStringLiteral("\u25A0"), row);
        icon->setObjectName(QStringLiteral("obwFolderIcon"));
        icon->setFixedSize(40, 40);
        icon->setAlignment(Qt::AlignCenter);
        lay->addWidget(icon);

        QVBoxLayout *info = new QVBoxLayout();
        info->setSpacing(2);
        QHBoxLayout *nameLay = new QHBoxLayout();
        nameLay->setSpacing(8);
        QLabel *n = new QLabel(f.name, row);
        n->setObjectName(QStringLiteral("obwFolderName"));
        nameLay->addWidget(n);
        if (f.isDefault) {
            QLabel *badge = new QLabel(tr("\u9ED8\u8BA4"), row);
            badge->setObjectName(QStringLiteral("obwBadgeDefault"));
            nameLay->addWidget(badge);
        }
        nameLay->addStretch();
        info->addLayout(nameLay);
        QLabel *path = new QLabel(f.path, row);
        path->setObjectName(QStringLiteral("obwFolderPath"));
        info->addWidget(path);
        lay->addLayout(info, 1);

        if (!f.isDefault) {
            QPushButton *setDefault = new QPushButton(tr("\u8BBE\u4E3A\u9ED8\u8BA4"), row);
            setDefault->setObjectName(QStringLiteral("obwBtnSecondary"));
            setDefault->setCursor(Qt::PointingHandCursor);
            connect(setDefault, &QPushButton::clicked, this, [this, path = f.path]() {
                SettingsManager::instance()->setDefaultInstanceFolder(path);
                refreshFolderList();
            });
            lay->addWidget(setDefault);
        }
        listLay->addWidget(row);
    }
}

void OnboardingWizard::onToggleAddFolder()
{
    if (!m_addFolderPanel)
        return;
    m_addFolderPanel->setVisible(!m_addFolderPanel->isVisible());
}

void OnboardingWizard::onAddFolder()
{
    if (!m_newFolderName || !m_newFolderPath)
        return;
    const QString name = m_newFolderName->text().trimmed();
    const QString path = m_newFolderPath->text().trimmed();
    if (name.isEmpty() || path.isEmpty()) {
        m_footerHint->setText(tr("\u8BF7\u586B\u5199\u6587\u4EF6\u5939\u540D\u79F0\u4E0E\u8DEF\u5F84\u3002"));
        return;
    }
    SettingsManager::instance()->addInstanceFolder(name, path, false);
    m_newFolderName->clear();
    m_addFolderPanel->setVisible(false);
    refreshFolderList();
    m_footerHint->setText(tr("\u5DF2\u6DFB\u52A0\u5B9E\u4F8B\u6587\u4EF6\u5939\u300C%1\u300D").arg(name));
}

/* ============================================================
 * Step7 样式
 * ============================================================ */
void OnboardingWizard::onPickTheme(bool dark)
{
    ThemeManager *tm = ThemeManager::instance();
    tm->loadTheme(dark ? ThemeManager::DarkTheme : ThemeManager::LightTheme);
    m_footerHint->setText(dark ? tr("\u5DF2\u5207\u6362\u4E3A\u6DF1\u8272\u4E3B\u9898")
                                : tr("\u5DF2\u5207\u6362\u4E3A\u6D45\u8272\u4E3B\u9898"));
}

void OnboardingWizard::onPickBg(int index)
{
    BackgroundManager *bg = BackgroundManager::instance();
    switch (index) {
    case 0: // 经典：默认渐变背景
        bg->setMode(BackgroundManager::Classic);
        break;
    case 1: // 纯色：保持当前选择的纯色（未选时用主题色）
        if (bg->currentMode() != BackgroundManager::SolidColor) {
            QString cur = bg->solidColor();
            if (cur.isEmpty())
                cur = ThemeManager::instance()->currentThemeColor();
            bg->setSolidColor(cur);
        }
        bg->setMode(BackgroundManager::SolidColor);
        break;
    case 2: // 图片：保持当前图片路径
        bg->setMode(BackgroundManager::Image);
        if (m_bgSubStack)
            updateImagePreview(bg->imagePath());
        break;
    case 3: // 流光：动态流光背景
        bg->setMode(BackgroundManager::FlowLight);
        break;
    case 4: // 旋转：旋转全景背景
        bg->setMode(BackgroundManager::Rotating);
        if (m_bgSubStack)
            updateImagePreview(bg->imagePath());
        break;
    default:
        break;
    }
    bg->saveToSettings();
    const QStringList names = { tr("\u7ECF\u5178"), tr("\u7EAF\u8272"), tr("\u56FE\u7247"), tr("\u6D41\u5149"), tr("\u65CB\u8F6C") };
    m_footerHint->setText(tr("\u80CC\u666F\u5DF2\u5207\u6362\u4E3A\u300C%1\u300D").arg(names.at(index)));
}

void OnboardingWizard::onPickSolidColor(const QString &hex)
{
    BackgroundManager *bg = BackgroundManager::instance();
    bg->setMode(BackgroundManager::SolidColor);
    bg->setSolidColor(hex);
    bg->saveToSettings();
    m_footerHint->setText(tr("\u7EAF\u8272\u80CC\u666F\u5DF2\u5E94\u7528\uFF1A%1").arg(hex));
}

void OnboardingWizard::onBrowseImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("\u9009\u62E9\u80CC\u666F\u56FE\u7247"), QDir::homePath(),
        tr("\u56FE\u7247\u6587\u4EF6 (*.png *.jpg *.jpeg *.bmp *.webp)"));
    if (path.isEmpty())
        return;
    BackgroundManager *bg = BackgroundManager::instance();
    bg->setMode(BackgroundManager::Image);
    bg->setImagePath(path);
    bg->saveToSettings();
    updateImagePreview(path);
    m_footerHint->setText(tr("\u80CC\u666F\u56FE\u7247\u5DF2\u5E94\u7528\u3002"));
}

void OnboardingWizard::updateImagePreview(const QString &path)
{
    if (!m_imagePreview || !m_imagePathLabel)
        return;
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        m_imagePreview->setText(tr("\u672A\u9009\u62E9\u56FE\u7247"));
        m_imagePathLabel->setText(tr("\u9009\u62E9\u4E00\u5F20\u56FE\u7247\u4F5C\u4E3A\u542F\u52A8\u5668\u80CC\u666F"));
        return;
    }
    QPixmap pm(path);
    if (!pm.isNull())
        m_imagePreview->setPixmap(pm.scaled(m_imagePreview->size(),
                                            Qt::KeepAspectRatioByExpanding,
                                            Qt::SmoothTransformation));
    else
        m_imagePreview->setText(tr("\u56FE\u7247\u65E0\u6548"));
    m_imagePathLabel->setText(path);
}

/* ============================================================
 * 强调色：把色板选中项同步到当前主题色
 * ============================================================ */
void OnboardingWizard::syncAccentSelection()
{
    if (!m_accentGroup)
        return;

    const QList<ThemeManager::PresetColor> presets = ThemeManager::instance()->presetColors();
    const QString curColor = ThemeManager::instance()->currentThemeColor();

    int curIdx = -1;
    for (int i = 0; i < presets.size(); ++i) {
        if (presets.at(i).color.compare(curColor, Qt::CaseInsensitive) == 0) {
            curIdx = i;
            break;
        }
    }
    // 自定义色不在预设里：一个都不点亮，只在下方写实际色值。
    // 独占组里已选中的按钮不允许被程序直接取消选中，先临时关掉独占再清零。
    m_accentGroup->setExclusive(false);
    for (int i = 0; i < presets.size(); ++i) {
        if (QPushButton *swatch = qobject_cast<QPushButton *>(m_accentGroup->button(i)))
            swatch->setChecked(false);
    }
    if (curIdx >= 0) {
        if (QPushButton *swatch = qobject_cast<QPushButton *>(m_accentGroup->button(curIdx)))
            swatch->setChecked(true);
    }
    m_accentGroup->setExclusive(true);

    if (m_accentNameLabel) {
        m_accentNameLabel->setText(
            curIdx >= 0 ? presets.at(curIdx).name + QStringLiteral(" \u00B7 ")
                              + presets.at(curIdx).color
                        : tr("\u81EA\u5B9A\u4E49") + QStringLiteral(" \u00B7 ") + curColor);
    }
}

void OnboardingWizard::onPickAccent(const QString &colorName)
{
    ThemeManager::instance()->setThemeColor(colorName);
    if (m_accentNameLabel) {
        // 名称取自同一份预设色板；自定义色（不在预设里）只标「自定义 · #色值」
        QString presetName = tr("\u81EA\u5B9A\u4E49");
        const QList<ThemeManager::PresetColor> presets = ThemeManager::instance()->presetColors();
        for (const ThemeManager::PresetColor &preset : presets) {
            if (preset.color.compare(colorName, Qt::CaseInsensitive) == 0) {
                presetName = preset.name;
                break;
            }
        }
        m_accentNameLabel->setText(presetName + QStringLiteral(" \u00B7 ") + colorName);
    }
    m_footerHint->setText(tr("\u5F3A\u8C03\u8272\u5DF2\u5207\u6362\uFF0C\u5B9E\u65F6\u751F\u6548\u3002"));
}
