/**
 * @file   WorldMapPage.cpp
 * @brief  存档地表地图页面实现
 * @author BlockBox Team
 * @date   2026-10-08
 */

#include "WorldMapPage.h"

#include <QApplication>
#include <QAction>
#include <QButtonGroup>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QFrame>
#include <QFuture>
#include <QFutureWatcher>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMouseEvent>
#include <QMutexLocker>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtConcurrentRun>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <utility>
#include <QFileDialog>
#include "components/NotificationManager.h"
#include "components/StructureDetailDialog.h"
#include "components/WorldMap3DView.h"
#include "utils/WorldMap/StructureLoot.h"
#include "utils/IconHelper.h"
#include "utils/SettingsManager.h"
#include "utils/UiMetrics.h"
#include "utils/WorldMapSignalBridge.h"
#include "utils/WorldMap/BiomeCatalog.h"
#include "utils/WorldMap/BiomeName.h"
#include "utils/WorldMap/OreFinder.h"
#include "utils/WorldMap/StructureFinder.h"
#include "utils/WorldMap/StructureIcons.h"
#include "utils/Saves/LevelDatEditor.h"
#include "utils/ThemeManager.h"
#include "utils/CommandAssistant/GameDetector.h"
#include "utils/GameLauncher.h"

// ═══════════════════════ 地图画布 ═══════════════════════

namespace {

/** 未生成区块的底色（地图范围内的透明像素会露出它） */
const QColor kVoidColor(0x31, 0x34, 0x3A);
/** 区块网格 / 区域网格线颜色 */
const QColor kChunkGrid(255, 255, 255, 28);
const QColor kRegionGrid(255, 255, 255, 78);
/** 同时渲染的 1:1 细节瓦片数（放大后并行补细节） */
constexpr int kMaxConcurrentTiles = 3;
/** 每方块低于此屏幕像素数时不加载细节 —— 方块太小，只看概览就够 */
constexpr double kDetailMinBlockPx = 0.5;
/**
 * 矿物扫描的缩放下限（每方块屏幕像素数）：到了 1:1（1 像素 = 1 方块）才扫。
 * 缩得比这更小时一个矿物点画出来还不到 1 像素，扫了也没法看，白读盘。
 */
constexpr double kOreMinBlockPx = 1.0;
/** 已扫区块的命中缓存上限（超出先丢最旧的） */
constexpr int kOreCacheChunks = 8192;
/** 单次矿物扫描任务覆盖的区块数：同一 region 内凑一批，减少重复读盘 */
constexpr int kOreChunksPerJob = 64;

/** 玩家标记轮询间隔（level.dat 由游戏自动保存约 45 秒一次，轮询不用太勤） */
constexpr int kPlayerPollMs = 3000;
/** level.dat 距今多久内算「这个世界正被游戏玩着」（覆盖两轮自动保存） */
constexpr qint64 kPlayerFreshMs = 90 * 1000;

/** 是否勾选了至少一种矿物（矿物默认全不选：扫描要读盘，用户要了才扫） */
bool anyOreChecked(const QVector<bool> &flags)
{
    return std::any_of(flags.cbegin(), flags.cend(), [](bool b) { return b; });
}

/** 向下取整的整数除法（方块 → 区块 / 区块 → region，负坐标不能用 int 除法） */
inline int floorDiv(int a, int b)
{
    return int(std::floor(double(a) / double(b)));
}

/** 结构这类不知道 Y 的信息点：坐标只显示 X / Z（矿物点会带上 Y） */
constexpr int kNoY = std::numeric_limits<int>::min();

/** 矿物图标：与结构图标同一套 wiki + 磁盘缓存，key 用 ore_ 前缀隔离 */
QPixmap oreIconPixmap(int ore, int size)
{
    const QVector<OreFinder::OreDef> &defs = OreFinder::allOres();
    if (ore < 0 || ore >= defs.size())
        return QPixmap();
    const auto &d = defs.at(ore);
    return StructureIcons::pixmap(
        3000 + ore, QStringLiteral("ore_") + QLatin1String(d.key),
        QString(QChar::fromLatin1(d.displayName[0])),
        QLatin1String(d.wikiTitle), QString(), QString(), size);
}
/** 中间地图卡片圆角（与顶部工具栏 14px 对齐） */
constexpr qreal kMapCardRadius = 14.0;

/** 结构信息小窗四周留给投影的留白（窗口透明，圆角卡片画在里面） */
constexpr int kPopupShadowMargin = 14;

/** 地图卡片底色（@BG_BASE@；不透，自定义背景不会从地图区透出） */
QColor mapCardBackgroundColor()
{
    if (!ThemeManager::instance())
        return QColor(0xf5, 0xf5, 0xf5);
    switch (ThemeManager::instance()->currentTheme())
    {
    case ThemeManager::LightTheme: return QColor(0xf5, 0xf5, 0xf5);
    case ThemeManager::DarkTheme:  return QColor(0x1a, 0x1a, 0x1a);
    default:                       return QColor(0x2a, 0x2a, 0x2a);
    }
}

/** 地图卡片描边（@BORDER@，与 QSS 卡片描边同值） */
QColor mapCardBorderColor()
{
    if (!ThemeManager::instance())
        return QColor(0xe8, 0xea, 0xed);
    switch (ThemeManager::instance()->currentTheme())
    {
    case ThemeManager::LightTheme: return QColor(0xe8, 0xea, 0xed);
    case ThemeManager::DarkTheme:  return QColor(0x3a, 0x3a, 0x3a);
    default:                       return QColor(0x40, 0x40, 0x40);
    }
}

// ── 用户标记点（右键「添加标记点」）预设图标 ──
/** 白色内置图标 + 彩色圆底；编辑弹窗的选择按钮与画布上的图钉共用 */
struct UserMarkerIconDef
{
    const char *svg;  ///< Images/Icons 下的内置图标
    QRgb color;       ///< 圆形底色
    const char *tip;  ///< 编辑弹窗里按钮的悬停提示
};

const QVector<UserMarkerIconDef> &userMarkerIconDefs()
{
    static const QVector<UserMarkerIconDef> defs = {
        { ":/Images/Icons/pin_filled.svg", qRgb(0xe5, 0x48, 0x4d), "标记" },
        { ":/Images/Icons/star.svg",       qRgb(0xf7, 0x6b, 0x15), "兴趣点" },
        { ":/Images/Icons/check.svg",      qRgb(0x30, 0xa4, 0x6c), "已完成" },
        { ":/Images/Icons/bolt.svg",       qRgb(0xf0, 0xb4, 0x29), "农场 / 刷怪塔" },
        { ":/Images/Icons/globe.svg",      qRgb(0x12, 0xa5, 0x94), "传送门" },
        { ":/Images/Icons/map.svg",        qRgb(0x00, 0x91, 0xff), "宝藏 / 资源" },
        { ":/Images/Icons/wrench.svg",     qRgb(0x8e, 0x4e, 0xc6), "红石机械" },
        { ":/Images/Icons/sparkles.svg",   qRgb(0xe9, 0x3d, 0x82), "稀有地点" },
    };
    return defs;
}

} // namespace

/** 可拖拽 / 滚轮缩放的地表地图画布（仅本文件使用） */
class WorldMapView : public QWidget
{
public:
    explicit WorldMapView(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setMinimumSize(240, 180);
    }

    /** 缩放比例变化（1.0 = 1 图像像素对应 1 屏幕像素） */
    std::function<void(double)> onZoomChanged;
    /** 鼠标指针所在的方块坐标变化 */
    std::function<void(qint64, qint64)> onCursorMoved;
    /** 右键请求菜单：全局坐标 + 该点方块坐标（由页面弹 QMenu） */
    std::function<void(const QPoint &globalPos, qint64 blockX, qint64 blockZ)> onContextMenu;
    /** 一个待绘制的结构标记 */
    struct Marker
    {
        qint64 x = 0;   ///< 方块坐标
        qint64 z = 0;
        int type = -1;  ///< allStructures() 下标
    };

    /** 替换画布上的结构标记（视口 / 开关 / 维度变化时调用） */
    void setMarkers(const QVector<Marker> &markers)
    {
        m_markers = markers;
        m_markerGroupValid = false;
        update();
    }

    /**
     * 群系叠加层：一张与采样网格对齐的小图（一格一像素），
     * 由页面按「选中群系 → 上色 / 未选中 → 透明」重建。
     * 传空图关闭叠加。坐标为方块级网格原点 + 格边长。
     */
    void setBiomeOverlay(const QImage *image, qint64 minBlockX,
                         qint64 minBlockZ, int cellSize)
    {
        m_bioOverlay = image;
        m_bioMinX = minBlockX;
        m_bioMinZ = minBlockZ;
        m_bioCell = qMax(1, cellSize);
        update();
    }

    /**
     * 高亮圈：在指定方块位置画一圈主题色脉冲光环（「跳转并高亮」用）。
     * 传 false 清除。
     */
    void setHighlight(qint64 x, qint64 z, bool on)
    {
        if (m_hlOn == on && m_hlX == x && m_hlZ == z)
            return;
        m_hlOn = on;
        m_hlX = x;
        m_hlZ = z;
        if (on && !m_hlTimer)
        {
            m_hlTimer = new QTimer(this);
            m_hlTimer->setInterval(50);
            // 脉冲只是一圈二十几像素的光环，没必要整张地图（含上千标记）跟着重绘：
            // 每次只把高亮圈所在的小方块标脏，其余部分保持原样
            connect(m_hlTimer, &QTimer::timeout, this, [this]() {
                if (!m_hlOn || !valid())
                {
                    update();
                    return;
                }
                const QPointF c = screenPos(m_hlX, m_hlZ);
                // 半径上限：22 * 1.35 + 8 ≈ 38，留一点余量
                update(QRectF(c.x() - 44, c.y() - 44, 88, 88).toAlignedRect());
            });
        }
        if (m_hlTimer)
        {
            if (on)
            {
                m_hlPhase.start();
                m_hlTimer->start();
            }
            else
            {
                m_hlTimer->stop();
            }
        }
        update();
    }

    /** 当前高亮位置（探针断言用；未高亮返回 false） */
    bool highlightPos(qint64 *x, qint64 *z) const
    {
        if (!m_hlOn)
            return false;
        if (x) *x = m_hlX;
        if (z) *z = m_hlZ;
        return true;
    }

    /** 当前标记数（探针断言用） */
    int markerCount() const { return m_markers.size(); }

    /**
     * 已完成标记集合：key = "type_x_z"。命中的图标以半透明绘制。
     * （页面负责持久化，这里只管显示）
     */
    void setDoneStructures(const QSet<QString> &keys)
    {
        m_doneKeys = keys;
        m_markerGroupValid = false;
        update();
    }

    bool isStructureDone(int type, qint64 x, qint64 z) const
    {
        return m_doneKeys.contains(doneKey(type, x, z));
    }

    // ── 导出框选模式：开启后左键拖拽画一个矩形导出范围（Esc / 右键取消） ──

    /** 开 / 关框选模式；开启时光标变十字，关闭时恢复 */
    void setRectSelectMode(bool on)
    {
        if (m_rectSelectOn == on)
            return;
        m_rectSelectOn = on;
        m_rectDrag = false;
        m_rectCurBlock = QRect();
        setCursor(on ? Qt::CrossCursor : Qt::ArrowCursor);
        update();
    }

    bool rectSelectMode() const { return m_rectSelectOn; }

    /** 取消框选（退出模式并通知页面；未在框选时不通知） */
    void cancelRectSelect()
    {
        if (!m_rectSelectOn)
            return;
        setRectSelectMode(false);
        if (onRectSelectCancelled)
            onRectSelectCancelled();
    }

    /** 框选完成（交出方块矩形， normalized；至少 8×8 方块才算数） */
    std::function<void(const QRect &)> onRectSelected;
    /** 框选被取消（Esc / 右键 / 框太小） */
    std::function<void()> onRectSelectCancelled;

    /** 第 idx 个标记的屏幕中心（视口外 / 无效返回 QPoint()；探针用） */
    QPoint markerScreenPos(int idx) const
    {
        if (idx < 0 || idx >= m_markers.size() || !valid())
            return QPoint();
        const Marker &m = m_markers[idx];
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const QPointF c(m_offset.x() + (double(m.x) - ox) / m_bpp * m_scale,
                        m_offset.y() + (double(m.z) - oz) / m_bpp * m_scale);
        if (!QRectF(0, 0, width(), height()).contains(c))
            return QPoint();
        return c.toPoint();
    }

    /** 第 idx 个标记的方块坐标（打包 QPoint(x, z)；探针用） */
    QPoint markerBlockPos(int idx) const
    {
        if (idx < 0 || idx >= m_markers.size())
            return QPoint();
        return QPoint(int(m_markers[idx].x), int(m_markers[idx].z));
    }

    /** 第 idx 个标记的结构类型（探针用） */
    int markerType(int idx) const
    {
        if (idx < 0 || idx >= m_markers.size())
            return -1;
        return m_markers[idx].type;
    }

    /** 一个已扫描出的矿物点（画布只负责画，扫描与缓存由页面负责） */
    struct OreMarker
    {
        qint64 x = 0;  ///< 方块坐标
        qint64 z = 0;
        int y = 0;     ///< 矿石所在高度（信息窗要显示）
        int ore = -1;  ///< OreFinder::allOres() 下标
    };

    /** 替换画布上的矿物点（页面按矿物下标升序传入，同色可合并批次） */
    void setOreMarkers(const QVector<OreMarker> &markers)
    {
        m_oreMarkers = markers;
        update();
    }

    /** 清空矿物点（缩得太小 / 取消勾选 / 换存档时） */
    void clearOreMarkers()
    {
        if (m_oreMarkers.isEmpty())
            return;
        m_oreMarkers.clear();
        update();
    }

    /** 当前矿物点数（探针断言用） */
    int oreMarkerCount() const { return m_oreMarkers.size(); }

    /** 第 idx 个矿物点的屏幕中心（视口外 / 无效返回 QPoint()；探针用） */
    QPoint oreMarkerScreenPos(int idx) const
    {
        if (idx < 0 || idx >= m_oreMarkers.size() || !valid())
            return QPoint();
        const OreMarker &m = m_oreMarkers[idx];
        const QPointF c = screenPos(m.x, m.z);
        if (!QRectF(0, 0, width(), height()).contains(c))
            return QPoint();
        return c.toPoint();
    }

    /** 第 idx 个矿物点的方块坐标（打包 QPoint(x, z)；探针用） */
    QPoint oreMarkerBlockPos(int idx) const
    {
        if (idx < 0 || idx >= m_oreMarkers.size())
            return QPoint();
        return QPoint(int(m_oreMarkers[idx].x), int(m_oreMarkers[idx].z));
    }

    /** 第 idx 个矿物点的 y（探针用） */
    int oreMarkerBlockY(int idx) const
    {
        if (idx < 0 || idx >= m_oreMarkers.size())
            return 0;
        return m_oreMarkers[idx].y;
    }

    /** 第 idx 个矿物点的矿物下标（探针用） */
    int oreMarkerType(int idx) const
    {
        if (idx < 0 || idx >= m_oreMarkers.size())
            return -1;
        return m_oreMarkers[idx].ore;
    }

    /** 一个用户手放的标记点（右键「添加标记点」创建，随存档持久化） */
    struct UserMarkerItem
    {
        qint64 x = 0;   ///< 方块坐标
        qint64 z = 0;
        int icon = 0;   ///< 预设图标下标（userMarkerIconDefs()）
        QString name;   ///< 自定义名称（画在图钉下方）
    };

    /** 替换画布上的用户标记点（页面在增删改 / 换存档后调用） */
    void setUserMarkers(const QVector<UserMarkerItem> &items)
    {
        m_userMarkers = items;
        update();
    }

    /** 当前用户标记点数（探针断言用） */
    int userMarkerCount() const { return m_userMarkers.size(); }

    /** 第 idx 个用户标记的屏幕位置（图钉锚点；视口外 / 无效返回 QPoint()） */
    QPoint userMarkerScreenPos(int idx) const
    {
        if (idx < 0 || idx >= m_userMarkers.size() || !valid())
            return QPoint();
        const QPointF c = screenPos(m_userMarkers[idx].x, m_userMarkers[idx].z);
        if (!QRectF(0, 0, width(), height()).contains(c))
            return QPoint();
        return c.toPoint();
    }

    /** 第 idx 个用户标记的方块坐标（打包 QPoint(x, z)；探针用） */
    QPoint userMarkerBlockPos(int idx) const
    {
        if (idx < 0 || idx >= m_userMarkers.size())
            return QPoint();
        return QPoint(int(m_userMarkers[idx].x), int(m_userMarkers[idx].z));
    }

    /** 预设图标：彩底圆形 + 白色内置图标（画布与页面弹窗共用同一份缓存） */
    QPixmap userIconPixmap(int idx, int size)
    {
        const auto key = qMakePair(idx, qMax(1, size));
        auto it = m_userIconCache.find(key);
        if (it != m_userIconCache.end())
            return it.value();
        const auto &defs = userMarkerIconDefs();
        if (idx < 0 || idx >= defs.size())
            return QPixmap();
        const auto &d = defs.at(idx);
        const int glyph = qMax(8, size * 10 / 16);
        const QPixmap g = IconHelper::loadColoredIcon(
            QLatin1String(d.svg), Qt::white, glyph).pixmap(glyph, glyph);
        QPixmap pm(size, size);
        pm.fill(Qt::transparent);
        QPainter pt(&pm);
        pt.setRenderHint(QPainter::Antialiasing);
        pt.setPen(Qt::NoPen);
        pt.setBrush(QColor(d.color));
        pt.drawEllipse(pm.rect().adjusted(1, 1, -1, -1));
        if (!g.isNull())
            pt.drawPixmap((size - g.width()) / 2, (size - g.height()) / 2, g);
        pt.end();
        m_userIconCache.insert(key, pm);
        return pm;
    }

    /** 点击用户标记点（先于结构 / 矿物命中；弹信息小窗） */
    std::function<void(const QPoint &globalPos, int idx)> onUserMarkerClicked;

    /** 屏幕点命中的用户标记下标（图钉圆头或名牌，取最近的；未命中 -1） */
    int userMarkerAt(const QPoint &pos) const
    {
        if (m_userMarkers.isEmpty() || !valid())
            return -1;
        QFont f;
        f.setPixelSize(11);
        f.setBold(true);
        const QFontMetrics fm(f);
        int best = -1;
        double bestD = std::numeric_limits<double>::max();
        for (int i = 0; i < m_userMarkers.size(); ++i)
        {
            const UserMarkerItem &m = m_userMarkers[i];
            const QPointF anchor = screenPos(m.x, m.z);
            // 图钉圆头（含白边）+ 尾巴一片的命中半径
            const QPointF cc = userPinCenter(m);
            const double dx = pos.x() - cc.x();
            const double dy = pos.y() - cc.y();
            const double d2 = dx * dx + dy * dy;
            const double hitR = kUserPinSize / 2.0 + 6.0;
            if (d2 <= hitR * hitR && d2 < bestD)
            {
                bestD = d2;
                best = i;
                continue;
            }
            // 名牌也算：名字较长时点名字也能选中
            if (!m.name.isEmpty())
            {
                const int tw = fm.horizontalAdvance(m.name);
                const QRectF lb(anchor.x() - tw / 2.0 - 5.0, anchor.y() + 3.0,
                                tw + 10.0, fm.height() + 4);
                if (lb.contains(pos) && bestD > 0.0)
                {
                    bestD = 0.0;
                    best = i;
                }
            }
        }
        return best;
    }

    // ── 玩家标记（游戏运行中：显示玩家位置与朝向） ──
    struct PlayerMarkerItem
    {
        qint64 x = 0;    ///< 方块坐标
        qint64 z = 0;
        double yaw = 0;  ///< 水平朝向角（MC 约定：0=南/+Z，90=西/-X）
    };

    /** 替换画布上的玩家标记；on=false 清除（游戏没在玩这个存档时） */
    void setPlayerMarker(qint64 x, qint64 z, double yaw, bool on)
    {
        if (m_playerOn == on
            && (!on || (m_player.x == x && m_player.z == z
                        && m_player.yaw == yaw)))
            return;
        m_player.x = x;
        m_player.z = z;
        m_player.yaw = yaw;
        m_playerOn = on;
        update();
    }

    /** 是否显示玩家标记（探针断言用） */
    bool hasPlayerMarker() const { return m_playerOn; }

    /** 第 idx 个结构标记之外的独立探针入口：玩家标记的方块坐标 */
    QPoint playerMarkerBlockPos() const
    {
        return QPoint(int(m_player.x), int(m_player.z));
    }

    /** 玩家标记的朝向角（度；探针断言用） */
    double playerMarkerYaw() const { return m_player.yaw; }

    /** 玩家标记的屏幕中心（未显示 / 视口外返回 QPoint()；探针用） */
    QPoint playerMarkerScreenPos() const
    {
        if (!m_playerOn || !valid())
            return QPoint();
        const QPointF c = screenPos(m_player.x, m_player.z);
        if (!QRectF(0, 0, width(), height()).contains(c))
            return QPoint();
        return c.toPoint();
    }

    /** 点击矿物点（与结构图标同一套信息窗） */
    std::function<void(const QPoint &globalPos, int ore, qint64 x, int y, qint64 z)>
        onOreClicked;

    /** 点击结构图标（未命中图标时走区块选中） */
    std::function<void(const QPoint &globalPos, int structIdx, qint64 x, qint64 z)>
        onStructureClicked;

    /**
     * 完成标记的稳定 key（类型 + 坐标，与存档无关——存档维度由页面分文件保存）。
     * 矿物点复用同一份完成标记集合，类型用 kOreDoneTypeBase + 矿物下标，
     * 与结构（0..N-1）不会撞 key。
     */
    static constexpr int kOreDoneTypeBase = 100000;
    static QString doneKey(int type, qint64 x, qint64 z)
    {
        return QString::number(type) + QLatin1Char('_')
             + QString::number(x) + QLatin1Char('_')
             + QString::number(z);
    }

    /** 选中区块变化（hasSelection, chunkX, chunkZ） */
    std::function<void(bool, qint64, qint64)> onSelectionChanged;
    /**
     * 视口（平移 / 缩放 / 图像尺寸）变化后触发 —— 页面据此调度
     * 视口内 region 的 1:1 细节瓦片加载。
     */
    std::function<void()> onViewportChanged;

    /**
     * 绑定渲染中的画布（不拷贝数据，避免渐进贴图时整图 detach）。
     * @param forceFit 是否强制重新自适应窗口
     */
    void setImageRef(const QImage *image, int minChunkX, int minChunkZ, int bpp,
                     bool forceFit)
    {
        const bool geometryChanged = !image || image->isNull()
            || m_image == nullptr
            || m_imageWidth != image->width()
            || m_imageHeight != image->height()
            || m_minChunkX != minChunkX
            || m_minChunkZ != minChunkZ
            || m_bpp != bpp;

        m_image = image;
        if (!image || image->isNull())
        {
            m_imageWidth = 0;
            m_imageHeight = 0;
            update();
            return;
        }

        m_imageWidth = image->width();
        m_imageHeight = image->height();
        m_minChunkX = minChunkX;
        m_minChunkZ = minChunkZ;
        m_bpp = std::max(1, bpp);
        // 换了画布/新画布内容：缩放缓存作废（缩小时否则会继续画旧画面）
        m_overviewDirty = true;

        if (geometryChanged || forceFit)
        {
            // 新画布：不整图自适应，按固定区块数把出生点放到中心
            resetInitialView(m_initialChunks);
            if (forceFit)
                scheduleInitialView();
        }
        else
            update();
        emitViewport();
    }

    /**
     * 视图刚从空态切过来时还没有真实几何（QStackedWidget 要等布局 pass 才 resize），
     * 先按旧尺寸设一次初始视图，再排一次延迟执行、用真实几何纠正。
     */
    void scheduleInitialView()
    {
        m_pendingFit = true;
        QTimer::singleShot(0, this, [this]() {
            if (!m_pendingFit)
                return;
            if (!valid())
            {
                m_pendingFit = false;
                return;
            }
            // 还没拿到真实几何：保持 pending，交给 resizeEvent 收尾
            if (width() < 64 || height() < 64)
                return;
            m_pendingFit = false;
            resetInitialView(m_initialChunks);
        });
    }

    /** 画布内容变化（渐进渲染贴了新图块）后刷新显示 */
    void refreshImage()
    {
        // 缩小时画的是 m_overviewPix 这张缩放缓存，它只在 scale 变化时重建；
        // 渐进贴入的新图块必须把标记打脏，否则缩小状态下画面会停在第一帧。
        m_overviewDirty = true;
        if (valid())
            update();
    }

    void clearImage()
    {
        m_image = nullptr;
        m_imageWidth = 0;
        m_imageHeight = 0;
        m_overviewPix = QPixmap();
        m_overviewPixScale = -1.0;
        m_tiles.clear();
        update();
        emitViewport();
    }

    bool hasImage() const { return valid(); }

    QImage image() const { return m_image ? *m_image : QImage(); }

    void setGridVisible(bool on)
    {
        m_grid = on;
        update();
    }

    double scale() const { return m_scale; }

    /** 一个方块占几个屏幕像素（= scale / bpp）。1.0 就是"1 像素 = 1 方块" */
    double blockScreenSize() const { return m_scale / double(qMax(1, m_bpp)); }

    /** 一键跳到 1 像素 = 1 方块（视口中心保持不动） */
    void zoomToOneOne()
    {
        if (!valid())
            return;
        const double target = double(qMax(1, m_bpp));
        if (std::abs(m_scale - target) < 1e-9)
            return;
        zoomAt(QPointF(rect().center()), target / m_scale);
    }

    void fitToWindow()
    {
        if (!valid() || width() <= 0 || height() <= 0)
            return;
        const double sx = double(width()) / double(m_imageWidth);
        const double sy = double(height()) / double(m_imageHeight);
        m_scale = std::clamp(std::min(sx, sy) * 0.94, kMinScale, kMaxScale);
        m_offset = QPointF((width() - m_imageWidth * m_scale) * 0.5,
                           (height() - m_imageHeight * m_scale) * 0.5);
        emitZoom();
        emitViewport();
        update();
    }

    /**
     * 初始视图：横向固定显示 visibleChunks 个区块，中心 = 出生点
     * （没读到出生点就用图像几何中心）。**不做整图自适应** —— 打开地图是
     * 从玩家所在处出发看局部，全览留给「适应窗口」/ 0。
     */
    void resetInitialView(int visibleChunks)
    {
        if (!valid() || width() <= 0 || visibleChunks <= 0)
            return;
        // 视口宽度 = visibleChunks × 16 方块；再按 bpp 换算成图像像素比例
        const double blockPx = double(width()) / double(visibleChunks * 16);
        m_scale = std::clamp(blockPx * double(qMax(1, m_bpp)),
                             kMinScale, kMaxScale);

        if (m_hasInitialCenter)
            centerOnBlock(m_initialCenter.x(), m_initialCenter.y());
        else
            centerOnBlock(qint64(m_minChunkX) * 16 + qint64(m_imageWidth) * m_bpp / 2,
                          qint64(m_minChunkZ) * 16 + qint64(m_imageHeight) * m_bpp / 2);
        emitZoom();
        emitViewport();
        update();
    }

    /** 由页面在换存档时喂入出生点（读不到就传 false，回退图像几何中心） */
    void setInitialCenter(qint64 blockX, qint64 blockZ, bool hasSpawn)
    {
        m_hasInitialCenter = hasSpawn;
        m_initialCenter = QPoint(int(blockX), int(blockZ));
    }

    void setInitialVisibleChunks(int chunks)
    {
        m_initialChunks = qMax(4, chunks);
    }

    /** 视口中心所在的方块坐标（探针用来验证初始中心是出生点） */
    QPoint centerBlock() const
    {
        qint64 bx = 0, bz = 0;
        blockAt(rect().center(), &bx, &bz);
        return QPoint(int(bx), int(bz));
    }

    /** 以某个屏幕点为锚缩放（鼠标滚轮用） */
    void zoomAt(const QPointF &anchor, double factor)
    {
        if (!valid())
            return;
        const QPointF imagePt = (anchor - m_offset) / m_scale;
        const double next = std::clamp(m_scale * factor, kMinScale, kMaxScale);
        m_scale = next;
        m_offset = anchor - imagePt * m_scale;
        emitZoom();
        emitViewport();
        update();
    }

    void zoomBy(double factor) { zoomAt(QPointF(rect().center()), factor); }

    void centerOnBlock(qint64 blockX, qint64 blockZ)
    {
        if (!valid())
            return;
        m_pendingFit = false; // 显式居中取消挂起的初始视图，免得回调又拉回出生点
        const double ix = double(blockX - qint64(m_minChunkX) * 16) / m_bpp;
        const double iz = double(blockZ - qint64(m_minChunkZ) * 16) / m_bpp;
        m_offset = QPointF(width() * 0.5 - ix * m_scale,
                           height() * 0.5 - iz * m_scale);
        update();
    }

    /** 屏幕点 → 方块坐标（图像范围外也返回真实坐标） */
    void blockAt(const QPoint &pos, qint64 *bx, qint64 *bz) const
    {
        const double ix = (pos.x() - m_offset.x()) / m_scale;
        const double iz = (pos.y() - m_offset.y()) / m_scale;
        *bx = qint64(m_minChunkX) * 16 + qRound(ix * m_bpp);
        *bz = qint64(m_minChunkZ) * 16 + qRound(iz * m_bpp);
    }

    /** 平移视图（快捷键 WASD / 方向键用，单位为屏幕像素） */
    void panBy(const QPoint &delta)
    {
        if (!valid())
            return;
        m_offset += delta;
        emitViewport();
        update();
    }

    bool hasSelection() const { return m_hasSelection; }

    void selectedChunk(qint64 *chunkX, qint64 *chunkZ) const
    {
        if (chunkX) *chunkX = m_selChunkX;
        if (chunkZ) *chunkZ = m_selChunkZ;
    }

    void clearSelection()
    {
        if (!m_hasSelection)
            return;
        m_hasSelection = false;
        update();
        notifySelection();
    }

    // ── 1:1 细节瓦片（region → 512×512，1 像素 = 1 方块） ──

    void setTile(int rx, int rz, const QImage &tile)
    {
        if (tile.isNull())
            return;
        m_tiles.insert(QPoint(rx, rz), tile);
        update();
    }

    void removeTile(const QPoint &key)
    {
        if (m_tiles.remove(key) > 0)
            update();
    }

    void clearTiles()
    {
        if (m_tiles.isEmpty())
            return;
        m_tiles.clear();
        update();
    }

    bool hasTile(const QPoint &key) const { return m_tiles.contains(key); }
    int tileCount() const { return m_tiles.size(); }

    /** 当前视口覆盖的 region 闭区间（横纵各自闭区间，可能很大） */
    QRect visibleRegionRange() const
    {
        if (!valid() || width() <= 0 || height() <= 0)
            return QRect();
        const double imgL = (0.0 - m_offset.x()) / m_scale;
        const double imgR = (double(width()) - m_offset.x()) / m_scale;
        const double imgT = (0.0 - m_offset.y()) / m_scale;
        const double imgB = (double(height()) - m_offset.y()) / m_scale;
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const double bL = ox + imgL * m_bpp;
        const double bR = ox + imgR * m_bpp;
        const double bT = oz + imgT * m_bpp;
        const double bB = oz + imgB * m_bpp;

        auto toRegion = [](double block) {
            return int(std::floor(block / 512.0));
        };
        // 右/下是开区间，先减一个极小量再取整，避免贴边多算一行
        const double eps = 1e-6;
        return QRect(QPoint(toRegion(bL), toRegion(bT)),
                     QPoint(toRegion(bR - eps), toRegion(bB - eps)));
    }

    /**
     * 画布图像覆盖的 region 闭区间：细节瓦片调度必须裁剪在画布内 ——
     * 种子预测会让视口拖出图像后仍渲得出内容，画到边框外会很怪
     */
    QRect imageRegionRange() const
    {
        if (!valid())
            return QRect();
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const double eps = 1e-6;
        auto toRegion = [](double block) {
            return int(std::floor(block / 512.0));
        };
        return QRect(QPoint(toRegion(ox), toRegion(oz)),
                     QPoint(toRegion(ox + double(m_imageWidth) * m_bpp - eps),
                            toRegion(oz + double(m_imageHeight) * m_bpp - eps)));
    }

    /** 视口中心所在的 region（细节加载按到它的距离排序） */
    QPoint centerRegion() const
    {
        if (!valid())
            return QPoint();
        qint64 bx = 0, bz = 0;
        blockAt(rect().center(), &bx, &bz);
        // 负坐标要向下取整（int 除法向零截断会把 -1 归到 region 0）
        return QPoint(int(std::floor(double(bx) / 512.0)),
                      int(std::floor(double(bz) / 512.0)));
    }

    /** 当前视口覆盖的方块闭区间（矿物按区块扫描时用它换算区块范围） */
    QRect visibleBlockRange() const
    {
        if (!valid() || width() <= 0 || height() <= 0)
            return QRect();
        const double imgL = (0.0 - m_offset.x()) / m_scale;
        const double imgR = (double(width()) - m_offset.x()) / m_scale;
        const double imgT = (0.0 - m_offset.y()) / m_scale;
        const double imgB = (double(height()) - m_offset.y()) / m_scale;
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        // 右/下是开区间，先减一个极小量再取整，避免贴边多算一格
        const double eps = 1e-6;
        return QRect(QPoint(int(std::floor(ox + imgL * m_bpp)),
                            int(std::floor(oz + imgT * m_bpp))),
                     QPoint(int(std::floor(ox + imgR * m_bpp - eps)),
                            int(std::floor(oz + imgB * m_bpp - eps))));
    }

