/**
 * @file   InstanceTextureLoader.h
 * @brief  从游戏实例的客户端 jar 加载方块材质（texture atlas）
 * @author BlockBox Team
 * @date   2026-08-18
 *
 * 从实例的版本 jar 中提取 `assets/minecraft/textures/block` 下的方块贴图（.png），
 * 打包成一张 OpenGL 纹理图集（每格 16×16），并提供"方块名 -> 图集 UV 矩形"映射。
 * 同一张图集里还会追加 `assets/minecraft/textures/item`（旧版 `textures/items`）下的
 * 物品贴图，供战利品等界面的物品图标复用同一份"客户端 jar 材质"，方块索引不受影响。
 *
 * 实例路径约定（与启动器一致）：
 *   <实例根>/.minecraft/versions/<版本>/<版本>.jar   （共享 .minecraft）
 *   或版本隔离时 <实例根>/versions/<版本>/<版本>.jar
 * 传入的 instancePath 即该 versions/<版本> 目录，本类在该目录下查找 .jar。
 *
 * 启动提速：
 *   - 整包一次遍历批量解压（不再逐条打开 jar 扫中心目录）
 *   - 进程内按 jar 路径共享缓存，编辑器与封面渲染共用同一份图集
 *   - 首次构建后写入磁盘缓存，下次打开秒载
 *
 * 由宿主持有，供投影方块编辑器（原生插件界面）渲染真实材质使用；
 * 未映射到贴图的方块由调用方以颜色回退。
 */
#pragma once

#include <QColor>
#include <QIcon>
#include <QImage>
#include <QMap>
#include <QPixmap>
#include <QString>
#include <QStringList>

class QMutex;

/**
 * @brief 实例方块材质加载器（生成纹理图集）
 */
class InstanceTextureLoader
{
public:
    InstanceTextureLoader() = default;
    InstanceTextureLoader(const InstanceTextureLoader &) = default;
    InstanceTextureLoader &operator=(const InstanceTextureLoader &) = default;

    /**
     * @brief 从指定实例目录加载方块贴图并构建图集
     * @param instancePath 实例的 versions/<版本> 目录（内含客户端 .jar）
     * @param errorOut     可选失败原因
     * @return 成功返回 true；找不到 jar/无贴图返回 false
     */
    bool load(const QString &instancePath, QString *errorOut = nullptr);

    /**
     * @brief 取进程内共享图集（同一 jar 只加载一次；无缓存时同步构建）
     * @param instancePath 实例的 versions/<版本> 目录
     * @return 共享加载器；失败返回空指针
     */
    static InstanceTextureLoader *sharedForInstance(const QString &instancePath);

    /**
     * @brief 找实例的客户端 jar（实体贴图加载器复用同一套查找规则）
     * @param instancePath 实例的 versions/<版本> 目录
     * @param jarPath      输出 jar 绝对路径
     * @return 找到返回 true
     */
    static bool clientJarPath(const QString &instancePath, QString &jarPath);

    bool isValid() const { return !m_atlas.isNull() && m_textureCount > 0; }

    /** 当前图集对应的客户端 jar 绝对路径（未加载成功时为空） */
    QString jarPath() const { return m_cacheKey; }

    /** 构建好的图集图像（32 位 RGB） */
    QImage atlasImage() const { return m_atlas; }

    /** 图集每行贴图数量 */
    int tilesPerRow() const { return m_tilesPerRow; }

    /** 已加载的贴图总数（方块 + 物品） */
    int textureCount() const { return m_textureCount; }

    /** 图集尺寸（正方形边，像素） */
    int atlasSize() const { return m_atlasSize; }

    /**
     * @brief 根据方块名返回对应贴图格，是否成功
     * @param blockName  方块状态名，如 "minecraft:stone" 或带属性 "minecraft:oak_log[axis=y]"
     * @param tile       输出：贴图格下标（如图集中位置；调用方按 tilesPerRow 计算 UV）
     * @return true 表示有对应贴图；false 表示回退到颜色
     */
    bool textureFor(const QString &blockName, int &tile) const;

