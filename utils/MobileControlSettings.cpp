/**
 * @file   MobileControlSettings.cpp
 * @brief  「操作设置」数据层实现
 * @author BlockBox Team
 * @date   2026-11-20
 */
#include "utils/MobileControlSettings.h"

#include "utils/SettingsManager.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

const QString kPrefix = QStringLiteral("mobile/control/");

QString key(const char *name)
{
    return kPrefix + QLatin1String(name);
}

/// 读取枚举值：超出范围或没有配置时回落到默认值，避免旧配置让下拉框选中无效项
template <typename T>
T readEnum(const char *name, T fallback, int maxValue)
{
    const int value = SettingsManager::instance()->getProperty(key(name), static_cast<int>(fallback)).toInt();
    if (value < 0 || value > maxValue)
        return fallback;
    return static_cast<T>(value);
}

int readInt(const char *name, int fallback, int minValue, int maxValue)
{
    const int value = SettingsManager::instance()->getProperty(key(name), fallback).toInt();
    return qBound(minValue, value, maxValue);
}

bool readBool(const char *name, bool fallback)
{
    return SettingsManager::instance()->getProperty(key(name), fallback).toBool();
}

/// 单个触屏控件 → JSON 对象（x/y 存比例值，换分辨率布局不跑偏）
QJsonObject controlToJson(const MobileControlSettings::TouchControl &control)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), control.id);
    obj.insert(QStringLiteral("label"), control.label);
    obj.insert(QStringLiteral("action"), control.action);
    obj.insert(QStringLiteral("x"), control.x);
    obj.insert(QStringLiteral("y"), control.y);
    obj.insert(QStringLiteral("size"), control.size);
    obj.insert(QStringLiteral("opacity"), control.opacity);
    obj.insert(QStringLiteral("joystick"), control.joystick);
    if (!control.comboKeys.isEmpty()) {
        QJsonArray keys;
        for (const QString &k : control.comboKeys)
            keys.append(k);
        obj.insert(QStringLiteral("keys"), keys);
    }
    return obj;
}

/// JSON 对象 → 单个触屏控件；缺字段回落内置默认，数值夹到合法区间
MobileControlSettings::TouchControl controlFromJson(const QJsonObject &obj)
{
    MobileControlSettings::TouchControl control;
    control.id = obj.value(QStringLiteral("id")).toString();
    control.label = obj.value(QStringLiteral("label")).toString();
    control.action = obj.value(QStringLiteral("action")).toString();
    control.x = qBound(0.0, obj.value(QStringLiteral("x")).toDouble(0.5), 1.0);
    control.y = qBound(0.0, obj.value(QStringLiteral("y")).toDouble(0.5), 1.0);
    control.size = qBound(60, obj.value(QStringLiteral("size")).toInt(100), 160);
    control.opacity = qBound(30, obj.value(QStringLiteral("opacity")).toInt(85), 100);
    control.joystick = obj.value(QStringLiteral("joystick")).toBool(false);
    const QJsonArray keys = obj.value(QStringLiteral("keys")).toArray();
    for (const QJsonValue &k : keys) {
        const QString keyName = k.toString().trimmed();
        if (!keyName.isEmpty())
            control.comboKeys.append(keyName);
    }
    return control;
}

/// 一组键位 → JSON 数组
QJsonArray controlsToJson(const QVector<MobileControlSettings::TouchControl> &controls)
{
    QJsonArray arr;
    for (const MobileControlSettings::TouchControl &control : controls)
        arr.append(controlToJson(control));
    return arr;
}

/// JSON 数组 → 一组键位（缺 id 的条目直接丢，避免画出点不到的按钮）
QVector<MobileControlSettings::TouchControl> controlsFromJson(const QJsonArray &arr)
{
    QVector<MobileControlSettings::TouchControl> controls;
    controls.reserve(arr.size());
    for (const QJsonValue &value : arr) {
        if (!value.isObject())
            continue;
        MobileControlSettings::TouchControl control = controlFromJson(value.toObject());
        if (control.id.isEmpty())
            continue;
        controls.append(control);
    }
    return controls;
}

/// 一套方案 → JSON 对象
QJsonObject profileToJson(const MobileControlSettings::TouchLayoutProfile &profile)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("id"), profile.id);
    obj.insert(QStringLiteral("name"), profile.name);
    obj.insert(QStringLiteral("controls"), controlsToJson(profile.controls));
    return obj;
}

