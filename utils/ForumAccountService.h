/**
 * @file   ForumAccountService.h
 * @brief  方块盒子论坛账户服务：登录 / 注册 / 资料 / 头像 / 封面 / 密码
 * @author BlockBox Team
 * @date   2026-10-31
 *
 * 账户管理页的实验性界面用它和论坛账号打通：
 *   登录、注册、读取 / 修改个人资料、换头像、换主页封面、改密码、退出登录，
 *   以及拉取「我的主题 / 我的回复 / 我的收藏」列表。
 *
 * 会话令牌保存在 QSettings（forum/sessionToken）里，重启启动器后仍然是登录状态；
 * 论坛地址取自 SettingsManager::forumBaseUrl()，换成别的站点会自动丢弃旧令牌，
 * 避免拿着 A 站的令牌去请求 B 站。
 */
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVector>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;
class QSettings;
class QTimer;

/** 论坛账号信息（对应 /api/me 返回的 user 字段） */
struct ForumUser
{
    int id = 0;
    QString username;     ///< 登录用的账号名
    QString displayName;  ///< 昵称，未设置时等于账号名
    QString bio;          ///< 个人简介
    QString avatar;       ///< 站内头像路径，例如 /uploads/avatar-2-xxx.png
    QString cover;        ///< 个人主页封面图路径，例如 /uploads/cover-2-xxx.png
    QString role;         ///< user / admin
    QString status;       ///< active / muted / banned
    int threadCount = 0;
    int postCount = 0;
    int points = 0;          ///< 论坛积分「方块」余额
    /** 会员身份（支持者永久 / 体验、标准按到期时间）：来自服务端 user.member */
    QString memberTier;      ///< supporter / trial / standard，空 = 没有会员
    QString memberBadge;     ///< 展示用的会员名，例如「标准会员」
    QString memberColor;     ///< 会员标识的配色（#rrggbb）
    qint64 memberUntil = 0;  ///< 到期时间（秒），支持者为 0
    bool memberPermanent = false; ///< 支持者这种永久身份
    int followerCount = 0;   ///< 个人主页的粉丝数（关注 / 取关后由接口返回值同步）
    int followingCount = 0;  ///< 个人主页的关注数
    bool following = false;  ///< 当前登录账号是否关注了这个人（只有用户主页接口会带）
    bool quizPassed = false; ///< 是否已通过入站答题（答题结果绑定在账号上）
    qint64 createdAt = 0;    ///< 注册时间（秒级时间戳）
    QString email;           ///< 仅自己可见
    bool emailVerified = false; ///< 邮箱是否已通过验证码验证
    bool passwordSet = true;    ///< 是否设置过密码（第三方登录自动创建的账号为 false）

    bool isValid() const { return id > 0; }
};

class ForumAccountService : public QObject
{
    Q_OBJECT

public:
    using JsonHandler = std::function<void(const QJsonObject &)>;
    using FailHandler = std::function<void(const QString &message, int httpStatus)>;

    static ForumAccountService *instance();

    /** 本地是否还留着会话令牌（不代表令牌一定没过期） */
    bool hasSession() const;

    /** 会话令牌 + 已知账号信息都存在 */
    bool isLoggedIn() const;

    /** 当前账号信息，未登录时返回默认构造的空对象 */
    ForumUser user() const { return m_user; }

    /**
     * @brief 联机房间里给别的玩家看的名字：优先账号昵称，没设昵称就用账号名
     *
     * 未登录时返回空串，兜底文案由调用方的界面自己决定（各自有翻译上下文）。
     */
    QString playerName() const;

    /** 当前会话令牌 */
    QString token() const { return m_token; }

    /** 未读通知数（来自 /api/me 的 unread，随 refreshProfile 刷新） */
    int unreadCount() const { return m_unreadCount; }

    /** 论坛根地址（已去掉结尾斜杠） */
    QString baseUrl() const;

    /** 把 /api/xxx 或 /uploads/xxx 拼成完整地址 */
    QString absoluteUrl(const QString &path) const;