    /**
     * @brief 图集 UV 矩形（u0,v0,u1,v1），供渲染取样
     */
    void tileUv(int tile, float &u0, float &v0, float &u1, float &v1) const;

    /**
     * @brief 根据模型贴图 key（如 "block/oak_planks"、"minecraft:block/stone"）返回对应贴图格
     * @param modelKey 模型 face 的贴图引用（解析 #var 之后的最终值）
     * @param tile     输出贴图格下标
     * @return true 表示有对应贴图；false 表示回退到颜色
     */
    bool tileForKey(const QString &modelKey, int &tile) const;

    /**
     * @brief 取方块图标（从图集裁一块并缩放到 size）
     * @param blockName 方块状态名
     * @param size      图标边长像素（默认 16；列表/树可用 20~24）
     * @return 无贴图时返回空 QIcon
     */
    QIcon blockIcon(const QString &blockName, int size = 16) const;

    /**
     * @brief 根据物品 id 返回对应贴图格，是否成功
     * @param itemId 物品 id，如 "minecraft:diamond"、"golden_apple"
     * @param tile   输出：贴图格下标
     * @return true 表示有对应贴图
     */
    bool itemTextureFor(const QString &itemId, int &tile) const;

    /**
     * @brief 取物品图标（从图集裁一块并缩放到 size）
     * @param itemId 物品 id
     * @param size   图标边长像素（默认 16）
     * @return 无贴图时返回空 QIcon
     */
    QIcon itemIcon(const QString &itemId, int size = 16) const;

    /** 已加载的物品贴图数量 */
    int itemTextureCount() const { return m_itemCount; }

    /**
     * @brief 无贴图时的方块色块图标：带高光边的立体小方块
     * @param color 方块代表色（一般取 VoxelViewWidget::blockColorOf）
     * @param size  图标边长（逻辑像素）
     * @param dpr   设备像素比（决定位图实际分辨率）
     *
     * 与投影编辑器调色板的回退图标同一画法，保证两处观感一致。
     */
    static QIcon swatchIcon(const QColor &color, int size = 16, qreal dpr = 2.0);

    /** 同 swatchIcon，但直接给出位图（放进 QLabel 等不需要 QIcon 的位置） */
    static QPixmap swatchPixmap(const QColor &color, int size = 16, qreal dpr = 2.0);

private:
    // 方块名规范化：去 "minecraft:" 前缀与属性 [..]
    static QString normalizeName(const QString &blockName);

    /** 按基础名（去掉路径/前缀）查找贴图格，带 _top/_side/_planks 变体回退 */
    bool resolveByName(const QString &base, int &tile) const;

    bool findClientJar(const QString &instancePath, QString &jarPath) const;
    bool loadFromJar(const QString &jarPath, QString *errorOut);
    bool tryLoadDiskCache(const QString &jarPath);
    bool saveDiskCache(const QString &jarPath) const;
    void buildAtlas(const QMap<QString, QImage> &blockTextures,
                    const QMap<QString, QImage> &itemTextures);

    /** 从图集裁出第 tile 格并缩放到 size（无图时返回空） */
    QIcon iconFromTile(int tile, int size) const;

    QImage   m_atlas;
    int      m_tilesPerRow = 0;
    int      m_atlasSize = 0;
    int      m_textureCount = 0;       // 图集内总贴图数（方块 + 物品）
    int      m_itemCount = 0;          // 其中物品贴图数（排在方块之后）
    QMap<QString, int> m_nameToTile;   // 规范化方块名 -> 贴图格下标
    QMap<QString, int> m_itemToTile;   // 规范化物品名 -> 贴图格下标
    QString  m_cacheKey;               // 磁盘缓存用的 jar 路径
};