    /** 画布图像覆盖的方块闭区间（区块扫描裁剪在画布内） */
    QRect imageBlockRange() const
    {
        if (!valid())
            return QRect();
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const double eps = 1e-6;
        return QRect(QPoint(int(std::floor(ox)), int(std::floor(oz))),
                     QPoint(int(std::floor(ox + double(m_imageWidth) * m_bpp - eps)),
                            int(std::floor(oz + double(m_imageHeight) * m_bpp - eps))));
    }

    /** 视口中心所在的区块（矿物扫描按到它的距离排序） */
    QPoint centerChunk() const
    {
        if (!valid())
            return QPoint();
        qint64 bx = 0, bz = 0;
        blockAt(rect().center(), &bx, &bz);
        return QPoint(int(std::floor(double(bx) / 16.0)),
                      int(std::floor(double(bz) / 16.0)));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // 中间地图区：圆角不透卡片 —— 底色固定主题底色，自定义背景（壁纸/纯色）
        // 不会从地图区透出；四角圆角外仍透出页面背景，形成悬浮卡片观感
        const QRectF outer = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath clip;
        clip.addRoundedRect(outer, kMapCardRadius, kMapCardRadius);
        p.fillPath(clip, mapCardBackgroundColor());
        p.setClipPath(clip);

        if (!valid())
        {
            p.setPen(palette().color(QPalette::Mid));
            p.drawText(rect(), Qt::AlignCenter,
                       QStringLiteral("还没有可显示的地图"));
            p.setClipping(false);
            p.setPen(QPen(mapCardBorderColor(), 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(outer, kMapCardRadius, kMapCardRadius);
            return;
        }

        const QRectF target(m_offset.x(), m_offset.y(),
                            m_imageWidth * m_scale,
                            m_imageHeight * m_scale);
        p.fillRect(target, kVoidColor);

        // 底层：概览（先大致） → 上层：已加载的 1:1 瓦片（再精细）
        drawOverview(p, target);
        drawTiles(p);
        drawBiomeOverlay(p);
        drawOreMarkers(p);

        if (m_grid)
            drawGrid(p, target);

        drawMarkers(p);
        drawUserMarkers(p);
        drawPlayerMarker(p);
        drawHighlight(p);

        if (m_hasSelection)
            drawSelection(p, target);

        // 导出框选：主题色半透明矩形 + 尺寸标签（画在最上层，任何底色都看得清）
        if (m_rectSelectOn && !m_rectCurBlock.isNull())
        {
            const QColor accent(ThemeManager::instance()->currentThemeColor());
            const QPointF tl = screenPos(m_rectCurBlock.left(),
                                         m_rectCurBlock.top());
            const QPointF br = screenPos(qint64(m_rectCurBlock.right()) + 1,
                                         qint64(m_rectCurBlock.bottom()) + 1);
            const QRectF sr(tl, br);
            p.fillRect(sr, QColor(accent.red(), accent.green(), accent.blue(), 46));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(accent, 1.6));
            p.drawRect(sr);
            if (m_rectDrag)
            {
                QFont f = p.font();
                f.setPixelSize(11);
                f.setBold(true);
                p.setFont(f);
                const QString label = QStringLiteral("%1 × %2 方块")
                    .arg(m_rectCurBlock.width())
                    .arg(m_rectCurBlock.height());
                const QFontMetrics fm(f);
                const int tw = fm.horizontalAdvance(label) + 10;
                const int th = fm.height() + 6;
                const QRectF lb(br.x() - tw, sr.top() - th - 6.0, tw, th);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(20, 22, 26, 185));
                p.drawRoundedRect(lb, 4, 4);
                p.setPen(Qt::white);
                p.drawText(lb, Qt::AlignCenter, label);
                p.setBrush(Qt::NoBrush);
            }
        }

        // 显式清 brush：drawMarkers 的白描边若泄漏，这里会把整图画布刷白
        p.setBrush(Qt::NoBrush);
        p.setPen(QColor(255, 255, 255, 32));
        p.drawRect(target);

        p.setClipping(false);
        p.setPen(QPen(mapCardBorderColor(), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(outer, kMapCardRadius, kMapCardRadius);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        // 布局刚把真实尺寸交给视图时，用它纠正此前的自适应
        if (m_pendingFit && valid())
        {
            m_pendingFit = false;
            resetInitialView(m_initialChunks);
        }
        emitViewport();
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (!valid())
        {
            QWidget::mousePressEvent(event);
            return;
        }

        if (m_rectSelectOn)
        {
            if (event->button() == Qt::LeftButton)
            {
                qint64 bx = 0, bz = 0;
                blockAt(event->pos(), &bx, &bz);
                m_rectDrag = true;
                m_rectAnchor = QPoint(int(bx), int(bz));
                m_rectCurBlock = QRect(m_rectAnchor, QSize(1, 1));
                update();
            }
            else if (event->button() == Qt::RightButton)
            {
                cancelRectSelect();
            }
            event->accept();
            return;
        }

        if (event->button() == Qt::LeftButton
            || event->button() == Qt::MiddleButton)
        {
            // 左键/中键都能拖拽平移；区分"单击"与"拖拽"靠移动距离阈值
            m_panning = true;
            m_moved = false;
            m_pressPos = event->pos();
            m_lastPos = event->pos();
            setCursor(Qt::ClosedHandCursor);
            event->accept();
            return;
        }

        if (event->button() == Qt::RightButton && onContextMenu)
        {
            qint64 bx = 0, bz = 0;
            blockAt(event->pos(), &bx, &bz);
            onContextMenu(event->globalPosition().toPoint(), bx, bz);
            event->accept();
            return;
        }

        QWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_rectSelectOn && m_rectDrag)
        {
            qint64 bx = 0, bz = 0;
            blockAt(event->pos(), &bx, &bz);
            m_rectCurBlock = QRect(m_rectAnchor,
                                   QPoint(int(bx), int(bz))).normalized();
            update();
            event->accept();
            return;
        }
        if (m_panning)
        {
            const QPoint delta = event->pos() - m_lastPos;
            m_lastPos = event->pos();
            m_offset += delta;
            if ((event->pos() - m_pressPos).manhattanLength() >= kClickSlop)
                m_moved = true;
            update();
        }
        if (onCursorMoved && valid())
        {
            qint64 bx = 0, bz = 0;
            blockAt(event->pos(), &bx, &bz);
            onCursorMoved(bx, bz);
        }
        QWidget::mouseMoveEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (m_rectSelectOn && event->button() == Qt::LeftButton && m_rectDrag)
        {
            m_rectDrag = false;
            const QRect sel = m_rectCurBlock;
            m_rectCurBlock = QRect();
            update();
            // 太小的框按误触取消（至少 8×8 方块）
            if (sel.width() < 8 || sel.height() < 8)
            {
                if (onRectSelectCancelled)
                    onRectSelectCancelled();
                event->accept();
                return;
            }
            setRectSelectMode(false);
            if (onRectSelected)
                onRectSelected(sel);
            event->accept();
            return;
        }
        if (m_panning
            && (event->button() == Qt::LeftButton
                || event->button() == Qt::MiddleButton))
        {
            m_panning = false;
            unsetCursor();
            // 没有拖动 → 视为点击：先看是否点在用户标记上（弹信息小窗），
            // 其次结构图标、矿物点（同一个信息窗），都没命中才切换区块选中态
            if (!m_moved && event->button() == Qt::LeftButton)
            {
                const int uhit = userMarkerAt(event->pos());
                if (uhit >= 0 && onUserMarkerClicked)
                {
                    onUserMarkerClicked(event->globalPosition().toPoint(), uhit);
                }
                else
                {
                    const int hit = markerAt(event->pos());
                    if (hit >= 0 && onStructureClicked)
                    {
                        const Marker &m = m_markers[hit];
                        onStructureClicked(event->globalPosition().toPoint(),
                                           m.type, m.x, m.z);
                    }
                    else
                    {
                        const int ohit = oreMarkerAt(event->pos());
                        if (ohit >= 0 && onOreClicked)
                        {
                            const OreMarker &m = m_oreMarkers[ohit];
                            onOreClicked(event->globalPosition().toPoint(),
                                         m.ore, m.x, m.y, m.z);
                        }
                        else
                        {
                            toggleSelectionAt(event->pos());
                        }
                    }
                }
            }
        }
        QWidget::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && valid())
        {
            zoomAt(event->position(), 1.6);
            event->accept();
            return;
        }
        QWidget::mouseDoubleClickEvent(event);
    }

    void wheelEvent(QWheelEvent *event) override
    {
        if (!valid())
        {
            event->ignore();
            return;
        }
        // 滚轮缩放：以光标为锚（Shift+滚轮改为垂直平移）
        if (event->modifiers() & Qt::ShiftModifier)
        {
            const int step = (event->angleDelta().y() > 0) ? 60 : -60;
            panBy(QPoint(0, -step));
            event->accept();
            return;
        }
        const double factor = (event->angleDelta().y() > 0) ? 1.25 : 0.8;
        zoomAt(event->position(), factor);
        event->accept();
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        // 框选模式里 Esc 取消（视图持有焦点时直接消费）
        if (m_rectSelectOn && event->key() == Qt::Key_Escape)
        {
            cancelRectSelect();
            event->accept();
            return;
        }
        QWidget::keyPressEvent(event);
    }

private:
    static constexpr double kMinScale = 0.02;
    static constexpr double kMaxScale = 64.0;
    /** 单击 / 拖拽的判定阈值（像素） */
    static constexpr int kClickSlop = 4;
    /** 地图上结构图标的边长（像素） */
    static constexpr int kMarkerSize = 30;
    /** 图标白色描边宽度（白色圆角底比图标多出的边） */
    static constexpr int kMarkerStroke = 2;

    void emitZoom()
    {
        if (onZoomChanged)
            onZoomChanged(m_scale);
    }

    void emitViewport()
    {
        if (onViewportChanged)
            onViewportChanged();
    }

    /** region (rx,rz) 在屏幕上的矩形（统一走 overview 的方块坐标系） */
    QRectF regionRect(int rx, int rz) const
    {
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const double x0 = (double(rx) * 512.0 - ox) / m_bpp;
        const double z0 = (double(rz) * 512.0 - oz) / m_bpp;
        const double size = 512.0 / m_bpp;
        return QRectF(m_offset.x() + x0 * m_scale,
                      m_offset.y() + z0 * m_scale,
                      size * m_scale, size * m_scale);
    }

    /**
     * 概览整图的缩放缓存（只在 scale<1 时启用）。
     * 没有它的话，平移每帧都要对整图做一次重采样（大世界 10ms+），拖起来必掉帧；
     * 有了它拖动只是 blit 一张位图。scale≥1 走裁剪子区域绘制（1:1 本身很快）。
     */
    void syncOverviewCache()
    {
        if (!valid() || m_scale >= 1.0)
        {
            m_overviewPix = QPixmap();
            m_overviewPixScale = -1.0;
            m_overviewDirty = false;
            return;
        }
        // 渐进渲染会把新图块贴进 m_image：dirty 时重建，但限速，
        // 免得大世界每来一批图块就整图重采样一次（缩放本身就很贵）。
        const bool sameScale = !m_overviewPix.isNull()
            && std::abs(m_overviewPixScale - m_scale) < 1e-6;
        if (!sameScale)
        {
            // 缩放变了 / 首次：立刻重建
        }
        else if (!m_overviewDirty)
        {
            return;
        }
        else if (m_overviewRebuild.isValid() && m_overviewRebuild.elapsed() < 200)
        {
            // 限速中：稍后补一帧，免得最后一批图块卡在缓存里没人重画
            if (!m_overviewRepaintQueued)
            {
                m_overviewRepaintQueued = true;
                QTimer::singleShot(210, this, [this]() {
                    m_overviewRepaintQueued = false;
                    update();
                });
            }
            return;
        }
        const QSize want(qMax(1, int(std::lround(double(m_imageWidth) * m_scale))),
                         qMax(1, int(std::lround(double(m_imageHeight) * m_scale))));
        // 先缩成小图再转 QPixmap：直接 fromImage(整图) 对大世界是几百 MB 的转换
        m_overviewPix = QPixmap::fromImage(
            m_image->scaled(want, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        m_overviewPixScale = m_scale;
        m_overviewDirty = false;
        m_overviewRebuild.restart();
    }

    void notifySelection()
    {
        if (onSelectionChanged)
            onSelectionChanged(m_hasSelection, m_selChunkX, m_selChunkZ);
    }

    /** 点击位置 → 区块选中切换（点在图外不选，点同一区块取消） */
    void toggleSelectionAt(const QPoint &pos)
    {
        qint64 bx = 0, bz = 0;
        blockAt(pos, &bx, &bz);

        const qint64 minX = qint64(m_minChunkX) * 16;
        const qint64 minZ = qint64(m_minChunkZ) * 16;
        if (bx < minX || bz < minZ
            || bx >= minX + qint64(m_imageWidth) * m_bpp
            || bz >= minZ + qint64(m_imageHeight) * m_bpp)
            return; // 点在地图范围外

        const qint64 cx = bx >> 4;
        const qint64 cz = bz >> 4;
        if (m_hasSelection && m_selChunkX == cx && m_selChunkZ == cz)
        {
            clearSelection();
            return;
        }
        m_hasSelection = true;
        m_selChunkX = cx;
        m_selChunkZ = cz;
        update();
        notifySelection();
    }

    /** 方块坐标 → 画布屏幕坐标 */
    QPointF screenPos(qint64 x, qint64 z) const
    {
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        return QPointF(m_offset.x() + (double(x) - ox) / m_bpp * m_scale,
                       m_offset.y() + (double(z) - oz) / m_bpp * m_scale);
    }

    /** 屏幕上合并后的一组同类型结构标记（count≥2 时画右上角 ×N 角标） */
    struct MarkerGroup
    {
        QPointF center;     ///< 成员屏幕坐标平均（绘制 / 命中共用）
        int type = -1;      ///< allStructures() 下标
        int count = 1;      ///< 合并进来的标记数
        int firstIdx = 0;   ///< 组内首个标记下标（点击弹窗取它的坐标）
        bool allDone = false; ///< 组内是否全部已标记完成（全完成才半透明）
    };

    /**
     * 把屏幕上挤在一起的同类型标记合并成组：中心距小于一个图标边长即视为
     * "太密集"（两个图标会叠住看不清），合并后只画一个并在右上角标 ×N。
     * 仅同类型合并，不同类型即使挨着也各画各的。
     */
    QVector<MarkerGroup> buildMarkerGroups() const
    {
        // 视口没变就直接复用上一次的合并结果（脉冲重绘、鼠标移动的高频重绘都靠它）
        if (m_markerGroupValid && m_mgCount == m_markers.size()
            && m_mgDoneCount == m_doneKeys.size() && m_mgScale == m_scale
            && m_mgOffset == m_offset && m_mgSize == size())
            return m_markerGroupCache;

        QVector<MarkerGroup> groups;
        const int n = m_markers.size();
        if (n == 0)
        {
            m_markerGroupCache = groups;
            m_markerGroupValid = true;
            m_mgCount = 0;
            m_mgDoneCount = m_doneKeys.size();
            m_mgScale = m_scale;
            m_mgOffset = m_offset;
            m_mgSize = size();
            return groups;
        }
        groups.reserve(n);
        QVector<bool> used(n, false);
        const double mergeDist = double(kMarkerSize);
        const double mergeDist2 = mergeDist * mergeDist;

        for (int i = 0; i < n; ++i)
        {
            if (used[i] || m_markers[i].type < 0)
                continue;
            used[i] = true;
            MarkerGroup g;
            g.type = m_markers[i].type;
            g.firstIdx = i;
            QVector<QPointF> pts;
            pts.append(screenPos(m_markers[i].x, m_markers[i].z));
            const bool firstDone = m_doneKeys.contains(
                doneKey(m_markers[i].type, m_markers[i].x, m_markers[i].z));
            bool allDone = firstDone;

            // 单链接吸收：与组内任一成员够近的同类型标记并入
            for (int j = i + 1; j < n; ++j)
            {
                if (used[j] || m_markers[j].type != g.type)
                    continue;
                const QPointF cj = screenPos(m_markers[j].x, m_markers[j].z);
                bool near = false;
                for (const QPointF &pk : pts)
                {
                    const double dx = cj.x() - pk.x();
                    const double dy = cj.y() - pk.y();
                    if (dx * dx + dy * dy < mergeDist2)
                    {
                        near = true;
                        break;
                    }
                }
                if (!near)
                    continue;
                used[j] = true;
                pts.append(cj);
                allDone = allDone
                    && m_doneKeys.contains(doneKey(g.type, m_markers[j].x,
                                                   m_markers[j].z));
            }

            double sx = 0, sy = 0;
            for (const QPointF &q : pts)
            {
                sx += q.x();
                sy += q.y();
            }
            g.center = QPointF(sx / double(pts.size()),
                               sy / double(pts.size()));
            g.count = pts.size();
            g.allDone = allDone;
            groups.append(g);
        }

        m_markerGroupCache = groups;
        m_markerGroupValid = true;
        m_mgCount = m_markers.size();
        m_mgDoneCount = m_doneKeys.size();
        m_mgScale = m_scale;
        m_mgOffset = m_offset;
        m_mgSize = size();
        return m_markerGroupCache;
    }

    /** 结构标记：画在方块坐标上；缩到方块不可辨时只保留稀有结构 */
    void drawMarkers(QPainter &p)
    {
        if (m_markers.isEmpty() || !valid())
            return;
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        const bool tiny = blockScreenSize() < 0.5; // 方块太小：只画稀有结构
        const auto &defs = StructureFinder::allStructures();
        const int half = kMarkerSize / 2 + kMarkerStroke;
        for (const MarkerGroup &g : buildMarkerGroups())
        {
            if (g.type < 0 || g.type >= defs.size())
                continue;
            const auto &d = defs[g.type];
            if (tiny && !d.rare)
                continue;
            const QPointF &c = g.center;
            if (!QRectF(-40, -40, width() + 80, height() + 80).contains(c))
                continue; // 视口外
            const QPixmap pm = StructureIcons::pixmap(
                g.type, QLatin1String(d.key),
                QString(QChar::fromLatin1(d.displayName[0])),
                QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
                QLatin1String(d.envSprite), kMarkerSize);
            const QRect bg(int(c.x()) - half, int(c.y()) - half,
                           half * 2, half * 2);
            p.setOpacity(g.allDone && g.count >= 1 ? 0.35 : 1.0);
            // 白色描边：比图标大一圈的白色圆角底，图标盖在上面
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::white);
            p.drawRoundedRect(bg, 7, 7);
            p.setBrush(Qt::NoBrush); // 不恢复的话 paintEvent 末尾的 drawRect 会填白整张画布
            p.setPen(Qt::NoPen);
            p.drawPixmap(QPoint(int(c.x()) - pm.width() / 2,
                                int(c.y()) - pm.height() / 2),
                         pm);

            // 密集合并角标：×2 / ×3 … 贴在图标右上角
            if (g.count >= 2)
            {
                QFont f = p.font();
                f.setPixelSize(10);
                f.setBold(true);
                p.setFont(f);
                const QString badge = QStringLiteral("×%1").arg(g.count);
                const QFontMetrics fm(f);
                const int padX = 4;
                const int bw = fm.horizontalAdvance(badge) + padX * 2;
                const int bh = fm.height() + 2;
                const QRect br(bg.right() - bw + 4, bg.top() - bh + 4,
                               bw, bh);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(28, 30, 34, 230));
                p.drawRoundedRect(br, bh / 2.0, bh / 2.0);
                p.setPen(Qt::white);
                p.drawText(br, Qt::AlignCenter, badge);
            }
            p.setOpacity(1.0);
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(Qt::NoPen);
    }

    /** 屏幕点命中的结构标记下标（未命中返回 -1；命中半径含白边） */
    int markerAt(const QPoint &pos) const
    {
        if (m_markers.isEmpty() || !valid())
            return -1;
        const double hit = (kMarkerSize / 2.0 + kMarkerStroke) + 3.0;
        for (const MarkerGroup &g : buildMarkerGroups())
        {
            if (std::abs(g.center.x() - pos.x()) <= hit
                && std::abs(g.center.y() - pos.y()) <= hit)
                return g.firstIdx;
        }
        return -1;
    }

    /**
     * 群系叠加层：选中群系的采样格子按代表色半透明铺在地图上
     * （一格一像素的 QImage 最近邻拉伸 —— 边界呈方块状，与地图像素感一致）
     */
    void drawBiomeOverlay(QPainter &p)
    {
        if (!m_bioOverlay || m_bioOverlay->isNull() || !valid())
            return;
        const double ox = double(m_minChunkX) * 16.0;
        const double oz = double(m_minChunkZ) * 16.0;
        const double x0 = (double(m_bioMinX) - ox) / m_bpp;
        const double z0 = (double(m_bioMinZ) - oz) / m_bpp;
        const double sz = double(m_bioCell) / m_bpp;
        const QRectF target(m_offset.x() + x0 * m_scale,
                            m_offset.y() + z0 * m_scale,
                            sz * m_bioOverlay->width() * m_scale,
                            sz * m_bioOverlay->height() * m_scale);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.setOpacity(0.55);
        p.drawImage(target, *m_bioOverlay);
        p.setOpacity(1.0);
    }

    /**
     * 矿物点：每个命中画一个小方块（矿物代表色，密集时不描边）。
     * 页面只在放大到足够大（1 屏幕像素 ≈ 1 方块）时才给点，这里再按视野裁剪，
     * 拖动画布时不必遍历视野外的点。
     *
     * 恰好 1:1 时相邻方块只隔 1 像素，若仍给每点描 1px 黑边，整片矿脉会被
     * 描边糊成一张黑网（看着像阴影而不是矿）。所以每方块屏幕尺寸很小时不描边、
     * 用略大于间距的实心块，让密集矿脉连成一片本色；放大后才回到"点"的形态。
     */
    void drawOreMarkers(QPainter &p)
    {
        if (m_oreMarkers.isEmpty() || !valid())
            return;
        const QVector<OreFinder::OreDef> &defs = OreFinder::allOres();
        const double bpx = blockScreenSize();
        const bool dense = bpx < 2.0;
        const double sz = dense ? qBound(2.0, 1.6 * bpx, 3.0)
                                : qBound(4.0, 1.2 * bpx, 10.0);
        const QRectF cull = QRectF(rect()).adjusted(-sz, -sz, sz, sz);
        const double half = sz / 2.0;

        p.setPen(dense ? Qt::NoPen : QPen(QColor(0, 0, 0, 130), 1.0));
        int lastOre = -2;
        QColor color;
        // 已标记完成的矿点压暗画（和结构一致：做过标记的会淡下去）。
        // 没有完成标记时只跑一遍，别为几千个点白做 key 拼接与哈希。
        const bool hasDone = !m_doneKeys.isEmpty();
        const int passes = hasDone ? 2 : 1;
        for (int pass = 0; pass < passes; ++pass)
        {
            p.setOpacity(pass == 0 ? 1.0 : 0.3);
            for (const OreMarker &m : m_oreMarkers)
            {
                if (hasDone && isOreDone(m) != (pass == 1))
                    continue;
                if (m.ore != lastOre)
                {
                    lastOre = m.ore;
                    color = (m.ore >= 0 && m.ore < defs.size())
                                ? defs.at(m.ore).color : QColor(0x9e, 0x9e, 0x9e);
                }
                p.setBrush(color);
                const QPointF c = screenPos(m.x, m.z);
                if (!cull.contains(c))
                    continue;
                p.drawRect(QRectF(c.x() - half, c.y() - half, sz, sz));
            }
        }
        p.setOpacity(1.0);
        p.setBrush(Qt::NoBrush);
    }

    /** 该矿点是否已标记完成（与结构共用完成标记集合） */
    bool isOreDone(const OreMarker &m) const
    {
        return m_doneKeys.contains(doneKey(kOreDoneTypeBase + m.ore, m.x, m.z));
    }

    /** 屏幕点命中的矿物点下标（取最近的一个；未命中 -1） */
    int oreMarkerAt(const QPoint &pos) const
    {
        if (m_oreMarkers.isEmpty() || !valid())
            return -1;
        const double bpx = blockScreenSize();
        const double sz = bpx < 2.0 ? qBound(2.0, 1.6 * bpx, 3.0)
                                    : qBound(4.0, 1.2 * bpx, 10.0);
        const double hit = qMax(sz / 2.0 + 2.0, 4.0);
        int best = -1;
        double bestD = hit * hit;
        for (int i = 0; i < m_oreMarkers.size(); ++i)
        {
            const QPointF c = screenPos(m_oreMarkers[i].x, m_oreMarkers[i].z);
            if (!QRectF(rect()).adjusted(-hit, -hit, hit, hit).contains(c))
                continue;
            const double dx = c.x() - pos.x();
            const double dy = c.y() - pos.y();
            const double d = dx * dx + dy * dy;
            if (d <= bestD)
            {
                bestD = d;
                best = i;
            }
        }
        return best;
    }

    // ── 用户标记点（图钉 + 名称标签） ──

    /** 图钉圆头直径（像素；锚点 = 尾尖，圆心在锚点上方） */
    static constexpr int kUserPinSize = 24;

    /** 图钉圆心的屏幕位置（锚点在尾尖，圆心抬高半径 + 尾长） */
    QPointF userPinCenter(const UserMarkerItem &m) const
    {
        const QPointF c = screenPos(m.x, m.z);
        return QPointF(c.x(), c.y() - kUserPinSize / 2.0 - 4.0);
    }

    /**
     * 用户标记：白色描边的彩色图钉 + 白色图标，下面挂一条深色小名牌。
     * 名牌也算命中区（名字较长时好点中）。
     */
    void drawUserMarkers(QPainter &p)
    {
        if (m_userMarkers.isEmpty() || !valid())
            return;
        const auto &defs = userMarkerIconDefs();
        const double r = kUserPinSize / 2.0;
        QFont f = p.font();
        f.setPixelSize(11);
        f.setBold(true);
        const QFontMetrics fm(f);
        for (const UserMarkerItem &m : m_userMarkers)
        {
            const QPointF anchor = screenPos(m.x, m.z);
            if (!QRectF(-60, -60, width() + 120, height() + 120).contains(anchor))
                continue; // 视口外
            const QColor col(m.icon >= 0 && m.icon < defs.size()
                                 ? QColor(defs.at(m.icon).color)
                                 : QColor(0x70, 0x70, 0x70));
            const QPointF cc = userPinCenter(m);
            // 尾巴：三角尖指向真实方块位置（先画，圆头盖住接缝）
            p.setPen(QPen(QColor(0, 0, 0, 70), 1.0));
            p.setBrush(col);
            p.drawPolygon(QPolygonF() << cc + QPointF(-4.0, r - 5.0)
                                      << cc + QPointF(4.0, r - 5.0)
                                      << anchor);
            // 白描边圈 + 彩色圆底
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::white);
            p.drawEllipse(cc, r + 2.5, r + 2.5);
            p.setPen(QPen(QColor(0, 0, 0, 60), 1.0));
            p.setBrush(col);
            p.drawEllipse(cc, r + 1.5, r + 1.5);
            p.setPen(Qt::NoPen);
            const QPixmap pm = userIconPixmap(m.icon, kUserPinSize - 8);
            if (!pm.isNull())
                p.drawPixmap(QPoint(int(cc.x()) - pm.width() / 2,
                                    int(cc.y()) - pm.height() / 2),
                             pm);

            // 名称标签：深色圆角小底 + 白字，压在地图任何底色上都读得清
            if (!m.name.isEmpty())
            {
                p.setFont(f);
                const int tw = fm.horizontalAdvance(m.name);
                const QRectF lb(anchor.x() - tw / 2.0 - 5.0, anchor.y() + 3.0,
                                tw + 10.0, fm.height() + 4);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(20, 22, 26, 180));
                p.drawRoundedRect(lb, 4, 4);
                p.setPen(Qt::white);
                p.drawText(lb, Qt::AlignCenter, m.name);
            }
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(Qt::NoPen);
    }

    /**
     * 玩家标记：主题色圆点 + 沿朝向伸出的实心箭头（位置指示器样式）。
     * MC 的 yaw 0 = 面朝 +Z（南），90 = 面朝 -X（西）；地图上 X 向右（东）、
     * Z 向下（南），所以屏幕方向向量是 (-sin yaw, cos yaw)，画布 y 轴向下
     * 正好与 Z 同向，直接用 atan2 求旋转角即可。
     */
    void drawPlayerMarker(QPainter &p)
    {
        if (!m_playerOn || !valid())
            return;
        const QPointF c = screenPos(m_player.x, m_player.z);
        if (!QRectF(-40, -40, width() + 80, height() + 80).contains(c))
            return; // 视口外

        const QColor accent(ThemeManager::instance()->currentThemeColor());
        const double yawRad = qDegreesToRadians(m_player.yaw);
        const double thetaDeg =
            qRadiansToDegrees(std::atan2(std::cos(yawRad), -std::sin(yawRad)));

        p.save();
        p.translate(c);
        p.rotate(thetaDeg);
        // 箭头：尖朝旋转后的 +X 方向，白描边 + 主题色填充（与图钉风格一致）
        QPolygonF arrow;
        arrow << QPointF(16.0, 0.0) << QPointF(3.0, 6.0) << QPointF(3.0, -6.0);
        p.setPen(QPen(Qt::white, 2.0));
        p.setBrush(accent);
        p.drawPolygon(arrow);
        p.restore();

        // 圆点压在箭头根部：白圈 + 主题色圆底
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(c, 7.5, 7.5);
        p.setPen(QPen(QColor(0, 0, 0, 60), 1.0));
        p.setBrush(accent);
        p.drawEllipse(c, 6.0, 6.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(Qt::NoPen);
    }

    /** 高亮圈：主题色脉冲光环（sin 相位缩放），标记「刚跳转过来的内容」 */
    void drawHighlight(QPainter &p)
    {
        if (!m_hlOn || !valid())
            return;
        const QPointF c = screenPos(m_hlX, m_hlZ);
        if (!QRectF(-80, -80, width() + 160, height() + 160).contains(c))
            return;
        const double t = double(m_hlPhase.elapsed() % 1200) / 1200.0;
        const double pulse = 1.0 + 0.35 * std::sin(t * 2.0 * 3.14159265358979323846);
        const double r = 22.0 * pulse;
        const QColor accent(ThemeManager::instance()->currentThemeColor());
        // 外圈脉冲 + 内圈实线，保证静态截图也能看出高亮
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 70));
        p.drawEllipse(c, r + 8.0, r + 8.0);
        QPen pen(accent, 2.5);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, r, r);
    }

    /** 选中区块高亮：主色半透明填充 + 描边（很小时保证可见的最小尺寸） */
    void drawSelection(QPainter &p, const QRectF &target)
    {
        const double x0 = (double(qint64(m_selChunkX) * 16 - qint64(m_minChunkX) * 16)) / m_bpp;
        const double z0 = (double(qint64(m_selChunkZ) * 16 - qint64(m_minChunkZ) * 16)) / m_bpp;
        const double sz = 16.0 / m_bpp;
        QRectF r(target.left() + x0 * m_scale,
                 target.top() + z0 * m_scale,
                 sz * m_scale, sz * m_scale);

        const QColor accent(ThemeManager::instance()->currentThemeColor());
        if (r.width() < 6.0)
        {
            const double grow = (6.0 - r.width()) * 0.5;
            r.adjust(-grow, -grow, grow, grow);
        }
        p.fillRect(r, QColor(accent.red(), accent.green(), accent.blue(), 46));
        QPen pen(accent, 2.0);
        p.setPen(pen);
        p.drawRect(r.adjusted(-1.5, -1.5, 1.5, 1.5));
    }

    void drawGrid(QPainter &p, const QRectF &target)
    {
        // 一个区块 = 16 方块 = 16 / bpp 图像像素
        const double chunkWidgetPx = m_scale * 16.0 / m_bpp;
        if (chunkWidgetPx < 7.0)
            return;

        const double imgLeft = (double(rect().left()) - target.left()) / m_scale;
        const double imgTop = (double(rect().top()) - target.top()) / m_scale;
        const double imgRight = (double(rect().right()) - target.left()) / m_scale;
        const double imgBottom = (double(rect().bottom()) - target.top()) / m_scale;

        const double chunkImgPx = 16.0 / m_bpp;
        const double regionImgPx = 512.0 / m_bpp;

        const int c0x = int(std::floor(imgLeft / chunkImgPx));
        const int c1x = int(std::ceil(imgRight / chunkImgPx));
        const int c0z = int(std::floor(imgTop / chunkImgPx));
        const int c1z = int(std::ceil(imgBottom / chunkImgPx));

        QPen chunkPen(kChunkGrid);
        chunkPen.setWidthF(1.0);
        p.setPen(chunkPen);
        for (int cx = c0x; cx <= c1x; ++cx)
        {
            const double x = target.left() + cx * chunkImgPx * m_scale;
            p.drawLine(QPointF(x, target.top()), QPointF(x, target.bottom()));
        }
        for (int cz = c0z; cz <= c1z; ++cz)
        {
            const double y = target.top() + cz * chunkImgPx * m_scale;
            p.drawLine(QPointF(target.left(), y), QPointF(target.right(), y));
        }

        if (m_scale * 512.0 / m_bpp < 18.0)
            return;
        QPen regionPen(kRegionGrid);
        regionPen.setWidthF(1.0);
        p.setPen(regionPen);
        const int r0x = int(std::floor(imgLeft / regionImgPx));
        const int r1x = int(std::ceil(imgRight / regionImgPx));
        const int r0z = int(std::floor(imgTop / regionImgPx));
        const int r1z = int(std::ceil(imgBottom / regionImgPx));
        for (int rx = r0x; rx <= r1x; ++rx)
        {
            const double x = target.left() + rx * regionImgPx * m_scale;
            p.drawLine(QPointF(x, target.top()), QPointF(x, target.bottom()));
        }
        for (int rz = r0z; rz <= r1z; ++rz)
        {
            const double y = target.top() + rz * regionImgPx * m_scale;
            p.drawLine(QPointF(target.left(), y), QPointF(target.right(), y));
        }
    }

    /** 画布是否绑定了有效图像 */
    bool valid() const { return m_image != nullptr && m_imageWidth > 0; }

    /** 底层概览：缩放缓存 + 视口裁剪，保证平移不重算整图缩放 */
    void drawOverview(QPainter &p, const QRectF &target)
    {
        if (m_scale < 1.0)
        {
            syncOverviewCache();
            if (!m_overviewPix.isNull())
            {
                p.setRenderHint(QPainter::SmoothPixmapTransform, false);
                p.drawPixmap(target, m_overviewPix,
                             QRectF(0, 0, m_overviewPix.width(),
                                    m_overviewPix.height()));
                return;
            }
        }

        const QRectF vis = QRectF((0.0 - m_offset.x()) / m_scale,
                                  (0.0 - m_offset.y()) / m_scale,
                                  double(width()) / m_scale,
                                  double(height()) / m_scale)
                               .intersected(
                                   QRectF(0, 0, m_imageWidth, m_imageHeight));
        if (vis.isEmpty())
            return;
        p.setRenderHint(QPainter::SmoothPixmapTransform, m_scale < 1.0);
        p.drawImage(QRectF(target.left() + vis.left() * m_scale,
                           target.top() + vis.top() * m_scale,
                           vis.width() * m_scale, vis.height() * m_scale),
                    *m_image, vis);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    }

    /** 上层细节：视口相关的 1:1 瓦片（不可见的由 Qt 自动裁掉） */
    void drawTiles(QPainter &p)
    {
        if (m_tiles.isEmpty())
            return;
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        for (auto it = m_tiles.constBegin(); it != m_tiles.constEnd(); ++it)
            p.drawImage(regionRect(it.key().x(), it.key().y()), it.value());
    }

    const QImage *m_image = nullptr;
    int m_imageWidth = 0;
    int m_imageHeight = 0;
    int m_minChunkX = 0;
    int m_minChunkZ = 0;
    int m_bpp = 1;
    double m_scale = 1.0;
    QPointF m_offset;
    bool m_grid = true;
    bool m_pendingFit = false;
    /** 初始视图横向显示的区块数（打开时不用整图自适应） */
    int m_initialChunks = 64;
    bool m_hasInitialCenter = false;
    QPoint m_initialCenter;
    /** 视口内的 1:1 细节瓦片：region 坐标 → 512×512 */
    QHash<QPoint, QImage> m_tiles;
    /** 概览缩放缓存（scale<1 时避免每帧重采样整图） */
    QPixmap m_overviewPix;
    qreal m_overviewPixScale = -1.0;
    /** 缩放缓存需要重建（渐进贴图 / 换画布 / 换图） */
    bool m_overviewDirty = false;
    /** 已排了"限速期满后再刷一帧"，避免重复排 */
    bool m_overviewRepaintQueued = false;
    /** 上次重建缩放缓存的时刻（限速用） */
    QElapsedTimer m_overviewRebuild;
    bool m_panning = false;
    bool m_moved = false;      ///< 按下后是否发生了足以算"拖拽"的移动
    QPoint m_pressPos;
    QPoint m_lastPos;
    bool m_hasSelection = false;
    qint64 m_selChunkX = 0;
    qint64 m_selChunkZ = 0;
    /** 结构标记（按种子算出、按视口刷新） */
    QVector<Marker> m_markers;
    /**
     * 标记合并结果缓存：buildMarkerGroups() 是 O(n²) 的两两比较，
     * 而定位脉冲的定时器会以 20FPS 重绘，不缓存等于每秒算 20 遍。
     */
    mutable QVector<MarkerGroup> m_markerGroupCache;
    mutable bool m_markerGroupValid = false;
    /** 缓存对应的视口状态（缩放 / 平移 / 尺寸 / 标记数 / 已完成数） */
    mutable double m_mgScale = 0.0;
    mutable QPointF m_mgOffset;
    mutable QSize m_mgSize;
    mutable int m_mgCount = -1;
    mutable int m_mgDoneCount = -1;
    /** 矿物点（已扫描 region 里命中当前勾选矿物的方块坐标） */
    QVector<OreMarker> m_oreMarkers;
    /** 用户手放的标记点（随存档持久化，页面负责数据） */
    QVector<UserMarkerItem> m_userMarkers;
    /** 预设图标渲染缓存（key = 图标下标 × 尺寸；彩底固定不随主题变） */
    QHash<QPair<int, int>, QPixmap> m_userIconCache;
    /** 玩家标记（游戏运行中显示；数据由页面按自动保存节奏喂入） */
    PlayerMarkerItem m_player;
    bool m_playerOn = false;
    // ── 导出框选模式状态 ──
    bool m_rectSelectOn = false;
    bool m_rectDrag = false;
    QPoint m_rectAnchor;    ///< 拖拽起点（方块坐标）
    QRect m_rectCurBlock;   ///< 当前框（方块坐标，normalized；空 = 未在拖）
    /** 已标记完成的结构（key = type_x_z），绘制时半透明 */
    QSet<QString> m_doneKeys;
    /** 群系叠加层（页面维护像素，这里只负责拉伸绘制） */
    const QImage *m_bioOverlay = nullptr;
    qint64 m_bioMinX = 0;
    qint64 m_bioMinZ = 0;
    int m_bioCell = 64;
    /** 高亮圈状态 */
    bool m_hlOn = false;
    qint64 m_hlX = 0;
    qint64 m_hlZ = 0;
    QElapsedTimer m_hlPhase;
    QTimer *m_hlTimer = nullptr;
};

