/**
 * @file   ForumAccountPage.h
 * @brief  账户管理页（论坛账户版）
 * @author BlockBox Team
 * @date   2026-10-31
 *
 * 与「方块盒子论坛」账号打通的账户管理界面，视觉风格对齐论坛网页版
 * （品牌绿、圆角卡片、胶囊按钮、个人资料卡 + 内容分栏）。
 *
 * 页面结构（顶部那条品牌 / 导航栏已去掉，直接复用启动器自己的顶栏）：
 *   资料卡：封面横幅 + 头像 + 名称（未登录时显示「未登录」）+ 简介 + 数据 + 右侧登录、注册
 * 简介按 Markdown 渲染（账号设置里可切到预览），和帖子正文同一套排版能力。
 *   内容卡：一级页签收成六组——角色（游戏账户）/ 内容（主题 / 回复 / 资源收藏 /
 *           帖子收藏 / 本地收藏）/ 消息（通知 / 反馈）/ 钱包（积分 / 会员 / 余额 / 账单）/
 *           游玩（时长统计 / 勋章）/ 账号设置；组内用第二行子页签切换。
 *   登录卡：与论坛登录页同款的两栏形态——左边扫码登录（手机端不显示），
 *          右边「登录 / 注册」切换卡 + 底栏一排第三方图标；找回密码是独立整页
 *
 * 这是账户管理页的唯一界面：添加游戏账户走角色页右上角的「添加角色」整页，
 * 皮肤在「制作皮肤」里编辑，桌面端不再保留旧的经典账户管理页。
 */
#pragma once

#include <QHash>
#include <QImage>
#include <QJsonArray>
#include <QList>
#include <QMap>
#include <QNetworkRequest>
#include <QPixmap>
#include <QSet>
#include <QString>
#include <QWidget>

#include "utils/ForumContentService.h"
#include "utils/FeedbackService.h"
#include "utils/LocalFavoritesManager.h"

#include "components/Skin3DWidget.h"

class ForumAccountService;
class ForumPostBrowser;
class PlaytimeStatsPage;
class MasonryLayout;
class QComboBox;
class QDialog;
class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QHideEvent;
class QShowEvent;
class QStackedWidget;
class QTimer;
class QToolButton;
class QVBoxLayout;

class FlowLayout;
class StarlingAccountsPage;

namespace ForumKit
{
class CoverBanner;
}

class ForumAccountPage : public QWidget
{
    Q_OBJECT

public:
    explicit ForumAccountPage(QWidget *parent = nullptr);
    ~ForumAccountPage() override;

    /** 当前展示的账号名（未登录时是「未登录」） */
    QString currentAccountName() const;

    /**
     * @brief 关闭登录 / 注册子视图，退回账户总览
     * @return 是否确实在子视图里（true 表示这次返回被本页消化，顶栏不用退出页面）
     */
    bool returnToOverview();

public slots:
    /** 顶栏返回键：从登录 / 资料设置等子视图回到账户总览 */
    void onBackToAccountList();

    /** 重新拉取论坛账号资料与各项数量 */
    void refreshAccount();

public:
    /** 从社区页「通知」按钮跳进来：切到通知页签 */
    void openNotificationsTab();
    /** 安卓端 Rust 账户管理页的页签联动：按电脑端的一级分组打开账户管理页 */
    void openAccountGroup(int group);

    /**
     * @brief 按当前版本切换角色页的正版角色卡片
     *
     * Rust 版启动用的是 Horizon 官方启动器里的微软账号，它不进游戏账户列表；
     * 切到 Rust 版时角色页要把它当「当前正版角色」摆出来，切回 Java 版则只作说明。
     */
    void setRustMode(bool rust);

    /** 打开「游玩」页签（年度报告页返回、首页/侧边栏入口都用它） */
    void openPlaytimeTab();

    /** 未登录想发帖 / 回复时跳进来：直接展示登录表单 */
    void openLoginForm();

    /** 打开某个游戏账户的详情页（角色卡片双击 / 外部跳转） */
    void openAccountDetail(const QString &accountName);

signals:
    void backToMainRequested();
    /** 「游玩」页签里点了年度报告卡片：主窗口打开我的 MC 年度报告整页 */
    void annualReportRequested(int year);
    void accountManagePageOpened();

    /** 资料卡点「创作中心」：打开自己发布作品的管理页 */
    void creationCenterRequested();

    /** 资料卡点「皮肤站」：在启动器内整页打开方块皮肤站（不再弹独立窗口） */
    void skinStationRequested();

    /** 资料卡 / 账户详情页点「购物车」：主窗口打开购物车弹窗 */
    void cartRequested();

    /** 角色页「添加角色」/ 空态按钮：打开账户管理页内层的「添加角色」页 */
    void addGameAccountRequested();

    /** 角色页上点「正版角色」卡片（Java 版 / 双击）：去 Rust 版「账号」页重新登录 / 换微软账号 */
    void rustAccountRequested();

    /** 安卓端 Rust 角色页的「制作皮肤」：打开内置 Starling 皮肤页 */
    void starlingSkinsRequested();

    /** 点击自己的主题 / 回复 / 收藏 / 通知：在启动器内打开帖子详情 */
    void threadOpenRequested(int threadId);

    /** 点击「我的收藏 → 资源收藏」里的一条资源：打开资源详情页 */
    void contentFavoriteOpenRequested(const ModInfo &info, ContentType type);

    /** 点击「我的收藏 → 本地收藏」里的一条资源：模组打开本地详情，其余打开所在文件夹 */
    void localFavoriteOpenRequested(const LocalFavoriteEntry &entry);

    /**
     * @brief 在「角色」页切换了游戏账户
     * @param accountName 账户名
     * @param avatar      由该账户皮肤裁出的头像（供顶栏同步）
     */
    void gameAccountSelected(const QString &accountName, const QPixmap &avatar);