    // ── 账号操作 ──
    void login(const QString &username, const QString &password);
    /**
     * @brief 注册新账号
     * @param email 论坛要求邮箱时必填（注册后要收验证码）
     * @param code  邮箱收到的 6 位验证码，论坛要求邮箱时必填
     */
    void registerAccount(const QString &username, const QString &password, const QString &email,
                         const QString &code);
    void logout();

    // ── 找回账号（忘了密码 / 忘了用户名） ──

    /** 给注册时填的邮箱发一条找回验证码（论坛回 username，方便告诉用户账号叫什么） */
    void sendRecoverEmailCode(const QString &email);

    /**
     * @brief 用「邮箱 + 验证码 + 新密码」找回账号
     *
     * 成功后论坛会直接下发新会话，这里接着按登录成功处理（userChanged 也会发）。
     */
    void recoverAccount(const QString &email, const QString &code, const QString &newPassword);

    /** 问一下论坛：注册要不要填邮箱 + 验证码（未登录也能调，进注册卡前先问一次） */
    void fetchRegisterPolicy();

    // ── 第三方登录（GitHub / LittleSkin） ──
    //
    // 启动器不直接和 GitHub / LittleSkin 打交道：先向论坛申请一对设备码，
    // 打开浏览器完成授权，再凭 device_code 轮询论坛取回登录会话。
    // 这样 Secret 只留在服务端，也不用在本机注册自定义协议。

    /** 拉取当前论坛开启的第三方登录方式（登录卡按结果决定显示哪些按钮） */
    void fetchOAuthProviders();

    /** 发起第三方登录：成功后发 oauthLoginStarted，里面带要打开的浏览器地址 */
    void startOAuthLogin(const QString &provider);

    /**
     * @brief 网页登录：开一个设备码，浏览器打开发方块盒子论坛登录页
     *
     * 用户在网页上随便用哪种方式登录（账号密码 / 扫码 / 第三方），登录完网页把设备码
     * 标成已授权，这边轮询到 authorized 就直接登录。和第三方登录共用轮询与信号。
     */
    void startWebLogin();

    /** 放弃正在等待的第三方登录（离开登录页 / 点取消） */
    void cancelOAuthLogin();

    // ── 第三方账号还没有对应方块盒子账号：新页面上的两个选择 ──

    /** 用这次授权的第三方账号注册一个新的方块盒子账号（username 留空则按昵称自动起名；密码必须设置并确认） */
    void submitOAuthPendingRegister(const QString &username, const QString &password,
                                    const QString &confirmPassword);
    /** 把这个第三方账号绑到已有的方块盒子账号上（用用户名 + 密码确认是本人） */
    void submitOAuthPendingBind(const QString &username, const QString &password);

    /** 是否正在等待浏览器完成授权 */
    bool oauthLoginBusy() const { return m_oauthBusy; }

    /**
     * @brief 现在等着的这次授权，是从上次进程被系统回收前接过来的
     *
     * 安卓上切成浏览器 / 微信去授权的这几分钟里，方块盒子的进程经常被系统回收。
     * 设备码和到期时间都会存到本地，重开软件后接着等：在微信里点过的授权不会白费，
     * 回来一两秒就自动登上了。这种情况下界面要保留等待态，别当成「用户已放弃」。
     */
    bool oauthResumedFromDisk() const { return m_oauthResumed; }

    /** 正在等的第三方方式 id（wechat / qq / github / web…，空 = 没在等） */
    QString pendingOAuthProvider() const { return m_oauthProvider; }

    /** 那次授权页的地址（界面「重新打开浏览器」用，重开软件后也认得） */
    QString pendingOAuthUrl() const { return m_oauthVerificationUrl; }

    // ── 第三方账号绑定（账号设置里绑定 / 解绑 GitHub、LittleSkin、微信等） ──

    /** 拉取当前账号已绑定的第三方账号清单（进入账号设置时调用） */
    void fetchOAuthLinks();

    /**
     * @brief 把某个第三方账号绑到当前论坛账号
     *
     * 和登录共用设备码流程：向论坛申请带绑定意图的设备码、打开浏览器授权，
     * 授权完成论坛就把第三方账号记到当前账号名下。结果走 oauthBindSucceeded /
     * oauthBindFailed，绑定列表用 fetchOAuthLinks 重新拉。
     */
    void startOAuthBind(const QString &provider);