// ═══════════════════════ 页面 ═══════════════════════

WorldMapPage::WorldMapPage(QWidget *parent)
    : QWidget(parent)
    , m_view(nullptr)
    , m_stack(nullptr)
    , m_saveNameLabel(nullptr)
    , m_emptyLabel(nullptr)
    , m_statusLabel(nullptr)
    , m_zoomLabel(nullptr)
    , m_progress(nullptr)
    , m_dimCombo(nullptr)
    , m_shadeCombo(nullptr)
    , m_gridBtn(nullptr)
    , m_zoomInBtn(nullptr)
    , m_zoomOutBtn(nullptr)
    , m_fitBtn(nullptr)
    , m_gotoBtn(nullptr)
    , m_exportBtn(nullptr)
    , m_gotoX(nullptr)
    , m_gotoZ(nullptr)
    , m_watcher(nullptr)
    , m_pollTimer(nullptr)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 10, 16, 14);
    root->setSpacing(10);

    // 应用「地图结构图标」设置（文字旁小图标 / 结构概览）
    StructureIcons::setStyle(
        SettingsManager::instance()->getMapStructureIconStyle()
                == MapStructureIconStyle::Overview
            ? StructureIcons::Style::Overview
            : StructureIcons::Style::Icon);

    // 快捷键需要页面树内有焦点才生效（keyPressEvent 为统一入口）
    setFocusPolicy(Qt::StrongFocus);

    // ── 顶部地图操作区：标题块 │ 渲染组 │ 视图组 │ 定位组 …… 输出动作 ──
    auto *bar = new QWidget(this);
    bar->setObjectName("worldMapToolbar");
    // 鼠标 / 快捷键总览，放在工具栏上一处即可被发现
    bar->setToolTip(
        tr("鼠标：左键拖拽平移 · 左键单击选中区块 · 双击放大 · 中键拖拽平移 · "
           "右键菜单 · 滚轮缩放（Shift+滚轮纵向平移）\n"
           "快捷键：+ / - 缩放 · 0 适应窗口 · 方向键 / WASD 平移（Shift 加速）· "
           "G 网格 · R 刷新 · E 导出 · 1/2/3 切维度 · C 取消选择\n"
           "立体模式（3D）：拖拽旋转 · 滚轮缩放 · 右键拖动平移 · Ctrl+滚轮调起伏"));
    auto *barLay = new QHBoxLayout(bar);
    barLay->setContentsMargins(14, 9, 14, 9);
    barLay->setSpacing(10);
    barLay->setAlignment(Qt::AlignVCenter);

    const QColor themeColor = ThemeManager::instance()->currentThemeColor();

    // 组内扁平按钮；右侧输出动作用带框样式以示区别
    auto makeBtn = [&](const QString &text, const QString &tip,
                       const QString &icon = QString(),
                       const char *objName = "worldMapGroupBtn") -> QPushButton * {
        auto *b = new QPushButton(text, bar);
        b->setObjectName(QString::fromLatin1(objName));
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedHeight(26);
        if (!tip.isEmpty())
            b->setToolTip(tip);
        if (!icon.isEmpty())
        {
            b->setIcon(IconHelper::loadColoredIcon(icon, themeColor, 15));
            b->setIconSize(QSize(15, 15));
        }
        return b;
    };

    // 竖分隔线（QSS 画 1px 实线，比文字 "|" 可见得多）
    auto makeSep = [&]() -> QFrame * {
        auto *f = new QFrame(bar);
        f->setObjectName("worldMapToolSep");
        f->setFrameShape(QFrame::NoFrame);
        f->setAttribute(Qt::WA_StyledBackground, true);
        f->setFixedWidth(1);
        f->setFixedHeight(28);
        return f;
    };

    // 功能分组容器：淡底圆角，把同类控件收在一起
    auto makeGroup = [&]() -> QWidget * {
        auto *g = new QWidget(bar);
        g->setObjectName("worldMapToolGroup");
        auto *lay = new QHBoxLayout(g);
        lay->setContentsMargins(5, 4, 5, 4);
        lay->setSpacing(4);
        lay->setAlignment(Qt::AlignVCenter);
        return g;
    };

    // —— 标题块：图标 + 存档名 / 副标题 ——
    auto *titleBlock = new QWidget(bar);
    titleBlock->setObjectName("worldMapTitleBlock");
    auto *titleLay = new QHBoxLayout(titleBlock);
    titleLay->setContentsMargins(0, 0, 0, 0);
    titleLay->setSpacing(10);

    m_titleIcon = new QLabel(titleBlock);
    m_titleIcon->setObjectName("worldMapTitleIcon");
    m_titleIcon->setAttribute(Qt::WA_StyledBackground, true);
    m_titleIcon->setFixedSize(34, 34);
    m_titleIcon->setAlignment(Qt::AlignCenter);
    m_titleIcon->setPixmap(IconHelper::loadColoredIcon(
                               QStringLiteral(":/Images/Icons/map.svg"), themeColor, 18)
                               .pixmap(QSize(18, 18)));

    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(0);
    titleCol->setContentsMargins(0, 0, 0, 0);

    m_saveNameLabel = new QLabel(tr("地图"), titleBlock);
    m_saveNameLabel->setObjectName("worldMapTitle");
    m_saveNameLabel->setMinimumWidth(40);

    m_subtitleLabel = new QLabel(tr("地表地图"), titleBlock);
    m_subtitleLabel->setObjectName("worldMapSubtitle");

    titleCol->addWidget(m_saveNameLabel);
    titleCol->addWidget(m_subtitleLabel);
    titleLay->addWidget(m_titleIcon);
    titleLay->addLayout(titleCol);
    barLay->addWidget(titleBlock);

    barLay->addWidget(makeSep());

    // —— 渲染组：维度 / 着色 ——
    auto *renderGroup = makeGroup();
    auto *rgLay = qobject_cast<QHBoxLayout *>(renderGroup->layout());

    m_dimCombo = new QComboBox(renderGroup);
    m_dimCombo->setObjectName("worldMapToolCombo");
    m_dimCombo->setFixedHeight(26);
    m_dimCombo->addItem(tr("主世界"), int(WorldMapRenderer::Dimension::Overworld));
    m_dimCombo->addItem(tr("下界"), int(WorldMapRenderer::Dimension::Nether));
    m_dimCombo->addItem(tr("末地"), int(WorldMapRenderer::Dimension::End));
    m_dimCombo->setToolTip(tr("维度：切换要查看的世界，切换后自动重新渲染（1 / 2 / 3）"));
    rgLay->addWidget(m_dimCombo);

    m_shadeCombo = new QComboBox(renderGroup);
    m_shadeCombo->setObjectName("worldMapToolCombo");
    m_shadeCombo->setFixedHeight(26);
    m_shadeCombo->addItem(tr("地表方块"), int(WorldMapRenderer::ShadeMode::BlockColor));
    m_shadeCombo->addItem(tr("高度"), int(WorldMapRenderer::ShadeMode::Height));
    m_shadeCombo->addItem(tr("地形"), int(WorldMapRenderer::ShadeMode::Terrain));
    m_shadeCombo->setToolTip(tr("着色：地表方块 = 按方块颜色；高度 = 按地表高低显示灰度；"
                                "地形 = 按海拔分层设色并加山体阴影"));
    rgLay->addWidget(m_shadeCombo);

    // 高度：可编辑下拉 —— 框内既是输入框，也能下拉选预设 Y
    m_heightCombo = new QComboBox(renderGroup);
    m_heightCombo->setObjectName("worldMapToolCombo");
    m_heightCombo->setFixedHeight(26);
    m_heightCombo->setFixedWidth(88);
    m_heightCombo->setEditable(true);
    m_heightCombo->setInsertPolicy(QComboBox::NoInsert);
    m_heightCombo->setPlaceholderText(tr("高度"));
    m_heightCombo->addItem(tr("全部"), -1);
    m_heightCombo->addItem(QStringLiteral("Y=64"), 64);
    m_heightCombo->addItem(QStringLiteral("Y=100"), 100);
    m_heightCombo->addItem(QStringLiteral("Y=128"), 128);
    m_heightCombo->setCurrentIndex(0);
    m_heightCombo->setToolTip(
        tr("高度：留空或选「全部」= 真实地表；填一个 Y 只显示该高度及以下的地表"
           "（例如填 64 可削掉树冠、屋顶，看清地面）"));
    rgLay->addWidget(m_heightCombo);
    // currentIndexChanged 覆盖"下拉选择"（含程序化切换）；输入文本走 editingFinished
    connect(m_heightCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &WorldMapPage::onHeightChanged);
    connect(m_heightCombo->lineEdit(), &QLineEdit::editingFinished,
            this, &WorldMapPage::onHeightChanged);

    barLay->addWidget(renderGroup);

    // —— 视图组：3D / 网格 / 缩放 / 适应窗口 ——
    auto *viewGroup = makeGroup();
    auto *vgLay = qobject_cast<QHBoxLayout *>(viewGroup->layout());

    // 立体模式开关：同一份地表数据换个看法（俯视图 ↔ 立体地形）。
    // 实验性功能：默认不显示，要在 设置 → 高级 → 实验性内容 里打开
    {
        QSettings settings;
        m_3dOn = settings.value(QStringLiteral("worldMap/mode3d"), false).toBool();
    }
    m_3dBtn = makeBtn(tr("3D"),
                      tr("立体模式（实验性）：把同一片地表按高度立起来看，"
                         "可拖拽旋转、滚轮缩放、右键平移（Ctrl+滚轮调起伏）；"
                         "可在 设置 → 高级 → 实验性内容 里开关"));
    m_3dBtn->setCheckable(true);
    if (!SettingsManager::instance()->isExperimentalMap3dEnabled())
    {
        m_3dOn = false; // 实验开关没开：不恢复上次的立体模式
        QSettings settings;
        settings.setValue(QStringLiteral("worldMap/mode3d"), false);
    }
    m_3dBtn->setChecked(m_3dOn);
    m_3dBtn->setVisible(SettingsManager::instance()->isExperimentalMap3dEnabled());
    vgLay->addWidget(m_3dBtn);
    // 跨模块信号：桌面端地图在动态库里，模块代码不能直接对主程序信号做
    // 函数指针 connect（地址对不上，Qt 会报 signal not found），统一走转发桥
    WorldMapSignalBridge::connectMap3dChanged(this, [this](bool enabled) {
        if (!m_3dBtn)
            return;
        m_3dBtn->setVisible(enabled);
        if (!enabled && m_3dOn)
            m_3dBtn->setChecked(false); // 走正常信号链退回俯视图
    });

    m_gridBtn = makeBtn(tr("网格"), tr("显示 / 隐藏区块与区域网格（G）"),
                        QStringLiteral(":/Images/Icons/grid.svg"));
    m_gridBtn->setCheckable(true);
    m_gridBtn->setChecked(true);
    vgLay->addWidget(m_gridBtn);

    m_zoomOutBtn = makeBtn(QStringLiteral("−"), tr("缩小（-）"));
    m_zoomOutBtn->setFixedWidth(28);
    vgLay->addWidget(m_zoomOutBtn);

    m_zoomLabel = new QLabel(QStringLiteral("100%"), viewGroup);
    m_zoomLabel->setObjectName("worldMapToolLabel");
    m_zoomLabel->setFixedSize(42, 26);
    m_zoomLabel->setAlignment(Qt::AlignCenter);
    vgLay->addWidget(m_zoomLabel);

    m_zoomInBtn = makeBtn(QStringLiteral("+"), tr("放大（+）"));
    m_zoomInBtn->setFixedWidth(28);
    vgLay->addWidget(m_zoomInBtn);

    m_fitBtn = makeBtn(tr("适应"), tr("缩放到刚好容纳整张地图（0）"));
    vgLay->addWidget(m_fitBtn);

    m_oneOneBtn = makeBtn(QStringLiteral("1:1"),
                          tr("缩放到 1 像素 = 1 方块（方块级细节从此可见）"));
    vgLay->addWidget(m_oneOneBtn);

    barLay->addWidget(viewGroup);

    barLay->addStretch(1);

    // —— 右侧输出动作：带框按钮，与组内扁平控件区分 ——
    m_exportBtn = makeBtn(tr("导出"), tr("导出地图：快速导出当前画面，或打开高级导出（E）"),
                          QStringLiteral(":/Images/Icons/export.svg"),
                          "worldMapActionBtn");
    barLay->addWidget(m_exportBtn);

    updateSubtitle();

    root->addWidget(bar);

    // ── 第二行：结构开关（按种子算位置，默认全选） ──
    auto *bar2 = new QWidget(this);
    bar2->setObjectName("worldMapToolbar");
    auto *bar2Lay = new QHBoxLayout(bar2);
    bar2Lay->setContentsMargins(14, 5, 14, 5);
    bar2Lay->setSpacing(6);

    auto *structLabel = new QLabel(tr("结构"), bar2);
    structLabel->setObjectName("worldMapToolLabel");
    bar2Lay->addWidget(structLabel);

    // 种子预测开关放第二行行首：第一行已接近窄屏极限，再加控件会把
    // 窗口最小宽度撑出探针断言的范围；第二行内容超出时本就走横向滚动
    {
        QSettings settings;
        m_seedPreviewOn =
            settings.value(QStringLiteral("worldMap/seedPreview"), true).toBool();
    }
    m_seedBtn = new QPushButton(tr("种子"), bar2);
    m_seedBtn->setObjectName("worldMapSeedBtn");
    m_seedBtn->setCheckable(true);
    m_seedBtn->setChecked(m_seedPreviewOn);
    m_seedBtn->setCursor(Qt::PointingHandCursor);
    m_seedBtn->setToolTip(tr("种子预测：未生成的区域按世界种子渲染近似地形"
                             "（仅供预览，实际地形以游戏为准）"));
    bar2Lay->addWidget(m_seedBtn);
    connect(m_seedBtn, &QPushButton::toggled,
            this, &WorldMapPage::onSeedToggled);

    // 按钮放进横向滚动容器：26+ 个按钮的行最小宽度不能把窗口撑大，
    // 窄屏时横向滚动（滚轮经 eventFilter 转横滚）
    m_structScroll = new QScrollArea(bar2);
    m_structScroll->setObjectName(QStringLiteral("worldMapStructScroll"));
    m_structScroll->setWidgetResizable(true);
    m_structScroll->setFrameShape(QFrame::NoFrame);
    m_structScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_structScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_structScroll->setFocusPolicy(Qt::NoFocus);
    // widgetResizable 下 QScrollArea 会把内容最小宽传给布局 —— Ignored 解除，
    // 窄屏才压得下去（内容靠横向滚动可达）
    m_structScroll->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *structInner = new QWidget(m_structScroll);
    auto *structLay = new QHBoxLayout(structInner);
    structLay->setContentsMargins(0, 0, 0, 0);
    structLay->setSpacing(6);
    m_structScroll->setWidget(structInner);
    m_structScroll->viewport()->installEventFilter(this);
    bar2Lay->addWidget(m_structScroll, 1);

    const auto &defs = StructureFinder::allStructures();
    m_structEnabled = QVector<bool>(defs.size(), true);
    // 群系默认全不选（叠加层默认关闭，需要时在弹窗里勾选 / 全选）
    m_biomeEnabled = QVector<bool>(BiomeCatalog::allBiomes().size(), false);
    // 矿物同样默认全不选：扫描要读 region 文件，得用户明确要才扫
    m_oreEnabled = QVector<bool>(OreFinder::allOres().size(), false);
    m_structBtns.reserve(defs.size());
    for (int i = 0; i < defs.size(); ++i)
    {
        const auto &d = defs[i];
        auto *b = new QPushButton(bar2);
        b->setObjectName("worldMapStructBtn");
        b->setCheckable(true);
        b->setChecked(true);
        b->setFixedSize(30, 30);
        b->setCursor(Qt::PointingHandCursor);
        if (d.type == StructureFinder::kUnsupportedType)
        {
            // 生成结构表内、但当前无位置算法的条目：展示但禁用
            b->setEnabled(false);
            b->setToolTip(QStringLiteral("%1（暂不支持定位）")
                              .arg(QString::fromUtf8(d.displayName)));
        }
        else
        {
            b->setToolTip(QString::fromUtf8(d.displayName));
        }
        b->setIcon(StructureIcons::pixmap(
            i, QLatin1String(d.key),
            QString(QChar::fromLatin1(d.displayName[0])),
            QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
            QLatin1String(d.envSprite), 18));
        b->setIconSize(QSize(18, 18));
        structLay->addWidget(b);
        m_structBtns.append(b);

        const int idx = i;
        connect(b, &QPushButton::toggled, this, [this, idx](bool on) {
            if (idx < m_structEnabled.size())
                m_structEnabled[idx] = on;
            // 弹窗打开时同步对应行的勾选（阻断信号避免回环触发重算）
            if (m_contentPopup && m_contentPopup->isVisible() && m_structList)
            {
                for (int r = 0; r < m_structList->count(); ++r)
                {
                    auto *item = m_structList->item(r);
                    if (item->data(Qt::UserRole).toInt() != idx)
                        continue;
                    auto *w = m_structList->itemWidget(item);
                    if (!w)
                        continue;
                    auto *btn = w->findChild<QPushButton *>(
                        QStringLiteral("worldMapPopupToggle"));
                    if (btn)
                    {
                        const QSignalBlocker blocker(btn);
                        btn->setChecked(on);
                    }
                    break;
                }
            }
            startStructRefresh();
        });
    }

    structLay->addStretch(1); // 宽屏时按钮靠左，滚动容器吸收富余宽度

    auto *selectAll = new QPushButton(tr("全选"), bar2);
    selectAll->setObjectName("worldMapGroupBtn");
    selectAll->setCursor(Qt::PointingHandCursor);
    selectAll->setToolTip(tr("显示全部结构标记"));
    connect(selectAll, &QPushButton::clicked, this, [this]() {
        setAllStructures(true);
    });
    bar2Lay->addWidget(selectAll);

    auto *clearAll = new QPushButton(tr("清空"), bar2);
    clearAll->setObjectName("worldMapGroupBtn");
    clearAll->setCursor(Qt::PointingHandCursor);
    clearAll->setToolTip(tr("隐藏全部结构标记"));
    connect(clearAll, &QPushButton::clicked, this, [this]() {
        setAllStructures(false);
    });
    bar2Lay->addWidget(clearAll);

    // —— 右侧「展开」：打开内容浏览弹窗（搜索 + 结构/群系列表 + 高亮跳转） ——
    m_expandBtn = new QPushButton(tr("展开"), bar2);
    m_expandBtn->setObjectName(QStringLiteral("worldMapExpandBtn"));
    m_expandBtn->setCheckable(true);
    m_expandBtn->setCursor(Qt::PointingHandCursor);
    m_expandBtn->setToolTip(tr("展开内容列表：按名称搜索结构与群系，"
                               "勾选决定是否在地图上显示，右侧按钮可高亮并跳转到最近的一处"));
    m_expandBtn->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/expand.svg"), themeColor, 14));
    m_expandBtn->setIconSize(QSize(14, 14));
    bar2Lay->addWidget(m_expandBtn);
    connect(m_expandBtn, &QPushButton::toggled,
            this, &WorldMapPage::onExpandToggled);

    root->addWidget(bar2);

    // ── 画布 ──
    m_stack = new QStackedWidget(this);
    m_stack->setObjectName("worldMapStack");

    auto *emptyPage = new QWidget(m_stack);
    emptyPage->setObjectName("worldMapEmptyPage");
    emptyPage->setAttribute(Qt::WA_StyledBackground, true);
    auto *emptyLay = new QVBoxLayout(emptyPage);
    emptyLay->addStretch(1);
    m_emptyLabel = new QLabel(emptyPage);
    m_emptyLabel->setObjectName("worldMapEmpty");
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->setText(tr("该存档还没有可渲染的地表地图"));
    emptyLay->addWidget(m_emptyLabel);
    emptyLay->addStretch(1);
    m_stack->addWidget(emptyPage);

    m_view = new WorldMapView(m_stack);
    m_view->setObjectName(QStringLiteral("worldMapView"));
    m_view->setInitialVisibleChunks(kInitialVisibleChunks);
    m_stack->addWidget(m_view);

    // 立体视图：与俯视画布同一个栈，顶部「3D」开关切换
    m_view3d = new WorldMap3DView(m_stack);
    m_view3d->setObjectName(QStringLiteral("worldMapView3d"));
    m_stack->addWidget(m_view3d);

    root->addWidget(m_stack, 1);

    // ── 底部状态区 ──
    auto *statusBar = new QWidget(this);
    statusBar->setObjectName("worldMapStatusBar");
    auto *statusLay = new QHBoxLayout(statusBar);
    statusLay->setContentsMargins(14, 6, 14, 6);
    statusLay->setSpacing(12);

    m_statusLabel = new QLabel(statusBar);
    m_statusLabel->setObjectName("worldMapStatus");
    m_statusLabel->setText(tr("尚未加载地图"));
    statusLay->addWidget(m_statusLabel, 1);

    // 底部「当前群系」：中文名来自当前实例 lang（后台加载），采样视口中心
    m_biomeLabel = new QLabel(statusBar);
    m_biomeLabel->setObjectName("worldMapBiome");
    m_biomeLabel->setText(tr("当前群系：—"));
    statusLay->addWidget(m_biomeLabel);

    m_progress = new QProgressBar(statusBar);
    m_progress->setObjectName("worldMapProgress");
    m_progress->setFixedWidth(220);
    m_progress->setFixedHeight(8);
    m_progress->setTextVisible(false);
    m_progress->hide();
    statusLay->addWidget(m_progress);

    root->addWidget(statusBar);

    // ── 接线 ──
    m_watcher = new QFutureWatcher<WorldMapRenderer::RenderResult>(this);
    connect(m_watcher, &QFutureWatcherBase::finished,
            this, &WorldMapPage::onRenderFinished);

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(80);
    connect(m_pollTimer, &QTimer::timeout, this, &WorldMapPage::onPollProgress);

    // 专用线程池：概览跑 1 个外层任务（内部再按区域并行）；
    // 细节瓦片最多同时 3 路，共用此池
    m_renderPool.setMaxThreadCount(kMaxConcurrentTiles);
    // 结构查询独立成池：算标记时不会被大世界渲染堵住
    m_structPool.setMaxThreadCount(1);
    // 矿物扫描单独成池：要整读 region 文件，别和结构查询抢那一个线程
    m_orePool.setMaxThreadCount(1);

    // 远程图标就位后刷新第二行按钮；页面析构前必须解绑（否则回调踩悬空指针）
    StructureIcons::setUpdatedHandler([this]() {
        refreshStructIcons();
        if (m_view)
            m_view->update();
    });

    // 1:1 细节瓦片：视口去抖调度；渲染结果由各自 watcher 回传（见 onTileFinished）
    m_tileTimer = new QTimer(this);
    m_tileTimer->setSingleShot(true);
    m_tileTimer->setInterval(150);
    connect(m_tileTimer, &QTimer::timeout, this, &WorldMapPage::scheduleTiles);

    // 视野补洞心跳：即使 continueTiling 链路断了（在途计数卡住、
    // 去抖被盖掉等），也会周期性按当前可见范围把缺的 region 补上，
    // 保证"中心铺开后，视野左右/上下空隙最终都会渲到"
    m_tileFillTimer = new QTimer(this);
    m_tileFillTimer->setInterval(400);
    connect(m_tileFillTimer, &QTimer::timeout, this, [this]() {
        if (m_busy || !m_view || !m_view->hasImage())
            return;
        if (m_view->blockScreenSize() < kDetailMinBlockPx)
            return;
        scheduleTiles();
    });

    // 玩家标记轮询：游戏运行中把 level.dat 里的玩家位置/朝向画上地图
    //（setCurrentSave 启动，reset 停止；门控见 updatePlayerMarker）
    m_playerTimer = new QTimer(this);
    m_playerTimer->setInterval(kPlayerPollMs);
    connect(m_playerTimer, &QTimer::timeout,
            this, &WorldMapPage::updatePlayerMarker);

    // 种子画布重定心去抖：视角离开当前窗口后停手片刻再以新中心重渲
    m_seedRecenterTimer = new QTimer(this);
    m_seedRecenterTimer->setSingleShot(true);
    m_seedRecenterTimer->setInterval(600);
    connect(m_seedRecenterTimer, &QTimer::timeout,
            this, &WorldMapPage::onSeedRecenterTimeout);

    // 矿物扫描去抖：拖图 / 连续缩放时不停，停手片刻才读盘
    m_oreTimer = new QTimer(this);
    m_oreTimer->setSingleShot(true);
    m_oreTimer->setInterval(320);
    connect(m_oreTimer, &QTimer::timeout, this, &WorldMapPage::scheduleOreScan);

    connect(m_dimCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &WorldMapPage::onDimensionChanged);
    connect(m_shadeCombo, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &WorldMapPage::onShadeChanged);
    connect(m_gridBtn, &QPushButton::toggled, this, &WorldMapPage::onGridToggled);
    connect(m_3dBtn, &QPushButton::toggled, this, &WorldMapPage::on3dToggled);
    connect(m_zoomInBtn, &QPushButton::clicked, this, &WorldMapPage::onZoomIn);
    connect(m_zoomOutBtn, &QPushButton::clicked, this, &WorldMapPage::onZoomOut);
    connect(m_fitBtn, &QPushButton::clicked, this, &WorldMapPage::onFitClicked);
    connect(m_oneOneBtn, &QPushButton::clicked, this, &WorldMapPage::onZoomToOneOne);
    connect(m_exportBtn, &QPushButton::clicked, this, [this]() {
        QMenu menu(this);
        QAction *quick = menu.addAction(tr("快速导出（当前画面 PNG）"));
        connect(quick, &QAction::triggered, this, &WorldMapPage::onExportClicked);
        QAction *adv = menu.addAction(tr("高级导出…"));
        connect(adv, &QAction::triggered, this,
                &WorldMapPage::onAdvancedExportClicked);
        QAction *rect = menu.addAction(tr("框选导出区域…"));
        connect(rect, &QAction::triggered, this,
                &WorldMapPage::onExportRectSelectClicked);
        menu.exec(m_exportBtn->mapToGlobal(
            QPoint(0, m_exportBtn->height() + 2)));
    });

    m_view->onZoomChanged = [this](double) {
        updateZoomLabel();
        // 缩放跨过矿物扫描门槛时要提示 / 补扫，去抖一下免得连滚时反复调度
        if (m_oreTimer && m_view && m_view->hasImage())
            m_oreTimer->start();
    };
    m_view->onCursorMoved = [this](qint64 bx, qint64 bz) {
        updateStatusLabel(tr("指针 X %1  Z %2").arg(bx).arg(bz));
    };
    m_view->onSelectionChanged = [this](bool has, qint64 cx, qint64 cz) {
        m_selectionText = has ? tr("已选中区块 (%1, %2)").arg(cx).arg(cz)
                              : QString();
        updateStatusLabel();
    };
    m_view->onContextMenu = [this](const QPoint &globalPos, qint64 bx, qint64 bz) {
        showMapContextMenu(globalPos, bx, bz);
    };
    m_view->onStructureClicked =
        [this](const QPoint &globalPos, int type, qint64 x, qint64 z) {
            showStructurePopup(globalPos, type, x, z);
        };
    m_view->onOreClicked =
        [this](const QPoint &globalPos, int ore, qint64 x, int y, qint64 z) {
            showOrePopup(globalPos, ore, x, y, z);
        };
    m_view->onUserMarkerClicked = [this](const QPoint &globalPos, int idx) {
        showUserMarkerPopup(globalPos, idx);
    };
    // 视口一变就去抖调度细节瓦片（概览渲染期间由 m_busy 挡住，完成后统一补）
    m_view->onViewportChanged = [this]() {
        if (!m_tileTimer)
            return;
        if (!m_busy)
            m_tileTimer->start();   // 细节瓦片：等概览渲染完再排
        maybeScheduleSeedRecenter(); // 种子画布：视角离开窗口 → 去抖重定心
        startStructRefresh();       // 结构标记与渲染进度无关，立即重算（内部去重）
        scheduleBiomeRefresh();     // 底部「当前群系」跟随视角中心
        if (m_oreTimer)             // 矿物点：视口移动后按可见区域接着扫
            m_oreTimer->start();
    };
    // 导出框选：框完带出高级导出弹窗，取消则恢复状态栏
    m_view->onRectSelected = [this](const QRect &rect) {
        onExportRectSelected(rect);
    };
    m_view->onRectSelectCancelled = [this]() {
        cancelExportRectSelect();
    };

    connect(m_view3d, &WorldMap3DView::viewChanged, this, [this]() {
        if (m_3dOn)
            updateStatusLabel();
    });

    setBusy(false);
    updateZoomLabel();
    // 上次是立体模式：进来就按立体模式摆好按钮状态（还没有画布时等数据到位再切页）
    if (m_3dOn)
        on3dToggled(true);
}

