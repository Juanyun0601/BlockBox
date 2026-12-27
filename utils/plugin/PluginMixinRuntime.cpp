/**
 * @file   PluginMixinRuntime.cpp
 * @brief  插件 Mixin 运行时实现
 * @author BlockBox Team
 * @date   2026-12-27
 */
#include "PluginMixinRuntime.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>
#include <QDebug>

#include <algorithm>

#include "utils/plugin/PluginManager.h"

#ifdef BLOCKBOX_HAS_MIXIN
#include <QApplication>
#include <QAbstractButton>
#include <QDesktopServices>
#include <QEventLoop>
#include <QJSValue>
#include <QJSEngine>
#include <QLayout>
#include <QMainWindow>
#include <QMetaMethod>
#include <QMetaObject>
#include <QMetaProperty>
#include <QMetaType>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

#include "components/NotificationManager.h"
#endif

#ifdef BLOCKBOX_HAS_MIXIN

namespace {

QString takeJsError(QJSEngine *engine, const QJSValue &result = QJSValue())
{
    if (!engine)
        return QString();
    if (engine->hasError()) {
        const QJSValue err = engine->catchError();
        if (err.isError() || err.isObject())
            return err.toString();
        return QStringLiteral("JavaScript 运行出错");
    }
    if (result.isError())
        return result.toString();
    return QString();
}

QString safePluginIdForPath(const QString &id)
{
    QString out;
    out.reserve(id.size());
    for (const QChar &c : id) {
        out.append((c.isLetterOrNumber() || c == QLatin1Char('_')
                    || c == QLatin1Char('-')) ? c : QLatin1Char('_'));
    }
    return out.isEmpty() ? QStringLiteral("plugin") : out;
}

QString normalizedPathForCompare(const QString &path)
{
    QString p = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
#ifdef Q_OS_WIN
    p = p.toLower();
#endif
    return p;
}

bool pathInside(const QString &path, const QString &dir)
{
    if (path.isEmpty() || dir.isEmpty())
        return false;
    const QString p = normalizedPathForCompare(path);
    QString d = normalizedPathForCompare(dir);
    while (d.endsWith(QLatin1Char('/')) && d.size() > 1)
        d.chop(1);
    return p == d || p.startsWith(d + QLatin1Char('/'));
}

} // namespace

class MixinApi;
class MixinWidgetProxy;
class MixinSignalRelay;

#endif // BLOCKBOX_HAS_MIXIN

struct PluginMixinRuntime::Private
{
#ifdef BLOCKBOX_HAS_MIXIN
    struct Handler {
        QString pluginId;
        int priority = 1000;
        quint64 order = 0;
        QJSValue fn;
    };

    struct Modification {
        QPointer<QObject> object;
        QByteArray property;
        QVariant original;
    };

    struct PluginState {
        QString id;
        QString dir;
        QStringList scripts;
        QJSEngine *engine = nullptr;
        MixinApi *api = nullptr;
        QJSValue makeCtx;
        QList<Modification> modifications;
        QList<QPointer<QWidget>> addedWidgets;
        QString error;
        QString runtimeError;
        bool loaded = false;
        int addedWidgetCounter = 0;
    };

    struct CancelFrame {
        QString pluginId;
        QString point;
        bool cancelled = false;
        QString reason;
    };

    QHash<QString, QVector<Handler>> handlers;
    QHash<QString, PluginState *> plugins;
    QStringList loadOrder;
    quint64 orderCounter = 0;
    QList<CancelFrame> cancelStack;
    bool connected = false;

    PluginState *state(const QString &pluginId) const
    {
        return plugins.value(pluginId, nullptr);
    }

    void addHandler(const QString &pluginId, const QString &point,
                    const QJSValue &fn, int priority);
    void removeHandlersFor(const QString &pluginId);
    void recordProperty(const QString &pluginId, QObject *object, const QString &property);
    void requestCancel(const QString &pluginId, const QString &reason);
    void reportRuntimeError(PluginMixinRuntime *runtime, const QString &pluginId,
                            const QString &point, const QString &error);
    void ensureConnected(PluginMixinRuntime *runtime);
    bool load(PluginMixinRuntime *runtime, const PluginInfo &info, const QStringList &scripts);
    void cleanup(PluginState *state, bool callDisable);
#else
    int placeholder = 0;
#endif
};

#ifdef BLOCKBOX_HAS_MIXIN

// ============================================================================
// JS 侧 API：全局 BlockBox
// ============================================================================

class MixinApi : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString pluginDir READ pluginDir CONSTANT)
    Q_PROPERTY(QString dataDir READ dataDir CONSTANT)
    Q_PROPERTY(QString appDir READ appDir CONSTANT)

public:
    MixinApi(PluginMixinRuntime *runtime, const QString &pluginId,
             const QString &pluginDir, QJSEngine *engine, QObject *parent = nullptr)
        : QObject(parent)
        , m_runtime(runtime)
        , m_pluginId(pluginId)
        , m_pluginDir(pluginDir)
        , m_engine(engine)
    {
    }

    QString id() const { return m_pluginId; }
    QString pluginDir() const { return m_pluginDir; }
    QString dataDir() const;
    QString appDir() const { return QCoreApplication::applicationDirPath(); }
    QJSEngine *engine() const { return m_engine; }
    PluginMixinRuntime *runtime() const { return m_runtime; }

    bool hasPermission(const QString &token) const;
    QString resolvePath(const QString &raw, bool forWrite) const;
    QObject *makeProxy(QWidget *widget);

    Q_INVOKABLE void mixin(const QString &point, const QJSValue &fn, int priority = 1000);
    Q_INVOKABLE void on(const QString &point, const QJSValue &fn, int priority = 1000);
    Q_INVOKABLE QVariantMap publish(const QString &point,
                                    const QVariantMap &payload = QVariantMap());
    Q_INVOKABLE void cancelHook(const QString &reason);
    Q_INVOKABLE void log(const QString &message);
    Q_INVOKABLE void notify(const QString &title, const QString &message);
    Q_INVOKABLE bool openUrl(const QString &url);
    Q_INVOKABLE QString getSetting(const QString &key,
                                   const QString &fallback = QString()) const;
    Q_INVOKABLE void setSetting(const QString &key, const QString &value);

    Q_INVOKABLE QString readFile(const QString &path);
    Q_INVOKABLE bool writeFile(const QString &path, const QString &text);
    Q_INVOKABLE bool exists(const QString &path);
    Q_INVOKABLE QStringList listDir(const QString &path);
    Q_INVOKABLE bool removeFile(const QString &path);

    Q_INVOKABLE QVariantMap http(const QVariantMap &options);
    Q_INVOKABLE QObject *find(const QString &objectName);
    Q_INVOKABLE QObject *window();

