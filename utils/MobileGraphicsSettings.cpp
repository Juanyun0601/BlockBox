/**
 * @file   MobileGraphicsSettings.cpp
 * @brief  移动端「图形层」数据层实现
 * @author BlockBox Team
 * @date   2026-12-12
 */
#include "utils/MobileGraphicsSettings.h"

#include "utils/SettingsManager.h"

namespace {

const QString kPrefix = QStringLiteral("mobile/graphics/");

QString key(const char *name)
{
    return kPrefix + QLatin1String(name);
}

/** 读取枚举值：越界或没配置时回落到默认值，旧配置不会让下拉框选中不存在的项 */
template <typename T>
T readEnum(const char *name, T fallback, int maxValue)
{
    const int value = SettingsManager::instance()->getProperty(key(name), static_cast<int>(fallback)).toInt();
    if (value < 0 || value > maxValue)
        return fallback;
    return static_cast<T>(value);
}

bool readBool(const char *name, bool fallback)
{
    return SettingsManager::instance()->getProperty(key(name), fallback).toBool();
}

void writeValue(const char *name, const QVariant &value)
{
    SettingsManager::instance()->setProperty(key(name), value);
}

} // namespace

namespace MobileGraphicsSettings {

// ── 渲染层 ──

Renderer renderer()
{
    return readEnum<Renderer>("renderer", Renderer::Auto, static_cast<int>(Renderer::MobileGlues));
}

void setRenderer(Renderer renderer)
{
    int value = static_cast<int>(renderer);
    if (value < 0 || value > static_cast<int>(Renderer::MobileGlues))
        value = static_cast<int>(Renderer::Auto);
    writeValue("renderer", value);
}

QString rendererName(Renderer renderer)
{
    switch (renderer) {
    case Renderer::Gl4es:
        return QStringLiteral("GL4ES");
    case Renderer::MobileGlues:
        return QStringLiteral("MobileGlues");
    case Renderer::Auto:
    default:
        break;
    }
    return QStringLiteral("自动");
}

// ── 画面参数 ──

TextureScale textureScale()
{
    return readEnum<TextureScale>("textureScale", TextureScale::Medium,
                                  static_cast<int>(TextureScale::Strong));
}

void setTextureScale(TextureScale scale)
{
    writeValue("textureScale", static_cast<int>(scale));
}

MipmapLevel mipmapLevel()
{
    return readEnum<MipmapLevel>("mipmap", MipmapLevel::Standard,
                                 static_cast<int>(MipmapLevel::Highest));
}

void setMipmapLevel(MipmapLevel level)
{
    writeValue("mipmap", static_cast<int>(level));
}

bool preferGles3()
{
    return readBool("preferGles3", false);
}

void setPreferGles3(bool enabled)
{
    writeValue("preferGles3", enabled);
}

bool normalizeNormals()
{
    return readBool("normalizeNormals", true);
}

void setNormalizeNormals(bool enabled)
{
    writeValue("normalizeNormals", enabled);
}

// ── 安装行为 ──

bool autoPrepare()
{
    return readBool("autoPrepare", true);
}

void setAutoPrepare(bool enabled)
{
    writeValue("autoPrepare", enabled);
}

bool onboardingAcknowledged()
{
    return readBool("onboardingAcknowledged", false);
}

void setOnboardingAcknowledged(bool acknowledged)
{
    writeValue("onboardingAcknowledged", acknowledged);
}

void resetToDefaults()
{
    writeValue("renderer", static_cast<int>(Renderer::Auto));
    writeValue("textureScale", static_cast<int>(TextureScale::Medium));
    writeValue("mipmap", static_cast<int>(MipmapLevel::Standard));
    writeValue("preferGles3", false);
    writeValue("normalizeNormals", true);
    writeValue("autoPrepare", true);
}

} // namespace MobileGraphicsSettings
