/**
 * @file   HomePage.cpp
 * @brief  主页页面实现
 * @author BlockBox Team
 * @date   2026-06-14
 */

#include "HomePage.h"
#include "components/AppMessageBox.h"
#include "components/MasonryContentCard.h"
#include "components/OutlinedLabel.h"
#include "components/HomeDataVisuals.h"
#include "components/HomeFriendsPanel.h"
#include "components/HomeHotThreadsPanel.h"
#include "components/NewsCard.h"
#include "components/NewsDetailDialog.h"
#include "components/Skin3DWidget.h"
#include "components/HomeAnnouncementBar.h"
#include "utils/DownloadTaskManager.h"
#include "utils/DownloadUtils.h"
#include "utils/SkinDownloader.h"
#include "utils/SystemInfo.h"
#include "utils/mod/ModData.h"
#include "utils/news/NewsFeed.h"
#include "utils/news/AnnouncementFeed.h"

#include <algorithm>
#include <QAction>
#include <QAbstractAnimation>
#include <QApplication>
#include <QButtonGroup>
#include <QClipboard>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QDirIterator>
#include <QEvent>
#include <QEasingCurve>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QFutureWatcher>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonArray>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressBar>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSet>
#include <QShowEvent>
#include <QStackedWidget>
#include <QStorageInfo>
#include <QStyle>
#include <QUrl>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QtConcurrent>

#include "components/PerfMonitorCard.h"
#include "components/PerformanceDetailDialog.h"
#include "layouts/FlowLayout.h"
#include "utils/HomeCarouselStore.h"
#include "utils/HomePresetCovers.h"
#include "utils/SettingsManager.h"
#include "utils/UiDragDrop.h"
#include "utils/UiLayoutStore.h"
#include "utils/SystemTools.h"
#include "utils/UiMetrics.h"
#include "utils/CommandAssistant/LevelDatReader.h"
#include "utils/HardwareMonitor.h"
#include "utils/IconHelper.h"
#include "utils/QuickLaunchManager.h"
#include "utils/ThemeManager.h"
#include "utils/horizon/HorizonInstanceManager.h"
#include "utils/horizon/HorizonPaths.h"
#include "utils/horizon/HorizonSession.h"

// 首页区块类型标识
namespace HomeCardType {
inline const QString Carousel    = QStringLiteral("carousel");    // 轮播图
inline const QString QuickLinks  = QStringLiteral("quicklinks");  // 快捷入口
inline const QString Recent      = QStringLiteral("recent");      // 最近游玩
inline const QString Friends     = QStringLiteral("friends");     // 好友栏
inline const QString HotThreads  = QStringLiteral("hotthreads");  // 论坛热门帖
inline const QString Websites    = QStringLiteral("websites");    // 常用网站
inline const QString Instances   = QStringLiteral("instances");   // 我的实例
inline const QString Performance = QStringLiteral("performance"); // 性能监控
inline const QString Clock       = QStringLiteral("clock");       // 时钟
inline const QString Account     = QStringLiteral("account");     // 账号
inline const QString Ai          = QStringLiteral("ai");          // AI 助手
inline const QString Search      = QStringLiteral("search");      // 快捷搜索
inline const QString News        = QStringLiteral("news");        // 公告
inline const QString Downloads   = QStringLiteral("downloads");   // 下载任务
inline const QString System      = QStringLiteral("system");      // 系统信息
}

// 比较两条最近游玩记录的展示相关字段（用于判断扫描结果是否变化）
static bool sameRecentPlayEntry(const RecentPlayEntry &a, const RecentPlayEntry &b)
{
  return a.name == b.name
      && a.instanceName == b.instanceName
      && a.type == b.type
      && a.lastPlayed == b.lastPlayed
      && a.version == b.version
      && a.loader == b.loader
      && a.savePath == b.savePath
      && a.instancePath == b.instancePath
      && a.iconPath == b.iconPath
      && a.serverAddress == b.serverAddress
      && a.serverPort == b.serverPort
      && a.pinned == b.pinned;
}

static bool sameRecentPlayList(const QVector<RecentPlayEntry> &a, const QVector<RecentPlayEntry> &b)
{
  if (a.size() != b.size())
    return false;
  for (int i = 0; i < a.size(); ++i)
  {
    if (!sameRecentPlayEntry(a[i], b[i]))
      return false;
  }
  return true;
}

// ============================================================================
// 轮播/皮肤面板自绘辅助（圆角包裹 + 描边）
// ============================================================================

// 轮播与皮肤面板统一使用的圆角半径（与最近游玩卡片 16px 对齐）
static constexpr qreal kHeroRadius = 16.0;
// 轮播右侧皮肤预览面板固定宽度 / 与轮播的间距
static constexpr int kSkinPanelWidth = 220;
static constexpr int kHeroSpacing = 16;
// 皮肤面板底部「默认/经典」切换条中心距面板底部的距离（32px 高的一半 + 3px 外边距 + 1px 描边内缩），
// 轮播指示点浮层据此对齐到同一水平线
static constexpr int kSkinModeSwitchCenterOffset = 20;
// 轮播指示点浮层：胶囊高 16px、指示点 5px，底部留白由上面这一行中心位置反推
static constexpr int kCarouselDotsPillHeight = 16;
static constexpr int kCarouselDotSize = 5;
static constexpr int kCarouselDotsBottomGap =
    kSkinModeSwitchCenterOffset - kCarouselDotsPillHeight / 2;

// 主题卡片底色（与 style.qss 中 @BG_CARD@ 的取值保持一致）
static QColor homeCardBackgroundColor()
{
  switch (ThemeManager::instance()->currentTheme())
  {
  case ThemeManager::LightTheme: return QColor("#ffffff");
  case ThemeManager::DarkTheme:  return QColor("#2d2d2d");
  default:                       return QColor("#333333");
  }
}

// 主题卡片描边色（与 style.qss 中 @BORDER@ 的取值保持一致，
// 而非 currentBorderColor()——后者是可自定义的边框色，与 QSS 卡片描边不同源）
static QColor homeCardBorderColor()
{
  switch (ThemeManager::instance()->currentTheme())
  {
  case ThemeManager::LightTheme: return QColor("#e8eaed");
  case ThemeManager::DarkTheme:  return QColor("#3a3a3a");
  default:                       return QColor("#404040");
  }
}

// 主题次级文字色（与 style.qss 中 @TEXT_TERTIARY@ 的取值保持一致）
static QColor homeTextTertiaryColor()
{
  switch (ThemeManager::instance()->currentTheme())
  {
  case ThemeManager::LightTheme: return QColor("#888888");
  default:                       return QColor("#808080");
  }
}

// 皮肤预览背景：卡片底色 50% 透明，透出页面背景
static QColor homeCardPreviewColor()
{
  QColor c = homeCardBackgroundColor();
  c.setAlpha(128);
  return c;
}

/**
 * @brief 自绘轮播视图：圆角裁剪 + 1px 描边，双层图片向左滑动切换
 *
 * 替代旧的 QLabel 叠加方案：QLabel 使用 QSS 圆角无法裁剪位图内容，
 * 滑动过程中圆角/描边也无法随内容保持。改为整体自绘后，
 * 圆角、描边、封面裁剪（等比放大居中裁满，不再拉伸变形）一次完成。
 */
class CarouselView : public QWidget
{
public:
  explicit CarouselView(QWidget *parent = nullptr)
    : QWidget(parent)
  {
    setObjectName("carouselStack");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(700);
    m_anim->setEasingCurve(QEasingCurve::InOutCubic);
    QObject::connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v)
    {
      m_progress = v.toReal();
      update();
    });
    QObject::connect(m_anim, &QVariantAnimation::finished, this, [this]()
    {
      commitNext();
      update();
    });
  }

  /** 是否已显示图片（首张用非动画直显判断） */
  bool hasPixmap() const { return !m_currentSrc.isNull(); }

  /** 直接显示图片（无动画），用于首张 */
  void setPixmapInstant(const QPixmap &pm)
  {
    stopAnimation();
    m_currentSrc = pm;
    m_current = scaleCover(pm);
    update();
  }

  /** 滑动切换到新图；动画进行中会先瞬间落到终点再重新开始 */
  void slideTo(const QPixmap &pm)
  {
    if (pm.isNull())
      return;
    if (stopAnimation())
      update();
    m_nextSrc = pm;
    m_next = scaleCover(pm);
    m_progress = 0.0;
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->start();
    update();
  }

protected:
  void resizeEvent(QResizeEvent *event) override
  {
    QWidget::resizeEvent(event);
    // 尺寸变化后按新尺寸重新 cover 缩放，避免缓存图与视口比例不符
    m_current = scaleCover(m_currentSrc);
    m_next = scaleCover(m_nextSrc);
    update();
  }

  void paintEvent(QPaintEvent *) override
  {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    QRectF r = rect();
    QPainterPath clip;
    clip.addRoundedRect(r, kHeroRadius, kHeroRadius);
    p.setClipPath(clip);

    // 底色兜底（图片未铺满或尚未加载时）
    p.fillPath(clip, homeCardBackgroundColor());

    if (!m_next.isNull() && m_anim->state() == QAbstractAnimation::Running)
    {
      // 旧图向左滑出，新图自右滑入
      drawLayer(p, m_current, -m_progress * width(), width(), height());
      drawLayer(p, m_next, (1.0 - m_progress) * width(), width(), height());
    }
    else if (!m_current.isNull())
    {
      drawLayer(p, m_current, 0, width(), height());
    }

    p.setClipping(false);
    p.setPen(QPen(homeCardBorderColor(), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), kHeroRadius, kHeroRadius);
  }

private:
  /** 提交滑动中的新图为当前图 */
  void commitNext()
  {
    if (!m_nextSrc.isNull())
    {
      m_current = m_next;
      m_currentSrc = m_nextSrc;
      m_next = QPixmap();
      m_nextSrc = QPixmap();
    }
    m_progress = 0.0;
  }

  /** 停止进行中的动画并提交终点；返回 true 表示确实有动画被停止 */
  bool stopAnimation()
  {
    if (m_anim->state() != QAbstractAnimation::Running)
      return false;
    m_anim->stop();   // 提前 stop 不会触发 finished，需手动提交
    commitNext();
    return true;
  }

  /** 等比放大居中裁满视口（cover），缓存为与视口同尺寸的位图 */
  QPixmap scaleCover(const QPixmap &src) const
  {
    if (src.isNull() || width() <= 0 || height() <= 0)
      return QPixmap();
    const qreal dpr = devicePixelRatioF();
    QPixmap out = src.scaled(int(width() * dpr), int(height() * dpr),
                             Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    out.setDevicePixelRatio(dpr);
    return out;
  }

  static void drawLayer(QPainter &p, const QPixmap &pm, qreal dx, qreal w, qreal h)
  {
    if (pm.isNull())
      return;
    const qreal dpr = pm.devicePixelRatio() > 0 ? pm.devicePixelRatio() : 1.0;
    const qreal lw = pm.width() / dpr;
    const qreal lh = pm.height() / dpr;
    // 居中绘制（cover 缩放后至少一边与视口同宽）
    p.drawPixmap(QPointF(dx - (lw - w) / 2.0, -(lh - h) / 2.0), pm);
  }

  QVariantAnimation *m_anim = nullptr;
  QPixmap m_currentSrc;   // 当前图原图（resize 时重缩放用）
  QPixmap m_current;      // 当前图 cover 缩放缓存
  QPixmap m_nextSrc;      // 滑入图原图
  QPixmap m_next;         // 滑入图 cover 缩放缓存
  qreal m_progress = 0.0; // 滑动进度 0~1
};

/** 皮肤面板描边叠层：绘制在 GL 控件之上，保证 1px 描边不被子控件覆盖 */
class HomeSkinBorderOverlay : public QWidget
{
public:
  explicit HomeSkinBorderOverlay(QWidget *parent) : QWidget(parent)
  {
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_TranslucentBackground);
  }

protected:
  void paintEvent(QPaintEvent *) override
  {
    // 退出/销毁过程中不要再画：真机崩溃报告里出现过「进程正在收尾时
    // 仍被要求重绘」导致的 SIGSEGV（QBrush 内部空指针），这里直接跳过。
    if (qApp && qApp->closingDown()) {
      return;
    }
    QPainter p(this);
    if (!p.isActive()) {
      return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(homeCardBorderColor(), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), kHeroRadius, kHeroRadius);
  }
};

/**
 * @brief 轮播右侧皮肤面板：卡片底色自绘 + 顶部描边叠层
 *
 * 内容子控件（3D 皮肤预览 / 添加账户空态）由外部放入 contentLayout，
 * 面板负责圆角底色与描边的视觉包裹。
 * 展示 3D 预览时可关闭底色填充（setFillEnabled），
 * 让 50% 透明的 GL 背景直接透出页面背景。
 */
class HomeSkinPanel : public QWidget
{
public:
  QVBoxLayout *contentLayout = nullptr;

  explicit HomeSkinPanel(QWidget *parent = nullptr) : QWidget(parent)
  {
    setObjectName("homeSkinPanel");
    contentLayout = new QVBoxLayout(this);
    contentLayout->setContentsMargins(1, 1, 1, 1);   // 内缩 1px，露出描边
    contentLayout->setSpacing(0);
    m_overlay = new HomeSkinBorderOverlay(this);
  }

  /** 内容子控件加入后调用，确保描边叠层位于最上层 */
  void finalizeOverlay()
  {
    m_overlay->raise();
    m_overlay->setGeometry(rect());
  }

  /** 是否绘制卡片底色（空态开启；展示 50% 透明预览时关闭，避免叠加后不透） */
  void setFillEnabled(bool enabled)
  {
    if (m_fill == enabled)
      return;
    m_fill = enabled;
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override
  {
    if (!m_fill)
      return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.addRoundedRect(rect(), kHeroRadius, kHeroRadius);
    p.fillPath(path, homeCardBackgroundColor());
  }

  void resizeEvent(QResizeEvent *event) override
  {
    QWidget::resizeEvent(event);
    m_overlay->setGeometry(rect());
    m_overlay->raise();
    m_overlay->update();
  }

private:
  HomeSkinBorderOverlay *m_overlay = nullptr;
  bool m_fill = true;
};

// ============================================================================
// 构造 / 析构
// ============================================================================

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
    , m_carouselView(nullptr)
    , m_carouselEmpty(nullptr)
    , m_carouselEmptyProgress(nullptr)
    , m_carouselEmptyDownloadBtn(nullptr)
    , m_carouselTimer(nullptr)
    , m_currentCarouselIndex(0)
    , m_recentPlaysContainer(nullptr)
    , m_recentPlaysLayout(nullptr)
    , m_hardwareMonitor(nullptr)
    , m_perfDetailDialog(nullptr)
{
  setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  setMinimumWidth(0);
  loadPictures();
  // 最近游玩记录改为后台线程异步扫描（见 loadRecentPlays），
  // 「我的实例」区块仅在首次创建时才加载（见 createInstancesSection）
  loadSkinPanelMode();
  initUI();

  // 账户列表变化（添加/删除/切换默认）时刷新皮肤面板
  connect(SettingsManager::instance(), &SettingsManager::accountsChanged,
          this, &HomePage::refreshSkinPanel);
  // 正版/第三方账户皮肤异步下载完成后同步预览
  connect(SkinDownloader::instance(), &SkinDownloader::skinLoaded, this,
          [this](const QImage &texture)
  {
    if (m_skin3D && m_skin3D->isVisible() && !texture.isNull())
      m_skin3D->setSkin(texture);
    // 经典模式头像跟随皮肤下载完成更新
    refreshClassicPage();
  });
  // Rust 版：实例增删改 / 账号切换后同步首页卡片与启动面板
  connect(HorizonInstanceManager::instance(), &HorizonInstanceManager::changed, this, [this]()
  {
    if (!m_rustMode)
      return;
    m_recentPlaysForceRebuild = true;
    rebuildRecentPlaysContent();
    refreshClassicPage();
  });
  connect(HorizonSession::instance(), &HorizonSession::accountChanged, this, [this]()
  {
    if (m_rustMode)
      refreshClassicPage();
  });
  // 主题切换：同步 3D 预览底色，轮播/面板描边取主题色重绘即可
  connect(ThemeManager::instance(), &ThemeManager::themeChanged, this, [this]()
  {
    if (m_skin3D)
      m_skin3D->setBackgroundColor(homeCardPreviewColor());
    if (m_skinPanel)
      m_skinPanel->update();
    if (m_carouselView)
      m_carouselView->update();
    // 经典模式图标按新主题色重新着色
    refreshClassicIcons();
    refreshModeSwitchIcons();
  });

  // 预设封面图下载（首页空态的「下载预设图」）：进度更新空态文字，下完直接开始轮播
  HomePresetCovers *covers = HomePresetCovers::instance();
  connect(covers, &HomePresetCovers::progressChanged, this,
          [this](int done, int total) { updateCarouselEmptyProgress(done, total); });
  connect(covers, &HomePresetCovers::finished, this, [this](const QStringList &)
  {
    m_carouselPaths = HomePresetCovers::localFiles();
    rebuildCarouselSection();
    emit carouselImagesChanged();
  });
  connect(covers, &HomePresetCovers::failed, this, [this](const QString &error)
  {
    // 失败时把按钮恢复可点，进度文字换成失败原因（不弹窗，避免刚打开首页就被打断）
    if (m_carouselEmptyDownloadBtn)
      m_carouselEmptyDownloadBtn->setEnabled(true);
    if (m_carouselEmptyProgress)
    {
      m_carouselEmptyProgress->setText(error);
      m_carouselEmptyProgress->show();
    }
  });

  // 界面编辑：只在编辑模式期间挂应用级过滤器，平时零开销。
  // 首页里的卡片和小按钮种类多、创建时机也不固定，统一在应用层过滤比逐个装事件过滤器稳。
  UiLayoutStore *layoutStore = UiLayoutStore::instance();
  connect(layoutStore, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
    QApplication *app = qobject_cast<QApplication *>(QCoreApplication::instance());
    if (!app)
      return;
    if (enabled)
      app->installEventFilter(this);
    else
      app->removeEventFilter(this);
  });
  if (layoutStore->isEditMode())
  {
    if (auto *app = qobject_cast<QApplication *>(QCoreApplication::instance()))
      app->installEventFilter(this);
    if (m_contentArea)
      m_contentArea->setAcceptDrops(true);
  }
  connect(layoutStore, &UiLayoutStore::layoutChanged, this, [this](const QString &scope)
  {
    if (scope == QLatin1String("homeCards"))
      rebuildContent();
    else if (scope.startsWith(QLatin1String("homeSmall/quicklinks")))
      rebuildQuickLinksContent();
    else if (scope == QLatin1String("homeSmall/websites"))
      rebuildWebsitesContent();
  });
  connect(layoutStore, &UiLayoutStore::selectionChanged, this, &HomePage::applyEditSelection);
  connect(layoutStore, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
    // 用户隐藏的卡片/小按钮在编辑态显示、普通态隐藏，模式切换时重建一次
    rebuildContent();
    rebuildQuickLinksContent();
    rebuildWebsitesContent();
    applyEditSelection();
    updateEditHandles();
    if (m_contentArea)
      m_contentArea->setAcceptDrops(enabled);
    if (!enabled)
    {
      m_editPressTarget = nullptr;
      m_editPressKind.clear();
      m_editPressId.clear();
      m_editPressParent.clear();
      if (m_dropIndicator)
        m_dropIndicator->hideLine();
    }
  });
}

void HomePage::releaseSkinGlPreview()
{
    if (!m_skin3D) {
        return;
    }
    // 先脱离父控件再延迟销毁：直接 delete 正在绘制的 GL 控件同样可能崩
    m_skin3D->hide();
    m_skin3D->setParent(nullptr);
    m_skin3D->deleteLater();
    m_skin3D = nullptr;
}
void HomePage::resizeEvent(QResizeEvent *event)
{
  QWidget::resizeEvent(event);
  updateCarouselHeight();
}

