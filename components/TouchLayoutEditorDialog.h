#ifndef TOUCHLAYOUTEDITORDIALOG_H
#define TOUCHLAYOUTEDITORDIALOG_H

#include <QPoint>
#include <QSize>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "AppDialogBase.h"
#include "utils/MobileControlSettings.h"

class QComboBox;
class QGridLayout;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSlider;
class QVBoxLayout;

/**
 * @brief 键位布局预览画布
 * @author BlockBox Team
 *
 * 按「操作设置」悬浮层同样的比例画出当前触屏布局，手指 / 鼠标拖动即可
 * 改按钮位置；画布持机方式镜像、按钮大小都和真实游戏内一致，所见即所得。
 */
class TouchLayoutCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit TouchLayoutCanvas(QWidget *parent = nullptr);

    void setLayout(const QVector<MobileControlSettings::TouchControl> &layout);
    void setSelectedIndex(int index);
    int selectedIndex() const { return m_selected; }
    /// 预览是否按左手持机镜像（与悬浮层保持一致）
    void setMirror(bool mirror);

    QPointF controlCenter(const MobileControlSettings::TouchControl &control) const;
    qreal controlRadius(const MobileControlSettings::TouchControl &control) const;

signals:
    void selectionChanged(int index);
    void controlMoved(int index, qreal x, qreal y);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;

private:
    int hitControl(const QPointF &pos) const;
    void beginDrag(int index, const QPointF &pos);
    void dragTo(const QPointF &pos);
    void endDrag();

    QVector<MobileControlSettings::TouchControl> m_layout;
    bool m_mirror = false;
    int m_selected = -1;
    int m_dragIndex = -1;
    QPointF m_dragOffset;   ///< 按下点到控件中心的偏移，拖动时保持手感
    QPointF m_lastPos;
    int m_touchPointId = -1; ///< 正在拖画布的触点 id（多点时只取第一个）
};

/**
 * @brief 可视化电脑键盘选键控件
 * @author BlockBox Team
 *
 * 渲染一块电脑键盘（功能键行 + 主键区 + 底部方向键），点按即选中 / 取消，
 * 选中键位按主题色高亮；选中多个键就是组合键（按下时同时发出）。
 * 手机触屏和桌面鼠标都能点。
 */
class TouchKeyKeyboard : public QWidget
{
    Q_OBJECT

public:
    explicit TouchKeyKeyboard(QWidget *parent = nullptr);

    /// 当前高亮的键（canonical 键名集合，来自选中按钮的 comboKeys）
    void setSelectedKeys(const QStringList &keys);
    /// 是否允许点选（未选中按钮或选中摇杆时置灰）
    void setKeysEnabled(bool enabled);

signals:
    /** 点按后选中集合变化（canonical 键名，按点选顺序） */
    void selectionChanged(const QStringList &keys);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool event(QEvent *event) override;

private:
    /// 一个键位：显示名 + canonical 键名 + 相对宽度单位
    struct KeyCap
    {
        QString display;
        QString key;
        qreal units = 1.0;
        QRectF rect; // 布局时算出来
    };

    void buildKeyRows();
    void relayoutKeys();
    int hitKey(const QPointF &pos) const;
    void toggleKey(int index);

    QVector<QVector<KeyCap>> m_rows; ///< 每行一组键帽
    QStringList m_selectedKeys;
    bool m_keysEnabled = true;
};

/**
 * @brief 自定义触屏键位布局编辑器（操作设置 > 触屏 > 自定义键位）
 * @author BlockBox Team
 *
 * 左侧预览画布拖动改位置，右侧改标签、尺寸、透明度；底部渲染一块
 * 电脑键盘，点键即选、选中高亮，多选即组合键；可以添加 / 删除自己的
 * 按钮，保存后游戏内悬浮键位按新布局显示。
 *
 * 顶部「键位方案」下拉可以同时保存好几套布局：新建 / 重命名 / 删除方案，
 * 切换方案即切到那套键位继续改，保存后那套方案就是游戏里用的那套。
 *
 * 「全屏」按钮会把画布铺满整个屏幕（按真机比例摆放按钮），只保留顶部
 * 提示与底部操作栏；Esc / 安卓返回键退出全屏，选择会记住，下次打开沿用。
 */
