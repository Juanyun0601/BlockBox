/**
 * @file   TouchLayoutEditorDialog.cpp
 * @brief  自定义触屏键位布局编辑器实现（含可视化键盘选键）
 * @author BlockBox Team
 * @date   2026-11-21
 */
#include "TouchLayoutEditorDialog.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QStandardPaths>
#include <QStyle>
#include <QTouchEvent>
#include <QVBoxLayout>

#include "AppInputDialog.h"
#include "AppMessageBox.h"
#include "FclLayoutDownloadDialog.h"
#include "utils/FclLayout.h"
#include "utils/ThemeManager.h"
#include "utils/UiMetrics.h"

using namespace MobileControlSettings;

namespace {

/// 摇杆有效半径按布局半径外扩一点（与悬浮层一致）
constexpr qreal kHitSlop = 1.18;

/**
 * 键位编辑器的理想大小：画布、右侧属性面板、底部电脑键盘要能一眼看全。
 * 实际开多大按屏幕和宿主窗口的空间折算，小屏 / 小窗口自动退回自适应大小。
 */
const QSize kEditorPreferredSize(1220, 900);
/// 小于这个空间就别硬撑大了，交给卡片按内容自适应
constexpr int kEditorMinComfortWidth = 760;
constexpr int kEditorMinComfortHeight = 560;

/// 两点欧氏距离（QPointF 没有现成的 length 方法）
inline qreal pointDist(const QPointF &a, const QPointF &b)
{
    const QPointF d = a - b;
    return qSqrt(d.x() * d.x() + d.y() * d.y());
}

/// 两套键位是否一模一样（拖动精度远大于这里的容差，够判断「改过没有」）
bool sameControlList(const QVector<MobileControlSettings::TouchControl> &a,
                     const QVector<MobileControlSettings::TouchControl> &b)
{
    if (a.size() != b.size())
        return false;
    for (int i = 0; i < a.size(); ++i) {
        const MobileControlSettings::TouchControl &left = a.at(i);
        const MobileControlSettings::TouchControl &right = b.at(i);
        if (left.id != right.id || left.label != right.label
            || left.action != right.action || left.size != right.size
            || left.opacity != right.opacity || left.joystick != right.joystick
            || left.comboKeys != right.comboKeys)
            return false;
        if (qAbs(left.x - right.x) > 0.0005 || qAbs(left.y - right.y) > 0.0005)
            return false;
    }
    return true;
}

} // namespace

QString touchKeyDisplayName(const QString &key)
{
    if (key == QLatin1String("Space"))     return QStringLiteral("空格");
    if (key == QLatin1String("Enter"))     return QStringLiteral("回车");
    if (key == QLatin1String("Backspace")) return QStringLiteral("退格");
    if (key == QLatin1String("CapsLock"))  return QStringLiteral("Caps");
    if (key == QLatin1String("Up"))        return QStringLiteral("↑");
    if (key == QLatin1String("Down"))      return QStringLiteral("↓");
    if (key == QLatin1String("Left"))      return QStringLiteral("←");
    if (key == QLatin1String("Right"))     return QStringLiteral("→");
    return key;
}

// ── 预览画布 ──

TouchLayoutCanvas::TouchLayoutCanvas(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("touchLayoutCanvas"));
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setCursor(Qt::OpenHandCursor);
}

void TouchLayoutCanvas::setLayout(const QVector<TouchControl> &layout)
{
    m_layout = layout;
    if (m_selected >= m_layout.size())
        m_selected = m_layout.isEmpty() ? -1 : 0;
    update();
}

void TouchLayoutCanvas::setSelectedIndex(int index)
{
    m_selected = index;
    update();
}

void TouchLayoutCanvas::setMirror(bool mirror)
{
    if (m_mirror == mirror)
        return;
    m_mirror = mirror;
    update();
}

QPointF TouchLayoutCanvas::controlCenter(const TouchControl &control) const
{
    // 与游戏内悬浮层一致：左手持机镜像横坐标显示，不改保存值
    const qreal x = m_mirror ? 1.0 - control.x : control.x;
    return QPointF(x * width(), control.y * height());
}

qreal TouchLayoutCanvas::controlRadius(const TouchControl &control) const
{
    const qreal base = qBound<qreal>(22, qMin(width(), height()) / 13.0, 72);
    qreal scale = control.size / 100.0;
    switch (buttonSize()) {
    case ButtonSize::Small:  scale *= 0.85; break;
    case ButtonSize::Large:  scale *= 1.2;  break;
    case ButtonSize::Standard:
    default:                 break;
    }
    return base * (control.joystick ? 1.15 : 1.0) * scale;
}

int TouchLayoutCanvas::hitControl(const QPointF &pos) const
{
    for (int i = 0; i < m_layout.size(); ++i) {
        const TouchControl &control = m_layout.at(i);
        if (pointDist(pos, controlCenter(control)) <= controlRadius(control) * kHitSlop)
            return i;
    }
    return -1;
}

void TouchLayoutCanvas::beginDrag(int index, const QPointF &pos)
{
    m_dragIndex = index;
    m_dragOffset = pos - controlCenter(m_layout.at(index));
    setCursor(Qt::ClosedHandCursor);
}

void TouchLayoutCanvas::dragTo(const QPointF &pos)
{
    if (m_dragIndex < 0 || m_dragIndex >= m_layout.size())
        return;
    TouchControl &control = m_layout[m_dragIndex];
    const QPointF target = pos - m_dragOffset;
    qreal nx = qBound(0.03, target.x() / width(), 0.97);
    qreal ny = qBound(0.05, target.y() / height(), 0.95);
    // 镜像显示下把屏幕坐标换算回保存的布局坐标
    if (m_mirror)
        nx = 1.0 - nx;
    control.x = nx;
    control.y = ny;
    emit controlMoved(m_dragIndex, nx, ny);
    update();
}

void TouchLayoutCanvas::endDrag()
{
    m_dragIndex = -1;
    setCursor(Qt::OpenHandCursor);
}

bool TouchLayoutCanvas::event(QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel: {
        auto *touch = static_cast<QTouchEvent *>(event);
        // 画布上只跟一个触点：按下选中并开始拖动，抬起结束
        for (const QEventPoint &point : touch->points()) {
            const QPointF pos = point.position();
            if (point.state() == QEventPoint::Pressed && m_touchPointId < 0) {
                m_touchPointId = point.id();
                const int index = hitControl(pos);
                if (m_selected != index) {
                    m_selected = index;
                    emit selectionChanged(index);
                }
                if (index >= 0)
                    beginDrag(index, pos);
                update();
            } else if (point.id() == m_touchPointId) {
                if (point.state() == QEventPoint::Released) {
                    endDrag();
                    m_touchPointId = -1;
                } else if (m_dragIndex >= 0) {
                    dragTo(pos);
                }
            }
        }
        event->accept();
        return true;
    }
    default:
        return QWidget::event(event);
    }
}