void HomePage::updateCarouselHeight()
{
  // 轮播位于「轮播 + 右侧皮肤面板」横排左侧，以其实际宽度按 16:9 计算高度；
  // 尺寸未定（布局未激活）时按槽宽度减去右侧面板与间距估算
  int carouselWidth = (m_carouselView && m_carouselView->width() > 0)
                          ? m_carouselView->width() : 0;
  if (carouselWidth <= 0)
  {
    QWidget *cw = m_sectionWidgets.value(HomeCardType::Carousel);
    int rowWidth = (cw && cw->width() > 0) ? cw->width() : qMax(100, width() - 48);
    carouselWidth = qMax(100, rowWidth - kSkinPanelWidth - kHeroSpacing);
  }
  int carouselHeight = carouselWidth * 9 / 16;
  if (carouselHeight < 160)
  {
    carouselHeight = 160;
  }

  if (m_carouselView)
  {
    m_carouselView->setFixedHeight(carouselHeight);
  }
  if (m_carouselEmpty)
  {
    m_carouselEmpty->setFixedHeight(carouselHeight);
  }
  // 皮肤面板与轮播同排（垂直 Expanding），高度随行高自动对齐
}

HomePage::~HomePage()
{
  if (auto *app = qobject_cast<QApplication *>(QCoreApplication::instance()))
    app->removeEventFilter(this);
  if (m_carouselTimer)
  {
    m_carouselTimer->stop();
  }
  if (m_hardwareMonitor)
  {
    m_hardwareMonitor->stop();
  }
  if (m_systemMonitor)
  {
    m_systemMonitor->stop();
  }
}

bool HomePage::eventFilter(QObject *watched, QEvent *event)
{
  UiLayoutStore *layoutStore = UiLayoutStore::instance();
  if (layoutStore->isEditMode())
  {
    if (event->type() == QEvent::MouseMove && m_editPressTarget)
    {
      auto *mouse = static_cast<QMouseEvent *>(event);
      if (mouse->buttons() & Qt::LeftButton)
      {
        const QPoint delta = mouse->globalPosition().toPoint() - m_editPressGlobalPos;
        if (delta.manhattanLength() >= QApplication::startDragDistance())
        {
          startEditDrag();
          return true;
        }
      }
    }

    if (event->type() == QEvent::MouseButtonPress
        || event->type() == QEvent::MouseButtonRelease
        || event->type() == QEvent::MouseButtonDblClick)
    {
      auto *mouse = static_cast<QMouseEvent *>(event);
      if (mouse->button() != Qt::LeftButton)
      {
        QWidget *w = qobject_cast<QWidget *>(watched);
        if (w && m_contentArea
            && (w == m_contentArea || m_contentArea->isAncestorOf(w)))
          return true;
      }
      if (handleEditMouseEvent(watched, event))
        return true;
    }

    // 编辑模式下首页内容不弹右键菜单
    if (event->type() == QEvent::ContextMenu)
    {
      QWidget *w = qobject_cast<QWidget *>(watched);
      if (w && m_contentArea
          && (w == m_contentArea || m_contentArea->isAncestorOf(w)))
        return true;
    }

    // 3D 皮肤预览的滚轮缩放也要锁住；滚轮交给页面滚动
    if (event->type() == QEvent::Wheel && m_skin3D)
    {
      QWidget *w = qobject_cast<QWidget *>(watched);
      if (w && (w == m_skin3D || m_skin3D->isAncestorOf(w)))
        return true;
    }

    if (watched == m_contentArea
        && (event->type() == QEvent::DragEnter
            || event->type() == QEvent::DragMove
            || event->type() == QEvent::DragLeave
            || event->type() == QEvent::Drop))
    {
      return handleHomeDrop(event);
    }
  }

  // 每张大卡片右上角的「调整」按钮跟着卡片一起挪位置
  if (event->type() == QEvent::Resize)
  {
    QWidget *resized = qobject_cast<QWidget *>(watched);
    if (resized && resized->property("uiEditKind").toString() == QLatin1String("homeCard"))
    {
      const QList<QPushButton *> handles = resized->findChildren<QPushButton *>(
          QStringLiteral("homeCardEditHandle"));
      for (QPushButton *handle : handles)
      {
        if (!handle || handle->parentWidget() != resized)
          continue;
        handle->move(resized->width() - handle->width() - 12, 10);
        handle->raise();
      }
    }
  }

  if (event->type() == QEvent::Resize && watched == m_carouselView)
  {
    // 轮播视图宽度随布局确定后，立即按 16:9 重算高度（布局激活不触发本页 resizeEvent）
    updateCarouselHeight();
  }
  if (event->type() == QEvent::Resize && watched == m_skin3D)
  {
    // 窄高面板：按视口纵横比反推相机距离，保证整只模型完整可见
    // （Skin3DWidget 投影为 fovY 40°，模型尺寸：高 2.0、臂展 1.0，1 像素 = 1/16 单位）
    if (m_skin3D && m_skin3D->height() > 0)
    {
      const qreal aspect = qreal(m_skin3D->width()) / qreal(m_skin3D->height());
      constexpr float kFovTan = 0.36397f;   // tan(20°)
      constexpr float kMargin = 1.2f;       // 模型外扩余量
      const float fitHeight = (2.0f * kMargin) / (2.0f * kFovTan);
      const float fitWidth = (1.0f * kMargin / float(aspect)) / (2.0f * kFovTan);
      m_skin3D->resetView(qMax(fitHeight, fitWidth));
    }
  }
  if (event->type() == QEvent::Resize && watched == m_recentPlaysContainer)
  {
    // 最近游玩卡片宽度自适应容器宽度。
    // 容器的 Resize 事件是在祖先布局激活过程中同步派发的，
    // 若此处直接重建，等于在布局激活途中增删子项，可能导致布局丢更新、
    // 卡片拿不到几何尺寸而整块空白（概率性不加载），因此延迟到事件循环里合并执行。
    scheduleRecentPlaysRebuild();
  }
  if (event->type() == QEvent::Resize && watched == m_newsContainer)
  {
    // 官方新闻卡片同样按容器宽度均分三列，重建方式与最近游玩一致
    scheduleNewsRebuild();
  }
  if (event->type() == QEvent::MouseButtonPress)
  {
    // 这个过滤器现在也装在 QApplication 上（为了编辑模式），
    // 这些动态属性只属于首页自己的卡片，别误伤其他页面同名属性。
    QWidget *pressedWidget = qobject_cast<QWidget *>(watched);
    const bool inHomeContent = pressedWidget && m_contentArea
                               && (pressedWidget == m_contentArea
                                   || m_contentArea->isAncestorOf(pressedWidget));
    auto *mouseEvent = static_cast<QMouseEvent*>(event);
    if (inHomeContent && mouseEvent->button() == Qt::LeftButton)
    {
      QVariant taskVar = watched->property("openTaskList");
      if (taskVar.isValid())
      {
        emit taskListRequested();
        return true;
      }
      QVariant instVar = watched->property("instancePath");
      if (instVar.isValid())
      {
        emit instanceManageRequested(instVar.toString());
        return true;
      }
      QVariant nameVar = watched->property("recentPlayName");
      if (nameVar.isValid())
      {
        emit recentPlayLaunchClicked(nameVar.toString());
        return true;
      }
    }
  }
  return QWidget::eventFilter(watched, event);
}

// 首页进入编辑模式后，点大卡片或卡内小按钮只做“选中”，不触发原来的跳转
bool HomePage::handleEditMouseEvent(QObject *watched, QEvent *event)
{
  QWidget *widget = qobject_cast<QWidget *>(watched);
  if (!widget || !m_contentArea)
    return false;
  if (widget != m_contentArea && !m_contentArea->isAncestorOf(widget))
    return false;

  auto *mouseEvent = static_cast<QMouseEvent *>(event);
  if (mouseEvent->button() != Qt::LeftButton)
    return false;

  QWidget *smallButton = nullptr;
  QWidget *card = nullptr;
  for (QWidget *p = widget; p && p != m_contentArea; p = p->parentWidget())
  {
    const QString kind = p->property("uiEditKind").toString();
    if (!smallButton && kind == QLatin1String("homeSmall"))
      smallButton = p;
    if (!card && kind == QLatin1String("homeCard"))
      card = p;
  }

  // 按下和松开都要吃掉，否则按钮会停在按下的样子；点空白处不拦
  if (event->type() == QEvent::MouseButtonPress)
  {
    UiLayoutStore *store = UiLayoutStore::instance();
    m_editPressGlobalPos = mouseEvent->globalPosition().toPoint();
    if (smallButton)
    {
      m_editPressTarget = smallButton;
      m_editPressKind = QStringLiteral("homeSmall");
      m_editPressId = smallButton->property("uiEditId").toString();
      m_editPressParent = smallButton->property("uiEditParent").toString();
      store->select(QStringLiteral("homeSmall"), m_editPressId, m_editPressParent);
      return true;
    }
    if (card)
    {
      m_editPressTarget = card;
      m_editPressKind = QStringLiteral("homeCard");
      m_editPressId = card->property("uiEditId").toString();
      m_editPressParent.clear();
      store->select(QStringLiteral("homeCard"), m_editPressId);
      return true;
    }
    m_editPressTarget = nullptr;
    m_editPressKind.clear();
    m_editPressId.clear();
    m_editPressParent.clear();
    return false;
  }

  // MouseButtonRelease：拖拽/点选结束后清掉按下记录；松开事件挡下来
  m_editPressTarget = nullptr;
  m_editPressKind.clear();
  m_editPressId.clear();
  m_editPressParent.clear();
  return smallButton || card;
}

void HomePage::startEditDrag()
{
  QWidget *source = m_editPressTarget;
  const QString kind = m_editPressKind;
  const QString id = m_editPressId;
  const QString parent = m_editPressParent;
  const QPoint globalPos = m_editPressGlobalPos;

  m_editPressTarget = nullptr;
  m_editPressKind.clear();
  m_editPressId.clear();
  m_editPressParent.clear();

  if (!source || id.isEmpty())
    return;
  const QPoint hotSpot = source->mapFromGlobal(globalPos);
  UiDragDrop::startDrag(source, kind, id, parent, hotSpot);
}

bool HomePage::handleHomeDrop(QEvent *event)
{
  if (event->type() == QEvent::DragLeave)
  {
    if (m_dropIndicator)
      m_dropIndicator->hideLine();
    event->ignore();
    return true;
  }

  const QMimeData *mime = nullptr;
  QPoint pos;
  const bool isDrop = event->type() == QEvent::Drop;
  if (isDrop)
  {
    auto *drop = static_cast<QDropEvent *>(event);
    mime = drop->mimeData();
    pos = drop->position().toPoint();
  }
  else
  {
    auto *move = static_cast<QDragMoveEvent *>(event);
    mime = move->mimeData();
    pos = move->position().toPoint();
  }

  if (!m_contentArea || !m_contentLayout)
    return false;

  UiDragDrop::Payload payload;
  if (!UiDragDrop::parseMimeData(mime, &payload)
      || (payload.kind != QLatin1String("homeCard")
          && payload.kind != QLatin1String("homeSmall")))
  {
    if (m_dropIndicator)
      m_dropIndicator->hideLine();
    return false;
  }

  QString scope;
  QString key;
  QList<QWidget *> widgets;
  QStringList visibleIds;
  int insertionIndex = -1;
  QRect indicatorRect;
  bool valid = false;

  if (payload.kind == QLatin1String("homeCard"))
  {
    scope = QStringLiteral("homeCard");
    for (int i = 0; i < m_contentLayout->count(); ++i)
    {
      QLayoutItem *item = m_contentLayout->itemAt(i);
      QWidget *section = item ? item->widget() : nullptr;
      if (!section
          || section->property("uiEditKind").toString() != QLatin1String("homeCard"))
        continue;
      widgets.append(section);
      visibleIds.append(section->property("uiEditId").toString());
    }
    if (!widgets.isEmpty())
    {
      insertionIndex = UiDragDrop::verticalInsertionIndex(widgets, pos.y());
      indicatorRect = UiDragDrop::verticalIndicatorRect(
          widgets, insertionIndex, m_contentArea->rect());
      valid = true;
    }
  }
  else
  {
    QWidget *container = nullptr;
    FlowLayout *flow = nullptr;
    auto checkContainer = [&](QWidget *candidate, FlowLayout *candidateFlow,
                              const QString &candidateKey) {
      if (!candidate || !candidateFlow)
        return false;
      const QPoint topLeft = candidate->mapTo(m_contentArea, QPoint(0, 0));
      if (!QRect(topLeft, candidate->size()).contains(pos))
        return false;
      container = candidate;
      flow = candidateFlow;
      key = candidateKey;
      return true;
    };
    if (!checkContainer(m_quickLinksContainer, m_quickLinksLayout, quickLinksOrderKey()))
      checkContainer(m_websitesContainer, m_websitesLayout, QStringLiteral("websites"));

    if (!container || !flow || key != payload.parent)
    {
      if (m_dropIndicator)
        m_dropIndicator->hideLine();
      if (!isDrop)
      {
        auto *move = static_cast<QDragMoveEvent *>(event);
        move->setDropAction(Qt::MoveAction);
        move->accept();
        return true;
      }
      return false;
    }

    scope = QStringLiteral("homeSmall");
    for (int i = 0; i < flow->count(); ++i)
    {
      QLayoutItem *item = flow->itemAt(i);
      QWidget *card = item ? item->widget() : nullptr;
      if (!card)
        continue;
      widgets.append(card);
      visibleIds.append(card->property("uiEditId").toString());
    }
    if (!widgets.isEmpty())
    {
      const QPoint topLeft = container->mapTo(m_contentArea, QPoint(0, 0));
      const QPoint localPos = pos - topLeft;
      const UiDragDrop::FlowDropTarget target =
          UiDragDrop::flowDropTarget(widgets, localPos);
      insertionIndex = UiDragDrop::flowInsertionIndex(target);
      indicatorRect = UiDragDrop::flowIndicatorRect(widgets, target, container->rect());
      indicatorRect.translate(topLeft);
      valid = true;
    }
  }

  if (!valid)
  {
    if (m_dropIndicator)
      m_dropIndicator->hideLine();
    if (!isDrop)
    {
      auto *move = static_cast<QDragMoveEvent *>(event);
      move->setDropAction(Qt::MoveAction);
      move->accept();
      return true;
    }
    return false;
  }

  if (!isDrop)
  {
    if (!m_dropIndicator)
      m_dropIndicator = new UiDropIndicator(m_contentArea);
    m_dropIndicator->showLine(indicatorRect);
    auto *move = static_cast<QDragMoveEvent *>(event);
    move->setDropAction(Qt::MoveAction);
    move->accept();
    return true;
  }

  if (m_dropIndicator)
    m_dropIndicator->hideLine();
  auto *drop = static_cast<QDropEvent *>(event);
  drop->setDropAction(Qt::MoveAction);
  drop->accept();
  const QString id = payload.id;
  QTimer::singleShot(0, this, [this, scope, key, id, visibleIds, insertionIndex]() {
    UiLayoutStore::instance()->reorderItem(scope, key, id, visibleIds, insertionIndex);
  });
  return true;
}

void HomePage::applyEditSelection()
{
  UiLayoutStore *store = UiLayoutStore::instance();
  QWidget *target = nullptr;

  if (store->isEditMode())
  {
    const QString kind = store->selectionKind();
    if (kind == QLatin1String("homeCard"))
    {
      target = m_sectionWidgets.value(store->selectionId(), nullptr);
    }
    else if (kind == QLatin1String("homeSmall"))
    {
      const QString id = store->selectionId();
      const QString parentKey = store->selectionParent();
      QWidget *root = parentKey.startsWith(QLatin1String("quicklinks"))
                          ? m_quickLinksContainer : m_websitesContainer;
      if (root)
      {
        const QList<QWidget *> children = root->findChildren<QWidget *>();
        for (QWidget *child : children)
        {
          if (!child)
            continue;
          if (child->property("uiEditKind").toString() == QLatin1String("homeSmall")
              && child->property("uiEditId").toString() == id
              && child->property("uiEditParent").toString() == parentKey)
          {
            target = child;
            break;
          }
        }
      }
    }
  }

  if (m_editHighlightWidget == target)
    return;

  if (m_editHighlightWidget)
  {
    m_editHighlightWidget->setProperty("editSelected", false);
    m_editHighlightWidget->style()->unpolish(m_editHighlightWidget);
    m_editHighlightWidget->style()->polish(m_editHighlightWidget);
  }
  m_editHighlightWidget = target;
  if (m_editHighlightWidget)
  {
    m_editHighlightWidget->setProperty("editSelected", true);
    m_editHighlightWidget->style()->unpolish(m_editHighlightWidget);
    m_editHighlightWidget->style()->polish(m_editHighlightWidget);
  }
}

void HomePage::updateEditHandles()
{
  const bool editing = UiLayoutStore::instance()->isEditMode();
  for (auto it = m_sectionWidgets.begin(); it != m_sectionWidgets.end(); ++it)
  {
    QWidget *section = it.value();
    if (!section)
      continue;
    QPushButton *handle = section->findChild<QPushButton *>(
        QStringLiteral("homeCardEditHandle"));
    if (!handle || handle->parentWidget() != section)
      continue;
    handle->setVisible(editing);
    if (!editing)
      continue;
    handle->move(qMax(0, section->width() - handle->width() - 12), 10);
    handle->raise();
  }
}

QString HomePage::quickLinksOrderKey() const
{
  if (m_rustMode)
    return QStringLiteral("quicklinks/rust");
  if (m_bedrockMode)
    return QStringLiteral("quicklinks/bedrock");
  return QStringLiteral("quicklinks/java");
}

// ============================================================================
// 数据加载
// ============================================================================

void HomePage::loadPictures()
{
  m_carouselPaths.clear();

  // 1. 用户在「设置 → 界面设置」里添加的图片优先展示
  const QStringList saved = HomeCarouselStore::savedImages();
  const QStringList custom = HomeCarouselStore::existingImages(saved);
  // 失效路径（图片被删除/损坏）顺手从设置里清掉，避免下次启动重复检查
  if (custom != saved)
    HomeCarouselStore::saveImages(custom);

  if (!custom.isEmpty())
  {
    m_carouselPaths = custom;
    return;
  }

  // 2. 没自定义：用已经从官网下载好的预设封面图（8 张齐全才有内容）
  m_carouselPaths = HomePresetCovers::localFiles();
  // 3. 都没有 → m_carouselPaths 为空，轮播区显示「下载预设图 / 导入风景图」引导卡
}

void HomePage::reloadCarouselImages()
{
  // 设置页改完自定义图片后回来：重新读列表并只重建左侧轮播
  loadPictures();
  rebuildCarouselSection();
}

void HomePage::rebuildCarouselSection()
{
  // 只换左侧轮播：皮肤面板（3D 预览）与公告栏保持原样，
  // 避免每次增删图片都重新初始化 GL、重新拉取皮肤与公告
  if (!m_carouselHostLayout)
    return;

  clearCarouselWidget();
  buildCarouselWidget();
  QTimer::singleShot(0, this, [this]() { updateCarouselHeight(); });
}

