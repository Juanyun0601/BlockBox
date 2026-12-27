/**
 * @file   HomePage.h
 * @brief  主页页面类声明
 * @author BlockBox Team
 * @date   2026-06-14
 */

#pragma once

#include <QDateTime>
#include <QLabel>
#include <QMap>
#include <QPoint>
#include <QPushButton>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include "utils/ForumLobbyService.h"

class PerfMonitorCard;
class PerformanceDetailDialog;
class UiDropIndicator;
class HardwareMonitor;
class RingGauge;
class AnalogClock;
class QVBoxLayout;
class FlowLayout;
class QLabel;
class QShowEvent;
class QHideEvent;
class QStackedWidget;
class Skin3DWidget;
class CarouselView;
class HomeSkinPanel;
class HomeAnnouncementBar;
class HomeFriendsPanel;
class HomeHotThreadsPanel;
struct InstanceFolderInfo;
struct HorizonInstance;

struct RecentPlayEntry
{
  QString name;           // 存档名称（LevelName）或服务器名称
  QString instanceName;   // 所属实例名（版本目录名）
  QString type;           // "服务器" or "存档"
  QString lastPlayed;     // 时间字符串（精确到分）
  QString version;        // 游戏版本
  QString loader;         // 加载器
  QString savePath;       // 存档目录完整路径
  QString instancePath;   // 所属实例（版本）路径
  QString iconPath;       // 存档图标路径（icon.png）
  QDateTime lastPlayedTime;  // 最后游玩时间（用于排序）
  bool pinned = false;    // 是否固定在最近游玩区域
  // 服务器专属字段
  QString serverAddress;  // 服务器地址
  quint16 serverPort = 25565;  // 服务器端口
};

class HomePage : public QWidget
{
  Q_OBJECT

public:
    /// 安卓启动游戏前调用：彻底释放 3D 皮肤预览的 GL 控件，
    /// 避免它的 OpenGL 上下文和游戏进程内的 GL 上下文互相踩踏（真机会 SIGSEGV）。
    void releaseSkinGlPreview();
public:
  explicit HomePage(QWidget *parent = nullptr);
  ~HomePage();

  // 刷新最近游玩区域（游戏启动后调用）
  void refreshRecentPlays();

public slots:
  /** 顶栏刷新：重新拉取好友与联机大厅房间，并刷新最近游玩 / 实例列表 */
  void refresh();

  // 切换游戏版本模式（Java版 / 基岩版），重建「资源下载」快捷入口卡片
  void setBedrockMode(bool bedrock);

  /** 切换 Rust 版模式：快捷入口、最近游玩与启动面板换成 Rust 版入口 */
  void setRustMode(bool rust);
  bool isRustMode() const { return m_rustMode; }

  /** 同步当前实例名（MainWindow 在切换/恢复实例时推送），经典模式面板显示用 */
  void setCurrentInstanceName(const QString &name);