    /** 解除某个第三方账号的绑定（服务端不允许解绑唯一的登录方式） */
    void unbindOAuthProvider(const QString &provider);

    // ── 手机扫码登录（电脑端） ──
    //
    // 电脑端已经是登录页时，可以向论坛申请一张一次性登录票据，把它画成二维码；
    // 手机端方块盒子用顶栏的扫描图标扫这张码、在手机上点「确认登录」，
    // 电脑端轮询到「已确认」后直接落在登录状态，不用在电脑上敲密码。

    /**
     * @brief 申请一张登录二维码
     * @param deviceName 电脑端设备名（手机上会显示，用来提醒用户「是不是你自己在登录」）
     */
    void startQrLogin(const QString &deviceName);

    /** 放弃正在等待的扫码登录（关掉二维码弹窗 / 换回密码登录） */
    void cancelQrLogin();

    /** 是否正在等待手机扫码 */
    bool qrLoginBusy() const { return m_qrBusy; }

    /** 当前二维码的票据（空 = 没在等待） */
    QString qrLoginTicket() const { return m_qrTicket; }

    /** 当前二维码里编码的地址（界面上可一并显示） */
    QString qrLoginScanUrl() const { return m_qrScanUrl; }

    // ── 微信专用码（电脑端「扫码登录」里的第二个页签） ──
    //
    // 微信扫不了方块盒子手机端那张通用码，所以单独要一张公众号扫码页的码：
    // 图像和 qid 由论坛服务端向 QuickAuth 取，客户只拿图 + 编号；
    // 扫完后拿授权状态里的 code + state 换会话，全程不弹浏览器。

    /** 申请一张微信专用码 */
    void requestWechatQrCode();
    /** 问一次这张微信码扫了没有（界面每 2 秒调一次） */
    void pollWechatQrStatus(const QString &qid);
    /** 微信那边授权完成：拿回调地址里的 code + state 换会话并登录 */
    void finishWechatQrLogin(const QString &redirectUrl);
    /** 放弃微信码（切回通用码时调）：停掉本地状态，服务端那张码自己会过期 */
    void cancelWechatQrCode();

    // ── 手机端：扫码后确认电脑登录 ──

    /**
     * @brief 扫到二维码后先核一下这张码是谁在登录
     *
     * 成功时服务端会把这张码标成「已扫码」，电脑端界面随之变成「请在手机上确认」。
     */
    void scanQrTicket(const QString &ticket);

    /**
     * @brief 手机上点「确认登录 / 取消」
     * @param approve true = 允许这台电脑登录；false = 拒绝（电脑端立刻收到「已取消」）
     */
    void answerQrTicket(const QString &ticket, bool approve);

    /** 拉取当前账号资料（进入页面 / 点刷新时调用） */
    void refreshProfile();

    /** 把入站答题通过成绩上报到论坛，记到当前账号上（点亮答题勋章，不再影响发帖资格） */
    void reportQuizPass(int score);

    /** 是否已通过入站答题（答题成绩仍会记在账号上，只用于勋章展示） */
    bool hasPassedQuiz() const;

    // ── 人机验证（滑块拼图） ──
    //
    // 论坛开了人机验证后，所有接口都要带令牌才放行。启动器拿不到 Cookie，
    // 所以走 X-Human-Token 请求头：通过一次之后令牌存本地，到期前不用再验。
    // 任何一个请求被服务端拦下来（403 + code=human_required），这里就会发
    // humanCheckRequired，界面弹验证框；通过后把被拦的请求原样重发一遍。

    /** 本地令牌还在有效期内，进社区时不用再验 */
    bool humanCheckSatisfied() const;

    /** 本地存的免验令牌（没有 / 过期就是空串） */
    QString humanCheckToken() const { return m_humanToken; }

    /** 最近一次请求被人机验证拦下来了（界面该弹验证框） */
    bool needsHumanCheck() const { return m_humanCheckPending; }

    /** 拉一道滑块验证题，成功后发 humanChallengeReady */
    void requestHumanChallenge();