MobileControlSettings::TouchLayoutProfile profileFromJson(const QJsonObject &obj)
{
    MobileControlSettings::TouchLayoutProfile profile;
    profile.id = obj.value(QStringLiteral("id")).toString();
    profile.name = obj.value(QStringLiteral("name")).toString().trimmed();
    profile.controls = controlsFromJson(obj.value(QStringLiteral("controls")).toArray());
    return profile;
}

QString defaultProfileName()
{
    return QCoreApplication::translate("MobileControlSettings", "默认方案");
}

/// 升级前的单套布局（mobile/control/layout），没有时回落内置默认布局
QVector<MobileControlSettings::TouchControl> legacyLayout()
{
    const QString json = SettingsManager::instance()->getProperty(key("layout")).toString();
    if (json.isEmpty())
        return MobileControlSettings::defaultTouchLayout();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return MobileControlSettings::defaultTouchLayout();

    const QVector<MobileControlSettings::TouchControl> controls = controlsFromJson(doc.array());
    return controls.isEmpty() ? MobileControlSettings::defaultTouchLayout() : controls;
}

/// 读取全部方案；一个都没存过时把旧配置（或内置默认）迁移成第一套
QVector<MobileControlSettings::TouchLayoutProfile> readProfiles()
{
    const QString json =
        SettingsManager::instance()->getProperty(key("layoutProfiles")).toString();
    if (!json.isEmpty()) {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &parseError);
        if (parseError.error == QJsonParseError::NoError) {
            QVector<MobileControlSettings::TouchLayoutProfile> profiles;
            const QJsonArray arr = doc.array();
            profiles.reserve(arr.size());
            for (const QJsonValue &value : arr) {
                if (!value.isObject())
                    continue;
                MobileControlSettings::TouchLayoutProfile profile = profileFromJson(value.toObject());
                if (profile.id.isEmpty())
                    continue;
                if (profile.name.isEmpty())
                    profile.name = defaultProfileName();
                profiles.append(profile);
            }
            if (!profiles.isEmpty())
                return profiles;
        }
    }

    MobileControlSettings::TouchLayoutProfile migrated;
    migrated.id = QStringLiteral("profile_1");
    migrated.name = defaultProfileName();
    migrated.controls = legacyLayout();
    return QVector<MobileControlSettings::TouchLayoutProfile>() << migrated;
}

/// 当前方案 id：配置里记的那个还在就用它，否则回落到第一套
QString activeIdFor(const QVector<MobileControlSettings::TouchLayoutProfile> &profiles)
{
    const QString stored =
        SettingsManager::instance()->getProperty(key("activeLayoutProfile")).toString();
    for (const MobileControlSettings::TouchLayoutProfile &profile : profiles) {
        if (profile.id == stored)
            return profile.id;
    }
    return profiles.isEmpty() ? QString() : profiles.first().id;
}

/// 写回全部方案 + 当前方案；同时把当前方案抄一份进旧的单套布局键，
/// 降级回旧版本时键位还是同一套
void writeProfiles(const QVector<MobileControlSettings::TouchLayoutProfile> &profiles,
                   const QString &activeId)
{
    QJsonArray arr;
    for (const MobileControlSettings::TouchLayoutProfile &profile : profiles)
        arr.append(profileToJson(profile));
    SettingsManager::instance()->setProperty(key("layoutProfiles"),
        QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    SettingsManager::instance()->setProperty(key("activeLayoutProfile"), activeId);

    for (const MobileControlSettings::TouchLayoutProfile &profile : profiles) {
        if (profile.id != activeId)
            continue;
        SettingsManager::instance()->setProperty(key("layout"),
            QString::fromUtf8(QJsonDocument(controlsToJson(profile.controls))
                                  .toJson(QJsonDocument::Compact)));
        break;
    }
}

/// 方案 id 取现有最大编号 +1（删除后编号不回收，避免和历史记录撞车）
QString nextProfileId(const QVector<MobileControlSettings::TouchLayoutProfile> &profiles)
{
    int maxIndex = 0;
    for (const MobileControlSettings::TouchLayoutProfile &profile : profiles) {
        if (profile.id.startsWith(QLatin1String("profile_"))) {
            bool ok = false;
            const int index = profile.id.mid(8).toInt(&ok);
            if (ok && index > maxIndex)
                maxIndex = index;
        }
    }
    return QStringLiteral("profile_%1").arg(maxIndex + 1);
}

/// 在一组方案里查重名字，重名字依次加「 2」「 3」
QString uniqueNameIn(const QVector<MobileControlSettings::TouchLayoutProfile> &profiles,
                     const QString &baseName)
{
    const QString base = baseName.trimmed().isEmpty() ? defaultProfileName() : baseName.trimmed();
    QString candidate = base;
    int suffix = 2;
    for (;;) {
        bool taken = false;
        for (const MobileControlSettings::TouchLayoutProfile &profile : profiles) {
            if (profile.name == candidate) {
                taken = true;
                break;
            }
        }
        if (!taken)
            return candidate;
        candidate = QStringLiteral("%1 %2").arg(base).arg(suffix++);
    }
}

} // namespace