  /** 设置页改完「首页轮播图」后调用：重新读取列表并只重建左侧轮播 */
  void reloadCarouselImages();

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void hideEvent(QHideEvent *event) override;

signals:
  /** 首页封面图被改动（下载完预设图 / 导入了自己的风景图）：设置页据此刷新轮播图卡片 */
  void carouselImagesChanged();
  // Quick link signals (Section 2)
  void installNewInstanceClicked();
  void downloadModpackClicked();
  void importModpackClicked();
  void modsClicked();
  void datapacksClicked();
  void resourcepacksClicked();
  void shadersClicked();
  void worldsClicked();
  // 基岩版快捷入口信号（仅基岩版模式使用）
  void installVersionClicked();      // 安装新实例
  void bedrockResourcepacksClicked(); // 资源包（基岩）
  void texturesClicked();            // 材质包
  void bedrockWorldsClicked();       // 地图
  void scriptsClicked();             // 脚本
  // Rust 版快捷入口信号（仅 Rust 版模式使用）
  void rustInstallVersionRequested();   // 安装新实例（运行时 / 版本 / 准备资源）
  void rustModpackDownloadRequested();  // 下载整合包
  void rustModpackImportRequested();    // 导入整合包
  void rustModsRequested();             // 模组
  void rustResourcepacksRequested();    // 资源包
  void rustShadersRequested();          // 光影包
  void rustDatapacksRequested();        // 数据包
  // Rust 版实例卡片（最近游玩位置展示 Rust 实例）
  void rustInstanceLaunchRequested(const QString &instanceId);
  void rustInstancesRequested();
  void rustInstanceHealthCheckRequested(const QString &instanceId);
  void rustInstanceLogsRequested(const QString &instanceId);
  void rustInstanceSavesRequested(const QString &instanceId);
  void rustInstanceFolderRequested(const QString &instanceId);
  // Recent play signals (Section 3)
  void recentPlayLaunchClicked(const QString &name);
  void recentPlaySettingsClicked(const QString &name);
  void recentPlayInstanceSettingsClicked(const QString &name);
  void recentPlayOpenFolderClicked(const QString &savePath);
  void recentPlayCopyNameClicked(const QString &name);
  // 复制所属实例路径（右键菜单「复制 → 实例路径」）
  void recentPlayCopyPathClicked(const QString &path);
  /** 请求快捷启动并直接进入指定存档 */
  void recentPlayQuickLaunchClicked(const QString &saveName, const QString &instancePath);
  /** 请求快捷启动并自动连接到指定服务器 */
  void recentPlayQuickLaunchServerClicked(const QString &address, quint16 port, const QString &instancePath);
  /** 请求打开服务器管理（实例管理页服务器标签页） */
  void recentPlayServerSettingsClicked(const QString &instancePath);
  // 我的实例卡片
  /** 请求启动指定实例（instancePath 为版本目录完整路径） */
  void instanceLaunchRequested(const QString &instancePath);
  /** 请求打开指定实例的管理页 */
  void instanceManageRequested(const QString &instancePath);
  // 小卡片快捷跳转
  /** 请求打开账号管理页 */
  void accountManageRequested();
  /** 首页「添加首个账户」：直接打开添加账户页 */
  void addFirstAccountRequested();
  /** 请求打开 AI 助手页 */
  void aiChatRequested();
  /** 请求打开搜索页 */
  void searchRequested();
  /** 请求打开内置「官方新闻」列表页 */
  void newsPageRequested();
  /** 请求打开任务列表页（下载任务） */
  void taskListRequested();
  // 经典模式皮肤面板快捷操作
  /** 请求启动当前实例（无实例时主窗口会引导去实例选择页） */
  void launchRequested();
  /** 请求打开实例选择页 */
  void instanceSelectRequested();
  /** 请求打开当前实例的设置 */
  void instanceSettingsRequested();

  // 首页好友栏（最近游玩下方）
  /** 点击好友卡片：打开与该好友的私信页 */
  void friendChatRequested(int userId);
  /** 点击好友卡片上的「一起玩」：加入该好友正在开放的联机房间 */
  void friendRoomJoinRequested(const ForumLobbyRoom &room);
  /** 好友栏未登录空态：打开论坛账号登录 */
  void friendPanelLoginRequested();
  /** 好友栏「查看全部」/「去添加好友」：打开好友与私信页 */
  void friendPanelOpenRequested();

  // 首页论坛热门帖栏（好友栏下方）
  /** 点击帖子卡片：打开该帖子的论坛详情页 */
  void forumHotThreadOpenRequested(int threadId);
  /** 热门帖栏「查看全部」/「去社区」：打开社区论坛页 */
  void forumHotThreadsViewAllRequested();

private:
  void initUI();
  void loadPictures();
  // 触发后台扫描最近游玩（完成后自动重建卡片）
  void loadRecentPlays();
  // 后台线程：遍历实例目录并解析存档信息，不触碰界面
  static QVector<RecentPlayEntry> scanRecentPlays(const QList<InstanceFolderInfo> &folders,
                                                   const QStringList &pinnedKeys);
  void loadInstances();

