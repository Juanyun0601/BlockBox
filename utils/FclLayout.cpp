/**
 * @file   FclLayout.cpp
 * @brief  FCL（Fold Craft Launcher）触控布局的读取与转换实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "utils/FclLayout.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSet>
#include <QtMath>

namespace FclLayout {

namespace {

/// 换算时假设的横屏屏幕：高 / 宽。FCL 的尺寸存的是相对屏幕宽或高的千分比，
/// 方块盒子的按钮大小是相对短边的百分比，两者之间要用它折算。
constexpr qreal kHeightOverWidth = 0.5;      // 约为 18:9 手机横屏
/// 假设的屏幕短边像素：方块盒子按钮基准半径经验值在 1080p 上封顶 72px
constexpr qreal kAssumedScreenHeight = 1080.0;
/// 布局坐标比例限制（和编辑器里拖动时的边界一致）
constexpr qreal kMinX = 0.03, kMaxX = 0.97;
constexpr qreal kMinY = 0.05, kMaxY = 0.95;

/// FCL 的位置 / 尺寸：wr、hr 是控件宽高相对屏幕宽高的比例
struct Geometry
{
    qreal cx = 0.5; ///< 中心点横坐标（屏幕比例）
    qreal cy = 0.5; ///< 中心点纵坐标（屏幕比例）
    qreal wr = 0.0; ///< 宽 / 屏宽
    qreal hr = 0.0; ///< 高 / 屏高
};

/// FCL 的尺寸是千分比 + 参考轴（屏幕宽 / 屏幕高），这里拆成相对屏宽与屏高的比例
struct RelativeSize
{
    qreal width = 0.0;  ///< 宽 / 屏宽
    qreal height = 0.0; ///< 高 / 屏高
};

RelativeSize readRelativeSize(const QJsonObject &baseInfo, const char *key, qreal fallback)
{
    RelativeSize size;
    const QJsonObject sizeObj = baseInfo.value(QLatin1String(key)).toObject();
    const QString reference = sizeObj.value(QStringLiteral("reference")).toString();
    const qreal permille = sizeObj.value(QStringLiteral("size")).toDouble(0.0);
    const qreal relative = permille > 0.0 ? permille / 1000.0 : fallback;
    if (reference == QLatin1String("SCREEN_HEIGHT")) {
        // 相对屏高：换成占屏宽要乘高宽比，换成占屏高就是原值
        size.width = relative * kHeightOverWidth;
        size.height = relative;
    } else {
        size.width = relative;
        size.height = relative / kHeightOverWidth;
    }
    return size;
}

Geometry readGeometry(const QJsonObject &obj)
{
    Geometry geo;
    const QJsonObject baseInfo = obj.value(QStringLiteral("baseInfo")).toObject();
    if (baseInfo.isEmpty())
        return geo;

    const qreal px = qBound<qreal>(0.0, baseInfo.value(QStringLiteral("xPosition")).toDouble(0.0) / 1000.0, 1.0);
    const qreal py = qBound<qreal>(0.0, baseInfo.value(QStringLiteral("yPosition")).toDouble(0.0) / 1000.0, 1.0);

    const QString sizeType = baseInfo.value(QStringLiteral("sizeType")).toString();
    if (sizeType == QLatin1String("ABSOLUTE")) {
        // 绝对尺寸写的是 dp，按常见手机密度折算成屏高的比例
        const qreal density = 2.75;
        const qreal widthDp = baseInfo.value(QStringLiteral("absoluteWidth")).toDouble(50.0);
        const qreal heightDp = baseInfo.value(QStringLiteral("absoluteHeight")).toDouble(50.0);
        const qreal screenWidth = kAssumedScreenHeight / kHeightOverWidth;
        geo.wr = qBound<qreal>(0.0, widthDp * density / screenWidth, 1.0);
        geo.hr = qBound<qreal>(0.0, heightDp * density / kAssumedScreenHeight, 1.0);
    } else {
        const RelativeSize widthSize = readRelativeSize(baseInfo, "percentageWidth", 0.05);
        const RelativeSize heightSize = readRelativeSize(baseInfo, "percentageHeight", 0.05);
        geo.wr = qBound<qreal>(0.0, widthSize.width, 1.0);
        geo.hr = qBound<qreal>(0.0, heightSize.height, 1.0);
    }

    // FCL 的 xPosition / yPosition 是控件左上角在「屏幕 - 控件」范围内的千分比，
    // 方块盒子存的是中心点，所以要先加半个控件再除回屏幕
    geo.cx = qBound(kMinX, (1.0 - geo.wr) * px + geo.wr / 2.0, kMaxX);
    geo.cy = qBound(kMinY, (1.0 - geo.hr) * py + geo.hr / 2.0, kMaxY);
    return geo;
}

/// 尺寸比例 → 方块盒子的按钮大小百分比（100 = 标准大小）
int sizePercent(const Geometry &geo)
{
    // 方块盒子半径 = 基准半径（短边 / 13）× 大小%；换算后正好是 650 × 高度比例
    const int value = qRound(650.0 * geo.hr);
    return qBound(60, value, 160);
}

int alphaOfColor(const QJsonValue &value)
{
    if (!value.isDouble())
        return -1;
    // FCL 的颜色是 ARGB 整数（可能是负数）
    const qint64 color = static_cast<qint64>(value.toDouble());
    return int((color >> 24) & 0xFF);
}

/// 样式表：名字 → 不透明度（由填充色的 alpha 折算）
QHash<QString, int> readButtonStyles(const QJsonObject &root)
{
    QHash<QString, int> styles;
    const QJsonArray array = root.value(QStringLiteral("buttonStyles")).toArray();
    for (const QJsonValue &value : array) {
        const QJsonObject style = value.toObject();
        const QString name = style.value(QStringLiteral("name")).toString();
        if (name.isEmpty())
            continue;
        const int alpha = alphaOfColor(style.value(QStringLiteral("fillColor")));
        if (alpha >= 0)
            styles.insert(name, alpha);
    }
    return styles;
}

/// 控件样式的不透明度：填充色全透明时按半透明描边按钮处理
int opacityForAlpha(int alpha)
{
    if (alpha < 0)
        return 85;
    if (alpha == 0)
        return 60;
    return qBound(30, qRound(alpha * 100.0 / 255.0), 100);
}

/**
 * 一个 FCL 按钮事件里的键值：按下、单击、双击、长按里取第一组非空的。
 * FCL 里不少布局把键值只写在 clickEvent 上，只读 pressEvent 会漏掉一半按钮。
 */