    /** 账户详情页里点「打开皮肤编辑器」：带上该账户，应用皮肤时不会落到别的账户上 */
    void skinEditorRequested(const QString &accountName, const QString &accountType);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    /** 详情页 3D 预览随尺寸自动调整相机距离，保证整只模型完整可见 */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum ViewIndex { OverviewView = 0, AuthView = 1, DetailView = 2, RecoverView = 3, OAuthJoinView = 4 };
    enum TabIndex { CharactersTab = 0, ThreadsTab = 1, RepliesTab = 2, BookmarksTab = 3,
                    NotificationsTab = 4, FeedbackTab = 5, PointsTab = 6, MedalsTab = 7,
                    PlaytimeTab = 8, MemberTab = 9, WalletTab = 10, BillsTab = 11,
                    SettingsTab = 12 };
    /** 顶部一级页签：原 13 个零散页签按用途收成 6 组，组内再用子页签切换 */
    enum GroupTab { CharactersGroup = 0, ContentGroup = 1, MessagesGroup = 2,
                    WalletGroup = 3, PlaytimeGroup = 4, SettingsGroup = 5 };
    enum ContentIndex { CharactersContent = 0, ThreadsContent = 1, RepliesContent = 2,
                        BookmarksContent = 3, NotificationsContent = 4, FeedbackContent = 5,
                        PointsContent = 6, MedalsContent = 7, PlaytimeContent = 8,
                        MemberContent = 9, WalletContent = 10, BillsContent = 11,
                        SettingsContent = 12, LoggedOutContent = 13 };
    enum AuthMode { LoginMode = 0, RegisterMode = 1, RecoverMode = 2 };
    /** 「我的收藏」页签内的子页：资源收藏（在线资源同步） / 帖子收藏（论坛主题） / 本地收藏（实例资源） */
    enum BookmarkSubTab { BookmarkResourceTab = 0, BookmarkThreadTab = 1, BookmarkLocalTab = 2 };
    /** 当前分组下的一条子页签：目标内容页 + 收藏子页（非收藏为 -1）+ 文案 */
    struct SubTabSpec
    {
        TabIndex tab;
        int bookmarkSub;
        QString label;
    };
    GroupTab groupForTab(TabIndex tab) const;
    QVector<SubTabSpec> subTabsForGroup(GroupTab group) const;
    /** 按当前内容页同步一级页签和组内子页签的选中状态（子页签列表按分组重建） */
    void syncGroupTabs(TabIndex tab);

    struct Palette
    {
        bool dark = false;
        QString bg;
        QString bgTint;
        QString card;
        QString line;
        QString line2;
        QString ink;
        QString ink2;
        QString ink3;
        QString brand;
        QString brandHover;
        QString brandSoft;
        QString brandLine;
        QString onBrand;
        QString danger;
        QString dangerSoft;
        QString warn;
        QString warnSoft;
    };

    // ── 构建 ──
    void buildUi();
    QWidget *buildOverview(QWidget *parent);
    QWidget *buildProfileCard(QWidget *parent);
    QWidget *buildTabsCard(QWidget *parent);
    QWidget *buildAuthCard(QWidget *parent);
    /** 找回密码整页：邮箱 + 验证码 + 新密码（对应网页版 /forgot.html） */
    QWidget *buildRecoverCard(QWidget *parent);
    /** 第三方授权成功、但没有对应账号时的新页面：注册新账号 / 绑定现有账号 */
    QWidget *buildOAuthJoinCard(QWidget *parent);
    QWidget *buildLoggedOutContent(QWidget *parent);
    QWidget *buildSettingsContent(QWidget *parent);
    QWidget *buildListContent(QWidget *parent, QVBoxLayout **outLayout);
    /** 「我的收藏」页：资源收藏 / 帖子收藏 / 本地收藏共用这一个列表容器（子页签在上面分组条里） */
    QWidget *buildBookmarksContent(QWidget *parent);
    /** 「通知」页：谁回复 / 提到了我，点击直达帖子并标已读 */
    QWidget *buildNotificationsContent(QWidget *parent);
    /** 「我的反馈」页：启动器 / 网页提交的反馈和处理进度 */
    QWidget *buildFeedbackContent(QWidget *parent);
    /** 「积分」页：方块余额、7 天签到进度与签到按钮 */
    QWidget *buildPointsContent(QWidget *parent);
    /** 「会员」页：支持者 / 体验会员 / 标准会员 × 月 / 季 / 年 */
    QWidget *buildMemberContent(QWidget *parent);
    /** 「余额」页：余额、充值档位、最近账单 */
    QWidget *buildWalletContent(QWidget *parent);
    /** 「账单」页：充值 / 消费 / 创作分成明细 */
    QWidget *buildBillsContent(QWidget *parent);
    /** 「勋章」页：和方块盒子账号绑定的勋章墙（服务端判定，本地只负责展示） */
    QWidget *buildMedalsContent(QWidget *parent);
    /** 「游玩」页：本机游玩时长统计 + 年度报告入口（嵌的是 PlaytimeStatsPage，不带自己的滚动区） */
    QWidget *buildPlaytimeContent(QWidget *parent);
    /** 「角色」页：游戏账户瀑布流卡片 */
    QWidget *buildCharactersContent(QWidget *parent);
    /** 账户详情页：左侧 3D 皮肤预览 + 右侧资料 / 模型动作 / 账户操作 */
    QWidget *buildAccountDetailView(QWidget *parent);

    /** 按当前主题（亮 / 暗）生成与论坛网页一致的配色和 QSS */
    void applyTheme();
    Palette currentPalette() const;

    // ── 视图切换 ──
    void showOverview();
    void openAuth(AuthMode mode);
    void setAuthMode(AuthMode mode);
    void submitAuth();

    // ── 登录 / 注册 / 找回卡上的邮箱验证 ──
    /** 给卡上填的邮箱发验证码（注册走注册发码接口，找回走找回发码接口） */
    void sendAuthEmailCode();
    /** 发码按钮「重新发送」倒计时每秒走一下 */
    void tickRegisterCodeCooldown();
    /** 按发码状态刷新卡上的按钮文案与可点状态 */
    void updateRegisterCodeUi();
    /** 在登录 / 注册卡顶部显示一条错误，并把视图栈高度重新收紧 */
    void showAuthError(const QString &message);

    // ── 注册卡的密码强度 ──
    /** 粗算密码强度：0 = 还没输入，1 弱 / 2 一般 / 3 强 / 4 很强 */
    int passwordStrengthScore(const QString &password) const;
    /** 按密码框里的内容刷新注册卡上的四段强度条和提示文字 */
    void updatePasswordStrengthUi();

