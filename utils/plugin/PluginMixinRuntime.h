/**
 * @file   PluginMixinRuntime.h
 * @brief  插件 Mixin 运行时（JavaScript 挂钩 + 界面补丁）
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 让声明了 mixin 权限的插件把自己的 JS 脚本运行在启动器进程里，像 Fabric Mixin
 * 一样挂到启动器的关键动作上：改参数、改结果、取消动作，或者直接找到界面控件
 * 改文字 / 可见性 / 样式、追加按钮。
 *
 * 设计要点：
 *   - 每个插件一个独立的 QJSEngine；插件停用 / 删除 / 变更时整个引擎销毁，
 *     挂钩、信号连接和追加的控件随之清理，改过的控件属性也会尽量恢复原值；
 *   - 宿主只在关键位置调用 call()/publish()，没有挂钩时几乎零开销；
 *   - JS 里的接口对象由 MixinApi 提供（见 PluginMixinRuntime.cpp），
 *     脚本统一通过全局 BlockBox 访问；
 *   - 未编译 Qt Qml（如鸿蒙版）时整个运行时降级为空实现，宿主调用不受影响。
 *
 * 插件清单（plugin.json）：
 *   "permissions": ["mixin"],
 *   "mixins": ["mixins/main.js"]    // 字符串或数组；entry 以 .js 结尾也会自动加载
 *
 * 脚本示例：
 *   BlockBox.on("launch.command", function (ctx) {
 *       ctx.args.push("-Ddemo=true");
 *   });
 */
#ifndef PLUGINMIXINRUNTIME_H
#define PLUGINMIXINRUNTIME_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class QJSEngine;

class PluginMixinRuntime : public QObject
{
    Q_OBJECT

public:
    static PluginMixinRuntime *instance();

    /** 当前平台 / 构建是否编译了 JS Mixin 支持（需要 Qt Qml） */
    bool available() const;

    /** 重新扫描所有已启用插件并加载 / 重载 Mixin（会先卸载旧的） */
    void reload();

    /** 只重新加载某个插件（启用时），停用时等价于 unloadPlugin */
    void reloadPlugin(const QString &pluginId);

    /** 卸载某个插件的 Mixin：销毁引擎、摘掉挂钩、恢复控件修改 */
    void unloadPlugin(const QString &pluginId);

    /** 某个挂载点是否至少有一个处理器（没有时宿主可跳过上下文组装） */
    bool hasHandlers(const QString &point) const;

    /** 某个挂载点当前注册的处理器数量（所有插件合计） */
    int handlerCount(const QString &point) const;

    /**
     * @brief 调用一个挂载点，允许处理器修改 context（before / filter / cancel）
     *
     * 传入的 context 会被复制并按处理器优先级（数字小的先跑）依次交给各处理器。
     * 处理器直接修改 ctx 上的字段；调用 ctx.cancel(reason) 或把 ctx.cancelled
     * 设为 true 可取消，后续处理器不再执行。返回最终的 context。
     * 取消状态用 isCancelled() / cancelReason() 读取。
     */
    QVariantMap call(const QString &point, const QVariantMap &context = QVariantMap());

    /**
     * @brief 广播一个事件（只读语义，约定处理器不要取消）
     *
     * 用于 app.ready / ui.page.shown 这类通知型挂载点，也可供插件之间自定义事件。
     * 注意方法名不用 emit：emit 是 Qt 的关键字宏。
     */
    void publish(const QString &point, const QVariantMap &context = QVariantMap());

    /** 当前已成功加载 Mixin 的插件 ID 列表（按加载顺序） */
    QStringList loadedPluginIds() const;

    /** 指定插件的 Mixin 是否已成功加载 */
    bool isPluginLoaded(const QString &pluginId) const;

    /** 指定插件最近一次加载失败或运行出错的原因（无错误时为空） */
    QString lastError(const QString &pluginId) const;

    static bool isCancelled(const QVariantMap &context);
    static QString cancelReason(const QVariantMap &context);

    /** 把 context 里的数组值（QStringList / QVariantList / 单个字符串）安全转成 QStringList */
    static QStringList listFromVariant(const QVariant &value);

signals:
    /** reload() 完成 */
    void pluginsReloaded();
    /** 某个插件的 Mixin 加载成功 */
    void pluginLoaded(const QString &pluginId);
    /** 某个插件的 Mixin 加载失败 */
    void pluginLoadFailed(const QString &pluginId, const QString &error);
    /** 某个处理器运行时抛错（不影响其它处理器，原因见 error） */
    void handlerError(const QString &pluginId, const QString &point, const QString &error);

private:
    explicit PluginMixinRuntime(QObject *parent = nullptr);
    ~PluginMixinRuntime() override;

    struct Private;
    Private *d = nullptr;

    friend class MixinApi;
    friend class MixinWidgetProxy;
    friend class MixinSignalRelay;
};

#endif // PLUGINMIXINRUNTIME_H