QVector<RecentPlayEntry> HomePage::scanRecentPlays(const QList<InstanceFolderInfo> &folders,
                                                   const QStringList &pinnedKeys)
{
  QVector<RecentPlayEntry> recentPlays;

  // 遍历所有实例文件夹（游戏根目录 .minecraft）
  for (const auto &folder : folders)
  {
    QDir versionsDir(folder.path + "/versions");
    if (!versionsDir.exists())
    {
      continue;
    }

    // 遍历每个版本目录，查找其下的 saves/ 子目录
    QDirIterator verIt(versionsDir.path(), QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    while (verIt.hasNext())
    {
      QString versionPath = verIt.next();
      QString versionName = QFileInfo(versionPath).fileName();

      // 读取版本 JSON 获取版本号和加载器信息
      QString detectedLoader = tr("未知");
      QString detectedVersion = versionName;
      QString jsonPath = versionPath + "/" + versionName + ".json";
      QFile versionJsonFile(jsonPath);
      if (versionJsonFile.open(QIODevice::ReadOnly))
      {
        QByteArray jsonData = versionJsonFile.readAll();
        versionJsonFile.close();

        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonData, &parseError);
        if (parseError.error == QJsonParseError::NoError)
        {
          QJsonObject rootObj = jsonDoc.object();

          if (rootObj.contains("inheritsFrom"))
            detectedVersion = rootObj["inheritsFrom"].toString();
          else if (rootObj.contains("clientVersion"))
            detectedVersion = rootObj["clientVersion"].toString();
          else if (rootObj.contains("id"))
            detectedVersion = rootObj["id"].toString();

          // 检测加载器类型
          // 先看 JSON 标记字段（兼容旧版安装器），再按 mainClass 与库坐标推断，
          // 覆盖官方合并式版本（无 inheritsFrom，mainClass 为 Knot 等）
          const QString mainClass = rootObj.value("mainClass").toString();
          bool hasFabric = rootObj.contains("fabricLoader")
                           || mainClass.contains("fabricmc", Qt::CaseInsensitive);
          bool hasQuilt = rootObj.contains("quiltLoader")
                          || mainClass.contains("quiltmc", Qt::CaseInsensitive);
          bool hasNeoForge = rootObj.contains("neoForge");
          bool hasForge = rootObj.contains("forge");
          for (const QJsonValue &libVal : rootObj.value("libraries").toArray()) {
            const QString libName = libVal.toObject().value("name").toString();
            if (libName.startsWith("net.fabricmc:")) hasFabric = true;
            else if (libName.startsWith("org.quiltmc:")) hasQuilt = true;
            else if (libName.startsWith("net.neoforged:")) hasNeoForge = true;
            else if (libName.startsWith("net.minecraftforge:")) hasForge = true;
          }
          if (hasFabric) { detectedLoader = "Fabric"; }
          else if (hasQuilt) { detectedLoader = "Quilt"; }
          else if (hasNeoForge) { detectedLoader = "NeoForge"; }
          else if (hasForge) { detectedLoader = "Forge"; }
          else
          {
            for (auto keyIter = rootObj.constBegin(); keyIter != rootObj.constEnd(); ++keyIter)
            {
              QString lower = keyIter.key().toLower();
              if (lower.contains("neoforge")) { detectedLoader = "NeoForge"; break; }
              if (lower.contains("forge")) { detectedLoader = "Forge"; break; }
              if (lower.contains("fabric")) { detectedLoader = "Fabric"; break; }
              if (lower.contains("quilt")) { detectedLoader = "Quilt"; break; }
            }
          }
        }
      }

      // 在版本目录下查找 saves/ 子目录
      QDir savesDir(versionPath + "/saves");
      if (!savesDir.exists())
      {
        continue;
      }

      // 扫描 saves/ 下的每个存档目录
      QDirIterator saveIt(savesDir.path(), QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
      while (saveIt.hasNext())
      {
        QString savePath = saveIt.next();
        QString saveDirName = QFileInfo(savePath).fileName();

        // 必须存在 level.dat 才认为是有效存档
        QString levelDatPath = savePath + "/level.dat";
        if (!QFile::exists(levelDatPath))
        {
          continue;
        }

        RecentPlayEntry entry;
        entry.savePath = savePath;
        entry.instancePath = versionPath;
        entry.instanceName = versionName;
        entry.type = tr("存档");
        entry.name = saveDirName;  // 默认使用目录名
        entry.version = detectedVersion;
        entry.loader = detectedLoader;

        // 存档图标路径（icon.png）
        entry.iconPath = savePath + "/icon.png";

        // 读取 level.dat 获取存档名、版本、最后游玩时间
        auto levelInfo = LevelDatReader::readLevelDat(levelDatPath);
        if (levelInfo)
        {
          if (!levelInfo->levelName.isEmpty())
          {
            entry.name = levelInfo->levelName;
          }
          if (!levelInfo->versionName.isEmpty())
          {
            entry.version = levelInfo->versionName;
          }
          if (levelInfo->lastPlayed > 0)
          {
            // LastPlayed 是毫秒时间戳
            entry.lastPlayedTime = QDateTime::fromMSecsSinceEpoch(levelInfo->lastPlayed);
          }
        }

        // 回退：使用 level.dat 文件的最后修改时间
        if (!entry.lastPlayedTime.isValid())
        {
          entry.lastPlayedTime = QFileInfo(levelDatPath).lastModified();
        }

        // 格式化时间字符串（精确到分）
        if (entry.lastPlayedTime.isValid())
        {
          entry.lastPlayed = entry.lastPlayedTime.toString("yyyy-MM-dd HH:mm");
        }
        else
        {
          entry.lastPlayed = tr("从未游玩");
        }

        entry.pinned = pinnedKeys.contains(recentPlayKey(entry));
        recentPlays.append(entry);
      }

      // 加载该版本目录下的服务器列表（servers.json）
      QString serversJsonPath = versionPath + "/servers.json";
      if (QFile::exists(serversJsonPath))
      {
        QFile serversFile(serversJsonPath);
        if (serversFile.open(QIODevice::ReadOnly))
        {
          QJsonDocument serversDoc = QJsonDocument::fromJson(serversFile.readAll());
          serversFile.close();

          QJsonArray serversArr = serversDoc.array();
          QDateTime serversFileTime = QFileInfo(serversJsonPath).lastModified();
          for (const QJsonValue &sval : serversArr)
          {
            QJsonObject sobj = sval.toObject();
            RecentPlayEntry srvEntry;
            srvEntry.type = tr("服务器");
            srvEntry.name = sobj["name"].toString();
            if (srvEntry.name.isEmpty())
            {
              srvEntry.name = sobj["address"].toString();
            }
            srvEntry.serverAddress = sobj["address"].toString();
            srvEntry.serverPort = static_cast<quint16>(sobj["port"].toInt(25565));
            srvEntry.instancePath = versionPath;
            srvEntry.instanceName = versionName;
            srvEntry.version = detectedVersion;
            srvEntry.loader = detectedLoader;
            // 服务器无游玩记录时间，使用 servers.json 的最后修改时间作为近似值
            srvEntry.lastPlayedTime = serversFileTime;
            srvEntry.lastPlayed = serversFileTime.toString("yyyy-MM-dd HH:mm");
            srvEntry.pinned = pinnedKeys.contains(recentPlayKey(srvEntry));
            recentPlays.append(srvEntry);
          }
        }
      }
    }
  }

  // 固定项置顶，其余按最后游玩时间降序排序
  std::sort(recentPlays.begin(), recentPlays.end(),
            [](const RecentPlayEntry &a, const RecentPlayEntry &b)
            {
              if (a.pinned != b.pinned)
                return a.pinned;
              return a.lastPlayedTime > b.lastPlayedTime;
            });

  return recentPlays;
}

void HomePage::loadRecentPlays()
{
  // 遍历实例目录并解析 level.dat 属于磁盘密集操作，放到后台线程执行，
  // 完成后回主线程重建卡片，避免阻塞启动与页面交互
  if (m_recentPlaysScanPending)
    return;
  m_recentPlaysScanPending = true;

  const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
  const QStringList pinnedKeys =
      SettingsManager::instance()->getProperty("home/recentPinnedKeys", QStringList()).toStringList();

  auto *watcher = new QFutureWatcher<QVector<RecentPlayEntry>>(this);
  connect(watcher, &QFutureWatcher<QVector<RecentPlayEntry>>::finished, this,
          [this, watcher, pinnedKeys]()
  {
    m_recentPlaysScanPending = false;
    const QVector<RecentPlayEntry> scanned = watcher->result();
    watcher->deleteLater();

    m_pinnedRecentKeys = pinnedKeys;
    const QVector<RecentPlayEntry> previous = m_recentPlays;
    m_recentPlays = scanned;
    if (!sameRecentPlayList(previous, m_recentPlays))
      m_recentPlaysForceRebuild = true;
    rebuildRecentPlaysContent();
  });
  watcher->setFuture(QtConcurrent::run(HomePage::scanRecentPlays, folders, pinnedKeys));
}

// 最近游玩记录的稳定标识（存档用存档路径、服务器用地址，跨语言稳定）
QString HomePage::recentPlayKey(const RecentPlayEntry &entry)
{
  if (!entry.serverAddress.isEmpty())
    return QStringLiteral("server|%1|%2").arg(entry.instancePath, entry.serverAddress);
  return QStringLiteral("save|%1|%2").arg(entry.instancePath, entry.savePath);
}

// 固定项置顶，其余按最后游玩时间降序
void HomePage::sortRecentPlays()
{
  std::sort(m_recentPlays.begin(), m_recentPlays.end(),
            [](const RecentPlayEntry &a, const RecentPlayEntry &b)
            {
              if (a.pinned != b.pinned)
                return a.pinned;
              return a.lastPlayedTime > b.lastPlayedTime;
            });
}

// 固定/取消固定最近游玩记录，并重排、重建卡片
void HomePage::toggleRecentPlayPin(const QString &key)
{
  if (key.isEmpty())
    return;

  if (m_pinnedRecentKeys.contains(key))
    m_pinnedRecentKeys.removeAll(key);
  else
    m_pinnedRecentKeys.prepend(key);

  SettingsManager::instance()->setProperty("home/recentPinnedKeys", m_pinnedRecentKeys);

  for (auto &entry : m_recentPlays)
    entry.pinned = m_pinnedRecentKeys.contains(recentPlayKey(entry));

  sortRecentPlays();
  m_recentPlaysForceRebuild = true;
  rebuildRecentPlaysContent();
}

QString HomePage::formatRelativeTime(const QDateTime &time) const
{
  if (!time.isValid())
  {
    return tr("从未游玩");
  }
  // 精确到分钟
  return time.toString("yyyy-MM-dd HH:mm");
}

// ============================================================================
// 主界面布局
// ============================================================================

void HomePage::initUI()
{
  m_mainLayout = new QVBoxLayout(this);
  m_mainLayout->setContentsMargins(0, 0, 0, 0);
  m_mainLayout->setSpacing(0);

  // 所有首页大卡片（含轮播图）都放在同一个内容区里，这样轮播图也能参与排序；
  // 顶部留出与侧边距一致的 24px 呼吸空间，封面图与皮肤模型不再顶到顶栏
  m_contentArea = new QWidget();
  m_contentLayout = new QVBoxLayout(m_contentArea);
  m_contentLayout->setContentsMargins(24, 24, 24, 24);
  m_contentLayout->setSpacing(20);
  m_contentArea->setAcceptDrops(false);
  m_contentArea->installEventFilter(this);
  m_mainLayout->addWidget(m_contentArea);

  rebuildContent();
}

// ============================================================================
// 首页布局（默认）
// ============================================================================

void HomePage::rebuildContent()
{
  if (!m_contentLayout)
    return;

  // 清空内容区（控件缓存复用，不删除）
  QLayoutItem *item;
  while ((item = m_contentLayout->takeAt(0)) != nullptr)
    delete item;

  // ── 首页大卡片：顺序由「界面编辑」保存，轮播图也是其中一张 ──
  UiLayoutStore *store = UiLayoutStore::instance();
  const bool editMode = store->isEditMode();
  QSet<QString> usedTypes;
  const QStringList order = store->homeCardOrder();
  for (const QString &type : order)
  {
    const bool userHidden = store->isItemHidden(QStringLiteral("homeCard"), type);
    if (userHidden && !editMode)
      continue;
    QWidget *section = sectionWidget(type);
    if (!section)
      continue;
    usedTypes << type;
    m_contentLayout->addWidget(section);
    const bool marker = userHidden && editMode;
    if (section->property("editHidden").toBool() != marker)
    {
      section->setProperty("editHidden", marker);
      section->style()->unpolish(section);
      section->style()->polish(section);
    }
  }
  m_contentLayout->addStretch();

  // 隐藏当前布局未使用的区块，避免残留叠放
  for (auto it = m_sectionWidgets.constBegin(); it != m_sectionWidgets.constEnd(); ++it)
    it.value()->setVisible(usedTypes.contains(it.key()));

  // 布局稳定后按实际宽度刷新轮播高度
  QTimer::singleShot(0, this, [this]() { updateCarouselHeight(); });

  applyEditSelection();
  updateEditHandles();
}

QWidget* HomePage::sectionWidget(const QString &type)
{
  if (m_sectionWidgets.contains(type))
    return m_sectionWidgets.value(type);

  QWidget *w = nullptr;
  if (type == HomeCardType::Carousel)
    w = createCarouselSection();
  else if (type == HomeCardType::QuickLinks)
    w = createQuickLinksSection();
  else if (type == HomeCardType::Recent)
    w = createRecentPlaysSection();
  else if (type == HomeCardType::Friends)
    w = createFriendsSection();
  else if (type == HomeCardType::HotThreads)
    w = createHotThreadsSection();
  else if (type == HomeCardType::Websites)
    w = createWebsitesSection();
  else if (type == HomeCardType::Instances)
    w = createInstancesSection();
  else if (type == HomeCardType::Performance)
    w = createPerformanceSection();
  else if (type == HomeCardType::Clock)
    w = createClockSection();
  else if (type == HomeCardType::Account)
    w = createAccountSection();
  else if (type == HomeCardType::Ai)
    w = createAiSection();
  else if (type == HomeCardType::Search)
    w = createSearchSection();
  else if (type == HomeCardType::News)
    w = createNewsSection();
  else if (type == HomeCardType::Downloads)
    w = createDownloadsSection();
  else if (type == HomeCardType::System)
    w = createSystemSection();

  if (w)
  {
    // 界面编辑模式下点这张大卡片时，靠这两个属性找回它
    w->setProperty("uiEditKind", QStringLiteral("homeCard"));
    w->setProperty("uiEditId", type);
    m_sectionWidgets.insert(type, w);

    // 卡片右上角的「调整」按钮：不依赖点卡片空白处，编辑模式下直接可见、可点
    auto *handle = new QPushButton(tr("调整"), w);
    handle->setObjectName(QStringLiteral("homeCardEditHandle"));
    handle->setFixedSize(56, 28);
    handle->setCursor(Qt::PointingHandCursor);
    handle->setToolTip(tr("选中这张卡片，用底部的编辑条调整顺序或隐藏"));
    handle->setVisible(UiLayoutStore::instance()->isEditMode());
    handle->raise();
    QObject::connect(handle, &QPushButton::clicked, this, [type]() {
      UiLayoutStore::instance()->select(QStringLiteral("homeCard"), type);
    });
    w->installEventFilter(this);
    handle->move(qMax(0, w->width() - handle->width() - 12), 10);
  }
  return w;
}

// ============================================================================
// Section 1: 轮播图 + 当前皮肤预览
// ============================================================================

QWidget* HomePage::createCarouselSection()
{
  auto *container = new QWidget();
  container->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(container);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(8);

  // ── 横排：中间轮播（自适应缩小）+ 右侧当前皮肤预览面板 ──
  auto *heroRow = new QHBoxLayout();
  heroRow->setContentsMargins(0, 0, 0, 0);
  heroRow->setSpacing(kHeroSpacing);

  // 轮播放进独立容器：换图时只重建这块，右侧面板与下方公告栏都不动
  m_carouselHost = new QWidget();
  m_carouselHostLayout = new QVBoxLayout(m_carouselHost);
  m_carouselHostLayout->setContentsMargins(0, 0, 0, 0);
  m_carouselHostLayout->setSpacing(0);
  buildCarouselWidget();
  heroRow->addWidget(m_carouselHost, 1);

  heroRow->addWidget(createSkinPanel());
  vlay->addLayout(heroRow);

  // ── 公告栏：官网 announcement.json 的最新公告，多条可分批切换 ──
  // 放在封面 + 皮肤模型下方、其余卡片之前，没有公告时自行隐藏
  m_announcementBar = new HomeAnnouncementBar(container);
  vlay->addWidget(m_announcementBar);

  return container;
}

// 按当前 m_carouselPaths 生成左侧轮播：空态占位卡，或自绘轮播 + 指示点
void HomePage::buildCarouselWidget()
{
  if (!m_carouselHostLayout)
    return;

  if (m_carouselPaths.isEmpty())
  {
    buildCarouselEmptyState();
    return;
  }

  m_carouselView = new CarouselView();
  m_carouselView->installEventFilter(this);
  m_carouselHostLayout->addWidget(m_carouselView);

  // 指示点浮层：直接叠在封面图之上（不再单独占一行），
  // 垂直中心与右侧皮肤面板底部的「默认/经典」切换条对齐，两者落在同一水平线上
  auto *dotsPill = new QWidget(m_carouselView);
  dotsPill->setObjectName("carouselDotsPill");
  dotsPill->setAttribute(Qt::WA_StyledBackground, true);
  dotsPill->setFixedHeight(kCarouselDotsPillHeight);
  auto *dotsLayout = new QHBoxLayout(dotsPill);
  dotsLayout->setContentsMargins(7, 0, 7, 0);   // 胶囊左右留白
  dotsLayout->setSpacing(5);
  for (int i = 0; i < m_carouselPaths.size(); ++i)
  {
    auto *dot = new QPushButton(dotsPill);
    dot->setObjectName("carouselDot");
    dot->setFixedSize(kCarouselDotSize, kCarouselDotSize);
    dot->setCursor(Qt::PointingHandCursor);
    int index = i;
    QObject::connect(dot, &QPushButton::clicked, [this, index]()
    {
      setCarouselIndex(index);
    });
    dotsLayout->addWidget(dot);
    m_carouselDots.append(dot);
  }

  // 浮层只保留底部指示点胶囊；自定义入口统一放在「设置 → 界面设置」
  auto *overlay = new QVBoxLayout(m_carouselView);
  overlay->setContentsMargins(10, 10, 10, kCarouselDotsBottomGap);
  overlay->setSpacing(0);
  overlay->addStretch(1);
  overlay->addWidget(dotsPill, 0, Qt::AlignHCenter);

  // 初始显示第一张
  setCarouselIndex(0);

  // 自动轮播定时器
  m_carouselTimer = new QTimer(this);
  m_carouselTimer->setInterval(5000);
  QObject::connect(m_carouselTimer, &QTimer::timeout, [this]()
  {
    updateCarousel();
  });
  m_carouselTimer->start();
}

// 拆掉当前轮播（视图、指示点、定时器），只动轮播容器内部
void HomePage::clearCarouselWidget()
{
  if (m_carouselTimer)
  {
    m_carouselTimer->stop();
    m_carouselTimer->deleteLater();
    m_carouselTimer = nullptr;
  }
  m_carouselDots.clear();

  if (m_carouselHostLayout)
  {
    while (QLayoutItem *item = m_carouselHostLayout->takeAt(0))
      delete item;
  }
  // 视图/空态卡上的按钮与浮层布局都是它的子对象，随视图一起回收
  QWidget *oldViews[2] = { m_carouselView, m_carouselEmpty };
  m_carouselView = nullptr;
  m_carouselEmpty = nullptr;
  m_carouselEmptyProgress = nullptr;
  m_carouselEmptyDownloadBtn = nullptr;
  for (QWidget *w : oldViews)
  {
    if (!w)
      continue;
    w->hide();
    w->setParent(nullptr);
    w->deleteLater();
  }
}

// 一张封面图都没有时的引导卡：下载官网预设的 8 张，或导入自己的风景图
void HomePage::buildCarouselEmptyState()
{
  if (!m_carouselHostLayout)
    return;

  auto *empty = new QWidget();
  empty->setObjectName("carouselEmpty");
  // 普通 QWidget 默认不画 QSS 背景，这张虚线引导卡要它自己画
  empty->setAttribute(Qt::WA_StyledBackground, true);
  auto *lay = new QVBoxLayout(empty);
  lay->setContentsMargins(24, 20, 24, 20);
  lay->setSpacing(6);
  lay->addStretch(1);

  auto *icon = new QLabel(empty);
  icon->setObjectName("carouselEmptyIcon");
  icon->setAlignment(Qt::AlignCenter);
  icon->setPixmap(IconHelper::loadColoredIcon(":/Images/Icons/screenshot.svg",
                                              QColor(ThemeManager::instance()->currentThemeColor()),
                                              40).pixmap(40, 40));
  lay->addWidget(icon, 0, Qt::AlignHCenter);

  auto *title = new QLabel(tr("首页封面图还需要下载"), empty);
  title->setObjectName("carouselEmptyTitle");
  title->setAlignment(Qt::AlignCenter);
  lay->addWidget(title);

  auto *desc = new QLabel(
      tr("预设的 %1 张风景封面不随安装包一起下载，点一下再下；也可以直接导入自己的风景图。")
          .arg(HomePresetCovers::presetCount()),
      empty);
  desc->setObjectName("carouselEmptyDesc");
  desc->setAlignment(Qt::AlignCenter);
  desc->setWordWrap(true);
  lay->addWidget(desc);

  // 两个按钮并排居中（按钮行单独包一层，才能整体水平居中）
  auto *btnRow = new QWidget(empty);
  auto *btnLayout = new QHBoxLayout(btnRow);
  btnLayout->setContentsMargins(0, 8, 0, 0);
  btnLayout->setSpacing(10);

  auto *downloadBtn = new QPushButton(tr("下载预设图"), btnRow);
  downloadBtn->setObjectName("carouselEmptyPrimary");
  downloadBtn->setCursor(Qt::PointingHandCursor);
  downloadBtn->setFixedHeight(36);
  downloadBtn->setToolTip(tr("从官网下载 %1 张预设风景封面").arg(HomePresetCovers::presetCount()));
  btnLayout->addWidget(downloadBtn);

  auto *importBtn = new QPushButton(tr("导入风景图"), btnRow);
  importBtn->setObjectName("carouselEmptyGhost");
  importBtn->setCursor(Qt::PointingHandCursor);
  importBtn->setFixedHeight(36);
  importBtn->setToolTip(tr("从本机选择图片，导入后马上在首页轮播"));
  btnLayout->addWidget(importBtn);

  lay->addWidget(btnRow, 0, Qt::AlignHCenter);

  auto *progress = new QLabel(empty);
  progress->setObjectName("carouselEmptyProgress");
  progress->setAlignment(Qt::AlignCenter);
  progress->setWordWrap(true);
  progress->hide();
  lay->addWidget(progress);
  lay->addStretch(1);

  m_carouselEmpty = empty;
  m_carouselEmptyProgress = progress;
  m_carouselEmptyDownloadBtn = downloadBtn;

  // 刚播过首页又重建（切主题 / 改设置）时下载可能还在跑：按钮先锁住并接着显示进度
  if (HomePresetCovers::instance()->isDownloading())
  {
    downloadBtn->setEnabled(false);
    updateCarouselEmptyProgress(HomePresetCovers::instance()->downloadedCount(),
                               HomePresetCovers::instance()->totalCount());
  }

  connect(downloadBtn, &QPushButton::clicked, this, [this]()
  {
    HomePresetCovers *covers = HomePresetCovers::instance();
    if (covers->isDownloading())
      return;
    if (m_carouselEmptyDownloadBtn)
      m_carouselEmptyDownloadBtn->setEnabled(false);
    updateCarouselEmptyProgress(0, covers->totalCount());
    covers->download();
  });
  connect(importBtn, &QPushButton::clicked, this, &HomePage::importCarouselImages);

  m_carouselHostLayout->addWidget(empty);
}

// 空态里的下载进度：done < 0 表示清掉（没在下载）
void HomePage::updateCarouselEmptyProgress(int done, int total)
{
  if (!m_carouselEmptyProgress)
    return;

  if (done < 0 || total <= 0)
  {
    m_carouselEmptyProgress->clear();
    m_carouselEmptyProgress->hide();
    return;
  }

  if (done >= total)
    m_carouselEmptyProgress->setText(tr("正在收尾…"));
  else
    m_carouselEmptyProgress->setText(tr("正在下载封面图 %1 / %2").arg(done).arg(total));
  m_carouselEmptyProgress->show();
}

// 空态里「导入风景图」：选本机图片导入（缩放后存副本），然后立刻开始轮播
void HomePage::importCarouselImages()
{
  const QStringList files = QFileDialog::getOpenFileNames(
      this, tr("选择风景图"), QString(), HomeCarouselStore::imageFileFilter());
  if (files.isEmpty())
    return;

  QStringList images = HomeCarouselStore::existingImages(HomeCarouselStore::savedImages());
  int failed = 0;
  for (const QString &file : files)
  {
    const QString imported = HomeCarouselStore::importImage(file);
    if (imported.isEmpty())
    {
      ++failed;
      continue;
    }
    if (!images.contains(imported))
      images.append(imported);
  }

  if (images != HomeCarouselStore::savedImages())
  {
    HomeCarouselStore::saveImages(images);
    loadPictures();
    rebuildCarouselSection();
    emit carouselImagesChanged();
  }

  if (failed > 0)
  {
    AppMessageBox::warning(this, tr("导入风景图"),
        tr("有 %1 张图片无法识别或读取失败，已跳过。").arg(failed));
  }
}

QWidget* HomePage::createSkinPanel()
{
  m_skinPanel = new HomeSkinPanel();
  m_skinPanel->setFixedWidth(kSkinPanelWidth);
  m_skinPanel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

  // 面板内容分两页切换：0=默认（3D 预览/添加账户空态），1=经典（头像+启动游戏）
  m_skinPageStack = new QStackedWidget();
  auto *defaultPage = new QWidget();
  auto *defaultLayout = new QVBoxLayout(defaultPage);
  defaultLayout->setContentsMargins(0, 0, 0, 0);
  defaultLayout->setSpacing(0);

  // 有账户：当前皮肤的 3D 预览模型（自动旋转，可拖拽/滚轮调整视角）
  // 背景 = 卡片色 50% 透明：GL 走 AlwaysStackOnTop 合成路径，
  // 帧缓冲内自绘圆角背景（清屏全透明 + SDF 圆角矩形），圆角外透出页面背景
  m_skin3D = new Skin3DWidget();
  m_skin3D->setObjectName("homeSkin3D");
  m_skin3D->setModelType(SkinModelType::Auto);
  m_skin3D->setAutoRotate(true);
  m_skin3D->setBackgroundColor(homeCardPreviewColor());
  m_skin3D->setBackgroundCornerRadius(kHeroRadius);
  QSurfaceFormat glFormat = m_skin3D->format();
  glFormat.setAlphaBufferSize(8);
  m_skin3D->setFormat(glFormat);
  m_skin3D->setAttribute(Qt::WA_AlwaysStackOnTop);
  m_skin3D->installEventFilter(this);
  defaultLayout->addWidget(m_skin3D, 1);

  // 无账户：「添加首个账户」空态
  m_skinAddBtn = new QPushButton();
  m_skinAddBtn->setObjectName("homeSkinAddBtn");
  m_skinAddBtn->setCursor(Qt::PointingHandCursor);
  m_skinAddBtn->setFlat(true);
  // QPushButton 垂直默认 Fixed（高度锁死在 sizeHint），必须放开才能撑满面板
  m_skinAddBtn->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  auto *bl = new QVBoxLayout(m_skinAddBtn);
  bl->setContentsMargins(12, 16, 12, 16);
  bl->setSpacing(8);
  bl->setAlignment(Qt::AlignCenter);

  auto *icon = new QLabel(m_skinAddBtn);
  icon->setObjectName("homeIconChip");
  icon->setFixedSize(44, 44);
  icon->setAttribute(Qt::WA_StyledBackground, true);
  icon->setAlignment(Qt::AlignCenter);
  icon->setPixmap(IconHelper::loadColoredIcon(":/Images/Icons/nav_folder_plus.svg",
                    QColor(ThemeManager::instance()->currentThemeColor()), 24).pixmap(24, 24));
  bl->addWidget(icon, 0, Qt::AlignHCenter);

  auto *t = new QLabel(tr("添加首个账户"), m_skinAddBtn);
  t->setObjectName("homeAccountName");
  t->setAlignment(Qt::AlignCenter);
  t->setWordWrap(true);
  bl->addWidget(t);

  auto *d = new QLabel(tr("添加账户后在这里展示皮肤模型"), m_skinAddBtn);
  d->setObjectName("homeAccountType");
  d->setAlignment(Qt::AlignCenter);
  d->setWordWrap(true);
  bl->addWidget(d);

  connect(m_skinAddBtn, &QPushButton::clicked, this, &HomePage::addFirstAccountRequested);
  defaultLayout->addWidget(m_skinAddBtn, 1);
  m_skinPageStack->addWidget(defaultPage);

  // 经典模式页（头像 / 账户名 / 启动游戏 / 实例图标行 / 当前实例名）
  m_classicPage = createClassicSkinPage();
  m_skinPageStack->addWidget(m_classicPage);
  m_skinPanel->contentLayout->addWidget(m_skinPageStack, 1);
  // 内容区与底部切换条之间留一点呼吸感
  m_skinPanel->contentLayout->setSpacing(4);

  // 面板底部的「默认 / 经典」图标切换（居中窄胶囊；选择会持久化、下次启动仍生效）
  auto *modeWrap = new QWidget();
  auto *modeWrapLayout = new QVBoxLayout(modeWrap);
  modeWrapLayout->setContentsMargins(0, 0, 0, 3);
  auto *modeRow = new QWidget();
  modeRow->setObjectName("homeSkinModeSwitch");
  modeRow->setFixedSize(84, 32);
  m_skinModeRow = modeRow;
  // Rust 版没有 Java 皮肤可切，底部切换条直接收起来
  modeRow->setVisible(!m_rustMode);
  auto *modeLayout = new QHBoxLayout(modeRow);
  modeLayout->setContentsMargins(3, 3, 3, 3);
  modeLayout->setSpacing(2);
  auto *modeGroup = new QButtonGroup(this);
  modeGroup->setExclusive(true);
  m_modeDefaultBtn = new QPushButton(modeRow);
  m_modeClassicBtn = new QPushButton(modeRow);
  m_modeDefaultBtn->setToolTip(tr("默认：3D 皮肤模型"));
  m_modeClassicBtn->setToolTip(tr("经典：头像 + 启动卡片"));
  for (auto *btn : { m_modeDefaultBtn, m_modeClassicBtn })
  {
    btn->setObjectName("homeSkinModeBtn");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedHeight(26);
    btn->setFocusPolicy(Qt::NoFocus);
    modeLayout->addWidget(btn, 1);
    modeGroup->addButton(btn);
  }
  connect(m_modeDefaultBtn, &QPushButton::clicked, this, [this]()
  {
    setSkinPanelMode(QStringLiteral("default"));
  });
  connect(m_modeClassicBtn, &QPushButton::clicked, this, [this]()
  {
    setSkinPanelMode(QStringLiteral("classic"));
  });
  m_modeDefaultBtn->setChecked(m_skinPanelMode != "classic");
  m_modeClassicBtn->setChecked(m_skinPanelMode == "classic");
  refreshModeSwitchIcons();
  modeWrapLayout->addWidget(modeRow, 0, Qt::AlignHCenter);
  m_skinPanel->contentLayout->addWidget(modeWrap);

  m_skinPanel->finalizeOverlay();
  refreshSkinPanel();
  return m_skinPanel;
}

void HomePage::refreshSkinPanel()
{
  if (!m_skin3D || !m_skinAddBtn)
    return;

  // Rust 版没有 Java 皮肤可预览：固定用经典页（启动 + 实例入口）
  if (m_rustMode)
  {
    m_skin3D->setVisible(false);
    m_skinAddBtn->setVisible(false);
    refreshClassicPage();
    applySkinPanelMode();
    return;
  }

  const bool hasAccount = !SettingsManager::instance()->getAccounts().isEmpty();
  m_skin3D->setVisible(hasAccount);
  m_skinAddBtn->setVisible(!hasAccount);
  if (!hasAccount)
  {
    applySkinPanelMode();
    return;
  }

  // 同步加载当前账户皮肤（离线目录 > 缓存 > 官方默认皮肤）
  const AccountInfo acc = SettingsManager::instance()->getDefaultAccount();
  m_skin3D->setSkin(SkinDownloader::loadSkinForAccount(acc.username, acc.uuid));
  // 披风：离线账户在账户详情页设置的本地披风，没有就不挂
  QImage cape;
  if (SkinDownloader::loadOfflineCape(acc.username, cape) && !cape.isNull())
    m_skin3D->setCape(cape);
  else
    m_skin3D->clearCape();
  refreshClassicPage();

  // 正版/第三方账户皮肤可能尚未缓存，异步下载补齐（命中缓存则直接加载并发出 skinLoaded）
  // 皮肤站账户的皮肤地址由认证服务器给出（Crafatar 上没有），所以有 skinUrl 就先按它下
  if (!acc.skinUrl.isEmpty())
    SkinDownloader::instance()->downloadSkin(acc.username, acc.skinUrl);
  else if (!acc.uuid.isEmpty())
    SkinDownloader::instance()->downloadSkinByUuid(acc.uuid);

  applySkinPanelMode();
}

// ============================================================================
// 皮肤面板「默认 / 经典」模式切换（选择持久化，重启后生效）
// ============================================================================

void HomePage::loadSkinPanelMode()
{
  const QString saved = SettingsManager::instance()
                            ->getProperty("home_skin_panel_mode", "default").toString();
  m_skinPanelMode = (saved == "classic") ? QStringLiteral("classic")
                                         : QStringLiteral("default");
}

void HomePage::setSkinPanelMode(const QString &mode)
{
  const QString next = (mode == "classic") ? QStringLiteral("classic")
                                           : QStringLiteral("default");
  if (next == m_skinPanelMode)
    return;
  m_skinPanelMode = next;
  SettingsManager::instance()->setProperty("home_skin_panel_mode", m_skinPanelMode);
  applySkinPanelMode();
}

void HomePage::applySkinPanelMode()
{
  // Rust 版固定经典页：没有 Java 皮肤模型，启动卡片就是它唯一的入口
  const bool classic = m_rustMode || (m_skinPanelMode == "classic");
  if (m_skinPageStack)
    m_skinPageStack->setCurrentIndex(classic ? 1 : 0);
  if (m_modeDefaultBtn)
    m_modeDefaultBtn->setChecked(!classic);
  if (m_modeClassicBtn)
    m_modeClassicBtn->setChecked(classic);
  // 经典模式始终保留卡片底色；默认模式下空态保留底色，
  // 3D 预览关闭填充，让 50% 透明的 GL 背景透出页面背景
  if (m_skinPanel)
  {
    const bool hasAccount = !SettingsManager::instance()->getAccounts().isEmpty();
    m_skinPanel->setFillEnabled(classic || !hasAccount);
  }
}

void HomePage::setCurrentInstanceName(const QString &name)
{
  if (m_homeInstanceName == name)
    return;
  m_homeInstanceName = name;
  refreshClassicPage();
}

QPixmap HomePage::roundedPixmap(const QPixmap &src, int radius)
{
  if (src.isNull())
    return src;
  QPixmap out(src.size());
  out.fill(Qt::transparent);
  QPainter p(&out);
  p.setRenderHint(QPainter::Antialiasing);
  QPainterPath path;
  path.addRoundedRect(0, 0, src.width(), src.height(), radius, radius);
  p.setClipPath(path);
  p.drawPixmap(0, 0, src);
  p.end();
  return out;
}

QWidget* HomePage::createClassicSkinPage()
{
  auto *page = new QWidget();
  auto *vlay = new QVBoxLayout(page);
  vlay->setContentsMargins(14, 12, 14, 10);
  vlay->setSpacing(6);
  vlay->addStretch(1);   // 内容整体垂直居中

  // 头像：带边框芯片的圆角头像（当前账户皮肤的头部正面）
  m_classicAvatar = new QLabel(page);
  m_classicAvatar->setObjectName("homeClassicAvatar");
  m_classicAvatar->setFixedSize(74, 74);
  m_classicAvatar->setAlignment(Qt::AlignCenter);
  vlay->addWidget(m_classicAvatar, 0, Qt::AlignHCenter);

  // 账户名
  m_classicName = new QLabel(page);
  m_classicName->setObjectName("homeClassicName");
  m_classicName->setAlignment(Qt::AlignCenter);
  vlay->addWidget(m_classicName, 0, Qt::AlignHCenter);

  // 启动游戏（复用顶栏主按钮样式；未选实例时主窗口会引导去实例选择页）
  // 宽度不锁死，按文字 + 内边距自适应，居中显示
  m_classicLaunchBtn = new QPushButton(tr("启动游戏"), page);
  m_classicLaunchBtn->setObjectName("launchGameBtn");
  m_classicLaunchBtn->setCursor(Qt::PointingHandCursor);
  m_classicLaunchBtn->setFixedHeight(32);
  connect(m_classicLaunchBtn, &QPushButton::clicked, this, &HomePage::launchRequested);
  vlay->addWidget(m_classicLaunchBtn, 0, Qt::AlignHCenter);

  // 实例图标行：实例选择 / 实例设置（芯片式图标按钮）
  // 实例助手入口不在这里：点「启动游戏」后，底部启动任务卡上就有该实例的助手入口
  auto *iconRow = new QHBoxLayout();
  iconRow->setSpacing(12);
  const auto makeIconBtn = [page](const QString &objectName, const QString &tip)
  {
    auto *btn = new QPushButton(page);
    btn->setObjectName(objectName);
    btn->setToolTip(tip);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setFixedSize(32, 32);
    btn->setIconSize(QSize(16, 16));
    return btn;
  };
  m_classicSelectBtn = makeIconBtn("homeClassicIconBtn", tr("实例选择"));
  m_classicSettingsBtn = makeIconBtn("homeClassicIconBtn", tr("实例设置"));
  connect(m_classicSelectBtn, &QPushButton::clicked, this, &HomePage::instanceSelectRequested);
  connect(m_classicSettingsBtn, &QPushButton::clicked, this, &HomePage::instanceSettingsRequested);
  iconRow->addStretch(1);
  iconRow->addWidget(m_classicSelectBtn);
  iconRow->addWidget(m_classicSettingsBtn);
  iconRow->addStretch(1);
  vlay->addLayout(iconRow);

  // 当前实例名（过长省略，悬停看全名）
  m_classicInstanceName = new QLabel(page);
  m_classicInstanceName->setObjectName("homeClassicInstanceName");
  m_classicInstanceName->setAlignment(Qt::AlignCenter);
  vlay->addWidget(m_classicInstanceName, 0, Qt::AlignHCenter);

  vlay->addStretch(1);
  refreshClassicIcons();
  refreshClassicPage();
  return page;
}

void HomePage::refreshClassicIcons()
{
  if (!m_classicSelectBtn || !m_classicSettingsBtn)
    return;
  const QColor themeColor(ThemeManager::instance()->currentThemeColor());
  const auto setIcon = [](QPushButton *btn, const QString &path, const QColor &color)
  {
    btn->setIcon(IconHelper::loadColoredIcon(path, color, 16));
  };
  setIcon(m_classicSelectBtn, ":/Images/Icons/instance_select.svg", themeColor);
  setIcon(m_classicSettingsBtn, ":/Images/Icons/instance_settings.svg", themeColor);
}

void HomePage::refreshModeSwitchIcons()
{
  if (!m_modeDefaultBtn || !m_modeClassicBtn)
    return;
  const QColor active(ThemeManager::instance()->currentThemeColor());
  const QColor idle = homeTextTertiaryColor();
  // 同一图标放两套配色：未选中（Off）用次级文字色，选中（On）用主题色，
  // 切换选中态时 QIcon 自动换色，无需手动刷新
  const auto setStateIcon = [](QPushButton *btn, const QString &path,
                               const QColor &idle, const QColor &active)
  {
    QIcon icon;
    icon.addPixmap(IconHelper::loadColoredIcon(path, idle, 18).pixmap(18, 18),
                   QIcon::Normal, QIcon::Off);
    icon.addPixmap(IconHelper::loadColoredIcon(path, active, 18).pixmap(18, 18),
                   QIcon::Normal, QIcon::On);
    btn->setIcon(icon);
    btn->setIconSize(QSize(18, 18));
  };
  setStateIcon(m_modeDefaultBtn, ":/Images/Icons/pose_idle.svg", idle, active);
  setStateIcon(m_modeClassicBtn, ":/Images/Icons/list_view.svg", idle, active);
}

void HomePage::refreshClassicPage()
{
  if (!m_classicAvatar || !m_classicName || !m_classicInstanceName)
    return;

  if (m_rustMode)
  {
    // Rust 版不共用 Java 账户：头像回退默认皮肤，名字显示 Rust 版账户
    const QImage skin = SkinDownloader::defaultSkin();
    const QImage head = SkinDownloader::cropHeadPortrait(skin, 64);
    if (!head.isNull())
      m_classicAvatar->setPixmap(roundedPixmap(QPixmap::fromImage(head), 14));
    const QString rustAccount = HorizonSession::instance()->accountName();
    m_classicName->setText(rustAccount.isEmpty() ? tr("Rust 版") : rustAccount);
  }
  else
  {
    // 头像 + 账户名：取默认账户的皮肤头部正面（无账户时回退默认皮肤）
    const AccountInfo acc = SettingsManager::instance()->getDefaultAccount();
    const QImage skin = SkinDownloader::loadSkinForAccount(acc.username, acc.uuid);
    const QImage head = SkinDownloader::cropHeadPortrait(skin, 64);
    if (!head.isNull())
      m_classicAvatar->setPixmap(roundedPixmap(QPixmap::fromImage(head), 14));
    m_classicName->setText(acc.username.isEmpty() ? tr("未登录") : acc.username);
  }

  // 当前实例名：面板宽度固定，直接按内容宽度省略
  QFontMetrics fm(m_classicInstanceName->font());
  const int avail = kSkinPanelWidth - 40;
  if (m_homeInstanceName.isEmpty())
  {
    m_classicInstanceName->setText(m_rustMode ? tr("未选择 Rust 实例") : tr("未选择实例"));
    m_classicInstanceName->setToolTip(QString());
  }
  else
  {
    m_classicInstanceName->setText(fm.elidedText(m_homeInstanceName, Qt::ElideMiddle, avail));
    m_classicInstanceName->setToolTip(m_homeInstanceName);
  }
}

void HomePage::updateCarousel()
{
  if (m_carouselPaths.isEmpty())
  {
    return;
  }
  m_currentCarouselIndex = (m_currentCarouselIndex + 1) % m_carouselPaths.size();
  setCarouselIndex(m_currentCarouselIndex);
}

void HomePage::setCarouselIndex(int index)
{
  if (index < 0 || index >= m_carouselPaths.size())
  {
    return;
  }
  m_currentCarouselIndex = index;

  QPixmap pixmap(m_carouselPaths[index]);
  if (pixmap.isNull() || !m_carouselView)
  {
    return;
  }

  // 更新指示点
  for (int i = 0; i < m_carouselDots.size(); ++i)
  {
    bool active = (i == index);
    m_carouselDots[i]->setProperty("active", active ? "true" : "false");
    m_carouselDots[i]->style()->unpolish(m_carouselDots[i]);
    m_carouselDots[i]->style()->polish(m_carouselDots[i]);
  }

  // 首次显示没有上一张，直接显示，不做切换动画
  if (!m_carouselView->hasPixmap())
  {
    m_carouselView->setPixmapInstant(pixmap);
    return;
  }
  m_carouselView->slideTo(pixmap);
}

// ============================================================================
// Section 2: 快捷入口
// ============================================================================

QWidget* HomePage::createQuickLinksSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  auto *titleLabel = new OutlinedLabel(tr("资源下载"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  m_quickLinksContainer = new QWidget();
  m_quickLinksContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_quickLinksLayout = new FlowLayout(m_quickLinksContainer, 0, 12, 12);
  rebuildQuickLinksContent();
  vlay->addWidget(m_quickLinksContainer);

  return section;
}

void HomePage::setBedrockMode(bool bedrock)
{
  m_bedrockMode = bedrock;
  // 三个版本互斥：切到基岩版时关掉 Rust 版入口
  if (bedrock)
    m_rustMode = false;
  rebuildQuickLinksContent();
}

void HomePage::setRustMode(bool rust)
{
  if (m_rustMode == rust)
    return;
  m_rustMode = rust;
  if (rust)
  {
    m_bedrockMode = false;
    // 启动面板要显示 Rust 版当前登录的账号，进模式时顺手拉一次账号列表
    HorizonSession::instance()->refreshAccount();
  }
  // 快捷入口、最近游玩与启动面板都换成 Rust 版数据
  rebuildQuickLinksContent();
  if (m_skinModeRow)
    m_skinModeRow->setVisible(!rust);
  refreshSkinPanel();
  if (m_recentPlaysLayout)
  {
    m_recentPlaysForceRebuild = true;
    rebuildRecentPlaysContent();
  }
}

void HomePage::rebuildQuickLinksContent()
{
  if (!m_quickLinksLayout)
  {
    return;
  }

  // 清除现有卡片（直接删：删完马上要按新顺序重建，deleteLater 会让旧卡片还留在树上）
  while (QLayoutItem *item = m_quickLinksLayout->takeAt(0)) {
    if (QWidget *w = item->widget()) {
      m_quickLinksLayout->removeWidget(w);
      delete w;
    }
    delete item;
  }

  struct QuickLinkEntry
  {
    QString id;
    QString icon;
    QString label;
    void (HomePage::*signal)();
  };

  QList<QuickLinkEntry> entries;
  if (m_rustMode)
  {
    // Rust 版模式：与侧边栏「资源」一一对应（新游戏 / 社区资源）
    entries = {
      {"rust:install",       "nav_install",       tr("安装新实例"), &HomePage::rustInstallVersionRequested},
      {"rust:downloadModpack", "nav_download",    tr("下载整合包"), &HomePage::rustModpackDownloadRequested},
      {"rust:importModpack", "nav_import",        tr("导入整合包"), &HomePage::rustModpackImportRequested},
      {"rust:mods",          "nav_mods",          tr("模组"),       &HomePage::rustModsRequested},
      {"rust:resourcepacks", "nav_resourcepacks", tr("资源包"),     &HomePage::rustResourcepacksRequested},
      {"rust:shaders",       "nav_shaders",       tr("光影包"),     &HomePage::rustShadersRequested},
      {"rust:datapacks",     "nav_datapacks",     tr("数据包"),     &HomePage::rustDatapacksRequested},
    };
  }
  else if (m_bedrockMode)
  {
    // 基岩版模式：只展示基岩版资源入口
    entries = {
      {"bedrock:install",       "nav_install",       tr("安装新实例"), &HomePage::installVersionClicked},
      {"bedrock:resourcepacks", "nav_resourcepacks", tr("资源包"),     &HomePage::bedrockResourcepacksClicked},
      {"bedrock:textures",      "nav_textures",      tr("材质包"),     &HomePage::texturesClicked},
      {"bedrock:worlds",        "nav_worlds",        tr("地图"),       &HomePage::bedrockWorldsClicked},
      {"bedrock:scripts",       "nav_scripts",       tr("脚本"),       &HomePage::scriptsClicked},
    };
  }
  else
  {
    // Java 版模式：原有入口
    entries = {
      {"java:install",       "nav_install",      tr("安装新实例"),  &HomePage::installNewInstanceClicked},
      {"java:downloadModpack", "nav_download",   tr("下载整合包"),  &HomePage::downloadModpackClicked},
      {"java:importModpack", "nav_import",       tr("导入整合包"),  &HomePage::importModpackClicked},
      {"java:mods",          "nav_mods",         tr("模组"),        &HomePage::modsClicked},
      {"java:datapacks",     "nav_datapacks",    tr("数据包"),      &HomePage::datapacksClicked},
      {"java:resourcepacks", "nav_resourcepacks", tr("资源包"),     &HomePage::resourcepacksClicked},
      {"java:shaders",       "nav_shaders",      tr("光影包"),      &HomePage::shadersClicked},
      {"java:worlds",        "nav_worlds",       tr("世界"),        &HomePage::worldsClicked},
    };
  }

  const QString key = quickLinksOrderKey();
  UiLayoutStore *store = UiLayoutStore::instance();
  const bool editMode = store->isEditMode();
  const QString hiddenScope = QStringLiteral("homeSmall/") + key;
  const QStringList order = store->homeSmallOrder(key);
  QList<QuickLinkEntry> ordered;
  QSet<QString> used;
  for (const QString &id : order)
  {
    for (const QuickLinkEntry &entry : entries)
    {
      if (entry.id == id && !used.contains(id))
      {
        ordered.append(entry);
        used.insert(id);
        break;
      }
    }
  }
  for (const QuickLinkEntry &entry : entries)
  {
    if (!used.contains(entry.id))
    {
      ordered.append(entry);
      used.insert(entry.id);
    }
  }

  for (const QuickLinkEntry &entry : ordered)
  {
    const bool userHidden = store->isItemHidden(hiddenScope, entry.id);
    if (userHidden && !editMode)
      continue;
    QString iconPath = QString(":/Images/Icons/%1.svg").arg(entry.icon);
    auto *card = createQuickLinkCard(iconPath, entry.label, nullptr);
    card->setProperty("uiEditKind", QStringLiteral("homeSmall"));
    card->setProperty("uiEditId", entry.id);
    card->setProperty("uiEditParent", key);
    card->setProperty("editHidden", userHidden && editMode);
    QObject::connect(static_cast<QPushButton*>(card), &QPushButton::clicked, this,
                     [this, entry, key]() {
                       UiLayoutStore *store = UiLayoutStore::instance();
                       if (store->isEditMode()) {
                         store->select(QStringLiteral("homeSmall"), entry.id, key);
                         return;
                       }
                       (this->*entry.signal)();
                     });
    m_quickLinksLayout->addWidget(card);
  }

  applyEditSelection();
}

QWidget* HomePage::createQuickLinkCard(const QString &iconPath, const QString &label,
                                       const char * /*signal*/)
{
  auto *card = new QPushButton();
  card->setObjectName("quickLinkCard");
  card->setMinimumSize(100, 90);
  card->setCursor(Qt::PointingHandCursor);
  card->setFlat(true);
  card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

  auto *cardLayout = new QVBoxLayout(card);
  cardLayout->setContentsMargins(8, 12, 8, 8);
  cardLayout->setSpacing(6);
  cardLayout->setAlignment(Qt::AlignCenter);

  auto *iconLabel = new QLabel();
  iconLabel->setObjectName("quickLinkIcon");
  iconLabel->setPixmap(QPixmap(iconPath).scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
  iconLabel->setAlignment(Qt::AlignCenter);
  cardLayout->addWidget(iconLabel);

  auto *textLabel = new QLabel(label);
  textLabel->setObjectName("quickLinkLabel");
  textLabel->setAlignment(Qt::AlignCenter);
  textLabel->setWordWrap(true);
  cardLayout->addWidget(textLabel);

  return card;
}

// ============================================================================
// Section 3: 最近游玩
// ============================================================================

QWidget* HomePage::createRecentPlaysSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  auto *titleLabel = new OutlinedLabel(tr("最近游玩"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  m_recentPlaysContainer = new QWidget();
  // 间距取首页横排卡片流的统一值（好友 / 热门帖同源），保证卡片宽度一致
  m_recentPlaysLayout = new FlowLayout(m_recentPlaysContainer, 0,
                                       UiMetrics::kHomeStripSpacing,
                                       UiMetrics::kHomeStripSpacing);
  m_recentPlaysLayout->setContentsMargins(0, 0, 0, 0);
  m_recentPlaysContainer->installEventFilter(this);
  vlay->addWidget(m_recentPlaysContainer);

  rebuildRecentPlaysContent();

  return section;
}

// ============================================================================
// Section 3.1: 好友栏（紧跟在最近游玩下面）
// ============================================================================

QWidget* HomePage::createFriendsSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(0);

  // 好友栏：标题 + 好友卡片流（点卡片聊天 / 好友开房时「一起玩」）
  m_friendsPanel = new HomeFriendsPanel(section);
  connect(m_friendsPanel, &HomeFriendsPanel::friendChatRequested,
          this, &HomePage::friendChatRequested);
  connect(m_friendsPanel, &HomeFriendsPanel::joinRoomRequested,
          this, &HomePage::friendRoomJoinRequested);
  connect(m_friendsPanel, &HomeFriendsPanel::loginRequested,
          this, &HomePage::friendPanelLoginRequested);
  connect(m_friendsPanel, &HomeFriendsPanel::openFriendsPageRequested,
          this, &HomePage::friendPanelOpenRequested);
  vlay->addWidget(m_friendsPanel);

  return section;
}

// ============================================================================
// Section 3.2: 论坛热门帖栏（紧跟在好友栏下面）
// ============================================================================

QWidget* HomePage::createHotThreadsSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(0);

  // 论坛热门帖栏：标题 + 热门帖子卡片流（点卡片进帖子详情）
  m_hotThreadsPanel = new HomeHotThreadsPanel(section);
  connect(m_hotThreadsPanel, &HomeHotThreadsPanel::threadOpenRequested,
          this, &HomePage::forumHotThreadOpenRequested);
  connect(m_hotThreadsPanel, &HomeHotThreadsPanel::viewAllRequested,
          this, &HomePage::forumHotThreadsViewAllRequested);
  vlay->addWidget(m_hotThreadsPanel);

  return section;
}

int HomePage::calculateRecentPlayCardWidth() const
{
  if (!m_recentPlaysContainer)
    return UiMetrics::kHomeStripCardWidth;

  const int containerW = m_recentPlaysContainer->width();
  if (containerW <= 0)
    return UiMetrics::kHomeStripCardWidth;

  const QMargins margins = m_recentPlaysLayout ? m_recentPlaysLayout->contentsMargins() : QMargins();
  const int availW = containerW - margins.left() - margins.right();
  // 与好友 / 热门帖同源：三个栏目卡片宽度一致
  return UiMetrics::homeStripCardWidth(availW);
}

int HomePage::calculateRecentPlayColumnCount() const
{
  if (!m_recentPlaysContainer)
    return 1;

  const int containerW = m_recentPlaysContainer->width();
  if (containerW <= 0)
    return 1;

  const QMargins margins = m_recentPlaysLayout ? m_recentPlaysLayout->contentsMargins() : QMargins();
  return UiMetrics::homeStripColumns(containerW - margins.left() - margins.right());
}

void HomePage::rebuildRecentPlaysContent()
{
  if (!m_recentPlaysLayout)
  {
    return;
  }

  if (m_recentPlaysResizing)
    return;

  // Rust 版：最近游玩位置展示 Rust 实例（没有 Java 存档可列）
  if (m_rustMode)
  {
    rebuildRustInstanceContent();
    return;
  }

  // 一行能摆几张就只显示几张，不换到第二行（与好友 / 热门帖同样的规则）
  const int columns = calculateRecentPlayColumnCount();
  const int count = m_recentPlays.isEmpty() ? 0 : qMin(m_recentPlays.size(), columns);
  const int cardW = calculateRecentPlayCardWidth();

  // 数据与卡片宽度都没变化时跳过重建，避免 resize/页面显示触发的无谓刷新
  if (!m_recentPlaysForceRebuild
      && cardW == m_recentPlaysBuiltWidth
      && count == m_recentPlaysBuiltCount)
  {
    return;
  }

  m_recentPlaysResizing = true;

  // 清除现有内容
  QLayoutItem *item;
  while ((item = m_recentPlaysLayout->takeAt(0)) != nullptr)
  {
    if (item->widget())
    {
      item->widget()->deleteLater();
    }
    delete item;
  }

  if (m_recentPlays.isEmpty())
  {
    auto *placeholder = new QLabel(tr("暂无游玩记录"));
    placeholder->setObjectName("homeEmptyLabel");
    placeholder->setAlignment(Qt::AlignCenter);
    m_recentPlaysLayout->addWidget(placeholder);
    m_recentPlaysForceRebuild = false;
    m_recentPlaysBuiltWidth = cardW;
    m_recentPlaysBuiltCount = 0;
    m_recentPlaysResizing = false;
    if (m_recentPlaysContainer)
      m_recentPlaysContainer->updateGeometry();
    return;
  }

  // ── 横排卡片：一行按容器宽度摆满（banner 渐变 + logo + 名称 + 最近游玩时间） ──
  for (int i = 0; i < count; ++i)
  {
    const RecentPlayEntry &entry = m_recentPlays[i];

    QWidget *card = buildRecentPlayCard(entry, m_recentPlaysContainer, cardW);
    m_recentPlaysLayout->addWidget(card);
  }

  m_recentPlaysForceRebuild = false;
  m_recentPlaysBuiltWidth = cardW;
  m_recentPlaysBuiltCount = count;
  m_recentPlaysResizing = false;
  // 让父布局重新查询本区域的 sizeHint（换行导致高度变化时高度才能正确传导）
  if (m_recentPlaysContainer)
    m_recentPlaysContainer->updateGeometry();
}

namespace {
/* Rust 实例卡片上「版本 · 状态」那行的状态文案（与实例列表口径一致） */
QString rustInstanceStateText(const HorizonInstance &inst)
{
  if (inst.tag.isEmpty())
    return QCoreApplication::translate("HomePage", "未绑定版本");
  if (!HorizonPaths::isTagInstalled(inst.tag))
    return QCoreApplication::translate("HomePage", "版本未安装");
  if (!HorizonPaths::isTagPrepared(inst.tag))
    return QCoreApplication::translate("HomePage", "待准备资源");
  return QCoreApplication::translate("HomePage", "可启动");
}
} // namespace

// Rust 版：把「最近游玩」换成 Rust 实例卡片（最近玩过的排在前面）
void HomePage::rebuildRustInstanceContent()
{
  if (!m_recentPlaysLayout || m_recentPlaysResizing)
    return;

  QVector<HorizonInstance> list = HorizonInstanceManager::instance()->instances();
  std::sort(list.begin(), list.end(), [](const HorizonInstance &a, const HorizonInstance &b)
  {
    if (a.lastPlayed.isValid() != b.lastPlayed.isValid())
      return a.lastPlayed.isValid();
    return a.lastPlayed > b.lastPlayed;
  });

  const int columns = qMax(1, calculateRecentPlayColumnCount());
  const int cardW = calculateRecentPlayCardWidth();
  const int count = list.isEmpty() ? 0 : qMin(int(list.size()), columns);

  // 卡片会展示的字段拼成指纹：名字 / 版本 / 上次游玩 / 状态任一变化才重建
  QStringList parts;
  parts.reserve(list.size());
  for (const HorizonInstance &inst : list)
  {
    parts << QStringLiteral("%1|%2|%3|%4|%5")
                 .arg(inst.id, inst.name, inst.tag,
                      inst.lastPlayed.toString(Qt::ISODate),
                      rustInstanceStateText(inst));
  }
  const QString signature = parts.join(QLatin1Char('\n'));

  // 宽度、张数和数据都没变化时直接返回。
  // 「先清空再加卡」会让容器高度在「空」和「一排卡片」之间来回跳，
  // 每次 Resize 又触发一次重建，就成了停不下来的抽搐（Java 版靠同样的判断避免）；
  // 另外每次重建都要去查版本目录，跳过也能省掉这些磁盘 IO。
  if (!m_recentPlaysForceRebuild
      && cardW == m_recentPlaysBuiltWidth
      && count == m_recentPlaysBuiltCount
      && signature == m_rustBuiltSignature)
  {
    return;
  }

  m_recentPlaysResizing = true;

  QLayoutItem *item;
  while ((item = m_recentPlaysLayout->takeAt(0)) != nullptr)
  {
    if (item->widget())
      item->widget()->deleteLater();
    delete item;
  }

  if (list.isEmpty())
  {
    auto *empty = new QWidget(m_recentPlaysContainer);
    auto *row = new QHBoxLayout(empty);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);
    auto *label = new QLabel(
#ifdef Q_OS_ANDROID
        tr("Rust 版的实例由内置启动器管理；点「打开 Rust 版」进入它自己的实例、模组和存档页"),
#else
        tr("还没有 Rust 版实例，先安装版本再新建一个实例"),
#endif
        empty);
    label->setObjectName("homeEmptyLabel");
    row->addWidget(label);
    auto *installBtn = new QPushButton(tr("安装新实例"), empty);
    installBtn->setObjectName("recentPlayLaunchBtn");
    installBtn->setCursor(Qt::PointingHandCursor);
    connect(installBtn, &QPushButton::clicked, this, &HomePage::rustInstallVersionRequested);
    row->addWidget(installBtn);
    row->addStretch();
    m_recentPlaysLayout->addWidget(empty);
  }
  else
  {
    for (int i = 0; i < count; ++i)
      m_recentPlaysLayout->addWidget(buildRustInstanceCard(list[i], m_recentPlaysContainer, cardW));
  }

  m_recentPlaysBuiltWidth = cardW;
  m_recentPlaysBuiltCount = count;
  m_rustBuiltSignature = signature;
  m_recentPlaysForceRebuild = false;
  m_recentPlaysResizing = false;
  if (m_recentPlaysContainer)
    m_recentPlaysContainer->updateGeometry();
}

// Rust 实例卡片：外观与 Java 版最近游玩卡片一致（封面 + 名称 + 启动按钮）
QWidget* HomePage::buildRustInstanceCard(const HorizonInstance &inst, QWidget *parent,
                                         int cardWidth)
{
  const QColor accent(QStringLiteral("#EA580C"));
  QColor c1 = accent;
  QColor c2 = accent.darker(130);
  MasonryContentCard::shapePairForTheme(c1, c2);

  const int bannerH = 110;
  auto *card = new QWidget(parent);
  card->setObjectName("recentPlayCard");
  card->setFixedWidth(cardWidth);
  card->setToolTip(tr("Rust 版实例"));
  MasonryContentCard::applyShadow(card);

  auto *cardLayout = new QVBoxLayout(card);
  cardLayout->setContentsMargins(1, 1, 1, 1);
  cardLayout->setSpacing(0);

  auto *banner = new QLabel(card);
  banner->setObjectName("recentPlayBanner");
  banner->setFixedHeight(bannerH);
  banner->setPixmap(MasonryContentCard::makeBannerPixmap(c1, c2, cardWidth - 2, bannerH));

  auto *logo = new QLabel(banner);
  logo->setObjectName("contentCardLogo");
  logo->setAlignment(Qt::AlignCenter);
  const int badgeSize = MasonryContentCard::logoSizeFor(true, bannerH);
  logo->setPixmap(MasonryContentCard::makeLogoPixmap(c1, c2, QStringLiteral("R"), badgeSize));
  MasonryContentCard::placeLogo(logo, true, cardWidth - 2, bannerH);
  logo->raise();

  cardLayout->addWidget(banner);

  auto *body = new QWidget(card);
  auto *bv = new QVBoxLayout(body);
  bv->setContentsMargins(12, 12, 12, 10);
  bv->setSpacing(6);

  auto *nameLabel = new QLabel(inst.name, body);
  nameLabel->setObjectName("recentPlayName");
  bv->addWidget(nameLabel);

  // 版本 + 状态：和实例列表里的说法保持一致
  const QString state = rustInstanceStateText(inst);

  auto *metaLabel = new QLabel(
      inst.tag.isEmpty() ? state : QStringLiteral("%1 · %2").arg(inst.tag, state), body);
  metaLabel->setObjectName("recentPlayTime");
  bv->addWidget(metaLabel);

  auto *timeLabel = new QLabel(
      tr("上次游玩 %1").arg(inst.lastPlayed.isValid()
                                ? inst.lastPlayed.toString(QStringLiteral("yyyy-MM-dd HH:mm"))
                                : tr("从未游玩")),
      body);
  timeLabel->setObjectName("recentPlayTime");
  bv->addWidget(timeLabel);
  bv->addStretch();

  auto *btnLayout = new QHBoxLayout();
  btnLayout->setSpacing(6);
  btnLayout->setContentsMargins(0, 4, 0, 0);

  auto *playBtn = new QPushButton(body);
  playBtn->setObjectName("recentPlayLaunchBtn");
  playBtn->setToolTip(tr("启动这个实例"));
  playBtn->setCursor(Qt::PointingHandCursor);
  playBtn->setText(tr("启动"));
  playBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/quick_launch.svg",
                                               QColor(255, 255, 255), 14));
  playBtn->setIconSize(QSize(14, 14));
  const QString id = inst.id;
  connect(playBtn, &QPushButton::clicked, this,
          [this, id]() { emit rustInstanceLaunchRequested(id); });
  btnLayout->addWidget(playBtn);

  auto *moreBtn = new QPushButton(body);
  moreBtn->setObjectName("recentPlayActionBtn");
  moreBtn->setFixedSize(28, 28);
  moreBtn->setToolTip(tr("更多操作"));
  moreBtn->setCursor(Qt::PointingHandCursor);
  moreBtn->setIcon(IconHelper::loadColoredIcon(
      ":/Images/Icons/grid.svg", QColor(ThemeManager::instance()->currentThemeColor()), 16));
  moreBtn->setIconSize(QSize(16, 16));
  connect(moreBtn, &QPushButton::clicked, this, [this, id, inst, moreBtn]()
  {
    QMenu menu(this);
    QAction *launch = menu.addAction(tr("启动游戏"));
    QAction *all = menu.addAction(tr("全部实例"));
    menu.addSeparator();
    QAction *health = menu.addAction(tr("启动前体检"));
    QAction *logs = menu.addAction(tr("日志与诊断"));
    QAction *saves = menu.addAction(tr("存档与内容"));
    QAction *shortcut = menu.addAction(tr("发送快捷启动到桌面"));
    menu.addSeparator();
    QAction *folder = menu.addAction(tr("打开实例文件夹"));
    QAction *picked = menu.exec(moreBtn->mapToGlobal(QPoint(0, moreBtn->height())));
    if (!picked)
      return;
    if (picked == launch)
      emit rustInstanceLaunchRequested(id);
    else if (picked == all)
      emit rustInstancesRequested();
    else if (picked == health)
      emit rustInstanceHealthCheckRequested(id);
    else if (picked == logs)
      emit rustInstanceLogsRequested(id);
    else if (picked == saves)
      emit rustInstanceSavesRequested(id);
    else if (picked == shortcut)
    {
      QPixmap icon;
      if (!inst.iconPath.isEmpty() && QFile::exists(inst.iconPath))
        icon.load(inst.iconPath);
      if (icon.isNull())
        icon = IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/edition_rust.svg"),
                                           QColor(QStringLiteral("#EA580C")), 192)
                   .pixmap(192, 192);
      QString message;
      if (QuickLaunchManager::createRustInstanceShortcut(
              inst.id, inst.name, HorizonPaths::instanceDir(inst.id), icon, &message))
      {
        AppMessageBox::information(
            this, tr("已发送到桌面"),
            tr("桌面已生成「%1」快捷启动文件，双击它就会启动这个 Rust 版实例。")
                .arg(inst.name));
      }
      else
      {
        AppMessageBox::warning(this, tr("发送失败"), message);
      }
    }
    else if (picked == folder)
      emit rustInstanceFolderRequested(id);
  });
  btnLayout->addWidget(moreBtn);
  btnLayout->addStretch();

  bv->addLayout(btnLayout);
  cardLayout->addWidget(body);
  return card;
}