    // ── 第三方登录（GitHub / LittleSkin / 拾木空间 / 微信 / QQ） ──
    /** 按服务端返回的启用状态显示 / 隐藏登录卡底栏的第三方入口 */
    void renderOAuthProviders(const QJsonArray &providers);
    /** 点第三方按钮：确认协议后向论坛申请设备码并打开浏览器 */
    void startOAuthLogin(const QString &provider);
    /** 点「网页登录」：确认协议后打开论坛登录页，授权完成后这边自动登录 */
    void startWebLogin();
    /** 进入 / 退出「等待浏览器授权」状态，按钮和提示跟着换 */
    void setOAuthWaiting(bool waiting);
    /**
     * @brief 离开登录卡 / 重新进登录卡时，正在等的浏览器授权怎么办
     *
     * 本次进程里刚点出来的直接放弃（回到表单就是想换个方式登录）；
     * 上次等授权时软件被系统回收、这次接回来的那一次不能丢——人还在微信 / 浏览器里，
     * 只是回来看了眼界面，等它自己出结果就好。
     */
    void abandonWaitingOAuth();

    // ── 第三方授权成功但还没有对应账号：独立新页面（注册新账号 / 绑定现有账号） ──
    /** 切到新页面，按第三方资料填好头像昵称和建议用户名 */
    void showOAuthAccountJoin(const QString &provider, const QString &displayName,
                              const QString &avatar, const QString &username,
                              const QString &pendingToken);
    /** 在新页面的「注册新账号 / 绑定现有账号」两个页签之间切换 */
    void setOAuthJoinMode(bool bindMode);
    /** 新页面点「注册新账号」：校验用户名、密码与强度后交给服务端用第三方资料建号 */
    void submitOAuthJoinRegister();
    /** 新页面注册密码的强度粗算与强度条刷新 */
    int oauthJoinPasswordStrengthScore(const QString &password) const;
    void updateOAuthJoinPasswordStrengthUi();
    /** 新页面点「绑定并登录」：校验用户名密码后交给服务端绑定老账号 */
    void submitOAuthJoinBind();
    /** 新页面点「返回登录」：放弃这次待办，回到登录卡 */
    void cancelOAuthJoin();
    /** 注册 / 绑定进行中：按钮置灰并换提示 */
    void setOAuthJoinBusy(bool busy);
    /** 在新页面上方显示错误并把视图栈高度重新收紧 */
    void showOAuthJoinError(const QString &message);

    // ── 第三方账号绑定（账号设置页里管理绑定的 GitHub / LittleSkin / 微信 等） ──
    /** 把「论坛开启的第三方方式 × 当前账号已绑的」画成一行一个的绑定列表 */
    void renderOauthBindRows();
    /** 开始绑定某个第三方账号：确认协议 → 申请带绑定意图的设备码 → 打开浏览器授权 */
    void startBindForProvider(const QString &provider);
    /** 解绑某个第三方账号：确认一次后交给服务端（唯一登录方式会被服务端拒绝） */
    void unbindProvider(const QString &provider);
    /** 等浏览器授权时收起列表换成提示，成功 / 失败 / 取消后恢复列表 */
    void setOauthBindWaiting(bool waiting);

    // ── 扫码登录（登录卡左栏，手机端整栏不建） ──
    /**
     * @brief 申请一张新二维码贴到左栏（进登录卡、点「刷新二维码」都走这里）
     *
     * 二维码的申请、轮询、作废都在 ForumAccountService 里，本页只负责画图和
     * 按状态换文案；登录成功后由服务的 userChanged 走本页原有的刷新逻辑。
     */
    void startInlineQrLogin();
    /** 离开登录卡 / 登录成功：让服务端把没人扫的票作废、停掉本地倒计时 */
    void stopInlineQrLogin();
    /** 把服务端给的地址画成二维码贴上去；画不出来时摆失败态并返回 false */
    bool applyInlineQrImage(const QString &scanUrl);
    /** 扫码状态（pending / scanned / expired）→ 左栏上的文案 */
    void renderInlineQrState(const QString &status, const QString &message);
    /** 过期 / 失败：清掉可扫的码，只留「刷新二维码」入口 */
    void showInlineQrFailure(const QString &detail);
    /** 左栏倒计时每秒走一下，归零直接摆过期态 */
    void tickInlineQrCountdown();

    // 左栏两种码：通用码（方块盒子手机端扫）/ 微信专用码（微信扫）
    /** 切换左栏摆哪张码；wechat=true 时去要一张微信专用码 */
    void setAuthQrMode(bool wechat);
    /** 把服务端给的 data URI 画到二维码框里 */
    void applyWechatQrImage(const QString &dataUri);
    /** 停掉微信码的轮询 */
    void stopAuthQrWechatPolling();
    /** 换回通用码（切页签 / 刷新 / 离开页面都走这里） */
    void restoreAppQrCode();
    /** 微信码的轮询节拍：问一次扫了没有，超时就提示刷新 */
    void tickAuthQrWechatStatus();
    /** 手机端（Android / 鸿蒙）没有左栏：整块不建，也不去申请二维码 */
    void applyAuthQrVisibility();

    // ── 找回密码（独立整页，不再占登录卡的页签） ──
    /** 从登录卡「忘记密码？」或未登录内容页进来：切到独立的重设密码页 */
    void openRecoverForm();
    /** 提交重设密码：校验表单 → 确认协议 → 交给服务 */
    void submitRecover();
    /** 找回页的发码按钮（和注册卡共用一套倒计时状态） */
    void sendRecoverEmailCode();
    /** 按当前模式刷新发码按钮的文案与可点状态 */
    void updateRecoverCodeUi();
    /** 更新账号设置里的「修改密码 / 设置密码」文案与旧密码栏 */
    void updatePasswordUi();
    /** 第三方账号快速注册回来后：直接切到「账号设置」，提示补邮箱 / 密码 */
    void openCredentialSetup();
    /** 设置页顶部的提醒：第三方账号还没设置密码时才显示 */
    void updateCredentialSetupHint();
    void setActiveTab(TabIndex tab);
    /** 登录 / 注册卡按内容高度收紧视图栈，窗口不够高时也不冒出竖向滚动条 */
    void syncAuthViewHeight();
    /** 退出登录卡：取消收紧，让总览 / 详情页恢复各自的高度 */
    void releaseAuthViewHeight();

    // ── 资料渲染 ──
    void renderProfile();
    /** 资料卡简介里的链接：站内帖子在启动器内打开，其余交给系统浏览器 */
    void handleBioLink(const QUrl &url);
    void setAvatarPlaceholder(const QString &name);
    void setAvatarPixmap(const QPixmap &pixmap);
    void loadRemoteAvatar(const QString &avatarPath);