QList<int> readKeycodes(const QJsonObject &event)
{
    const char *const keys[] = {"pressEvent", "clickEvent", "doubleClickEvent", "longPressEvent"};
    for (const char *key : keys) {
        const QJsonObject sub = event.value(QLatin1String(key)).toObject();
        const QJsonArray codes = sub.value(QStringLiteral("outputKeycodes")).toArray();
        QList<int> result;
        for (const QJsonValue &code : codes) {
            const int value = code.toInt(-1);
            if (value >= 0)
                result.append(value);
        }
        if (!result.isEmpty())
            return result;
    }
    return QList<int>();
}

/**
 * 这个按钮是不是只做「打开菜单 / 切换鼠标 / 弹输入框 / 切换布局层」这类事。
 * 这些开关可能写在按下、单击、双击或长按任意一组事件里（切换布局层常见于单击），
 * 四种都要看，否则会把菜单层的文字按钮当成普通按钮导进来。
 */
bool hasNonKeyAction(const QJsonObject &event)
{
    const char *const keys[] = {"pressEvent", "clickEvent", "doubleClickEvent", "longPressEvent"};
    for (const char *key : keys) {
        const QJsonObject sub = event.value(QLatin1String(key)).toObject();
        if (sub.isEmpty())
            continue;
        if (sub.value(QStringLiteral("openMenu")).toBool()
            || sub.value(QStringLiteral("switchTouchMode")).toBool()
            || sub.value(QStringLiteral("switchMouseMode")).toBool()
            || sub.value(QStringLiteral("input")).toBool()
            || sub.value(QStringLiteral("quickInput")).toBool())
            return true;
        if (!sub.value(QStringLiteral("bindViewGroup")).toArray().isEmpty())
            return true;
    }
    return false;
}

} // namespace

// ── 键值 ──

bool isMouseCode(int code)
{
    return code >= 1000 && code <= 1004;
}