// 延迟一拍执行重建：合并连续 resize，并保证不在布局激活过程中改动布局
void HomePage::scheduleRecentPlaysRebuild(){
  if (m_recentPlaysRebuildPending)
    return;
  m_recentPlaysRebuildPending = true;
  QTimer::singleShot(0, this, [this]() {
    m_recentPlaysRebuildPending = false;
    rebuildRecentPlaysContent();
  });
}

// 重新扫描最近游玩数据；扫描在后台线程完成，有变化时自动强制重建卡片
void HomePage::reloadRecentPlaysIfChanged()
{
  loadRecentPlays();
}

void HomePage::showEvent(QShowEvent *event)
{
  QWidget::showEvent(event);

  // 首页可见期间才轮询好友与联机大厅
  if (m_friendsPanel)
    m_friendsPanel->setActive(true);
  // 论坛热门帖同样只在首页可见期间轮询
  if (m_hotThreadsPanel)
    m_hotThreadsPanel->setActive(true);

  // 硬件采样含 GPU 计数器枚举，首次执行会阻塞主线程一段时间；
  // 延迟到首页显示之后再启动，避免拖慢软件启动
  if (!m_perfMonitorStarted)
  {
    m_perfMonitorStarted = true;
    QTimer::singleShot(500, this, [this]() {
      if (m_hardwareMonitor)
        m_hardwareMonitor->start(2000);
    });
  }

  // 首页显示时重新扫描：实例文件夹可能在构造之后才被添加
  // （新手引导、实例选择页手动添加），否则卡片会停留在“暂无游玩记录”。
  if (m_recentPlaysRefreshPending)
    return;
  m_recentPlaysRefreshPending = true;
  QTimer::singleShot(0, this, [this]() {
    m_recentPlaysRefreshPending = false;
    if (m_rustMode)
    {
      m_recentPlaysForceRebuild = true;
      rebuildRecentPlaysContent();
    }
    else
    {
      reloadRecentPlaysIfChanged();
    }
  });
  // 皮肤可能在皮肤编辑器/账户页中被更改，回首页时同步一次预览
  refreshSkinPanel();
  // 官方新闻：数据过期（默认 30 分钟）时顺手更新一次，新鲜则直接复用缓存
  NewsFeed::instance()->refresh(false);
  // 官网公告：公告栏首次显示时自己是隐藏的（等数据），这里统一拉起一次请求
  AnnouncementFeed::instance()->refresh(false);
}