void TouchLayoutCanvas::mousePressEvent(QMouseEvent *event)
{
    const QPointF pos = event->position();
    const int index = hitControl(pos);
    if (m_selected != index) {
        m_selected = index;
        emit selectionChanged(index);
    }
    if (index >= 0)
        beginDrag(index, pos);
    update();
    event->accept();
}

void TouchLayoutCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragIndex >= 0)
        dragTo(event->position());
    event->accept();
}

void TouchLayoutCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    endDrag();
}

void TouchLayoutCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 模拟游戏画面的深色底，右侧一半带淡淡的"视角区域"提示
    painter.fillRect(rect(), QColor(24, 26, 30));
    painter.setPen(QColor(255, 255, 255, 26));
    painter.drawLine(width() / 2, 0, width() / 2, height());
    painter.setPen(QColor(255, 255, 255, 40));
    painter.drawText(QRect(width() / 2, 4, width() / 2, 18),
                     Qt::AlignCenter, tr("右半屏 = 拖动视角"));
    painter.drawText(QRect(4, height() - 22, width() / 2 - 8, 18),
                     Qt::AlignLeft | Qt::AlignVCenter, tr("拖动按钮调整位置"));

    const int baseAlpha = qBound(30, buttonOpacity(), 100);
    const int fillAlpha = int(baseAlpha * 0.55);
    const int strokeAlpha = int(baseAlpha * 0.85);

    for (int i = 0; i < m_layout.size(); ++i) {
        const TouchControl &control = m_layout.at(i);
        const QPointF center = controlCenter(control);
        const qreal r = controlRadius(control);
        const QRectF circle(center.x() - r, center.y() - r, r * 2.0, r * 2.0);
        const bool selected = (i == m_selected);

        QPainterPath path;
        path.addEllipse(circle);
        painter.fillPath(path, QColor(20, 22, 26, fillAlpha));
        painter.setPen(QPen(selected ? QColor(82, 190, 140, 255)
                                     : QColor(235, 238, 245, strokeAlpha),
                            selected ? 3 : 2));
        painter.drawPath(path);

        if (control.joystick) {
            // 摇杆画中心钮示意
            const qreal knob = r * 0.42;
            QPainterPath knobPath;
            knobPath.addEllipse(QRectF(center.x() - knob, center.y() - knob,
                                       knob * 2.0, knob * 2.0));
            painter.fillPath(knobPath, QColor(235, 238, 245, strokeAlpha));
            continue;
        }

        QString text = control.label;
        if (text.isEmpty())
            text = defaultActionName(control.action);
        if (text.isEmpty())
            text = tr("按钮");

        painter.setPen(QColor(235, 238, 245, qMin(255, strokeAlpha + 20)));
        QFont font = this->font();
        const int chars = text.length();
        font.setPixelSize(int(r * (chars <= 1 ? 0.62 : 0.44)));
        font.setWeight(QFont::DemiBold);
        painter.setFont(font);
        painter.drawText(circle, Qt::AlignCenter, text);
    }
}

// ── 可视化电脑键盘 ──

TouchKeyKeyboard::TouchKeyKeyboard(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("touchKeyKeyboard"));
    setAttribute(Qt::WA_AcceptTouchEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    buildKeyRows();
    setMinimumHeight(160);
}

void TouchKeyKeyboard::buildKeyRows()
{
    // 按真实电脑键盘排布；units 是相对宽度（普通键 = 1），
    // 每行按单位占比分宽度，视觉上接近实体键盘的键帽宽窄
    const auto push = [](QVector<KeyCap> &row, const QString &key,
                         const QString &display, qreal units) {
        KeyCap cap;
        cap.key = key;
        cap.display = display.isEmpty() ? touchKeyDisplayName(key) : display;
        cap.units = units;
        row.append(cap);
    };

    QVector<KeyCap> row;
    // 功能键行
    push(row, QStringLiteral("Esc"), QString(), 1.3);
    for (int f = 1; f <= 12; ++f)
        push(row, QStringLiteral("F%1").arg(f), QString(), 1.0);
    m_rows.append(row);

    row.clear();
    // 数字行
    push(row, QStringLiteral("`"), QStringLiteral("`"), 1.0);
    for (const QString &d : {QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3"),
                             QStringLiteral("4"), QStringLiteral("5"), QStringLiteral("6"),
                             QStringLiteral("7"), QStringLiteral("8"), QStringLiteral("9"),
                             QStringLiteral("0")})
        push(row, d, d, 1.0);
    push(row, QStringLiteral("-"), QStringLiteral("-"), 1.0);
    push(row, QStringLiteral("="), QStringLiteral("="), 1.0);
    push(row, QStringLiteral("Backspace"), QString(), 1.9);
    m_rows.append(row);

    row.clear();
    // QWERTY 行
    push(row, QStringLiteral("Tab"), QString(), 1.6);
    for (const QString &k : {QStringLiteral("Q"), QStringLiteral("W"), QStringLiteral("E"),
                             QStringLiteral("R"), QStringLiteral("T"), QStringLiteral("Y"),
                             QStringLiteral("U"), QStringLiteral("I"), QStringLiteral("O"),
                             QStringLiteral("P")})
        push(row, k, k, 1.0);
    push(row, QStringLiteral("["), QStringLiteral("["), 1.0);
    push(row, QStringLiteral("]"), QStringLiteral("]"), 1.0);
    push(row, QStringLiteral("\\"), QStringLiteral("\\"), 1.0);
    m_rows.append(row);

    row.clear();
    // ASDF 行
    push(row, QStringLiteral("CapsLock"), QString(), 1.8);
    for (const QString &k : {QStringLiteral("A"), QStringLiteral("S"), QStringLiteral("D"),
                             QStringLiteral("F"), QStringLiteral("G"), QStringLiteral("H"),
                             QStringLiteral("J"), QStringLiteral("K"), QStringLiteral("L")})
        push(row, k, k, 1.0);
    push(row, QStringLiteral(";"), QStringLiteral(";"), 1.0);
    push(row, QStringLiteral("'"), QStringLiteral("'"), 1.0);
    push(row, QStringLiteral("Enter"), QString(), 1.8);
    m_rows.append(row);

    row.clear();
    // ZXCV 行（左右 Shift 都可选）
    push(row, QStringLiteral("Shift"), QStringLiteral("Shift"), 2.2);
    for (const QString &k : {QStringLiteral("Z"), QStringLiteral("X"), QStringLiteral("C"),
                             QStringLiteral("V"), QStringLiteral("B"), QStringLiteral("N"),
                             QStringLiteral("M")})
        push(row, k, k, 1.0);
    push(row, QStringLiteral(","), QStringLiteral(","), 1.0);
    push(row, QStringLiteral("."), QStringLiteral("."), 1.0);
    push(row, QStringLiteral("/"), QStringLiteral("/"), 1.0);
    push(row, QStringLiteral("Shift"), QStringLiteral("Shift"), 2.2);
    m_rows.append(row);

    row.clear();
    // 底部：修饰键 + 空格 + 方向键
    push(row, QStringLiteral("Ctrl"), QStringLiteral("Ctrl"), 1.9);
    push(row, QStringLiteral("Alt"), QStringLiteral("Alt"), 1.9);
    push(row, QStringLiteral("Space"), QString(), 6.0);
    push(row, QStringLiteral("Left"), QString(), 1.3);
    push(row, QStringLiteral("Up"), QString(), 1.3);
    push(row, QStringLiteral("Down"), QString(), 1.3);
    push(row, QStringLiteral("Right"), QString(), 1.3);
    m_rows.append(row);
}

