/**
 * @file   ChestModel.h
 * @brief  箱子（箱子 / 陷阱箱 / 末影箱）的模型与贴图
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 原版这三个方块和生物一样「没有方块模型」：jar 里的 blockstates/chest.json 只指向
 * 一个只写了 particle 贴图的空模型，真正的箱体 / 箱盖 / 锁扣是写死在游戏代码里的
 * BlockEntityRenderer（ChestModel + ChestRenderer）。投影预览只有方块模型这一条路，
 * 拿不到几何就退回整格立方体，于是箱子在预览里一直是一块棕色方块。
 *
 * 这里补上这一块：
 *   - 贴图：从实例 jar 的 assets/minecraft/textures/entity/chest 取图，拼成小图集
 *     （原图 64×64，和方块图集 16×16 一格不同，箱子贴图是展开图，压到 16×16 会糊）；
 *   - 几何：按原版 ChestModel 的尺寸复刻箱体 / 箱盖 / 锁扣，单箱与双箱的左右半
 *     各自一套（双箱靠缝的那一面原版就不画，这里同样跳过）。
 *
 * 几何只生成「一格内」的局部坐标（0..1），朝向由调用方按 facing 绕格心旋转，
 * 与方块模型用同一套 y 旋转约定。
 *
 * 由投影预览 / 方块编辑器共用；找不到贴图（纯色块模式）时调用方继续用整格回退。
 */
#pragma once

#include <QHash>
#include <QImage>
#include <QRect>
#include <QString>
#include <QVector>
#include <QVector2D>
#include <QVector3D>

/** 箱子种类（决定用哪张展开图） */
enum class ChestKind
{
    None = -1,     ///< 不是箱子
    Normal = 0,    ///< 原版箱子（橡木箱）
    Trapped = 1,   ///< 陷阱箱
    Ender = 2      ///< 末影箱（同样由方块实体渲染器画，没有方块模型）
};

/** 单箱 / 双箱的左右半（对应方块状态的 type 属性） */
enum class ChestType
{
    Single = 0,   ///< 单箱（type=single，或状态里没写 type）
    Left = 1,     ///< 双箱左半（type=left）
    Right = 2     ///< 双箱右半（type=right）
};

/** 模型里生成出来的一小块三角面（单位：格；uv 已归一化到贴图 0..1） */
struct ChestTriangle
{
    QVector3D pos[3];
    QVector2D uv[3];
    QVector3D normal;
};

/**
 * @brief 方块名 -> 箱子种类（"minecraft:chest" / "trapped_chest" / "ender_chest"）
 *
 * 只认原版这三种；模组箱子（如铁箱子）没有统一的贴图布局，仍按普通方块渲染。
 */
ChestKind chestKindForBlock(const QString &blockName);

/** 方块状态里的 type 属性值 -> 左右半；空值或未知值按单箱处理 */
ChestType chestTypeFromValue(const QString &typeValue);

/**
 * @brief 方块状态里的 facing 属性值 -> y 旋转角度（度，绕格心，与方块模型同一约定）
 *
 * 原版箱子默认面朝北；箱盖 / 锁扣开在模型的 +Z 一侧，按 facing 转到实际朝向。
 */
int chestYawForFacing(const QString &facingValue);

/**
 * @brief 箱子贴图集（进程内按 jar 缓存）
 *
 * 键是 jar 里的文件名（小写、不带扩展名），如 "normal"、"normal_left"、
 * "trapped_right"、"ender"、"christmas"。
 */
class ChestTextures
{
public:
    /** 取某个客户端 jar 的箱子贴图集；取不到返回 nullptr */
    static const ChestTextures *sharedForJar(const QString &jarPath);

    bool isValid() const { return !m_atlas.isNull() && !m_rects.isEmpty(); }

    /** 拼好的贴图（RGBA8888，未生成 mipmap） */
    QImage atlasImage() const { return m_atlas; }
    int atlasSize() const { return m_atlasSize; }
    int textureCount() const { return m_rects.size(); }

    /** 贴图键 -> 图集里的矩形（像素，左上角对齐） */
    bool rectForKey(const QString &key, QRect &rect) const;

    /**
     * @brief 某种箱子某一半该用的贴图
     * @param kind     箱子种类
     * @param type     单箱 / 左右半
     * @param rect     输出：图集矩形
     * @param usedType 输出：实际用上的类型（双箱半张图缺失时回退为 Single）
     */
    bool rectForChest(ChestKind kind, ChestType type, QRect &rect,
                      ChestType *usedType = nullptr) const;

    /** 箱子种类 + 左右半 -> jar 里的贴图文件名 */
    static QString textureKeyFor(ChestKind kind, ChestType type);

private:
    ChestTextures() = default;
    bool load(const QString &jarPath);

    QImage m_atlas;
    int m_atlasSize = 0;
    QHash<QString, QRect> m_rects;
};

/**
 * @brief 生成一格箱子的三角面（局部坐标 0..1，未旋转）
 *
 * 箱子种类不影响几何（三种箱子共用原版 ChestModel），只影响贴图，所以这里只按
 * 单箱 / 双箱左右半区分。双箱的左右半各自占满自己那一格，靠缝的一面不生成，
 * 和原版 ChestModel 里 visibleFaces 排除 EAST / WEST 的做法一致。
 */
QVector<ChestTriangle> buildChestMesh(ChestType type);