    /**
     * @brief 查论坛当前还要不要人机验证、本机这份令牌还剩多久
     * @param onOk 成功回调：enabled=论坛是否开启了人机验证；verified=当前是否已通过；
     *             remaining=免验剩余秒数
     * @param onFail 失败回调（网络错误等）
     *
     * 走 /api/human/status（该接口不受人机验证门禁拦截），用于在真正发请求之前
     * 先把验证做掉（例如 AI 工作模式要用社区搜索时），避免干到一半被滑块卡住。
     */
    void fetchHumanCheckStatus(std::function<void(bool enabled, bool verified, int remaining)> onOk,
                               FailHandler onFail = nullptr);

    /**
     * @brief 交卷
     * @param challengeId 题号（humanChallengeReady 里的 id）
     * @param answer      拼图左边缘应该落到的位置（图片像素，不是屏幕像素）
     * @param durationMs  从按下到松手用了多少毫秒（拖得太快会被当成脚本）
     */
    void submitHumanCheck(const QString &challengeId, int answer, int durationMs);

    /** 丢掉本地令牌，下次请求会被服务端重新拦一次 */
    void clearHumanCheck();

    /**
     * @brief 用户没验直接关掉滑块：把被拦下的请求全部按「需要人机验证」回失败
     *
     * 不回失败的话那些请求就一直挂在那儿，页面会永远停在「正在连接论坛…」，
     * 看起来就像论坛连不上。
     */
    void abortHumanCheck();

    /** 修改昵称、邮箱、个人简介 */
    void updateProfile(const QString &displayName, const QString &bio, const QString &email);

    /** 往指定邮箱发送 6 位验证码（10 分钟内有效，60 秒后才能重发） */
    void sendEmailCode(const QString &email);

    /** 注册前发验证码：还没登录时也要能发，所以走注册专用的发码接口 */
    void sendRegisterEmailCode(const QString &email);

    /** 校验邮箱验证码：通过后绑定该邮箱并标记已验证 */
    void verifyEmailCode(const QString &email, const QString &code);

    /** 修改密码（成功后论坛会踢掉其它设备的登录） */
    void changePassword(const QString &currentPassword, const QString &newPassword);

    /** 上传头像（PNG / JPG / WebP / GIF） */
    void uploadAvatar(const QString &filePath);

    /** 删除头像，回到默认首字母头像 */
    void removeAvatar();

    /** 上传个人主页封面（PNG / JPG / WebP / GIF，建议 3:1 横图） */
    void uploadCover(const QString &filePath);

    /** 删除个人主页封面，回到主题色渐变横幅 */
    void removeCover();

    /**
     * 这类网络错误多半是抖动（连接被掐断、握手没成、超时），重新发一次通常就好了。
     * 社区页也用它判断要不要重试，所以放在公开接口里。
     */
    static bool isTransientNetworkError(int networkError);

    // ── 通用请求（页面拉列表用） ──
    void getJson(const QString &path, JsonHandler onOk, FailHandler onFail = nullptr);
    void sendJson(const QByteArray &method, const QString &path, const QJsonObject &body,
                  JsonHandler onOk, FailHandler onFail = nullptr);

signals:
    /** 账号信息变化（登录成功、资料更新、头像更新都会发） */
    void userChanged(const ForumUser &user);

    /** 令牌失效 / 被踢下线：界面应回到未登录状态 */
    void sessionExpired();

    /** 操作失败（登录失败、保存失败、网络不通等），message 可直接展示给用户 */
    void requestFailed(const QString &message, int httpStatus);

    /** 操作成功（保存资料、改密码等），message 可直接展示给用户 */
    void requestSucceeded(const QString &message);

    /** 邮箱验证码已发出，expiresIn 为有效期秒数（倒计时用） */
    void emailCodeSent(int expiresIn);

    /** 注册用的验证码已发出（和上面那条分开：登录卡和账号设置各有各的倒计时） */
    void registerEmailCodeSent(int expiresIn);

    /** 找回账号的验证码已发出，username 是该邮箱对应的账号名（可能为空） */
    void recoverEmailCodeSent(int expiresIn, const QString &username);

    /** 论坛的注册规矩：要不要填邮箱并验证 / 当前是否开放注册 */
    void registerPolicyChanged(bool emailRequired, bool registerOpen);