void TouchKeyKeyboard::setSelectedKeys(const QStringList &keys)
{
    if (m_selectedKeys == keys)
        return;
    m_selectedKeys = keys;
    update();
}

void TouchKeyKeyboard::setKeysEnabled(bool enabled)
{
    if (m_keysEnabled == enabled)
        return;
    m_keysEnabled = enabled;
    update();
}

void TouchKeyKeyboard::relayoutKeys()
{
    const qreal gap = 3.0;
    const qreal keyH = qBound<qreal>(20.0, width() / 15.0, 34.0);
    qreal y = 0;
    for (QVector<KeyCap> &row : m_rows) {
        qreal totalUnits = 0;
        for (const KeyCap &cap : row)
            totalUnits += cap.units;
        const qreal usable = width() - gap * (row.size() - 1);
        qreal x = 0;
        for (KeyCap &cap : row) {
            const qreal w = usable * cap.units / totalUnits;
            cap.rect = QRectF(x, y, w, keyH);
            x += w + gap;
        }
        y += keyH + gap;
    }
    // 按布局实际高度占位，避免被压缩或留白一大截；值没变不动，
    // 防止绘制期反复触发布局失效
    const int minHeight = int(y - gap + 0.5);
    if (minimumHeight() != minHeight)
        setMinimumHeight(minHeight);
}

int TouchKeyKeyboard::hitKey(const QPointF &pos) const
{
    for (int r = 0; r < m_rows.size(); ++r) {
        const QVector<KeyCap> &row = m_rows.at(r);
        for (int i = 0; i < row.size(); ++i) {
            if (row.at(i).rect.contains(pos))
                return r * 1000 + i; // 行 × 1000 + 列，展开成扁平下标
        }
    }
    return -1;
}

void TouchKeyKeyboard::toggleKey(int index)
{
    const int rowIdx = index / 1000;
    const int keyIdx = index % 1000;
    if (rowIdx < 0 || rowIdx >= m_rows.size())
        return;
    const QVector<KeyCap> &row = m_rows.at(rowIdx);
    if (keyIdx < 0 || keyIdx >= row.size())
        return;

    const QString key = row.at(keyIdx).key;
    // 点一下选中、再点一下取消；点选顺序就是组合键里的顺序
    if (m_selectedKeys.contains(key))
        m_selectedKeys.removeAll(key);
    else
        m_selectedKeys.append(key);
    emit selectionChanged(m_selectedKeys);
    update();
}

bool TouchKeyKeyboard::event(QEvent *event)
{
    if (!m_keysEnabled)
        return QWidget::event(event);

    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel: {
        auto *touch = static_cast<QTouchEvent *>(event);
        for (const QEventPoint &point : touch->points()) {
            if (point.state() == QEventPoint::Pressed) {
                const int index = hitKey(point.position());
                if (index >= 0)
                    toggleKey(index);
            }
        }
        event->accept();
        return true;
    }
    default:
        return QWidget::event(event);
    }
}

void TouchKeyKeyboard::mousePressEvent(QMouseEvent *event)
{
    if (!m_keysEnabled)
        return;
    const int index = hitKey(event->position());
    if (index >= 0)
        toggleKey(index);
    event->accept();
}

void TouchKeyKeyboard::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // 先按新宽度把占位高度算出来：布局要拿这个最小高度排下面这块，
    // 不然画布会先把整块高度吃掉，键盘的最后几行被切在外面
    relayoutKeys();
}

void TouchKeyKeyboard::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    relayoutKeys();

    if (!m_keysEnabled)
        painter.setOpacity(0.35); // 不可选时整块键盘置灰

    ThemeManager *tm = ThemeManager::instance();
    const bool isLight = (tm->currentTheme() == ThemeManager::LightTheme);
    const QColor capFill = isLight ? QColor(236, 238, 242, 235) : QColor(58, 60, 66, 225);
    const QColor capBorder = isLight ? QColor(205, 208, 214, 255) : QColor(86, 88, 95, 255);
    const QColor capText = isLight ? QColor(51, 51, 51) : QColor(232, 232, 232);
    const QColor selectedFill(tm->currentThemeColor());

    QFont font = this->font();
    font.setPixelSize(11);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);

    for (const QVector<KeyCap> &row : m_rows) {
        for (const KeyCap &cap : row) {
            const bool selected = m_selectedKeys.contains(cap.key);
            QPainterPath path;
            path.addRoundedRect(cap.rect, 5, 5);
            painter.fillPath(path, selected ? selectedFill : capFill);
            painter.setPen(QPen(selected ? selectedFill.darker(130) : capBorder, 1));
            painter.drawPath(path);

            painter.setPen(selected ? QColor(255, 255, 255) : capText);
            painter.drawText(cap.rect, Qt::AlignCenter, cap.display);
        }
    }
}

// ── 编辑器弹窗 ──

