/**
 * @file   MobileGraphicsSettings.h
 * @brief  移动端「图形层」数据层（渲染层选择 / 画面参数）
 * @author BlockBox Team
 * @date   2026-12-12
 *
 * 安卓上跑 Java 版要靠一层图形翻译层：把电脑版 OpenGL 翻译成手机的 OpenGL ES。
 * 这里统一存放用户选的那套图形层与画面参数（设置页、新手引导、启动链路共用），
 * 键前缀 mobile/graphics/，没有配置时一律用默认值。
 */
#ifndef MOBILEGRAPHICSSETTINGS_H
#define MOBILEGRAPHICSSETTINGS_H

#include <QString>

namespace MobileGraphicsSettings {

/** 图形翻译层（渲染层） */
enum class Renderer {
    Auto = 0,     ///< 自动：按游戏版本与设备能力挑一套
    Gl4es,        ///< GL4ES：兼容优先，老版本 / 低配设备更稳
    MobileGlues   ///< MobileGlues：支持 OpenGL 3.2，新版与光影需要它
};

/** 纹理压缩（LIBGL_SHRINK）：数字越大画面越糊、显存越省 */
enum class TextureScale {
    Off = 0,      ///< 不压缩，画质最好、最吃显存
    Light,        ///< 轻微
    Medium,       ///< 中等（默认）
    Strong        ///< 明显，低配设备用
};

/** Mipmap 等级（LIBGL_MIPMAP） */
enum class MipmapLevel {
    Off = 0,
    Low,
    Standard,     ///< 默认
    High,
    Highest
};

// ── 渲染层 ──
Renderer renderer();
void setRenderer(Renderer renderer);
/** 渲染层的显示名（自动 / GL4ES / MobileGlues） */
QString rendererName(Renderer renderer);

// ── 画面参数 ──
TextureScale textureScale();
void setTextureScale(TextureScale scale);

MipmapLevel mipmapLevel();
void setMipmapLevel(MipmapLevel level);

/** 使用 OpenGL ES 3（画面更接近电脑版；老设备只有 ES2 时关掉更稳） */
bool preferGles3();
void setPreferGles3(bool enabled);

/** 法线归一：修掉某些设备上光照发黑的问题（默认开启） */
bool normalizeNormals();
void setNormalizeNormals(bool enabled);

// ── 安装行为 ──
/** 启动前自动把图形层准备到内部目录（默认开启） */
bool autoPrepare();
void setAutoPrepare(bool enabled);

/** 图形层是否已经在新手引导里装过（引导页据此提示「可跳过」） */
bool onboardingAcknowledged();
void setOnboardingAcknowledged(bool acknowledged);

/** 所有图形层设置恢复默认值 */
void resetToDefaults();

} // namespace MobileGraphicsSettings

#endif // MOBILEGRAPHICSSETTINGS_H