QString keyNameForCode(int code)
{
    // 字母
    switch (code) {
    case 16: return QStringLiteral("Q");
    case 17: return QStringLiteral("W");
    case 18: return QStringLiteral("E");
    case 19: return QStringLiteral("R");
    case 20: return QStringLiteral("T");
    case 21: return QStringLiteral("Y");
    case 22: return QStringLiteral("U");
    case 23: return QStringLiteral("I");
    case 24: return QStringLiteral("O");
    case 25: return QStringLiteral("P");
    case 30: return QStringLiteral("A");
    case 31: return QStringLiteral("S");
    case 32: return QStringLiteral("D");
    case 33: return QStringLiteral("F");
    case 34: return QStringLiteral("G");
    case 35: return QStringLiteral("H");
    case 36: return QStringLiteral("J");
    case 37: return QStringLiteral("K");
    case 38: return QStringLiteral("L");
    case 44: return QStringLiteral("Z");
    case 45: return QStringLiteral("X");
    case 46: return QStringLiteral("C");
    case 47: return QStringLiteral("V");
    case 48: return QStringLiteral("B");
    case 49: return QStringLiteral("N");
    case 50: return QStringLiteral("M");
    // 数字行
    case 2:  return QStringLiteral("1");
    case 3:  return QStringLiteral("2");
    case 4:  return QStringLiteral("3");
    case 5:  return QStringLiteral("4");
    case 6:  return QStringLiteral("5");
    case 7:  return QStringLiteral("6");
    case 8:  return QStringLiteral("7");
    case 9:  return QStringLiteral("8");
    case 10: return QStringLiteral("9");
    case 11: return QStringLiteral("0");
    // 功能键与编辑键
    case 1:  return QStringLiteral("Esc");
    case 14: return QStringLiteral("Backspace");
    case 15: return QStringLiteral("Tab");
    case 28: return QStringLiteral("Enter");
    case 42: return QStringLiteral("Shift");
    case 54: return QStringLiteral("Shift");
    case 29: return QStringLiteral("Ctrl");
    case 97: return QStringLiteral("Ctrl");
    case 56: return QStringLiteral("Alt");
    case 100: return QStringLiteral("Alt");
    case 57: return QStringLiteral("Space");
    case 58: return QStringLiteral("CapsLock");
    case 59: case 60: case 61: case 62: case 63:
    case 64: case 65: case 66: case 67: case 68:
        return QStringLiteral("F%1").arg(code - 58);
    case 87: return QStringLiteral("F11");
    case 88: return QStringLiteral("F12");
    // 方向键
    case 103: return QStringLiteral("Up");
    case 108: return QStringLiteral("Down");
    case 105: return QStringLiteral("Left");
    case 106: return QStringLiteral("Right");
    // 符号
    case 12: return QStringLiteral("-");
    case 13: return QStringLiteral("=");
    case 26: return QStringLiteral("[");
    case 27: return QStringLiteral("]");
    case 39: return QStringLiteral(";");
    case 40: return QStringLiteral("'");
    case 41: return QStringLiteral("`");
    case 43: return QStringLiteral("\\");
    case 51: return QStringLiteral(",");
    case 52: return QStringLiteral(".");
    case 53: return QStringLiteral("/");
    // 小键盘折算成主键盘
    case 71: return QStringLiteral("7");
    case 72: return QStringLiteral("8");
    case 73: return QStringLiteral("9");
    case 75: return QStringLiteral("4");
    case 76: return QStringLiteral("5");
    case 77: return QStringLiteral("6");
    case 79: return QStringLiteral("1");
    case 80: return QStringLiteral("2");
    case 81: return QStringLiteral("3");
    case 82: return QStringLiteral("0");
    case 83: return QStringLiteral(".");
    case 96: return QStringLiteral("Enter");
    case 98: return QStringLiteral("/");
    default:
        return QString();
    }
}

// ── 布局导入 ──

ImportResult importFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        ImportResult result;
        result.error = QStringLiteral("打不开这个文件：%1").arg(file.errorString());
        return result;
    }
    return importLayout(file.readAll());
}

