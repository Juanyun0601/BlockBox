/**
 * @file   chest_probe.cpp
 * @brief  投影预览「箱子渲染」验证探针
 *
 * 原版箱子 / 陷阱箱 / 末影箱没有方块模型（由方块实体渲染器画），投影预览以前只能
 * 退回整格立方体。这个探针用实例 jar 里的箱子展开贴图渲染一组箱子，检查：
 *   1) 四面朝向（facing）有没有转对——盖子 / 锁扣朝向与设定一致；
 *   2) 双箱左右半是否在缝上合起来（锁扣居中，而不是两个半截锁贴在两侧）；
 *   3) 陷阱箱 / 末影箱贴图有没有取对；
 *   4) 箱子面数 / 数量统计，确认几何是「真箱体」而不是整格。
 *
 * 用法：chest_probe.exe <实例 versions/版本 目录> <输出目录>
 */
#include <QApplication>
#include <QDir>
#include <QImage>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVector>
#include <QDebug>

#include "components/VoxelViewWidget.h"
#include "utils/Schematic/BlockShapeLoader.h"
#include "utils/Schematic/ChestModel.h"
#include "utils/Schematic/InstanceTextureLoader.h"
#include "utils/Schematic/SchematicDocument.h"

namespace {

int g_fail = 0;

void expect(bool ok, const QString &what)
{
    if (!ok)
        ++g_fail;
    qInfo().noquote() << (ok ? "PASS" : "FAIL") << what;
}

/** 与 VoxelViewWidget 的方块 y 旋转同一约定：绕格心转 yaw 度 */
QVector3D rotateY(const QVector3D &p, int yawDeg)
{
    const float a = qDegreesToRadians(float(yawDeg));
    const float c = qCos(a);
    const float s = qSin(a);
    const float dx = p.x() - 0.5f;
    const float dz = p.z() - 0.5f;
    return QVector3D(0.5f + dx * c - dz * s, p.y(), 0.5f + dx * s + dz * c);
}

/** 箱子正面（锁扣所在的那一面）转完 facing 之后应该指向的方向 */
QVector3D facingVector(const QString &facing)
{
    if (facing == QLatin1String("east"))
        return QVector3D(1, 0, 0);
    if (facing == QLatin1String("west"))
        return QVector3D(-1, 0, 0);
    if (facing == QLatin1String("south"))
        return QVector3D(0, 0, 1);
    return QVector3D(0, 0, -1);   // north（缺省）
}

/** 纯 CPU 校验：几何朝向 / 双箱合缝 / 锁扣位置（不需要 OpenGL） */
void checkMeshGeometry()
{
    const QVector<ChestTriangle> single = buildChestMesh(ChestType::Single);
    expect(!single.isEmpty(), QStringLiteral("单箱生成了三角面"));

    // 正面（锁扣）那一组三角面：局部 +Z 方向上最靠外的一层
    float maxZ = -1.0f;
    for (const ChestTriangle &t : single)
        for (int i = 0; i < 3; ++i)
            maxZ = qMax(maxZ, t.pos[i].z());
    QVector3D lockCenter(0, 0, 0);
    int lockVerts = 0;
    float lockMinX = 9.0f, lockMaxX = -9.0f;
    for (const ChestTriangle &t : single)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (qAbs(t.pos[i].z() - maxZ) < 1e-4f)
            {
                lockCenter += t.pos[i];
                lockMinX = qMin(lockMinX, t.pos[i].x());
                lockMaxX = qMax(lockMaxX, t.pos[i].x());
                ++lockVerts;
            }
        }
    }
    lockCenter /= float(qMax(1, lockVerts));
    expect(qAbs(maxZ - 1.0f) < 1e-4f, QStringLiteral("锁扣凸出到格边（z=1）"));
    expect(qAbs(lockCenter.x() - 0.5f) < 2e-3f, QStringLiteral("单箱锁扣在正中间"));
    expect(lockMinX > 0.43f && lockMaxX < 0.57f, QStringLiteral("锁扣宽度 2/16 格"));

    // 每个朝向转过来以后，锁扣应该正好朝 facing 方向
    const QStringList facings = { QStringLiteral("north"), QStringLiteral("east"),
                                  QStringLiteral("south"), QStringLiteral("west") };
    for (const QString &facing : facings)
    {
        const int yaw = chestYawForFacing(facing);
        const QVector3D dir = rotateY(lockCenter, yaw) - QVector3D(0.5f, lockCenter.y(), 0.5f);
        const QVector3D want = facingVector(facing);
        const float dot = QVector3D::dotProduct(dir.normalized(), want);
        expect(dot > 0.999f,
               QStringLiteral("朝 %1 时锁扣朝向正确（dot=%2）").arg(facing).arg(double(dot)));
    }

    // 双箱：西边一格用右半、东边一格用左半，两半的箱体应该刚好在格缝上贴合
    const QVector<ChestTriangle> right = buildChestMesh(ChestType::Right);
    const QVector<ChestTriangle> left = buildChestMesh(ChestType::Left);
    float rMaxX = -9.0f, lMinX = 9.0f;
    bool rightHasEastFace = false, leftHasWestFace = false;
    for (const ChestTriangle &t : right)
    {
        for (int i = 0; i < 3; ++i)
            rMaxX = qMax(rMaxX, t.pos[i].x());
        if (t.normal.x() > 0.5f)
            rightHasEastFace = true;
    }
    for (const ChestTriangle &t : left)
    {
        for (int i = 0; i < 3; ++i)
            lMinX = qMin(lMinX, t.pos[i].x());
        if (t.normal.x() < -0.5f)
            leftHasWestFace = true;
    }
    expect(qAbs(rMaxX - 1.0f) < 1e-4f, QStringLiteral("双箱右半靠 +X 缝铺满到格边"));
    expect(qAbs(lMinX - 0.0f) < 1e-4f, QStringLiteral("双箱左半靠 -X 缝铺满到格边"));
    expect(!rightHasEastFace, QStringLiteral("双箱右半不画靠缝的 +X 面"));
    expect(!leftHasWestFace, QStringLiteral("双箱左半不画靠缝的 -X 面"));

    // 两半的箱子高度 / 深度与原版一致（14/16 宽、14/16 深、箱子顶 14/16 高）
    float minY = 9.0f, maxY = -9.0f, minZ = 9.0f, maxZ2 = -9.0f;
    for (const ChestTriangle &t : single)
    {
        for (int i = 0; i < 3; ++i)
        {
            minY = qMin(minY, t.pos[i].y());
            maxY = qMax(maxY, t.pos[i].y());
            minZ = qMin(minZ, t.pos[i].z());
            maxZ2 = qMax(maxZ2, t.pos[i].z());
        }
    }
    expect(qAbs(minY) < 1e-4f && qAbs(maxY - 0.875f) < 1e-4f,
           QStringLiteral("箱子高 14/16 格（箱体 10 + 箱盖 4 叠 1）"));
    expect(qAbs(minZ - 0.0625f) < 1e-4f, QStringLiteral("箱子后沿内缩 1/16 格"));
}