    // ── 内容渲染 ──
    void renderContentArea();
    /** 切换到页签内容区的某一页（-1 = 什么都不显示） */
    void showContentPage(int index);

    // ── 角色页（游戏账户） ──
    /** 重建瀑布流卡片（账户增删、切换后调用） */
    void reloadCharacters();
    /**
     * @brief 角色页最前面摆一张「正版角色」卡片
     *
     * 角色名 / UUID 取自 Horizon 的微软账号；它不是游戏账户列表里的条目，
     * Rust 版里点一下就能把它选成启动身份。没有登录时返回 false。
     */
    bool appendRustAccountCard(QWidget *host);
    /**
     * @brief 选中「正版角色」卡片：Rust 版启动改用 Horizon 的微软账号
     *
     * 正版角色不在账户列表里，所以单独记一个选中状态（HorizonIdentity）；
     * 不在 Rust 版、或者还没登录微软账号时，退回原来的「去账号页登录」。
     */
    void selectRustAccountRole();
    /** 把某个游戏账户设为当前账户 */
    void switchGameAccount(const QString &accountName);
    /** 取账户皮肤：内存缓存 > 离线 / 缓存文件 > 官方默认皮肤 */
    QImage skinForAccount(const QString &accountName, const QString &uuid);
    /** 本地没有皮肤时，按 UUID / 皮肤地址异步下载一次 */
    void requestRemoteSkin(const QString &accountName, const QString &uuid, const QString &skinUrl);
    /** 画一张封面：品牌绿渐变 + 正面皮肤模型 */
    QPixmap renderCharacterCover(const QImage &skin, int width, int height);

    // ── 账户详情页 ──
    /** 重新读取当前详情账户的资料并刷新右侧面板 / 3D 皮肤 */
    void refreshAccountDetail();
    void setDetailPose(SkinPose pose, const QString &tip = QString());
    void refreshDetailPoseIcons();
    QColor detailPoseIconColor(bool checked) const;
    void executeDetailAction();
    void deleteDetailAccount();
    /** 当前详情账户是不是离线账户（只有离线账户能自定义皮肤 / 披风） */
    bool detailAccountIsOffline() const;
    /** 当前详情账户是不是方块皮肤站角色（服务器地址对上皮肤站就是） */
    bool detailAccountIsSkinStation() const;
    /** 刷新「皮肤与披风」两行的状态文字 / 清除按钮显隐 */
    void refreshDetailOutfit();
    /** 选一张本地 PNG 作为这个离线账户的皮肤 */
    void pickDetailSkin();
    /** 选一张本地 PNG 作为这个离线账户的披风 */
    void pickDetailCape();
    /** 删掉自定义皮肤，恢复默认皮肤 */
    void clearDetailSkin();
    /** 删掉自定义披风 */
    void clearDetailCape();
    /** 皮肤站角色详情：拉一次 /api/me，同步当前皮肤披风状态和预览 */
    void refreshStationProfile();
    /** 处理皮肤站返回的最新档案：状态文字、披风预览、皮肤地址对齐 */
    void handleStationProfile(const QJsonObject &profile);
    /** 给详情页的皮肤站角色换装：选本地 PNG → 传到皮肤站 → 立刻穿上 */
    void uploadStationTexture(const QString &kind);
    /** 皮肤站换装成功后清掉本地旧皮肤缓存，按新地址重新下载皮肤并刷新预览 */
    void refreshStationAppearance(const QString &skinUrl);
    /** 皮肤站接口请求头（论坛登录令牌直连皮肤站） */
    QNetworkRequest stationRequestFor(const QString &path) const;
    /** 皮肤 / 披风文件变了以后，3D 预览和角色卡片封面跟着换 */
    void refreshDetailAppearance();
    void useDetailAccountAsCurrent();
    void requestDetailSkin(const QString &accountName, const QString &uuid, const QString &skinUrl);
    void updateDetailBackground();
    /** 按视口纵横比反推相机距离，让 3D 预览里的模型完整可见 */
    void fitDetailCamera();
    void renderThreads();
    void renderReplies();
    void renderBookmarks();
    void renderContentFavorites();
    void loadContentFavorites();
    /** 「本地收藏」子页：实例内收藏的模组/存档/资源包等（LocalFavoritesManager，仅本地） */
    void renderLocalFavorites();
    /** 移除一条资源收藏：云端删除 + 本地所有收藏夹同步移除 */
    void removeAccountContentFavorite(const FavoriteItem &item);
    /** 异步下载资源图标，成功后缓存并回填到 label */
    void requestContentIcon(const QString &url, QLabel *label);
    /** 「收藏」统计 = 论坛帖子收藏 + 资源收藏 之和 */
    void refreshBookmarkStat();
    void renderNotifications();
    void loadNotifications();
    void markAllNotificationsRead();
    /** 「我的反馈」：拉取当前账号的反馈列表并渲染 */
    void loadMyFeedbacks(bool force = false);
    void renderMyFeedbacks();
    /** 「积分」：拉取方块余额与签到进度、渲染、签到 */
    void loadPoints(bool force = false);    void renderPoints();
    /** 「勋章」：拉取账号勋章墙，结算新勋章并提示 */
    void loadMedals(bool force = false);
    void renderMedals();
    /** 「勋章」：把当前勋章墙排成一张竖版分享图并弹出预览 */
    void openMedalShareImage();
    /** 清空勋章墙上的卡片（只删卡片，不动承载布局） */
    void clearMedalTiles();
    void checkInPoints();
    /** 用方块购买补签卡 / 用一张补签卡补上昨天 */
    void buyMakeupCard();
    void useMakeupCard();
    /** 「积分」：购买方块（档位列表 / 下单 / 扫码支付 / 轮询到账） */
    void loadPointsShop();
    void renderPointsShop(const QJsonObject &shop);
    /** 「积分」：会员档位（支持者 / 体验 / 标准），用同一份购买数据渲染 */
    void renderPointsMembers(const QJsonObject &shop);
    void buyPointsPackage(const QString &packageId, QPushButton *button);
    /** 「会员 / 余额」：弹支付方式（微信 / 支付宝 / 余额），选定后下单
     *  @param upgrade      true = 会员升级补差价（服务端按剩余价值折算）
     *  @param customAmount 自定义充值金额（元），填了就按金额下单 */
    void startCheckout(const QString &productId, const QString &title, int priceCents,
                       bool upgrade = false, const QString &customAmount = QString());
    /** 会员页：拉档位和当前身份 */
    void loadMemberPlans(bool force = false);
    void renderMemberPlans();
    /** 余额页：拉余额、充值档位、最近账单 */
    void loadWallet(bool force = false);
    void renderWallet();
    /** 账单页：拉流水和创作池汇总 */
    void loadBills(bool force = false);
    void renderBills();
    void startPayPolling(const QString &outTradeNo, int points, const QString &title,
                         const QString &payUrl, const QString &channel = QString());
    void ensurePayDialog();
    void stopPayPolling();
    void checkPayOrder(bool manual);
    /** 付完款统一去账单页：重新拉账单，并把刚付的这笔订单标出来 */
    void goToBillsAfterPayment(const QString &orderNo);
    /** 按签到状态刷新 7 张日期卡的选中 / 已领样式 */
    void refreshPointsDayCards();
    void renderLoading(QVBoxLayout *layout);
    void renderRows(QVBoxLayout *layout, const QJsonArray &items, int kind);
    void loadTabData();
    void fillSettingsForm();

