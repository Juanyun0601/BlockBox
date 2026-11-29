/**
 * @file   ChestModel.cpp
 * @brief  箱子模型与贴图实现
 * @author BlockBox Team
 * @date   2026-11-28
 */

#include "ChestModel.h"

#include "utils/JarUtils.h"

#include <QFileInfo>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QStringList>
#include <QtMath>

#include <algorithm>
#include <memory>

namespace {

/** jar 里的箱子贴图目录（1.6 起一直是这个位置） */
const char kChestTexPrefix[] = "assets/minecraft/textures/entity/chest/";

/** 原版 ChestModel 的贴图布局是 64×64；展开图内容按这个尺寸归一化 */
const float kTextureLayout = 64.0f;

/** 单张贴图最大边长（资源包高分辨率箱子贴图不会再放大，超过就等比缩小） */
const int kMaxTextureSide = 256;

/** 6 面顺序与 VoxelViewWidget 一致：0=+X 1=-X 2=+Y 3=-Y 4=+Z 5=-Z */
const float kFaceCorner[6][4][3] = {
    { {1,0,1}, {1,0,0}, {1,1,0}, {1,1,1} },   // +X
    { {0,0,0}, {0,0,1}, {0,1,1}, {0,1,0} },   // -X
    { {0,1,1}, {1,1,1}, {1,1,0}, {0,1,0} },   // +Y
    { {0,0,0}, {1,0,0}, {1,0,1}, {0,0,1} },   // -Y
    { {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1} },   // +Z
    { {0,0,0}, {0,1,0}, {1,1,0}, {1,0,0} },   // -Z
};

const int kFaceAxis[6] = { 0, 0, 1, 1, 2, 2 };
const int kFaceSign[6] = { 1, -1, 1, -1, 1, -1 };

/** 一个立方体盒子（像素坐标，与 Minecraft 模型里的 from / to 一致） */
struct BoxDef
{
    float from[3] = {0, 0, 0};
    float to[3] = {1, 1, 1};
    int texU = 0;
    int texV = 0;
    /** 不画的面（双箱靠缝的那一面，原版 visibleFaces 就不生成） */
    bool hide[6] = { false, false, false, false, false, false };
};

/** 原版 ChestModel 的三个盒子：箱体 / 箱盖 / 锁扣 */
QVector<BoxDef> boxesFor(ChestType type)
{
    QVector<BoxDef> boxes;
    // 单箱：箱体 14×10×14，箱盖 14×5×14（与箱体上沿叠 1 像素），锁扣 2×4×1
    // 双箱左半：整体靠 -X 边（x 0..15），锁扣贴在 -X 缝上，靠缝的 -X 面不画
    // 双箱右半：整体靠 +X 边（x 1..16），锁扣贴在 +X 缝上，靠缝的 +X 面不画
    auto add = [&boxes](float x0, float y0, float z0, float x1, float y1, float z1,
                        int tu, int tv, int hideFace) {
        BoxDef b;
        b.from[0] = x0; b.from[1] = y0; b.from[2] = z0;
        b.to[0] = x1;   b.to[1] = y1;   b.to[2] = z1;
        b.texU = tu;
        b.texV = tv;
        if (hideFace >= 0)
            b.hide[hideFace] = true;
        boxes.append(b);
    };

    switch (type)
    {
    case ChestType::Left:
        add(0.0f, 0.0f, 1.0f, 15.0f, 10.0f, 15.0f, 0, 19, 1);   // 箱体 -X 面隐藏
        add(0.0f, 9.0f, 1.0f, 15.0f, 14.0f, 15.0f, 0, 0, 1);    // 箱盖
        add(0.0f, 7.0f, 15.0f, 1.0f, 11.0f, 16.0f, 0, 0, 1);    // 锁扣（半块，贴缝）
        break;
    case ChestType::Right:
        add(1.0f, 0.0f, 1.0f, 16.0f, 10.0f, 15.0f, 0, 19, 0);   // 箱体 +X 面隐藏
        add(1.0f, 9.0f, 1.0f, 16.0f, 14.0f, 15.0f, 0, 0, 0);    // 箱盖
        add(15.0f, 7.0f, 15.0f, 16.0f, 11.0f, 16.0f, 0, 0, 0);  // 锁扣
        break;
    case ChestType::Single:
    default:
        add(1.0f, 0.0f, 1.0f, 15.0f, 10.0f, 15.0f, 0, 19, -1);
        add(1.0f, 9.0f, 1.0f, 15.0f, 14.0f, 15.0f, 0, 0, -1);
        add(7.0f, 7.0f, 15.0f, 9.0f, 11.0f, 16.0f, 0, 0, -1);
        break;
    }
    return boxes;
}

/**
 * @brief 盒子某一面在箱子贴图上的 uv 矩形（像素，MC 的立方体展开）
 *
 * 展开规则（与 Blockbench / 原版 cube 一致）：侧面一行从左到右是
 * +X / -Z / -X / +Z，宽高分别是 d×h、w×h、d×h、w×h；上方一行是 +Y（w×d）
 * 与 -Y（w×d）。v 轴以矩形上沿为 0，与模型里 uv 的写法一致。
 */
void faceUvRect(const BoxDef &b, int face, float uv[4])
{
    const float w = b.to[0] - b.from[0];
    const float h = b.to[1] - b.from[1];
    const float d = b.to[2] - b.from[2];
    const float u0 = float(b.texU);
    const float v0 = float(b.texV);
    switch (face)
    {
    case 0:  // +X（东）
        uv[0] = u0;                    uv[1] = v0 + d;
        uv[2] = u0 + d;                uv[3] = v0 + d + h;
        break;
    case 1:  // -X（西）
        uv[0] = u0 + d + w;            uv[1] = v0 + d;
        uv[2] = u0 + d + w + d;        uv[3] = v0 + d + h;
        break;
    case 2:  // +Y（上）
        uv[0] = u0 + d;                uv[1] = v0;
        uv[2] = u0 + d + w;            uv[3] = v0 + d;
        break;
    case 3:  // -Y（下）
        uv[0] = u0 + d + w;            uv[1] = v0;
        uv[2] = u0 + d + w + w;        uv[3] = v0 + d;
        break;
    case 4:  // +Z（南）
        uv[0] = u0 + d + w + d;        uv[1] = v0 + d;
        uv[2] = u0 + d + w + d + w;    uv[3] = v0 + d + h;
        break;
    case 5:  // -Z（北）
    default:
        uv[0] = u0 + d;                uv[1] = v0 + d;
        uv[2] = u0 + d + w;            uv[3] = v0 + d + h;
        break;
    }
}

/** 方块名去命名空间、去属性并转小写 */
QString bareName(const QString &blockName)
{
    QString n = blockName.trimmed();
    const int bracket = n.indexOf(QLatin1Char('['));
    if (bracket >= 0)
        n = n.left(bracket);
    const int colon = n.indexOf(QLatin1Char(':'));
    if (colon >= 0)
        n = n.mid(colon + 1);
    return n.trimmed().toLower();
}

QMutex g_mutex;
QHash<QString, std::shared_ptr<ChestTextures>> g_shared;

} // namespace