TouchLayoutEditorDialog::TouchLayoutEditorDialog(QWidget *parent)
    : AppDialogBase(parent)
{
    setObjectName(QStringLiteral("touchLayoutEditorDialog"));
    setWindowTitle(tr("自定义键位布局"));

    m_profileId = activeLayoutProfileId();
    m_layout = touchLayout();

    QWidget *card = new QWidget(this);
    card->setObjectName(QStringLiteral("touchLayoutEditorCard"));
    m_card = card;
    // 尺寸交给 applyWindowedCardSize()：按屏幕 / 宿主窗口的空间尽量开大
    applyWindowedCardSize();

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(22, 18, 22, 18);
    cardLayout->setSpacing(10);
    m_cardLayout = cardLayout;

    QLabel *title = new QLabel(windowTitle(), card);
    title->setObjectName(QStringLiteral("appDialogTitleLabel"));
    m_title = title;

    // 标题行：普通模式显示标题；全屏时标题让位给一行提示，右侧始终有全屏开关
    QHBoxLayout *titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);
    titleRow->addWidget(title);
    m_fullscreenHint = new QLabel(tr("拖动按钮调整位置"), card);
    m_fullscreenHint->setObjectName(QStringLiteral("touchLayoutFullscreenHint"));
    m_fullscreenHint->setVisible(false);
    titleRow->addWidget(m_fullscreenHint);
    titleRow->addStretch();
    m_fullscreenBtn = new QPushButton(tr("全屏"), card);
    m_fullscreenBtn->setObjectName(QStringLiteral("appDialogBtn"));
    m_fullscreenBtn->setToolTip(tr("画布铺满整个屏幕，按手机屏幕比例拖放按钮；再点一次或按返回键退出全屏"));
    titleRow->addWidget(m_fullscreenBtn);
    cardLayout->addLayout(titleRow);

    // ── 键位方案：同时保存好几套布局，选哪套改哪套、保存后游戏里就用哪套 ──
    QWidget *profileBar = new QWidget(card);
    profileBar->setObjectName(QStringLiteral("touchLayoutProfileBar"));
    m_profileBar = profileBar;
    QHBoxLayout *profileRow = new QHBoxLayout(profileBar);
    profileRow->setContentsMargins(0, 0, 0, 0);
    profileRow->setSpacing(6);
    // 手机竖屏宽度紧张：这一行只占「方案 + 下拉 + 三个短按钮」，
    // 按钮具体做什么放在提示里说
    QLabel *profileLabel = new QLabel(tr("方案"), profileBar);
    profileRow->addWidget(profileLabel);
    m_profileCombo = new QComboBox(profileBar);
    m_profileCombo->setMinimumWidth(110);
    // 方案名可能很长：下拉的最小宽度按固定几个字算，名字长了自动省略，
    // 别把这一行撑出屏幕
    m_profileCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_profileCombo->setMinimumContentsLength(6);
    m_profileCombo->setToolTip(tr("切换要编辑的键位方案；保存后这套方案就是游戏里使用的那套"));
    profileRow->addWidget(m_profileCombo, 1);
    m_newProfileBtn = new QPushButton(tr("新建"), profileBar);
    m_newProfileBtn->setToolTip(tr("把当前这套键位另存成一套新方案，原来那套保持不变"));
    m_renameProfileBtn = new QPushButton(tr("改名"), profileBar);
    m_renameProfileBtn->setToolTip(tr("给当前这套键位方案改个名字"));
    m_deleteProfileBtn = new QPushButton(tr("删除"), profileBar);
    m_deleteProfileBtn->setToolTip(tr("删掉当前这套键位方案，至少会保留一套"));
    profileRow->addWidget(m_newProfileBtn);
    profileRow->addWidget(m_renameProfileBtn);
    profileRow->addWidget(m_deleteProfileBtn);
    cardLayout->addWidget(profileBar);

    // 小屏（手机横屏）容不下整块内容：内容装进无框滚动区，滚动浏览
    QScrollArea *scroll = new QScrollArea(card);
    scroll->setObjectName(QStringLiteral("touchLayoutEditorScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget *bodyWidget = new QWidget(scroll);
    bodyWidget->setObjectName(QStringLiteral("touchLayoutEditorBody"));
    QVBoxLayout *bodyLayout = new QVBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(10);

    QHBoxLayout *body = new QHBoxLayout();
    body->setSpacing(14);

    m_canvas = new TouchLayoutCanvas(bodyWidget);
    m_canvas->setMinimumSize(340, 180);
    m_canvas->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_canvas->setMirror(handedness() == Handedness::Left);
    body->addWidget(m_canvas, 3);

    QWidget *panel = new QWidget(bodyWidget);
    panel->setObjectName(QStringLiteral("touchLayoutEditPanel"));
    panel->setFixedWidth(250);
    m_panel = panel;
    QVBoxLayout *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(8);

    m_controlTitle = new QLabel(tr("未选中控件"), panel);
    m_controlTitle->setObjectName(QStringLiteral("touchLayoutControlTitle"));
    panelLayout->addWidget(m_controlTitle);

    panelLayout->addWidget(new QLabel(tr("按钮文字"), panel), 0, Qt::AlignBottom);
    m_labelEdit = new QLineEdit(panel);
    panelLayout->addWidget(m_labelEdit);

    QHBoxLayout *sizeRow = new QHBoxLayout();
    m_sizeSlider = new QSlider(Qt::Horizontal, panel);
    m_sizeSlider->setRange(60, 160);
    m_sizeValue = new QLabel(panel);
    m_sizeValue->setMinimumWidth(40);
    m_sizeValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    sizeRow->addWidget(new QLabel(tr("大小"), panel));
    sizeRow->addWidget(m_sizeSlider, 1);
    sizeRow->addWidget(m_sizeValue);
    panelLayout->addLayout(sizeRow);

    QHBoxLayout *opacityRow = new QHBoxLayout();
    m_opacitySlider = new QSlider(Qt::Horizontal, panel);
    m_opacitySlider->setRange(30, 100);
    m_opacityValue = new QLabel(panel);
    m_opacityValue->setMinimumWidth(40);
    m_opacityValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    opacityRow->addWidget(new QLabel(tr("浓度"), panel));
    opacityRow->addWidget(m_opacitySlider, 1);
    opacityRow->addWidget(m_opacityValue);
    panelLayout->addLayout(opacityRow);

    m_defaultHint = new QLabel(panel);
    m_defaultHint->setObjectName(QStringLiteral("touchLayoutHint"));
    m_defaultHint->setWordWrap(true);
    panelLayout->addWidget(m_defaultHint);

    panelLayout->addWidget(new QLabel(tr("键值绑定（在下方键盘点选，多选即组合键）"), panel), 0, Qt::AlignBottom);
    QHBoxLayout *keyBtnRow = new QHBoxLayout();
    m_clearKeysBtn = new QPushButton(tr("清空键值"), panel);
    keyBtnRow->addWidget(m_clearKeysBtn, 1);
    panelLayout->addLayout(keyBtnRow);

    QHBoxLayout *ctrlBtnRow = new QHBoxLayout();
    m_addBtn = new QPushButton(tr("添加按钮"), panel);
    m_deleteBtn = new QPushButton(tr("删除按钮"), panel);
    ctrlBtnRow->addWidget(m_addBtn, 1);
    ctrlBtnRow->addWidget(m_deleteBtn, 1);
    panelLayout->addLayout(ctrlBtnRow);

    panelLayout->addStretch();
    body->addWidget(panel, 0);
    bodyLayout->addLayout(body, 1);

    // ── 可视化电脑键盘：点键选中高亮，多选即组合键 ──
    m_keyKeyboard = new TouchKeyKeyboard(bodyWidget);
    bodyLayout->addWidget(m_keyKeyboard, 0);

    scroll->setWidget(bodyWidget);
    // 滚动区视口别自绘底色，否则卡片圆角内会露出一块异色矩形
    scroll->viewport()->setAutoFillBackground(false);
    cardLayout->addWidget(scroll, 1);

    QHBoxLayout *bottomRow = new QHBoxLayout();
    bottomRow->setSpacing(8);
    m_importFclBtn = new QPushButton(tr("导入 FCL"), card);
    m_importFclBtn->setObjectName(QStringLiteral("appDialogBtn"));
    m_importFclBtn->setToolTip(tr("选择一个 FCL 的键位布局文件（.json），把它的按键和摇杆搬过来"));
    m_downloadFclBtn = new QPushButton(tr("下载布局"), card);
    m_downloadFclBtn->setObjectName(QStringLiteral("appDialogBtn"));
    m_downloadFclBtn->setToolTip(tr("从 FCL 官方布局仓库里挑一套现成的键位，下载后可直接使用"));
    m_resetBtn = new QPushButton(tr("恢复默认布局"), card);
    m_saveBtn = new QPushButton(tr("保存"), card);
    m_saveBtn->setObjectName(QStringLiteral("appDialogBtnPrimary"));
    m_saveBtn->setToolTip(tr("把当前画布存进这套方案，并设为游戏里使用的那套"));
    QPushButton *cancelBtn = new QPushButton(tr("取消"), card);
    cancelBtn->setObjectName(QStringLiteral("appDialogBtn"));
    bottomRow->addWidget(m_importFclBtn);
    bottomRow->addWidget(m_downloadFclBtn);
    bottomRow->addWidget(m_resetBtn);
    bottomRow->addStretch();
    bottomRow->addWidget(m_saveBtn);
    bottomRow->addWidget(cancelBtn);
    cardLayout->addLayout(bottomRow);

    QGridLayout *main = new QGridLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addWidget(card, 0, 0, Qt::AlignCenter);
    m_mainLayout = main;

    // ── 画布 ↔ 属性面板 ──
    connect(m_canvas, &TouchLayoutCanvas::selectionChanged,
            this, &TouchLayoutEditorDialog::onSelectionChanged);
    connect(m_canvas, &TouchLayoutCanvas::controlMoved, this,
            [this](int index, qreal x, qreal y) {
                if (index >= 0 && index < m_layout.size()) {
                    m_layout[index].x = x;
                    m_layout[index].y = y;
                }
            });

    // ── 属性面板改动实时写回布局 ──
    connect(m_labelEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (m_updatingPanel || m_selected < 0 || m_selected >= m_layout.size())
            return;
        if (!m_layout[m_selected].joystick) {
            m_layout[m_selected].label = text;
            updateCanvas();
        }
    });
    connect(m_sizeSlider, &QSlider::valueChanged, this, [this](int value) {
        m_sizeValue->setText(tr("%1%").arg(value));
        if (m_updatingPanel || m_selected < 0 || m_selected >= m_layout.size())
            return;
        m_layout[m_selected].size = value;
        updateCanvas();
    });
    connect(m_opacitySlider, &QSlider::valueChanged, this, [this](int value) {
        m_opacityValue->setText(tr("%1%").arg(value));
        if (m_updatingPanel || m_selected < 0 || m_selected >= m_layout.size())
            return;
        m_layout[m_selected].opacity = value;
        updateCanvas();
    });
    connect(m_keyKeyboard, &TouchKeyKeyboard::selectionChanged,
            this, &TouchLayoutEditorDialog::onKeyboardSelectionChanged);
    connect(m_clearKeysBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onClearKeys);
    connect(m_addBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onAddButton);
    connect(m_deleteBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onDeleteButton);
    connect(m_resetBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onResetLayout);
    connect(m_importFclBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onImportFclLayout);
    connect(m_downloadFclBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onDownloadFclLayout);
    connect(m_saveBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onSave);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_fullscreenBtn, &QPushButton::clicked, this,
            [this]() { setFullscreenEditing(!m_fullscreen); });
    connect(m_profileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TouchLayoutEditorDialog::onProfileChanged);
    connect(m_newProfileBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onNewProfile);
    connect(m_renameProfileBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onRenameProfile);
    connect(m_deleteProfileBtn, &QPushButton::clicked,
            this, &TouchLayoutEditorDialog::onDeleteProfile);

    m_canvas->setLayout(m_layout);
    reloadProfileCombo();
    refreshPropertyPanel();
    initStyle();
    // 记住上次是否全屏编辑，下次打开直接沿用
    setFullscreenEditing(layoutEditorFullscreen());
}