    // ── 账号操作 ──
    void saveProfileForm();
    void savePasswordForm();
    void pickAvatarFile();
    void pickCoverFile();
    void confirmLogout();
    /** 资料卡上的「编辑资料」：弹出居中的编辑资料弹窗 */
    void openProfileEditDialog();

    // ── 邮箱验证 ──
    void sendEmailCode();
    void verifyEmailCode();
    /** 按登录状态 / 验证状态 / 冷却进度刷新徽标和两个按钮 */
    void updateEmailVerifyUi();
    void tickCodeCooldown();

    void clearLayout(QVBoxLayout *layout);
    void setTabHint(const QString &text);
    /** 安卓端 Rust 模式：角色页签由内置 Starling 角色页面接管 */
    void updateAndroidStarlingRolesHint();
    void scrollToTop();

    // ── 首次进入的聚光灯引导 ──
    /** 进页面时排一次引导（只有没看过才排，且会等入场动画落定） */
    void scheduleAccountTour();
    void startAccountTourIfNeeded();
    /** 走完 / 跳过：记下「已看过」，以后不再打扰 */
    void finishAccountTour();
    /** 中途离开本页：收掉遮罩，不记「已看过」，下次进来重讲 */
    void cancelAccountTour();

    ForumAccountService *m_service = nullptr;
    QNetworkAccessManager *m_network = nullptr;   // 仅用于下载论坛头像

    // 页面骨架
    QScrollArea *m_scroll = nullptr;
    QStackedWidget *m_viewStack = nullptr;
    /** 登录卡上方的弹性留白：只在登录 / 注册视图显示，把卡片竖直居中 */
    QWidget *m_authTopSpacer = nullptr;
    /** 页签内容区：手工换页，避免 QStackedWidget 用最长页面把卡片撑高 */
    QWidget *m_contentHost = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
    QList<QWidget *> m_contentPages;
    int m_contentPage = -1;

    // 资料卡
    QFrame *m_profileCard = nullptr;
    /** 资料卡顶部的封面横幅（没有封面时画主题色渐变） */
    ForumKit::CoverBanner *m_coverBanner = nullptr;
    QLabel *m_avatarLabel = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_usernameLabel = nullptr;
    /** 个人简介：按 Markdown 渲染（加粗、代码、列表、链接、图片都认） */
    ForumPostBrowser *m_bioBrowser = nullptr;
    QLabel *m_roleChip = nullptr;
    /** 会员标识（支持者 / 体验会员 / 标准会员），没有会员时隐藏 */
    QLabel *m_memberChip = nullptr;
    QLabel *m_statThreads = nullptr;
    QLabel *m_statPosts = nullptr;
    QLabel *m_statBookmarks = nullptr;
    QLabel *m_statPoints = nullptr;
    QLabel *m_statJoined = nullptr;
    QLabel *m_statGameAccounts = nullptr;
    QWidget *m_profileAuthActions = nullptr;   // 未登录：登录 / 注册
    QWidget *m_profileUserActions = nullptr;   // 已登录：编辑资料 / 退出登录

