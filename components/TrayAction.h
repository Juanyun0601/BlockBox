/**
 * @file   TrayAction.h
 * @brief  托盘快捷菜单里的入口动作
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 自定义托盘弹窗只负责收集用户点了哪一项，具体要做什么交给主窗口处理。
 * 动作枚举放在这里，弹窗、托盘和主窗口三边共用，避免各写一套字符串。
 */
#ifndef TRAYACTION_H
#define TRAYACTION_H

#include <QMetaType>

enum class TrayAction {
    ShowWindow,            ///< 显示主界面
    LaunchGame,            ///< 启动当前实例
    OpenInstanceManager,   ///< 实例管理
    OpenResources,         ///< 资源中心
    OpenTaskList,          ///< 任务 / 下载列表
    OpenAiAssistant,       ///< AI 助手
    OpenMemoryOptimize,    ///< 内存优化
    OpenSettings,          ///< 打开设置
    CheckUpdates,          ///< 检查更新
    Quit                   ///< 退出方块盒子
};

Q_DECLARE_METATYPE(TrayAction)

#endif // TRAYACTION_H