private:
    void reject(const QString &message) const;

    PluginMixinRuntime *m_runtime = nullptr;
    QString m_pluginId;
    QString m_pluginDir;
    QJSEngine *m_engine = nullptr;
};

QString MixinApi::dataDir() const
{
    return PluginManager::instance()->pluginDataDir(m_pluginId);
}

bool MixinApi::hasPermission(const QString &token) const
{
    const PluginInfo info = PluginManager::instance()->pluginById(m_pluginId);
    return info.permissions.contains(token, Qt::CaseInsensitive);
}

QString MixinApi::resolvePath(const QString &raw, bool forWrite) const
{
    QString p = raw.trimmed();
    if (p.isEmpty())
        return QString();

    const QString data = PluginManager::instance()->pluginDataDir(m_pluginId);
    p.replace(QStringLiteral("{data}"), QDir::cleanPath(data));
    p.replace(QStringLiteral("{plugin}"), QDir::cleanPath(m_pluginDir));
    p.replace(QStringLiteral("{app}"), QDir::cleanPath(QCoreApplication::applicationDirPath()));

    if (QDir::isAbsolutePath(p))
        return QDir::cleanPath(p);

    if (forWrite)
        return QDir::cleanPath(data + QLatin1Char('/') + p);

    // 读取时相对路径先找包内文件（模板、脚本等），找不到再找插件数据目录
    const QString inPackage = QDir::cleanPath(m_pluginDir + QLatin1Char('/') + p);
    if (QFileInfo::exists(inPackage) || !QDir(data).exists(p))
        return inPackage;
    return QDir::cleanPath(data + QLatin1Char('/') + p);
}

void MixinApi::reject(const QString &message) const
{
    if (m_engine)
        m_engine->throwError(message);
}

void MixinApi::mixin(const QString &point, const QJSValue &fn, int priority)
{
    if (point.trimmed().isEmpty()) {
        reject(QStringLiteral("BlockBox.mixin: 挂载点名称不能为空"));
        return;
    }
    if (!fn.isCallable()) {
        reject(QStringLiteral("BlockBox.mixin: 第二个参数必须是函数"));
        return;
    }
    m_runtime->d->addHandler(m_pluginId, point.trimmed(), fn, priority);
}

void MixinApi::on(const QString &point, const QJSValue &fn, int priority)
{
    mixin(point, fn, priority);
}

QVariantMap MixinApi::publish(const QString &point, const QVariantMap &payload)
{
    return m_runtime->call(point, payload);
}

void MixinApi::cancelHook(const QString &reason)
{
    m_runtime->d->requestCancel(m_pluginId, reason);
}

void MixinApi::log(const QString &message)
{
    qInfo().noquote() << QStringLiteral("[PluginMixin:%1]").arg(m_pluginId) << message;
}

void MixinApi::notify(const QString &title, const QString &message)
{
    const QString text = title.trimmed().isEmpty()
        ? message
        : QStringLiteral("%1 · %2").arg(title, message);
    if (text.isEmpty())
        return;

    QWidget *parent = nullptr;
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (QWidget *w : tops) {
        if (w && w->isVisible()) {
            parent = w;
            break;
        }
    }
    if (parent) {
        NotificationManager::showInfo(parent, text, 6000);
    } else {
        log(text);
    }
}

bool MixinApi::openUrl(const QString &url)
{
    const QUrl u = QUrl::fromUserInput(url.trimmed());
    if (!u.isValid())
        return false;
    return QDesktopServices::openUrl(u);
}

QString MixinApi::getSetting(const QString &key, const QString &fallback) const
{
    const PluginInfo info = PluginManager::instance()->pluginById(m_pluginId);
    return PluginManager::instance()->pluginSetting(info, key, fallback);
}

void MixinApi::setSetting(const QString &key, const QString &value)
{
    const PluginInfo info = PluginManager::instance()->pluginById(m_pluginId);
    PluginManager::instance()->setPluginSetting(info, key, value);
}

QString MixinApi::readFile(const QString &path)
{
    const QString resolved = resolvePath(path, false);
    if (resolved.isEmpty()) {
        reject(QStringLiteral("BlockBox.readFile: 路径为空"));
        return QString();
    }
    if (!hasPermission(QStringLiteral("file:read")) && !pathInside(resolved, dataDir())
        && !pathInside(resolved, m_pluginDir)) {
        reject(QStringLiteral("BlockBox.readFile: 读取该位置需要声明 file:read 权限"));
        return QString();
    }
    QFile f(resolved);
    if (!f.open(QIODevice::ReadOnly)) {
        reject(QStringLiteral("BlockBox.readFile: 无法读取 %1").arg(resolved));
        return QString();
    }
    return QString::fromUtf8(f.readAll());
}

bool MixinApi::writeFile(const QString &path, const QString &text)
{
    const QString resolved = resolvePath(path, true);
    if (resolved.isEmpty()) {
        reject(QStringLiteral("BlockBox.writeFile: 路径为空"));
        return false;
    }
    if (!hasPermission(QStringLiteral("file:write")) && !pathInside(resolved, dataDir())) {
        reject(QStringLiteral("BlockBox.writeFile: 写入该位置需要声明 file:write 权限"));
        return false;
    }
    QDir().mkpath(QFileInfo(resolved).absolutePath());
    QFile f(resolved);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        reject(QStringLiteral("BlockBox.writeFile: 无法写入 %1").arg(resolved));
        return false;
    }
    f.write(text.toUtf8());
    return true;
}

bool MixinApi::exists(const QString &path)
{
    const QString resolved = resolvePath(path, false);
    if (resolved.isEmpty())
        return false;
    if (!hasPermission(QStringLiteral("file:read")) && !pathInside(resolved, dataDir())
        && !pathInside(resolved, m_pluginDir)) {
        reject(QStringLiteral("BlockBox.exists: 检查该位置需要声明 file:read 权限"));
        return false;
    }
    return QFileInfo::exists(resolved);
}