  // 首页布局（默认）
  void rebuildContent();
  QWidget* sectionWidget(const QString &type);
  /** 界面编辑：在大卡片或卡内小按钮上点选（统一从全局事件过滤器进来） */
  bool handleEditMouseEvent(QObject *watched, QEvent *event);
  void applyEditSelection();
  /** 编辑模式开关：显示/隐藏每张大卡片右上角的「调整」按钮 */
  void updateEditHandles();
  /** 开始拖拽当前按住的首页卡片 / 卡内小按钮 */
  void startEditDrag();
  /** 编辑模式下首页内容区的拖拽落点（大卡片排序 / 卡内小按钮排序） */
  bool handleHomeDrop(QEvent *event);
  /** 当前版本「资源下载」小按钮的排序 key（quicklinks/java 等） */
  QString quickLinksOrderKey() const;

  // Section 1: Carousel（轮播 + 右侧当前皮肤预览面板）
  QWidget* createCarouselSection();
  QWidget* createSkinPanel();
  /** 依据账户列表切换皮肤模型 / 「添加首个账户」空态，并同步加载当前皮肤 */
  void refreshSkinPanel();
  CarouselView *m_carouselView;     // 自绘轮播视图（圆角+描边，双层滑动切换）
  QWidget *m_carouselEmpty;         // 一张封面图都没有时的空态（下载预设图 / 导入风景图）
  QLabel *m_carouselEmptyProgress;  // 空态里的下载进度文字
  QPushButton *m_carouselEmptyDownloadBtn;  // 空态里的「下载预设图」按钮
  QVector<QPushButton*> m_carouselDots;
  QTimer *m_carouselTimer;
  QStringList m_carouselPaths;      // 当前实际展示的图片（自定义优先，其次已下载的预设封面）
  int m_currentCarouselIndex;
  void updateCarousel();
  void setCarouselIndex(int index);
  void updateCarouselHeight();

  void rebuildCarouselSection();      // 只重建左侧轮播，右侧皮肤面板/公告栏保持不动
  void clearCarouselWidget();         // 拆掉旧的轮播视图、指示点与定时器
  void buildCarouselWidget();         // 按当前 m_carouselPaths 生成轮播视图
  void buildCarouselEmptyState();     // 没有封面图时的引导卡：下载预设图 / 导入风景图
  void updateCarouselEmptyProgress(int done, int total);  // 刷新空态里的下载进度
  void importCarouselImages();        // 空态里「导入风景图」：选图导入并立即播放
  QWidget *m_carouselHost = nullptr;          // 轮播区的独立容器（放在皮肤面板左侧）
  QVBoxLayout *m_carouselHostLayout = nullptr;
  // 公告栏（封面图 + 皮肤模型下方，内容来自官网 announcement.json）
  HomeAnnouncementBar *m_announcementBar = nullptr;
  // 轮播右侧皮肤面板
  HomeSkinPanel *m_skinPanel = nullptr;
  Skin3DWidget *m_skin3D = nullptr;
  QPushButton *m_skinAddBtn = nullptr;
  // 皮肤面板「默认 / 经典」模式切换（选择持久化，重启后生效）
  QStackedWidget *m_skinPageStack = nullptr;  // 0=默认（3D 预览/空态） 1=经典
  QPushButton *m_modeDefaultBtn = nullptr;
  QPushButton *m_modeClassicBtn = nullptr;
  QWidget *m_skinModeRow = nullptr;   // 底部「默认 / 经典」切换条（Rust 版模式下隐藏）
  QString m_skinPanelMode = QStringLiteral("default");   // "default" / "classic"
  void loadSkinPanelMode();                              // 启动时读取持久化的选择
  void setSkinPanelMode(const QString &mode);            // 切换并持久化
  void applySkinPanelMode();                             // 按当前模式切换面板内容
  // 经典模式面板内容：头像 / 账户名 / 启动游戏 / 实例图标行 / 当前实例名
  QWidget* createClassicSkinPage();
  void refreshClassicPage();
  void refreshClassicIcons();
  void refreshModeSwitchIcons();
  static QPixmap roundedPixmap(const QPixmap &src, int radius);
  QWidget *m_classicPage = nullptr;
  QLabel *m_classicAvatar = nullptr;
  QLabel *m_classicName = nullptr;
  QPushButton *m_classicLaunchBtn = nullptr;
  QPushButton *m_classicSelectBtn = nullptr;
  QPushButton *m_classicSettingsBtn = nullptr;
  QLabel *m_classicInstanceName = nullptr;
  QString m_homeInstanceName;                 // 当前实例名（MainWindow 同步推送）

