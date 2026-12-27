#ifndef TOPBAR_H
#define TOPBAR_H

#include <QHBoxLayout>
#include <QLabel>
#include <QPoint>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QGraphicsOpacityEffect>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QPointer>

class UiDropIndicator;

#include "utils/GameEdition.h"

class TopBar : public QWidget
{
    Q_OBJECT

public:
    explicit TopBar(QWidget *parent = nullptr);
    ~TopBar();

    void setStatusText(const QString &text);
    void setInstanceName(const QString &name);
    /** 基岩版模式：设置当前激活的基岩版实例名（空则显示"基岩版"） */
    void setBedrockInstanceName(const QString &name);
    /** 根据当前版本更新游戏管理卡片（基岩版隐藏实例设置，显示实例选择 + 实例名） */
    void updateGameCardForEdition();
    void setMainTitle();
    void setSettingsTitle();
    void setResourcesTitle();
    void setInstanceSelectTitle();
    void setAccountManageTitle();
    void setAddAccountTitle();
    void setLaunchDetailsTitle();
    void setTaskListTitle();
    void setTitle(const QString &title);

    void setAccountName(const QString &name);
    void setAccountAvatar(const QPixmap &pixmap);
    /** 账户卡片头像占位：没有头像图时用品牌色底色 + 名称首字母（方块盒子账户常用） */
    void setAccountAvatarPlaceholder(const QString &name);
    /** 清空账户卡片头像（无头像的未登录状态） */
    void clearAccountAvatar();
    /** 账户卡片的悬停提示：区分游戏账户 / 方块盒子账户 */
    void setAccountToolTip(const QString &text);
    void setAccountCardVisible(bool visible);
    void setWindowControlCardVisible(bool visible);
    /** 显示/隐藏顶栏「系统消息 / 聊天」快捷卡片（随论坛实验功能开关） */
    void setForumCardVisible(bool visible);
    void setInstanceSettingsSelected(bool selected);
    void setInstanceSelectSelected(bool selected);
    void setAccountSelected(bool selected);

    /** 当前游戏版本（Java版 / 基岩版 / Rust版） */
    GameEdition edition() const { return m_edition; }
    /** 兼容旧接口：Java 版返回 true，基岩版 / Rust 版返回 false */
    bool isJavaEdition() const { return m_edition == GameEdition::Java; }
    /** 切换顶栏显示的版本（主窗口在版本选择弹窗里选完后调用） */
    void setEdition(GameEdition edition, bool animate = true);
    /** 顶栏游戏卡上显示的 Rust 版实例名（空则显示「Rust 版」） */
    void setRustInstanceName(const QString &name);
    /** 兼容旧接口：true=Java版，false=基岩版 */
    void setJavaEdition(bool java);
    /** 打开版本选择弹窗（等同点击顶栏版本卡片） */
    void toggleEdition();
    /** 显示/隐藏顶栏版本切换入口 */
    void setEditionSwitchVisible(bool visible);
    /** 显示/隐藏顶栏实例卡（Rust 版预览下没有可管理的实例） */
    void setGameCardVisible(bool visible);
    /** 单独控制返回键（Rust 版预览页里返回没有去处，直接藏起来） */
    void setBackButtonVisible(bool visible);
    /** 触发一次返回：安卓返回手势借着它走到当前页面的返回逻辑（等同点顶栏返回键） */
    void triggerBack();
    /** 当前页面有没有给返回键接上处理逻辑（没接时安卓返回手势改为回首页兜底） */
    bool hasBackHandler() const;

    const QString &instanceName() const { return m_instanceName; }
    QString accountName() const;

signals:
    void backClicked();
    void scrollToTopClicked();
    void refreshClicked();
    void instanceSelectClicked();
    void instanceSettingsClicked();
    void instanceAssistantClicked();
    void launchGameClicked();
    void accountManageClicked();
    void searchClicked();
    /** 手机端「扫描」：打开扫码登录电脑端的整页扫码界面（桌面端没有这枚按钮） */
    void scanQrClicked();

    /** 顶栏「系统消息」：打开论坛通知 */
    void forumNotificationsClicked();
    /** 顶栏「聊天」：打开论坛好友与私信 */
    void forumChatClicked();

    /** 点击顶栏版本卡片：主窗口据此弹出居中的版本选择窗口 */
    void editionSwitchRequested();