void put(SchematicDocument &doc, int x, int y, int z, const char *state)
{
    doc.setBlock(x, y, z, SchematicBlockState::fromString(QString::fromLatin1(state)));
}

/** 抓一帧存盘（独立函数，避免把临时 lambda 按引用存进定时器里形成悬空调用） */
bool saveShot(VoxelViewWidget &view, const QString &dir, const QString &name,
              QImage *outImage = nullptr)
{
    QImage img = view.grabFramebuffer();
    if (img.isNull())
    {
        // 个别机器离屏抓帧拿不到 GL 帧缓冲，退回控件渲染再试一次
        const QPixmap pm = view.grab();
        if (!pm.isNull())
            img = pm.toImage();
    }
    qInfo().noquote() << "shot" << name << "size" << img.size();
    if (img.isNull())
        return false;
    if (outImage)
        *outImage = img;
    return img.save(dir + QLatin1Char('/') + name + QStringLiteral(".png"));
}

/** 数一帧里「像箱子木纹」的像素：偏橙棕色（R 明显大于 B，且不太暗） */
int countChestPixels(const QImage &img)
{
    if (img.isNull())
        return 0;
    int n = 0;
    const QImage rgb = img.convertToFormat(QImage::Format_RGB32);
    for (int y = 0; y < rgb.height(); y += 2)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(rgb.constScanLine(y));
        for (int x = 0; x < rgb.width(); x += 2)
        {
            const int r = qRed(line[x]);
            const int g = qGreen(line[x]);
            const int b = qBlue(line[x]);
            if (r > 70 && r < 235 && r > g + 18 && g >= b && b < 140)
                ++n;
        }
    }
    return n;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    const QString instPath = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    const QString outDir = argc > 2 ? QString::fromLocal8Bit(argv[2]) : QDir::currentPath();
    QDir().mkpath(outDir);

    InstanceTextureLoader *tex = InstanceTextureLoader::sharedForInstance(instPath);
    BlockShapeLoader *shapes = BlockShapeLoader::sharedForInstance(instPath);
    const ChestTextures *chestTex = (tex && tex->isValid())
        ? ChestTextures::sharedForJar(tex->jarPath()) : nullptr;
    qInfo().noquote() << "instance:" << instPath;
    qInfo().noquote() << "textures:" << (tex && tex->isValid())
                      << "shapes:" << (shapes && shapes->isValid())
                      << "chestTextures:" << (chestTex && chestTex->isValid())
                      << "chestTexCount:" << (chestTex ? chestTex->textureCount() : 0)
                      << "chestAtlas:" << (chestTex ? chestTex->atlasSize() : 0);

    expect(chestTex && chestTex->isValid(), QStringLiteral("实例 jar 里取到了箱子贴图"));
    checkMeshGeometry();
    if (chestTex && chestTex->isValid())
    {
        chestTex->atlasImage().save(outDir + QStringLiteral("/chest_atlas.png"));
        QRect r;
        expect(chestTex->rectForKey(QStringLiteral("normal"), r),
               QStringLiteral("有普通箱子贴图 normal"));
        expect(chestTex->rectForKey(QStringLiteral("normal_left"), r),
               QStringLiteral("有双箱左半贴图 normal_left"));
        expect(chestTex->rectForKey(QStringLiteral("trapped"), r),
               QStringLiteral("有陷阱箱贴图 trapped"));
        expect(chestTex->rectForKey(QStringLiteral("ender"), r),
               QStringLiteral("有末影箱贴图 ender"));
    }

    // ---------------------------------------------------------------- 场景
    // 一块没有墙的平台：四面朝向的箱子互相拉开 4 格，特写镜头不会被邻居挡住
    SchematicDocument doc;
    doc.createEmpty(18, 6, 14);
    for (int z = 0; z < 14; ++z)
        for (int x = 0; x < 18; ++x)
            put(doc, x, 0, z, "minecraft:stone_bricks");

    QSet<int> chestCells;
    auto chest = [&doc, &chestCells](int x, int y, int z, const char *state) {
        put(doc, x, y, z, state);
        chestCells.insert(y * doc.layerSize() + z * doc.sizeX() + x);
    };

    // 一排四面朝向：正面分别朝北 / 东 / 南 / 西，间隔 4 格，互不遮挡
    chest(1, 1, 2, "minecraft:chest[facing=north,type=single,waterlogged=false]");
    chest(5, 1, 2, "minecraft:chest[facing=east,type=single,waterlogged=false]");
    chest(9, 1, 2, "minecraft:chest[facing=south,type=single,waterlogged=false]");
    chest(13, 1, 2, "minecraft:chest[facing=west,type=single,waterlogged=false]");

    // 陷阱箱 / 末影箱
    chest(1, 1, 6, "minecraft:trapped_chest[facing=north,type=single,waterlogged=false]");
    chest(4, 1, 6, "minecraft:ender_chest[facing=north,waterlogged=false]");

    // 双箱：西边一格用右半、东边一格用左半，锁扣应在正中间合成一整块
    chest(9, 1, 6, "minecraft:chest[facing=south,type=right,waterlogged=false]");
    chest(10, 1, 6, "minecraft:chest[facing=south,type=left,waterlogged=false]");

    // 靠外沿、摞起来的两只，看贴边和上下相接
    chest(15, 1, 11, "minecraft:chest[facing=west,type=single,waterlogged=false]");
    chest(5, 1, 11, "minecraft:chest[facing=south,type=single,waterlogged=false]");
    chest(5, 2, 11, "minecraft:chest[facing=east,type=single,waterlogged=false]");

    QSet<int> doubleCells;
    for (int x = 9; x <= 10; ++x)
        doubleCells.insert(1 * doc.layerSize() + 6 * doc.sizeX() + x);

    VoxelViewWidget view;
    view.resize(1000, 760);
    view.setTextureLoader(tex);
    view.setShapeLoader(shapes);
    view.setLayerMode(VoxelViewWidget::LayerMode::All);
    view.setDocument(&doc);
    view.rebuild();
    qInfo().noquote() << "quads:" << view.quadCount()
                      << "chests:" << view.drawnChestCount();
    expect(view.drawnChestCount() == 11, QStringLiteral("11 只箱子都画出来了"));

    // 层数过滤：箱子要跟着方块一起被掀掉 / 露出来
    view.setLayerView(1, VoxelViewWidget::LayerMode::Single);
    expect(view.drawnChestCount() == 10, QStringLiteral("只看第 2 层：10 只箱子"));
    view.setLayerView(2, VoxelViewWidget::LayerMode::Single);
    expect(view.drawnChestCount() == 1, QStringLiteral("只看第 3 层：摞上去的那 1 只"));
    view.setLayerView(0, VoxelViewWidget::LayerMode::Single);
    expect(view.drawnChestCount() == 0, QStringLiteral("只看地面那层：没有箱子"));
    view.setLayerView(-1, VoxelViewWidget::LayerMode::All);
    expect(view.drawnChestCount() == 11, QStringLiteral("恢复显示全部：11 只箱子"));

    // 纯色块模式（没有实例材质）：退回整格立方体，不能把箱子画没了
    view.setTextureLoader(nullptr);
    expect(view.drawnChestCount() == 0, QStringLiteral("纯色块模式不走箱子通道"));
    expect(view.quadCount() > 0, QStringLiteral("纯色块模式箱子退回整格立方体"));
    view.setTextureLoader(tex);
    expect(view.drawnChestCount() == 11, QStringLiteral("切回实例材质后又画成真箱体"));

    view.show();
    QTimer::singleShot(1200, &app, [&view, &app, &doc, &outDir, chestCells, doubleCells]() {
        // 整片箱子：斜视（默认视角），整体观感
        view.focusOnCells(chestCells);
        view.applyViewPreset(VoxelViewWidget::ViewPreset::Iso);
        expect(saveShot(view, outDir, QStringLiteral("chest_iso")),
               QStringLiteral("抓帧 chest_iso"));

        // 从北边（-Z）平视：朝北的箱子正对镜头，应能看见锁扣；朝南的只剩背面
        view.applyViewPreset(VoxelViewWidget::ViewPreset::Front);
        QImage frontShot;
        expect(saveShot(view, outDir, QStringLiteral("chest_front"), &frontShot),
               QStringLiteral("抓帧 chest_front"));
        // 画面里应该有成片的箱子木纹色；如果箱子又退回整格或者根本没画出来，
        // 这个数量会明显掉下去（整格也有一点棕色，但远少于真箱体的正面 + 盖子 + 侧面）
        expect(countChestPixels(frontShot) > 800,
               QStringLiteral("正面画面里数到了箱子木纹（%1）")
                   .arg(countChestPixels(frontShot)));

        // 从南边（+Z）平视：朝南的箱子正面朝镜头（双箱从这一侧看锁扣在中间）
        view.applyViewPreset(VoxelViewWidget::ViewPreset::Back);
        expect(saveShot(view, outDir, QStringLiteral("chest_back")),
               QStringLiteral("抓帧 chest_back"));

        // 俯视：盖子顶面贴图朝向
        view.applyViewPreset(VoxelViewWidget::ViewPreset::Top);
        expect(saveShot(view, outDir, QStringLiteral("chest_top")),
               QStringLiteral("抓帧 chest_top"));

        // 双箱特写（正南偏一点，避免正对时缝线正好压在中轴上看不清）
        view.focusOnCells(doubleCells);
        view.applyViewPreset(VoxelViewWidget::ViewPreset::Back);
        expect(saveShot(view, outDir, QStringLiteral("chest_double_back")),
               QStringLiteral("抓帧 chest_double_back"));

        view.applyViewPreset(VoxelViewWidget::ViewPreset::Iso);
        expect(saveShot(view, outDir, QStringLiteral("chest_double_iso")),
               QStringLiteral("抓帧 chest_double_iso"));

        // 四个朝向各来一张正对箱子的特写：锁扣应当正对镜头
        struct FaceShot
        {
            int x;
            int z;
            const char *name;
            VoxelViewWidget::ViewPreset preset;
        };
        const FaceShot faceShots[] = {
            { 1, 2, "face_north", VoxelViewWidget::ViewPreset::Front },
            { 5, 2, "face_east", VoxelViewWidget::ViewPreset::Right },
            { 9, 2, "face_south", VoxelViewWidget::ViewPreset::Back },
            { 13, 2, "face_west", VoxelViewWidget::ViewPreset::Left },
            { 1, 6, "face_trapped", VoxelViewWidget::ViewPreset::Front },
            { 4, 6, "face_ender", VoxelViewWidget::ViewPreset::Front },
        };
        for (const FaceShot &fs : faceShots)
        {
            QSet<int> one;
            one.insert(1 * doc.layerSize() + fs.z * doc.sizeX() + fs.x);
            view.focusOnCells(one);
            view.applyViewPreset(fs.preset);
            expect(saveShot(view, outDir, QString::fromLatin1(fs.name)),
                   QStringLiteral("抓帧 %1").arg(QString::fromLatin1(fs.name)));
        }

        qInfo().noquote() << (g_fail == 0 ? "ALL PASS" : "FAILED")
                          << "fail=" << g_fail;
        app.quit();
    });

    return app.exec();
}