WorldMapPage::~WorldMapPage()
{
    // 先解绑全局图标回调：否则 Wiki 图标下载完成后会回调到已销毁的页面
    StructureIcons::setUpdatedHandler(nullptr);
    // 内容弹窗 / 标记编辑弹窗创建过的话挂过应用级事件过滤（点弹窗外关闭），
    // 析构前摘掉（没挂过也安全，属空操作）
    QApplication::instance()->removeEventFilter(this);
    // 再撤信号与取消标志，最后由 m_renderPool 析构等在途任务收尾
    if (m_pollTimer)
        m_pollTimer->stop();
    if (m_job)
        m_job->cancel = true;
    if (m_sink)
        m_sink->cancel = true;
    if (m_exportJob)
        m_exportJob->cancel = true;
}

void WorldMapPage::setCurrentSave(const QString &saveFolderPath, const QString &saveName)
{
    const bool changed = (m_savePath != saveFolderPath);
    m_savePath = saveFolderPath;
    m_saveName = saveName;

    QFontMetrics fm(m_saveNameLabel->font());
    m_saveNameLabel->setText(fm.elidedText(saveName, Qt::ElideRight, 200));
    updateSubtitle();

    // 读出生点：初始视图中心 + 渐进渲染的优先区域（从这里往四周长）
    const auto saveInfo = LevelDatEditor::readSave(saveFolderPath);
    m_hasSpawn = saveInfo.has_value() && saveInfo->hasSpawn;
    m_spawnX = m_hasSpawn ? saveInfo->spawnX : 0;
    m_spawnZ = m_hasSpawn ? saveInfo->spawnZ : 0;
    m_view->setInitialCenter(m_spawnX, m_spawnZ, m_hasSpawn);

    // 种子与版本 → 结构位置预测 + 未加载地形的种子预测（cubiomes）
    m_hasSeed = saveInfo.has_value() && saveInfo->hasSeed;
    m_seed = m_hasSeed ? quint64(saveInfo->seed) : 0;
    const QString verName =
        saveInfo.has_value() ? saveInfo->versionName : QString();
    m_mcVersion = StructureFinder::versionToInt(verName);
    {
        // 解析次版本号：1.20.5 → 20；26.x → 26
        const QStringList parts = verName.split(QLatin1Char('.'));
        if (parts.size() >= 2)
        {
            bool okMajor = false, okMinor = false;
            const int major = parts[0].toInt(&okMajor);
            const int minor = parts[1].toInt(&okMinor);
            if (okMajor && okMinor)
                m_mcMinor = major > 1 ? major : minor;
        }
    }
    if (m_seedBtn)
    {
        // 读不出种子或版本的存档没法预测，开关禁用并强制关闭
        const bool usable = m_hasSeed && m_mcVersion != 0;
        m_seedBtn->setEnabled(usable);
        const QSignalBlocker blocker(m_seedBtn);
        m_seedBtn->setChecked(usable && m_seedPreviewOn);
    }
    loadStructDone(); // 上次存档的完成标记（弹窗半透明显示用）
    loadUserMarkers(); // 上次存档的手放标记点（右键「添加标记点」保存的）
    // 换存档：上一个存档的玩家数据作废，重新按 level.dat 判定是否在玩
    m_playerDataValid = false;
    m_playerLevelDatMsec = -1;
    if (m_playerTimer)
    {
        m_playerTimer->start();
        updatePlayerMarker(); // 立即判一次，不等第一轮 tick
    }
    // 换存档：丢掉上一个存档的群系采样 / 叠加层 / 高亮圈 / 矿物扫描
    clearOreState();
    m_biomeGrid = BiomeCatalog::SampleGrid();
    m_biomeOverlay = QImage();
    if (m_view)
    {
        m_view->setBiomeOverlay(nullptr, 0, 0, 64);
        m_view->setHighlight(0, 0, false);
    }
    startStructRefresh();
    // 画布中心（出生点 / 恢复点）确定后即可报一次当前群系
    scheduleBiomeRefresh();

    if (changed)
    {
        if (m_job)
            m_job->cancel = true;
        m_cache.clear();
        m_cacheOrder.clear();
        m_priorLiveValid = false;
        m_priorLiveImage = QImage();
        m_view->clearImage();
        clearSelection();       // 换存档时丢掉上一个存档的选中区块
        m_cursorText.clear();
        m_selectionText.clear();
        m_statSuffix.clear();
        m_stack->setCurrentIndex(0);
        m_emptyLabel->setText(tr("正在解析 %1 的地表数据…").arg(saveName));
        m_statusLabel->setText(tr("准备渲染…"));
    }
    startRender();
    // 进入页面即接快捷键（要求焦点落在本页子树内）
    setFocus(Qt::OtherFocusReason);
}

void WorldMapPage::reset()
{
    if (m_job)
        m_job->cancel = true;
    if (m_exportJob)
        m_exportJob->cancel = true; // 在途导出的结果收回来后直接丢弃
    abortExportRectSelect();        // 退出存档：框选中的范围一并作废
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    m_savePath.clear();
    m_saveName.clear();
    m_cache.clear();
    m_cacheOrder.clear();
    m_statSuffix.clear();
    clearSelection();
    m_cursorText.clear();
    m_selectionText.clear();
    clearOreState();
    clearTileState(true);
    m_userMarkers.clear(); // 退出存档：清掉手放标记点（换存档时由 loadUserMarkers 重载）
    if (m_view)
        m_view->setUserMarkers({});
    // 退出存档：玩家标记轮询停掉，画布上的玩家标记一并收掉
    if (m_playerTimer)
        m_playerTimer->stop();
    clearPlayerMarker();
    m_playerDataValid = false;
    m_playerLevelDatMsec = -1;
    closeMarkerEditPopup();
    m_renderKey = -1;
    m_liveHeight = QImage();
    if (m_view3d)
        m_view3d->clearSurface();
    if (m_view)
    {
        m_view->clearImage();
        m_view->setInitialCenter(0, 0, false);
    }
    if (m_stack)
        m_stack->setCurrentIndex(0);
    if (m_emptyLabel)
        m_emptyLabel->setText(tr("该存档还没有可渲染的地表地图"));
    if (m_saveNameLabel)
        m_saveNameLabel->setText(tr("未选择存档"));
    if (m_subtitleLabel)
        m_subtitleLabel->setText(tr("地表地图"));
    if (m_statusLabel)
        m_statusLabel->setText(tr("尚未加载地图"));
    setBusy(false);
}

// ═══════════════════════ 玩家标记 ═══════════════════════

/**
 * 玩家标记轮询：「玩家在游戏」= 有 Java 游戏进程在跑，且这个存档的
 * level.dat 还在被游戏写（单机自动保存约 45 秒一次）。两个条件都满足
 * 才把 Data.Player 的位置/朝向画上地图；玩家所在维度还要与当前地图
 * 维度一致。level.dat 没变就复用上次解析结果，不重复解压。
 */
void WorldMapPage::updatePlayerMarker()
{
    if (m_savePath.isEmpty() || !m_view)
        return;

    // GameLauncher 只认识自己拉起的游戏，GameDetector 兜底外部启动的 javaw
    //（非 Windows 平台恒为 false）
    bool gameRunning = GameLauncher::instance()->isGameRunning();
    if (!gameRunning)
        gameRunning = GameDetector::isJavaGameRunning();

    QFileInfo levelDatInfo(m_savePath + QStringLiteral("/level.dat"));
    if (!levelDatInfo.exists())
        levelDatInfo.setFile(m_savePath + QStringLiteral("/level.dat_old"));
    if (!gameRunning || !levelDatInfo.exists()
        || QDateTime::currentMSecsSinceEpoch()
                   - levelDatInfo.lastModified().toMSecsSinceEpoch()
               > kPlayerFreshMs)
    {
        clearPlayerMarker();
        return;
    }

    const qint64 msec = levelDatInfo.lastModified().toMSecsSinceEpoch();
    if (msec != m_playerLevelDatMsec)
    {
        m_playerLevelDatMsec = msec;
        if (const auto state = LevelDatEditor::readPlayerState(m_savePath))
        {
            m_playerDataValid = true;
            m_playerX = state->x;
            m_playerY = state->y;
            m_playerZ = state->z;
            m_playerYaw = state->yaw;
            m_playerDim = state->dimension;
        }
        // 解析失败保留上一份数据：可能撞上游戏重写 level.dat 的瞬间，
        // 下轮再试；新鲜度阈值保证这份数据最旧也不会超过 90 秒
        else if (!m_playerDataValid)
        {
            clearPlayerMarker();
            return;
        }
    }

    // 玩家所在维度与当前地图维度一致才画（下界里的人不会出现在主世界图上）
    // NBT 维度是 -1 下界 / 0 主世界 / 1 末地，下拉框的 userData 是 0/1/2
    const int playerMapDim = m_playerDim < 0 ? 1 : (m_playerDim > 0 ? 2 : 0);
    const int mapDim = m_dimCombo ? m_dimCombo->currentData().toInt() : 0;
    if (!m_playerDataValid || playerMapDim != mapDim)
    {
        clearPlayerMarker();
        return;
    }

    m_view->setPlayerMarker(qint64(std::floor(m_playerX)),
                            qint64(std::floor(m_playerZ)),
                            m_playerYaw, true);
}

/** 收掉画布上的玩家标记（只动显示，不清解析缓存：切维度回来自动恢复） */
void WorldMapPage::clearPlayerMarker()
{
    if (m_view)
        m_view->setPlayerMarker(0, 0, 0.0, false);
}

// ── 玩家标记：探针断言用 ──

bool WorldMapPage::hasPlayerMarker() const
{
    return m_view && m_view->hasPlayerMarker();
}

QPoint WorldMapPage::playerMarkerBlockPos() const
{
    return m_view ? m_view->playerMarkerBlockPos() : QPoint();
}

double WorldMapPage::playerMarkerYaw() const
{
    return m_view ? m_view->playerMarkerYaw() : 0.0;
}

QPoint WorldMapPage::playerMarkerScreenPos() const
{
    return m_view ? m_view->playerMarkerScreenPos() : QPoint();
}

void WorldMapPage::debugShowPlayerMarker(double x, double z, double yaw, bool on)
{
    if (m_view)
        m_view->setPlayerMarker(qint64(std::floor(x)), qint64(std::floor(z)),
                                yaw, on);
}

void WorldMapPage::refresh()
{
    if (m_savePath.isEmpty())
        return;
    m_cache.remove(renderCacheKey());
    m_cacheOrder.removeAll(renderCacheKey());
    startRender();
}

WorldMapRenderer::SeedPreview WorldMapPage::buildSeedPreview() const
{
    WorldMapRenderer::SeedPreview sp;
    sp.enabled = m_seedPreviewOn && m_hasSeed && m_mcVersion != 0
        && m_seedBtn && m_seedBtn->isChecked();
    sp.seed = m_seed;
    sp.mc = m_mcVersion;
    sp.padRegions = 3;
    sp.radiusRegions = m_seedCanvasRadius;
    // 中心 = 当前视角中心的 region（还没画布时退回出生点）——
    // 画布跟着人走，视角中心向四周约 radius×512 格都有预测地形
    sp.hasCenter = true;
    if (m_view && m_view->hasImage())
    {
        const QPoint c = m_view->centerRegion();
        sp.centerRegionX = c.x();
        sp.centerRegionZ = c.y();
    }
    else
    {
        sp.centerRegionX = int(std::floor(double(m_spawnX) / 512.0));
        sp.centerRegionZ = int(std::floor(double(m_spawnZ) / 512.0));
    }
    return sp;
}

void WorldMapPage::maybeScheduleSeedRecenter()
{
    if (!m_seedRecenterTimer || m_busy || !m_view || !m_view->hasImage()
        || !m_seedCanvasCenterSet)
        return;
    if (!(m_seedPreviewOn && m_hasSeed && m_mcVersion != 0
          && m_seedBtn && m_seedBtn->isChecked()))
        return;
    // 视角中心离开画布窗口（留 2 栈余量，避免贴边就重渲）→ 去抖后重定心
    const QPoint c = m_view->centerRegion();
    const int dist = std::max(std::abs(c.x() - m_seedCanvasCenter.x()),
                              std::abs(c.y() - m_seedCanvasCenter.y()));
    if (dist > m_seedCanvasRadius - 2)
        m_seedRecenterTimer->start();
}

void WorldMapPage::onSeedRecenterTimeout()
{
    if (!m_view || !m_view->hasImage() || m_busy)
        return;
    // 去抖期间视角可能又回窗口内了，再确认一次
    if (m_seedCanvasCenterSet)
    {
        const QPoint c = m_view->centerRegion();
        const int dist = std::max(std::abs(c.x() - m_seedCanvasCenter.x()),
                                  std::abs(c.y() - m_seedCanvasCenter.y()));
        if (dist <= m_seedCanvasRadius - 2)
            return;
    }
    // 记住当前视角中心，画布重建（几何变化会重置初始视图）后恢复
    const QPoint centerBlock = m_view->centerBlock();
    m_pendingRestoreBlock = centerBlock;
    m_pendingRestoreBlockSet = true;
    // 留下当前 live 画布：重定心时重叠 region 直接搬过去，不闪白、不重算
    if (!m_liveImage.isNull())
    {
        m_priorLiveImage = m_liveImage; // 隐式共享，不拷贝像素
    m_priorLiveHeight = m_liveHeight;
        m_priorMinChunkX = m_liveMinChunkX;
        m_priorMinChunkZ = m_liveMinChunkZ;
        m_priorBpp = m_liveBpp;
        m_priorLiveValid = true;
    }
    startRender(); // 新画布以视角中心为圆心；完成后 applyResult 恢复视口
}

int WorldMapPage::renderCacheKey() const
{
    // key 里编入高度限制与种子预测开关：不同 Y / 不同开关是不同的渲染结果；
    // 种子开启时还要编入画布中心（同一设置在不同视角中心是不同画布）
    const int dim = m_dimCombo ? m_dimCombo->currentIndex() : 0;
    const int shade = m_shadeCombo ? m_shadeCombo->currentIndex() : 0;
    const WorldMapRenderer::SeedPreview sp = buildSeedPreview();
    int key = ((dim * 3 + shade) * 2 + (sp.enabled ? 1 : 0)) * 1000000
        + (m_maxSurfaceY + 500000);
    if (sp.enabled)
        key = key * 31 + qHash(QPoint(sp.centerRegionX, sp.centerRegionZ));
    return key;
}

void WorldMapPage::startRender()
{
    if (m_savePath.isEmpty())
    {
        m_stack->setCurrentIndex(0);
        m_emptyLabel->setText(tr("该存档还没有可渲染的地表地图"));
        return;
    }

    abortExportRectSelect(); // 画布要重渲了：进行中的导出框选先作废

    const WorldMapRenderer::SeedPreview seedPrev = buildSeedPreview();
    const int key = renderCacheKey();
    m_renderKey = key;
    // 记下这张画布的种子中心，视角离开窗口时据此触发重定心
    m_seedCanvasCenterSet = seedPrev.enabled;
    if (seedPrev.enabled)
        m_seedCanvasCenter = QPoint(seedPrev.centerRegionX, seedPrev.centerRegionZ);

    // 取消上一次渲染（job + sink 双通道），旧任务迟到的结果会被序号检查丢弃
    if (m_job)
        m_job->cancel = true;
    if (m_sink)
        m_sink->cancel = true;
    m_sink.reset();
    m_tileArrivalOrder.clear();
    m_layoutApplied = false;
    // 旧概览还在跑时，细节瓦片调度停住；已发出的在途瓦片一并作废，
    // 免得它们占着并发位，新画布就绪后左右两侧补不上。
    // 种子重定心且 bpp 未变：1:1 瓦片按 region 键仍有效，只作废在途、不拆画布
    if (m_priorLiveValid && m_priorBpp > 0 && m_priorBpp == m_liveBpp
        && !m_priorLiveImage.isNull())
    {
        ++m_tileSeq;
        for (QFutureWatcher<TileResult> *w : m_tileWatchers)
        {
            if (!w)
                continue;
            w->disconnect(this);
            w->deleteLater();
        }
        m_tileWatchers.clear();
        m_tileInFlightKeys.clear();
        m_tileInFlight = 0;
        m_tilesPending.clear();
    }
    else
    {
        clearTileState(true);
    }

    WorldMapRenderer::RenderResult cached;
    if (takeCached(key, &cached))
    {
        m_priorLiveValid = false;
        m_priorLiveImage = QImage();
        applyResult(cached);
        return;
    }

    auto job = std::make_shared<RenderJob>();
    m_job = job;
    auto sink = std::make_shared<WorldMapRenderer::ProgressiveSink>();
    m_sink = sink;
    // 概览的渐进渲染从「人正在看的地方」起步：有画布就用视野中心所在 region
    // （和种子画布同一套中心口径），首次打开存档还没有画布时才退回出生点。
    // 这样重渲（切维度 / 切着色 / 手动刷新）时画面从视野中心一圈圈长出来，
    // 而不是从一个可能早已拖远的出生点铺过来。
    QPoint priorityRegion;
    bool hasPriority = false;
    if (m_view && m_view->hasImage())
    {
        priorityRegion = m_view->centerRegion();
        hasPriority = true;
    }
    else if (m_hasSpawn)
    {
        priorityRegion = QPoint(int(std::floor(double(m_spawnX) / 512.0)),
                                int(std::floor(double(m_spawnZ) / 512.0)));
        hasPriority = true;
    }
    if (hasPriority)
    {
        sink->hasPriorityRegion = true;
        sink->priorityRegion = priorityRegion;
    }
    m_renderPriorityRegion = hasPriority
        ? priorityRegion
        : QPoint(std::numeric_limits<int>::min(), std::numeric_limits<int>::min());
    const int seq = ++m_renderSeq;

    const QString path = m_savePath;
    const auto dim = static_cast<WorldMapRenderer::Dimension>(m_dimCombo->currentIndex());
    const auto mode = static_cast<WorldMapRenderer::ShadeMode>(m_shadeCombo->currentIndex());

    setBusy(true);
    m_progress->setRange(0, 0);
    m_stack->setCurrentIndex(m_view->hasImage() ? 1 : 0);
    if (m_3dOn && m_view3d && m_view3d->hasSurface())
        applyStackMode(); // 立体模式：渲染期间也留在立体视图上看
    if (!m_view->hasImage())
        m_emptyLabel->setText(tr("正在解析地表数据…"));
    m_statusLabel->setText(tr("正在渲染…"));

    const int maxSurfaceY = m_maxSurfaceY;

    // 种子重定心：把上一张 live 画布交给渲染器，重叠 region 原样搬过去。
    // 这里只拷一份给 worker，prior 本体留给 applyLiveLayout 贴到新画布并判断
    // 是否保留 1:1 瓦片（applyLiveFromPrior 消费）。
    WorldMapRenderer::PriorCanvas prior;
    if (m_priorLiveValid && !m_priorLiveImage.isNull())
    {
        prior.image = m_priorLiveImage;
        prior.heightImage = m_priorLiveHeight;
        prior.minChunkX = m_priorMinChunkX;
        prior.minChunkZ = m_priorMinChunkZ;
        prior.blockPerPixel = m_priorBpp;
    }

    // 区域之间并行解码；每完成一个就通过 sink 推给 UI 贴图，实现边渲染边显示
    auto future = QtConcurrent::run(&m_renderPool,
        [path, dim, mode, job, sink, seq, maxSurfaceY, seedPrev, prior]() {
            WorldMapRenderer::RenderResult result = WorldMapRenderer::render(
                path, dim, mode,
                [job]() { return job->cancel.load(); },
                [job](int done, int total) {
                    job->done.store(done);
                    job->total.store(total);
                },
                sink, 0, maxSurfaceY, seedPrev, prior);
            result.key = seq;
            return result;
        });
    m_watcher->setFuture(future);
    m_pollTimer->start();
}

void WorldMapPage::onRenderFinished()
{
    if (!m_watcher || !m_watcher->isFinished())
        return;

    const WorldMapRenderer::RenderResult result = m_watcher->result();
    // 过期任务（已被后来的渲染顶掉）：不动任何 UI 状态
    if (result.key != m_renderSeq)
        return;

    m_pollTimer->stop();
    // 矿物扫描常与概览渲染并行：渲染收工时若矿物任务还在飞，轮询表要留着接力
    if (m_oreJob)
        m_pollTimer->start();
    if (m_job)
        m_job->cancel = true;
    if (m_sink)
        m_sink->cancel = true;
    setBusy(false);

    applyResult(result);
}

void WorldMapPage::onPollProgress()
{
    // 后台任务结果先收（与渲染进度无关）
    drainStructResult();
    drainLocateResult();
    drainBiomeResult();
    drainOreScan();
    drainOreVerify();
    drainExportJob();
    if (m_biomeNameJob && m_biomeNameJob->done.load(std::memory_order_acquire))
    {
        const auto job = m_biomeNameJob;
        m_biomeNameJob.reset();
        m_biomeNames = job->names;
        // 物品中文名一并注入战利品展示
        StructureLoot::setInstanceItemNames(job->names.itemsZh,
                                            job->names.itemsEn);
    }

    if (!m_busy || !m_sink)
    {
        // 矿物在途时不能停表：扫描链靠 drainOreScan → scheduleOreScan 逐块接力，
        // 停表会断链，可见区域就无法按「先中心后四周」连续扫出来
        if (!m_structJob && !m_locateJob && !m_biomeJob && !m_biomeNameJob
            && !m_oreJob && !m_oreVerifyJob && !m_exportJob && m_pollTimer)
            m_pollTimer->stop(); // 渲染与后台任务都收完了：停表
        return;
    }

    // 先建画布、再贴新到的图块，最后刷新进度 —— 用户看到地图逐区域长出来
    applyLiveLayout();
    drainPendingTiles();

    const int total = m_sink->total.load();
    if (total > 0)
    {
        if (m_progress->maximum() != total)
            m_progress->setRange(0, total);
        m_progress->setValue(m_sink->done.load());
    }
    else if (m_job && m_job->total.load() > 0)
    {
        const int jobTotal = m_job->total.load();
        if (m_progress->maximum() != jobTotal)
            m_progress->setRange(0, jobTotal);
        m_progress->setValue(m_job->done.load());
    }
}

/** 结构查询（后台线程算，结果由 onPollProgress 轮询收回 UI，无悬空风险） */
void WorldMapPage::startStructRefresh()
{
    if (!m_view)
        return;
    if (m_3dOn)
        return; // 立体模式里不看结构标记：切回俯视图时会重新算
    if (!m_hasSeed || m_mcVersion == 0)
    {
        m_view->setMarkers({});
        return;
    }
    if (m_structJob)
    {
        m_structDirty = true; // 正在算：这轮完成后按最新状态再来一轮
        return;
    }

    const QRect rr = m_view->visibleRegionRange();
    if (rr.isNull() || rr.width() <= 0 || rr.height() <= 0)
        return;

    // 覆盖范围 = 可见 region 外扩一圈，再按上限封顶（缩到全图时网格数不会爆炸）
    qint64 minX = qint64(rr.left()) * 512 - 512;
    qint64 maxX = (qint64(rr.right()) + 1) * 512;
    qint64 minZ = qint64(rr.top()) * 512 - 512;
    qint64 maxZ = (qint64(rr.bottom()) + 1) * 512;
    const qint64 cx = (minX + maxX) / 2;
    const qint64 cz = (minZ + maxZ) / 2;
    constexpr qint64 kMaxSpan = 16384;
    if (maxX - minX > kMaxSpan)
    {
        minX = cx - kMaxSpan / 2;
        maxX = cx + kMaxSpan / 2;
    }
    if (maxZ - minZ > kMaxSpan)
    {
        minZ = cz - kMaxSpan / 2;
        maxZ = cz + kMaxSpan / 2;
    }

    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const int cdim = (dim == WorldMapRenderer::Dimension::Nether) ? -1
                   : (dim == WorldMapRenderer::Dimension::End)    ? 1
                                                                  : 0;

    auto job = std::make_shared<StructJob>();
    m_structJob = job;
    const quint64 seed = m_seed;
    const int mc = m_mcVersion;
    const QVector<bool> enabled = m_structEnabled;
    // 群系叠加：有任一勾选才采样（默认不选；全清空时跳过省算力）
    const bool anyBiome = std::any_of(m_biomeEnabled.cbegin(), m_biomeEnabled.cend(),
                                      [](bool b) { return b; });

    // 独立线程池：结构计算与地图渲染各跑各的，谁也不堵谁
    QtConcurrent::run(&m_structPool, [seed, mc, cdim, minX, minZ, maxX, maxZ,
                                      enabled, anyBiome, job]() {
        const auto hits = StructureFinder::find(seed, mc, cdim,
                                                minX, minZ, maxX, maxZ, enabled);
        job->coords.reserve(hits.size());
        job->types.reserve(hits.size());
        for (const auto &h : hits)
        {
            job->coords.append(qMakePair(h.x, h.z));
            job->types.append(h.structIdx);
        }
        if (anyBiome)
        {
            job->biomeGrid = BiomeCatalog::sampleGrid(seed, mc, cdim,
                                                      minX, minZ, maxX, maxZ);
        }
        job->done.store(true, std::memory_order_release);
    });

    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
}

void WorldMapPage::drainStructResult()
{
    if (!m_structJob)
        return;
    if (!m_structJob->done.load(std::memory_order_acquire))
        return;

    const auto job = m_structJob;
    m_structJob.reset();
    applyStructHits(job->coords, job->types);

    // 群系采样网格随结构查询一起回来：保存并按当前勾选重建叠加层
    m_biomeGrid = job->biomeGrid;
    rebuildBiomeOverlay();

    if (m_structDirty)
    {
        m_structDirty = false;
        startStructRefresh(); // 拿最新状态（开关 / 视口）再算一轮
    }
}

void WorldMapPage::applyStructHits(const QVector<QPair<int, int>> &coords,
                                   const QVector<int> &types)
{
    if (!m_view)
        return;
    QVector<WorldMapView::Marker> markers;
    markers.reserve(coords.size());
    for (int i = 0; i < coords.size() && i < types.size(); ++i)
    {
        WorldMapView::Marker m;
        m.x = coords[i].first;
        m.z = coords[i].second;
        m.type = types[i];
        markers.append(m);
    }
    m_view->setMarkers(markers);
}

void WorldMapPage::refreshStructIcons()
{
    const auto &defs = StructureFinder::allStructures();
    for (int i = 0; i < m_structBtns.size() && i < defs.size(); ++i)
    {
        const auto &d = defs[i];
        m_structBtns[i]->setIcon(StructureIcons::pixmap(
            i, QLatin1String(d.key),
            QString(QChar::fromLatin1(d.displayName[0])),
            QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
            QLatin1String(d.envSprite), 18));
    }
    // 弹窗打开时，两列列表的图标也跟着远程下载完成刷新
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists();
}

/** 渲染线程发布布局后，在 UI 线程建画布并切到地图视图 */
void WorldMapPage::applyLiveLayout()
{
    if (m_layoutApplied || !m_sink)
        return;
    if (!m_sink->layoutReady.load(std::memory_order_acquire))
        return;

    const int w = m_sink->imageWidth;
    const int h = m_sink->imageHeight;
    const int minX = m_sink->minChunkX;
    const int minZ = m_sink->minChunkZ;
    const int bpp = m_sink->blockPerPixel;
    if (w <= 0 || h <= 0)
        return;

    const QString key = QStringLiteral("%1x%2:%3:%4:%5")
                            .arg(w).arg(h).arg(minX).arg(minZ).arg(bpp);
    const bool sameCanvas = (m_liveKey == key && !m_liveImage.isNull());
    // 种子重定心：prior bpp 与新画布一致 → 搬重叠像素，并保留 1:1 瓦片
    const bool seedReuse = m_priorLiveValid && m_priorBpp == bpp
        && !m_priorLiveImage.isNull();
    if (!sameCanvas)
    {
        m_liveImage = QImage(w, h, QImage::Format_ARGB32);
        m_liveImage.fill(qRgba(0, 0, 0, 0));
        // 立体视图用的高度图：与颜色图同尺寸同原点，"无地表"填 kNoHeightEncoded
        m_liveHeight = QImage(w, h, QImage::Format_Grayscale16);
        if (!m_liveHeight.isNull())
            m_liveHeight.fill(WorldMapRenderer::kNoHeightEncoded);
        // 种子重定心：先把上一张画布的重叠 region 搬进来，不闪白
        primeLiveFromPrior();
        m_liveKey = key;
    }
    m_liveMinChunkX = minX;
    m_liveMinChunkZ = minZ;
    m_liveBpp = bpp;

    // 先切画布再绑定，布局 pass 才会把真实几何交给视图
    m_stack->setCurrentIndex(1);
    // 同布局的重新渲染（如切换着色方式）保留旧画面，新区域逐块覆盖
    m_view->setImageRef(&m_liveImage, minX, minZ, bpp, !sameCanvas);
    // 立体视图跟着换数据：换画布就重新取景，同画布只刷新高度
    sync3dSurface(!sameCanvas);
    applyStackMode(); // 立体模式下把栈页切回 3D
    if (m_pendingRestoreBlockSet)
    {
        // 种子画布重定心：渐进建画布时几何变化会重置视口，立即恢复视角中心，
        // 避免渲染过程中视口先跳回出生点再跳回来
        m_view->centerOnBlock(m_pendingRestoreBlock.x(),
                              m_pendingRestoreBlock.y());
    }
    m_layoutApplied = true;
    // 画布换了/着色变了：上一批 1:1 瓦片全部作废；
    // 种子重定心且 bpp 未变时瓦片键仍有效，保留以免放大后又从零加载
    if (!sameCanvas && !seedReuse)
        clearTileState(true);
}

/** 把渲染线程推来的区域图块贴到画布（写入只发生在 UI 线程） */
void WorldMapPage::drainPendingTiles()
{
    if (!m_sink || !m_layoutApplied)
        return;

    QList<QPair<QPoint, QImage>> batch;
    QList<QPair<QPoint, QImage>> heightBatch;
    {
        QMutexLocker locker(&m_sink->tileMutex);
        if (m_sink->pendingTiles.isEmpty() && m_sink->pendingHeightTiles.isEmpty())
            return;
        batch.swap(m_sink->pendingTiles);
        heightBatch.swap(m_sink->pendingHeightTiles);
    }

    QPainter painter(&m_liveImage);
    const int tilePx = m_liveBpp > 0 ? 512 / m_liveBpp : 512;
    const QPoint orgRegion(m_liveMinChunkX / 32, m_liveMinChunkZ / 32);
    for (const auto &item : batch)
    {
        // 记录图块到达顺序：探针据此验证「从视野中心开始渲染」
        if (tilePx > 0)
            m_tileArrivalOrder.append(orgRegion
                                      + QPoint(item.first.x() / tilePx,
                                               item.first.y() / tilePx));
        painter.drawImage(item.first, item.second);
    }
    painter.end();

    // 高度图块与颜色图块逐项对齐（渲染线程一次贴一对，顺序不会错开）
    for (int i = 0; i < heightBatch.size(); ++i)
    {
        if (heightBatch[i].second.isNull() || m_liveHeight.isNull())
            continue;
        WorldMapRenderer::blitHeightTile(m_liveHeight, heightBatch[i].first,
                                         heightBatch[i].second);
    }

    m_view->refreshImage();
    if (m_3dOn && m_view3d && m_view3d->hasSurface())
        m_view3d->setSurface(&m_liveImage,
                             m_liveHeight.isNull() ? nullptr : &m_liveHeight,
                             m_liveMinChunkX, m_liveMinChunkZ, m_liveBpp, true);
}

void WorldMapPage::primeLiveFromPrior()
{
    if (!m_priorLiveValid || m_priorLiveImage.isNull() || m_liveImage.isNull())
        return;
    if (m_priorBpp <= 0 || m_priorBpp != m_liveBpp)
    {
        m_priorLiveValid = false;
        m_priorLiveImage = QImage();
        m_priorLiveHeight = QImage();
        return;
    }
    const int tilePx = 512 / m_liveBpp;
    const int priorMinRx = m_priorMinChunkX / 32;
    const int priorMinRz = m_priorMinChunkZ / 32;
    const int liveMinRx = m_liveMinChunkX / 32;
    const int liveMinRz = m_liveMinChunkZ / 32;
    const int priorW = m_priorLiveImage.width();
    const int priorH = m_priorLiveImage.height();
    const bool carryHeight = !m_priorLiveHeight.isNull()
        && m_priorLiveHeight.size() == m_priorLiveImage.size()
        && !m_liveHeight.isNull();
    QPainter p(&m_liveImage);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    for (int rz = liveMinRz; rz * tilePx < m_liveImage.height(); ++rz)
    {
        for (int rx = liveMinRx; rx * tilePx < m_liveImage.width(); ++rx)
        {
            const int srcX = (rx - priorMinRx) * tilePx;
            const int srcY = (rz - priorMinRz) * tilePx;
            if (srcX < 0 || srcY < 0
                || srcX + tilePx > priorW || srcY + tilePx > priorH)
                continue;
            const QPoint dest((rx - liveMinRx) * tilePx,
                              (rz - liveMinRz) * tilePx);
            p.drawImage(dest, m_priorLiveImage,
                        QRect(srcX, srcY, tilePx, tilePx));
            // 高度图跟着一起搬：否则重定心后这片区域在立体视图里就是空洞
            if (carryHeight)
                WorldMapRenderer::blitHeightTile(
                    m_liveHeight, dest,
                    m_priorLiveHeight.copy(srcX, srcY, tilePx, tilePx));
        }
    }
    p.end();
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    m_priorLiveHeight = QImage();
}