QString localLayoutDir()
{
    // FCL 把布局存在共享存储的 FCL/control 下；安卓上方块盒子能读到这个目录。
    // 桌面版用 BLOCKBOX_ANDROID_STORAGE 模拟安卓共享存储，方便调试导入。
    QStringList roots;
    const QByteArray overrideRoot = qgetenv("BLOCKBOX_ANDROID_STORAGE");
    if (!overrideRoot.isEmpty())
        roots << QString::fromLocal8Bit(overrideRoot);
    roots << QStringLiteral("/storage/emulated/0") << QStringLiteral("/sdcard");
    for (const QString &root : roots) {
        const QString dir = root + QStringLiteral("/FCL/control");
        if (QDir(dir).exists())
            return dir;
    }
    return QString();
}

ImportResult importLayout(const QByteArray &json)
{
    ImportResult result;

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        result.error = QStringLiteral("不是有效的 JSON 文件：%1").arg(parseError.errorString());
        return result;
    }

    const QJsonObject root = doc.object();
    result.name = root.value(QStringLiteral("name")).toString();
    result.author = root.value(QStringLiteral("author")).toString();
    result.controllerVersion = root.value(QStringLiteral("controllerVersion")).toInt(0);

    if (root.contains(QStringLiteral("mControlDataList"))) {
        result.error = QStringLiteral("这份布局是 FCL 很早期的格式，现在的 FCL 自己也不再读取；"
                                      "请在 FCL 里打开它重新保存 / 导出一次再导入。");
        return result;
    }

    const QJsonArray groups = root.value(QStringLiteral("viewGroups")).toArray();
    if (groups.isEmpty()) {
        result.error = QStringLiteral("文件里没有找到 FCL 的键位数据（viewGroups），"
                                      "可能是别的启动器的布局或文件已损坏。");
        return result;
    }

    // FCL 里所有「可见」的布局组会同时显示在屏幕上，方块盒子没有布局层的概念，
    // 所以把可见组里的控件合并导入；隐藏层的按钮和只在菜单里出现的按钮不导入。
    QVector<QJsonObject> visibleGroups;
    for (const QJsonValue &value : groups) {
        const QJsonObject group = value.toObject();
        if (group.value(QStringLiteral("visibility")).toString() == QLatin1String("INVISIBLE"))
            continue;
        visibleGroups.append(group);
    }
    if (visibleGroups.isEmpty()) {
        result.error = QStringLiteral("这份布局的所有布局组都被隐藏了，没有可用的键位。");
        return result;
    }

    if (visibleGroups.size() == 1) {
        result.groupName = visibleGroups.first().value(QStringLiteral("name")).toString();
    } else {
        result.groupName = QStringLiteral("%1 个布局组").arg(visibleGroups.size());
        result.warnings.append(QStringLiteral("这份布局有 %1 个布局组同时显示，已合并成一个布局导入；"
                                              "隐藏的布局层没有导入。")
                                   .arg(visibleGroups.size()));
    }

    const QHash<QString, int> styles = readButtonStyles(root);
    /// 相同按钮会在多个可见层里重复出现，按「文字 + 键值 + 位置 + 大小」去重
    QSet<QString> seenControls;

    int skippedButtons = 0;
    int unsupportedKeys = 0;
    int emptyButtons = 0;
    int menuButtons = 0;
    int joystickCount = 0;
    int customId = 0;
    bool joystickImported = false;

    for (const QJsonObject &group : visibleGroups) {
        const QJsonObject viewData = group.value(QStringLiteral("viewData")).toObject();

        // ── 摇杆 ──
        const QJsonArray directions = viewData.value(QStringLiteral("directionList")).toArray();
        for (const QJsonValue &value : directions) {
            const QJsonObject direction = value.toObject();
            const QJsonObject baseInfo = direction.value(QStringLiteral("baseInfo")).toObject();
            if (baseInfo.value(QStringLiteral("visibilityType")).toString() == QLatin1String("MENU")) {
                ++menuButtons;
                continue;
            }
            const Geometry geo = readGeometry(direction);
            if (geo.hr <= 0.0)
                continue;
            ++joystickCount;
            if (joystickImported)
                continue;

            MobileControlSettings::TouchControl control;
            control.id = QStringLiteral("joystick");
            control.label = QString();
            control.action = QStringLiteral("move");
            control.joystick = true;
            control.x = geo.cx;
            control.y = geo.cy;
            control.size = sizePercent(geo);
            // 摇杆样式里没有单独的填充色时按默认透明度
            control.opacity = 85;
            result.controls.append(control);
            joystickImported = true;
        }

        // ── 按键 ──
        const QJsonArray buttons = viewData.value(QStringLiteral("buttonList")).toArray();
        for (const QJsonValue &value : buttons) {
            const QJsonObject button = value.toObject();
            const QJsonObject baseInfo = button.value(QStringLiteral("baseInfo")).toObject();
            if (baseInfo.value(QStringLiteral("visibilityType")).toString() == QLatin1String("MENU")) {
                ++menuButtons;
                continue;
            }
            const Geometry geo = readGeometry(button);
            if (geo.hr <= 0.0)
                continue;

            QString label = button.value(QStringLiteral("text")).toString().trimmed();
            label.replace(QLatin1Char('\n'), QLatin1Char(' '));
            if (label.size() > 12)
                label = label.left(12);

            const QJsonObject event = button.value(QStringLiteral("event")).toObject();
            const QList<int> codes = readKeycodes(event);

            MobileControlSettings::TouchControl control;
            control.x = geo.cx;
            control.y = geo.cy;
            control.size = sizePercent(geo);

            // 样式：字符串按名字查表，老格式内联成对象时直接读填充色
            int alpha = -1;
            const QJsonValue styleValue = button.value(QStringLiteral("style"));
            if (styleValue.isString()) {
                alpha = styles.value(styleValue.toString(), -1);
            } else if (styleValue.isObject()) {
                alpha = alphaOfColor(styleValue.toObject().value(QStringLiteral("fillColor")));
            }
            control.opacity = opacityForAlpha(alpha);

            bool mouseLeft = false, mouseRight = false;
            QStringList keyNames;
            for (int code : codes) {
                if (code == 1000) {
                    mouseLeft = true;
                    continue;
                }
                if (code == 1002) {
                    mouseRight = true;
                    continue;
                }
                if (isMouseCode(code)) {
                    ++unsupportedKeys;
                    continue;
                }
                const QString name = keyNameForCode(code);
                if (name.isEmpty()) {
                    ++unsupportedKeys;
                    continue;
                }
                if (!keyNames.contains(name))
                    keyNames.append(name);
            }

            if (label.isEmpty())
                label = keyNames.join(QLatin1Char('/'));
            control.label = label;

            if (!keyNames.isEmpty()) {
                // 有普通键值时优先按组合键发送，键值一览无余地显示在编辑器里
                control.action = QStringLiteral("custom");
                control.comboKeys = keyNames;
            } else if (mouseLeft) {
                control.action = QStringLiteral("attack");
            } else if (mouseRight) {
                control.action = QStringLiteral("use");
            } else if (hasNonKeyAction(event)) {
                // 打开菜单 / 切换鼠标模式 / 弹输入框这类操作方块盒子没有对应能力
                ++skippedButtons;
                continue;
            } else if (label.isEmpty()) {
                continue;
            } else {
                // 纯文字标签或没绑键值的按钮：保留位置和文字，用户可自己补键值
                control.action = QStringLiteral("custom");
                ++emptyButtons;
            }

            const QString dedupeKey = QStringLiteral("%1|%2|%3|%4|%5|%6")
                                          .arg(control.label, control.action,
                                               control.comboKeys.join(QLatin1Char(',')),
                                               QString::number(qRound(control.x * 1000.0)),
                                               QString::number(qRound(control.y * 1000.0)))
                                          .arg(control.size);
            if (seenControls.contains(dedupeKey))
                continue;
            seenControls.insert(dedupeKey);

            control.id = QStringLiteral("custom_%1").arg(++customId);
            result.controls.append(control);
        }
    }
    if (joystickCount > 1)
        result.warnings.append(QStringLiteral("布局里有 %1 个摇杆，方块盒子只用一个，其余已忽略。")
                                   .arg(joystickCount));
    if (menuButtons > 0)
        result.warnings.append(QStringLiteral("有 %1 个控件只在菜单里出现，方块盒子没有菜单层，已跳过。")
                                   .arg(menuButtons));

    if (skippedButtons > 0)
        result.warnings.append(QStringLiteral("有 %1 个按钮是用来打开菜单 / 切换鼠标 / 弹输入框的，"
                                              "方块盒子暂时做不了，已跳过。")
                                   .arg(skippedButtons));
    if (unsupportedKeys > 0)
        result.warnings.append(QStringLiteral("有 %1 个键值方块盒子认不出来，已忽略。")
                                   .arg(unsupportedKeys));
    if (emptyButtons > 0)
        result.warnings.append(QStringLiteral("有 %1 个按钮本身没绑键值（多是文字标签），进游戏点了不会有反应，"
                                              "可以在编辑器里给它们补键值。")
                                   .arg(emptyButtons));
    if (!joystickImported) {
        // 没有摇杆的布局（例如纯 WASD 按键布局）也能用，只提醒一句
        bool hasMoveKeys = false;
        for (const auto &control : result.controls) {
            const QStringList keys = control.comboKeys;
            if (keys.contains(QStringLiteral("W")) || keys.contains(QStringLiteral("A"))
                || keys.contains(QStringLiteral("S")) || keys.contains(QStringLiteral("D"))) {
                hasMoveKeys = true;
                break;
            }
        }
        if (!hasMoveKeys)
            result.warnings.append(QStringLiteral("布局里没有摇杆，也没有 W/A/S/D 按键，进游戏后可能没法移动。"));
    }
    if (result.controls.isEmpty()) {
        result.error = QStringLiteral("这份布局里没有能识别出来的按键或摇杆。");
        return result;
    }
    result.warnings.append(QStringLiteral("位置和大小按常见的手机横屏比例换算，FCL 的方形按钮在方块盒子里会显示成圆形；"
                                          "到你自己的屏幕上可能略有偏差，可以在预览里拖动微调。"));
    result.ok = true;
    return result;
}