void TouchLayoutEditorDialog::onSelectionChanged(int index)
{
    m_selected = index;
    refreshPropertyPanel();
}

void TouchLayoutEditorDialog::onAddButton()
{
    TouchControl control;
    control.id = nextCustomControlId(m_layout);
    control.label = tr("按钮%1").arg(control.id.mid(7).toInt());
    control.action = QStringLiteral("custom");
    control.x = 0.5;
    control.y = 0.45;
    control.size = 100;
    control.opacity = 85;
    m_layout.append(control);

    m_selected = m_layout.size() - 1;
    updateCanvas();
    m_canvas->setSelectedIndex(m_selected);
    refreshPropertyPanel();
}

void TouchLayoutEditorDialog::onDeleteButton()
{
    if (m_selected < 0 || m_selected >= m_layout.size())
        return;
    if (m_layout[m_selected].joystick)
        return; // 摇杆是移动核心，不允许删
    m_layout.remove(m_selected);
    m_selected = -1;
    updateCanvas();
    m_canvas->setSelectedIndex(-1);
    refreshPropertyPanel();
}

void TouchLayoutEditorDialog::onResetLayout()
{
    m_layout = defaultTouchLayout();
    m_selected = -1;
    m_canvas->setMirror(handedness() == Handedness::Left);
    updateCanvas();
    m_canvas->setSelectedIndex(-1);
    refreshPropertyPanel();
}