void WorldMapPage::applyResult(const WorldMapRenderer::RenderResult &result)
{
    if (m_renderKey >= 0 && result.error.isEmpty() && !result.image.isNull()
        && result.renderedRegions > 0)
        putCache(m_renderKey, result);

    if (result.renderedRegions == 0)
    {
        m_stack->setCurrentIndex(0);
        const QString message = result.error.isEmpty()
            ? (result.failedRegions > 0
                   ? tr("区域文件读取失败，请确认游戏已退出、存档未损坏。")
                   : tr("该维度还没有生成的区块。"))
            : result.error;
        m_emptyLabel->setText(message);
        m_statusLabel->setText(tr("没有可显示的地图"));
        m_statSuffix.clear();
        m_liveKey.clear();
        clearTileState(true);
        return;
    }

    // 权威结果覆盖画布：与缓存共享同一块像素数据（QImage 隐式共享，不拷贝）
    const QString prevLiveKey = m_liveKey;
    m_liveImage = result.image;
    // 高度图与颜色图同尺寸同原点；渲染器没给（旧缓存）就按"无高度"处理
    m_liveHeight = result.heightImage;
    if (!m_liveHeight.isNull()
        && (m_liveHeight.size() != m_liveImage.size()
            || m_liveHeight.format() != QImage::Format_Grayscale16))
        m_liveHeight = QImage();
    m_liveKey = QStringLiteral("%1x%2:%3:%4:%5")
                    .arg(result.image.width()).arg(result.image.height())
                    .arg(result.minChunkX).arg(result.minChunkZ)
                    .arg(result.blockPerPixel);
    m_liveMinChunkX = result.minChunkX;
    m_liveMinChunkZ = result.minChunkZ;
    m_liveBpp = result.blockPerPixel;
    m_layoutApplied = true;

    const bool wasVisible = m_view && m_view->isVisible();
    m_stack->setCurrentIndex(1);
    m_view->setImageRef(&m_liveImage, result.minChunkX, result.minChunkZ,
                        result.blockPerPixel, false);
    // 立体视图同一份数据：画布几何没变就保持当前视角（换着色 / 刷新不跳视角）
    sync3dSurface(prevLiveKey.isEmpty() || prevLiveKey != m_liveKey);
    applyStackMode(); // 立体模式下把栈页切回 3D
    if (m_pendingRestoreBlockSet)
    {
        // 种子画布重定心：几何变化会把视口重置到出生点，恢复成重渲前的视角中心
        m_view->centerOnBlock(m_pendingRestoreBlock.x(),
                              m_pendingRestoreBlock.y());
        m_pendingRestoreBlockSet = false;
    }
    else if (!wasVisible)
    {
        m_view->scheduleInitialView(); // 首次显示：等布局给出真实几何后设初始视图
    }

    m_statSuffix = tr("区域 %1 · 已渲染 %2 · 每像素 %3 格")
                       .arg(result.regionCount)
                       .arg(result.renderedRegions)
                       .arg(result.blockPerPixel);
    if (result.seedRegions > 0)
        m_statSuffix += tr(" · 种子预测 %1").arg(result.seedRegions);
    if (result.reusedRegions > 0)
        m_statSuffix += tr(" · 复用 %1").arg(result.reusedRegions);
    if (result.failedRegions > 0)
        m_statSuffix += tr(" · 失败 %1").arg(result.failedRegions);
    if (result.elapsedMs > 0)
        m_statSuffix += QStringLiteral(" · %1 ms").arg(result.elapsedMs);
    updateStatusLabel();
    updateZoomLabel();

    // 概览就绪：作废上一批 1:1 瓦片，再按当前视口补细节（先大致、后精细）
    clearTileState(true);
    if (m_tileTimer)
        m_tileTimer->start();
    if (m_tileFillTimer && !m_busy)
        m_tileFillTimer->start();
    startStructRefresh(); // 视口最终确定后重算结构标记
}

// ── 视口 1:1 细节瓦片调度 ──

namespace {
/** 细节瓦片缓存上限：512×512×4B = 1MB/块，96 块 ≈ 96MB */
constexpr int kMaxTiles = 96;
/** 单轮最多排队的 region 数（渲染完成后再补，避免一次排满） */
constexpr int kMaxTilePending = 24;
/** 视口巨大时展开 region 的上限，防止遍历卡 UI */
constexpr int kMaxRegionScan = 4096;

/**
 * 从高度选择框的文本里解析自定义 Y：能取到数字就用它，
 * 取不到（"全部"/空）返回 -1 = 不限制，显示真实地表。
 */
int parseSurfaceY(const QString &text)
{
    static const QRegularExpression re(QStringLiteral("(-?\\d+)"));
    const QRegularExpressionMatch m = re.match(text.trimmed());
    if (!m.hasMatch())
        return -1;
    return std::clamp(m.captured(1).toInt(), -64000, 32000);
}
} // namespace

void WorldMapPage::clearTileState(bool clearViewTiles)
{
    ++m_tileSeq; // 在途结果回来后按批次号丢弃

    // 主动作废在途 watcher：断开回调并清空计数。
    // 若只靠"结束后自己减回去"，旧任务在途时会占满并发位，
    // 新一批（含视野左右两侧）一直发不出去 —— 表现为"中心铺完后边缘不再渲染"
    for (QFutureWatcher<TileResult> *w : m_tileWatchers)
    {
        if (!w)
            continue;
        w->disconnect(this);
        w->deleteLater();
    }
    m_tileWatchers.clear();
    m_tileInFlightKeys.clear();
    m_tileInFlight = 0;

    m_tilesPending.clear();
    m_tilesEmpty.clear();
    m_tileOrder.clear();
    m_detailText.clear();
    if (clearViewTiles && m_view)
        m_view->clearTiles();
    updateStatusLabel();
}

void WorldMapPage::rememberTile(const QPoint &key)
{
    m_tileOrder.removeAll(key);
    m_tileOrder.append(key);
    while (m_tileOrder.size() > kMaxTiles)
    {
        const QPoint oldest = m_tileOrder.takeFirst();
        if (m_view)
            m_view->removeTile(oldest);
    }
    m_detailText = tr("细节 %1").arg(m_view ? m_view->tileCount() : 0);
    updateStatusLabel();
}

void WorldMapPage::scheduleTiles()
{
    if (m_3dOn)
        return; // 立体模式不补 1:1 细节瓦片（那是俯视图的清晰度补偿）
    if (!m_view || !m_view->hasImage() || m_savePath.isEmpty() || m_busy)
        return;
    if (m_view->blockScreenSize() < kDetailMinBlockPx)
        return; // 方块在屏幕上太小：概览足够，放大到能看清方块再补细节

    QRect range = m_view->visibleRegionRange();
    if (range.isNull() || range.width() <= 0 || range.height() <= 0)
        return;
    // 裁剪到画布覆盖的 region：画布外的瓦片画出来也没底图，白白浪费渲染
    range &= m_view->imageRegionRange();
    if (range.isNull() || range.width() <= 0 || range.height() <= 0)
        return;
    const QPoint center = m_view->centerRegion();

    // 队列里只留可见的：视口外的既白渲、又会把"中心向外"的队位占掉
    QList<QPoint> stale;
    for (const QPoint &key : m_tilesPending)
        if (!range.contains(key))
            stale.append(key);
    for (const QPoint &key : stale)
        m_tilesPending.remove(key);

    QList<QPoint> candidates;
    int scanned = 0;
    for (int rz = range.top(); rz <= range.bottom() && scanned < kMaxRegionScan; ++rz)
    {
        for (int rx = range.left(); rx <= range.right() && scanned < kMaxRegionScan;
             ++rx, ++scanned)
        {
            const QPoint key(rx, rz);
            if (m_view->hasTile(key) || m_tilesPending.contains(key)
                || m_tilesEmpty.contains(key)
                || m_tileInFlightKeys.contains(key))
                continue;
            candidates.append(key);
        }
    }
    if (candidates.isEmpty())
        return;

    // 由中心向外：切比雪夫距离（方环一圈圈），同环内再按曼哈顿距离靠近中心
    std::sort(candidates.begin(), candidates.end(),
              [&center](const QPoint &a, const QPoint &b) {
                  const int da = std::max(std::abs(a.x() - center.x()),
                                          std::abs(a.y() - center.y()));
                  const int db = std::max(std::abs(b.x() - center.x()),
                                          std::abs(b.y() - center.y()));
                  if (da != db)
                      return da < db;
                  const int sa = std::abs(a.x() - center.x())
                               + std::abs(a.y() - center.y());
                  const int sb = std::abs(b.x() - center.x())
                               + std::abs(b.y() - center.y());
                  if (sa != sb)
                      return sa < sb;
                  return a.x() != b.x() ? a.x() < b.x() : a.y() < b.y();
              });

    // 队列总量受限：里面始终是"离中心最近的一批"，渲完再续下一批
    for (const QPoint &key : candidates)
    {
        if (m_tilesPending.size() >= kMaxTilePending)
            break;
        m_tilesPending.insert(key);
    }
    pumpTileQueue();
}

void WorldMapPage::pumpTileQueue()
{
    if (!m_view || m_tilesPending.isEmpty())
        return;

    while (m_tileInFlight < kMaxConcurrentTiles && !m_tilesPending.isEmpty())
    {
        const QPoint center = m_view->centerRegion();
        const auto chessOf = [&center](const QPoint &p) {
            return std::max(std::abs(p.x() - center.x()),
                            std::abs(p.y() - center.y()));
        };

        // 加载顺序仍是"由中心向外"：更近的环还在飞时，不放更远的进来并行，
        // 否则邻居可能先渲完，顺序断言/观感都乱
        int minInFlight = std::numeric_limits<int>::max();
        for (const QPoint &k : m_tileInFlightKeys)
            minInFlight = std::min(minInFlight, chessOf(k));
        int minPending = std::numeric_limits<int>::max();
        for (const QPoint &k : m_tilesPending)
            minPending = std::min(minPending, chessOf(k));
        if (minPending > minInFlight)
            break;

        // 只取当前最内圈（切比雪夫距离最小）的 region，同环可并行
        QPoint best;
        bool found = false;
        int bestManh = std::numeric_limits<int>::max();
        for (const QPoint &key : m_tilesPending)
        {
            if (chessOf(key) != minPending)
                continue;
            const int manh = std::abs(key.x() - center.x())
                           + std::abs(key.y() - center.y());
            if (manh < bestManh)
            {
                bestManh = manh;
                best = key;
                found = true;
            }
        }
        if (!found)
            return;

        m_tilesPending.remove(best);

        const QString path = m_savePath;
        const auto dim = static_cast<WorldMapRenderer::Dimension>(
            m_dimCombo ? m_dimCombo->currentIndex() : 0);
        const auto mode = static_cast<WorldMapRenderer::ShadeMode>(
            m_shadeCombo ? m_shadeCombo->currentIndex() : 0);
        const int seq = m_tileSeq;
        const QPoint key = best;
        const int maxSurfaceY = m_maxSurfaceY;
        const WorldMapRenderer::SeedPreview seedPrev = buildSeedPreview();

        // 与概览共用专用线程池：概览跑着时这里会排队，不会抢 UI 的 CPU；
        // 概览结束后最多 kMaxConcurrentTiles 路并行补细节
        auto *watcher = new QFutureWatcher<TileResult>(this);
        m_tileWatchers.append(watcher);
        m_tileInFlightKeys.append(key);
        ++m_tileInFlight;
        connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher]() {
            onTileFinished(watcher);
        });
        watcher->setFuture(QtConcurrent::run(&m_renderPool,
            [path, dim, mode, key, seq, maxSurfaceY, seedPrev]() {
                TileResult r;
                r.key = key;
                r.seq = seq;
                r.image = WorldMapRenderer::renderRegionTile(
                    path, dim, key.x(), key.y(), mode, maxSurfaceY, seedPrev);
                return r;
            }));
    }
}

void WorldMapPage::onTileFinished(QFutureWatcher<TileResult> *watcher)
{
    if (!watcher || !watcher->isFinished())
        return;

    const int idx = m_tileWatchers.indexOf(watcher);
    if (idx < 0)
    {
        // clearTileState 已作废的在途任务：不要再动 m_tileInFlight（可能已是新一批）
        watcher->deleteLater();
        return;
    }
    m_tileWatchers.removeAt(idx);
    if (idx < m_tileInFlightKeys.size())
        m_tileInFlightKeys.removeAt(idx);
    if (m_tileInFlight > 0)
        --m_tileInFlight;

    const TileResult r = watcher->result();
    watcher->deleteLater();

    if (r.seq != m_tileSeq)
    {
        // 换存档 / 换维度之前排队的：丢弃，新批次会重新调度
        continueTiling();
        return;
    }

    if (!r.image.isNull())
    {
        if (m_view)
            m_view->setTile(r.key.x(), r.key.y(), r.image);
        rememberTile(r.key);
    }
    else
    {
        m_tilesEmpty.insert(r.key); // 空文件 / 未生成，别再反复渲它
    }

    continueTiling();
}

/**
 * 队列还有就接着渲；空了就按当前视口补下一批 —— 于是加载表现为
 * 从视口中心一圈圈向四周扩散，直到可见区域被细节瓦片填满。
 */
void WorldMapPage::continueTiling()
{
    if (!m_tilesPending.isEmpty())
        pumpTileQueue();
    else
        scheduleTiles();
}

QList<QPoint> WorldMapPage::loadedTileOrder() const
{
    return m_tileOrder; // LRU 序即加载序（最早加载的在队首）
}

void WorldMapPage::setBusy(bool busy)
{    m_busy = busy;
    if (m_progress)
        m_progress->setVisible(busy);
    if (m_exportBtn)
        m_exportBtn->setEnabled(!busy);
    if (m_gotoBtn)
        m_gotoBtn->setEnabled(!busy);
    // 概览结束后立刻开始"视野补洞"；渲染中停掉，避免和 m_busy 门闩打架
    if (m_tileFillTimer)
    {
        if (busy || !m_view || !m_view->hasImage())
            m_tileFillTimer->stop();
        else
            m_tileFillTimer->start();
    }
}

void WorldMapPage::updateZoomLabel()
{
    if (!m_zoomLabel)
        return;
    if (m_3dOn)
    {
        // 立体模式下缩放比例没有"百分之几"的含义，换个提示
        m_zoomLabel->setText(QStringLiteral("3D"));
        m_zoomLabel->setToolTip(tr("立体模式：拖拽旋转、滚轮缩放、右键平移"));
        return;
    }
    if (!m_view)
        return;
    m_zoomLabel->setToolTip(tr("当前缩放：1 像素对应多少个方块"));
    //按"每方块的屏幕像素"报数：100% 就是 1 像素 = 1 方块
    m_zoomLabel->setText(
        QStringLiteral("%1%").arg(qRound(m_view->blockScreenSize() * 100.0)));
}

// ═══════════════════════ 立体（3D）模式 ═══════════════════════

void WorldMapPage::sync3dSurface(bool keepView)
{
    if (!m_view3d)
        return;
    if (!m_view || !m_view->hasImage() || m_liveImage.isNull())
    {
        m_view3d->clearSurface();
        return;
    }
    m_view3d->setSurface(&m_liveImage,
                         m_liveHeight.isNull() ? nullptr : &m_liveHeight,
                         m_liveMinChunkX, m_liveMinChunkZ, m_liveBpp, keepView);
}

void WorldMapPage::applyStackMode()
{
    if (!m_stack)
        return;
    if (m_3dOn && m_view3d && m_view3d->hasSurface())
        m_stack->setCurrentWidget(m_view3d);
    else if (m_view && m_view->hasImage())
        m_stack->setCurrentIndex(1); // 2D 画布
    else
        m_stack->setCurrentIndex(0); // 空态
}

void WorldMapPage::on3dToggled(bool on)
{
    m_3dOn = on;
    QSettings settings;
    settings.setValue(QStringLiteral("worldMap/mode3d"), on);

    if (on)
    {
        abortExportRectSelect(); // 立体视图里框不了范围：先退出框选
        // 进入立体模式：先按当前画布建一次网格，并把视角中心对齐到俯视图中心，
        // 这样两种看法看的是同一个地方，切换不会"跳地图"
        sync3dSurface(true);
        if (m_view3d && m_view3d->hasSurface() && m_view && m_view->hasImage())
        {
            const QPoint center = m_view->centerBlock();
            m_view3d->centerOnBlock(center.x(), center.y());
        }
        if (m_oreTimer)
            m_oreTimer->stop();
        if (m_tileFillTimer)
            m_tileFillTimer->stop();
    }
    else
    {
        // 回俯视图：把视野中心沿用到 2D，细节瓦片接着补
        if (m_view3d && m_view && m_view->hasImage())
        {
            const QPointF c = m_view3d->targetBlock();
            m_view->centerOnBlock(qint64(c.x()), qint64(c.y()));
        }
        if (m_tileFillTimer && !m_busy)
            m_tileFillTimer->start();
        if (m_tileTimer)
            m_tileTimer->start();
        if (m_oreTimer)
            m_oreTimer->start();
        startStructRefresh(); // 立体模式期间没算的结构标记，回来补上
    }

    // 网格 / 1:1 这些只对俯视图有意义
    if (m_gridBtn)
        m_gridBtn->setEnabled(!on);
    if (m_oneOneBtn)
        m_oneOneBtn->setEnabled(!on);
    applyStackMode();
    updateZoomLabel();
    updateStatusLabel();
    updateSubtitle();
    if (m_view3d)
        m_view3d->setFocus();
}

bool WorldMapPage::toggle3dMode()
{
    if (!SettingsManager::instance()->isExperimentalMap3dEnabled())
        return m_3dOn; // 实验开关没开：入口按钮都隐藏了，程序化切换也不放行
    const bool next = !m_3dOn;
    if (m_3dBtn)
        m_3dBtn->setChecked(next); // 走正常信号链
    else
        on3dToggled(next);
    return m_3dOn;
}

bool WorldMapPage::has3dSurface() const
{
    return m_view3d && m_view3d->hasSurface();
}

bool WorldMapPage::has3dHeightData() const
{
    return m_view3d && m_view3d->hasHeightData();
}

QImage WorldMapPage::view3dFrame() const
{
    return m_view3d ? m_view3d->lastFrame() : QImage();
}

int WorldMapPage::view3dQuadCount() const
{
    return m_view3d ? m_view3d->lastQuadCount() : 0;
}

void WorldMapPage::panMap(const QPoint &delta)
{
    if (m_3dOn && m_view3d)
        m_view3d->panByScreen(delta);
    else if (m_view)
        m_view->panBy(delta);
}

void WorldMapPage::updateStatusLabel(const QString &cursor)
{
    if (!m_statusLabel)
        return;
    if (!cursor.isEmpty())
        m_cursorText = cursor;

    // 立体模式：状态栏换成视角信息（指针坐标 / 区块选中这些是俯视图的概念）
    if (m_3dOn && m_view3d && m_view3d->hasSurface())
    {
        const QPointF center = m_view3d->targetBlock();
        QString text = tr("立体视图 · 中心 X %1 Z %2 · 视角 %3°/%4°")
                           .arg(qint64(center.x()))
                           .arg(qint64(center.y()))
                           .arg(qRound(m_view3d->yawDegrees()))
                           .arg(qRound(m_view3d->pitchDegrees()));
        if (!m_statSuffix.isEmpty())
            text += tr("   ·   ") + m_statSuffix;
        m_statusLabel->setText(text);
        return;
    }

    QStringList parts;
    if (!m_cursorText.isEmpty())
        parts << m_cursorText;
    if (!m_selectionText.isEmpty())
        parts << m_selectionText;
    if (!m_detailText.isEmpty())
        parts << m_detailText;
    if (!m_statSuffix.isEmpty())
        parts << m_statSuffix;

    m_statusLabel->setText(parts.isEmpty() ? tr("已就绪")
                                           : parts.join(QStringLiteral("   ·   ")));
}

void WorldMapPage::clearSelection()
{
    if (m_view)
        m_view->clearSelection(); // 选中态文本由 onSelectionChanged 回调清掉
}

// ═══════════════════ 结构信息弹窗与完成标记 ═══════════════════

void WorldMapPage::loadStructDone()
{
    QSettings s;
    const QString sk = QStringLiteral("worldMap/structDone/")
                     + QString::number(qHash(m_savePath));
    m_structDone.clear();
    const QStringList list = s.value(sk).toStringList();
    for (const QString &v : list)
        m_structDone.insert(v);
    if (m_view)
        m_view->setDoneStructures(m_structDone);
}

void WorldMapPage::persistStructDone() const
{
    QSettings s;
    const QString sk = QStringLiteral("worldMap/structDone/")
                     + QString::number(qHash(m_savePath));
    const QStringList list(m_structDone.begin(), m_structDone.end());
    s.setValue(sk, list);
}

bool WorldMapPage::isStructureDone(int type, qint64 x, qint64 z) const
{
    return m_structDone.contains(WorldMapView::doneKey(type, x, z));
}

// ═══════════════════ 用户标记点（右键添加） ═══════════════════

/** 用户标记的 QSettings key：按存档路径分桶（与完成标记同一套路） */
QString userMarkerSettingsKey(const QString &savePath)
{
    return QStringLiteral("worldMap/userMarkers/")
         + QString::number(qHash(savePath));
}

void WorldMapPage::loadUserMarkers()
{
    m_userMarkers.clear();
    if (!m_savePath.isEmpty())
    {
        QSettings s;
        const QJsonDocument doc = QJsonDocument::fromJson(
            s.value(userMarkerSettingsKey(m_savePath)).toByteArray());
        const QJsonArray arr = doc.array();
        for (const QJsonValue &v : arr)
        {
            const QJsonObject o = v.toObject();
            UserMarker m;
            m.x = qint64(o.value(QLatin1String("x")).toDouble());
            m.z = qint64(o.value(QLatin1String("z")).toDouble());
            m.icon = o.value(QLatin1String("icon")).toInt(0);
            m.name = o.value(QLatin1String("name")).toString();
            m_userMarkers.append(m);
        }
    }
    syncUserMarkersToView();
}