class TouchLayoutEditorDialog : public AppDialogBase
{
    Q_OBJECT

public:
    explicit TouchLayoutEditorDialog(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onSelectionChanged(int index);
    void onAddButton();
    void onDeleteButton();
    void onResetLayout();
    void onSave();
    void onKeyboardSelectionChanged(const QStringList &keys);
    void onClearKeys();
    /// 导入本地 FCL 布局文件（.json）
    void onImportFclLayout();
    /// 从 FCL 官方仓库在线下载布局
    void onDownloadFclLayout();
    /// 顶部方案下拉切换：先确认没保存的改动，再载入那套方案
    void onProfileChanged(int index);
    /// 把画布当前这套键位另存成一套新方案
    void onNewProfile();
    void onRenameProfile();
    void onDeleteProfile();

private:
    void refreshPropertyPanel();
    void refreshKeyboardSelection();
    void updateCanvas();
    void initStyle();
    /// 把解析好的 FCL 布局套进编辑器（还没保存，点「保存」才生效）
    void applyImportedLayout(const QVector<MobileControlSettings::TouchControl> &controls,
                             const QString &name, const QStringList &warnings);
    /// 进入 / 退出全屏编辑：画布铺满整个屏幕，只留底部操作栏，Esc 退出
    void setFullscreenEditing(bool on);
    /// 普通（非全屏）模式的卡片大小：按屏幕与宿主窗口空间尽量开大
    void applyWindowedCardSize();
    /// 按已保存的方案刷新顶部下拉（选中 m_profileId 那套）
    void reloadProfileCombo();
    /// 把某套方案载入画布（不落盘，保存时才写回）
    void loadProfileIntoCanvas(const QString &id);
    /// 画布相对于当前方案是否改过（切换方案前用来提示会丢改动）
    bool canvasModified() const;
    /// 当前正在编辑的方案名
    QString currentProfileName() const;

    QWidget *m_card = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_fullscreenHint = nullptr;
    QWidget *m_panel = nullptr;
    QGridLayout *m_mainLayout = nullptr;
    QVBoxLayout *m_cardLayout = nullptr;
    TouchLayoutCanvas *m_canvas = nullptr;
    TouchKeyKeyboard *m_keyKeyboard = nullptr;
    QWidget *m_profileBar = nullptr;   ///< 顶部方案栏（全屏时让位给画布）
    QComboBox *m_profileCombo = nullptr;
    QPushButton *m_newProfileBtn = nullptr;
    QPushButton *m_renameProfileBtn = nullptr;
    QPushButton *m_deleteProfileBtn = nullptr;
    QLabel *m_controlTitle = nullptr;
    QLabel *m_defaultHint = nullptr;
    QLineEdit *m_labelEdit = nullptr;
    QSlider *m_sizeSlider = nullptr;
    QLabel *m_sizeValue = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QLabel *m_opacityValue = nullptr;
    QPushButton *m_clearKeysBtn = nullptr;
    QPushButton *m_addBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QPushButton *m_resetBtn = nullptr;
    QPushButton *m_importFclBtn = nullptr;
    QPushButton *m_downloadFclBtn = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QPushButton *m_fullscreenBtn = nullptr;

    QVector<MobileControlSettings::TouchControl> m_layout;
    QString m_profileId;          ///< 正在编辑（保存后成为当前）的方案 id
    QSize m_normalMinSize;        ///< 非全屏时的卡片最小尺寸（空间不够时为 0）
    QSize m_normalMaxSize;        ///< 非全屏时的卡片最大尺寸
    int m_selected = -1;
    bool m_updatingPanel = false; ///< 属性面板回填时抑制信号反向改数据
    bool m_fullscreen = false;    ///< 是否正在全屏编辑
};

/** 键名的显示名（Space → 空格，方向键 → 箭头），编辑器与键盘控件共用 */
QString touchKeyDisplayName(const QString &key);

#endif // TOUCHLAYOUTEDITORDIALOG_H