// ============================================================
// 方块状态 -> 箱子信息
// ============================================================

ChestKind chestKindForBlock(const QString &blockName)
{
    const QString n = bareName(blockName);
    if (n == QLatin1String("chest"))
        return ChestKind::Normal;
    if (n == QLatin1String("trapped_chest"))
        return ChestKind::Trapped;
    if (n == QLatin1String("ender_chest"))
        return ChestKind::Ender;
    return ChestKind::None;
}

ChestType chestTypeFromValue(const QString &typeValue)
{
    const QString v = typeValue.trimmed().toLower();
    if (v == QLatin1String("left"))
        return ChestType::Left;
    if (v == QLatin1String("right"))
        return ChestType::Right;
    return ChestType::Single;
}

int chestYawForFacing(const QString &facingValue)
{
    // 原版摆放时 facing 就是箱子正面朝向；模型正面（锁扣）在 +Z 一侧。
    // 方块模型的 y 旋转里，+Z 转到方位角 yaw 的过程正好是
    // south=0 / west=90 / north=180 / east=270，与 Direction.toYRot() 一致。
    const QString v = facingValue.trimmed().toLower();
    if (v == QLatin1String("south"))
        return 0;
    if (v == QLatin1String("west"))
        return 90;
    if (v == QLatin1String("east"))
        return 270;
    return 180;   // north（缺省朝向）
}