void HomePage::hideEvent(QHideEvent *event)
{
  QWidget::hideEvent(event);
  // 离开首页后停掉好友轮询，避免后台一直请求论坛
  if (m_friendsPanel)
    m_friendsPanel->setActive(false);
  // 论坛热门帖的轮询也一样停掉
  if (m_hotThreadsPanel)
    m_hotThreadsPanel->setActive(false);
}

/* 最近游玩卡片构建（一行横排，宽度与好友 / 热门帖卡片一致；parent 为挂载图层） */
QWidget* HomePage::buildRecentPlayCard(const RecentPlayEntry &entry, QWidget *parent, int cardWidth)
{
    ModInfo seed;
    seed.id = entry.name;
    seed.source = QStringLiteral("local");
    QColor c1, c2;
    MasonryContentCard::paletteFor(seed, c1, c2);

    const int bannerH = 110;
    const int kCardW = cardWidth;
    auto *card = new QWidget(parent);
    card->setObjectName("recentPlayCard");
    card->setFixedWidth(kCardW);
    card->setCursor(Qt::PointingHandCursor);
    card->setToolTip(tr("所属实例：%1").arg(entry.instanceName));
    MasonryContentCard::applyShadow(card);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);   // banner 内缩，露出卡片边框
    cardLayout->setSpacing(0);

    auto *banner = new QLabel(card);
    banner->setObjectName("recentPlayBanner");
    banner->setFixedHeight(bannerH);
    QPixmap iconPix;
    if (!entry.iconPath.isEmpty() && iconPix.load(entry.iconPath) && !iconPix.isNull())
    {
      // 存档图标直接作为封面（顶部圆角裁剪，对齐卡片 16px 边框圆角）
      const int bw = kCardW - 2;
      QPixmap cover(bw, bannerH);
      cover.fill(Qt::transparent);
      QPainter p(&cover);
      p.setRenderHint(QPainter::Antialiasing);
      p.setRenderHint(QPainter::SmoothPixmapTransform);
      QPainterPath clip;
      clip.addRoundedRect(0, 0, bw, bannerH, 16, 16);
      p.setClipPath(clip);
      QPixmap scaled = iconPix.scaled(bw, bannerH,
                                      Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
      p.drawPixmap((bw - scaled.width()) / 2, (bannerH - scaled.height()) / 2, scaled);
      p.end();
      banner->setPixmap(cover);
    }
    else
    {
      banner->setPixmap(MasonryContentCard::makeBannerPixmap(c1, c2, kCardW - 2, bannerH));
    }
    cardLayout->addWidget(banner);

    auto *body = new QWidget(card);
    auto *bv = new QVBoxLayout(body);
    bv->setContentsMargins(12, 12, 12, 10);
    bv->setSpacing(6);

    auto *nameLabel = new QLabel(entry.name, body);
    nameLabel->setObjectName("recentPlayName");
    bv->addWidget(nameLabel);

    auto *timeLabel = new QLabel(body);
    timeLabel->setObjectName("recentPlayTime");
    timeLabel->setText(tr("上次游玩 %1").arg(entry.lastPlayed.isEmpty() ? tr("从未游玩") : entry.lastPlayed));
    bv->addWidget(timeLabel);
    bv->addStretch();

    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(6);
    btnLayout->setContentsMargins(0, 4, 0, 0);
    QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto createActionBtn = [&](const QString &iconPath, const QString &tooltip) -> QPushButton* {
      auto *btn = new QPushButton();
      btn->setObjectName("recentPlayActionBtn");
      btn->setFixedSize(28, 28);
      btn->setToolTip(tooltip);
      btn->setCursor(Qt::PointingHandCursor);
      btn->setIcon(IconHelper::loadColoredIcon(iconPath, themeColor, 16));
      btn->setIconSize(QSize(16, 16));
      return btn;
    };

    // 启动按钮（主色填充圆角，图标 + 文字）
    auto *playBtn = new QPushButton();
    playBtn->setObjectName("recentPlayLaunchBtn");
    playBtn->setToolTip(tr("快捷启动"));
    playBtn->setCursor(Qt::PointingHandCursor);
    playBtn->setText(tr("启动"));
    playBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/quick_launch.svg",
                     QColor(255, 255, 255), 14));
    playBtn->setIconSize(QSize(14, 14));
    QObject::connect(playBtn, &QPushButton::clicked, [this, entry]() {
      if (entry.type == tr("服务器"))
        emit recentPlayQuickLaunchServerClicked(entry.serverAddress, entry.serverPort, entry.instancePath);
      else
        emit recentPlayQuickLaunchClicked(entry.name, entry.instancePath);
    });

    // 固定按钮（固定后置顶显示，再次点击取消固定）
    const bool pinned = m_pinnedRecentKeys.contains(recentPlayKey(entry));
    auto *pinBtn = createActionBtn(pinned ? ":/Images/Icons/pin_filled.svg" : ":/Images/Icons/pin.svg",
                                   pinned ? tr("取消固定") : tr("固定到最近游玩"));
    if (pinned)
      pinBtn->setObjectName("recentPlayActionBtnPinned");
    QObject::connect(pinBtn, &QPushButton::clicked, [this, entry]() {
      toggleRecentPlayPin(recentPlayKey(entry));
    });

    auto *moreBtn = createActionBtn(":/Images/Icons/list.svg", tr("更多操作"));
    QObject::connect(moreBtn, &QPushButton::clicked, [this, entry, moreBtn]() {
      showRecentPlayMenu(entry, moreBtn->mapToGlobal(QPoint(0, moreBtn->height() + 4)));
    });

    // 整张卡片也能右键：不用非得瞄准右上角的小按钮
    card->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(card, &QWidget::customContextMenuRequested, [this, entry, card](const QPoint &pos) {
      showRecentPlayMenu(entry, card->mapToGlobal(pos));
    });
    btnLayout->addStretch();
    btnLayout->addWidget(pinBtn);
    btnLayout->addWidget(moreBtn);
    btnLayout->addWidget(playBtn);
    bv->addLayout(btnLayout);

    cardLayout->addWidget(body);
    return card;
}