void TouchLayoutEditorDialog::onSave()
{
    // 写进当前编辑的那套方案，并把它设为游戏里使用的那套
    if (!updateLayoutProfile(m_profileId, QString(), m_layout, true))
        setTouchLayout(m_layout);
    accept();
}

void TouchLayoutEditorDialog::onImportFclLayout()
{
    // 手机上优先打开 FCL 自己的布局目录，玩家直接在 FCL 里做的布局就在这里
    QString startDir = FclLayout::localLayoutDir();
    if (startDir.isEmpty())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (startDir.isEmpty())
        startDir = QDir::homePath();
    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择 FCL 布局文件"), startDir,
        tr("FCL 布局 (*.json);;所有文件 (*.*)"));
    if (path.isEmpty())
        return;

    const FclLayout::ImportResult result = FclLayout::importFile(path);
    if (!result.ok) {
        AppMessageBox::warning(this, tr("导入失败"), result.error);
        return;
    }
    applyImportedLayout(result.controls,
                        result.name.isEmpty() ? QFileInfo(path).completeBaseName() : result.name,
                        result.warnings);
}

void TouchLayoutEditorDialog::onDownloadFclLayout()
{
    FclLayoutDownloadDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted || dialog.layout().isEmpty())
        return;
    applyImportedLayout(dialog.layout(), dialog.layoutName(), dialog.warnings());
}

void TouchLayoutEditorDialog::applyImportedLayout(
    const QVector<MobileControlSettings::TouchControl> &controls,
    const QString &name, const QStringList &warnings)
{
    m_layout = controls;
    m_selected = -1;
    updateCanvas();
    m_canvas->setSelectedIndex(-1);
    refreshPropertyPanel();

    QString message = name.isEmpty()
        ? tr("已导入 %1 个控件。").arg(m_layout.size())
        : tr("已导入「%1」，共 %2 个控件。").arg(name).arg(m_layout.size());
    if (!warnings.isEmpty())
        message += QStringLiteral("\n\n") + warnings.join(QStringLiteral("\n"));
    message += QStringLiteral("\n\n") + tr("位置不合适可以直接在预览里拖动微调，满意后点「保存」。");
    AppMessageBox::information(this, tr("导入 FCL 布局"), message);
}

// ── 键位方案 ──

QString TouchLayoutEditorDialog::currentProfileName() const
{
    const QVector<TouchLayoutProfile> profiles = touchLayoutProfiles();
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id == m_profileId)
            return profile.name;
    }
    return tr("当前方案");
}

void TouchLayoutEditorDialog::reloadProfileCombo()
{
    const QVector<TouchLayoutProfile> profiles = touchLayoutProfiles();
    const QSignalBlocker blocker(m_profileCombo);
    m_profileCombo->clear();
    for (const TouchLayoutProfile &profile : profiles)
        m_profileCombo->addItem(profile.name, profile.id);

    int index = m_profileCombo->findData(m_profileId);
    if (index < 0 && m_profileCombo->count() > 0) {
        index = 0;
        m_profileId = m_profileCombo->itemData(0).toString();
    }
    if (index >= 0)
        m_profileCombo->setCurrentIndex(index);

    m_deleteProfileBtn->setEnabled(profiles.size() > 1);
}

void TouchLayoutEditorDialog::loadProfileIntoCanvas(const QString &id)
{
    const QVector<TouchLayoutProfile> profiles = touchLayoutProfiles();
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id != id)
            continue;
        m_profileId = profile.id;
        m_layout = profile.controls.isEmpty() ? defaultTouchLayout() : profile.controls;
        m_selected = -1;
        m_canvas->setMirror(handedness() == Handedness::Left);
        updateCanvas();
        m_canvas->setSelectedIndex(-1);
        refreshPropertyPanel();
        return;
    }
}

bool TouchLayoutEditorDialog::canvasModified() const
{
    const QVector<TouchLayoutProfile> profiles = touchLayoutProfiles();
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id != m_profileId)
            continue;
        const QVector<TouchControl> saved =
            profile.controls.isEmpty() ? defaultTouchLayout() : profile.controls;
        return !sameControlList(m_layout, saved);
    }
    return true;
}

void TouchLayoutEditorDialog::onProfileChanged(int index)
{
    const QString id = m_profileCombo->itemData(index).toString();
    if (id.isEmpty() || id == m_profileId)
        return;

    if (canvasModified()) {
        const AppMessageBox::StandardButton answer = AppMessageBox::question(
            this, tr("切换键位方案"),
            tr("「%1」还有没保存的改动，切换后会丢掉，确定切换吗？").arg(currentProfileName()),
            AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
        if (answer != AppMessageBox::Yes) {
            reloadProfileCombo(); // 选择退回当前方案
            return;
        }
    }

    loadProfileIntoCanvas(id);
    reloadProfileCombo();
}

void TouchLayoutEditorDialog::onNewProfile()
{
    const int count = touchLayoutProfiles().size();
    const QString suggested = uniqueLayoutProfileName(tr("方案%1").arg(count + 1));
    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("新建键位方案"), tr("方案名称"),
                                                 QLineEdit::Normal, suggested, &ok);
    if (!ok)
        return;
    QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        trimmed = suggested;

    // 新方案的内容就是画布当前这套：先存下来，接着改的就是它。
    // 这里先不改游戏里用的方案，点「保存」才切过去，中途取消不会换掉正在用的键位
    const QString id = addLayoutProfile(trimmed, m_layout, false);
    if (id.isEmpty())
        return;
    m_profileId = id;
    reloadProfileCombo();
    refreshPropertyPanel();
}

void TouchLayoutEditorDialog::onRenameProfile()
{
    if (m_profileId.isEmpty())
        return;
    const QString oldName = currentProfileName();
    bool ok = false;
    const QString name = AppInputDialog::getText(this, tr("重命名键位方案"), tr("方案名称"),
                                                 QLineEdit::Normal, oldName, &ok);
    const QString trimmed = name.trimmed();
    if (!ok || trimmed.isEmpty() || trimmed == oldName)
        return;
    if (renameLayoutProfile(m_profileId, trimmed))
        reloadProfileCombo();
}