// ── 在线仓库 ──

QVector<RepoEntry> parseRepoIndex(const QByteArray &json)
{
    QVector<RepoEntry> entries;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    const QJsonArray array = doc.array();
    entries.reserve(array.size());
    for (const QJsonValue &value : array) {
        const QJsonObject obj = value.toObject();
        RepoEntry entry;
        entry.id = obj.value(QStringLiteral("id")).toString();
        entry.name = obj.value(QStringLiteral("name")).toString();
        entry.introduction = obj.value(QStringLiteral("introduction")).toString();
        entry.lang = obj.value(QStringLiteral("lang")).toString();
        for (const QJsonValue &device : obj.value(QStringLiteral("device")).toArray())
            entry.devices.append(device.toInt());
        for (const QJsonValue &category : obj.value(QStringLiteral("categories")).toArray())
            entry.categories.append(category.toInt());
        if (!entry.id.isEmpty())
            entries.append(entry);
    }
    return entries;
}

QVector<RepoCategory> parseRepoCategories(const QByteArray &json)
{
    QVector<RepoCategory> categories;
    const QJsonArray array = QJsonDocument::fromJson(json).array();
    for (const QJsonValue &value : array) {
        const QJsonObject obj = value.toObject();
        RepoCategory category;
        category.id = obj.value(QStringLiteral("id")).toInt();
        const QJsonArray langs = obj.value(QStringLiteral("lang")).toArray();
        for (const QJsonValue &langValue : langs) {
            const QJsonObject lang = langValue.toObject();
            const QString locale = lang.value(QStringLiteral("locale")).toString();
            if (locale.startsWith(QLatin1String("zh")))
                category.nameZh = lang.value(QStringLiteral("text")).toString();
            else if (locale.startsWith(QLatin1String("en")))
                category.nameEn = lang.value(QStringLiteral("text")).toString();
        }
        if (category.id > 0)
            categories.append(category);
    }
    return categories;
}

QString repoBaseUrl(bool chinaMirror)
{
    if (chinaMirror)
        return QStringLiteral("https://cnb.cool/fcl-mirror/FCL-Controllers/-/git/raw/main/");
    return QStringLiteral("https://raw.githubusercontent.com/FCL-Team/FCL-Controllers-Slim/main/");
}

QString repoVersionUrl(bool chinaMirror, const QString &id)
{
    return repoBaseUrl(chinaMirror) + QStringLiteral("repo_json/%1/version.json").arg(id);
}

QString repoLayoutUrl(bool chinaMirror, const QString &id, int versionCode)
{
    return repoBaseUrl(chinaMirror)
        + QStringLiteral("repo_json/%1/versions/%2.json").arg(id).arg(versionCode);
}

QString deviceLabel(int device)
{
    switch (device) {
    case 0: return QStringLiteral("手机");
    case 1: return QStringLiteral("平板");
    default: return QStringLiteral("其他");
    }
}

} // namespace FclLayout