/* 最近游玩的右键菜单：卡片右键与「更多」按钮共用 */
void HomePage::showRecentPlayMenu(const RecentPlayEntry &entry, const QPoint &globalPos)
{
    const bool isServer = (entry.type == tr("服务器"));
    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    auto icon = [&](const QString &path, const QColor &color = QColor()) {
        return IconHelper::loadColoredIcon(path, color.isValid() ? color : themeColor, 16);
    };

    QMenu menu(this);

    QAction *launchAct = menu.addAction(icon(":/Images/Icons/play.svg"), tr("快捷启动"));
    menu.addSeparator();

    // ── 打开位置：只放真实存在的目录 ──
    QMenu *openMenu = menu.addMenu(icon(":/Images/Icons/folder.svg"), tr("打开位置"));
    QAction *openSaveAct = nullptr;
    if (!isServer && !entry.savePath.isEmpty() && QDir(entry.savePath).exists())
        openSaveAct = openMenu->addAction(tr("存档文件夹"));
    QAction *openInstanceAct = nullptr;
    if (!entry.instancePath.isEmpty() && QDir(entry.instancePath).exists())
        openInstanceAct = openMenu->addAction(tr("实例文件夹"));
    QAction *openLogsAct = nullptr;
    if (!entry.instancePath.isEmpty() && QDir(entry.instancePath + "/logs").exists())
        openLogsAct = openMenu->addAction(tr("日志文件夹"));

    const bool pinned = m_pinnedRecentKeys.contains(recentPlayKey(entry));
    QAction *pinAct = menu.addAction(icon(pinned ? ":/Images/Icons/pin_filled.svg"
                                                 : ":/Images/Icons/pin.svg"),
                                     pinned ? tr("取消固定") : tr("固定到最近游玩"));

    QMenu *copyMenu = menu.addMenu(icon(":/Images/Icons/copy.svg"), tr("复制"));
    QAction *copyNameAct = copyMenu->addAction(isServer ? tr("服务器地址") : tr("存档名称"));
    QAction *copyPathAct = copyMenu->addAction(tr("实例路径"));

    menu.addSeparator();
    QAction *manageAct = menu.addAction(isServer ? tr("服务器管理") : tr("存档管理"));
    QAction *settingsAct = menu.addAction(icon(":/Images/Icons/instance_settings.svg"),
                                          tr("实例设置"));

    QAction *chosen = menu.exec(globalPos);
    if (!chosen) return;

    if (chosen == launchAct)
    {
        if (isServer)
            emit recentPlayQuickLaunchServerClicked(entry.serverAddress, entry.serverPort, entry.instancePath);
        else
            emit recentPlayQuickLaunchClicked(entry.name, entry.instancePath);
    }
    else if (chosen == openSaveAct)
    {
        emit recentPlayOpenFolderClicked(entry.savePath);
    }
    else if (chosen == openInstanceAct)
    {
        emit recentPlayOpenFolderClicked(entry.instancePath);
    }
    else if (chosen == openLogsAct)
    {
        emit recentPlayOpenFolderClicked(entry.instancePath + "/logs");
    }
    else if (chosen == pinAct)
    {
        toggleRecentPlayPin(recentPlayKey(entry));
    }
    else if (chosen == copyNameAct)
    {
        emit recentPlayCopyNameClicked(isServer ? entry.serverAddress : entry.name);
    }
    else if (chosen == copyPathAct)
    {
        emit recentPlayCopyPathClicked(entry.instancePath);
    }
    else if (chosen == manageAct)
    {
        if (isServer)
            emit recentPlayServerSettingsClicked(entry.instancePath);
        else
            emit recentPlaySettingsClicked(entry.instancePath);
    }
    else if (chosen == settingsAct)
    {
        emit recentPlayInstanceSettingsClicked(entry.instancePath);
    }
}

void HomePage::refresh()
{
  if (m_friendsPanel)
    m_friendsPanel->refresh();
  if (m_hotThreadsPanel)
    m_hotThreadsPanel->refresh();
  refreshRecentPlays();
}

void HomePage::refreshRecentPlays()
{
  // Rust 版没有 Java 存档可扫，直接按实例列表重建卡片
  if (m_rustMode)
  {
    m_recentPlaysForceRebuild = true;
    rebuildRecentPlaysContent();
    return;
  }
  reloadRecentPlaysIfChanged();
  loadInstances();
  rebuildInstancesContent();
}

// ============================================================================
// Section 4: 常用网站
// ============================================================================