namespace MobileControlSettings {

// ── 触屏布局 ──

QVector<TouchControl> defaultTouchLayout()
{
    // 右手持机（摇杆在左）为基准；左手持机由悬浮层按 handedness 镜像显示，不改存档
    QVector<TouchControl> controls;

    TouchControl joystick;
    joystick.id = QStringLiteral("joystick");
    joystick.label = QString();          // 摇杆画圈不写字
    joystick.action = QStringLiteral("move");
    joystick.x = 0.14;
    joystick.y = 0.74;
    joystick.joystick = true;
    controls.append(joystick);

    TouchControl jump;
    jump.id = QStringLiteral("jump");
    jump.label = QStringLiteral("跳");
    jump.action = QStringLiteral("jump");
    jump.x = 0.865;
    jump.y = 0.72;
    controls.append(jump);

    TouchControl attack;
    attack.id = QStringLiteral("attack");
    attack.label = QStringLiteral("攻击");
    attack.action = QStringLiteral("attack");
    attack.x = 0.73;
    attack.y = 0.58;
    controls.append(attack);

    TouchControl use;
    use.id = QStringLiteral("use");
    use.label = QStringLiteral("使用");
    use.action = QStringLiteral("use");
    use.x = 0.865;
    use.y = 0.52;
    controls.append(use);

    TouchControl sneak;
    sneak.id = QStringLiteral("sneak");
    sneak.label = QStringLiteral("潜行");
    sneak.action = QStringLiteral("sneak");
    sneak.x = 0.73;
    sneak.y = 0.87;
    sneak.size = 90;
    controls.append(sneak);

    TouchControl sprint;
    sprint.id = QStringLiteral("sprint");
    sprint.label = QStringLiteral("疾跑");
    sprint.action = QStringLiteral("sprint");
    sprint.x = 0.14;
    sprint.y = 0.54;
    sprint.size = 85;
    controls.append(sprint);

    TouchControl inventory;
    inventory.id = QStringLiteral("inventory");
    inventory.label = QStringLiteral("背包");
    inventory.action = QStringLiteral("inventory");
    inventory.x = 0.925;
    inventory.y = 0.28;
    inventory.size = 80;
    controls.append(inventory);

    return controls;
}

QVector<TouchControl> touchLayout()
{
    const QVector<TouchLayoutProfile> profiles = readProfiles();
    const QString activeId = activeIdFor(profiles);
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id != activeId)
            continue;
        return profile.controls.isEmpty() ? defaultTouchLayout() : profile.controls;
    }
    return defaultTouchLayout();
}

void setTouchLayout(const QVector<TouchControl> &controls)
{
    const QVector<TouchLayoutProfile> profiles = readProfiles();
    updateLayoutProfile(activeIdFor(profiles), QString(), controls);
}

void resetTouchLayout()
{
    setTouchLayout(defaultTouchLayout());
}

// ── 键位方案（同时保存多套布局） ──

QVector<TouchLayoutProfile> touchLayoutProfiles()
{
    return readProfiles();
}

QString activeLayoutProfileId()
{
    return activeIdFor(readProfiles());
}

QString activeLayoutProfileName()
{
    const QVector<TouchLayoutProfile> profiles = readProfiles();
    const QString activeId = activeIdFor(profiles);
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id == activeId)
            return profile.name;
    }
    return QString();
}

bool setActiveLayoutProfile(const QString &id)
{
    const QVector<TouchLayoutProfile> profiles = readProfiles();
    for (const TouchLayoutProfile &profile : profiles) {
        if (profile.id != id)
            continue;
        writeProfiles(profiles, id);
        return true;
    }
    return false;
}

QString addLayoutProfile(const QString &name, const QVector<TouchControl> &controls,
                         bool makeActive)
{
    QVector<TouchLayoutProfile> profiles = readProfiles();

    TouchLayoutProfile profile;
    profile.id = nextProfileId(profiles);
    profile.name = uniqueNameIn(profiles, name);
    profile.controls = controls.isEmpty() ? defaultTouchLayout() : controls;
    profiles.append(profile);

    // 默认直接把新方案生效：玩家刚存的那套就是想在游戏里用的那套；
    // 键位编辑器里「另存为新方案」传 false，等点「保存」再切过去
    writeProfiles(profiles, makeActive ? profile.id : activeIdFor(profiles));
    return profile.id;
}