// ============================================================
// 贴图图集
// ============================================================

QString ChestTextures::textureKeyFor(ChestKind kind, ChestType type)
{
    QString base;
    switch (kind)
    {
    case ChestKind::Trapped:
        base = QStringLiteral("trapped");
        break;
    case ChestKind::Ender:
        return QStringLiteral("ender");   // 末影箱不能拼双箱，只有一张图
    case ChestKind::Normal:
    default:
        base = QStringLiteral("normal");
        break;
    }
    if (type == ChestType::Left)
        return base + QStringLiteral("_left");
    if (type == ChestType::Right)
        return base + QStringLiteral("_right");
    return base;
}

const ChestTextures *ChestTextures::sharedForJar(const QString &jarPath)
{
    if (jarPath.isEmpty())
        return nullptr;

    QMutexLocker lock(&g_mutex);
    auto it = g_shared.constFind(jarPath);
    if (it != g_shared.constEnd() && it.value() && it.value()->isValid())
        return it.value().get();

    std::shared_ptr<ChestTextures> loader(new ChestTextures());
    if (!loader->load(jarPath) || !loader->isValid())
        return nullptr;
    g_shared.insert(jarPath, loader);
    return loader.get();
}

bool ChestTextures::rectForKey(const QString &key, QRect &rect) const
{
    QString k = key.trimmed().toLower();
    if (k.endsWith(QLatin1String(".png")))
        k.chop(4);
    const int slash = k.lastIndexOf(QLatin1Char('/'));
    if (slash >= 0)
        k = k.mid(slash + 1);
    auto it = m_rects.constFind(k);
    if (it == m_rects.constEnd())
        return false;
    rect = it.value();
    return !rect.isEmpty();
}

bool ChestTextures::rectForChest(ChestKind kind, ChestType type, QRect &rect,
                                 ChestType *usedType) const
{
    if (rectForKey(textureKeyFor(kind, type), rect))
    {
        if (usedType)
            *usedType = type;
        return true;
    }
    // 资源包只给了单箱整图（或双箱半张图缺失）：退回单箱外观，别让箱子消失
    if (type != ChestType::Single
        && rectForKey(textureKeyFor(kind, ChestType::Single), rect))
    {
        if (usedType)
            *usedType = ChestType::Single;
        return true;
    }
    // 连自己这一种都没有：箱子类之间互相兜底（陷阱箱 / 末影箱贴图缺失时用普通箱子）
    for (ChestKind cand : { ChestKind::Normal, ChestKind::Trapped, ChestKind::Ender })
    {
        if (cand == kind)
            continue;
        if (rectForKey(textureKeyFor(cand, ChestType::Single), rect))
        {
            if (usedType)
                *usedType = ChestType::Single;
            return true;
        }
    }
    return false;
}

bool ChestTextures::load(const QString &jarPath)
{
    QFileInfo fi(jarPath);
    if (!fi.isFile())
        return false;

    QStringList entries = JarUtils::listEntriesInJar(jarPath, QLatin1String(kChestTexPrefix));
    QStringList pngs;
    pngs.reserve(entries.size());
    for (const QString &entry : entries)
    {
        if (entry.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive))
            pngs.append(entry);
    }
    if (pngs.isEmpty())
        return false;

    QMap<QString, QByteArray> raw;
    JarUtils::extractMultipleFromJarToMemory(jarPath, pngs, raw);
    if (raw.isEmpty())
        return false;

    struct Entry
    {
        QString key;
        QImage image;
    };
    std::vector<Entry> items;
    items.reserve(size_t(raw.size()));
    int cell = 0;
    for (auto it = raw.constBegin(); it != raw.constEnd(); ++it)
    {
        QImage img;
        if (!img.loadFromData(it.value()) || img.isNull())
            continue;
        if (img.format() != QImage::Format_RGBA8888)
            img = img.convertToFormat(QImage::Format_RGBA8888);
        if (img.isNull() || img.width() <= 0 || img.height() <= 0)
            continue;
        if (img.width() > kMaxTextureSide || img.height() > kMaxTextureSide)
        {
            img = img.scaled(kMaxTextureSide, kMaxTextureSide, Qt::KeepAspectRatio,
                             Qt::SmoothTransformation);
            if (img.isNull())
                continue;
        }

        Entry entry;
        entry.key = QFileInfo(it.key()).completeBaseName().toLower();
        if (entry.key.isEmpty())
            continue;
        entry.image = img;
        cell = qMax(cell, qMax(img.width(), img.height()));
        items.push_back(std::move(entry));
    }
    if (items.empty() || cell <= 0)
        return false;

    // 正方形图集：列数取 sqrt（箱子贴图只有十来张，一张 64×64 的小图集就够）
    const int cols = qMax(1, int(qCeil(qSqrt(double(items.size())))));
    m_atlasSize = cell * cols;
    m_atlas = QImage(m_atlasSize, m_atlasSize, QImage::Format_RGBA8888);
    if (m_atlas.isNull())
        return false;
    m_atlas.fill(Qt::transparent);

    QPainter painter(&m_atlas);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    int idx = 0;
    for (const Entry &entry : items)
    {
        const int col = idx % cols;
        const int row = idx / cols;
        const int x = col * cell;
        const int y = row * cell;
        if (y + entry.image.height() > m_atlasSize)
            break;
        painter.drawImage(QPoint(x, y), entry.image);
        m_rects.insert(entry.key, QRect(x, y, entry.image.width(), entry.image.height()));
        ++idx;
    }
    painter.end();
    return !m_rects.isEmpty();
}