    /** 第三方登录方式列表（providers 里每项有 id / name / enabled） */
    void oauthProvidersChanged(const QJsonArray &providers);

    /** 设备码申请成功：界面该打开 verificationUrl，并把 userCode 显示给用户备用 */
    void oauthLoginStarted(const QString &provider, const QString &verificationUrl,
                           const QString &userCode, int expiresIn);

    /** 第三方授权完成，账号已登录（userChanged 也会跟着发） */
    void oauthLoginSucceeded(const ForumUser &user);

    /** 第三方登录失败 / 超时 / 取消，message 可直接展示 */
    void oauthLoginFailed(const QString &message);

    /**
     * @brief 第三方账号授权成功、但还没有对应的方块盒子账号
     *
     * 这时界面要进入新页面，让用户选「注册新账号」或「绑定现有账号」；
     * pendingToken 是服务端给这次授权的一次性凭据，提交时原样带回。
     */
    void oauthAccountRequired(const QString &provider, const QString &displayName,
                              const QString &avatar, const QString &username,
                              const QString &pendingToken);

    /** 注册新账号 / 绑定现有账号没成功，message 可直接展示在选账号的新页面上 */
    void oauthAccountActionFailed(const QString &message);

    // ── 微信专用码 ──

    /** 二维码到手：image 是 data URI，qid 用来轮询 */
    void wechatQrCodeReady(const QString &image, const QString &qid, int expiresIn);
    /** 二维码拿不到（论坛没配微信 / QuickAuth 打不开） */
    void wechatQrCodeFailed(const QString &message);
    /** 扫码状态：pending / scan / auth / reject */
    void wechatQrStatusChanged(const QString &state, const QString &redirectUrl);
    /** 微信扫码登录完成（userChanged 也会跟着发） */
    void wechatQrLoginSucceeded(const ForumUser &user);
    /** 微信扫码登录没完成 */
    void wechatQrLoginFailed(const QString &message);

    // ── 第三方账号绑定 ──

    /** 绑定清单到手：providers 是论坛开启的第三方方式，links 是当前账号已绑的 */
    void oauthLinksChanged(const QJsonArray &providers, const QJsonArray &links);

    /** 绑定申请成功：界面该打开 verificationUrl 让用户去授权 */
    void oauthBindStarted(const QString &provider, const QString &verificationUrl, int expiresIn);

    /** 第三方账号已绑到当前账号（绑定列表需要重新拉一次） */
    void oauthBindSucceeded(const QString &provider);

    /** 绑定失败 / 超时 / 被取消，message 可直接展示 */
    void oauthBindFailed(const QString &provider, const QString &message);

    // ── 手机扫码登录：电脑端 ──

    /**
     * @brief 二维码已拿到，界面该把它画出来
     * @param ticket    票据（轮询用，界面上不用显示）
     * @param scanUrl   编码进二维码的地址
     * @param expiresIn 有效期秒数（倒计时用）
     */
    /** 这张通用码被微信扫过：界面该换成微信专用码 */
    void qrLoginChannelWechat();

    void qrLoginStarted(const QString &ticket, const QString &scanUrl, int expiresIn);

    /**
     * @brief 扫码状态变化
     * @param status  pending（还没人扫）/ scanned（已扫码，等手机确认）/ expired（过期）
     * @param message 可直接展示的一句话；status 为 scanned 时是扫码人的昵称
     */
    void qrLoginStateChanged(const QString &status, const QString &message);

    /** 手机端确认完成，电脑端已登录（userChanged 也会跟着发） */
    void qrLoginSucceeded(const ForumUser &user);

    /** 扫码登录失败 / 被取消 / 二维码过期，message 可直接展示 */
    void qrLoginFailed(const QString &message);

    // ── 手机扫码登录：手机端 ──

    /**
     * @brief 这是一张有效的登录码，可以弹确认框了
     * @param ticket 票据
     * @param info   这张码的来历（device 电脑设备名、ip、expires_in 剩余秒数）
     */
    void qrTicketScanned(const QString &ticket, const QJsonObject &info);