bool updateLayoutProfile(const QString &id, const QString &name,
                         const QVector<TouchControl> &controls, bool makeActive)
{
    QVector<TouchLayoutProfile> profiles = readProfiles();
    bool found = false;
    for (TouchLayoutProfile &profile : profiles) {
        if (profile.id != id)
            continue;
        profile.controls = controls;
        if (!name.trimmed().isEmpty() && profile.name != name.trimmed())
            profile.name = uniqueNameIn(profiles, name);
        found = true;
        break;
    }
    if (!found)
        return false;

    writeProfiles(profiles, makeActive ? id : activeIdFor(profiles));
    return true;
}

bool renameLayoutProfile(const QString &id, const QString &name)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty())
        return false;

    QVector<TouchLayoutProfile> profiles = readProfiles();
    for (TouchLayoutProfile &profile : profiles) {
        if (profile.id != id)
            continue;
        if (profile.name == trimmed)
            return true;
        profile.name = uniqueNameIn(profiles, trimmed);
        writeProfiles(profiles, activeIdFor(profiles));
        return true;
    }
    return false;
}

bool removeLayoutProfile(const QString &id)
{
    QVector<TouchLayoutProfile> profiles = readProfiles();
    // 至少留一套：删空了游戏里就没有键位可用
    if (profiles.size() <= 1)
        return false;

    const QString activeId = activeIdFor(profiles);
    int removed = -1;
    for (int i = 0; i < profiles.size(); ++i) {
        if (profiles.at(i).id == id) {
            removed = i;
            break;
        }
    }
    if (removed < 0)
        return false;

    profiles.remove(removed);
    const QString nextActive = (activeId == id) ? profiles.first().id : activeId;
    writeProfiles(profiles, nextActive);
    return true;
}

QString uniqueLayoutProfileName(const QString &baseName)
{
    return uniqueNameIn(readProfiles(), baseName);
}

QString defaultActionName(const QString &action)
{
    if (action == QLatin1String("move"))    return QStringLiteral("移动");
    if (action == QLatin1String("jump"))    return QStringLiteral("跳跃");
    if (action == QLatin1String("attack"))  return QStringLiteral("攻击");
    if (action == QLatin1String("use"))     return QStringLiteral("使用");
    if (action == QLatin1String("sneak"))   return QStringLiteral("潜行");
    if (action == QLatin1String("sprint"))  return QStringLiteral("疾跑");
    if (action == QLatin1String("inventory")) return QStringLiteral("背包");
    return QString();
}

QString defaultActionKeys(const QString &action)
{
    if (action == QLatin1String("jump"))      return QStringLiteral("空格");
    if (action == QLatin1String("attack"))    return QStringLiteral("鼠标左键");
    if (action == QLatin1String("use"))       return QStringLiteral("鼠标右键");
    if (action == QLatin1String("sneak"))     return QStringLiteral("Shift");
    if (action == QLatin1String("sprint"))    return QStringLiteral("Ctrl");
    if (action == QLatin1String("inventory")) return QStringLiteral("E");
    return QString();
}

QString nextCustomControlId(const QVector<TouchControl> &controls)
{
    int maxIndex = 0;
    for (const TouchControl &control : controls) {
        // 自定义按钮 id 形如 custom_3，编号取现有最大值 +1
        if (control.id.startsWith(QLatin1String("custom_"))) {
            bool ok = false;
            const int index = control.id.mid(7).toInt(&ok);
            if (ok && index > maxIndex)
                maxIndex = index;
        }
    }
    return QStringLiteral("custom_%1").arg(maxIndex + 1);
}

InputMode inputMode()
{
    return readEnum("mode", InputMode::Auto,
                    static_cast<int>(InputMode::KeyboardMouse));
}

void setInputMode(InputMode mode)
{
    SettingsManager::instance()->setProperty(key("mode"), static_cast<int>(mode));
}

TouchScheme touchScheme()
{
    return readEnum("touchScheme", TouchScheme::Joystick,
                    static_cast<int>(TouchScheme::TapToMove));
}

void setTouchScheme(TouchScheme scheme)
{
    SettingsManager::instance()->setProperty(key("touchScheme"), static_cast<int>(scheme));
}

Handedness handedness()
{
    return readEnum("handedness", Handedness::Right, static_cast<int>(Handedness::Left));
}

void setHandedness(Handedness hand)
{
    SettingsManager::instance()->setProperty(key("handedness"), static_cast<int>(hand));
}

JoystickStyle joystickStyle()
{
    return readEnum("joystickStyle", JoystickStyle::Fixed,
                    static_cast<int>(JoystickStyle::Floating));
}

