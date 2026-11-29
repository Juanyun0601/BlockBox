/**
 * @file   VoxelViewWidget.h
 * @brief  3D 体素方块视图控件（OpenGL）
 * @author BlockBox Team
 * @date   2026-08-18
 *
 * 基于 QOpenGLWidget 渲染投影方块（按方块真实形状 + 材质图集 + 逐顶点环境光遮蔽）。
 * 提供第一人称自由飞行相机：拖动原地转向、WASD 沿视线飞行、空格上升、
 * Shift 下降、双击 W 或按住 Ctrl 疾跑，俯仰限制 ±90°，操作逻辑与《我的世界》
 * 原版一致；滚轮沿视线前后推进；以及射线拾取（左键破坏、右键放置）。
 *
 * 渲染管线要点（性能与观感）：
 *   - 只生成「看得见」的面：相邻格是不透明白色整方块时，该面直接丢弃；
 *   - 水 / 岩浆按真实液面高度画：一整片水连成一体（同类液体之间的内部面不画、
 *     上面还有水时拉满整格），只有表面收口到 14/16，水流按 level 逐级下落；
 *     水是半透明蓝色、岩浆自发光满亮，水里水下的结构能直接看清；
 *   - 逐顶点 AO（角点遮挡）+ 方向性面光照，无需额外贴图即有明显立体感；
 *   - 同一种方块状态（调色板条目）只解析一次形状/贴图，整份几何按调色板缓存生成；
 *   - 拾取用 DDA 体素步进，只测试射线真正经过的格子；
 *   - 悬停高亮与选中线框走独立的叠加通道，鼠标移动不再重传整份顶点数据。
 *
 * 数据来源于 SchematicDocument（宿主注入，不转移所有权）。
 */
#pragma once

#include <QByteArray>
#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QKeyEvent>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QPoint>
#include <QSet>
#include <QTimer>
#include <QVector3D>
#include <climits>

#include "utils/Schematic/BlockShapeLoader.h"
#include "utils/Schematic/ChestModel.h"
#include "utils/Schematic/InstanceEntityTextures.h"
#include "utils/Schematic/InstanceTextureLoader.h"
#include "utils/Schematic/SchematicDocument.h"

/**
 * @brief 3D 体素方块视图控件
 */
class VoxelViewWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    /** 图层显示模式 */
    enum class LayerMode {
        All,      ///< 显示全部（忽略图层过滤）
        Single,   ///< 仅显示当前图层（默认）
        Below     ///< 当前图层及以下，下方变暗
    };

    /** 剖切轴：沿哪一坐标轴抽层，Y 为水平层，X / Z 用于从侧面剖开建筑 */
    enum class LayerAxis {
        Y,   ///< 水平层（默认，自下往上）
        X,   ///< 沿 X 轴剖切（自西向东）
        Z    ///< 沿 Z 轴剖切（自北向南）
    };

    /** 视角预设 */
    enum class ViewPreset {
        Iso,      ///< 斜 45°（默认）
        Front,    ///< 从 -Z 看向 +Z
        Back,     ///< 从 +Z 看向 -Z
        Left,     ///< 从 -X 看向 +X
        Right,    ///< 从 +X 看向 -X
        Top,      ///< 俯视
        Bottom    ///< 仰视
    };

    explicit VoxelViewWidget(QWidget *parent = nullptr);
    ~VoxelViewWidget() override;

    /**
     * @brief 设置要渲染的投影文档（不转移所有权；nullptr 表示清空）
     */
    void setDocument(SchematicDocument *doc);
    SchematicDocument *document() const { return m_doc; }

    /**
     * @brief 设置实例材质加载器（不转移所有权；nullptr 表示关闭贴图，使用颜色回退）
     */
    void setTextureLoader(InstanceTextureLoader *loader);
    InstanceTextureLoader *textureLoader() const { return m_loader; }

    /**
     * @brief 设置方块形状加载器（不转移所有权；nullptr 表示关闭不完整方块形状，使用整体立方体）
     */
    void setShapeLoader(BlockShapeLoader *loader);
    BlockShapeLoader *shapeLoader() const { return m_shapeLoader; }

    /**
     * @brief 设置实体贴图来源（不转移所有权；nullptr 表示不画投影里的生物）
     */
    void setEntityTextures(InstanceEntityTextures *textures);
    InstanceEntityTextures *entityTextures() const { return m_entityTextures; }

    /** 是否绘制投影里保存的生物 / 实体（默认开启） */
    void setShowEntities(bool show);
    bool showEntities() const { return m_showEntities; }

    /** 当前实际画出来的实体数量（统计用） */
    int drawnEntityCount() const { return m_drawnEntities; }

    /** 当前实际画出来的箱子数量（统计用） */
    int drawnChestCount() const { return m_drawnChests; }

    void setShowAir(bool show);
    bool showAir() const { return m_showAir; }

    /** 重建几何（纯 CPU，可在控件显示前调用） */
    void rebuild();

    void setHover(int x, int y, int z);
    void resetView();
    /** 仅请求重绘（不重建几何） */
    void setDirty() { update(); }

    /** 平滑飞到整个投影（或指定格子集合）的包围盒 */
    void focusAll();
    void focusOnCells(const QSet<int> &cells);

    /** 应用视角预设（保持取景中心与距离，换一个方向观察） */
    void applyViewPreset(ViewPreset preset);

    /**
     * @brief 绕取景中心水平旋转视角（自动转台 / 缓慢环绕观察用）
     * @param degrees 旋转角度（正数向右转）；取景中心与距离保持不变
     */
    void orbitYaw(float degrees);

    /** 鼠标灵敏度（0..1，与《我的世界》的「鼠标灵敏度」选项一致） */
    void setLookSensitivity(float sensitivity);
    float lookSensitivity() const { return m_lookSensitivity; }
    /** 反转鼠标纵向视角（与《我的世界》的「反转鼠标」选项一致） */
    void setInvertLookY(bool invert) { m_invertLookY = invert; }
    bool invertLookY() const { return m_invertLookY; }

    /** 「贴面放置」：右键（或放置工具左键）放到鼠标所指方块的外侧相邻格，而不是替换它 */
    void setPlaceAdjacent(bool on) { m_placeAdjacent = on; }
    bool placeAdjacent() const { return m_placeAdjacent; }

    /**
     * @brief 设置被「选中」的方块格（体积序索引，见 SchematicDocument）
     * @param cells 格索引集合；选中格以绿色边框标记
     */
    void setSelectedCells(const QSet<int> &cells);
    const QSet<int> &selectedCells() const { return m_selectedCells; }
    void clearSelection() { setSelectedCells(QSet<int>()); }

    /**
     * @brief 设置需要高亮的格子（体积序索引，见 SchematicDocument）
     * @param cells 格索引集合；以琥珀金描边 + 淡金填充标出，被其他方块挡住时
     *              会透出半透明的轮廓，切到「只看某一层」时只高亮该层内的格子
     */
    void setHighlightCells(const QSet<int> &cells);
    const QSet<int> &highlightCells() const { return m_highlightCells; }
    void clearHighlight() { setHighlightCells(QSet<int>()); }

    /** 左键单击要执行的动作（由编辑器当前工具决定） */
    enum class LeftAction {
        Break,    ///< 破坏方块（默认，与《我的世界》一致）
        Place,    ///< 放置当前选中方块
        Select    ///< 选取同类方块
    };

    /**
     * @brief 设置左键单击的动作
     * @param action 破坏 / 放置 / 选取；右键单击始终用于放置，拖动仍是转向视角
     */
    void setLeftAction(LeftAction action);
    LeftAction leftAction() const { return m_leftAction; }

    /**
     * @brief 设置图层过滤（Y 层），仅显示该层的方块
     * @param layer -1 表示显示全部；>=0 表示仅显示该 Y 层
     */
    void setLayerFilter(int layer);
    int layerFilter() const { return m_layerFilter; }

    /**
     * @brief 设置图层显示模式（配 setLayerFilter 使用）
     */
    void setLayerMode(LayerMode mode);
    LayerMode layerMode() const { return m_layerMode; }

    /**
     * @brief 一次设置图层过滤与显示模式（层与模式都没变时不重建几何）
     *
     * 同时改层和模式时用这个：setLayerFilter + setLayerMode 会各自触发
     * 一次整份几何重建，大结构上连点两次重建能感觉到卡顿。
     */
    void setLayerView(int layer, LayerMode mode);

    /**
     * @brief 设置剖切轴（配 setLayerView / setLayerFilter 使用）
     *
     * Y 是常见的「按层掀开屋顶」；换成 X / Z 就变成从左右或前后方向剖开，
     * 看墙体和楼梯这类竖向结构更方便。
     */
    void setLayerAxis(LayerAxis axis);
    LayerAxis layerAxis() const { return m_layerAxis; }

    /** 当前几何的三角形面数（用于界面上的实时统计） */
    int quadCount() const { return m_quadCount; }

    /** 根据方块名取稳定颜色（供外观预览等复用） */
    static QColor blockColorOf(const QString &blockName);
    QColor blockColor(const SchematicBlockState &state) const;

    /** 命中探测：把屏幕坐标转换为投影内方块坐标，未命中返回 false */
    bool rayPick(const QPoint &pos, int &x, int &y, int &z) const;