    /** 手机端的确认 / 取消已提交，approved 表示这次是允许还是拒绝 */
    void qrTicketAnswered(const QString &ticket, bool approved);

    /** 扫码核验 / 提交确认失败，message 可直接展示（例如「二维码已过期」） */
    void qrTicketFailed(const QString &message);

    /** 未读通知数变化（资料刷新 / 通知标记已读后） */
    void unreadChanged(int unread);

    /** 有请求被人机验证拦下了：界面应该弹出滑块验证框 */
    void humanCheckRequired();

    /** 验证题到手，字段见服务端 /api/human/challenge（bg / piece_img / piece / id） */
    void humanChallengeReady(const QJsonObject &challenge);

    /** 验证通过：令牌已存好，之前被拦的请求会自动重发 */
    void humanCheckPassed();

    /** 验证没通过 / 出题失败，message 可直接展示给用户 */
    void humanCheckFailed(const QString &message);

private:
    /**
     * 一次请求的重发器：参数是第几次尝试（从 1 开始）。
     * 重试时要换一条新连接、并退回 HTTP/1.1，所以由工厂现建请求而不是复用旧的。
     */
    using RequestFactory = std::function<QNetworkReply *(int attempt)>;

    explicit ForumAccountService(QObject *parent = nullptr);
    ~ForumAccountService() override;

    /** 发认证类请求（登录 / 注册 / 找回），不带上一次的错误会话 */
    void postAuth(const QString &path, const QJsonObject &body,
                  const QString &successMessage = QString());

    /**
     * 认证请求的实际发送（attempt 为第几次尝试，失败后由自己调度重发）
     * @param successMessage 非空时用它作为成功提示（找回账号要单独说「密码已重设」）
     */
    void sendAuth(const QString &path, const QJsonObject &body, int attempt,
                  const QString &successMessage = QString());

    void prepareRequest(QNetworkRequest &request, bool withSession = true,
                        bool forceHttp1 = false) const;
    void handleReply(QNetworkReply *reply, JsonHandler onOk, FailHandler onFail,
                     const RequestFactory &retry = nullptr, int attempt = 1);

    /** 等一下重新发一次：先丢掉已经挂住的连接，再退到 HTTP/1.1 */
    void scheduleRetry(const RequestFactory &retry, JsonHandler onOk, FailHandler onFail,
                       int attempt);

    /** 网络层失败翻译成用户看得懂、也照着能处理的一句话 */
    QString networkFailureMessage(int networkError, const QString &detail, int attempts) const;

    /** 从 Set-Cookie 里取出 bbf_sid 令牌 */
    static QString cookieToken(QNetworkReply *reply);

    /** 解析错误响应体 {"error": "...", "code": "..."} */
    static QString errorMessage(const QByteArray &raw, QNetworkReply *reply);

    static ForumUser parseUser(const QJsonObject &object);

    void setUser(const ForumUser &user, bool cache = true);
    void saveSession(const QString &token);
    void clearSession();
    void loadCachedUser();

    /** 验证通过后把令牌和到期时间存进 QSettings */
    void saveHumanCheck(const QString &token, qint64 expiresAt);
    void loadHumanCheck();

    /** 验证通过后把攒下来的请求重发一遍 */
    void flushHumanCheckQueue();

    /** 从错误响应体里取 code 字段（human_required / expired / wrong ...） */
    static QString errorCode(const QByteArray &raw);

    /** 停掉设备码轮询并清掉本次登录状态 */
    void stopOAuthPolling();

    /**
     * @brief 记下这次设备码流程的参数，并立刻写进本地
     *
     * 手机端点开浏览器 / 微信之后，进程随时可能被系统回收；设备码只存内存的话，
     * 用户回来时软件是个全新的进程，那次授权就随进程一起没了。
     */
    void rememberDeviceCode(const QString &provider, const QString &deviceCode,
                            const QString &verificationUrl, int intervalMs, int expiresInSeconds);

    /** 把等待中的设备码流程写进本地（换进程还能接着等） */
    void persistPendingOAuth();

    /** 抹掉本地那次等待（取消 / 成功 / 失败 / 过期时调） */
    void clearPendingOAuth();