    // 内容卡
    /** 顶部一级页签（角色 / 内容 / 消息 / 钱包 / 游玩 / 账号设置） */
    QList<QPushButton *> m_groupButtons;
    /** 一级页签下面的组内子页签（主题 / 回复 / 资源收藏…），当前分组没有子页时整行隐藏 */
    QWidget *m_subTabsHost = nullptr;
    QWidget *m_subTabsTrack = nullptr;
    QHBoxLayout *m_subTabsLayout = nullptr;
    QList<QPushButton *> m_subTabButtons;
    QVector<SubTabSpec> m_subTabSpecs;
    /** 上次为哪个分组建过子页签；-1 = 还没建 */
    int m_subTabsGroup = -1;
    /** 每个一级页签上次停留的内容页，切回该组时直接回到原来那一页 */
    TabIndex m_groupLastTab[6] = {CharactersTab, ThreadsTab, NotificationsTab,
                                  PointsTab, PlaytimeTab, SettingsTab};
    QLabel *m_tabHint = nullptr;
    /** 页签卡（角色页 + 各列表页的外框）：首次引导高亮这块用 */
    QWidget *m_tabsCard = nullptr;
    /** 首次引导遮罩（AccountTourOverlay，定义在 .cpp 里） */
    QWidget *m_tourOverlay = nullptr;
    bool m_tourScheduled = false;
    QVBoxLayout *m_threadListLayout = nullptr;
    QVBoxLayout *m_replyListLayout = nullptr;
    QVBoxLayout *m_bookmarkListLayout = nullptr;
    QVBoxLayout *m_notificationListLayout = nullptr;
    QPushButton *m_markAllReadButton = nullptr;
    QVBoxLayout *m_feedbackListLayout = nullptr;
    QPushButton *m_feedbackRefreshButton = nullptr;
    // 积分页（方块余额 + 每日签到）
    QWidget *m_pointsPage = nullptr;
    QLabel *m_pointsBalance = nullptr;
    QLabel *m_pointsStreak = nullptr;
    QLabel *m_pointsReward = nullptr;
    QPushButton *m_pointsCheckinButton = nullptr;
    QLabel *m_pointsGift = nullptr;
    QLabel *m_makeupCount = nullptr;
    QLabel *m_makeupDesc = nullptr;
    QPushButton *m_buyMakeupButton = nullptr;
    QPushButton *m_useMakeupButton = nullptr;
    QList<QFrame *> m_pointsDayCards;
    QList<QLabel *> m_pointsDayRewards;
    QList<QLabel *> m_pointsDayStates;
    QVBoxLayout *m_pointsHistoryLayout = nullptr;
    QJsonObject m_pointsState;
    bool m_pointsLoaded = false;
    bool m_pointsBusy = false;
    // 勋章页（和方块盒子账号绑定的勋章墙）
    QWidget *m_medalsPage = nullptr;
    QLabel *m_medalsCount = nullptr;
    QLabel *m_medalsTotal = nullptr;
    QLabel *m_medalsSummary = nullptr;
    QLabel *m_medalsNotice = nullptr;
    QLabel *m_medalsShowcase = nullptr;
    QProgressBar *m_medalsWallBar = nullptr;
    QWidget *m_medalsHost = nullptr;
    FlowLayout *m_medalFlow = nullptr;
    /** 「游玩」页签里的统计页（嵌入模式，滚动交给账户页） */
    PlaytimeStatsPage *m_playtimePage = nullptr;
    QJsonArray m_medals;
    int m_medalEarned = 0;
    int m_medalTotal = 0;
    bool m_medalsLoaded = false;
    bool m_medalsBusy = false;
    /** 勋章页「生成分享图」按钮（勋章读回来之后才允许生成） */
    QPushButton *m_medalsShareButton = nullptr;
    /** 点分享图时勋章墙还没读回来：读完自动弹一次 */
    bool m_medalSharePending = false;
    /** 论坛头像原图（下载后留一份，分享图里按原图尺寸裁圆，不用 76px 的小图放大） */
    QPixmap m_avatarRaw;
    // 勋章页 · 游戏成就（和论坛勋章放在同一个卡片瀑布流里）
    QJsonArray m_gameAchievements;
    int m_gameAchievementTotal = 0;
    // 积分页 · 会员（支持者 / 体验会员 / 标准会员）
    QWidget *m_pointsMember = nullptr;
    QHBoxLayout *m_pointsMemberGrid = nullptr;
    QLabel *m_pointsMemberHint = nullptr;
    // 会员页
    QWidget *m_memberPage = nullptr;
    QWidget *m_memberPlansHost = nullptr;
    QHBoxLayout *m_memberPlansLayout = nullptr;
    QLabel *m_memberStatus = nullptr;
    QList<QPushButton *> m_memberCycleButtons;
    QString m_memberCycle = QStringLiteral("month");
    QJsonObject m_memberPlans;      ///< /api/member/plans 的结果
    bool m_memberLoaded = false;
    // 余额页
    QWidget *m_walletPage = nullptr;
    QLabel *m_walletBalance = nullptr;
    QLabel *m_walletHint = nullptr;
    QHBoxLayout *m_walletTopupLayout = nullptr;
    QVBoxLayout *m_walletRecentLayout = nullptr;
    QJsonObject m_walletState;
    bool m_walletLoaded = false;
    // 账单页
    QWidget *m_billsPage = nullptr;
    QLabel *m_billsBalance = nullptr;
    QLabel *m_billsRecharge = nullptr;
    QLabel *m_billsPurchase = nullptr;
    QLabel *m_billsPool = nullptr;
    QLabel *m_billsPoolText = nullptr;
    QVBoxLayout *m_billsOrdersLayout = nullptr;
    QVBoxLayout *m_billsListLayout = nullptr;
    QString m_billsHighlightOrderNo;   ///< 刚付完的那笔订单，在最近订单里标出「本次支付」
    QJsonObject m_billsState;
    bool m_billsLoaded = false;
    // 积分页 · 购买方块
    QWidget *m_pointsShop = nullptr;
    QHBoxLayout *m_pointsShopGrid = nullptr;
    QLabel *m_pointsShopNote = nullptr;
    QDialog *m_payDialog = nullptr;
    QLabel *m_payDialogTitle = nullptr;
    QLabel *m_payDialogQr = nullptr;
    QLabel *m_payDialogText = nullptr;
    QPushButton *m_payDialogOpen = nullptr;
    QPushButton *m_payDialogCheck = nullptr;
    QTimer *m_payPollTimer = nullptr;
    QHash<QString, QPushButton *> m_pointsShopButtons;   ///< 档位 id → 购买按钮
    QString m_payOrderNo;          ///< 正在等待到账的订单号（空 = 没有在等）
    QString m_payOrderTitle;       ///< 订单金额 / 档位文案，扫码支付弹窗上用
    QString m_payUrl;              ///< 最近一次打开的支付页地址
    int m_payOrderPoints = 0;
    int m_payPollTries = 0;
    bool m_pointsShopLoaded = false;
    // 角色页（游戏账户瀑布流）
    QWidget *m_charactersPage = nullptr;
    QWidget *m_charactersHeader = nullptr;
    QWidget *m_charactersContainer = nullptr;
    StarlingAccountsPage *m_starlingAccountsPage = nullptr;
    MasonryLayout *m_charactersLayout = nullptr;
    QPushButton *m_addCharacterBtn = nullptr;
    QHash<QString, QLabel *> m_characterCovers;   ///< 账户名 → 封面控件（异步换皮肤时只重画这张）
    QHash<QString, int> m_characterCoverHeights;  ///< 账户名 → 封面高度
    QHash<QString, QImage> m_skinImages;          ///< 账户名 → 下载到的皮肤纹理
    QSet<QString> m_pendingSkinRequests;          ///< 正在下载皮肤的账户名
    /** 当前是 Rust 版：角色页把 Horizon 里的微软账号当「当前正版角色」摆出来 */
    bool m_rustMode = false;