  // Section 2: Quick Links
  QWidget* createQuickLinksSection();
  QWidget* createQuickLinkCard(const QString &iconPath, const QString &label, const char *signal);
  void rebuildQuickLinksContent();
  QWidget *m_quickLinksContainer;   // 「资源下载」快捷入口容器，用于模式切换时重建
  FlowLayout *m_quickLinksLayout;
  bool m_bedrockMode = false;       // 当前是否为基岩版模式

  // Section 3: Recent Plays
  QWidget* createRecentPlaysSection();
  void rebuildRecentPlaysContent();
  void scheduleRecentPlaysRebuild();   // 延迟合并的重建（避免在布局激活过程中改布局）
  void reloadRecentPlaysIfChanged();   // 重新扫描数据，仅在内容变化时强制重建
  QWidget* buildRecentPlayCard(const RecentPlayEntry &entry, QWidget *parent, int cardWidth);
  /** 最近游玩卡片右键 / 「更多」按钮共用的菜单 */
  void showRecentPlayMenu(const RecentPlayEntry &entry, const QPoint &globalPos);
  int calculateRecentPlayCardWidth() const;
  /** 一行能摆几张最近游玩卡片（与好友 / 热门帖同一套列宽规则） */
  int calculateRecentPlayColumnCount() const;
  QVector<RecentPlayEntry> m_recentPlays;
  QWidget *m_recentPlaysContainer;  // 最近游玩区域的容器，用于刷新时替换内容
  FlowLayout *m_recentPlaysLayout;  // 最近游玩区域的布局（横排卡片，一行按宽度摆满）
  bool m_recentPlaysResizing = false;  // 防止 resize 时递归重建
  bool m_recentPlaysRebuildPending = false;  // 已有延迟重建排队（合并连续 resize）
  bool m_recentPlaysRefreshPending = false;  // 已有延迟数据刷新排队
  bool m_recentPlaysForceRebuild = false;    // 数据有变化，下次重建不可跳过
  bool m_recentPlaysScanPending = false;     // 后台扫描进行中（防止重复触发）
  int m_recentPlaysBuiltWidth = -1;          // 上次重建使用的卡片宽度
  int m_recentPlaysBuiltCount = -1;          // 上次重建的卡片数量
  // 最近游玩固定（置顶）功能
  static QString recentPlayKey(const RecentPlayEntry &entry); // 稳定的记录标识
  void toggleRecentPlayPin(const QString &key);              // 固定/取消固定
  void sortRecentPlays();                                    // 固定置顶后按时间降序
  QStringList m_pinnedRecentKeys;                            // 已固定的记录标识（持久化）

  // Rust 版：最近游玩位置改为展示 Rust 实例卡片
  void rebuildRustInstanceContent();
  QWidget* buildRustInstanceCard(const HorizonInstance &inst, QWidget *parent, int cardWidth);
  QString m_rustBuiltSignature;   // 上次重建时的实例数据指纹（没变就不重建，避免布局反复跳）
  bool m_rustMode = false;

  // Section 3.1: Friends（最近游玩下方的好友栏）
  QWidget* createFriendsSection();
  HomeFriendsPanel *m_friendsPanel = nullptr;

  // Section 3.2: Hot Threads（好友栏下方的论坛热门帖栏）
  QWidget* createHotThreadsSection();
  HomeHotThreadsPanel *m_hotThreadsPanel = nullptr;