signals:
    /** 用户请求在 (x,y,z) 放置当前选中方块（右键单击，或「放置」工具下左键单击） */
    void placeRequested(int x, int y, int z);
    /** 用户请求破坏 (x,y,z)（左键单击） */
    void breakRequested(int x, int y, int z);
    /** 用户以选取工具点击了 (x,y,z)（左键单击）；点在空白/天空时坐标为 INT_MIN */
    void selectRequested(int x, int y, int z);
    /** 鼠标悬停方块变化（未悬停时坐标为 INT_MIN） */
    void hoverChanged(int x, int y, int z);
    /** 几何重建完成：可见面数 + 耗时（毫秒） */
    void geometryRebuilt(int quads, int elapsedMs);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    /** 紧凑顶点（28 字节）：位置 / 颜色 / UV / 光照 / 贴图开关 / 变暗 / 染色 */
    struct Vtx
    {
        float x, y, z;              // 0..11
        uchar r, g, b, a;           // 12..15
        ushort u, v;                // 16..19（归一化图集坐标）
        uchar light;                // 20（面光 × AO）
        uchar tex;                  // 21（1 = 使用贴图）
        uchar dim;                  // 22（1 = 变暗）
        uchar pad;                  // 23
        uchar tr, tg, tb;           // 24..26（贴图乘色：草/树叶/水按种类着色）
        uchar tinted;               // 27（1 = 该顶点使用染色）
    };

    /** 单个形状盒某面的贴图信息 */
    struct RenderFace
    {
        bool present = false;         // 模型是否声明了这一面（没声明的面不画，与游戏一致）
        bool useTex = false;
        float uv[4] = {0, 0, 0, 0};   // u0,v0,u1,v1（图集归一化坐标）
        bool cull = true;             // 可被邻居整方块剔除（模型给了 cullface 才为 true）
        bool shadeOff = false;        // 模型 shade:false：不吃方向光
        bool noAo = false;            // 模型 ambientocclusion:false：不做角落阴影
        uchar tint[3] = {255, 255, 255}; // 贴图乘色（tintindex）
    };

    /** 单个形状盒的渲染描述（相对格子原点 0..1） */
    struct RenderBox
    {
        float from[3] = {0, 0, 0};
        float to[3] = {1, 1, 1};
        bool rotated = false;
        int rotAxis = 1;
        float rotAngle = 0.0f;
        float rotOrigin[3] = {0.5f, 0.5f, 0.5f};
        int yaw = 0;                  // blockstate 的 y 旋转（绕格心，渲染期施加）
        RenderFace face[6];
        bool fullCube = true;         // 正好铺满整格（可用于背面剔除）
    };

    /** 一个调色板条目的渲染描述（整份几何只解析一次） */
    struct PaletteRender
    {
        QColor color;
        bool isAir = false;
        bool opaque = true;           // 不透明（可遮挡邻居）
        bool fullCube = false;        // 整格满方块
        bool tinted = false;          // 已带真实材质（不再叠加逐格明度扰动）
        float solidity = 1.0f;        // 实心占比（台阶 0.5 / 平面植物 0）：决定接触阴影强度
        // 液体（水 / 岩浆）专用：原版这两类没有方块模型，按液面高度画，
        // 并且要和相邻同类液体连成一片（内部面不画、上面还有水就拉满整格）
        bool fluid = false;
        bool fluidLava = false;
        float fluidTop = 0.875f;      // 单独一格时的液面高度（level 越高越低）
        // 红石线（红石粉）专用：颜色按信号强度从暗红渐变到亮红，连接方向看状态属性，
        // 状态里没写连接属性时（旧格式转换过来的投影）再按四周邻居推断
        bool redstoneWire = false;
        int redstonePower = 0;        // 0..15
        bool redstoneProcedural = false;   // 没有方块模型（纯色模式/缺材质）时自己画粉尘
        // 箱子 / 陷阱箱 / 末影箱：和生物一样是「方块实体渲染器画出来的方块」，
        // jar 里没有几何数据，这里标记出来交给独立的箱子通道（贴图在箱子图集里）
        int chestKind = -1;           // ChestKind；-1 表示不是箱子
        QVector<RenderBox> boxes;
    };

    void buildGeometry();
    /** 生成投影里生物 / 实体的三角面（独立顶点缓冲，随方块一起重建） */
    void buildEntityGeometry();
    /**
     * @brief 生成投影里箱子类方块的三角面（独立顶点缓冲 + 独立贴图集）
     *
     * 原版箱子 / 陷阱箱 / 末影箱没有方块模型（由方块实体渲染器画），
     * 只靠方块几何只能退回整格立方体。这里按原版 ChestModel 复刻箱体外观，
     * 贴图取实例 jar 里展开好的箱子贴图，比整格立方体更像游戏里的箱子。
     */
    void buildChestGeometry();
    void destroyGL();
    void lookBy(float dYaw, float dPitch);
    void applyFlyKeys(float dt);
    void moveEye(const QVector3D &delta);
    QVector3D lookForward() const;
    QVector3D eyePosition() const;
    QVector3D lookTarget() const;
    bool isFlyKey(int qtKey) const;
    /** 《我的世界》式灵敏度换算：滑块 0..1 → 每像素转过的弧度 */
    float mouseLookRadiansPerPixel() const;
    /** 结束拖动转向；restoreCursorToPress 为真时把光标还原到按下位置 */
    void endLookCapture(bool restoreCursorToPress);

    /** 射线拾取：DDA 体素步进 + 命中格形状精测 */
    bool pickRay(const QPoint &pos, int &x, int &y, int &z, bool skipAir = false,
                 int *outNormal = nullptr) const;
    /** 计算放置目标格：命中方块本身，或开启「贴面放置」时它朝外的相邻格 */
    bool pickPlaceTarget(const QPoint &pos, int &x, int &y, int &z) const;

    // ---- 渲染缓存 ----
    void ensurePaletteCache();
    void buildOccupancy();
    void rebuildSelectionGeometry();
    void rebuildHoverGeometry();
    void rebuildHighlightGeometry();

    /** 上传顶点数据到 VBO（须在 GL 上下文有效时调用） */
    void uploadGeometry();
    void uploadEntityGeometry();
    void uploadChestGeometry();
    void uploadSelectionGeometry();
    void uploadHoverGeometry();
    void uploadHighlightGeometry();
    /** 绑定/更新材质图集纹理（须在 GL 上下文有效时调用；仅在材质变化后真正重建） */
    void uploadAtlasTexture();
    /** 绑定/更新实体贴图图集（须在 GL 上下文有效时调用） */
    void uploadEntityAtlasTexture();
    /** 绑定/更新箱子贴图图集（须在 GL 上下文有效时调用） */
    void uploadChestAtlasTexture();
    void ensureBackgroundResources();

    static QColor colorForName(const QString &blockName);
    /** 取方块状态（含属性）的形状（带跨重建缓存）；无形状返回 nullptr */
    const BlockShapes *shapesFor(const QString &stateName) const;
    /** 计算一个形状盒的世界轴向包围盒（含元素旋转），用于射线拾取 */
    static void boxWorldBounds(const RenderBox &box, int x, int y, int z,
                               float &x0, float &y0, float &z0,
                               float &x1, float &y1, float &z1);
    /** 把某格的形状盒（含旋转）追加为线段顶点（叠加通道用） */
    void appendCellLines(int cellIndex, const QVector<RenderBox> &boxes,
                         uchar r, uchar g, uchar b, QByteArray *out) const;
    /** 把某格的形状盒（含旋转）追加为半透明三角面（高亮填充用） */
    void appendCellFaces(int cellIndex, const QVector<RenderBox> &boxes,
                         uchar r, uchar g, uchar b, uchar a,
                         QByteArray *out) const;

    SchematicDocument *m_doc = nullptr;
    InstanceTextureLoader *m_loader = nullptr;
    BlockShapeLoader *m_shapeLoader = nullptr;
    InstanceEntityTextures *m_entityTextures = nullptr;
    bool m_showAir = false;
    bool m_placeAdjacent = false;

    // ---- 主几何通道 ----
    QOpenGLShaderProgram m_program;
    QOpenGLBuffer m_vbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_vao;
    QOpenGLTexture *m_atlasTex = nullptr;
    bool m_atlasFallback = false;      // 当前绑定的是 1×1 白色兜底纹理
    int m_vertexCount = 0;
    int m_quadCount = 0;
    int m_opaqueVertexCount = 0;       // 前段不透明顶点数（其后为半透明，绘制时关深度写入）
    QByteArray m_vertexData;           // CPU 侧顶点缓冲（24B/顶点）
    bool m_glReady = false;
    bool m_uploadDirty = true;         // 需要重传 VBO
    bool m_atlasDirty = true;          // 需要重建图集纹理
    bool m_needsRepaint = true;

    // ---- 实体通道（投影里保存的生物，贴图来自实例的 textures/entity）----
    QOpenGLBuffer m_entVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_entVao;
    QOpenGLTexture *m_entAtlasTex = nullptr;
    QByteArray m_entityData;           // 与方块同格式的顶点（复用同一套着色器）
    int m_entityVertexCount = 0;
    bool m_entityUploadDirty = true;
    bool m_entAtlasDirty = true;
    bool m_showEntities = true;
    int m_drawnEntities = 0;           // 本轮几何里真正画出来的实体数

    // ---- 箱子通道（投影里的箱子 / 陷阱箱 / 末影箱，贴图来自 textures/entity/chest）----
    QOpenGLBuffer m_chestVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_chestVao;
    QOpenGLTexture *m_chestAtlasTex = nullptr;
    const ChestTextures *m_chestTextures = nullptr;   // 进程内共享，不转移所有权
    QByteArray m_chestData;            // 与方块同格式的顶点（复用同一套着色器）
    int m_chestVertexCount = 0;
    bool m_chestUploadDirty = true;
    bool m_chestAtlasDirty = true;
    bool m_chestRenderable = false;    // 本轮真能给箱子画出模型（缺贴图时为 false，退回整格）
    int m_drawnChests = 0;

    // ---- 叠加通道（选中线框 / 悬停高亮）----
    QOpenGLShaderProgram m_ovProgram;
    QOpenGLBuffer m_selVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_selVao;
    QByteArray m_selData;              // 16B/顶点：xyz + rgba
    int m_selVertexCount = 0;
    bool m_selUploadDirty = true;
    QOpenGLBuffer m_hoverVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_hoverVao;
    QByteArray m_hoverData;            // 先若干三角形（半透明面），后若干线段（描边）
    int m_hoverTriVerts = 0;
    int m_hoverLineVerts = 0;
    bool m_hoverUploadDirty = true;

    // ---- 高亮通道（藏宝箱等特殊格）----
    QOpenGLBuffer m_hiVbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_hiVao;
    QByteArray m_hiData;               // 先若干三角形（淡金填充），后若干线段（描边）
    int m_hiTriVerts = 0;
    int m_hiLineVerts = 0;
    bool m_hiUploadDirty = true;
    QSet<int> m_highlightCells;

    // ---- 背景 ----
    QOpenGLShaderProgram m_bgProgram;
    QOpenGLVertexArrayObject m_bgVao;
    bool m_bgReady = false;

    // ---- CPU 侧缓存 ----
    mutable QHash<QString, BlockShapes> m_shapeCache;   // 形状缓存（按方块状态字符串）
    QVector<PaletteRender> m_paletteCache;      // 下标 = 调色板下标
    bool m_paletteCacheValid = false;
    QByteArray m_occupancy;                     // 每格 1 字节：bit0=可见非空气，bit1=不透明整方块

    // ---- 相机（第一人称自由视角：视点位置 + 朝向角，操作对齐《我的世界》）----
    float m_yaw = 0.6f;
    float m_pitch = -0.35f;
    QVector3D m_eyePos{0.5f, 0.5f, 0.5f};
    float m_viewDist = 24.0f;          // 取景距离：雾效与移动速度的基准
    float m_lookSensitivity = 0.5f;    // 0..1，对应 MC 的鼠标灵敏度
    bool m_invertLookY = false;
    bool m_eyeValid = false;
    QPoint m_pressPos;
    bool m_dragging = false;
    bool m_dragMoved = false;
    /** 拖动转向中：指针锁定在视口中心，可无限转动（MC 的鼠标视角手感） */
    bool m_lookActive = false;
    QPoint m_lookAnchor;
    QElapsedTimer m_clock;
    qint64 m_lastWTapMs = 0;           // 双击 W 检测
    bool m_sprintLatch = false;
    bool m_selectPending = false;
    /** 按下时记下的待执行编辑：松开且未拖动才真正生效（拖动 = 转向视角） */
    enum PendingEdit { EditNone = 0, EditBreak, EditPlace };
    int m_pendingEdit = EditNone;
    int m_pendingX = 0, m_pendingY = 0, m_pendingZ = 0;
    QSet<int> m_heldKeys;
    QTimer m_flyTimer;

    int m_hoverX = INT_MIN, m_hoverY = INT_MIN, m_hoverZ = INT_MIN;
    int m_layerFilter = -1;
    LayerMode m_layerMode = LayerMode::Single;
    LayerAxis m_layerAxis = LayerAxis::Y;
    LeftAction m_leftAction = LeftAction::Break;
    QSet<int> m_selectedCells;
};