QStringList MixinApi::listDir(const QString &path)
{
    const QString resolved = resolvePath(path, false);
    if (resolved.isEmpty()) {
        reject(QStringLiteral("BlockBox.listDir: 路径为空"));
        return QStringList();
    }
    if (!hasPermission(QStringLiteral("file:read")) && !pathInside(resolved, dataDir())
        && !pathInside(resolved, m_pluginDir)) {
        reject(QStringLiteral("BlockBox.listDir: 列出该目录需要声明 file:read 权限"));
        return QStringList();
    }
    QDir dir(resolved);
    if (!dir.exists()) {
        reject(QStringLiteral("BlockBox.listDir: 目录不存在 %1").arg(resolved));
        return QStringList();
    }
    return dir.entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

bool MixinApi::removeFile(const QString &path)
{
    const QString resolved = resolvePath(path, true);
    if (resolved.isEmpty()) {
        reject(QStringLiteral("BlockBox.removeFile: 路径为空"));
        return false;
    }
    if (!hasPermission(QStringLiteral("file:write")) && !pathInside(resolved, dataDir())) {
        reject(QStringLiteral("BlockBox.removeFile: 删除该位置需要声明 file:write 权限"));
        return false;
    }
    QFileInfo fi(resolved);
    if (!fi.exists()) {
        reject(QStringLiteral("BlockBox.removeFile: 文件不存在 %1").arg(resolved));
        return false;
    }
    return fi.isDir() ? QDir(resolved).removeRecursively() : QFile::remove(resolved);
}

QVariantMap MixinApi::http(const QVariantMap &options)
{
    QVariantMap result;
    if (!hasPermission(QStringLiteral("network"))) {
        result.insert(QStringLiteral("ok"), false);
        result.insert(QStringLiteral("error"), QStringLiteral("需要声明 network 权限"));
        return result;
    }
    const QString url = options.value(QStringLiteral("url")).toString().trimmed();
    if (url.isEmpty()) {
        result.insert(QStringLiteral("ok"), false);
        result.insert(QStringLiteral("error"), QStringLiteral("缺少 url"));
        return result;
    }
    const QUrl u(url);
    if (!u.isValid() || (u.scheme() != QLatin1String("http")
                         && u.scheme() != QLatin1String("https"))) {
        result.insert(QStringLiteral("ok"), false);
        result.insert(QStringLiteral("error"), QStringLiteral("只支持 http / https 地址"));
        return result;
    }

    const QString method = options.value(QStringLiteral("method"),
                                         QStringLiteral("GET")).toString().trimmed().toUpper();
    int timeoutMs = options.value(QStringLiteral("timeout"), 15000).toInt();
    timeoutMs = qBound(1000, timeoutMs, 120000);

    QNetworkRequest request(u);
    request.setTransferTimeout(timeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    const QVariantMap headers = options.value(QStringLiteral("headers")).toMap();
    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it)
        request.setRawHeader(it.key().toUtf8(), it.value().toString().toUtf8());
    const QByteArray body = options.value(QStringLiteral("body")).toString().toUtf8();

    QNetworkAccessManager manager;
    QNetworkReply *reply = nullptr;
    if (method == QLatin1String("GET"))
        reply = manager.get(request);
    else if (method == QLatin1String("POST"))
        reply = manager.post(request, body);
    else if (method == QLatin1String("PUT"))
        reply = manager.put(request, body);
    else if (method == QLatin1String("DELETE"))
        reply = manager.deleteResource(request);
    else
        reply = manager.sendCustomRequest(request, method.toUtf8(), body);

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    timer.start(timeoutMs + 5000);
    loop.exec();

    if (!reply->isFinished()) {
        reply->abort();
        result.insert(QStringLiteral("ok"), false);
        result.insert(QStringLiteral("error"), QStringLiteral("请求超时"));
    } else {
        result.insert(QStringLiteral("ok"),
                      reply->error() == QNetworkReply::NoError);
        result.insert(QStringLiteral("status"),
                      reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
        result.insert(QStringLiteral("body"), QString::fromUtf8(reply->readAll()));
        if (reply->error() != QNetworkReply::NoError)
            result.insert(QStringLiteral("error"), reply->errorString());
    }
    delete reply;
    return result;
}

// ============================================================================
// JS 回调桥接：信号 -> JS 函数
// ============================================================================

class MixinSignalRelay : public QObject
{
    Q_OBJECT

public:
    MixinSignalRelay(PluginMixinRuntime *runtime, const QString &pluginId,
                     QJSEngine *engine, const QJSValue &fn, QObject *parent = nullptr)
        : QObject(parent)
        , m_runtime(runtime)
        , m_pluginId(pluginId)
        , m_engine(engine)
        , m_fn(fn)
    {
    }

public slots:
    void trigger0() { invoke(QJSValueList()); }
    void triggerBool(bool value) { invoke(QJSValueList() << QJSValue(value)); }
    void triggerInt(int value) { invoke(QJSValueList() << QJSValue(value)); }
    void triggerString(const QString &value) { invoke(QJSValueList() << QJSValue(value)); }

private:
    void invoke(const QJSValueList &args)
    {
        if (!m_engine || !m_fn.isCallable())
            return;
        QJSValue r = m_fn.call(args);
        const QString err = takeJsError(m_engine, r);
        if (!err.isEmpty() && m_runtime)
            m_runtime->d->reportRuntimeError(m_runtime, m_pluginId,
                                             QStringLiteral("ui.signal"), err);
    }

    PluginMixinRuntime *m_runtime = nullptr;
    QString m_pluginId;
    QJSEngine *m_engine = nullptr;
    QJSValue m_fn;
};

// ============================================================================
// 界面控件代理：find()/window() 返回的对象
// ============================================================================

class MixinWidgetProxy : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(bool visible READ isVisible WRITE setVisible)
    Q_PROPERTY(bool enabled READ isEnabled WRITE setEnabled)
    Q_PROPERTY(QString tooltip READ tooltip WRITE setTooltip)
    Q_PROPERTY(QString style READ style WRITE setStyle)
    Q_PROPERTY(bool checked READ isChecked WRITE setChecked)

public:
    MixinWidgetProxy(MixinApi *api, QWidget *widget, QObject *parent = nullptr)
        : QObject(parent)
        , m_api(api)
        , m_widget(widget)
    {
    }

    QString name() const { return m_widget ? m_widget->objectName() : QString(); }
    QString text() const { return m_widget ? m_widget->property("text").toString() : QString(); }
    bool isVisible() const { return m_widget && m_widget->isVisible(); }
    bool isEnabled() const { return m_widget && m_widget->isEnabled(); }
    QString tooltip() const { return m_widget ? m_widget->toolTip() : QString(); }
    QString style() const { return m_widget ? m_widget->styleSheet() : QString(); }
    bool isChecked() const { return m_widget && m_widget->property("checked").toBool(); }
    QString className() const
    {
        return m_widget ? QString::fromLatin1(m_widget->metaObject()->className()) : QString();
    }

    Q_INVOKABLE void setText(const QString &value) { setPropertyJournaled(QStringLiteral("text"), value); }
    Q_INVOKABLE void setVisible(bool value) { setPropertyJournaled(QStringLiteral("visible"), value); }
    Q_INVOKABLE void setEnabled(bool value) { setPropertyJournaled(QStringLiteral("enabled"), value); }
    Q_INVOKABLE void setTooltip(const QString &value) { setPropertyJournaled(QStringLiteral("toolTip"), value); }
    Q_INVOKABLE void setStyle(const QString &value) { setPropertyJournaled(QStringLiteral("styleSheet"), value); }
    Q_INVOKABLE void setChecked(bool value) { setPropertyJournaled(QStringLiteral("checked"), value); }

    Q_INVOKABLE void show() { setVisible(true); }
    Q_INVOKABLE void hide() { setVisible(false); }
    Q_INVOKABLE void click();
    Q_INVOKABLE void move(int x, int y);
    Q_INVOKABLE void resize(int w, int h);
    Q_INVOKABLE void setGeometry(int x, int y, int w, int h);
    Q_INVOKABLE QVariantList geometry() const;

    Q_INVOKABLE QVariant prop(const QString &property) const;
    Q_INVOKABLE bool setProp(const QString &property, const QVariant &value);
    Q_INVOKABLE QVariant invoke(const QString &method, const QJSValue &args = QJSValue());
    Q_INVOKABLE bool on(const QString &signal, const QJSValue &fn);
    Q_INVOKABLE QObject *findChild(const QString &objectName);
    Q_INVOKABLE QList<QObject *> children();
    Q_INVOKABLE QObject *parentWidget();
    Q_INVOKABLE QObject *addButton(const QString &text, const QJSValue &handler = QJSValue());

private:
    bool setPropertyJournaled(const QString &property, const QVariant &value);
    void reject(const QString &message) const;
    void recordProperty(const QString &property);

    MixinApi *m_api = nullptr;
    QPointer<QWidget> m_widget;
};

void MixinWidgetProxy::reject(const QString &message) const
{
    if (m_api && m_api->engine())
        m_api->engine()->throwError(message);
}

void MixinWidgetProxy::recordProperty(const QString &property)
{
    if (!m_widget || !m_api || !m_api->runtime())
        return;
    m_api->runtime()->d->recordProperty(m_api->id(), m_widget.data(), property);
}

bool MixinWidgetProxy::setPropertyJournaled(const QString &property, const QVariant &value)
{
    QWidget *w = m_widget.data();
    if (!w) {
        reject(QStringLiteral("控件已被销毁，不能修改 %1").arg(property));
        return false;
    }
    const QByteArray name = property.toUtf8();
    const int idx = w->metaObject()->indexOfProperty(name.constData());
    if (idx >= 0) {
        const QMetaProperty mp = w->metaObject()->property(idx);
        if (!mp.isWritable()) {
            reject(QStringLiteral("控件属性 %1 是只读的").arg(property));
            return false;
        }
    }
    recordProperty(property);
    const bool ok = w->setProperty(name.constData(), value);
    if (!ok && idx >= 0)
        reject(QStringLiteral("设置控件属性 %1 失败").arg(property));
    return ok;
}

void MixinWidgetProxy::click()
{
    if (!m_widget) {
        reject(QStringLiteral("控件已被销毁"));
        return;
    }
    if (auto *button = qobject_cast<QAbstractButton *>(m_widget.data())) {
        button->click();
        return;
    }
    invoke(QStringLiteral("click"), QJSValue());
}

void MixinWidgetProxy::move(int x, int y)
{
    if (!m_widget) {
        reject(QStringLiteral("控件已被销毁"));
        return;
    }
    const QRect g = m_widget->geometry();
    setPropertyJournaled(QStringLiteral("geometry"), QRect(x, y, g.width(), g.height()));
}

void MixinWidgetProxy::resize(int w, int h)
{
    if (!m_widget) {
        reject(QStringLiteral("控件已被销毁"));
        return;
    }
    const QRect g = m_widget->geometry();
    setPropertyJournaled(QStringLiteral("geometry"), QRect(g.x(), g.y(), w, h));
}

void MixinWidgetProxy::setGeometry(int x, int y, int w, int h)
{
    setPropertyJournaled(QStringLiteral("geometry"), QRect(x, y, w, h));
}

QVariantList MixinWidgetProxy::geometry() const
{
    if (!m_widget)
        return QVariantList();
    const QRect g = m_widget->geometry();
    return QVariantList() << g.x() << g.y() << g.width() << g.height();
}

QVariant MixinWidgetProxy::prop(const QString &property) const
{
    if (!m_widget)
        return QVariant();
    return m_widget->property(property.toUtf8().constData());
}

bool MixinWidgetProxy::setProp(const QString &property, const QVariant &value)
{
    return setPropertyJournaled(property, value);
}

QVariant MixinWidgetProxy::invoke(const QString &method, const QJSValue &args)
{
    QWidget *w = m_widget.data();
    if (!w) {
        reject(QStringLiteral("控件已被销毁"));
        return QVariant();
    }
    if (method.trimmed().isEmpty())
        return QVariant();

    QVariantList values;
    if (args.isArray()) {
        values = args.toVariant().toList();
    } else if (!args.isUndefined() && !args.isNull()) {
        values.append(args.toVariant());
    }

    QString methodName = method.trimmed();
    QString explicitSignature;
    const int paren = methodName.indexOf(QLatin1Char('('));
    if (paren >= 0) {
        explicitSignature = methodName.mid(paren);
        methodName = methodName.left(paren).trimmed();
    }

    const QMetaObject *mo = w->metaObject();
    QVector<QMetaMethod> candidates;
    if (!explicitSignature.isEmpty()) {
        const QByteArray sig = QMetaObject::normalizedSignature(
            (methodName + explicitSignature).toUtf8().constData());
        const int idx = mo->indexOfMethod(sig.constData());
        if (idx >= 0)
            candidates.append(mo->method(idx));
    } else {
        for (int i = 0; i < mo->methodCount(); ++i) {
            const QMetaMethod m = mo->method(i);
            if (m.methodType() == QMetaMethod::Signal)
                continue;
            if (QString::fromLatin1(m.name()) != methodName)
                continue;
            if (m.parameterCount() == values.size())
                candidates.append(m);
        }
        if (candidates.isEmpty()) {
            for (int i = 0; i < mo->methodCount(); ++i) {
                const QMetaMethod m = mo->method(i);
                if (m.methodType() == QMetaMethod::Signal)
                    continue;
                if (QString::fromLatin1(m.name()) == methodName
                    && m.parameterCount() >= values.size())
                    candidates.append(m);
            }
        }
    }

    QString lastError;
    for (const QMetaMethod &m : candidates) {
        if (m.parameterCount() < values.size()) {
            lastError = QStringLiteral("参数数量不匹配");
            continue;
        }
        QVector<QVariant> converted;
        converted.reserve(m.parameterCount());
        bool convertedOk = true;
        for (int i = 0; i < m.parameterCount(); ++i) {
            QVariant v = (i < values.size()) ? values.at(i) : QVariant();
            const QMetaType target = m.parameterMetaType(i);
            if (!target.isValid()) {
                convertedOk = false;
                lastError = QStringLiteral("参数 %1 的类型无法识别").arg(i);
                break;
            }
            if (i >= values.size()) {
                // 缺省参数：用目标类型的默认构造值（C++ 侧默认参数值拿不到）
                v = QVariant(target);
            } else if (!v.convert(target)) {
                convertedOk = false;
                lastError = QStringLiteral("参数 %1 无法转换为 %2")
                                .arg(i).arg(QString::fromLatin1(target.name()));
                break;
            }
            converted.append(v);
        }
        if (!convertedOk)
            continue;

        QGenericArgument genericArgs[10];
        for (int i = 0; i < converted.size() && i < 10; ++i) {
            genericArgs[i] = QGenericArgument(m.parameterMetaType(i).name(),
                                              converted.at(i).constData());
        }

        const QMetaType returnType = m.returnMetaType();
        const bool hasReturn = returnType.isValid()
                               && returnType.id() != QMetaType::Void;
        if (hasReturn) {
            QVariant ret(returnType);
            QGenericReturnArgument retArg(m.typeName(), ret.data());
            const bool ok = m.invoke(w, Qt::DirectConnection, retArg,
                                     genericArgs[0], genericArgs[1], genericArgs[2],
                                     genericArgs[3], genericArgs[4], genericArgs[5],
                                     genericArgs[6], genericArgs[7], genericArgs[8],
                                     genericArgs[9]);
            if (ok)
                return ret;
        } else {
            const bool ok = m.invoke(w, Qt::DirectConnection, QGenericReturnArgument(),
                                     genericArgs[0], genericArgs[1], genericArgs[2],
                                     genericArgs[3], genericArgs[4], genericArgs[5],
                                     genericArgs[6], genericArgs[7], genericArgs[8],
                                     genericArgs[9]);
            if (ok)
                return QVariant();
        }
        lastError = QStringLiteral("调用失败");
    }

    reject(QStringLiteral("控件 %1 没有可调用的方法 %2%3")
               .arg(name(), method,
                    lastError.isEmpty() ? QString() : QStringLiteral("（%1）").arg(lastError)));
    return QVariant();
}

bool MixinWidgetProxy::on(const QString &signal, const QJSValue &fn)
{
    QWidget *w = m_widget.data();
    if (!w) {
        reject(QStringLiteral("控件已被销毁"));
        return false;
    }
    if (!fn.isCallable()) {
        reject(QStringLiteral("BlockBox.on: 回调必须是函数"));
        return false;
    }
    if (!m_api || !m_api->engine()) {
        reject(QStringLiteral("脚本引擎不可用"));
        return false;
    }

    const QMetaObject *mo = w->metaObject();
    QString wanted = signal.trimmed();
    if (wanted.isEmpty()) {
        reject(QStringLiteral("信号名不能为空"));
        return false;
    }
    int signalIndex = -1;
    QString signalSignature;
    if (wanted.contains(QLatin1Char('('))) {
        signalSignature = QString::fromLatin1(
            QMetaObject::normalizedSignature(wanted.toUtf8().constData()));
        signalIndex = mo->indexOfSignal(signalSignature.toUtf8().constData());
    } else {
        for (int i = 0; i < mo->methodCount(); ++i) {
            const QMetaMethod m = mo->method(i);
            if (m.methodType() == QMetaMethod::Signal
                && QString::fromLatin1(m.name()) == wanted) {
                signalIndex = i;
                signalSignature = QString::fromLatin1(m.methodSignature());
                break;
            }
        }
    }
    if (signalIndex < 0) {
        reject(QStringLiteral("控件 %1 没有信号 %2").arg(name(), signal));
        return false;
    }

    const QMetaMethod signalMethod = mo->method(signalIndex);
    const QList<QByteArray> paramTypes = signalMethod.parameterTypes();
    QString slotSignature = QStringLiteral("trigger0()");
    if (paramTypes.size() == 1) {
        const QByteArray t = paramTypes.at(0);
        if (t == "bool")
            slotSignature = QStringLiteral("triggerBool(bool)");
        else if (t == "int")
            slotSignature = QStringLiteral("triggerInt(int)");
        else if (t == "QString")
            slotSignature = QStringLiteral("triggerString(QString)");
    }

    auto *relay = new MixinSignalRelay(m_api->runtime(), m_api->id(),
                                       m_api->engine(), fn, this);
    const QByteArray signalBytes = QByteArray("2") + signalSignature.toLatin1();
    const QByteArray slotBytes = QByteArray("1") + slotSignature.toLatin1();
    const bool ok = QObject::connect(w, signalBytes.constData(),
                                     relay, slotBytes.constData());
    if (!ok) {
        delete relay;
        reject(QStringLiteral("连接控件 %1 的信号 %2 失败").arg(name(), signal));
        return false;
    }
    return true;
}

QObject *MixinWidgetProxy::findChild(const QString &objectName)
{
    if (!m_widget || objectName.isEmpty())
        return nullptr;
    QWidget *child = m_widget->findChild<QWidget *>(objectName);
    return child ? m_api->makeProxy(child) : nullptr;
}

QList<QObject *> MixinWidgetProxy::children()
{
    QList<QObject *> result;
    if (!m_widget)
        return result;
    const QList<QWidget *> kids = m_widget->findChildren<QWidget *>(QString(),
                                                                     Qt::FindDirectChildrenOnly);
    for (QWidget *child : kids) {
        if (QObject *p = m_api->makeProxy(child))
            result.append(p);
    }
    return result;
}

QObject *MixinWidgetProxy::parentWidget()
{
    if (!m_widget)
        return nullptr;
    QWidget *parent = m_widget->parentWidget();
    return parent ? m_api->makeProxy(parent) : nullptr;
}

QObject *MixinWidgetProxy::addButton(const QString &text, const QJSValue &handler)
{
    QWidget *w = m_widget.data();
    if (!w) {
        reject(QStringLiteral("控件已被销毁"));
        return nullptr;
    }
    QLayout *layout = w->layout();
    QWidget *host = w;
    if (!layout) {
        // 有些页面把布局放在子容器里：向下 BFS 找第一个带布局的控件
        QList<QWidget *> queue;
        queue.append(w);
        int guard = 0;
        while (!queue.isEmpty() && guard++ < 512) {
            QWidget *cur = queue.takeFirst();
            if (cur != w && cur->layout()) {
                layout = cur->layout();
                host = cur;
                break;
            }
            const QObjectList kids = cur->children();
            for (QObject *o : kids) {
                if (o->isWidgetType())
                    queue.append(static_cast<QWidget *>(o));
            }
        }
    }
    if (!layout) {
        reject(QStringLiteral("控件 %1 没有可用的布局，无法追加按钮").arg(host->objectName()));
        return nullptr;
    }

    auto *button = new QPushButton(text, host);
    PluginMixinRuntime::Private::PluginState *st = nullptr;
    if (m_api && m_api->runtime())
        st = m_api->runtime()->d->state(m_api->id());
    const QString objectName = QStringLiteral("mixin_%1_btn_%2")
        .arg(m_api ? m_api->id() : QStringLiteral("plugin"))
        .arg(st ? st->addedWidgetCounter++ : 0);
    button->setObjectName(objectName);
    layout->addWidget(button);
    if (st)
        st->addedWidgets.append(button);
    if (handler.isCallable()) {
        auto *relay = new MixinSignalRelay(m_api->runtime(), m_api->id(),
                                           m_api->engine(), handler, button);
        QObject::connect(button, &QAbstractButton::clicked, relay,
                         [relay](bool) { relay->trigger0(); });
    }
    return m_api->makeProxy(button);
}

// ============================================================================
// MixinApi 中依赖控件代理的实现
// ============================================================================

QObject *MixinApi::makeProxy(QWidget *widget)
{
    if (!widget)
        return nullptr;
    auto *proxy = new MixinWidgetProxy(this, widget, this);
    QJSEngine::setObjectOwnership(proxy, QJSEngine::CppOwnership);
    return proxy;
}

QObject *MixinApi::find(const QString &objectName)
{
    if (objectName.isEmpty())
        return nullptr;
    const QWidgetList widgets = QApplication::allWidgets();
    for (QWidget *w : widgets) {
        if (w && w->objectName() == objectName)
            return makeProxy(w);
    }
    return nullptr;
}

QObject *MixinApi::window()
{
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (QWidget *w : tops) {
        if (qobject_cast<QMainWindow *>(w))
            return makeProxy(w);
    }
    if (QWidget *active = QApplication::activeWindow())
        return makeProxy(active);
    for (QWidget *w : tops) {
        if (w)
            return makeProxy(w);
    }
    return nullptr;
}

// ============================================================================
// 运行时实现
// ============================================================================

void PluginMixinRuntime::Private::addHandler(const QString &pluginId, const QString &point,
                                             const QJSValue &fn, int priority)
{
    Handler h;
    h.pluginId = pluginId;
    h.priority = priority;
    h.order = orderCounter++;
    h.fn = fn;
    handlers[point].append(h);
}

void PluginMixinRuntime::Private::removeHandlersFor(const QString &pluginId)
{
    for (auto it = handlers.begin(); it != handlers.end();) {
        QVector<Handler> &list = it.value();
        for (int i = list.size() - 1; i >= 0; --i) {
            if (list.at(i).pluginId == pluginId)
                list.removeAt(i);
        }
        if (list.isEmpty())
            it = handlers.erase(it);
        else
            ++it;
    }
}

void PluginMixinRuntime::Private::recordProperty(const QString &pluginId, QObject *object,
                                                 const QString &property)
{
    PluginState *st = state(pluginId);
    if (!st || !object || property.isEmpty())
        return;
    const QByteArray name = property.toUtf8();
    for (const Modification &m : st->modifications) {
        if (m.object == object && m.property == name)
            return;
    }
    Modification m;
    m.object = object;
    m.property = name;
    m.original = object->property(name.constData());
    st->modifications.append(m);
}

void PluginMixinRuntime::Private::requestCancel(const QString &pluginId, const QString &reason)
{
    for (int i = cancelStack.size() - 1; i >= 0; --i) {
        if (cancelStack[i].pluginId == pluginId) {
            cancelStack[i].cancelled = true;
            cancelStack[i].reason = reason;
            return;
        }
    }
}

void PluginMixinRuntime::Private::reportRuntimeError(PluginMixinRuntime *runtime,
                                                     const QString &pluginId,
                                                     const QString &point,
                                                     const QString &error)
{
    if (PluginState *st = state(pluginId)) {
        if (st->runtimeError.isEmpty())
            st->runtimeError = error;
    }
    qWarning().noquote() << QStringLiteral("[PluginMixin:%1] %2: %3")
                                .arg(pluginId, point, error);
    if (runtime)
        emit runtime->handlerError(pluginId, point, error);
}

void PluginMixinRuntime::Private::ensureConnected(PluginMixinRuntime *runtime)
{
    if (connected)
        return;
    connected = true;
    PluginManager *pm = PluginManager::instance();
    QObject::connect(pm, &PluginManager::pluginsChanged, runtime,
                     [runtime]() { runtime->reload(); });
    QObject::connect(pm, &PluginManager::pluginEnabledChanged, runtime,
                     [runtime](const QString &id, bool enabled) {
                         if (enabled)
                             runtime->reloadPlugin(id);
                         else
                             runtime->unloadPlugin(id);
                     });
}

bool PluginMixinRuntime::Private::load(PluginMixinRuntime *runtime, const PluginInfo &info,
                                       const QStringList &scripts)
{
    Q_UNUSED(runtime);

    auto *st = new PluginState;
    st->id = info.id;
    st->scripts = scripts;
    plugins.insert(st->id, st);
    loadOrder.append(st->id);

    st->dir = QDir::cleanPath(QDir::tempPath() + QStringLiteral("/BlockBox/plugin_mixin_")
                              + safePluginIdForPath(info.id));
    QDir(st->dir).removeRecursively();
    QString err;
    if (!PluginManager::instance()->extractPlugin(info.id, st->dir, &err)) {
        st->error = err.isEmpty() ? QStringLiteral("解包插件失败") : err;
        cleanup(st, false);
        return false;
    }

    {
        // 所有 QJSValue 都留在这个块里：失败时先让它们析构，再销毁引擎
        QJSEngine *engine = new QJSEngine();
        engine->installExtensions(QJSEngine::ConsoleExtension);
        auto *api = new MixinApi(runtime, st->id, st->dir, engine, engine);
        st->engine = engine;
        st->api = api;
        QJSEngine::setObjectOwnership(api, QJSEngine::CppOwnership);
        const QJSValue apiWrapper = engine->newQObject(api);
        engine->globalObject().setProperty(QStringLiteral("BlockBox"), apiWrapper);

        st->makeCtx = engine->evaluate(QStringLiteral(
            "(function (o) { if (o && typeof o === 'object') { "
            "o.cancel = function (reason) { "
            "if (BlockBox && BlockBox.cancelHook) BlockBox.cancelHook(reason == null ? '' : String(reason)); "
            "}; } return o; })"));
        if (!st->makeCtx.isCallable())
            err = QStringLiteral("Mixin 运行时初始化失败");
        if (err.isEmpty()) {
            engine->evaluate(QStringLiteral("BlockBox.emit = BlockBox.publish;"));
            const QString e = takeJsError(engine);
            if (!e.isEmpty())
                err = QStringLiteral("Mixin 运行时初始化失败：%1").arg(e);
        }

        QJSValue onEnable;
        if (err.isEmpty()) {
            for (const QString &rel : scripts) {
                const QString path = QDir(st->dir).absoluteFilePath(rel);
                QFile file(path);
                if (!file.open(QIODevice::ReadOnly)) {
                    err = QStringLiteral("无法读取 Mixin 脚本：%1").arg(rel);
                    break;
                }
                const QString code = QString::fromUtf8(file.readAll());
                const QJSValue result = engine->evaluate(code, path);
                const QString e = takeJsError(engine, result);
                if (!e.isEmpty()) {
                    err = QStringLiteral("Mixin 脚本 %1 加载失败：%2").arg(rel, e);
                    break;
                }
            }
        }
        if (err.isEmpty())
            onEnable = engine->globalObject().property(QStringLiteral("onEnable"));
        if (err.isEmpty() && onEnable.isCallable()) {
            const QJSValue result = onEnable.call(QJSValueList() << apiWrapper);
            const QString e = takeJsError(engine, result);
            if (!e.isEmpty())
                err = QStringLiteral("Mixin 的 onEnable() 执行失败：%1").arg(e);
        }
        if (!err.isEmpty())
            st->makeCtx = QJSValue();
    }

    if (!err.isEmpty()) {
        st->error = err;
        qWarning().noquote() << QStringLiteral("[PluginMixin:%1] 加载失败：%2")
                                    .arg(st->id, err);
        cleanup(st, false);
        return false;
    }

    st->loaded = true;
    return true;
}

void PluginMixinRuntime::Private::cleanup(PluginState *st, bool callDisable)
{
    if (!st)
        return;

    if (st->engine) {
        if (callDisable) {
            // 让临时的 QJSValue 在引擎销毁前析构
            const QString e = [st]() -> QString {
                const QJSValue fn = st->engine->globalObject().property(
                    QStringLiteral("onDisable"));
                if (!fn.isCallable())
                    return QString();
                QJSValue result;
                if (st->api)
                    result = fn.call(QJSValueList() << st->engine->newQObject(st->api));
                else
                    result = fn.call();
                return takeJsError(st->engine, result);
            }();
            if (!e.isEmpty())
                qWarning().noquote() << QStringLiteral("[PluginMixin:%1] onDisable 出错：%2")
                                            .arg(st->id, e);
        }
    }

    removeHandlersFor(st->id);

    // 先删追加的控件（其子对象里有信号桥，桥里存着 QJSValue），
    // 再删 API（控件代理 / 信号桥），最后删引擎；保证所有 QJSValue 在引擎还活着时析构。
    st->makeCtx = QJSValue();
    for (const QPointer<QWidget> &w : st->addedWidgets) {
        if (w)
            delete w.data();
    }
    st->addedWidgets.clear();

    if (st->api) {
        delete st->api;
        st->api = nullptr;
    }
    if (st->engine) {
        delete st->engine;
        st->engine = nullptr;
    }

    for (int i = st->modifications.size() - 1; i >= 0; --i) {
        const Modification &m = st->modifications.at(i);
        if (m.object && !m.property.isEmpty())
            m.object->setProperty(m.property.constData(), m.original);
    }
    st->modifications.clear();

    if (!st->dir.isEmpty())
        QDir(st->dir).removeRecursively();
    st->dir.clear();
}

#else // !BLOCKBOX_HAS_MIXIN

// 无 QJSEngine 的构建（例如鸿蒙）：运行时整体降级为空实现

#endif

PluginMixinRuntime::PluginMixinRuntime(QObject *parent)
    : QObject(parent)
{
    d = new Private;
#ifdef BLOCKBOX_HAS_MIXIN
    if (qApp) {
        connect(qApp, &QCoreApplication::aboutToQuit, this, [this]() {
            const QStringList ids = d->loadOrder;
            for (const QString &id : ids)
                unloadPlugin(id);
        });
    }
#endif
}

PluginMixinRuntime::~PluginMixinRuntime()
{
#ifdef BLOCKBOX_HAS_MIXIN
    const QStringList ids = d->loadOrder;
    for (const QString &id : ids) {
        PluginMixinRuntime::Private::PluginState *st = d->plugins.take(id);
        if (!st)
            continue;
        d->cleanup(st, true);
        delete st;
    }
#endif
    delete d;
    d = nullptr;
}

PluginMixinRuntime *PluginMixinRuntime::instance()
{
    static PluginMixinRuntime *s_instance = new PluginMixinRuntime();
    return s_instance;
}

bool PluginMixinRuntime::available() const
{
#ifdef BLOCKBOX_HAS_MIXIN
    return true;
#else
    return false;
#endif
}

void PluginMixinRuntime::reload()
{
#ifdef BLOCKBOX_HAS_MIXIN
    d->ensureConnected(this);
    const QStringList old = d->loadOrder;
    for (const QString &id : old)
        unloadPlugin(id);

    PluginManager *pm = PluginManager::instance();
    const QList<PluginInfo> all = pm->plugins();
    for (const PluginInfo &info : all) {
        if (!info.loaded || !pm->isEnabled(info.id))
            continue;
        const QStringList scripts = pm->mixinScripts(info);
        if (scripts.isEmpty())
            continue;
        if (d->load(this, info, scripts)) {
            emit pluginLoaded(info.id);
        } else {
            emit pluginLoadFailed(info.id, d->plugins.value(info.id)
                                              ? d->plugins.value(info.id)->error
                                              : QString());
        }
    }
    emit pluginsReloaded();
#endif
}

void PluginMixinRuntime::reloadPlugin(const QString &pluginId)
{
#ifdef BLOCKBOX_HAS_MIXIN
    unloadPlugin(pluginId);
    PluginManager *pm = PluginManager::instance();
    const PluginInfo info = pm->pluginById(pluginId);
    if (!info.loaded || !pm->isEnabled(pluginId))
        return;
    const QStringList scripts = pm->mixinScripts(info);
    if (scripts.isEmpty())
        return;
    if (d->load(this, info, scripts)) {
        emit pluginLoaded(pluginId);
    } else {
        emit pluginLoadFailed(pluginId, d->plugins.value(pluginId)
                                            ? d->plugins.value(pluginId)->error
                                            : QString());
    }
#else
    Q_UNUSED(pluginId);
#endif
}

void PluginMixinRuntime::unloadPlugin(const QString &pluginId)
{
#ifdef BLOCKBOX_HAS_MIXIN
    Private::PluginState *st = d->plugins.take(pluginId);
    if (!st)
        return;
    d->loadOrder.removeAll(pluginId);
    d->cleanup(st, true);
    delete st;
#else
    Q_UNUSED(pluginId);
#endif
}

bool PluginMixinRuntime::hasHandlers(const QString &point) const
{
#ifdef BLOCKBOX_HAS_MIXIN
    const auto it = d->handlers.constFind(point);
    return it != d->handlers.constEnd() && !it.value().isEmpty();
#else
    Q_UNUSED(point);
    return false;
#endif
}

int PluginMixinRuntime::handlerCount(const QString &point) const
{
#ifdef BLOCKBOX_HAS_MIXIN
    return d->handlers.value(point).size();
#else
    Q_UNUSED(point);
    return 0;
#endif
}

QVariantMap PluginMixinRuntime::call(const QString &point, const QVariantMap &context)
{
#ifdef BLOCKBOX_HAS_MIXIN
    QVariantMap ctx = context;
    const auto it = d->handlers.constFind(point);
    if (it == d->handlers.constEnd() || it.value().isEmpty())
        return ctx;
    if (QThread::currentThread() != thread()) {
        qWarning().noquote() << QStringLiteral("[PluginMixin] 在非界面线程调用挂载点 %1，已跳过").arg(point);
        return ctx;
    }

    QVector<Private::Handler> list = it.value();
    std::stable_sort(list.begin(), list.end(),
                     [](const Private::Handler &a, const Private::Handler &b) {
                         if (a.priority != b.priority)
                             return a.priority < b.priority;
                         return a.order < b.order;
                     });

    ctx.insert(QStringLiteral("point"), point);

    for (const Private::Handler &h : list) {
        Private::PluginState *st = d->plugins.value(h.pluginId);
        if (!st || !st->engine || !st->loaded || !h.fn.isCallable())
            continue;

        QJSValue ctxJs = st->engine->toScriptValue(ctx);
        if (st->makeCtx.isCallable())
            ctxJs = st->makeCtx.call(QJSValueList() << ctxJs);

        d->cancelStack.append(Private::CancelFrame{h.pluginId, point, false, QString()});
        const QJSValue result = h.fn.call(QJSValueList() << ctxJs);
        const Private::CancelFrame frame = d->cancelStack.takeLast();

        const QString err = takeJsError(st->engine, result);
        if (!err.isEmpty()) {
            d->reportRuntimeError(this, h.pluginId, point, err);
            continue;
        }

        const QJSValue effective = result.isObject() && !result.isNull() ? result : ctxJs;
        QVariantMap next = effective.toVariant().toMap();
        next.remove(QStringLiteral("cancel"));
        next.insert(QStringLiteral("point"), point);

        // 处理器自己把 cancelled 设成 true 也算取消
        const bool cancelled = frame.cancelled || next.value(QStringLiteral("cancelled")).toBool();
        if (cancelled) {
            next.insert(QStringLiteral("cancelled"), true);
            if (!next.contains(QStringLiteral("cancelReason"))
                || next.value(QStringLiteral("cancelReason")).toString().isEmpty())
                next.insert(QStringLiteral("cancelReason"), frame.reason);
            ctx = next;
            break;
        }
        ctx = next;
    }
    return ctx;
#else
    Q_UNUSED(point);
    return context;
#endif
}

void PluginMixinRuntime::publish(const QString &point, const QVariantMap &context)
{
#ifdef BLOCKBOX_HAS_MIXIN
    if (!hasHandlers(point))
        return;
    call(point, context);
#else
    Q_UNUSED(point);
    Q_UNUSED(context);
#endif
}

QStringList PluginMixinRuntime::loadedPluginIds() const
{
    QStringList ids;
#ifdef BLOCKBOX_HAS_MIXIN
    for (const QString &id : d->loadOrder) {
        const Private::PluginState *st = d->plugins.value(id);
        if (st && st->loaded)
            ids.append(id);
    }
#else
    Q_UNUSED(ids);
#endif
    return ids;
}

bool PluginMixinRuntime::isPluginLoaded(const QString &pluginId) const
{
#ifdef BLOCKBOX_HAS_MIXIN
    const Private::PluginState *st = d->plugins.value(pluginId);
    return st && st->loaded;
#else
    Q_UNUSED(pluginId);
    return false;
#endif
}

QString PluginMixinRuntime::lastError(const QString &pluginId) const
{
#ifdef BLOCKBOX_HAS_MIXIN
    const Private::PluginState *st = d->plugins.value(pluginId);
    if (!st)
        return QString();
    return !st->error.isEmpty() ? st->error : st->runtimeError;
#else
    Q_UNUSED(pluginId);
    return QString();
#endif
}

bool PluginMixinRuntime::isCancelled(const QVariantMap &context)
{
    return context.value(QStringLiteral("cancelled")).toBool();
}

QString PluginMixinRuntime::cancelReason(const QVariantMap &context)
{
    return context.value(QStringLiteral("cancelReason")).toString();
}

QStringList PluginMixinRuntime::listFromVariant(const QVariant &value)
{
    QStringList list;
    if (value.typeId() == QMetaType::QStringList) {
        list = value.toStringList();
    } else if (value.typeId() == QMetaType::QVariantList) {
        const QVariantList items = value.toList();
        for (const QVariant &v : items)
            list.append(v.toString());
    } else if (value.isValid() && !value.isNull()) {
        list.append(value.toString());
    }
    return list;
}

#include "PluginMixinRuntime.moc"