  // Section 4: Websites
  QWidget* createWebsitesSection();
  void rebuildWebsitesContent();
  QWidget* createWebsiteCard(const QString &name, const QString &url,
                             const QString &id, const QString &key);
  QWidget *m_websitesContainer = nullptr;
  FlowLayout *m_websitesLayout = nullptr;

  // Section 5: Performance
  QWidget* createPerformanceSection();
  QVector<PerfMonitorCard*> m_perfCards;
  HardwareMonitor *m_hardwareMonitor;
  bool m_perfMonitorStarted = false;  // 硬件采样是否已启动（延迟到首页显示后）
  void refreshPerformanceData();
  void showPerformanceDetail(const QString &cardName);
  PerformanceDetailDialog *m_perfDetailDialog;

  // Section 6: Instances（我的实例）
  QWidget* createInstancesSection();
  void rebuildInstancesContent();
  QVector<RecentPlayEntry> m_instances;
  // 区块是懒创建的：卡片布局里没有「我的实例」时这两个指针保持空，
  // 刷新时 rebuildInstancesContent 直接跳过（未初始化时会被当成野指针）。
  QWidget *m_instancesContainer = nullptr;
  FlowLayout *m_instancesLayout = nullptr;

  // 更多卡片（大小不一）
  QWidget* createClockSection();     // 时钟（小）
  QWidget* createAccountSection();   // 账号（小）
  QWidget* createAiSection();        // AI 助手（小）
  QWidget* createSearchSection();    // 快捷搜索（小）
  QWidget* createNewsSection();      // 官方新闻（中）
  QWidget* createDownloadsSection(); // 下载任务（中）
  QWidget* createSystemSection();    // 系统信息（中）
  // 官方新闻：数据来自 NewsFeed，卡片按容器宽度重排
  void rebuildNewsContent();
  void updateNewsStatus();
  void scheduleNewsRebuild();
  int calculateNewsCardWidth() const;
  QWidget *m_newsContainer = nullptr;
  FlowLayout *m_newsLayout = nullptr;
  QLabel *m_newsStatusLabel = nullptr;
  QPushButton *m_newsRefreshBtn = nullptr;
  int m_newsBuiltWidth = -1;      // 上次构建使用的卡片宽度
  bool m_newsRebuildPending = false;  // 已有延迟重建排队（合并连续 resize）
  void rebuildDownloadsContent();
  QWidget *m_downloadsContainer = nullptr;
  FlowLayout *m_downloadsLayout = nullptr;
  QTimer *m_clockTimer = nullptr;
  QLabel *m_clockTimeLabel = nullptr;
  QLabel *m_clockDateLabel = nullptr;
  AnalogClock *m_clockAnalog = nullptr;
  HardwareMonitor *m_systemMonitor = nullptr;
  RingGauge *m_sysDiskRing = nullptr;
  RingGauge *m_sysMemRing = nullptr;
  QLabel *m_sysDiskLabel = nullptr;
  QLabel *m_sysMemLabel = nullptr;

  // 布局骨架
  QVBoxLayout *m_mainLayout = nullptr;         // 顶层布局
  QWidget *m_contentArea = nullptr;            // 默认模式内容容器（带 24px 边距）
  QVBoxLayout *m_contentLayout = nullptr;
  QMap<QString, QWidget*> m_sectionWidgets;    // 卡片类型 → 已构建的区块控件（缓存复用）
  QPointer<QWidget> m_editHighlightWidget;      // 编辑模式下当前高亮的首页元素

  // 编辑模式拖拽排序
  UiDropIndicator *m_dropIndicator = nullptr;
  QPointer<QWidget> m_editPressTarget;
  QPoint m_editPressGlobalPos;
  QString m_editPressKind;
  QString m_editPressId;
  QString m_editPressParent;

  // 辅助方法：格式化相对时间
  QString formatRelativeTime(const QDateTime &time) const;
};