QWidget* HomePage::createWebsitesSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  auto *titleLabel = new OutlinedLabel(tr("常用网站"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  m_websitesContainer = new QWidget(section);
  m_websitesContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_websitesLayout = new FlowLayout(m_websitesContainer, 0, 10, 10);
  vlay->addWidget(m_websitesContainer);

  rebuildWebsitesContent();
  return section;
}

void HomePage::rebuildWebsitesContent()
{
  if (!m_websitesLayout)
    return;

  while (QLayoutItem *item = m_websitesLayout->takeAt(0)) {
    if (QWidget *w = item->widget()) {
      m_websitesLayout->removeWidget(w);
      delete w;
    }
    delete item;
  }

  struct WebsiteEntry
  {
    QString id;
    QString name;
    QString url;
  };
  const QList<WebsiteEntry> websites = {
    {"site:minecraft",  "Minecraft官网",    "https://www.minecraft.net"},
    {"site:wiki",       "Minecraft Wiki",  "https://minecraft.wiki"},
    {"site:mcmod",      "MC百科",          "https://www.mcmod.cn"},
    {"site:curseforge", "CurseForge",      "https://www.curseforge.com/minecraft"},
    {"site:modrinth",   "Modrinth",        "https://modrinth.com"},
    {"site:klpbbs",     "苦力怕论坛",       "https://klpbbs.com"},
    {"site:minebbs",    "MineBBS",         "https://www.minebbs.com"},
    {"site:chunkbase",  "Chunkbase",       "https://www.chunkbase.com"},
  };

  const QString key = QStringLiteral("websites");
  UiLayoutStore *store = UiLayoutStore::instance();
  const bool editMode = store->isEditMode();
  const QString hiddenScope = QStringLiteral("homeSmall/") + key;
  const QStringList order = store->homeSmallOrder(key);
  QSet<QString> used;
  auto addSite = [this, key, store, editMode, hiddenScope](const WebsiteEntry &site) {
    const bool userHidden = store->isItemHidden(hiddenScope, site.id);
    if (userHidden && !editMode)
      return;
    QWidget *card = createWebsiteCard(site.name, site.url, site.id, key);
    card->setProperty("editHidden", userHidden && editMode);
    m_websitesLayout->addWidget(card);
  };
  for (const QString &id : order)
  {
    for (const WebsiteEntry &site : websites)
    {
      if (site.id == id && !used.contains(id))
      {
        addSite(site);
        used.insert(id);
        break;
      }
    }
  }
  for (const WebsiteEntry &site : websites)
  {
    if (!used.contains(site.id))
    {
      addSite(site);
      used.insert(site.id);
    }
  }

  applyEditSelection();
}

QWidget* HomePage::createWebsiteCard(const QString &name, const QString &url,
                                     const QString &id, const QString &key)
{
  auto *card = new QPushButton();
  card->setObjectName("websiteCard");
  card->setMinimumSize(120, 60);
  card->setCursor(Qt::PointingHandCursor);
  card->setFlat(true);
  card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  card->setProperty("uiEditKind", QStringLiteral("homeSmall"));
  card->setProperty("uiEditId", id);
  card->setProperty("uiEditParent", key);

  auto *cardLayout = new QVBoxLayout(card);
  cardLayout->setContentsMargins(10, 8, 10, 8);
  cardLayout->setSpacing(2);

  auto *nameLabel = new QLabel(name);
  nameLabel->setObjectName("websiteName");
  nameLabel->setAlignment(Qt::AlignCenter);
  cardLayout->addWidget(nameLabel);

  // 显示时去掉协议前缀（https://），点击仍使用完整 URL 打开
  QString displayUrl = url;
  displayUrl.replace(QStringLiteral("https://"), QString());
  displayUrl.replace(QStringLiteral("http://"), QString());

  auto *urlLabel = new QLabel(displayUrl);
  urlLabel->setObjectName("websiteUrl");
  urlLabel->setAlignment(Qt::AlignCenter);
  urlLabel->setWordWrap(true);
  cardLayout->addWidget(urlLabel);

  QObject::connect(card, &QPushButton::clicked, this, [this, url, id, key]()
  {
    UiLayoutStore *store = UiLayoutStore::instance();
    if (store->isEditMode()) {
      store->select(QStringLiteral("homeSmall"), id, key);
      return;
    }
    QDesktopServices::openUrl(QUrl(url));
  });

  return card;
}

// ============================================================================
// Section 5: Instances（我的实例）
// ============================================================================

void HomePage::loadInstances()
{
  m_instances.clear();

  const QList<InstanceFolderInfo> folders = SettingsManager::instance()->getInstanceFolders();
  for (const auto &folder : folders)
  {
    QDir versionsDir(folder.path + "/versions");
    if (!versionsDir.exists())
      continue;

    QDirIterator verIt(versionsDir.path(), QDir::Dirs | QDir::NoDotAndDotDot,
                       QDirIterator::NoIteratorFlags);
    while (verIt.hasNext())
    {
      QString versionPath = verIt.next();
      QString versionName = QFileInfo(versionPath).fileName();
      if (!QFile::exists(versionPath + "/" + versionName + ".json"))
        continue;

      RecentPlayEntry entry;
      entry.type = tr("实例");
      entry.name = versionName;
      entry.instancePath = versionPath;
      entry.instanceName = versionName;

      QFile versionJsonFile(versionPath + "/" + versionName + ".json");
      if (versionJsonFile.open(QIODevice::ReadOnly))
      {
        QJsonDocument jsonDoc = QJsonDocument::fromJson(versionJsonFile.readAll());
        versionJsonFile.close();
        if (jsonDoc.isObject())
        {
          const QJsonObject rootObj = jsonDoc.object();
          QString v = rootObj["inheritsFrom"].toString();
          if (v.isEmpty()) v = rootObj["clientVersion"].toString();
          if (v.isEmpty()) v = rootObj["id"].toString();
          entry.version = v;

          // 先看标记字段，再按 mainClass/库坐标推断（覆盖合并式版本 JSON）
          const QString mainClass = rootObj.value("mainClass").toString();
          if (rootObj.contains("fabricLoader")
                  || mainClass.contains("fabricmc", Qt::CaseInsensitive))
            entry.loader = "Fabric";
          else if (rootObj.contains("quiltLoader")
                   || mainClass.contains("quiltmc", Qt::CaseInsensitive))
            entry.loader = "Quilt";
          else if (rootObj.contains("neoForge"))
            entry.loader = "NeoForge";
          else if (rootObj.contains("forge"))
            entry.loader = "Forge";
          else if (rootObj.contains("optifine"))
            entry.loader = "OptiFine";
          else
          {
            for (const QJsonValue &libVal : rootObj.value("libraries").toArray()) {
              const QString libName = libVal.toObject().value("name").toString();
              if (libName.startsWith("net.fabricmc:")) { entry.loader = "Fabric"; break; }
              if (libName.startsWith("org.quiltmc:")) { entry.loader = "Quilt"; break; }
              if (libName.startsWith("net.neoforged:")) { entry.loader = "NeoForge"; break; }
              if (libName.startsWith("net.minecraftforge:")) { entry.loader = "Forge"; break; }
            }
          }
        }
      }
      m_instances.append(entry);
    }
  }

  std::sort(m_instances.begin(), m_instances.end(),
            [](const RecentPlayEntry &a, const RecentPlayEntry &b)
            {
              return a.name < b.name;
            });
}

QWidget* HomePage::createInstancesSection()
{
  // 实例列表仅在本区块真正被创建时才扫描（默认首页布局不含该区块）
  loadInstances();

  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  auto *titleLabel = new OutlinedLabel(tr("我的实例"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  // ── 概览：加载器分布分段条 ──
  auto *summary = new QWidget();
  summary->setObjectName("homeMiniCard");
  auto *sl = new QVBoxLayout(summary);
  sl->setContentsMargins(12, 10, 12, 10);
  sl->setSpacing(6);

  auto *countRow = new QHBoxLayout();
  countRow->setContentsMargins(0, 0, 0, 0);
  auto *countLabel = new QLabel(tr("共 %1 个实例").arg(m_instances.size()), summary);
  countLabel->setObjectName("homeInstCount");
  countRow->addWidget(countLabel);
  countRow->addStretch();
  sl->addLayout(countRow);

  // 统计各加载器数量
  int fabric = 0, forge = 0, neoforge = 0, quilt = 0, other = 0;
  for (const RecentPlayEntry &entry : m_instances)
  {
    const QString loader = entry.loader;
    if (loader.contains("NeoForge"))      ++neoforge;
    else if (loader.contains("Fabric"))   ++fabric;
    else if (loader.contains("Forge"))    ++forge;
    else if (loader.contains("Quilt"))    ++quilt;
    else                                  ++other;
  }
  const int total = qMax(1, m_instances.size());
  QList<HomeSegment> segments;
  HomeSegment fs, fo, nf, qu, ot;
  fs  = { QColor("#10B981"), fabric   ? double(fabric) / total : 0.0, "Fabric" };
  fo  = { QColor("#F59E0B"), forge    ? double(forge) / total : 0.0, "Forge" };
  nf  = { QColor("#F97316"), neoforge ? double(neoforge) / total : 0.0, "NeoForge" };
  qu  = { QColor("#8B5CF6"), quilt    ? double(quilt) / total : 0.0, "Quilt" };
  ot  = { QColor("#94A3B8"), other    ? double(other) / total : 0.0, tr("其他") };
  segments << fs << fo << nf << qu << ot;

  auto *segBar = new SegmentedBar(summary);
  segBar->setBarHeight(12);
  segBar->setSegments(segments);
  sl->addWidget(segBar);

  // 图例
  auto *legend = new QHBoxLayout();
  legend->setContentsMargins(0, 0, 0, 0);
  legend->setSpacing(8);
  auto addLegend = [&](const HomeSegment &seg, int count) {
    if (count <= 0)
      return;
    auto *dot = new QLabel(summary);
    dot->setFixedSize(9, 9);
    dot->setStyleSheet(QString("background-color: %1; border-radius: 5px;").arg(seg.color.name()));
    legend->addWidget(dot);
    auto *text = new QLabel(QString("%1 %2").arg(seg.label).arg(count), summary);
    text->setObjectName("homeLegendText");
    legend->addWidget(text);
  };
  addLegend(fs, fabric); addLegend(fo, forge); addLegend(nf, neoforge);
  addLegend(qu, quilt); addLegend(ot, other);
  legend->addStretch();
  sl->addLayout(legend);

  vlay->addWidget(summary);

  m_instancesContainer = new QWidget();
  m_instancesContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_instancesLayout = new FlowLayout(m_instancesContainer, 0, 10, 10);
  rebuildInstancesContent();
  vlay->addWidget(m_instancesContainer);

  return section;
}

void HomePage::rebuildInstancesContent()
{
  if (!m_instancesLayout)
    return;

  QLayoutItem *item;
  while ((item = m_instancesLayout->takeAt(0)) != nullptr)
  {
    if (item->widget())
      item->widget()->deleteLater();
    delete item;
  }

  if (m_instances.isEmpty())
  {
    auto *placeholder = new QLabel(tr("暂无实例，可前往「安装新实例」创建"));
    placeholder->setObjectName("homeEmptyLabel");
    placeholder->setAlignment(Qt::AlignCenter);
    m_instancesLayout->addWidget(placeholder);
    return;
  }

  const int count = qMin(m_instances.size(), 6);
  for (int i = 0; i < count; ++i)
  {
    const RecentPlayEntry &entry = m_instances[i];

    auto *tile = new QWidget();
    tile->setObjectName("instanceTile");
    tile->setCursor(Qt::PointingHandCursor);
    tile->setFixedWidth(178);
    tile->installEventFilter(this);
    tile->setProperty("instancePath", entry.instancePath);

    // 实例小卡片右键：启动 / 设置 / 打开位置 / 复制路径
    tile->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(tile, &QWidget::customContextMenuRequested, this,
                     [this, entry, tile](const QPoint &pos) {
      const QColor themeColor(ThemeManager::instance()->currentThemeColor());
      auto icon = [&](const QString &path) {
        return IconHelper::loadColoredIcon(path, themeColor, 16);
      };

      QMenu menu(this);
      QAction *launchAct = menu.addAction(icon(":/Images/Icons/play.svg"), tr("启动游戏"));
      QAction *settingsAct = menu.addAction(icon(":/Images/Icons/instance_settings.svg"),
                                            tr("实例设置"));
      QMenu *openMenu = menu.addMenu(icon(":/Images/Icons/folder.svg"), tr("打开位置"));
      QAction *openFolderAct = openMenu->addAction(tr("实例文件夹"));
      QAction *openLogsAct = nullptr;
      if (QDir(entry.instancePath + "/logs").exists())
        openLogsAct = openMenu->addAction(tr("日志文件夹"));
      QMenu *copyMenu = menu.addMenu(icon(":/Images/Icons/copy.svg"), tr("复制"));
      QAction *copyNameAct = copyMenu->addAction(tr("实例名称"));
      QAction *copyPathAct = copyMenu->addAction(tr("实例路径"));

      QAction *chosen = menu.exec(tile->mapToGlobal(pos));
      if (!chosen) return;
      if (chosen == launchAct)
      {
        emit instanceLaunchRequested(entry.instancePath);
      }
      else if (chosen == settingsAct)
      {
        emit instanceManageRequested(entry.instancePath);
      }
      else if (chosen == openFolderAct)
      {
        QDesktopServices::openUrl(QUrl::fromLocalFile(entry.instancePath));
      }
      else if (chosen == openLogsAct)
      {
        QDesktopServices::openUrl(QUrl::fromLocalFile(entry.instancePath + "/logs"));
      }
      else if (chosen == copyNameAct)
      {
        QGuiApplication::clipboard()->setText(entry.name);
      }
      else if (chosen == copyPathAct)
      {
        QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(entry.instancePath));
      }
    });

    auto *hlay = new QHBoxLayout(tile);
    hlay->setContentsMargins(10, 6, 6, 6);
    hlay->setSpacing(6);

    auto *info = new QVBoxLayout();
    info->setContentsMargins(0, 0, 0, 0);
    info->setSpacing(2);

    auto *nameLabel = new QLabel(entry.name);
    nameLabel->setObjectName("instanceTileName");
    nameLabel->setToolTip(entry.name);
    info->addWidget(nameLabel);

    QString meta = entry.version;
    if (!entry.loader.isEmpty())
      meta = meta.isEmpty() ? entry.loader : meta + " · " + entry.loader;
    auto *metaLabel = new QLabel(meta);
    metaLabel->setObjectName("instanceTileMeta");
    info->addWidget(metaLabel);
    hlay->addLayout(info, 1);

    auto *playBtn = new QPushButton();
    playBtn->setObjectName("instanceTilePlay");
    playBtn->setFixedSize(28, 28);
    playBtn->setCursor(Qt::PointingHandCursor);
    playBtn->setToolTip(tr("启动"));
    playBtn->setIcon(IconHelper::loadColoredIcon(":/Images/Icons/play.svg",
                       QColor(ThemeManager::instance()->currentThemeColor()), 14));
    playBtn->setIconSize(QSize(14, 14));
    QObject::connect(playBtn, &QPushButton::clicked, [this, entry]()
    {
      emit instanceLaunchRequested(entry.instancePath);
    });
    hlay->addWidget(playBtn);

    m_instancesLayout->addWidget(tile);
  }
}

// ============================================================================
// Section 5.5: 更多卡片（大小不一）
// ============================================================================

QWidget* HomePage::createClockSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *titleLabel = new OutlinedLabel(tr("时钟"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  auto *wrap = new QWidget();
  wrap->setObjectName("homeMiniCard");
  auto *wl = new QVBoxLayout(wrap);
  wl->setContentsMargins(12, 12, 12, 10);
  wl->setSpacing(4);
  wl->setAlignment(Qt::AlignHCenter);

  // 模拟表盘
  m_clockAnalog = new AnalogClock(wrap);
  m_clockAnalog->setFixedSize(112, 112);
  m_clockAnalog->setForeground(ThemeManager::instance()->currentTextColor());
  m_clockAnalog->setHandColor(ThemeManager::instance()->currentTextColor());
  wl->addWidget(m_clockAnalog, 0, Qt::AlignHCenter);

  m_clockTimeLabel = new QLabel(wrap);
  m_clockTimeLabel->setObjectName("homeClockTime");
  m_clockTimeLabel->setAlignment(Qt::AlignCenter);
  m_clockDateLabel = new QLabel(wrap);
  m_clockDateLabel->setObjectName("homeClockDate");
  m_clockDateLabel->setAlignment(Qt::AlignCenter);
  wl->addWidget(m_clockTimeLabel);
  wl->addWidget(m_clockDateLabel);

  auto updateClock = [this]() {
    const QDateTime now = QDateTime::currentDateTime();
    if (m_clockTimeLabel)
      m_clockTimeLabel->setText(now.toString("HH:mm"));
    if (m_clockDateLabel)
      m_clockDateLabel->setText(now.toString("yyyy年MM月dd日 dddd"));
  };
  updateClock();

  m_clockTimer = new QTimer(this);
  m_clockTimer->setInterval(1000);
  connect(m_clockTimer, &QTimer::timeout, this, updateClock);
  m_clockTimer->start();

  vlay->addWidget(wrap);
  return section;
}

QWidget* HomePage::createAccountSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *titleLabel = new OutlinedLabel(tr("账号"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  const AccountInfo acc = SettingsManager::instance()->getDefaultAccount();

  auto *btn = new QPushButton(section);
  btn->setObjectName("homeMiniCardBtn");
  btn->setCursor(Qt::PointingHandCursor);
  btn->setFlat(true);
  auto *bl = new QHBoxLayout(btn);
  bl->setContentsMargins(10, 8, 10, 8);
  bl->setSpacing(8);

  auto *avatar = new QLabel(btn);
  avatar->setObjectName("homeAvatar");
  avatar->setFixedSize(34, 34);
  avatar->setAlignment(Qt::AlignCenter);
  const QString letter = acc.username.isEmpty() ? tr("?") : acc.username.trimmed().left(1).toUpper();
  avatar->setPixmap(MasonryContentCard::makeLogoPixmap(QColor("#10B981"), QColor("#047857"), letter));
  bl->addWidget(avatar);

  auto *info = new QVBoxLayout();
  info->setContentsMargins(0, 0, 0, 0);
  info->setSpacing(2);
  auto *name = new QLabel(acc.username.isEmpty() ? tr("未登录") : acc.username);
  name->setObjectName("homeAccountName");
  info->addWidget(name);
  auto *type = new QLabel(acc.type.isEmpty() ? tr("点击登录") : acc.type);
  type->setObjectName("homeAccountType");
  info->addWidget(type);
  bl->addLayout(info, 1);

  auto *arrow = new QLabel(QStringLiteral("›"));
  arrow->setObjectName("homeAccountArrow");
  bl->addWidget(arrow);

  connect(btn, &QPushButton::clicked, this, &HomePage::accountManageRequested);
  vlay->addWidget(btn);
  return section;
}

QWidget* HomePage::createAiSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *titleLabel = new OutlinedLabel(tr("AI 助手"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  auto *btn = new QPushButton(section);
  btn->setObjectName("homeMiniCardBtn");
  btn->setCursor(Qt::PointingHandCursor);
  btn->setFlat(true);
  auto *bl = new QHBoxLayout(btn);
  bl->setContentsMargins(10, 8, 10, 8);
  bl->setSpacing(8);

  auto *icon = new QLabel(btn);
  icon->setObjectName("homeIconChip");
  icon->setFixedSize(34, 34);
  icon->setAttribute(Qt::WA_StyledBackground, true);
  icon->setAlignment(Qt::AlignCenter);
  icon->setPixmap(IconHelper::loadColoredIcon(":/Images/Icons/brain.svg",
                    QColor(ThemeManager::instance()->currentThemeColor()), 20).pixmap(20, 20));
  bl->addWidget(icon);

  auto *info = new QVBoxLayout();
  info->setContentsMargins(0, 0, 0, 0);
  info->setSpacing(2);
  auto *t = new QLabel(tr("智能对话 · 指令翻译"));
  t->setObjectName("homeAccountName");
  info->addWidget(t);
  auto *d = new QLabel(tr("探索世界，AI 相伴"));
  d->setObjectName("homeAccountType");
  info->addWidget(d);
  bl->addLayout(info, 1);

  auto *arrow = new QLabel(QStringLiteral("›"));
  arrow->setObjectName("homeAccountArrow");
  bl->addWidget(arrow);

  connect(btn, &QPushButton::clicked, this, &HomePage::aiChatRequested);
  vlay->addWidget(btn);
  return section;
}

QWidget* HomePage::createSearchSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *titleLabel = new OutlinedLabel(tr("快捷搜索"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  auto *btn = new QPushButton(section);
  btn->setObjectName("homeMiniCardBtn");
  btn->setCursor(Qt::PointingHandCursor);
  btn->setFlat(true);
  auto *bl = new QHBoxLayout(btn);
  bl->setContentsMargins(10, 8, 10, 8);
  bl->setSpacing(8);

  auto *icon = new QLabel(btn);
  icon->setObjectName("homeIconChip");
  icon->setFixedSize(34, 34);
  icon->setAttribute(Qt::WA_StyledBackground, true);
  icon->setAlignment(Qt::AlignCenter);
  icon->setPixmap(IconHelper::loadColoredIcon(":/Images/Icons/search.svg",
                    QColor(ThemeManager::instance()->currentThemeColor()), 20).pixmap(20, 20));
  bl->addWidget(icon);

  auto *info = new QVBoxLayout();
  info->setContentsMargins(0, 0, 0, 0);
  info->setSpacing(2);
  auto *t = new QLabel(tr("搜索模组 · 资源 · 存档"));
  t->setObjectName("homeAccountName");
  info->addWidget(t);
  auto *d = new QLabel(tr("海量内容，一触即达"));
  d->setObjectName("homeAccountType");
  info->addWidget(d);
  bl->addLayout(info, 1);

  auto *arrow = new QLabel(QStringLiteral("›"));
  arrow->setObjectName("homeAccountArrow");
  bl->addWidget(arrow);

  connect(btn, &QPushButton::clicked, this, &HomePage::searchRequested);
  vlay->addWidget(btn);
  return section;
}

QWidget* HomePage::createNewsSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  // ── 标题行：官方新闻 · 来源标注 · 刷新 / 查看全部 ──
  auto *header = new QHBoxLayout();
  header->setContentsMargins(0, 0, 0, 0);
  header->setSpacing(8);

  auto *titleLabel = new OutlinedLabel(tr("官方新闻"), section);
  titleLabel->setObjectName("homeSectionTitle");
  header->addWidget(titleLabel);

  auto *sourceLabel = new QLabel(tr("来自 Minecraft 官方"), section);
  sourceLabel->setObjectName("homeNewsSource");
  header->addWidget(sourceLabel);
  header->addStretch();

  m_newsRefreshBtn = new QPushButton(tr("刷新"), section);
  m_newsRefreshBtn->setObjectName("homeLinkBtn");
  m_newsRefreshBtn->setCursor(Qt::PointingHandCursor);
  m_newsRefreshBtn->setToolTip(tr("重新获取最新官方新闻"));
  QObject::connect(m_newsRefreshBtn, &QPushButton::clicked, this, []() {
    NewsFeed::instance()->refresh(true);
  });
  header->addWidget(m_newsRefreshBtn);

  auto *allBtn = new QPushButton(tr("查看全部"), section);
  allBtn->setObjectName("homeLinkBtn");
  allBtn->setCursor(Qt::PointingHandCursor);
  allBtn->setToolTip(tr("在软件内查看全部官方新闻"));
  QObject::connect(allBtn, &QPushButton::clicked, this, &HomePage::newsPageRequested);
  header->addWidget(allBtn);
  vlay->addLayout(header);

  // ── 新闻卡片区（一行三张，宽度自适应） ──
  m_newsContainer = new QWidget(section);
  m_newsLayout = new FlowLayout(m_newsContainer, 0, 12, 12);
  m_newsLayout->setContentsMargins(0, 0, 0, 0);
  m_newsContainer->installEventFilter(this);
  vlay->addWidget(m_newsContainer);

  // ── 状态提示：加载中 / 网络失败 ──
  m_newsStatusLabel = new QLabel(section);
  m_newsStatusLabel->setObjectName("homeNewsStatus");
  m_newsStatusLabel->setWordWrap(true);
  m_newsStatusLabel->setVisible(false);
  vlay->addWidget(m_newsStatusLabel);

  NewsFeed *feed = NewsFeed::instance();
  QObject::connect(feed, &NewsFeed::entriesChanged, this, &HomePage::rebuildNewsContent);
  QObject::connect(feed, &NewsFeed::loadingChanged, this, [this](bool) {
    updateNewsStatus();
    // 还没有内容时，占位文案要跟着「加载中/加载结束」切换；已有内容则不必重建
    if (!NewsFeed::instance()->hasData())
      rebuildNewsContent();
  });
  QObject::connect(feed, &NewsFeed::requestFailed, this, [this](const QString &) {
    updateNewsStatus();
    rebuildNewsContent();
  });

  rebuildNewsContent();
  updateNewsStatus();

  // 稍等片刻再拉取：不和启动阶段的其他请求抢带宽
  QTimer::singleShot(300, this, []() {
    NewsFeed::instance()->refresh(false);
  });

  return section;
}

int HomePage::calculateNewsCardWidth() const
{
  constexpr int kColumns = 3;
  const int spacing = m_newsLayout ? m_newsLayout->horizontalSpacing() : 12;

  int availableWidth = m_newsContainer ? m_newsContainer->width() : 0;
  if (availableWidth <= 0)
    availableWidth = qMax(320, width() - 48);   // 尚未完成布局时按本页宽度估算

  return qMax(180, (availableWidth - (kColumns - 1) * spacing) / kColumns);
}

void HomePage::rebuildNewsContent()
{
  if (!m_newsLayout)
    return;

  QLayoutItem *item;
  while ((item = m_newsLayout->takeAt(0)) != nullptr)
  {
    if (item->widget())
      item->widget()->deleteLater();
    delete item;
  }

  const QVector<NewsEntry> &entries = NewsFeed::instance()->entries();
  const int count = qMin(entries.size(), 3);
  const int cardWidth = calculateNewsCardWidth();

  if (count == 0)
  {
    const QString hint = NewsFeed::instance()->isLoading()
        ? tr("正在获取 Minecraft 官方新闻…")
        : tr("暂时没有可显示的官方新闻，稍后再来看看吧");
    auto *placeholder = new QLabel(hint, m_newsContainer);
    placeholder->setObjectName("homeEmptyLabel");
    placeholder->setAlignment(Qt::AlignCenter);
    placeholder->setMinimumHeight(72);
    placeholder->setWordWrap(true);
    m_newsLayout->addWidget(placeholder);

    m_newsBuiltWidth = cardWidth;
    if (m_newsContainer)
      m_newsContainer->updateGeometry();
    return;
  }

  QVector<NewsCard*> cards;
  int rowHeight = 0;
  for (int i = 0; i < count; ++i)
  {
    const NewsEntry &entry = entries.at(i);

    auto *card = new NewsCard(entry.categoryLabel, entry.title,
                              NewsFeed::formatNewsDate(entry.date), entry.summary,
                              m_newsContainer);
    // 卡片宽度均分三列；高度先按各自内容算，再统一取本行最高值，保证一排卡片等高等宽
    const QSize size = card->contentSizeForWidth(cardWidth);
    rowHeight = qMax(rowHeight, size.height());
    card->setToolTip(tr("点击在浏览器中打开官方原文"));

    // 首页新闻卡片：直接打开对应的官方文章（与官方启动器的习惯一致）；
    // 链接缺失或是打不开时，再退回软件内的详情弹窗，保证点击总有反馈
    QObject::connect(card, &NewsCard::clicked, this, [this, entry]() {
      const QUrl link(entry.link);
      const bool isWebLink = link.isValid()
          && (link.scheme() == QStringLiteral("http") || link.scheme() == QStringLiteral("https"));
      if (isWebLink && QDesktopServices::openUrl(link))
        return;

      showNewsDetailDialog(this, entry);
    });
    cards.append(card);
  }

  for (NewsCard *card : cards)
  {
    card->setFixedSize(cardWidth, rowHeight);
    m_newsLayout->addWidget(card);
  }

  m_newsBuiltWidth = cardWidth;
  if (m_newsContainer)
    m_newsContainer->updateGeometry();
}

void HomePage::scheduleNewsRebuild()
{
  if (m_newsRebuildPending)
    return;

  m_newsRebuildPending = true;
  QTimer::singleShot(0, this, [this]() {
    m_newsRebuildPending = false;
    if (calculateNewsCardWidth() == m_newsBuiltWidth)
      return;   // 宽度没变（仅高度变化），无需重建
    rebuildNewsContent();
  });
}

void HomePage::updateNewsStatus()
{
  const NewsFeed *feed = NewsFeed::instance();

  if (m_newsRefreshBtn)
  {
    m_newsRefreshBtn->setEnabled(!feed->isLoading());
    m_newsRefreshBtn->setText(feed->isLoading() ? tr("刷新中…") : tr("刷新"));
  }

  if (!m_newsStatusLabel)
    return;

  QString text;
  if (feed->isLoading() && !feed->hasData())
  {
    text = tr("正在获取 Minecraft 官方新闻…");
  }
  else if (!feed->lastError().isEmpty())
  {
    text = feed->hasData()
        ? tr("网络不太顺畅，当前显示的是最近一次同步的官方新闻")
        : tr("暂时获取不到官方新闻：%1").arg(feed->lastError());
  }

  m_newsStatusLabel->setText(text);
  m_newsStatusLabel->setVisible(!text.isEmpty());
}

QWidget* HomePage::createDownloadsSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *header = new QHBoxLayout();
  header->setContentsMargins(0, 0, 0, 0);
  header->setSpacing(8);
  auto *titleLabel = new OutlinedLabel(tr("下载任务"), section);
  titleLabel->setObjectName("homeSectionTitle");
  header->addWidget(titleLabel);
  header->addStretch();
  auto *moreBtn = new QPushButton(tr("查看全部"), section);
  moreBtn->setObjectName("homeLinkBtn");
  moreBtn->setCursor(Qt::PointingHandCursor);
  QObject::connect(moreBtn, &QPushButton::clicked, this, &HomePage::taskListRequested);
  header->addWidget(moreBtn);
  vlay->addLayout(header);

  m_downloadsContainer = new QWidget();
  m_downloadsLayout = new FlowLayout(m_downloadsContainer, 0, 8, 8);
  vlay->addWidget(m_downloadsContainer);

  auto *dtm = DownloadTaskManager::instance();
  connect(dtm, &DownloadTaskManager::taskAdded, this, &HomePage::rebuildDownloadsContent);
  connect(dtm, &DownloadTaskManager::taskRemoved, this, &HomePage::rebuildDownloadsContent);
  connect(dtm, &DownloadTaskManager::taskStatusChanged, this, &HomePage::rebuildDownloadsContent);
  connect(dtm, &DownloadTaskManager::taskProgressUpdated, this, &HomePage::rebuildDownloadsContent);

  rebuildDownloadsContent();
  return section;
}

void HomePage::rebuildDownloadsContent()
{
  if (!m_downloadsLayout)
    return;

  QLayoutItem *item;
  while ((item = m_downloadsLayout->takeAt(0)) != nullptr)
  {
    if (item->widget())
      item->widget()->deleteLater();
    delete item;
  }

  QList<DownloadTask> active;
  const QList<DownloadTask> tasks = DownloadTaskManager::instance()->getAllTasks();
  for (const DownloadTask &task : tasks)
  {
    if (task.status == DownloadTaskStatus::Downloading ||
        task.status == DownloadTaskStatus::Queued ||
        task.status == DownloadTaskStatus::Paused)
      active.append(task);
  }

  if (active.isEmpty())
  {
    auto *placeholder = new QLabel(tr("暂无进行中的下载任务"));
    placeholder->setObjectName("homeEmptyLabel");
    placeholder->setAlignment(Qt::AlignCenter);
    m_downloadsLayout->addWidget(placeholder);
    return;
  }

const int count = qMin(active.size(), 4);
  for (int i = 0; i < count; ++i)
  {
    const DownloadTask &task = active[i];

    auto *row = new QWidget();
    row->setObjectName("homeDownloadRow");
    row->setCursor(Qt::PointingHandCursor);
    auto *rl = new QVBoxLayout(row);
    rl->setContentsMargins(10, 8, 10, 8);
    rl->setSpacing(4);

    auto *top = new QHBoxLayout();
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(8);
    auto *name = new QLabel(task.displayTitle());
    name->setObjectName("homeDownloadName");
    name->setToolTip(task.currentStep.isEmpty() ? task.displayTitle() : task.currentStep);
    top->addWidget(name, 1);

    // 环形进度代替朴素进度条
    auto *ring = new RingGauge(row);
    ring->setFixedSize(40, 40);
    ring->setThickness(5);
    QColor ringColor = QColor(ThemeManager::instance()->currentThemeColor());
    if (task.status == DownloadTaskStatus::Paused)
      ringColor = QColor("#F59E0B");
    ring->setColor(ringColor);
    ring->setCenterText(QString::number(qBound(0, task.progress, 100)) + "%");
    ring->setValue(task.progress);
    top->addWidget(ring);
    rl->addLayout(top);

    // 底部元信息：状态 + 速度 + 当前步骤
    QString statusText;
    switch (task.status)
    {
    case DownloadTaskStatus::Paused:   statusText = tr("已暂停"); break;
    case DownloadTaskStatus::Queued:   statusText = tr("排队中"); break;
    default:                           statusText = tr("下载中"); break;
    }
    QString meta = DownloadUtils::formatSpeed(task.downloadSpeed);
    if (!meta.isEmpty())
      meta = statusText + " · " + meta;
    else
      meta = statusText;
    if (!task.currentStep.isEmpty())
      meta = meta + " · " + task.currentStep;
    auto *metaLabel = new QLabel(meta);
    metaLabel->setObjectName("homeDownloadMeta");
    rl->addWidget(metaLabel);

    row->installEventFilter(this);
    row->setProperty("openTaskList", true);
    m_downloadsLayout->addWidget(row);
  }
}

QWidget* HomePage::createSystemSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(6);

  auto *titleLabel = new OutlinedLabel(tr("系统信息"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  auto *wrap = new QWidget();
  wrap->setObjectName("homeMiniCard");
  auto *wl = new QVBoxLayout(wrap);
  wl->setContentsMargins(12, 12, 12, 10);
  wl->setSpacing(8);

  // ── 环形仪表：磁盘 / 内存 ──
  auto *ringsRow = new QHBoxLayout();
  ringsRow->setContentsMargins(0, 0, 0, 0);
  ringsRow->setSpacing(20);
  ringsRow->setAlignment(Qt::AlignCenter);

  auto makeGauge = [this, wrap](RingGauge *&ring, QLabel *&caption,
                                const QColor &color) {
    auto *col = new QWidget(wrap);
    auto *cl = new QVBoxLayout(col);
    cl->setContentsMargins(0, 0, 0, 0);
    cl->setSpacing(2);
    cl->setAlignment(Qt::AlignHCenter);
    ring = new RingGauge(col);
    ring->setFixedSize(72, 72);
    ring->setThickness(8);
    ring->setColor(color);
    ring->setValue(0);
    cl->addWidget(ring, 0, Qt::AlignHCenter);
    caption = new QLabel(col);
    caption->setObjectName("homeGaugeCaption");
    caption->setAlignment(Qt::AlignCenter);
    cl->addWidget(caption);
    return col;
  };

  const QColor themeColor(ThemeManager::instance()->currentThemeColor());
  ringsRow->addWidget(makeGauge(m_sysDiskRing, m_sysDiskLabel, QColor("#10B981")));
  ringsRow->addWidget(makeGauge(m_sysMemRing, m_sysMemLabel, themeColor));
  wl->addLayout(ringsRow);

  // 磁盘用量（静态计算）
  QStorageInfo storage(QCoreApplication::applicationDirPath());
  storage.refresh();
  if (m_sysDiskRing && storage.isReady() && storage.bytesTotal() > 0)
  {
    const int usedPct = qRound((storage.bytesTotal() - storage.bytesAvailable())
                               * 100.0 / storage.bytesTotal());
    m_sysDiskRing->setValue(usedPct);
    m_sysDiskRing->setCenterText(QString::number(usedPct) + "%");
    if (m_sysDiskLabel)
      m_sysDiskLabel->setText(tr("磁盘 · 可用 %1 GB")
                                  .arg(QString::number(storage.bytesAvailable() / (1024.0 * 1024.0 * 1024.0), 'f', 1)));
  }
  else if (m_sysDiskLabel)
  {
    m_sysDiskLabel->setText(tr("磁盘"));
  }

  // 内存用量（定时采样）
  m_systemMonitor = new HardwareMonitor(this);
  connect(m_systemMonitor, &HardwareMonitor::dataRefreshed, this,
          [this](const HardwareData &data) {
    if (!m_sysMemRing)
      return;
    m_sysMemRing->setValue(qBound(0, data.memoryUsagePercent, 100));
    m_sysMemRing->setCenterText(QString::number(qBound(0, data.memoryUsagePercent, 100)) + "%");
    if (m_sysMemLabel)
      m_sysMemLabel->setText(data.memoryAvailable
                             ? tr("内存 · 已用 %1%").arg(data.memoryUsagePercent)
                             : tr("内存"));
  });
  m_systemMonitor->start(2000);

  // ── 文字信息行 ──
  const SystemInfoData info = SystemInfo::collect();
  struct SysRow { QString label; QString value; };
  QList<SysRow> rows;
  rows.append({tr("系统"), info.osFullName.isEmpty() ? info.osName : info.osFullName});
  rows.append({tr("架构"), info.architecture});
  if (storage.isReady() && storage.bytesTotal() > 0)
  {
    const double freeGb = storage.bytesAvailable() / (1024.0 * 1024.0 * 1024.0);
    const double totalGb = storage.bytesTotal() / (1024.0 * 1024.0 * 1024.0);
    rows.append({tr("磁盘"), tr("%1 GB 可用 / %2 GB").arg(QString::number(freeGb, 'f', 1),
                                                          QString::number(totalGb, 'f', 1))});
  }

  for (const auto &row : rows)
  {
    auto *rl = new QHBoxLayout();
    rl->setContentsMargins(0, 0, 0, 0);
    rl->setSpacing(8);
    auto *lbl = new QLabel(row.label);
    lbl->setObjectName("homeSysLabel");
    rl->addWidget(lbl);
    auto *val = new QLabel(row.value);
    val->setObjectName("homeSysValue");
    val->setWordWrap(true);
    rl->addWidget(val, 1);
    wl->addLayout(rl);
  }

  vlay->addWidget(wrap);
  return section;
}

// ============================================================================
// Section 6: 性能监控
// ============================================================================

QWidget* HomePage::createPerformanceSection()
{
  auto *section = new QWidget();
  section->setObjectName("homeCard");
  auto *vlay = new QVBoxLayout(section);
  vlay->setContentsMargins(0, 0, 0, 0);
  vlay->setSpacing(10);

  auto *titleLabel = new OutlinedLabel(tr("性能监控"), section);
  titleLabel->setObjectName("homeSectionTitle");
  vlay->addWidget(titleLabel);

  auto *container = new QWidget();
  container->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  auto *layout = new FlowLayout(container, 0, 10, 10);

  struct PerfCardInfo
  {
    QString name;
    QColor color;
    bool available;
  };

  QList<PerfCardInfo> cardInfos = {
    {"CPU",  QColor("#4CAF50"), true},
    {tr("内存"), QColor(ThemeManager::instance()->currentInfoAccentColor()), true},
    {"WiFi", QColor("#FF9800"), true},
    {"GPU 0", QColor("#9C27B0"), true},
    {"GPU 1", QColor("#F44336"), false},
  };

  for (const auto &info : cardInfos)
  {
    auto *card = new PerfMonitorCard(info.name);
    card->setChartColor(info.color);
    card->setAvailable(info.available);
    layout->addWidget(card);
    m_perfCards.append(card);

    QObject::connect(card, &PerfMonitorCard::zoomRequested,
                     this, &HomePage::showPerformanceDetail);
  }

  m_hardwareMonitor = new HardwareMonitor(this);
  QObject::connect(m_hardwareMonitor, &HardwareMonitor::dataRefreshed,
                   this, [this](const HardwareData &)
  {
    refreshPerformanceData();
  });
  // 采样（尤其是 GPU 计数器枚举）会阻塞主线程，启动阶段不启动，
  // 等首页真正显示后再开始（见 showEvent）

  vlay->addWidget(container);
  return section;
}

void HomePage::refreshPerformanceData()
{
  const HardwareData &data = m_hardwareMonitor->currentData();

  for (auto *card : m_perfCards)
  {
    const QString &name = card->cardName();

    if (name == "CPU")
    {
      card->setAvailable(data.cpuAvailable);
      card->setPercent(data.cpuUsagePercent);
    }
    else if (name == tr("内存"))
    {
      card->setAvailable(data.memoryAvailable);
      card->setPercent(data.memoryUsagePercent);
    }
    else if (name == "WiFi")
    {
      card->setAvailable(data.networkAvailable);
      card->setPercent(data.networkUsagePercent);
    }
    else if (name == "GPU 0")
    {
      card->setAvailable(data.gpu0Available);
      card->setPercent(data.gpu0UsagePercent);
    }
    else if (name == "GPU 1")
    {
      card->setAvailable(data.gpu1Available);
      card->setPercent(data.gpu1UsagePercent);
    }
  }
}

void HomePage::showPerformanceDetail(const QString &cardName)
{
  for (auto *card : m_perfCards)
  {
    if (card->cardName() == cardName)
    {
      if (m_perfDetailDialog)
      {
        m_perfDetailDialog->close();
        m_perfDetailDialog->deleteLater();
        m_perfDetailDialog = nullptr;
      }
      m_perfDetailDialog = new PerformanceDetailDialog(
          cardName,
          card->dataPoints(),
          card->currentPercent(),
          card->chartColor(),
          this);
      m_perfDetailDialog->show();
      break;
    }
  }
}