void TouchLayoutEditorDialog::onDeleteProfile()
{
    const QVector<TouchLayoutProfile> profiles = touchLayoutProfiles();
    if (profiles.size() <= 1) {
        AppMessageBox::information(this, tr("删除键位方案"),
                                   tr("至少要保留一套键位方案，不能全部删掉。"));
        return;
    }

    const AppMessageBox::StandardButton answer = AppMessageBox::question(
        this, tr("删除键位方案"),
        tr("确定删除「%1」吗？这套键位删掉后找不回来。").arg(currentProfileName()),
        AppMessageBox::Yes | AppMessageBox::No, AppMessageBox::No);
    if (answer != AppMessageBox::Yes)
        return;
    if (!removeLayoutProfile(m_profileId))
        return;

    m_profileId = activeLayoutProfileId();
    loadProfileIntoCanvas(m_profileId);
    reloadProfileCombo();
}

void TouchLayoutEditorDialog::applyWindowedCardSize()
{
    // 按屏幕可用范围与宿主窗口的 96% 折算，最多 kEditorPreferredSize：
    // 桌子上的大窗口能开到大编辑区，手机上则基本铺满，都不会撑出窗口
    QSize preferred = kEditorPreferredSize;
    const QSize screenAvail = UiMetrics::fitToScreen(this, QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
    if (!screenAvail.isEmpty())
        preferred = preferred.boundedTo(screenAvail);
    if (QWidget *host = parentWidget() ? parentWidget()->window() : nullptr) {
        preferred = preferred.boundedTo(
            QSize(host->width() * 24 / 25, host->height() * 24 / 25));
    }

    m_normalMaxSize = kEditorPreferredSize.expandedTo(preferred);
    // 空间太小（小窗口 / 竖屏手机）时别硬撑，保持卡片按内容自适应
    m_normalMinSize = (preferred.width() >= kEditorMinComfortWidth
                       && preferred.height() >= kEditorMinComfortHeight)
        ? preferred : QSize(0, 0);

    m_card->setMaximumSize(m_normalMaxSize);
    m_card->setMinimumSize(m_normalMinSize);
}

void TouchLayoutEditorDialog::setFullscreenEditing(bool on)
{
    if (m_fullscreen == on)
        return;
    m_fullscreen = on;
    if (layoutEditorFullscreen() != on)
        setLayoutEditorFullscreen(on);

    // 全屏时卡片铺满整个弹窗，退出后回到居中的默认尺寸
    if (on) {
        m_card->setMinimumSize(0, 0);
        m_card->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    } else {
        applyWindowedCardSize();
    }
    m_mainLayout->removeWidget(m_card);
    m_mainLayout->addWidget(m_card, 0, 0,
                            on ? Qt::Alignment() : Qt::Alignment(Qt::AlignCenter));

    // 标题行、属性面板、电脑键盘都让位给画布：全屏只专注拖位置
    m_title->setVisible(!on);
    m_fullscreenHint->setVisible(on);
    m_panel->setVisible(!on);
    m_keyKeyboard->setVisible(!on);
    m_profileBar->setVisible(!on);

    // 全屏时收掉卡片留白，画布能占到的区域更大
    m_cardLayout->setContentsMargins(on ? 6 : 22, on ? 6 : 18,
                                     on ? 6 : 22, on ? 6 : 18);

    // 全屏时去掉圆角与描边，画面一直铺到屏幕边缘
    m_card->setProperty("fullscreen", on);
    m_card->style()->unpolish(m_card);
    m_card->style()->polish(m_card);

    m_fullscreenBtn->setText(on ? tr("退出全屏") : tr("全屏"));
    m_fullscreenBtn->setToolTip(on
        ? tr("回到普通编辑界面，属性面板和键盘会重新出现")
        : tr("画布铺满整个屏幕，按手机屏幕比例拖放按钮；再点一次或按返回键退出全屏"));

    m_mainLayout->activate();
    m_card->updateGeometry();

    // 全屏期间可能改过选中项，退出时把右侧面板同步回当前控件
    if (!on)
        refreshPropertyPanel();
}

void TouchLayoutEditorDialog::keyPressEvent(QKeyEvent *event)
{
    // F11（电脑）与 Esc / 安卓返回键都能切换全屏；全屏时 Esc 先退出全屏
    if (event->key() == Qt::Key_F11) {
        setFullscreenEditing(!m_fullscreen);
        event->accept();
        return;
    }
    if (m_fullscreen
        && (event->key() == Qt::Key_Escape || event->key() == Qt::Key_Back)) {
        setFullscreenEditing(false);
        event->accept();
        return;
    }
    AppDialogBase::keyPressEvent(event);
}

void TouchLayoutEditorDialog::onKeyboardSelectionChanged(const QStringList &keys)
{
    if (m_updatingPanel || m_selected < 0 || m_selected >= m_layout.size())
        return;
    TouchControl &control = m_layout[m_selected];
    if (control.joystick)
        return;
    control.comboKeys = keys;
    // 只刷新提示文字和清空按钮，键盘本身就是来源，不回写键盘
    m_updatingPanel = true;
    refreshPropertyPanel();
    m_updatingPanel = false;
}

void TouchLayoutEditorDialog::onClearKeys()
{
    if (m_selected < 0 || m_selected >= m_layout.size())
        return;
    m_layout[m_selected].comboKeys.clear();
    refreshPropertyPanel();
    updateCanvas();
}

void TouchLayoutEditorDialog::refreshKeyboardSelection()
{
    const bool valid = m_selected >= 0 && m_selected < m_layout.size();
    const TouchControl control = valid ? m_layout.at(m_selected) : TouchControl();
    const bool keysEditable = valid && !control.joystick;
    m_keyKeyboard->setKeysEnabled(keysEditable);
    m_keyKeyboard->setSelectedKeys(keysEditable ? control.comboKeys : QStringList());
}

void TouchLayoutEditorDialog::refreshPropertyPanel()
{
    m_updatingPanel = true;

    const bool valid = m_selected >= 0 && m_selected < m_layout.size();
    const TouchControl control = valid ? m_layout.at(m_selected) : TouchControl();

    if (!valid) {
        m_controlTitle->setText(tr("未选中控件"));
        m_defaultHint->setText(tr("在左侧点一下按钮选中它；拖动可以调整位置。"));
    } else if (control.joystick) {
        m_controlTitle->setText(tr("移动摇杆"));
        m_defaultHint->setText(tr("摇杆负责移动走位，位置可以拖动调整，不支持改键值。"));
    } else {
        const QString name = control.label.isEmpty()
            ? defaultActionName(control.action) : control.label;
        m_controlTitle->setText(name.isEmpty() ? tr("自定义按钮") : name);

        if (!control.comboKeys.isEmpty()) {
            QStringList display;
            for (const QString &key : control.comboKeys)
                display << touchKeyDisplayName(key);
            m_defaultHint->setText(tr("按下时发送：%1").arg(display.join(QStringLiteral(" + "))));
        } else if (control.action == QLatin1String("custom")) {
            m_defaultHint->setText(tr("还没绑定键值，按下不会发送按键；在下方键盘点选。"));
        } else {
            m_defaultHint->setText(tr("默认键值：%1（%2）")
                .arg(defaultActionName(control.action),
                     defaultActionKeys(control.action)));
        }
    }

    m_labelEdit->setEnabled(valid && !control.joystick);
    m_labelEdit->setText(valid && !control.joystick ? control.label : QString());
    m_labelEdit->setPlaceholderText(valid && !control.joystick
        ? tr("按钮上显示的文字") : QString());
    m_sizeSlider->setEnabled(valid);
    m_opacitySlider->setEnabled(valid);
    if (valid) {
        m_sizeSlider->setValue(control.size);
        m_opacitySlider->setValue(control.opacity);
    }
    m_sizeValue->setText(tr("%1%").arg(m_sizeSlider->value()));
    m_opacityValue->setText(tr("%1%").arg(m_opacitySlider->value()));

    m_clearKeysBtn->setEnabled(valid && !control.joystick && !control.comboKeys.isEmpty());
    m_deleteBtn->setEnabled(valid && !control.joystick);
    refreshKeyboardSelection();

    m_updatingPanel = false;
}

void TouchLayoutEditorDialog::updateCanvas()
{
    m_canvas->setLayout(m_layout);
}

void TouchLayoutEditorDialog::initStyle()
{
    ThemeManager *tm = ThemeManager::instance();
    const QString themeColor = tm->currentThemeColor();
    const QString themeHover = tm->getThemeColorHover();
    const bool isLight = (tm->currentTheme() == ThemeManager::LightTheme);

    const QString cardBg     = isLight ? "rgba(255, 255, 255, 244)" : "rgba(46, 46, 50, 244)";
    const QString cardBorder = isLight ? "rgba(210, 210, 210, 220)" : "rgba(92, 92, 98, 220)";
    const QString titleColor = isLight ? "#1a1a1a" : "#f2f2f2";
    const QString textColor  = isLight ? "#333333" : "#e8e8e8";
    const QString hintColor  = isLight ? "#777777" : "#9a9aa2";
    const QString fieldBg    = isLight ? "#f5f5f5" : "#3b3b40";
    const QString fieldBorder = isLight ? "#d4d4d4" : "#55555a";
    const QString btnText    = isLight ? "#333333" : "#e8e8e8";

    const QString style = QString(
        "QWidget#touchLayoutEditorCard {"
        "    background-color: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 16px;"
        "}"
        /* 全屏编辑：卡片铺满屏幕，去掉圆角描边 */
        "QWidget#touchLayoutEditorCard[fullscreen=\"true\"] {"
        "    border: none;"
        "    border-radius: 0;"
        "}"
        "QLabel#appDialogTitleLabel {"
        "    color: %3;"
        "    background-color: transparent;"
        "    font-size: 15px;"
        "    font-weight: bold;"
        "}"
        "QScrollArea#touchLayoutEditorScroll {"
        "    background-color: transparent;"
        "    border: none;"
        "}"
        "QWidget#touchLayoutEditorBody {"
        "    background-color: transparent;"
        "}"
        "QWidget#touchLayoutEditPanel {"
        "    background-color: transparent;"
        "}"
        "QWidget#touchLayoutEditPanel QLabel {"
        "    color: %4;"
        "    background-color: transparent;"
        "    font-size: 12px;"
        "}"
        "QLabel#touchLayoutControlTitle {"
        "    color: %3;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "}"
        "QLabel#touchLayoutFullscreenHint {"
        "    color: %5;"
        "    font-size: 12px;"
        "    background-color: transparent;"
        "}"
        "QLabel#touchLayoutHint {"
        "    color: %5;"
        "    font-size: 11px;"
        "}"
        "QWidget#touchLayoutEditPanel QLineEdit {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 8px;"
        "    color: %4;"
        "    padding: 4px 8px;"
        "    font-size: 12px;"
        "}"
        "QWidget#touchLayoutEditPanel QPushButton {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 10px;"
        "    color: %8;"
        "    padding: 6px 10px;"
        "    font-size: 12px;"
        "}"
        "QWidget#touchLayoutEditPanel QPushButton:hover {"
        "    background-color: rgba(0,0,0,28);"
        "}"
        /* 顶部键位方案栏：下拉选方案 + 新建 / 重命名 / 删除 */
        "QWidget#touchLayoutProfileBar {"
        "    background-color: transparent;"
        "}"
        "QWidget#touchLayoutProfileBar QLabel {"
        "    color: %4;"
        "    background-color: transparent;"
        "    font-size: 12px;"
        "}"
        "QWidget#touchLayoutProfileBar QPushButton {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 10px;"
        "    color: %8;"
        "    padding: 5px 12px;"
        "    font-size: 12px;"
        "    min-width: 0px;"
        "}"
        "QWidget#touchLayoutProfileBar QPushButton:hover {"
        "    background-color: rgba(0,0,0,28);"
        "}"
        "QWidget#touchLayoutProfileBar QPushButton:disabled {"
        "    color: %5;"
        "}"
        "QPushButton#appDialogBtn {"
        "    background-color: %6;"
        "    border: 1px solid %7;"
        "    border-radius: 12px;"
        "    color: %8;"
        "    padding: 7px 22px;"
        "    font-size: 13px;"
        "}"
        "QPushButton#appDialogBtn:hover {"
        "    background-color: rgba(0,0,0,28);"
        "}"
        "QPushButton#appDialogBtnPrimary {"
        "    background-color: %9;"
        "    border: 1px solid %9;"
        "    border-radius: 12px;"
        "    color: #ffffff;"
        "    padding: 7px 26px;"
        "    font-size: 13px;"
        "}"
        "QPushButton#appDialogBtnPrimary:hover {"
        "    background-color: %10;"
        "    border-color: %10;"
        "}"
    ).arg(cardBg, cardBorder, titleColor, textColor, hintColor,
          fieldBg, fieldBorder, btnText, themeColor, themeHover);

    setStyleSheet(style);
}