// ============================================================
// 几何
// ============================================================

QVector<ChestTriangle> buildChestMesh(ChestType type)
{
    QVector<ChestTriangle> tris;
    const QVector<BoxDef> boxes = boxesFor(type);
    // 每个盒子最多 6 个面 × 2 个三角形；双箱会隐藏一面，多留一点没有代价
    tris.reserve(boxes.size() * 12);

    for (const BoxDef &b : boxes)
    {
        for (int f = 0; f < 6; ++f)
        {
            if (b.hide[f])
                continue;

            float uvr[4];
            faceUvRect(b, f, uvr);

            // 四个角：位置按盒子从 from 到 to 插值，uv 按面内参数取贴图子区域
            QVector3D pos[4];
            QVector2D uv[4];
            for (int c = 0; c < 4; ++c)
            {
                const float *corner = kFaceCorner[f][c];
                const float kx = corner[0];
                const float ky = corner[1];
                const float kz = corner[2];
                pos[c] = QVector3D((b.from[0] + (b.to[0] - b.from[0]) * kx) / 16.0f,
                                   (b.from[1] + (b.to[1] - b.from[1]) * ky) / 16.0f,
                                   (b.from[2] + (b.to[2] - b.from[2]) * kz) / 16.0f);

                // 面内参数 -> 贴图坐标。方向按原版 ModelPart.Cube 的立方体展开：
                // 四个侧面沿「绕方块一圈」的方向排布（东 u 沿 +Z、西沿 -Z、南沿 -X、
                // 北沿 +X），这样双箱靠缝那一侧才能对上贴图里没画边框的亮色边——
                // 方向反了缝上会压着两条深色边框，双箱看起来像两只箱子并排。
                float fu = 0.0f;
                float fv = 0.0f;
                if (f == 0)                { fu = kz;          fv = 1.0f - ky; }
                else if (f == 1)           { fu = 1.0f - kz;   fv = 1.0f - ky; }
                else if (f == 2)           { fu = kx;          fv = kz; }
                else if (f == 3)           { fu = kx;          fv = 1.0f - kz; }
                else if (f == 4)           { fu = 1.0f - kx;   fv = 1.0f - ky; }
                else                       { fu = kx;          fv = 1.0f - ky; }
                uv[c] = QVector2D((uvr[0] + fu * (uvr[2] - uvr[0])) / kTextureLayout,
                                  (uvr[1] + fv * (uvr[3] - uvr[1])) / kTextureLayout);
            }

            QVector3D normal(0.0f, 0.0f, 0.0f);
            normal[kFaceAxis[f]] = float(kFaceSign[f]);

            const int order[6] = { 0, 1, 2, 0, 2, 3 };
            for (int k = 0; k < 6; k += 3)
            {
                ChestTriangle tri;
                for (int v = 0; v < 3; ++v)
                {
                    tri.pos[v] = pos[order[k + v]];
                    tri.uv[v] = uv[order[k + v]];
                }
                tri.normal = normal;
                tris.append(tri);
            }
        }
    }
    return tris;
}