    // 账户详情页
    QWidget *m_detailPage = nullptr;
    Skin3DWidget *m_detailSkinWidget = nullptr;
    QLabel *m_detailName = nullptr;
    QLabel *m_detailTypeDot = nullptr;
    QLabel *m_detailTypeLabel = nullptr;
    QLabel *m_detailDefaultChip = nullptr;
    QLabel *m_detailMeta = nullptr;
    QList<QPushButton *> m_detailPoseButtons;
    SkinPose m_detailPose = SkinPose::Idle;
    QPushButton *m_detailUseBtn = nullptr;
    QPushButton *m_detailDeleteBtn = nullptr;
    QComboBox *m_detailActionCombo = nullptr;
    QPushButton *m_detailExecuteBtn = nullptr;
    QWidget *m_detailOutfitSection = nullptr;   ///< 「皮肤与披风」整块（离线账户 / 皮肤站角色显示）
    QLabel *m_detailSkinState = nullptr;        ///< 皮肤状态：默认皮肤 / 自定义 / 已穿
    QLabel *m_detailCapeState = nullptr;        ///< 披风状态：未设置 / 自定义 / 已穿
    QPushButton *m_detailSkinClearBtn = nullptr;
    QPushButton *m_detailCapeClearBtn = nullptr;
    QPushButton *m_detailSkinPickBtn = nullptr; ///< 皮肤站角色换装用的「选择图片」
    QPushButton *m_detailCapePickBtn = nullptr;
    QString m_detailAccountName;
    QString m_detailAccountType;
    QString m_detailAccountUuid;
    QString m_detailAccountSkinUrl;
    QString m_detailAccountServerUrl;
    bool m_detailIsDefault = false;
    // ── 皮肤站详情（/api/me 拉回来的当前档案）──
    bool m_detailStationLoaded = false;         ///< 档案拉回来过
    bool m_detailStationMatch = false;          ///< 详情角色就是当前论坛账号的皮肤站角色
    QString m_detailStationSkinUrl;             ///< 当前穿的皮肤纹理（站内相对地址）
    QString m_detailStationCapeUrl;             ///< 当前穿的披风纹理
    QSet<QString> m_pendingStationCape;         ///< 正在下载的披风地址，防重复
    QJsonArray m_threads;
    QJsonArray m_replies;
    QJsonArray m_bookmarks;
    QVector<FavoriteItem> m_contentFavorites;   // 资源收藏（云端同步的在线资源）
    QVector<ForumNotificationItem> m_notifications;
    QVector<FeedbackItem> m_myFeedbacks;
    bool m_threadsLoaded = false;
    bool m_repliesLoaded = false;
    bool m_bookmarksLoaded = false;
    bool m_contentFavoritesLoaded = false;
    bool m_notificationsLoaded = false;
    bool m_myFeedbacksLoaded = false;
    int m_threadTotal = 0;
    int m_replyTotal = 0;
    int m_bookmarkTotal = 0;
    int m_contentFavoriteTotal = 0;
    int m_bookmarkSubTab = BookmarkResourceTab;
    QHash<QString, QPixmap> m_contentIconCache;   // 资源图标 URL → 缩略图缓存
    QString m_loadedAvatarPath;

    // 账号设置
    QLineEdit *m_displayNameEdit = nullptr;
    QLineEdit *m_emailEdit = nullptr;
    QLabel *m_emailVerifiedChip = nullptr;   ///< 邮箱旁的「已验证 / 未验证」徽标
    QLineEdit *m_emailCodeEdit = nullptr;
    QPushButton *m_sendCodeButton = nullptr;
    QPushButton *m_verifyCodeButton = nullptr;
    QLabel *m_emailNote = nullptr;
    QTimer *m_codeTimer = nullptr;
    int m_codeCooldown = 0;                  ///< 重发验证码剩余秒数
    bool m_emailBusy = false;                ///< 发码 / 验证请求进行中
    QPlainTextEdit *m_bioEdit = nullptr;
    /** 简介编辑 / 预览切换（预览按 Markdown 渲染，看到的就是别人看到的样子） */
    QWidget *m_bioHost = nullptr;
    ForumPostBrowser *m_bioPreview = nullptr;
    QPushButton *m_bioPreviewButton = nullptr;
    QLabel *m_settingsAvatar = nullptr;
    /** 设置页里的小封面预览 */
    ForumKit::CoverBanner *m_settingsCover = nullptr;
    QLabel *m_settingsAccountLine = nullptr;
    /** 设置页顶部：第三方快速注册的账号还没设置密码时的提醒 */
    QWidget *m_setupCredentialHost = nullptr;
    QLabel *m_setupCredentialHint = nullptr;
    QLineEdit *m_currentPasswordEdit = nullptr;
    QLineEdit *m_newPasswordEdit = nullptr;
    QLineEdit *m_confirmPasswordEdit = nullptr;
    QLabel *m_passwordSectionTitle = nullptr;
    QWidget *m_currentPasswordField = nullptr;
    QPushButton *m_savePasswordBtn = nullptr;
    // 账号设置 · 第三方账号绑定
    QWidget *m_oauthBindHost = nullptr;      ///< 一行一个第三方方式的绑定列表
    QVBoxLayout *m_oauthBindLayout = nullptr;
    QWidget *m_oauthBindWaitHost = nullptr;  ///< 等浏览器授权时的提示行（平时隐藏）
    QLabel *m_oauthBindNote = nullptr;
    QPushButton *m_oauthBindCancelBtn = nullptr;
    QJsonArray m_oauthBindProviders;         ///< 论坛开启的第三方登录方式
    QJsonArray m_oauthBindLinks;             ///< 当前账号已绑定的第三方账号
    QString m_oauthBindPending;              ///< 正在等浏览器授权的 provider（空 = 没有）

    // 登录卡 · 第三方登录
    // 入口由服务端 /api/auth/oauth/providers 决定：谁配好了就动态建一个图标按钮，
    // 这样新接一种登录方式（Gitee 之类）不用再改客户端。
    QWidget *m_oauthSection = nullptr;
    /** 底栏那一排图标按钮所在的行（renderOAuthProviders 往里加 / 清） */
    QHBoxLayout *m_oauthRowLayout = nullptr;
    QMap<QString, QToolButton *> m_oauthButtons; ///< provider id → 底栏图标按钮
    QMap<QString, QString> m_oauthNames;         ///< provider id → 本地化显示名
    QWidget *m_oauthWaiting = nullptr;
    QLabel *m_oauthStatus = nullptr;
    QPushButton *m_oauthReopenBtn = nullptr;
    QPushButton *m_oauthCancelBtn = nullptr;
    QString m_oauthProviderName;
    QString m_oauthProviderId;               ///< 当前在等的第三方方式 id（决定是否直接拉起 App）
    QString m_oauthVerificationUrl;
    bool m_oauthHasProviders = false;
    bool m_oauthWaitingActive = false;
    /** 第三方登录刚建号（还没设密码）：回到总览后自动切到账号设置 */
    bool m_pendingCredentialSetup = false;