    void minimizeWindowRequested();
    void maximizeWindowRequested();
    void closeWindowRequested();

private:
    void initUI();
    void initWindowControls();
    void applyPlatformStyle();
    QWidget* createFuncCard();
    QWidget* createAccountCard();
    QWidget* createGameCard();
    QWidget* createWindowControlCard();
    QWidget* createEditionCard();
    /** 账户卡片右侧的快捷区（系统消息 / 聊天），嵌在账户卡片里 */
    QWidget* createForumQuickSection();
    void updateEditionCard();
    /** 按当前版本同步图标/文字/光晕/圆点（无动画终态） */
    void applyEditionVisual(GameEdition edition);
    void animateEditionSwitch(GameEdition from, GameEdition to);
    void stopEditionAnimation();
    void updateTitleElision();
    void updateInstanceNameElision();
    void rotateTitleText();
    /** 按「界面编辑」里保存的顺序重排左侧功能按钮（编辑按钮固定在最后） */
    void applyButtonOrder();
    /** 应用功能按钮的隐藏状态（编辑态显示被隐藏项，普通态真正隐藏） */
    void applyFunctionButtonVisibility();
    /** 编辑模式下点顶栏按钮：选中它，而不是执行原来的动作 */
    void handleFuncButtonClicked(const QString &id);
    void updateFuncButtonHighlight();
    void updateEditButtonState();
    QString funcButtonId(QPushButton *button) const;
    /** 编辑模式下功能按钮条的拖拽落点 */
    bool handleFuncCardDrop(QEvent *event);
    /** 编辑模式下锁住顶栏其余入口，只留功能按钮与窗口控制键 */
    void applyEditLock(bool enabled);
    void setSearchHintForTitle(const QString &title);
    void animateTitleSwitch();
    void stopTitleAnimation();

    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    QVBoxLayout *m_mainLayout;
    QHBoxLayout *m_topLayout;

    // Leftmost section - app logo
    QLabel *m_logoLabel;

    // Left section - function buttons card
    QWidget *m_funcCard;
    QHBoxLayout *m_funcCardLayout = nullptr;
    QPushButton *m_backButton;
    QPushButton *m_scrollToTopBtn;
    QPushButton *m_refreshBtn;
    /** 返回键在正常使用时的请求可见性（由页面切换控制，隐藏状态另算） */
    bool m_backButtonRequestedVisible = false;
    /** 界面编辑模式开关：固定在功能按钮行最右侧 */
    QPushButton *m_editBtn = nullptr;
    /** 扫码按钮：只有手机端（且构建带相机能力）才创建，桌面端恒为 nullptr */
    QPushButton *m_scanBtn = nullptr;

    // Left section - edition switcher card (Java版 / 基岩版 / Rust版)
    QWidget *m_editionCard = nullptr;
    /** 三种版本的光晕层（翠绿 / 青 / 锈橙），切换时交叉淡入淡出 */
    QLabel *m_editionGlows[3] = {nullptr, nullptr, nullptr};
    QPointer<QGraphicsOpacityEffect> m_editionGlowOpacities[3];
    /** 三种版本的图标（草方块 / 石块 / Horizon 官方图标）叠放 */
    QLabel *m_editionIcons[3] = {nullptr, nullptr, nullptr};
    QPointer<QGraphicsOpacityEffect> m_editionIconOpacities[3];
    /** 三种版本的文字纵向排列，切换时整体上下翻动 */
    QLabel *m_editionTexts[3] = {nullptr, nullptr, nullptr};
    QWidget *m_editionTextWrap = nullptr;
    QLabel *m_editionDot = nullptr;          // 状态圆点
    GameEdition m_edition = GameEdition::Java;
    bool m_editionAnimating = false;
    QPointer<QParallelAnimationGroup> m_editionAnimGroup;
    QPointer<QGraphicsOpacityEffect> m_dotOpacity;

    // Middle section - page title with search icon inside
    QWidget *m_titleContainer;
    QLabel *m_searchIcon;
    QLabel *m_titleLabel;
    QString m_titleText;
    QTimer *m_titleRotateTimer;
    QString m_searchHint;
    bool m_showingHint = false;
    QGraphicsOpacityEffect *m_titleOpacityEffect;
    bool m_titleAnimating = false;
    QPointer<QSequentialAnimationGroup> m_titleAnimGroup;

    // Right section - account card
    QWidget *m_accountCard;
    QPushButton *m_accountAvatar;
    QPushButton *m_accountNameLabel;
    /** 账户完整名称（界面上可能被省略号截断） */
    QString m_accountFullName;

    // Right section - game management card
    QWidget *m_gameCard;
    QLabel *m_instanceNameLabel;
    QString m_instanceName;
    QString m_bedrockInstanceName;
    QString m_rustInstanceName;
    QPushButton *m_instanceSelectBtn;
    QPushButton *m_instanceSettingsBtn;
    QPushButton *m_instanceAssistantBtn;
    QPushButton *m_launchGameBtn;

    // Right section - forum quick section（系统消息 / 聊天，位于账户卡片内）
    QWidget *m_forumQuickSection = nullptr;
    QPushButton *m_forumNotifyBtn = nullptr;
    QPushButton *m_forumChatBtn = nullptr;

    // Window control buttons card
    QWidget *m_windowControlCard;
    QPushButton *m_minimizeBtn;
    QPushButton *m_maximizeBtn;
    QPushButton *m_closeBtn;

    // 编辑模式拖拽排序
    UiDropIndicator *m_dropIndicator = nullptr;
    QPointer<QPushButton> m_dragPressBtn;
    QPoint m_dragPressPos;
};

#endif // TOPBAR_H