    /** 启动时把上次没等到的设备码流程接回来，接着轮询 */
    void restorePendingOAuth();

    /** 设备码流程失败收尾：按这次是登录还是绑定，把失败发到对应的信号上 */
    void failOAuth(const QString &message);

    /** 这次第三方授权没有对应账号：记下待办令牌和资料，通知界面进入新页面 */
    void beginOAuthAccountChoice(const QJsonObject &root, bool fromWechatQr);

    /** 新页面上注册 / 绑定成功：落地会话，并按来源发对应的登录成功信号 */
    void finishOAuthAccountChoice(const QJsonObject &root);

    /** 新页面上的注册 / 绑定请求失败 */
    void failOAuthAccountChoice(const QString &message, const QString &fallback);

    /** 轮询一次设备码状态；授权完成时在这里落地会话 */
    void pollOAuthStatus();

    /** 轮询一次二维码状态；手机端确认后在这里落地会话 */
    void pollQrLogin();

    /** 停掉二维码轮询并清掉本次扫码状态 */
    void stopQrPolling();

    /** 扫码登录的提示文案（失败原因翻译成用户能照着做的一句话） */
    void failQrLogin(const QString &message);

    QNetworkAccessManager *m_network = nullptr;
    QSettings *m_settings = nullptr;
    QString m_token;
    QString m_tokenBaseUrl;   ///< 令牌是在哪个论坛地址上换来的
    ForumUser m_user;
    int m_unreadCount = 0;    ///< /api/me 返回的未读通知数

    QString m_humanToken;          ///< 人机验证令牌（服务端签发的，到期作废）
    qint64 m_humanExpiresAt = 0;   ///< 令牌到期时间（秒级时间戳）
    QString m_humanTokenBaseUrl;   ///< 令牌是在哪个论坛地址上换来的
    bool m_humanCheckPending = false; ///< 有人机验证拦着没放行
    QVector<std::function<void()>> m_humanReplays; ///< 被拦下的请求，验证通过后重发

    // 第三方登录设备码轮询
    QTimer *m_oauthTimer = nullptr;    int m_oauthGeneration = 0;
    QString m_oauthProvider;
    QString m_oauthDeviceCode;
    QString m_oauthVerificationUrl;    ///< 授权页地址（重开软件后给「重新打开浏览器」用）
    qint64 m_oauthExpiresAtMs = 0;     ///< 设备码到期时间（毫秒级时间戳）
    int m_oauthIntervalMs = 3000;
    int m_oauthRemainingPolls = 0;
    bool m_oauthBusy = false;
    bool m_oauthBindMode = false;   ///< true = 这次设备码流程是「绑定」而不是登录
    bool m_oauthResumed = false;    ///< 这次等待是从上次进程里接过来的
    int m_oauthNetworkRetries = 0;
    // 第三方没有对应账号、停在「注册新账号 / 绑定现有账号」新页面时的状态
    QString m_oauthPendingToken;       ///< 这次授权的一次性待办令牌
    QString m_oauthPendingProvider;    ///< 第三方方式 id
    bool m_oauthPendingFromWechatQr = false; ///< true = 来自微信专用码换会话接口
    int m_oauthChoiceGeneration = 0;   ///< 连点 / 取消后作废旧的回调

    // 手机扫码登录（电脑端等手机扫 / 手机端扫完确认）
    QTimer *m_qrTimer = nullptr;
    QString m_qrTicket;          ///< 当前等待手机扫描的票据
    QString m_qrScanUrl;         ///< 编码进二维码的地址
    int m_qrRemainingPolls = 0;  ///< 还能轮询几次（票据到期就停）
    int m_qrNetworkRetries = 0;  ///< 轮询遇到网络抖动的连续重试次数
    bool m_qrBusy = false;       ///< 正在等待手机扫码
    bool m_qrScanned = false;    ///< 手机已经扫过（避免重复发「已扫码」）
    int m_wechatQrGeneration = 0; ///< 微信专用码：切来切去时作废旧回调
    bool m_qrWechatReported = false; ///< 这张通用码「被微信扫过」已经报过给界面
    int m_qrGeneration = 0;      ///< 连点重开时用它作废旧的回调
};
