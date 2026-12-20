/**
 * @file   GameEdition.h
 * @brief  游戏版本枚举：Java 版 / 基岩版 / Rust 版
 * @author BlockBox Team
 * @date   2026-12-04
 *
 * 顶栏版本入口、版本选择弹窗、Rust 版预览页共用这一份定义，
 * 名称、说明、图标、主色都从这里取，避免三处各写一套。
 */
#ifndef GAMEEDITION_H
#define GAMEEDITION_H

#include <QColor>
#include <QString>

/**
 * @brief 方块盒子当前支持的三种游戏版本
 *
 * Java 版与基岩版已有完整功能；Rust 版（Horizon）先作为实验性
 * 预览入口存在，运行时接入后再补实例与启动能力。
 */
enum class GameEdition {
    Java = 0,
    Bedrock = 1,
    Rust = 2
};

namespace GameEditionInfo {

/** 版本显示名：Java版 / 基岩版 / Rust版 */
QString name(GameEdition edition);

/** 版本的一句话说明（版本选择弹窗里用） */
QString description(GameEdition edition);

/** 版本图标资源路径（Java 版 / 基岩版用斜二测方块，Rust 版用 Horizon 官方图标） */
QString iconPath(GameEdition edition);

/** 版本主色：翠绿 / 青 / 锈橙 */
QColor accentColor(GameEdition edition);

/** 是否为实验性版本（基岩版、Rust 版需要先在设置里开启） */
bool isExperimental(GameEdition edition);

/** QSS 属性值：java / bedrock / rust */
QString key(GameEdition edition);

/** key() 的反向解析：认不出来的（历史数据 / 空串）一律按 Java 版处理 */
GameEdition fromKey(const QString &key);

} // namespace GameEditionInfo

#endif // GAMEEDITION_H