void WorldMapPage::persistUserMarkers() const
{
    if (m_savePath.isEmpty())
        return;
    QJsonArray arr;
    for (const auto &m : m_userMarkers)
    {
        arr.append(QJsonObject{
            { QLatin1String("x"), double(m.x) },
            { QLatin1String("z"), double(m.z) },
            { QLatin1String("icon"), m.icon },
            { QLatin1String("name"), m.name },
        });
    }
    QSettings s;
    s.setValue(userMarkerSettingsKey(m_savePath),
               QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

void WorldMapPage::syncUserMarkersToView()
{
    if (!m_view)
        return;
    QVector<WorldMapView::UserMarkerItem> items;
    items.reserve(m_userMarkers.size());
    for (const auto &m : m_userMarkers)
        items.append({ m.x, m.z, m.icon, m.name });
    m_view->setUserMarkers(items);
}

int WorldMapPage::userMarkerCount() const
{
    return m_userMarkers.size();
}

QPoint WorldMapPage::userMarkerBlockPos(int idx) const
{
    return idx >= 0 && idx < m_userMarkers.size()
        ? QPoint(int(m_userMarkers[idx].x), int(m_userMarkers[idx].z))
        : QPoint();
}

QPoint WorldMapPage::userMarkerScreenPos(int idx) const
{
    return m_view ? m_view->userMarkerScreenPos(idx) : QPoint();
}

bool WorldMapPage::addUserMarker(qint64 x, qint64 z, const QString &name, int icon)
{
    UserMarker m;
    m.x = x;
    m.z = z;
    m.icon = icon;
    m.name = name.isEmpty() ? tr("标记点") : name;
    m_userMarkers.append(m);
    persistUserMarkers();
    syncUserMarkersToView();
    return true;
}

bool WorldMapPage::removeUserMarker(int idx)
{
    if (idx < 0 || idx >= m_userMarkers.size())
        return false;
    deleteUserMarker(idx);
    return true;
}

bool WorldMapPage::openMarkerEditor(int idx)
{
    // idx ≥ 0 编辑已有标记；idx < 0 新增（坐标用视口中心，探针也能点开）
    qint64 defX = m_mkDefX, defZ = m_mkDefZ;
    if (idx >= 0)
    {
        if (idx >= m_userMarkers.size())
            return false;
        defX = m_userMarkers[idx].x;
        defZ = m_userMarkers[idx].z;
    }
    else if (m_view && m_view->hasImage())
    {
        const QPoint c = m_view->centerBlock();
        defX = c.x();
        defZ = c.y();
    }
    openMarkerEditDialog(idx, defX, defZ);
    return m_markerEditPopup != nullptr;
}

void WorldMapPage::closeMarkerEditor()
{
    closeMarkerEditPopup();
}

bool WorldMapPage::saveMarkerEditor()
{
    if (!m_markerEditPopup)
        return false;
    saveMarkerEdit();
    // close() 已让弹窗不可见；DeleteOnClose 的 deleteLater 要等事件循环才销毁
    return m_markerEditPopup.isNull() || !m_markerEditPopup->isVisible();
}

void WorldMapPage::deleteUserMarker(int idx)
{
    if (idx < 0 || idx >= m_userMarkers.size())
        return;
    const QString name = m_userMarkers[idx].name;
    m_userMarkers.removeAt(idx);
    persistUserMarkers();
    syncUserMarkersToView();
    NotificationManager::showSuccess(
        this, name.isEmpty() ? tr("已删除标记点")
                             : tr("已删除标记点「%1」").arg(name));
}

void WorldMapPage::openMarkerEditDialog(int idx, qint64 defX, qint64 defZ)
{
    if (!m_view)
        return;
    closeMarkerEditPopup(); // 同时只留一个

    const bool editing = idx >= 0 && idx < m_userMarkers.size();
    const auto &defs = userMarkerIconDefs();
    const UserMarker cur = editing ? m_userMarkers[idx]
                                   : UserMarker{ defX, defZ, 0, QString() };
    m_mkEditIdx = editing ? idx : -1;
    m_mkDefX = defX;
    m_mkDefZ = defZ;

    // 居中弹窗：跟随页面生命周期，非模态（保存前还能看到地图）
    auto *pop = new QWidget(this);
    m_markerEditPopup = pop;
    pop->setObjectName(QStringLiteral("worldMapMarkerEditPopup"));
    pop->setAttribute(Qt::WA_StyledBackground, true);
    pop->setAttribute(Qt::WA_DeleteOnClose);
    connect(pop, &QWidget::destroyed, this, [this]() {
        // DeleteOnClose 销毁后清空指针与控件句柄（QPointer 已自动置空，
        // 控件指针要手动清，避免悬空）
        m_mkNameEdit = nullptr;
        m_mkXEdit = nullptr;
        m_mkZEdit = nullptr;
        m_mkIconBtns.clear();
    });
    pop->setFixedWidth(340);
    // 柔和投影：让弹窗浮在地图上方，层次一眼可辨
    auto *shadow = new QGraphicsDropShadowEffect(pop);
    shadow->setBlurRadius(36);
    shadow->setOffset(0, 10);
    const bool darkPopup = ThemeManager::instance()
        && ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    shadow->setColor(QColor(0, 0, 0, darkPopup ? 140 : 55));
    pop->setGraphicsEffect(shadow);

    // 点弹窗外 / Esc 关闭：过滤应用级事件（弹窗可见时才生效）
    QApplication::instance()->installEventFilter(this);

    auto *lay = new QVBoxLayout(pop);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(12);

    // —— 标题行 ——
    auto *topRow = new QHBoxLayout;
    auto *title = new QLabel(editing ? tr("编辑标记点") : tr("添加标记点"), pop);
    title->setObjectName(QStringLiteral("worldMapMarkerTitle"));
    topRow->addWidget(title);
    topRow->addStretch(1);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), pop);
    closeBtn->setObjectName(QStringLiteral("worldMapMarkerEditClose"));
    closeBtn->setFixedSize(28, 28);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setToolTip(tr("关闭（Esc）"));
    connect(closeBtn, &QPushButton::clicked, this,
            &WorldMapPage::closeMarkerEditPopup);
    topRow->addWidget(closeBtn);
    lay->addLayout(topRow);

    // —— 名称 ——
    auto *nameLabel = new QLabel(tr("名称"), pop);
    nameLabel->setObjectName(QStringLiteral("worldMapPopupColTitle"));
    lay->addWidget(nameLabel);
    m_mkNameEdit = new QLineEdit(pop);
    m_mkNameEdit->setObjectName(QStringLiteral("worldMapMarkerEdit"));
    m_mkNameEdit->setPlaceholderText(tr("给这个位置起个名字…"));
    m_mkNameEdit->setMaxLength(24);
    m_mkNameEdit->setText(cur.name);
    m_mkNameEdit->selectAll();
    lay->addWidget(m_mkNameEdit);

    // —— 图标（彩底圆形预设，单选） ——
    auto *iconLabel = new QLabel(tr("图标"), pop);
    iconLabel->setObjectName(QStringLiteral("worldMapPopupColTitle"));
    lay->addWidget(iconLabel);
    auto *iconRow = new QHBoxLayout;
    iconRow->setSpacing(8);
    auto *group = new QButtonGroup(pop);
    group->setExclusive(true);
    for (int i = 0; i < defs.size(); ++i)
    {
        auto *btn = new QPushButton(pop);
        btn->setObjectName(QStringLiteral("worldMapMarkerIconBtn"));
        btn->setFixedSize(32, 32);
        btn->setIconSize(QSize(24, 24));
        btn->setIcon(m_view->userIconPixmap(i, 24));
        btn->setCheckable(true);
        btn->setToolTip(tr(defs.at(i).tip));
        btn->setCursor(Qt::PointingHandCursor);
        group->addButton(btn, i);
        btn->setChecked(i == cur.icon);
        iconRow->addWidget(btn);
        m_mkIconBtns.append(btn);
    }
    iconRow->addStretch(1);
    lay->addLayout(iconRow);

    // —— 坐标（可微调；右键点哪儿默认就在哪儿） ——
    auto *coordLabel = new QLabel(tr("坐标"), pop);
    coordLabel->setObjectName(QStringLiteral("worldMapPopupColTitle"));
    lay->addWidget(coordLabel);
    auto *coordRow = new QHBoxLayout;
    coordRow->setSpacing(8);
    auto mkCoordEdit = [this, pop]() {
        auto *e = new QLineEdit(pop);
        e->setObjectName("worldMapMarkerCoordEdit");
        e->setValidator(new QIntValidator(-30000000, 30000000, e));
        e->setFixedWidth(96);
        return e;
    };
    m_mkXEdit = mkCoordEdit();
    m_mkXEdit->setText(QString::number(cur.x));
    m_mkZEdit = mkCoordEdit();
    m_mkZEdit->setText(QString::number(cur.z));
    coordRow->addWidget(new QLabel(tr("X"), pop));
    coordRow->addWidget(m_mkXEdit, 1);
    coordRow->addSpacing(6);
    coordRow->addWidget(new QLabel(tr("Z"), pop));
    coordRow->addWidget(m_mkZEdit, 1);
    lay->addLayout(coordRow);

    // —— 底部按钮：删除（仅编辑） / 取消 / 保存 ——
    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    if (editing)
    {
        auto *delBtn = new QPushButton(tr("删除"), pop);
        delBtn->setObjectName(QStringLiteral("worldMapMarkerDelete"));
        delBtn->setCursor(Qt::PointingHandCursor);
        connect(delBtn, &QPushButton::clicked, pop, [this, idx]() {
            deleteUserMarker(idx);
            closeMarkerEditPopup();
        });
        btnRow->addWidget(delBtn);
    }
    btnRow->addStretch(1);
    auto *cancelBtn = new QPushButton(tr("取消"), pop);
    cancelBtn->setObjectName(QStringLiteral("worldMapMarkerCancel"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    connect(cancelBtn, &QPushButton::clicked, this,
            &WorldMapPage::closeMarkerEditPopup);
    btnRow->addWidget(cancelBtn);
    auto *saveBtn = new QPushButton(tr("保存"), pop);
    saveBtn->setObjectName(QStringLiteral("worldMapMarkerSave"));
    saveBtn->setCursor(Qt::PointingHandCursor);
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, pop, [this]() { saveMarkerEdit(); });
    btnRow->addWidget(saveBtn);
    lay->addLayout(btnRow);

    // 居中于地图画布（与内容浏览弹窗同款定位）
    pop->adjustSize();
    if (m_stack)
    {
        const QPoint center = m_stack->mapTo(this, m_stack->rect().center());
        pop->move(center - QPoint(pop->width() / 2, pop->height() / 2));
    }
    pop->show();
    pop->raise();
    m_mkNameEdit->setFocus();
}

void WorldMapPage::closeMarkerEditPopup()
{
    if (m_markerEditPopup)
    {
        m_markerEditPopup->close(); // WA_DeleteOnClose → 销毁，QPointer 自动置空
        m_mkNameEdit = nullptr;
        m_mkXEdit = nullptr;
        m_mkZEdit = nullptr;
        m_mkIconBtns.clear();
    }
    m_mkEditIdx = -1;
}

void WorldMapPage::saveMarkerEdit()
{
    if (!m_mkNameEdit || !m_mkXEdit || !m_mkZEdit)
        return;
    UserMarker m;
    m.name = m_mkNameEdit->text().trimmed();
    if (m.name.isEmpty())
        m.name = tr("标记点");
    m.x = m_mkXEdit->text().toLongLong();
    m.z = m_mkZEdit->text().toLongLong();
    m.icon = 0;
    for (int i = 0; i < m_mkIconBtns.size(); ++i)
    {
        if (m_mkIconBtns[i]->isChecked())
        {
            m.icon = i;
            break;
        }
    }

    if (m_mkEditIdx >= 0 && m_mkEditIdx < m_userMarkers.size())
        m_userMarkers[m_mkEditIdx] = m;
    else
        m_userMarkers.append(m);
    persistUserMarkers();
    syncUserMarkersToView();
    closeMarkerEditPopup();
    NotificationManager::showSuccess(
        this, tr("已保存标记点「%1」(%2, %3)").arg(m.name).arg(m.x).arg(m.z));
}

void WorldMapPage::showUserMarkerPopup(const QPoint &globalPos, int idx)
{
    if (idx < 0 || idx >= m_userMarkers.size() || !m_view)
        return;
    const UserMarker m = m_userMarkers[idx];

    if (m_structPopup)
        m_structPopup->close(); // 同时只留一个信息窗

    // parent = 页面：生命周期跟随页面，且探针可 findChild 找到
    auto *pop = new QWidget(this, Qt::Popup | Qt::FramelessWindowHint);
    m_structPopup = pop;
    pop->setObjectName(QStringLiteral("worldMapStructPopup"));
    pop->setAttribute(Qt::WA_DeleteOnClose);
    pop->setAttribute(Qt::WA_TranslucentBackground, true);
    auto *popOuter = new QVBoxLayout(pop);
    popOuter->setContentsMargins(kPopupShadowMargin, kPopupShadowMargin,
                                 kPopupShadowMargin, kPopupShadowMargin);
    popOuter->setSpacing(0);

    auto *card = new QWidget(pop);
    card->setObjectName(QStringLiteral("worldMapStructCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    popOuter->addWidget(card);
    auto *popShadow = new QGraphicsDropShadowEffect(card);
    popShadow->setBlurRadius(22);
    popShadow->setOffset(0, 5);
    const bool darkPopup = ThemeManager::instance()
        && ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    popShadow->setColor(QColor(0, 0, 0, darkPopup ? 120 : 45));
    card->setGraphicsEffect(popShadow);

    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(14, 12, 14, 12);
    lay->setSpacing(8);

    // 标题行：图标 + 名称
    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(8);
    auto *iconLabel = new QLabel(pop);
    iconLabel->setPixmap(m_view->userIconPixmap(m.icon, 20));
    titleRow->addWidget(iconLabel);
    auto *titleLabel = new QLabel(m.name.isEmpty() ? tr("标记点") : m.name, pop);
    titleLabel->setObjectName(QStringLiteral("worldMapStructTitle"));
    titleRow->addWidget(titleLabel);
    titleRow->addStretch(1);
    lay->addLayout(titleRow);

    auto *coordLabel = new QLabel(tr("X %1   Z %2").arg(m.x).arg(m.z), pop);
    coordLabel->setObjectName(QStringLiteral("worldMapStructCoord"));
    lay->addWidget(coordLabel);

    // 操作行：编辑 / 复制坐标 / 删除
    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(6);
    auto *editBtn = new QPushButton(tr("编辑"), pop);
    editBtn->setObjectName(QStringLiteral("worldMapStructDetail"));
    editBtn->setCursor(Qt::PointingHandCursor);
    connect(editBtn, &QPushButton::clicked, editBtn, [this, idx]() {
        if (m_structPopup)
            m_structPopup->close(); // Qt::Popup 会抢鼠标抓取，先收掉再开编辑窗
        openMarkerEditDialog(idx, 0, 0);
    });
    btnRow->addWidget(editBtn);

    const QString coordText = QStringLiteral("%1, %2").arg(m.x).arg(m.z);
    auto *copyBtn = new QPushButton(tr("复制坐标"), pop);
    copyBtn->setObjectName(QStringLiteral("worldMapStructAction"));
    copyBtn->setCursor(Qt::PointingHandCursor);
    connect(copyBtn, &QPushButton::clicked, copyBtn, [this, coordText]() {
        QApplication::clipboard()->setText(coordText);
        NotificationManager::showSuccess(
            this, tr("已复制坐标：%1").arg(coordText));
    });
    btnRow->addWidget(copyBtn);

    auto *delBtn = new QPushButton(tr("删除"), pop);
    delBtn->setObjectName(QStringLiteral("worldMapStructAction"));
    delBtn->setCursor(Qt::PointingHandCursor);
    connect(delBtn, &QPushButton::clicked, pop, [this, idx, pop]() {
        deleteUserMarker(idx);
        pop->close();
    });
    btnRow->addWidget(delBtn);

    lay->addLayout(btnRow);
    pop->adjustSize();

    // 贴着点击位置弹出，但不出屏幕右/下边缘（与结构信息窗同款定位）
    QPoint pos = globalPos + QPoint(10, 10) - QPoint(kPopupShadowMargin, kPopupShadowMargin);
    const QRect screen = pop->screen()->availableGeometry();
    if (pos.x() + pop->width() > screen.right())
        pos.setX(globalPos.x() - pop->width() - 10 + kPopupShadowMargin);
    if (pos.y() + pop->height() > screen.bottom())
        pos.setY(globalPos.y() - pop->height() - 10 + kPopupShadowMargin);
    pop->move(pos);
    pop->show();
}

QPoint WorldMapPage::markerScreenPos(int idx) const
{
    return m_view ? m_view->markerScreenPos(idx) : QPoint();
}

QPoint WorldMapPage::markerBlockPos(int idx) const
{
    if (!m_view || idx < 0 || idx >= m_view->markerCount())
        return QPoint();
    // Marker 列表访问经 setMarkers 后不再变化；页面不重复存坐标，
    // 通过 doneKey 反查不可行 —— 这里从 view 内部拿（同 cpp 可见）
    return m_view->markerBlockPos(idx);
}

int WorldMapPage::markerType(int idx) const
{
    return m_view ? m_view->markerType(idx) : -1;
}

void WorldMapPage::showStructurePopup(const QPoint &globalPos, int structIdx,
                                      qint64 x, qint64 z)
{
    const auto &defs = StructureFinder::allStructures();
    if (structIdx < 0 || structIdx >= defs.size() || !m_view)
        return;
    const auto &d = defs[structIdx];
    // 结构不知道具体 y，信息窗只显示 X / Z（矿物点会带上 Y）
    showMapPointPopup(
        globalPos,
        StructureIcons::pixmap(
            structIdx, QLatin1String(d.key),
            QString(QChar::fromLatin1(d.displayName[0])),
            QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
            QLatin1String(d.envSprite), 20),
        QString::fromUtf8(d.displayName), x, kNoY, z,
        QLatin1String(d.wikiTitle), WorldMapView::doneKey(structIdx, x, z),
        structIdx);
}

void WorldMapPage::showOrePopup(const QPoint &globalPos, int ore, qint64 x, qint64 y,
                                qint64 z)
{
    const QVector<OreFinder::OreDef> &defs = OreFinder::allOres();
    if (ore < 0 || ore >= defs.size() || !m_view)
        return;
    const auto &d = defs.at(ore);
    showMapPointPopup(globalPos, oreIconPixmap(ore, 20),
                      QString::fromUtf8(d.displayName), x, y, z,
                      QLatin1String(d.wikiTitle),
                      WorldMapView::doneKey(WorldMapView::kOreDoneTypeBase + ore,
                                            x, z),
                      -1, ore);
}

void WorldMapPage::showStructureDetail(int structIdx, qint64 x, qint64 z)
{
    const auto &defs = StructureFinder::allStructures();
    if (structIdx < 0 || structIdx >= defs.size())
        return;
    const auto &d = defs.at(structIdx);

    auto *dlg = new StructureDetailDialog(
        QString::fromUtf8(d.displayName), QLatin1String(d.wikiTitle),
        StructureIcons::pixmap(
            structIdx, QLatin1String(d.key),
            QString(QChar::fromLatin1(d.displayName[0])),
            QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
            QLatin1String(d.envSprite), 28),
        QLatin1String(d.key), x, z, true,
        m_dimCombo ? m_dimCombo->currentText() : QString(),
        d.rare,
        StructureLoot::rollLoot(QLatin1String(d.key), m_seed,
                                m_hasSeed, x, z, m_mcMinor),
        m_seed, m_hasSeed, m_instancePath,
        QStringLiteral("1.%1").arg(m_mcMinor),
        this);
    dlg->setAttribute(Qt::WA_DeleteOnClose, true);
    dlg->show();
}

/**
 * 地图信息小窗：结构与矿物共用同一套内容（图标 + 名称 + 坐标 + 复制 / 百科 /
 * 完成标记）。完成标记写的是同一个「已完成」集合，矿物用 kOreDoneTypeBase
 * 偏移类型，标记过的矿点会和结构一样压暗。
 * 结构（structIdx ≥ 0）额外多一个「详情」按钮，打开居中的结构详情弹窗；
 * 矿物（oreIdx ≥ 0）额外多一个「验证是否存在」按钮，重读存档确认矿点是否还在。
 */
void WorldMapPage::showMapPointPopup(const QPoint &globalPos, const QPixmap &icon,
                                     const QString &title, qint64 x, qint64 y,
                                     qint64 z, const QString &wikiTitle,
                                     const QString &doneKey, int structIdx,
                                     int oreIdx)
{
    if (!m_view)
        return;

    if (m_structPopup)
        m_structPopup->close(); // 同时只留一个信息窗

    // parent = 页面：生命周期跟随页面，且探针可 findChild 找到
    auto *pop = new QWidget(this, Qt::Popup | Qt::FramelessWindowHint);
    m_structPopup = pop;
    pop->setObjectName(QStringLiteral("worldMapStructPopup"));
    pop->setAttribute(Qt::WA_DeleteOnClose);
    // 窗口只当"透明画布"：无边框顶层窗口自带一块不透明系统底色，会把圆角填成方角，
    // 所以窗口开透明、真正带圆角的卡片交给里面的子控件（透明窗口上的 QSS 底色
    // 不会自己画出来，必须由子控件承载）
    pop->setAttribute(Qt::WA_TranslucentBackground, true);
    auto *popOuter = new QVBoxLayout(pop);
    popOuter->setContentsMargins(kPopupShadowMargin, kPopupShadowMargin,
                                 kPopupShadowMargin, kPopupShadowMargin);
    popOuter->setSpacing(0);

    auto *card = new QWidget(pop);
    card->setObjectName(QStringLiteral("worldMapStructCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    popOuter->addWidget(card);
    // 柔和投影：小窗浮在地图上，边线之外再有一层阴影，圆角才显得立体
    auto *popShadow = new QGraphicsDropShadowEffect(card);
    popShadow->setBlurRadius(22);
    popShadow->setOffset(0, 5);
    const bool darkPopup = ThemeManager::instance()
        && ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    popShadow->setColor(QColor(0, 0, 0, darkPopup ? 120 : 45));
    card->setGraphicsEffect(popShadow);

    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(14, 12, 14, 12);
    lay->setSpacing(8);

    // 标题行：图标 + 名称
    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(8);
    auto *iconLabel = new QLabel(pop);
    iconLabel->setPixmap(icon);
    titleRow->addWidget(iconLabel);
    auto *titleLabel = new QLabel(title, pop);
    titleLabel->setObjectName(QStringLiteral("worldMapStructTitle"));
    titleRow->addWidget(titleLabel);
    titleRow->addStretch(1);
    lay->addLayout(titleRow);

    // 坐标（只读展示，复制走按钮）：有 y 就连 Y 一起给
    const bool hasY = y != kNoY;
    auto *coordLabel = new QLabel(
        hasY ? tr("X %1   Y %2   Z %3").arg(x).arg(y).arg(z)
             : tr("X %1   Z %2").arg(x).arg(z), pop);
    coordLabel->setObjectName(QStringLiteral("worldMapStructCoord"));
    lay->addWidget(coordLabel);

    // 操作行：详情（仅结构） / 验证是否存在（仅矿物） / 复制坐标 / 查看百科 / 标记为已完成
    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(6);

    if (oreIdx >= 0)
    {
        auto *verifyBtn = new QPushButton(tr("验证是否存在"), pop);
        verifyBtn->setObjectName(QStringLiteral("worldMapOreVerify"));
        verifyBtn->setCursor(Qt::PointingHandCursor);
        verifyBtn->setToolTip(
            tr("读取存档确认这里的矿物是否还在；已被挖掉会自动标记为已完成"));
        QObject::connect(verifyBtn, &QPushButton::clicked, verifyBtn,
                         [this, x, y, z, oreIdx]() {
            // Qt::Popup 会抢鼠标抓取，先收掉小窗再后台验证，结果用通知带回
            if (m_structPopup)
                m_structPopup->close();
            startOreVerify(x, y, z, oreIdx);
        });
        btnRow->addWidget(verifyBtn);
    }

    if (structIdx >= 0)
    {
        auto *detailBtn = new QPushButton(tr("详情"), pop);
        detailBtn->setObjectName(QStringLiteral("worldMapStructDetail"));
        detailBtn->setCursor(Qt::PointingHandCursor);
        detailBtn->setProperty("structIdx", structIdx);
        detailBtn->setToolTip(tr("查看该结构的简介、预览与战利品"));
        QObject::connect(detailBtn, &QPushButton::clicked, detailBtn,
                         [this, structIdx, x, z]() {
            // Qt::Popup 会抢鼠标抓取，先收掉小窗再开居中的详情弹窗
            if (m_structPopup)
                m_structPopup->close();
            showStructureDetail(structIdx, x, z);
        });
        btnRow->addWidget(detailBtn);
    }

    const QString coordText = hasY
        ? QStringLiteral("%1, %2, %3").arg(x).arg(y).arg(z)
        : QStringLiteral("%1, %2").arg(x).arg(z);
    auto *copyBtn = new QPushButton(tr("复制坐标"), pop);
    copyBtn->setObjectName(QStringLiteral("worldMapStructAction"));
    copyBtn->setCursor(Qt::PointingHandCursor);
    QObject::connect(copyBtn, &QPushButton::clicked, copyBtn,
                     [this, coordText]() {
        QApplication::clipboard()->setText(coordText);
        NotificationManager::showSuccess(
            this, tr("已复制坐标：%1").arg(coordText));
    });
    btnRow->addWidget(copyBtn);

    auto *wikiBtn = new QPushButton(tr("查看百科"), pop);
    wikiBtn->setObjectName(QStringLiteral("worldMapStructAction"));
    wikiBtn->setCursor(Qt::PointingHandCursor);
    const QUrl wikiUrl(
        QStringLiteral("https://zh.minecraft.wiki/w/")
        + QString::fromLatin1(
              QUrl::toPercentEncoding(wikiTitle)));
    wikiBtn->setProperty("wikiUrl", wikiUrl); // 探针读取，不真开浏览器
    QObject::connect(wikiBtn, &QPushButton::clicked, wikiBtn,
                     [wikiUrl]() { QDesktopServices::openUrl(wikiUrl); });
    btnRow->addWidget(wikiBtn);

    auto *doneBtn = new QPushButton(pop);
    doneBtn->setObjectName(QStringLiteral("worldMapStructAction"));
    doneBtn->setCursor(Qt::PointingHandCursor);
    const auto syncText = [doneBtn, this, doneKey]() {
        doneBtn->setText(m_structDone.contains(doneKey)
                             ? tr("取消完成标记")
                             : tr("标记为已完成"));
    };
    syncText();
    QObject::connect(doneBtn, &QPushButton::clicked, doneBtn,
                     [this, doneKey, syncText]() {
        if (m_structDone.contains(doneKey))
            m_structDone.remove(doneKey);
        else
            m_structDone.insert(doneKey);
        persistStructDone();
        if (m_view)
        {
            m_view->setDoneStructures(m_structDone);
            m_view->update();
        }
        syncText();
    });
    btnRow->addWidget(doneBtn);

    lay->addLayout(btnRow);
    pop->adjustSize();

    // 贴着点击位置弹出，但不出屏幕右/下边缘
    // 窗口四周留着投影留白，可见卡片比窗口小一圈，这里把这圈让回来，卡片才贴着点击处
    QPoint pos = globalPos + QPoint(10, 10) - QPoint(kPopupShadowMargin, kPopupShadowMargin);
    const QRect screen = pop->screen()->availableGeometry();
    if (pos.x() + pop->width() > screen.right())
        pos.setX(globalPos.x() - pop->width() - 10 + kPopupShadowMargin);
    if (pos.y() + pop->height() > screen.bottom())
        pos.setY(globalPos.y() - pop->height() - 10 + kPopupShadowMargin);
    pop->move(pos);
    pop->show();
}

bool WorldMapPage::structureChecked(int i) const
{
    return i >= 0 && i < m_structEnabled.size() && m_structEnabled[i];
}

int WorldMapPage::structureMarkerCount() const
{
    return m_view ? m_view->markerCount() : 0;
}

bool WorldMapPage::waitForStructs(int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    while (m_structJob || m_structDirty)
    {
        if (t.elapsed() > timeoutMs)
            return false;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return true;
}

void WorldMapPage::showMapContextMenu(const QPoint &globalPos, qint64 blockX,
                                      qint64 blockZ)
{
    const qint64 chunkX = blockX >> 4;
    const qint64 chunkZ = blockZ >> 4;

    // 非模态弹出：probe / 自动化里点不到菜单也不会卡死
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // 右键落在用户标记上：先给编辑 / 删除，不用先点左键再找按钮
    const int hitUser = m_view
        ? m_view->userMarkerAt(m_view->mapFromGlobal(globalPos)) : -1;
    if (hitUser >= 0)
    {
        menu->addAction(tr("编辑标记点…"), this, [this, hitUser]() {
            openMarkerEditDialog(hitUser, 0, 0);
        });
        menu->addAction(tr("删除标记点"), this, [this, hitUser]() {
            deleteUserMarker(hitUser);
        });
        menu->addSeparator();
    }

    // 添加标记点：弹居中编辑窗（名称 / 图标 / 坐标都改得了）
    auto *addAct = menu->addAction(tr("添加标记点…"), this, [this, blockX, blockZ]() {
        openMarkerEditDialog(-1, blockX, blockZ);
    });
    addAct->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/pin_filled.svg"),
        ThemeManager::instance() ? ThemeManager::instance()->currentThemeColor()
                                 : palette().color(QPalette::Highlight),
        14));

    menu->addAction(tr("复制方块坐标  %1  %2").arg(blockX).arg(blockZ), this,
                    [this, blockX, blockZ]() {
                        QApplication::clipboard()->setText(
                            QStringLiteral("%1 %2").arg(blockX).arg(blockZ));
                        NotificationManager::showSuccess(
                            this, tr("已复制方块坐标：%1 %2").arg(blockX).arg(blockZ));
                    });
    menu->addAction(tr("复制区块坐标  %1  %2").arg(chunkX).arg(chunkZ), this,
                    [this, chunkX, chunkZ]() {
                        QApplication::clipboard()->setText(
                            QStringLiteral("%1 %2").arg(chunkX).arg(chunkZ));
                        NotificationManager::showSuccess(
                            this, tr("已复制区块坐标：%1 %2").arg(chunkX).arg(chunkZ));
                    });

    menu->addSeparator();
    menu->addAction(tr("居中到这里"), this, [this, blockX, blockZ]() {
        if (m_view)
            m_view->centerOnBlock(blockX, blockZ);
    });
    menu->addAction(tr("填入跳转坐标"), this, [this, blockX, blockZ]() {
        if (m_expandBtn && !m_expandBtn->isChecked())
            m_expandBtn->setChecked(true);
        if (m_gotoX && m_gotoZ)
        {
            m_gotoX->setText(QString::number(blockX));
            m_gotoZ->setText(QString::number(blockZ));
            m_gotoX->setFocus();
        }
    });

    if (m_view && m_view->hasSelection())
    {
        menu->addSeparator();
        menu->addAction(tr("取消选择"), this, &WorldMapPage::clearSelection);
    }

    menu->popup(globalPos);
}

bool WorldMapPage::eventFilter(QObject *watched, QEvent *event)
{
    // 内容弹窗 / 标记编辑弹窗打开时：Esc 关闭；点弹窗外任意处关闭
    //（点「展开」按钮本身留给按钮 toggle 处理，避免"关了又开"）
    QWidget *openPopup = nullptr;
    if (m_contentPopup && m_contentPopup->isVisible())
        openPopup = m_contentPopup;
    else if (m_markerEditPopup && m_markerEditPopup->isVisible())
        openPopup = m_markerEditPopup;
    if (openPopup)
    {
        if (event->type() == QEvent::KeyPress)
        {
            const auto *key = static_cast<QKeyEvent *>(event);
            if (key->key() == Qt::Key_Escape)
            {
                if (openPopup == m_markerEditPopup)
                    closeMarkerEditPopup();
                else
                    closeContentPopup();
                return true;
            }
        }
        else if (event->type() == QEvent::MouseButtonPress)
        {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            const QPoint gp = mouse->globalPosition().toPoint();
            if (!openPopup->rect().contains(openPopup->mapFromGlobal(gp)))
            {
                const bool onExpand = openPopup == m_contentPopup && m_expandBtn
                    && m_expandBtn->rect().contains(
                           m_expandBtn->mapFromGlobal(gp));
                if (!onExpand)
                {
                    if (openPopup == m_markerEditPopup)
                        closeMarkerEditPopup();
                    else
                        closeContentPopup();
                    return true; // 吞掉这次按下：只关弹窗，不误触地图
                }
            }
        }
    }
    // 结构条横向滚动：滚轮纵向转横滚（QScrollArea 纵向无行程时滚轮不生效）
    if (event->type() == QEvent::Wheel && m_structScroll
        && watched == m_structScroll->viewport())
    {
        const auto *wheel = static_cast<QWheelEvent *>(event);
        const int delta = wheel->angleDelta().y() != 0 ? wheel->angleDelta().y()
                                                       : wheel->angleDelta().x();
        if (delta != 0)
        {
            QScrollBar *sb = m_structScroll->horizontalScrollBar();
            sb->setValue(sb->value() - delta / 2);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void WorldMapPage::keyPressEvent(QKeyEvent *event)
{
    // 导出框选中：Esc 取消（焦点不在地图视图时的兜底）
    if (event->key() == Qt::Key_Escape && m_exportRectSelecting)
    {
        m_view->cancelRectSelect();
        event->accept();
        return;
    }

    // 已有地图时才接管按键；否则交给父类（避免空白页吃掉全局键）
    const bool haveMap = m_view && m_view->hasImage();
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    const int step = shift ? 240 : 60;

    if (haveMap)
    {
        switch (event->key())
        {
        // —— 缩放 ——
        case Qt::Key_Plus:
        case Qt::Key_Equal:
            onZoomIn();
            event->accept();
            return;
        case Qt::Key_Minus:
            onZoomOut();
            event->accept();
            return;
        case Qt::Key_0:
        case Qt::Key_F:
            onFitClicked();
            event->accept();
            return;

        // —— 平移（方向键 + WASD，Shift 加速）——
        case Qt::Key_Left:
        case Qt::Key_A:
            panMap(QPoint(step, 0));
            event->accept();
            return;
        case Qt::Key_Right:
        case Qt::Key_D:
            panMap(QPoint(-step, 0));
            event->accept();
            return;
        case Qt::Key_Up:
        case Qt::Key_W:
            panMap(QPoint(0, step));
            event->accept();
            return;
        case Qt::Key_Down:
        case Qt::Key_S:
            panMap(QPoint(0, -step));
            event->accept();
            return;

        // —— 视图开关 / 输出 ——
        case Qt::Key_G:
            if (!m_3dOn)
                m_gridBtn->toggle(); // toggled 信号会同步画布
            event->accept();
            return;
        case Qt::Key_R:
            refresh();
            event->accept();
            return;
        case Qt::Key_E:
            onExportClicked();
            event->accept();
            return;
        case Qt::Key_C:
            clearSelection();
            event->accept();
            return;

        // —— 维度直达 ——
        case Qt::Key_1:
            m_dimCombo->setCurrentIndex(0);
            event->accept();
            return;
        case Qt::Key_2:
            m_dimCombo->setCurrentIndex(1);
            event->accept();
            return;
        case Qt::Key_3:
            m_dimCombo->setCurrentIndex(2);
            event->accept();
            return;

        default:
            break;
        }
    }

    // Esc / F5 / Home 等留给主窗口的全局快捷键，这里不拦截
    QWidget::keyPressEvent(event);
}

bool WorldMapPage::takeCached(int key, WorldMapRenderer::RenderResult *out)
{
    const auto it = m_cache.constFind(key);
    if (it == m_cache.constEnd())
        return false;
    *out = it.value();
    m_cacheOrder.removeAll(key);
    m_cacheOrder.append(key);
    return true;
}

void WorldMapPage::putCache(int key, const WorldMapRenderer::RenderResult &result)
{
    // 只缓存完整结果：取消/中断渲染出来的半张图不能当缓存用
    if (result.image.isNull() || result.renderedRegions < result.regionCount)
        return;

    m_cacheOrder.removeAll(key);
    m_cache.insert(key, result);
    m_cacheOrder.append(key);

    // 条数与总字节双上限：大世界单张可达 64MB，缓存不能把内存吃光
    const qint64 budget = qint64(128) * 1024 * 1024;
    while (m_cacheOrder.size() > 2)
        m_cache.remove(m_cacheOrder.takeFirst());
    while (m_cacheOrder.size() > 1)
    {
        qint64 total = 0;
        for (int k : m_cacheOrder)
        {
            const auto it = m_cache.constFind(k);
            if (it == m_cache.constEnd())
                continue;
            if (!it->image.isNull())
                total += qint64(it->image.sizeInBytes());
            // 立体视图的高度图也占内存，一起计入预算
            if (!it->heightImage.isNull())
                total += qint64(it->heightImage.sizeInBytes());
        }
        if (total <= budget)
            break;
        m_cache.remove(m_cacheOrder.takeFirst());
    }
}

// ── 顶部操作区响应 ──

void WorldMapPage::updateSubtitle()
{
    if (!m_subtitleLabel || !m_dimCombo)
        return;
    m_subtitleLabel->setText(tr("%1 · %2")
                                 .arg(m_3dOn ? tr("立体地图") : tr("地表地图"))
                                 .arg(m_dimCombo->currentText()));
}

void WorldMapPage::onDimensionChanged(int)
{
    updateSubtitle();
    // 群系列按维度过滤：切维度后弹窗里的群系列表要换一批
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists();
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    clearOreState(); // 维度不同：上一个维度的矿物点位与缓存全部作废
    startRender();
    startStructRefresh(); // 换维度要重算（结构的维度过滤不同）
    scheduleBiomeRefresh(); // 当前群系跟随维度
    updatePlayerMarker(); // 玩家所在维度可能与地图维度不再一致
    if (m_oreTimer)       // 该维度若仍有勾选的矿物，接着重新扫
        m_oreTimer->start();
}

void WorldMapPage::onShadeChanged(int)
{
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    startRender();
}

void WorldMapPage::onSeedToggled(bool on)
{
    m_seedPreviewOn = on;
    QSettings settings;
    settings.setValue(QStringLiteral("worldMap/seedPreview"), on);
    // 开关影响渲染结果与缓存 key，直接重渲（同 key 有缓存则秒切）
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    startRender();
}

void WorldMapPage::onHeightChanged()
{
    if (!m_heightCombo)
        return;
    const int y = parseSurfaceY(m_heightCombo->currentText());
    if (y == m_maxSurfaceY)
        return; // 下拉项与 editingFinished 可能连发，值没变就不重渲
    m_maxSurfaceY = y;
    m_priorLiveValid = false;
    m_priorLiveImage = QImage();
    startRender();
}

void WorldMapPage::onGridToggled(bool on)
{
    if (m_view)
        m_view->setGridVisible(on);
}

void WorldMapPage::onZoomIn()
{
    if (m_3dOn && m_view3d)
    {
        m_view3d->zoomBy(0.85);
        return;
    }
    if (!m_view)
        return;
    m_view->zoomBy(1.35);
    updateZoomLabel();
}

void WorldMapPage::onZoomOut()
{
    if (m_3dOn && m_view3d)
    {
        m_view3d->zoomBy(1.0 / 0.85);
        return;
    }
    if (!m_view)
        return;
    m_view->zoomBy(1.0 / 1.35);
    updateZoomLabel();
}

void WorldMapPage::onFitClicked()
{
    if (m_3dOn && m_view3d)
    {
        m_view3d->fitToWorld();
        return;
    }
    if (!m_view)
        return;
    m_view->fitToWindow();
    updateZoomLabel();
}

int WorldMapPage::loadedDetailTiles() const
{
    return m_view ? m_view->tileCount() : 0;
}

QPoint WorldMapPage::viewCenterBlock() const
{
    return m_view ? m_view->centerBlock() : QPoint();
}

void WorldMapPage::onZoomToOneOne()
{
    if (!m_view)
        return;
    m_view->zoomToOneOne();
    updateZoomLabel();
}

void WorldMapPage::onGotoClicked()
{
    if (!m_view || !m_view->hasImage())
        return;
    bool okX = false, okZ = false;
    const qint64 x = m_gotoX->text().trimmed().toLongLong(&okX);
    const qint64 z = m_gotoZ->text().trimmed().toLongLong(&okZ);
    if (!okX || !okZ)
        return;
    m_view->centerOnBlock(x, z);
    updateZoomLabel();
}

void WorldMapPage::onExportClicked()
{
    if (!m_view || !m_view->hasImage())
        return;
    const QString suggested = m_saveName.isEmpty()
        ? QStringLiteral("worldmap.png")
        : m_saveName + QStringLiteral("_") + m_dimCombo->currentText()
              + QStringLiteral(".png");
    const QString path = QFileDialog::getSaveFileName(
        this, tr("导出地图图片"), suggested,
        tr("PNG 图片 (*.png);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;

    // 立体模式下导出的是当前这一帧立体画面（所见即所得）；
    // 用渲染帧而不是控件截图，左下角的操作提示和右上角的方位标不会混进图里
    const QImage img = (m_3dOn && m_view3d && m_view3d->hasSurface())
        ? (m_view3d->lastFrame().isNull() ? m_view3d->grab().toImage()
                                          : m_view3d->lastFrame())
        : m_view->image();
    if (!img.isNull() && img.save(path, "PNG"))
        m_statusLabel->setText(tr("已导出到 %1").arg(path));
    else
        m_statusLabel->setText(tr("导出失败：%1").arg(path));
}

// ═══════════════ 高级导出（范围 / 清晰度 / 标注 / 信息栏） ═══════════════

/**
 * 收集高级导出的标注快照（UI 线程，值拷贝给后台任务）：
 * 结构图标 / 矿物与图钉的图标颜色预取成 QImage（QPixmap 不能进工作线程），
 * 结构点位由 worker 按导出范围现算，这里只收集用户标记 / 矿物点 / 玩家。
 */
MapExportAnnotations WorldMapPage::collectExportAnnotations() const
{
    MapExportAnnotations ann;
    const auto &defs = StructureFinder::allStructures();
    ann.structureIcons.reserve(defs.size());
    for (int i = 0; i < defs.size(); ++i)
    {
        const auto &d = defs.at(i);
        ann.structureIcons.append(
            StructureIcons::pixmap(i, QLatin1String(d.key),
                                   QString(QChar::fromLatin1(d.displayName[0])),
                                   QLatin1String(d.wikiTitle),
                                   QLatin1String(d.itemTitle),
                                   QLatin1String(d.envSprite), 30).toImage());
    }
    for (const auto &d : OreFinder::allOres())
        ann.oreColors.append(d.color.rgba());
    const auto &udefs = userMarkerIconDefs();
    for (const auto &d : udefs)
    {
        ann.userColors.append(d.color);
        ann.userIcons.append(IconHelper::loadColoredIcon(
            QLatin1String(d.svg), Qt::white, 16).pixmap(16, 16).toImage());
    }
    for (const UserMarker &m : m_userMarkers)
    {
        MapExportAnnotations::UserMark um;
        um.icon = m.icon;
        um.x = m.x;
        um.z = m.z;
        um.name = m.name;
        ann.userMarkers.append(um);
    }
    // 矿物点用已扫描缓存的命中（勾选中的矿种），比当前画布上画的更全
    for (auto it = m_oreHits.cbegin(); it != m_oreHits.cend(); ++it)
    {
        for (const OreFinder::Hit &h : it.value())
        {
            if (h.index < 0 || h.index >= m_oreEnabled.size()
                || !m_oreEnabled.at(h.index))
                continue;
            MapExportAnnotations::OreMark om;
            om.ore = h.index;
            om.x = h.x;
            om.z = h.z;
            ann.ores.append(om);
        }
    }
    if (m_view && m_view->hasPlayerMarker())
    {
        const QPoint pos = m_view->playerMarkerBlockPos();
        ann.hasPlayer = true;
        ann.playerX = pos.x();
        ann.playerZ = pos.y();
        ann.playerYaw = m_view->playerMarkerYaw();
    }
    if (ThemeManager::instance())
        ann.accent = QColor(ThemeManager::instance()->currentThemeColor()).rgba();
    return ann;
}

/** 「当前视野」在画布上的像素裁剪框（视野 ∩ 画布，估算尺寸与裁图共用） */
QRect WorldMapPage::exportCropRect() const
{
    if (!m_view || !m_view->hasImage() || m_liveImage.isNull())
        return QRect();
    const qint64 originX = qint64(m_liveMinChunkX) * 16;
    const qint64 originZ = qint64(m_liveMinChunkZ) * 16;
    const int bpp = qMax(1, m_liveBpp);
    const QRect canvas(originX, originZ,
                       m_liveImage.width() * bpp, m_liveImage.height() * bpp);
    return exportRectToCanvasPx(m_view->visibleBlockRange().intersected(canvas));
}

/** 任意方块矩形 → 画布上的像素裁剪框（越界部分裁掉） */
QRect WorldMapPage::exportRectToCanvasPx(const QRect &blockRect) const
{
    if (m_liveImage.isNull() || blockRect.isNull())
        return QRect();
    const qint64 originX = qint64(m_liveMinChunkX) * 16;
    const qint64 originZ = qint64(m_liveMinChunkZ) * 16;
    const int bpp = qMax(1, m_liveBpp);
    auto toPx = [bpp](qint64 block, qint64 origin, bool roundUp) {
        const double v = double(block - origin) / bpp;
        return int(roundUp ? std::ceil(v) : std::floor(v));
    };
    const int x0 = toPx(blockRect.left(), originX, false);
    const int x1 = toPx(qint64(blockRect.right()) + 1, originX, true);
    const int z0 = toPx(blockRect.top(), originZ, false);
    const int z1 = toPx(qint64(blockRect.bottom()) + 1, originZ, true);
    return QRect(QPoint(qBound(0, x0, m_liveImage.width()),
                        qBound(0, z0, m_liveImage.height())),
                 QPoint(qBound(0, x1, m_liveImage.width()),
                        qBound(0, z1, m_liveImage.height()))).normalized();
}

void WorldMapPage::onAdvancedExportClicked()
{
    runAdvancedExportDialog(MapExportDialog::Options(), QRect());
}

/** 「框选导出区域…」：进入地图框选模式，框完由 onExportRectSelected 接力 */
void WorldMapPage::onExportRectSelectClicked()
{
    if (!m_view || !m_view->hasImage() || m_liveImage.isNull())
        return;
    if (m_exportRectSelecting)
        return;
    if (m_exportJob)
    {
        m_statusLabel->setText(tr("正在导出地图，稍等"));
        return;
    }
    if (m_3dOn)
    {
        m_statusLabel->setText(tr("先退出立体模式，再在俯视图上框选导出范围"));
        return;
    }
    m_exportRectSelecting = true;
    m_exportCarried = MapExportDialog::Options();
    m_view->setRectSelectMode(true);
    m_view->setFocus();
    m_statusLabel->setText(tr("在地图上拖拽框选导出范围，Esc 或右键取消"));
}

/** 收起导出框选模式（换存档 / 重渲 / 立体模式切换时调用） */
void WorldMapPage::abortExportRectSelect()
{
    if (!m_exportRectSelecting)
        return;
    m_exportRectSelecting = false;
    if (m_view)
        m_view->setRectSelectMode(false);
}

/** 框选完成：把矩形钳进画布范围，带着上一轮选项打开高级导出弹窗 */
void WorldMapPage::onExportRectSelected(const QRect &blockRect)
{
    m_exportRectSelecting = false;
    const int bpp = qMax(1, m_liveBpp);
    const QRect canvasBlocks(qint64(m_liveMinChunkX) * 16,
                             qint64(m_liveMinChunkZ) * 16,
                             m_liveImage.width() * bpp,
                             m_liveImage.height() * bpp);
    const QRect rect = blockRect.intersected(canvasBlocks);
    if (rect.isNull())
    {
        updateStatusLabel();
        return;
    }
    runAdvancedExportDialog(m_exportCarried, rect);
}

/** 框选取消（Esc / 右键 / 框太小）：退出模式，恢复状态栏 */
void WorldMapPage::cancelExportRectSelect()
{
    if (!m_exportRectSelecting)
        return;
    m_exportRectSelecting = false;
    updateStatusLabel();
}

/** 打开高级导出弹窗并按结果发起导出；「重新框选」转入选区模式（选项带回） */
bool WorldMapPage::runAdvancedExportDialog(const MapExportDialog::Options &initial,
                                           const QRect &initialCustomRect)
{
    if (!m_view || !m_view->hasImage() || m_liveImage.isNull())
        return false;
    if (m_exportJob)
    {
        m_statusLabel->setText(tr("正在导出地图，稍等"));
        return false;
    }
    if (m_exportRectSelecting)
        return false;
    if (m_busy)
    {
        m_statusLabel->setText(tr("等地图渲染完再导出"));
        return false;
    }

    // 预估各「范围 × 清晰度」组合的导出尺寸给弹窗展示（自定义区域由弹窗按坐标实时算）
    MapExportDialog::SizeEstimates est;
    const int bpp = qMax(1, m_liveBpp);
    const QRect canvasBlocks(qint64(m_liveMinChunkX) * 16,
                             qint64(m_liveMinChunkZ) * 16,
                             m_liveImage.width() * bpp,
                             m_liveImage.height() * bpp);
    const QRect visBlocks = m_view->visibleBlockRange().intersected(canvasBlocks);
    est.wholeLo = m_liveImage.size();
    const QRect crop = exportCropRect();
    if (!crop.isNull())
        est.viewLo = crop.size();
    int estBpp = 1;
    while (qint64(canvasBlocks.width()) / estBpp > 8192
           || qint64(canvasBlocks.height()) / estBpp > 8192)
        estBpp *= 2;
    est.wholeHi = QSize(canvasBlocks.width() / estBpp,
                        canvasBlocks.height() / estBpp);
    if (!visBlocks.isNull())
        est.viewHi = visBlocks.size();

    MapExportDialog dlg(this, est, canvasBlocks, bpp, initial, initialCustomRect);
    const int code = dlg.exec();
    if (code == MapExportDialog::ReselectResult)
    {
        // 弹窗里点了「重新框选」：收起弹窗，去地图上再框一次（选项原样带回）
        m_exportRectSelecting = true;
        m_exportCarried = dlg.options();
        m_view->setRectSelectMode(true);
        m_view->setFocus();
        m_statusLabel->setText(tr("在地图上拖拽框选导出范围，Esc 或右键取消"));
        return false;
    }
    if (code != QDialog::Accepted)
        return false;
    beginExportWithOptions(dlg.options());
    return true;
}

/** 按弹窗选项组装后台导出任务并启动（worker 结果由 drainExportJob 收） */
void WorldMapPage::beginExportWithOptions(const MapExportDialog::Options &opt)
{
    const int bpp = qMax(1, m_liveBpp);
    const QRect canvasBlocks(qint64(m_liveMinChunkX) * 16,
                             qint64(m_liveMinChunkZ) * 16,
                             m_liveImage.width() * bpp,
                             m_liveImage.height() * bpp);
    const bool wholeMap = opt.rangeMode == MapExportDialog::RangeWhole;
    // 导出方块范围：整图 = 画布；视野 = 视口 ∩ 画布；自定义 = 钳进画布的矩形
    QRect rangeBlocks;
    if (wholeMap)
        rangeBlocks = canvasBlocks;
    else if (opt.rangeMode == MapExportDialog::RangeView)
        rangeBlocks = m_view->visibleBlockRange().intersected(canvasBlocks);
    else
        rangeBlocks = opt.customRect.isValid()
            ? opt.customRect.intersected(canvasBlocks)
            : QRect();
    if (rangeBlocks.isNull())
    {
        m_statusLabel->setText(tr("导出范围无效，请重新选择"));
        return;
    }

    QString suggested = m_saveName.isEmpty() ? QStringLiteral("worldmap")
                                             : m_saveName;
    suggested += QStringLiteral("_") + m_dimCombo->currentText()
        + (opt.png ? QStringLiteral(".png") : QStringLiteral(".jpg"));
    const QString path = QFileDialog::getSaveFileName(
        this, tr("导出地图图片"), suggested,
        opt.png ? tr("PNG 图片 (*.png);;所有文件 (*.*)")
                : tr("JPG 图片 (*.jpg *.jpeg);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;

    auto job = std::make_shared<ExportJob>();
    job->hiRes = opt.hiRes;
    job->wholeMap = wholeMap;
    job->png = opt.png;
    job->path = path;
    job->savePath = m_savePath;
    job->dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    job->mode = static_cast<WorldMapRenderer::ShadeMode>(
        m_shadeCombo ? m_shadeCombo->currentIndex() : 0);
    job->maxSurfaceY = m_maxSurfaceY;
    job->seed = buildSeedPreview();
    job->canvas = m_liveImage;
    job->canvasMinBlockX = qint64(m_liveMinChunkX) * 16;
    job->canvasMinBlockZ = qint64(m_liveMinChunkZ) * 16;
    job->canvasBpp = bpp;
    job->cropRect = wholeMap ? QRect() : exportRectToCanvasPx(rangeBlocks);
    if (!wholeMap)
    {
        // 视野 / 自定义的高清底图：范围覆盖到的 region 逐块渲 1:1 拼合
        const QRect rr(floorDiv(rangeBlocks.left(), 512),
                       floorDiv(rangeBlocks.top(), 512),
                       floorDiv(rangeBlocks.right(), 512) - floorDiv(rangeBlocks.left(), 512) + 1,
                       floorDiv(rangeBlocks.bottom(), 512) - floorDiv(rangeBlocks.top(), 512) + 1);
        job->regionRange = rr.intersected(m_view->imageRegionRange());
        job->centerRegion = QPoint((rr.left() + rr.right()) / 2,
                                   (rr.top() + rr.bottom()) / 2);
    }
    job->exportBlockRange = rangeBlocks;
    // 结构标记与画布同源：按种子查询，读不出种子的存档不带结构
    job->hasStructSource = opt.structures && m_hasSeed && m_mcVersion > 0
        && std::any_of(m_structEnabled.cbegin(), m_structEnabled.cend(),
                       [](bool b) { return b; });
    job->structSeed = m_seed;
    job->structMc = m_mcVersion;
    job->structCdim = (job->dim == WorldMapRenderer::Dimension::Nether) ? -1
        : (job->dim == WorldMapRenderer::Dimension::End) ? 1 : 0;
    job->structEnabled = m_structEnabled;
    job->structDoneKeys = m_structDone;

    MapExportComposeInput &in = job->compose;
    in.png = opt.png;
    in.voidColor = kVoidColor;
    in.structures = opt.structures;
    in.userMarkers = opt.userMarkers;
    in.ores = opt.ores;
    in.player = opt.player;
    in.grid = opt.grid;
    in.infoBar = opt.infoBar;
    in.ann = collectExportAnnotations();
    in.title = m_saveName.isEmpty()
        ? m_dimCombo->currentText()
        : m_saveName + QStringLiteral(" · ") + m_dimCombo->currentText();
    in.meta = m_hasSeed
        ? tr("种子 %1 · %2").arg(m_seed).arg(
            QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd")))
        : QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));

    m_exportJob = job;
    if (m_exportBtn)
        m_exportBtn->setEnabled(false);
    m_statusLabel->setText(tr("正在导出地图…"));
    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();

    // worker 只碰 job（值拷贝），不持有页面指针：页面销毁也不悬空
    QtConcurrent::run(&m_renderPool, [job]() {
        MapExportComposeInput &in = job->compose;
        if (job->cancel)
        {
            job->error = QObject::tr("已取消");
            job->done.store(true, std::memory_order_release);
            return;
        }
        if (job->hiRes)
        {
            if (job->wholeMap)
            {
                // 整图高清：整存档重渲一遍，边长上限放宽到 8192 换一倍细节
                const auto res = WorldMapRenderer::render(
                    job->savePath, job->dim, job->mode,
                    [job]() { return job->cancel.load(); },
                    [job](int d, int t) {
                        job->doneCount.store(d);
                        job->totalCount.store(t);
                    },
                    nullptr, 0, job->maxSurfaceY, job->seed,
                    WorldMapRenderer::PriorCanvas(), false, 8192);
                if (res.image.isNull() || !res.error.isEmpty())
                {
                    job->error = res.error.isEmpty()
                        ? QObject::tr("渲染不出地图内容")
                        : res.error;
                    job->done.store(true, std::memory_order_release);
                    return;
                }
                in.base = res.image;
                in.minBlockX = qint64(res.minChunkX) * 16;
                in.minBlockZ = qint64(res.minChunkZ) * 16;
                in.bpp = res.blockPerPixel;
            }
            else
            {
                // 视野高清：把视野里的 region 逐块渲成 1:1 瓦片拼起来
                const QRect &rr = job->regionRange;
                if (rr.isNull() || rr.width() <= 0 || rr.height() <= 0)
                {
                    job->error = QObject::tr("导出范围超出地图范围");
                    job->done.store(true, std::memory_order_release);
                    return;
                }
                if (job->exportBlockRange.width() > 8192
                    || job->exportBlockRange.height() > 8192)
                {
                    job->error = QObject::tr("范围过大：高清导出每边最大 8192 方块");
                    job->done.store(true, std::memory_order_release);
                    return;
                }
                QList<QPoint> regions;
                for (int rx = rr.left(); rx <= rr.right(); ++rx)
                    for (int rz = rr.top(); rz <= rr.bottom(); ++rz)
                        regions.append(QPoint(rx, rz));
                const QPoint c = job->centerRegion;
                std::sort(regions.begin(), regions.end(),
                          [c](const QPoint &a, const QPoint &b) {
                              const int da = std::max(std::abs(a.x() - c.x()),
                                                      std::abs(a.y() - c.y()));
                              const int db = std::max(std::abs(b.x() - c.x()),
                                                      std::abs(b.y() - c.y()));
                              return da < db;
                          });
                job->totalCount.store(regions.size());
                const int minX = job->exportBlockRange.left();
                const int minZ = job->exportBlockRange.top();
                QImage stitch(job->exportBlockRange.width(),
                              job->exportBlockRange.height(),
                              QImage::Format_ARGB32);
                if (stitch.isNull())
                {
                    job->error = QObject::tr("导出尺寸过大");
                    job->done.store(true, std::memory_order_release);
                    return;
                }
                stitch.fill(Qt::transparent);
                {
                    QPainter pt(&stitch);
                    int idx = 0;
                    for (const QPoint &r : regions)
                    {
                        if (job->cancel)
                            break;
                        const QImage tile = WorldMapRenderer::renderRegionTile(
                            job->savePath, job->dim, r.x(), r.y(), job->mode,
                            job->maxSurfaceY, job->seed);
                        pt.drawImage(QPoint(r.x() * 512 - minX,
                                            r.y() * 512 - minZ),
                                     tile);
                        job->doneCount.store(++idx);
                    }
                }
                in.base = stitch;
                in.minBlockX = minX;
                in.minBlockZ = minZ;
                in.bpp = 1;
            }
        }
        else
        {
            // 当前画布：整图直接引用画布像素，视野裁一块
            in.base = job->wholeMap
                ? job->canvas
                : job->canvas.copy(job->cropRect);
            in.minBlockX = job->wholeMap
                ? job->canvasMinBlockX
                : job->canvasMinBlockX
                    + qint64(job->cropRect.left()) * job->canvasBpp;
            in.minBlockZ = job->wholeMap
                ? job->canvasMinBlockZ
                : job->canvasMinBlockZ
                    + qint64(job->cropRect.top()) * job->canvasBpp;
            in.bpp = job->canvasBpp;
            if (in.base.isNull())
            {
                job->error = QObject::tr("导出范围无效");
                job->done.store(true, std::memory_order_release);
                return;
            }
        }

        // 结构标记按导出范围现算（跨度上限与画布一致：中心 ±8192 方块）
        if (in.structures && job->hasStructSource
            && !job->exportBlockRange.isNull())
        {
            qint64 minX = job->exportBlockRange.left();
            qint64 minZ = job->exportBlockRange.top();
            qint64 maxX = qint64(job->exportBlockRange.right()) + 1;
            qint64 maxZ = qint64(job->exportBlockRange.bottom()) + 1;
            constexpr qint64 kMaxSpan = 16384;
            const qint64 cx = (minX + maxX) / 2;
            const qint64 cz = (minZ + maxZ) / 2;
            if (maxX - minX > kMaxSpan)
            {
                minX = cx - kMaxSpan / 2;
                maxX = cx + kMaxSpan / 2;
            }
            if (maxZ - minZ > kMaxSpan)
            {
                minZ = cz - kMaxSpan / 2;
                maxZ = cz + kMaxSpan / 2;
            }
            const auto hits = StructureFinder::find(
                job->structSeed, job->structMc, job->structCdim,
                minX, minZ, maxX, maxZ, job->structEnabled);
            in.ann.structures.reserve(hits.size());
            for (const auto &h : hits)
            {
                MapExportAnnotations::StructureMark m;
                m.type = h.structIdx;
                m.x = h.x;
                m.z = h.z;
                m.done = job->structDoneKeys.contains(
                    WorldMapView::doneKey(h.structIdx, h.x, h.z));
                in.ann.structures.append(m);
            }
        }

        const QImage img = MapExportComposer::compose(in);
        if (img.isNull())
        {
            job->error = QObject::tr("地图为空");
            job->done.store(true, std::memory_order_release);
            return;
        }
        job->ok = img.save(job->path, job->png ? "PNG" : "JPG", 90);
        if (!job->ok)
            job->error = job->path;
        job->done.store(true, std::memory_order_release);
    });
}

/** 收取已完成的导出任务：刷新状态栏与导出按钮 */
void WorldMapPage::drainExportJob()
{
    if (!m_exportJob
        || !m_exportJob->done.load(std::memory_order_acquire))
        return;
    const auto job = m_exportJob;
    m_exportJob.reset();
    if (m_exportBtn)
        m_exportBtn->setEnabled(true);
    // 换存档 / 退出时取消的导出不刷状态栏（页面已经给了自己的提示）
    if (job->cancel)
        return;
    if (job->ok)
        m_statusLabel->setText(tr("已导出到 %1").arg(job->path));
    else if (!job->error.isEmpty())
        m_statusLabel->setText(tr("导出失败：%1").arg(job->error));
}

// ═══════════════ 底部「当前群系」（中文名 + 视口中心采样） ═══════════════

void WorldMapPage::setInstancePath(const QString &instancePath)
{
    if (m_instancePath == instancePath)
        return;
    m_instancePath = instancePath;
    // 换实例：清空物品中文名，随群系名一起后台重载
    StructureLoot::clearInstanceItemNames();
    // 换实例：丢弃上个实例的中文群系表，后台重新解析当前实例 lang
    m_biomeNames.zh.clear();
    m_biomeNames.en.clear();
    m_biomeNames.itemsZh.clear();
    m_biomeNames.itemsEn.clear();
    loadBiomeNamesAsync();
}

/** 后台解析当前实例的群系中文名表（读客户端 JAR lang，IO 密集） */
void WorldMapPage::loadBiomeNamesAsync()
{
    const QString instance = m_instancePath;
    if (instance.isEmpty())
    {
        if (m_biomeLabel)
            m_biomeLabel->setText(tr("当前群系：—"));
        return;
    }
    auto job = std::make_shared<BiomeNameJob>();
    m_biomeNameJob = job;
    QtConcurrent::run(&m_structPool, [instance, job]() {
        job->names = BiomeName::loadFromInstance(instance);
        job->done.store(true, std::memory_order_release);
    });
    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
}

/** 后台采样视口中心的当前群系（去重：任务在途则标记待刷新） */
void WorldMapPage::scheduleBiomeRefresh()
{
    // 读不出种子 / 版本的存档无法按种子采样群系 → 显示占位
    if (!m_hasSeed || m_mcVersion == 0 || !m_view)
    {
        if (m_biomeLabel)
            m_biomeLabel->setText(tr("当前群系：—"));
        return;
    }
    if (m_biomeJob)
    {
        m_biomeDirty = true; // 正在算：这轮完成后按最新视口再来一轮
        return;
    }

    const QPoint c = m_view->centerBlock();
    auto job = std::make_shared<BiomeJob>();
    m_biomeJob = job;
    const quint64 seed = m_seed;
    const int mc = m_mcVersion;
    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const int cdim = (dim == WorldMapRenderer::Dimension::Nether) ? -1
                   : (dim == WorldMapRenderer::Dimension::End)    ? 1
                                                                  : 0;
    QtConcurrent::run(&m_structPool, [seed, mc, cdim, c, job]() {
        // 与叠加层采样同一入口：单点网格（step=16 取中心）
        const auto grid = BiomeCatalog::sampleGrid(
            seed, mc, cdim, c.x() - 8, c.y() - 8, c.x() + 8, c.y() + 8, 16);
        if (!grid.ids.isEmpty())
        {
            job->biomeId = grid.ids[grid.ids.size() / 2];
            job->x = c.x();
            job->z = c.y();
        }
        job->done.store(true, std::memory_order_release);
    });
    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
}

/** 收取当前群系查询结果并刷新底部群系标签 */
void WorldMapPage::drainBiomeResult()
{
    if (!m_biomeJob)
        return;
    if (!m_biomeJob->done.load(std::memory_order_acquire))
        return;
    const auto job = m_biomeJob;
    m_biomeJob.reset();

    if (m_biomeLabel)
    {
        if (job->biomeId < 0)
        {
            m_biomeLabel->setText(tr("当前群系：—"));
        }
        else
        {
            const QString name = BiomeName::nameForId(
                m_mcVersion, job->biomeId, m_biomeNames);
            m_biomeLabel->setText(tr("当前群系：%1")
                                      .arg(name.isEmpty()
                                               ? QString::number(job->biomeId)
                                               : name));
        }
    }
    if (m_biomeDirty)
    {
        m_biomeDirty = false;
        scheduleBiomeRefresh(); // 拿最新视口再算一轮
    }
}

// ═══════════════ 内容浏览弹窗（结构 + 群系列表 / 搜索 / 高亮跳转） ═══════════════

namespace {

/** 弹窗列表行：左侧图标 + 名称 + 右侧「高亮跳转」小按钮 */
struct PopupRow
{
    QWidget *row = nullptr;   ///< 行容器：只负责行间分隔线
    QWidget *box = nullptr;   ///< 选中胶囊：同时包住名称与右侧定位按钮
    QPushButton *toggle = nullptr;  ///< 图标 + 名称，可勾选（决定是否在地图上显示）
    QPushButton *highlight = nullptr; ///< 高亮并跳转到最近一处
};

/**
 * 造一行内容条目。icon 点击 / 名称点击 = 勾选切换；右侧高亮按钮独立。
 * parent 为列表容器（ QListWidget 的 viewport 或 itemWidget 宿主）。
 */
PopupRow makePopupRow(QWidget *parent, const QPixmap &icon, const QString &name,
                      bool checked, bool enabled,
                      const QString &highlightTip)
{
    PopupRow r;
    r.row = new QWidget(parent);
    r.row->setObjectName(QStringLiteral("worldMapPopupRow"));
    // QSS 的 border-bottom 要生效：开样式背景
    r.row->setAttribute(Qt::WA_StyledBackground, true);
    auto *rowLay = new QHBoxLayout(r.row);
    // 选中胶囊与行边界只留很小距离，让勾选态看着占满整行
    rowLay->setContentsMargins(3, 3, 3, 3);
    rowLay->setSpacing(0);

    // 选中胶囊：勾选 / 悬停底色画在这一层，右侧定位按钮也被它包住
    r.box = new QWidget(r.row);
    r.box->setObjectName(QStringLiteral("worldMapPopupRowBox"));
    r.box->setAttribute(Qt::WA_StyledBackground, true);
    r.box->setAttribute(Qt::WA_Hover, true);
    r.box->setProperty("checked", checked);
    r.box->setProperty("supported", enabled);
    auto *lay = new QHBoxLayout(r.box);
    lay->setContentsMargins(6, 0, 4, 0);
    lay->setSpacing(6);
    rowLay->addWidget(r.box);

    r.toggle = new QPushButton(r.box);
    r.toggle->setObjectName(QStringLiteral("worldMapPopupToggle"));
    r.toggle->setCheckable(true);
    r.toggle->setChecked(checked);
    r.toggle->setEnabled(enabled);
    r.toggle->setCursor(Qt::PointingHandCursor);
    r.toggle->setIcon(icon);
    r.toggle->setIconSize(QSize(18, 18));
    r.toggle->setText(name);
    r.toggle->setToolTip(name);
    lay->addWidget(r.toggle, 1);

    r.highlight = new QPushButton(r.box);
    r.highlight->setObjectName(QStringLiteral("worldMapPopupHighlight"));
    r.highlight->setFixedSize(28, 28);
    r.highlight->setCursor(Qt::PointingHandCursor);
    r.highlight->setEnabled(enabled);
    r.highlight->setToolTip(highlightTip);
    r.highlight->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/pin_filled.svg"),
        ThemeManager::instance()->currentThemeColor(), 14));
    r.highlight->setIconSize(QSize(14, 14));
    lay->addWidget(r.highlight);

    // 勾选态由行内胶囊承载：切换时刷新动态属性，样式表据此换底色
    QObject::connect(r.toggle, &QPushButton::toggled, r.box,
                     [box = r.box](bool on) {
                         box->setProperty("checked", on);
                         box->style()->unpolish(box);
                         box->style()->polish(box);
                         box->update();
                     });

    return r;
}

} // namespace

void WorldMapPage::onExpandToggled(bool on)
{
    if (!on)
    {
        if (m_contentPopup)
            m_contentPopup->hide();
        return;
    }
    if (!m_contentPopup)
    {
        // 居中弹窗：跟随页面生命周期，非模态（点地图仍可拖拽 / 缩放）
        m_contentPopup = new QWidget(this);
        m_contentPopup->setObjectName(QStringLiteral("worldMapContentPopup"));
        m_contentPopup->setAttribute(Qt::WA_StyledBackground, true);
        m_contentPopup->setMinimumSize(UiMetrics::fitToScreen(this, QSize(560, 440)));
        m_contentPopup->resize(UiMetrics::fitToScreen(this, QSize(760, 560)));
        // 柔和投影：让弹窗浮在地图上方，层次一眼可辨
        auto *shadow = new QGraphicsDropShadowEffect(m_contentPopup);
        shadow->setBlurRadius(36);
        shadow->setOffset(0, 10);
        const bool darkPopup = ThemeManager::instance()
            && ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
        shadow->setColor(QColor(0, 0, 0, darkPopup ? 140 : 55));
        m_contentPopup->setGraphicsEffect(shadow);

        // 点弹窗外关闭：过滤应用级鼠标按下事件（弹窗可见时才生效）
        QApplication::instance()->installEventFilter(this);

        auto *lay = new QVBoxLayout(m_contentPopup);
        lay->setContentsMargins(18, 16, 18, 16);
        lay->setSpacing(12);

        // —— 顶行：搜索框 + 坐标跳转 + 关闭按钮 ——
        auto *topRow = new QHBoxLayout;
        topRow->setSpacing(6);
        m_popupSearch = new QLineEdit(m_contentPopup);
        m_popupSearch->setObjectName(QStringLiteral("worldMapPopupSearch"));
        m_popupSearch->setPlaceholderText(tr("搜索结构、群系或矿物…"));
        m_popupSearch->setClearButtonEnabled(true);
        // 左侧放大镜图标
        m_popupSearch->addAction(IconHelper::loadColoredIcon(
                                     QStringLiteral(":/Images/Icons/search.svg"),
                                     ThemeManager::instance()->currentThemeColor(),
                                     14),
                                 QLineEdit::LeadingPosition);
        topRow->addWidget(m_popupSearch, 1);
        connect(m_popupSearch, &QLineEdit::textChanged,
                this, &WorldMapPage::onPopupSearchChanged);

        // —— 坐标跳转（原顶部工具栏定位组，已移至搜索框右侧） ——
        auto *gotoLabel = new QLabel(tr("坐标跳转"), m_contentPopup);
        gotoLabel->setObjectName(QStringLiteral("worldMapPopupColTitle"));
        topRow->addWidget(gotoLabel);

        m_gotoX = new QLineEdit(m_contentPopup);
        m_gotoX->setObjectName("worldMapCoordEdit");
        m_gotoX->setPlaceholderText(tr("X"));
        m_gotoX->setToolTip(tr("要跳转到的方块坐标"));
        m_gotoX->setValidator(new QIntValidator(-30000000, 30000000, m_gotoX));
        m_gotoX->setFixedSize(52, 26);
        topRow->addWidget(m_gotoX);

        m_gotoZ = new QLineEdit(m_contentPopup);
        m_gotoZ->setObjectName("worldMapCoordEdit");
        m_gotoZ->setPlaceholderText(tr("Z"));
        m_gotoZ->setToolTip(tr("要跳转到的方块坐标"));
        m_gotoZ->setValidator(new QIntValidator(-30000000, 30000000, m_gotoZ));
        m_gotoZ->setFixedSize(52, 26);
        topRow->addWidget(m_gotoZ);

        m_gotoBtn = new QPushButton(tr("跳转"), m_contentPopup);
        m_gotoBtn->setObjectName(QStringLiteral("worldMapGroupBtn"));
        m_gotoBtn->setCursor(Qt::PointingHandCursor);
        m_gotoBtn->setFixedHeight(26);
        m_gotoBtn->setToolTip(tr("把视图中心移动到该坐标（回车）"));
        topRow->addWidget(m_gotoBtn);

        connect(m_gotoBtn, &QPushButton::clicked, this, &WorldMapPage::onGotoClicked);
        connect(m_gotoX, &QLineEdit::returnPressed, this, &WorldMapPage::onGotoClicked);
        connect(m_gotoZ, &QLineEdit::returnPressed, this, &WorldMapPage::onGotoClicked);

        auto *closeBtn = new QPushButton(QStringLiteral("×"), m_contentPopup);
        closeBtn->setObjectName(QStringLiteral("worldMapPopupClose"));
        closeBtn->setFixedSize(28, 28);
        closeBtn->setCursor(Qt::PointingHandCursor);
        closeBtn->setToolTip(tr("关闭（Esc）"));
        connect(closeBtn, &QPushButton::clicked,
                this, &WorldMapPage::closeContentPopup);
        topRow->addWidget(closeBtn);
        lay->addLayout(topRow);

        // —— 下方三列：左结构、中群系、右矿物（各带全选 / 清空） ——
        auto *cols = new QHBoxLayout;
        cols->setSpacing(12);

        auto makeListColumn = [&](const QString &title, QListWidget **listOut,
                                  const char *allName, const char *clearName,
                                  const QString &allTip,
                                  const QString &clearTip,
                                  std::function<void(bool)> bulk) {
            auto *col = new QWidget(m_contentPopup);
            auto *colLay = new QVBoxLayout(col);
            colLay->setContentsMargins(0, 0, 0, 0);
            colLay->setSpacing(6);
            auto *label = new QLabel(title, col);
            label->setObjectName(QStringLiteral("worldMapPopupColTitle"));
            colLay->addWidget(label);
            auto *list = new QListWidget(col);
            list->setObjectName(QStringLiteral("worldMapPopupList"));
            list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            list->setSelectionMode(QListWidget::NoSelection);
            list->setFocusPolicy(Qt::NoFocus);
            colLay->addWidget(list, 1);
            *listOut = list;

            // 列表下方：全选 / 清空
            auto *btnRow = new QHBoxLayout;
            btnRow->setSpacing(6);
            auto *allBtn = new QPushButton(tr("全选"), col);
            allBtn->setObjectName(QString::fromLatin1(allName));
            allBtn->setCursor(Qt::PointingHandCursor);
            allBtn->setToolTip(allTip);
            connect(allBtn, &QPushButton::clicked, this, [bulk]() {
                bulk(true);
            });
            btnRow->addWidget(allBtn);
            auto *clrBtn = new QPushButton(tr("清空"), col);
            clrBtn->setObjectName(QString::fromLatin1(clearName));
            clrBtn->setCursor(Qt::PointingHandCursor);
            clrBtn->setToolTip(clearTip);
            connect(clrBtn, &QPushButton::clicked, this, [bulk]() {
                bulk(false);
            });
            btnRow->addWidget(clrBtn);
            btnRow->addStretch(1);
            colLay->addLayout(btnRow);

            return col;
        };

        QWidget *structCol = makeListColumn(
            tr("结构"), &m_structList,
            "worldMapPopupStructAll", "worldMapPopupStructClear",
            tr("勾选全部结构（与第二行开关同步）"),
            tr("取消勾选全部结构"),
            [this](bool on2) { setAllStructures(on2); });
        cols->addWidget(structCol, 1);
        QWidget *biomeCol = makeListColumn(
            tr("群系"), &m_biomeList,
            "worldMapPopupBiomeAll", "worldMapPopupBiomeClear",
            tr("勾选当前列表中的全部群系"),
            tr("取消勾选全部群系"),
            [this](bool on2) { setAllBiomes(on2); });
        cols->addWidget(biomeCol, 1);

        QWidget *oreCol = makeListColumn(
            tr("矿物"), &m_oreList,
            "worldMapPopupOreAll", "worldMapPopupOreClear",
            tr("勾选当前列表中的全部矿物"),
            tr("取消勾选全部矿物"),
            [this](bool on2) { setAllOres(on2); });
        // 矿物列多一行提示：扫描有缩放下限，勾选后先讲清楚要放大才有效果
        m_oreHint = new QLabel(tr("选中后需放大到 100% 以上才会扫描"), oreCol);
        m_oreHint->setObjectName(QStringLiteral("worldMapPopupOreHint"));
        m_oreHint->setWordWrap(true);
        oreCol->layout()->addWidget(m_oreHint);
        cols->addWidget(oreCol, 1);
        lay->addLayout(cols, 1);

        auto *hint = new QLabel(
            tr("勾选 = 在地图上显示（群系 / 矿物默认不显示）；右侧按钮 = 高亮并跳转到离视角最近的一处"),
            m_contentPopup);
        hint->setObjectName(QStringLiteral("worldMapPopupHint"));
        lay->addWidget(hint);
    }

    // 三列（结构 / 群系 / 矿物）比两列占地方：宽裕时给到 960，
    // 窗口/画布窄时按可用宽度收窄（下限 560，保证三列都还能看清名称）
    {
        const int availW = m_stack ? m_stack->width() - 28 : 960;
        const int availH = m_stack ? m_stack->height() - 28 : 560;
        const int popupW = qBound(560, qMin(960, availW), 1200);
        const int popupH = qBound(420, availH, 620);
        m_contentPopup->setMinimumSize(qMin(560, popupW), qMin(420, popupH));
        m_contentPopup->resize(popupW, popupH);
    }

    rebuildPopupLists();

    // 居中于地图画布（不是整个窗口 —— 顶部工具栏不遮挡弹窗）
    if (m_stack)
    {
        const QPoint center = m_stack->mapTo(this, m_stack->rect().center());
        m_contentPopup->move(center - QPoint(m_contentPopup->width() / 2,
                                             m_contentPopup->height() / 2));
    }
    m_contentPopup->show();
    m_contentPopup->raise();
    m_popupSearch->setFocus();
}

void WorldMapPage::closeContentPopup()
{
    if (m_contentPopup)
        m_contentPopup->hide();
    if (m_expandBtn && m_expandBtn->isChecked())
    {
        const QSignalBlocker blocker(m_expandBtn);
        m_expandBtn->setChecked(false);
    }
}

void WorldMapPage::setAllStructures(bool on)
{
    for (int i = 0; i < m_structBtns.size(); ++i)
    {
        const QSignalBlocker b(m_structBtns[i]); // 阻止逐个 toggled 反复重算
        m_structBtns[i]->setChecked(on);
        if (i < m_structEnabled.size())
            m_structEnabled[i] = on;
    }
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists();
    startStructRefresh();
}

void WorldMapPage::setAllBiomes(bool on)
{
    // 作用于弹窗当前列表的可见行（按维度过滤后的群系）
    for (int idx : std::as_const(m_biomeVisible))
    {
        if (idx >= 0 && idx < m_biomeEnabled.size())
            m_biomeEnabled[idx] = on;
    }
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists();
    // 与 onPopupBiomeToggled 收尾逻辑一致
    if (!std::any_of(m_biomeEnabled.cbegin(), m_biomeEnabled.cend(),
                     [](bool b) { return b; }))
    {
        m_biomeGrid = BiomeCatalog::SampleGrid();
        m_biomeOverlay = QImage();
        if (m_view)
            m_view->setBiomeOverlay(nullptr, 0, 0, 64);
    }
    else if (m_biomeGrid.ids.isEmpty())
    {
        startStructRefresh(); // 从全清空重新勾选：需要重采网格
    }
    else
    {
        rebuildBiomeOverlay();
    }
}

void WorldMapPage::rebuildPopupLists()
{
    if (!m_structList || !m_biomeList || !m_oreList)
        return;
    const QString filter = m_popupSearch ? m_popupSearch->text().trimmed()
                                         : QString();

    // —— 结构列 ——
    const auto &sdefs = StructureFinder::allStructures();
    m_structList->clear();
    for (int i = 0; i < sdefs.size(); ++i)
    {
        const auto &d = sdefs[i];
        const QString name = QString::fromUtf8(d.displayName);
        if (!filter.isEmpty()
            && !name.contains(filter, Qt::CaseInsensitive)
            && !QLatin1String(d.key).contains(filter, Qt::CaseInsensitive))
            continue;
        const bool supported = d.type != StructureFinder::kUnsupportedType;
        const bool checked = i < m_structEnabled.size() && m_structEnabled[i];
        auto *item = new QListWidgetItem(m_structList);
        item->setData(Qt::UserRole, i);
        item->setSizeHint(QSize(0, 48));
        PopupRow row = makePopupRow(
            m_structList->viewport(),
            StructureIcons::pixmap(
                i, QLatin1String(d.key),
                QString(QChar::fromLatin1(d.displayName[0])),
                QLatin1String(d.wikiTitle), QLatin1String(d.itemTitle),
                QLatin1String(d.envSprite), 16),
            name, checked, supported,
            supported ? tr("高亮并跳转到离视角最近的%1").arg(name)
                      : tr("%1 暂不支持定位").arg(name));
        m_structList->setItemWidget(item, row.row);
        connect(row.toggle, &QPushButton::toggled, this, [this, i](bool on) {
            onPopupStructToggled(i, on);
        });
        connect(row.highlight, &QPushButton::clicked, this, [this, i]() {
            highlightStructureType(i);
        });
    }

    // —— 群系列（按当前维度过滤） ——
    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const int cdim = (dim == WorldMapRenderer::Dimension::Nether) ? -1
                   : (dim == WorldMapRenderer::Dimension::End)    ? 1
                                                                  : 0;
    const auto &bdefs = BiomeCatalog::allBiomes();
    m_biomeVisible.clear();
    m_biomeList->clear();
    for (int i = 0; i < bdefs.size(); ++i)
    {
        const auto &d = bdefs[i];
        if (d.dim != cdim)
            continue;
        const QString name = QString::fromUtf8(d.displayName);
        if (!filter.isEmpty()
            && !name.contains(filter, Qt::CaseInsensitive)
            && !QLatin1String(d.key).contains(filter, Qt::CaseInsensitive))
            continue;
        m_biomeVisible.append(i);
        auto *item = new QListWidgetItem(m_biomeList);
        item->setData(Qt::UserRole, m_biomeVisible.size() - 1);
        item->setSizeHint(QSize(0, 48));
        // 群系图标：Wiki pageimages 主图（key 前缀 biome_ 与结构缓存隔离）
        const bool checked = i < m_biomeEnabled.size() && m_biomeEnabled[i];
        PopupRow row = makePopupRow(
            m_biomeList->viewport(),
            StructureIcons::pixmap(
                2000 + i, QStringLiteral("biome_") + QLatin1String(d.key),
                QString(QChar::fromLatin1(d.displayName[0])),
                QLatin1String(d.wikiTitle), QString(), QString(), 16),
            name, checked, true,
            tr("高亮并跳转到离视角最近的%1").arg(name));
        m_biomeList->setItemWidget(item, row.row);
        const int biomeIdx = i;
        connect(row.toggle, &QPushButton::toggled, this,
                [this, biomeIdx](bool on) { onPopupBiomeToggled(biomeIdx, on); });
        connect(row.highlight, &QPushButton::clicked, this, [this, biomeIdx]() {
            highlightBiome(biomeIdx);
        });
    }

    // —— 矿物列（同样按当前维度过滤：下界只有下界矿物，末地没有） ——
    const auto &odefs = OreFinder::allOres();
    m_oreVisible.clear();
    m_oreList->clear();
    for (int i = 0; i < odefs.size(); ++i)
    {
        const auto &d = odefs[i];
        if (d.dim != cdim)
            continue;
        const QString name = QString::fromUtf8(d.displayName);
        if (!filter.isEmpty()
            && !name.contains(filter, Qt::CaseInsensitive)
            && !QLatin1String(d.key).contains(filter, Qt::CaseInsensitive))
            continue;
        m_oreVisible.append(i);
        auto *item = new QListWidgetItem(m_oreList);
        item->setData(Qt::UserRole, m_oreVisible.size() - 1);
        item->setSizeHint(QSize(0, 48));
        const bool checked = i < m_oreEnabled.size() && m_oreEnabled[i];
        // 矿物图标：Wiki pageimages 主图（key 前缀 ore_ 与结构 / 群系缓存隔离）
        PopupRow row = makePopupRow(
            m_oreList->viewport(),
            oreIconPixmap(i, 16),
            name, checked, true,
            tr("在地图上标出该矿物（需放大到 100% 以上才会扫描）"));
        m_oreList->setItemWidget(item, row.row);
        const int oreIdx = i;
        connect(row.toggle, &QPushButton::toggled, this,
                [this, oreIdx](bool on) { onPopupOreToggled(oreIdx, on); });
        // 矿物没有「跳转定位」：点高亮按钮等于把这一行选中 / 取消，省得再找勾选框
        connect(row.highlight, &QPushButton::clicked, this, [this, oreIdx, row]() {
            const bool on = !(oreIdx < m_oreEnabled.size() && m_oreEnabled.at(oreIdx));
            const QSignalBlocker blocker(row.toggle);
            row.toggle->setChecked(on);
            onPopupOreToggled(oreIdx, on);
        });
    }

    // 矿物列提示：该维度没有矿物时直说，别让用户以为勾了没反应
    if (m_oreHint)
    {
        if (m_oreVisible.isEmpty())
            m_oreHint->setText(tr("该维度没有可扫描的矿物"));
        else if (anyOreChecked(m_oreEnabled) && m_view && m_view->hasImage()
                 && m_view->blockScreenSize() < kOreMinBlockPx)
            m_oreHint->setText(tr("已选矿物：请放大到 100% 以上，放大后自动扫描"));
        else
            m_oreHint->setText(tr("选中后需放大到 100% 以上才会扫描"));
    }
}

/* ─────────────── 矿物扫描（弹窗矿物列） ─────────────── */

void WorldMapPage::onPopupOreToggled(int idx, bool on)
{
    if (idx < 0 || idx >= m_oreEnabled.size())
        return;
    if (m_oreEnabled[idx] == on)
        return;
    m_oreEnabled[idx] = on;

    if (!anyOreChecked(m_oreEnabled))
    {
        // 全不选：收起点位并清掉提示
        if (m_view)
            m_view->clearOreMarkers();
        m_oreText.clear();
        if (m_oreHint)
            m_oreHint->setText(tr("选中后需放大到 100% 以上才会扫描"));
        updateStatusLabel();
        return;
    }

    // 刚勾选就先把话说在前面：缩得不够大时扫了也看不见，这里直接提示
    if (m_view && m_view->hasImage()
        && m_view->blockScreenSize() < kOreMinBlockPx)
    {
        if (m_oreHint)
            m_oreHint->setText(
                tr("已选矿物：请放大到 100% 以上，放大后自动扫描并标出位置"));
    }
    else if (m_oreHint)
    {
        m_oreHint->setText(tr("正在扫描当前视野内的矿物…"));
    }

    if (m_oreTimer)
        m_oreTimer->start();
}

void WorldMapPage::setAllOres(bool on)
{
    // 作用于弹窗当前列表的可见行（按维度过滤后的矿物）
    for (int idx : std::as_const(m_oreVisible))
    {
        if (idx >= 0 && idx < m_oreEnabled.size())
            m_oreEnabled[idx] = on;
    }
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists();
    if (!on || !anyOreChecked(m_oreEnabled))
    {
        if (m_view)
            m_view->clearOreMarkers();
        m_oreText.clear();
        if (m_oreHint)
            m_oreHint->setText(tr("选中后需放大到 100% 以上才会扫描"));
        updateStatusLabel();
        return;
    }
    if (m_oreTimer)
        m_oreTimer->start();
}

void WorldMapPage::scheduleOreScan()
{
    if (!m_view || !m_view->hasImage())
        return;
    if (m_3dOn)
        return; // 立体模式不扫矿物点（那是俯视图的标注）

    if (!anyOreChecked(m_oreEnabled))
    {
        m_oreBusy = false;
        m_view->clearOreMarkers();
        m_oreText.clear();
        updateStatusLabel();
        return;
    }

    // 缩放下限：一个矿物点不到 1 像素时扫了也看不出位置，先请用户放大
    if (m_view->blockScreenSize() < kOreMinBlockPx)
    {
        m_oreBusy = false;
        m_view->clearOreMarkers();
        m_oreText = tr("需放大到 100% 以上才会扫描矿物");
        if (m_oreHint && m_contentPopup && m_contentPopup->isVisible())
            m_oreHint->setText(tr("已选矿物：请放大到 100% 以上，放大后自动扫描"));
        updateStatusLabel();
        return;
    }

    // 在途任务先收：按区块记账，扫完一批就立刻把矿点并进去（边扫边显示）
    if (m_oreJob && m_oreJob->done.load(std::memory_order_acquire))
    {
        const auto job = m_oreJob;
        m_oreJob.reset();
        QHash<QPoint, QVector<OreFinder::Hit>> byChunk;
        for (const OreFinder::Hit &h : job->hits)
        {
            if (h.index < 0)
                continue;
            byChunk[QPoint(floorDiv(h.x, 16), floorDiv(h.z, 16))].append(h);
        }
        for (const QPoint &ch : job->chunks)
        {
            if (!m_oreScanned.contains(ch))
                m_oreScanned.insert(ch);
            auto it = byChunk.constFind(ch);
            if (it != byChunk.cend())
                m_oreHits.insert(ch, it.value());
            m_oreHitOrder.removeAll(ch);
            m_oreHitOrder.append(ch);
        }
        // LRU：缓存太大反而占内存，先丢最旧的区块
        while (m_oreHitOrder.size() > kOreCacheChunks)
        {
            const QPoint old = m_oreHitOrder.takeFirst();
            m_oreHits.remove(old);
            m_oreScanned.remove(old);
        }
        rebuildOreMarkers();
    }
    if (m_oreJob)
        return; // 还在扫一批：等它回来再继续

    // 待扫区块 = 可见方块范围 ∩ 画布范围，按区块切分后由近及远排队
    QRect cr = m_view->visibleBlockRange();
    const QRect ir = m_view->imageBlockRange();
    if (!ir.isNull())
        cr &= ir;
    if (cr.isNull() || cr.width() <= 0 || cr.height() <= 0)
    {
        m_oreBusy = false;
        return;
    }

    const QPoint cc = m_view->centerChunk();
    const int cx0 = floorDiv(cr.left(), 16);
    const int cx1 = floorDiv(cr.right(), 16);
    const int cz0 = floorDiv(cr.top(), 16);
    const int cz1 = floorDiv(cr.bottom(), 16);

    QList<QPoint> pending;
    pending.reserve((cx1 - cx0 + 1) * (cz1 - cz0 + 1));
    for (int cz = cz0; cz <= cz1; ++cz)
        for (int cx = cx0; cx <= cx1; ++cx)
        {
            const QPoint key(cx, cz);
            if (!m_oreScanned.contains(key))
                pending.append(key);
        }
    if (pending.isEmpty())
    {
        // 可见区块都扫过了：刷新一遍点位（勾选集变化后也靠这里对齐）
        m_oreBusy = false;
        rebuildOreMarkers();
        return;
    }

    // 先近后远：一屏内几千个区块按到视角中心的距离排队，每轮只交一批
    std::sort(pending.begin(), pending.end(), [cc](const QPoint &a, const QPoint &b) {
        const int da = qMax(qAbs(a.x() - cc.x()), qAbs(a.y() - cc.y()));
        const int db = qMax(qAbs(b.x() - cc.x()), qAbs(b.y() - cc.y()));
        if (da != db)
            return da < db;
        return a.y() != b.y() ? a.y() < b.y() : a.x() < b.x();
    });

    // 同一 region 内凑一批：一个 .mca 只打开一次，扫的是区块而不是整块 region
    const QPoint reg(floorDiv(pending.first().x(), 32), floorDiv(pending.first().y(), 32));
    QVector<QPoint> batch;
    batch.reserve(kOreChunksPerJob);
    for (const QPoint &p : pending)
    {
        if (floorDiv(p.x(), 32) != reg.x() || floorDiv(p.y(), 32) != reg.y())
            continue;
        batch.append(p);
        if (batch.size() >= kOreChunksPerJob)
            break;
    }
    if (batch.isEmpty())
        return;

    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const QString savePath = m_savePath;
    auto job = std::make_shared<OreScanJob>();
    job->chunks = batch;
    m_oreJob = job;
    m_oreBusy = true;
    QtConcurrent::run(&m_orePool, [savePath, dim, batch, job]() {
        job->hits = OreFinder::scanChunks(savePath, dim, batch);
        job->done.store(true, std::memory_order_release);
    });

    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
}

void WorldMapPage::drainOreScan()
{
    if (m_oreJob && m_oreJob->done.load(std::memory_order_acquire))
        scheduleOreScan(); // 统一在调度里收结果 + 接着排下一块
}

/**
 * 矿点验证（信息窗「验证是否存在」）：后台重读该矿点所在区块，
 * 比对存档里这个坐标现在是不是还是这种矿石——玩家在游戏里挖掉矿石后
 * 存档变了，但地图的扫描缓存不知道，靠这一步把两边对齐。
 */
void WorldMapPage::startOreVerify(qint64 x, int y, qint64 z, int ore)
{
    if (m_savePath.isEmpty())
        return;
    if (ore < 0 || ore >= OreFinder::allOres().size())
        return;
    if (m_oreVerifyJob)
    {
        NotificationManager::showInfo(this, tr("已有矿物验证在进行中，请稍候"));
        return;
    }

    auto job = std::make_shared<OreVerifyJob>();
    job->chunk = QPoint(floorDiv(int(x), 16), floorDiv(int(z), 16));
    job->x = x;
    job->y = y;
    job->z = z;
    job->ore = ore;
    job->doneKey = WorldMapView::doneKey(
        WorldMapView::kOreDoneTypeBase + ore, x, z);
    m_oreVerifyJob = job;

    const QString savePath = m_savePath;
    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const QPoint chunk = job->chunk;
    QtConcurrent::run(&m_orePool, [savePath, dim, chunk, job]() {
        job->hits = OreFinder::scanChunk(savePath, dim, chunk.x(), chunk.y());
        job->done.store(true, std::memory_order_release);
    });

    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
}

/** 收取矿点验证结果：确认还在就提示，确认被挖掉就自动标记完成 */
void WorldMapPage::drainOreVerify()
{
    if (!m_oreVerifyJob || !m_oreVerifyJob->done.load(std::memory_order_acquire))
        return;
    const auto job = m_oreVerifyJob;
    m_oreVerifyJob.reset();

    // 该区块的最新扫描结果并入缓存（和 scheduleOreScan 收结果同一套记账）：
    // 被挖掉的矿点不用等下次重扫，立刻就从画布上消失
    QHash<QPoint, QVector<OreFinder::Hit>> byChunk;
    for (const OreFinder::Hit &h : job->hits)
    {
        if (h.index < 0)
            continue;
        byChunk[QPoint(floorDiv(h.x, 16), floorDiv(h.z, 16))].append(h);
    }
    const QPoint ch = job->chunk;
    if (!m_oreScanned.contains(ch))
        m_oreScanned.insert(ch);
    auto it = byChunk.constFind(ch);
    if (it != byChunk.cend())
        m_oreHits.insert(ch, it.value());
    else
        m_oreHits.remove(ch);
    m_oreHitOrder.removeAll(ch);
    m_oreHitOrder.append(ch);
    rebuildOreMarkers();

    const bool exists = std::any_of(
        job->hits.cbegin(), job->hits.cend(),
        [job](const OreFinder::Hit &h) {
            return h.index == job->ore && h.x == int(job->x)
                && h.y == job->y && h.z == int(job->z);
        });
    if (exists)
    {
        NotificationManager::showSuccess(this, tr("验证完成：该矿物仍在存档中"));
        return;
    }

    // 存档里已经没有这块矿石：自动标记为完成（画布同步压暗）
    m_structDone.insert(job->doneKey);
    persistStructDone();
    if (m_view)
    {
        m_view->setDoneStructures(m_structDone);
        m_view->update();
    }
    NotificationManager::showInfo(this,
        tr("该矿物已不在存档中，已自动标记为完成"));
}

void WorldMapPage::rebuildOreMarkers()
{
    if (!m_view)
        return;

    QVector<WorldMapView::OreMarker> markers;
    const bool anySelected = anyOreChecked(m_oreEnabled);
    const bool zoomOk = m_view->hasImage()
                     && m_view->blockScreenSize() >= kOreMinBlockPx;

    if (anySelected && zoomOk)
    {
        for (auto it = m_oreHits.cbegin(); it != m_oreHits.cend(); ++it)
        {
            for (const OreFinder::Hit &h : it.value())
            {
                if (h.index < 0 || h.index >= m_oreEnabled.size())
                    continue;
                if (!m_oreEnabled.at(h.index))
                    continue;
                WorldMapView::OreMarker m;
                m.x = h.x;
                m.y = h.y;
                m.z = h.z;
                m.ore = h.index;
                markers.append(m);
            }
        }
        // 画布按 ore 升序合并同色绘制：排序一次，paintEvent 里少切上百次画刷
        std::sort(markers.begin(), markers.end(),
                  [](const WorldMapView::OreMarker &a,
                     const WorldMapView::OreMarker &b) {
                      return a.ore != b.ore ? a.ore < b.ore : a.x < b.x;
                  });
    }

    m_view->setOreMarkers(markers);

    if (!anySelected)
        m_oreText.clear();
    else if (!zoomOk)
        m_oreText = tr("需放大到 100% 以上才会扫描矿物");
    else if (m_oreBusy)
        m_oreText = tr("矿物 %1 处 · 扫描中（已扫 %2 个区块）")
                        .arg(markers.size()).arg(m_oreScanned.size());
    else if (markers.isEmpty())
        m_oreText = tr("当前视野内没扫到所选矿物");
    else
        m_oreText = tr("矿物 %1 处（放大后更准）").arg(markers.size());
    updateStatusLabel();
}

/**
 * 丢掉矿物扫描的一切状态（换存档 / 换维度 / 复位时调用）。
 * 在途任务只作废结果不打断线程：等它 done 后由 drainOreScan 收走，
 * 但 m_oreScanned 已清空，坐标不会再进缓存。
 */
void WorldMapPage::clearOreState()
{
    m_oreHits.clear();
    m_oreHitOrder.clear();
    m_oreScanned.clear();
    m_oreJob.reset();
    m_oreVerifyJob.reset(); // 在途的矿点验证一并作废（换存档/换维度后坐标失效）
    m_oreBusy = false;
    m_oreText.clear();
    if (m_view)
        m_view->clearOreMarkers();
}

void WorldMapPage::onPopupSearchChanged(const QString &)
{
    if (!m_popupSearchTimer)
    {
        m_popupSearchTimer = new QTimer(this);
        m_popupSearchTimer->setSingleShot(true);
        m_popupSearchTimer->setInterval(150);
        connect(m_popupSearchTimer, &QTimer::timeout, this, [this]() {
            if (m_contentPopup && m_contentPopup->isVisible())
                rebuildPopupLists();
        });
    }
    // 连续输入只在停顿后重建一次，避免每个字符都销毁重建几百个行控件
    m_popupSearchTimer->start();
}

void WorldMapPage::onPopupStructToggled(int idx, bool on)
{
    if (idx < 0 || idx >= m_structEnabled.size())
        return;
    if (m_structEnabled[idx] == on)
        return;
    m_structEnabled[idx] = on;
    // 与第二行开关按钮双向同步（阻断信号避免回环）
    if (idx < m_structBtns.size())
    {
        const QSignalBlocker blocker(m_structBtns[idx]);
        m_structBtns[idx]->setChecked(on);
    }
    startStructRefresh();
}

void WorldMapPage::onPopupBiomeToggled(int idx, bool on)
{
    if (idx < 0 || idx >= m_biomeEnabled.size())
        return;
    if (m_biomeEnabled[idx] == on)
        return;
    m_biomeEnabled[idx] = on;
    // 勾选变化只需按已采样的网格重建叠加层（不用重算群系）
    rebuildBiomeOverlay();
    // 一个都没选时顺手把网格丢掉，下次全选再采
    if (!std::any_of(m_biomeEnabled.cbegin(), m_biomeEnabled.cend(),
                     [](bool b) { return b; }))
    {
        m_biomeGrid = BiomeCatalog::SampleGrid();
        m_biomeOverlay = QImage();
        if (m_view)
            m_view->setBiomeOverlay(nullptr, 0, 0, 64);
    }
    else if (m_biomeGrid.ids.isEmpty())
    {
        startStructRefresh(); // 从全清空重新勾选：需要重采网格
    }
}

void WorldMapPage::rebuildBiomeOverlay()
{
    if (!m_view)
        return;
    if (m_biomeGrid.ids.isEmpty() || m_biomeGrid.nx <= 0 || m_biomeGrid.nz <= 0)
    {
        m_biomeOverlay = QImage();
        m_view->setBiomeOverlay(nullptr, 0, 0, 64);
        return;
    }

    const auto &bdefs = BiomeCatalog::allBiomes();
    // id → 颜色 / 是否选中 的快速查表
    QHash<int, QColor> colorOf;
    for (int i = 0; i < bdefs.size() && i < m_biomeEnabled.size(); ++i)
    {
        if (!m_biomeEnabled[i])
            continue;
        colorOf.insert(bdefs[i].id, bdefs[i].color);
    }

    QImage img(m_biomeGrid.nx, m_biomeGrid.nz, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    for (int j = 0; j < m_biomeGrid.nz; ++j)
    {
        for (int i = 0; i < m_biomeGrid.nx; ++i)
        {
            const int id = m_biomeGrid.ids[j * m_biomeGrid.nx + i];
            const auto it = colorOf.constFind(id);
            if (it == colorOf.constEnd())
                continue;
            QColor c = it.value();
            c.setAlpha(160);
            img.setPixelColor(i, j, c);
        }
    }
    m_biomeOverlay = img;
    m_view->setBiomeOverlay(&m_biomeOverlay, m_biomeGrid.minX,
                            m_biomeGrid.minZ, m_biomeGrid.step);
}

int WorldMapPage::biomeRowCount() const
{
    return m_biomeVisible.size();
}

bool WorldMapPage::biomeChecked(int i) const
{
    if (i < 0 || i >= m_biomeVisible.size())
        return false;
    const int idx = m_biomeVisible[i];
    return idx >= 0 && idx < m_biomeEnabled.size() && m_biomeEnabled[idx];
}

int WorldMapPage::biomeOverlayCellCount() const
{
    if (m_biomeOverlay.isNull())
        return 0;
    int n = 0;
    for (int y = 0; y < m_biomeOverlay.height(); ++y)
        for (int x = 0; x < m_biomeOverlay.width(); ++x)
            if (qAlpha(m_biomeOverlay.pixel(x, y)) > 0)
                ++n;
    return n;
}

bool WorldMapPage::toggleContentPopup()
{
    if (!m_expandBtn)
        return false;
    m_expandBtn->toggle(); // toggled 信号统一走 onExpandToggled
    return isContentPopupOpen();
}

int WorldMapPage::oreRowCount() const
{
    return m_oreList ? m_oreList->count() : 0;
}

bool WorldMapPage::oreChecked(int i) const
{
    if (!m_oreList || i < 0 || i >= m_oreList->count())
        return false;
    QListWidgetItem *item = m_oreList->item(i);
    if (!item)
        return false;
    const int idx = item->data(Qt::UserRole).toInt();
    return idx >= 0 && idx < m_oreEnabled.size() && m_oreEnabled.at(idx);
}

int WorldMapPage::oreMarkerCount() const
{
    return m_view ? m_view->oreMarkerCount() : 0;
}

bool WorldMapPage::toggleOre(int i)
{
    if (!m_oreList || i < 0 || i >= m_oreList->count())
        return false;
    QListWidgetItem *item = m_oreList->item(i);
    if (!item)
        return false;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= m_oreEnabled.size())
        return false;
    const bool on = !m_oreEnabled.at(idx);
    onPopupOreToggled(idx, on);
    if (m_contentPopup && m_contentPopup->isVisible())
        rebuildPopupLists(); // 同步列表行的勾选态
    return on;
}

QPoint WorldMapPage::oreMarkerScreenPos(int i) const
{
    return m_view ? m_view->oreMarkerScreenPos(i) : QPoint();
}

QPoint WorldMapPage::oreMarkerBlockPos(int i) const
{
    return m_view ? m_view->oreMarkerBlockPos(i) : QPoint();
}

int WorldMapPage::oreMarkerBlockY(int i) const
{
    return m_view ? m_view->oreMarkerBlockY(i) : 0;
}

int WorldMapPage::oreMarkerType(int i) const
{
    return m_view ? m_view->oreMarkerType(i) : -1;
}

bool WorldMapPage::verifyOreMarker(int i)
{
    if (!m_view || i < 0 || i >= m_view->oreMarkerCount())
        return false;
    const QPoint xz = m_view->oreMarkerBlockPos(i);
    const int ore = m_view->oreMarkerType(i);
    if (ore < 0)
        return false;
    startOreVerify(xz.x(), m_view->oreMarkerBlockY(i), xz.y(), ore);
    return true;
}

bool WorldMapPage::highlightStructureType(int idx)
{
    if (idx < 0 || idx >= m_structEnabled.size())
        return false;
    if (!m_hasSeed || m_mcVersion == 0 || !m_view)
        return false;
    const auto &defs = StructureFinder::allStructures();
    if (idx >= defs.size() || defs[idx].type == StructureFinder::kUnsupportedType)
        return false;

    // 确保它在地图上显示（未勾选则代为勾选）
    if (!m_structEnabled[idx])
    {
        m_structEnabled[idx] = true;
        if (idx < m_structBtns.size())
        {
            const QSignalBlocker blocker(m_structBtns[idx]);
            m_structBtns[idx]->setChecked(true);
        }
        startStructRefresh();
    }

    // 先在当前视口的标记里找最近的；找不到再后台扩范围搜
    const QPoint center = m_view->centerBlock();
    qint64 best = 0;
    qint64 bx = 0, bz = 0;
    bool found = false;
    const int n = m_view->markerCount();
    for (int i = 0; i < n; ++i)
    {
        if (m_view->markerType(i) != idx)
            continue;
        const QPoint p = m_view->markerBlockPos(i);
        const qint64 d = qint64(p.x() - center.x()) * (p.x() - center.x())
                       + qint64(p.y() - center.y()) * (p.y() - center.y());
        if (!found || d < best)
        {
            found = true;
            best = d;
            bx = p.x();
            bz = p.y();
        }
    }
    if (found)
    {
        m_view->centerOnBlock(bx, bz);
        m_view->setHighlight(bx, bz, true);
        updateStatusLabel(tr("已高亮：%1（X %2  Z %3）")
                              .arg(QString::fromUtf8(defs[idx].displayName))
                              .arg(bx).arg(bz));
        return true;
    }

    // 视口内没有 → 后台在更大范围里找最近的一处
    if (m_locateJob && m_locateJob->done.load(std::memory_order_acquire))
        m_locateJob.reset();
    if (m_locateJob)
        return false; // 已有一个定位在跑：不叠加

    auto job = std::make_shared<LocateJob>();
    job->isBiome = false;
    job->idx = idx;
    m_locateJob = job;
    const quint64 seed = m_seed;
    const int mc = m_mcVersion;
    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const int cdim = (dim == WorldMapRenderer::Dimension::Nether) ? -1
                   : (dim == WorldMapRenderer::Dimension::End)    ? 1
                                                                  : 0;
    QtConcurrent::run(&m_structPool, [seed, mc, cdim, center, idx, job]() {
        // 从视口中心向外扩一倍范围搜索（结构网格间距有限，一定能覆盖最近的一处）
        constexpr qint64 kR = 16384;
        QVector<bool> only(idx, false);
        only.append(true);
        const auto hits = StructureFinder::find(
            seed, mc, cdim, center.x() - kR, center.y() - kR,
            center.x() + kR, center.y() + kR, only);
        qint64 bestD = 0;
        for (const auto &h : hits)
        {
            const qint64 d = qint64(h.x - center.x()) * (h.x - center.x())
                           + qint64(h.z - center.y()) * (h.z - center.y());
            if (!job->found || d < bestD)
            {
                job->found = true;
                bestD = d;
                job->x = h.x;
                job->z = h.z;
            }
        }
        job->done.store(true, std::memory_order_release);
    });
    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
    return true;
}

bool WorldMapPage::highlightBiome(int idx)
{
    if (idx < 0 || idx >= m_biomeEnabled.size())
        return false;
    if (!m_hasSeed || m_mcVersion == 0 || !m_view)
        return false;

    // 确保它在叠加层里显示
    if (!m_biomeEnabled[idx])
    {
        m_biomeEnabled[idx] = true;
        if (m_contentPopup && m_contentPopup->isVisible())
            rebuildPopupLists();
        rebuildBiomeOverlay();
    }

    const auto &d = BiomeCatalog::allBiomes()[idx];
    const QPoint center = m_view->centerBlock();

    // 先在当前采样网格里找最近的该群系格子
    qint64 bx = 0, bz = 0;
    bool found = false;
    qint64 best = 0;
    if (!m_biomeGrid.ids.isEmpty())
    {
        for (int j = 0; j < m_biomeGrid.nz; ++j)
        {
            for (int i = 0; i < m_biomeGrid.nx; ++i)
            {
                if (m_biomeGrid.ids[j * m_biomeGrid.nx + i] != d.id)
                    continue;
                const qint64 x = m_biomeGrid.minX
                               + qint64(i) * m_biomeGrid.step
                               + m_biomeGrid.step / 2;
                const qint64 z = m_biomeGrid.minZ
                               + qint64(j) * m_biomeGrid.step
                               + m_biomeGrid.step / 2;
                const qint64 dist = qint64(x - center.x()) * (x - center.x())
                                  + qint64(z - center.y()) * (z - center.y());
                if (!found || dist < best)
                {
                    found = true;
                    best = dist;
                    bx = x;
                    bz = z;
                }
            }
        }
    }
    if (found)
    {
        m_view->centerOnBlock(bx, bz);
        m_view->setHighlight(bx, bz, true);
        updateStatusLabel(tr("已高亮：%1（X %2  Z %3）")
                              .arg(QString::fromUtf8(d.displayName))
                              .arg(bx).arg(bz));
        return true;
    }

    // 网格里没有（该群系不在当前采样范围）→ 后台环形搜索
    if (m_locateJob && m_locateJob->done.load(std::memory_order_acquire))
        m_locateJob.reset();
    if (m_locateJob)
        return false;

    auto job = std::make_shared<LocateJob>();
    job->isBiome = true;
    job->idx = idx;
    m_locateJob = job;
    const quint64 seed = m_seed;
    const int mc = m_mcVersion;
    const auto dim = static_cast<WorldMapRenderer::Dimension>(
        m_dimCombo ? m_dimCombo->currentIndex() : 0);
    const int cdim = (dim == WorldMapRenderer::Dimension::Nether) ? -1
                   : (dim == WorldMapRenderer::Dimension::End)    ? 1
                                                                  : 0;
    QtConcurrent::run(&m_structPool, [seed, mc, cdim, center, idx, job]() {
        qint64 x = 0, z = 0;
        job->found = BiomeCatalog::findNearest(
            seed, mc, cdim, idx, center.x(), center.y(), 16384, &x, &z);
        job->x = x;
        job->z = z;
        job->done.store(true, std::memory_order_release);
    });
    if (m_pollTimer && !m_pollTimer->isActive())
        m_pollTimer->start();
    return true;
}

void WorldMapPage::drainLocateResult()
{
    if (!m_locateJob)
        return;
    if (!m_locateJob->done.load(std::memory_order_acquire))
        return;
    const auto job = m_locateJob;
    m_locateJob.reset();
    if (!job->found || !m_view)
        return;

    m_view->centerOnBlock(job->x, job->z);
    m_view->setHighlight(job->x, job->z, true);
    const auto &name = job->isBiome
        ? QString::fromUtf8(BiomeCatalog::allBiomes()[job->idx].displayName)
        : QString::fromUtf8(StructureFinder::allStructures()[job->idx].displayName);
    updateStatusLabel(tr("已高亮：%1（X %2  Z %3）")
                          .arg(name).arg(job->x).arg(job->z));
}