    // 登录卡左栏 · 扫码登录（手机端整栏不建，见 applyAuthQrVisibility）
    QFrame *m_authQrPanel = nullptr;
    QLabel *m_authQrImage = nullptr;
    QLabel *m_authQrStatus = nullptr;
    QLabel *m_authQrDetail = nullptr;
    QLabel *m_authQrCountdown = nullptr;
    QPushButton *m_authQrRefresh = nullptr;
    QTimer *m_authQrTimer = nullptr;
    int m_authQrRemaining = 0;     ///< 二维码剩余有效秒数
    bool m_authQrRunning = false;  ///< 正在等手机扫（离开登录卡就置 false）
    // 左栏的两种码
    QWidget *m_authQrModeRow = nullptr;      ///< 通用码 / 微信扫码 两个小按钮
    QPushButton *m_authQrModeApp = nullptr;
    QPushButton *m_authQrModeWechat = nullptr;
    bool m_authQrWechatMode = false;         ///< 当前摆的是不是微信专用码
    bool m_wechatLoginAvailable = false;     ///< 论坛是否配了微信登录
    QString m_authQrWechatQid;               ///< 微信那张码的编号
    QTimer *m_authQrWechatTimer = nullptr;   ///< 每 2 秒问一次扫了没有
    qint64 m_authQrWechatAt = 0;             ///< 取到微信码的时间（它自己也有有效期）
    QPixmap m_authQrAppPixmap;               ///< 通用码的图，切回来直接用
    QLabel *m_authQrFoot = nullptr;          ///< 面板底部那句操作提示（两种码说法不同）

    // 登录卡 · 「忘记密码？」：纯文字按钮，点了进独立的重设密码页
    QPushButton *m_forgotButton = nullptr;

    // 找回密码页（独立整页，对应网页版 /forgot.html）
    QWidget *m_recoverPage = nullptr;
    QLabel *m_recoverTitle = nullptr;
    QLabel *m_recoverError = nullptr;
    QLineEdit *m_recEmailEdit = nullptr;
    QLineEdit *m_recCodeEdit = nullptr;
    QPushButton *m_recSendCodeBtn = nullptr;
    QLabel *m_recCodeNote = nullptr;
    QLineEdit *m_recPasswordEdit = nullptr;
    QLineEdit *m_recConfirmEdit = nullptr;
    QPushButton *m_recSubmitBtn = nullptr;

    // 第三方授权成功、但没有对应方块盒子账号：新页面（注册新账号 / 绑定现有账号）
    QWidget *m_oauthJoinPage = nullptr;
    QLabel *m_joinTitle = nullptr;
    QLabel *m_joinSub = nullptr;
    QLabel *m_joinIdentityIcon = nullptr;
    QLabel *m_joinIdentityName = nullptr;
    QLabel *m_joinIdentityMeta = nullptr;
    QList<QPushButton *> m_joinTabButtons;
    QLabel *m_joinError = nullptr;
    QWidget *m_joinRegisterPanel = nullptr;
    QWidget *m_joinBindPanel = nullptr;
    QLineEdit *m_joinRegNameEdit = nullptr;
    QLineEdit *m_joinRegPasswordEdit = nullptr;
    QLineEdit *m_joinRegConfirmEdit = nullptr;
    // 注册新账号的密码强度（四段小条 + 等级文字 + 建议），样式和登录卡的注册页签共用
    QWidget *m_joinPwStrengthField = nullptr;
    QList<QFrame *> m_joinPwStrengthSegs;
    QLabel *m_joinPwStrengthLabel = nullptr;
    QLabel *m_joinPwStrengthNote = nullptr;
    QLineEdit *m_joinBindNameEdit = nullptr;
    QLineEdit *m_joinBindPasswordEdit = nullptr;
    QPushButton *m_joinRegisterBtn = nullptr;
    QPushButton *m_joinBindBtn = nullptr;
    QPushButton *m_joinBackBtn = nullptr;
    QString m_joinProvider;
    QString m_joinDisplayName;
    QString m_joinAvatar;
    QString m_joinSuggestedUsername;
    QString m_joinPendingToken;
    bool m_joinBindMode = false;
    bool m_joinBusy = false;

    // 登录卡
    QLabel *m_authTitle = nullptr;
    QLabel *m_authSub = nullptr;
    QList<QPushButton *> m_authTabButtons;
    QLabel *m_authError = nullptr;
    QWidget *m_confirmField = nullptr;
    QWidget *m_authNameField = nullptr;
    QLineEdit *m_authNameEdit = nullptr;
    QLineEdit *m_authPasswordEdit = nullptr;
    QLabel *m_authPasswordLabel = nullptr;
    QLineEdit *m_authConfirmEdit = nullptr;
    // 注册卡的密码强度显示（四段小条 + 等级文字 + 一句建议），登录时不显示
    QWidget *m_pwStrengthField = nullptr;
    QList<QFrame *> m_pwStrengthSegs;
    QLabel *m_pwStrengthLabel = nullptr;
    QLabel *m_pwStrengthNote = nullptr;
    // 注册卡的邮箱 + 验证码（论坛要求注册就验证邮箱时才显示）
    QWidget *m_regEmailField = nullptr;
    QLineEdit *m_regEmailEdit = nullptr;
    QWidget *m_regCodeField = nullptr;
    QLineEdit *m_regCodeEdit = nullptr;
    QPushButton *m_regSendCodeBtn = nullptr;
    QLabel *m_regCodeNote = nullptr;
    QTimer *m_regCodeTimer = nullptr;
    int m_regCodeCooldown = 0;              ///< 注册卡上「重新发送」的剩余秒数
    bool m_regEmailBusy = false;            ///< 注册卡发码请求进行中
    bool m_registerEmailRequired = true;    ///< 论坛是否要求注册时验证邮箱
    QPushButton *m_authSubmitBtn = nullptr;
    QLabel *m_authLegalNote = nullptr;

    // 未登录内容页
    QLabel *m_loggedOutHint = nullptr;
    QPushButton *m_loggedOutLoginBtn = nullptr;
    QPushButton *m_loggedOutRegisterBtn = nullptr;

    TabIndex m_activeTab = CharactersTab;
    AuthMode m_authMode = LoginMode;
    bool m_firstShow = true;
    bool m_busy = false;
};