void setJoystickStyle(JoystickStyle style)
{
    SettingsManager::instance()->setProperty(key("joystickStyle"), static_cast<int>(style));
}

ButtonSize buttonSize()
{
    return readEnum("buttonSize", ButtonSize::Standard, static_cast<int>(ButtonSize::Large));
}

void setButtonSize(ButtonSize size)
{
    SettingsManager::instance()->setProperty(key("buttonSize"), static_cast<int>(size));
}

int buttonOpacity()
{
    return readInt("buttonOpacity", 85, 30, 100);
}

void setButtonOpacity(int opacity)
{
    SettingsManager::instance()->setProperty(key("buttonOpacity"), qBound(30, opacity, 100));
}

int lookSensitivity()
{
    return readInt("lookSensitivity", 100, 20, 200);
}

void setLookSensitivity(int sensitivity)
{
    SettingsManager::instance()->setProperty(key("lookSensitivity"), qBound(20, sensitivity, 200));
}

bool hapticFeedback()
{
    return readBool("hapticFeedback", true);
}

void setHapticFeedback(bool enabled)
{
    SettingsManager::instance()->setProperty(key("hapticFeedback"), enabled);
}

bool gamepadEnabled()
{
    return readBool("gamepadEnabled", true);
}

void setGamepadEnabled(bool enabled)
{
    SettingsManager::instance()->setProperty(key("gamepadEnabled"), enabled);
}

GamepadLayout gamepadLayout()
{
    return readEnum("gamepadLayout", GamepadLayout::Auto,
                    static_cast<int>(GamepadLayout::Switch));
}

void setGamepadLayout(GamepadLayout layout)
{
    SettingsManager::instance()->setProperty(key("gamepadLayout"), static_cast<int>(layout));
}

int gamepadDeadzone()
{
    return readInt("gamepadDeadzone", 10, 0, 30);
}

void setGamepadDeadzone(int deadzone)
{
    SettingsManager::instance()->setProperty(key("gamepadDeadzone"), qBound(0, deadzone, 30));
}

bool gamepadRumble()
{
    return readBool("gamepadRumble", true);
}

void setGamepadRumble(bool enabled)
{
    SettingsManager::instance()->setProperty(key("gamepadRumble"), enabled);
}

SprintMode sprintMode()
{
    return readEnum("sprintMode", SprintMode::DoubleTap, static_cast<int>(SprintMode::Disabled));
}

void setSprintMode(SprintMode mode)
{
    SettingsManager::instance()->setProperty(key("sprintMode"), static_cast<int>(mode));
}

bool invertLookY()
{
    return readBool("invertLookY", false);
}

void setInvertLookY(bool inverted)
{
    SettingsManager::instance()->setProperty(key("invertLookY"), inverted);
}

bool autoJump()
{
    return readBool("autoJump", false);
}

void setAutoJump(bool enabled)
{
    SettingsManager::instance()->setProperty(key("autoJump"), enabled);
}

// ── 电脑触屏控件 ──

bool desktopTouchControls()
{
    const QVariant stored =
        SettingsManager::instance()->getProperty(key("desktopTouchControls"));
    if (stored.isValid())
        return stored.toBool();
    // 没设置过时默认关闭：避免触屏电脑用键鼠玩时，鼠标被悬浮按键层挡住
    return false;
}

void setDesktopTouchControls(bool enabled)
{
    SettingsManager::instance()->setProperty(key("desktopTouchControls"), enabled);
}

// ── 键位布局编辑器 ──

bool layoutEditorFullscreen()
{
    return readBool("layoutEditorFullscreen", false);
}

void setLayoutEditorFullscreen(bool enabled)
{
    SettingsManager::instance()->setProperty(key("layoutEditorFullscreen"), enabled);
}

void resetToDefaults()
{
    setInputMode(InputMode::Auto);
    setTouchScheme(TouchScheme::Joystick);
    setHandedness(Handedness::Right);
    setJoystickStyle(JoystickStyle::Fixed);
    setButtonSize(ButtonSize::Standard);
    setButtonOpacity(85);
    setLookSensitivity(100);
    setHapticFeedback(true);
    setGamepadEnabled(true);
    setGamepadLayout(GamepadLayout::Auto);
    setGamepadDeadzone(10);
    setGamepadRumble(true);
    setSprintMode(SprintMode::DoubleTap);
    setInvertLookY(false);
    setAutoJump(false);
    setDesktopTouchControls(false);
    setLayoutEditorFullscreen(false);
    resetTouchLayout();
}

} // namespace MobileControlSettings
