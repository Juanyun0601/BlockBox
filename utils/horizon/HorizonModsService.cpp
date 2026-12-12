/**
 * @file   HorizonModsService.cpp
 * @brief  Rust 版资源搜索 / 安装实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "HorizonModsService.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

#include <functional>

#include "HorizonPaths.h"
#include "HorizonRuntimeService.h"

namespace {

void consumeLines(QByteArray &buffer, const QByteArray &chunk,
                  const std::function<void(const QString &)> &onLine)
{
    buffer.append(chunk);
    int index = buffer.indexOf('\n');
    while (index >= 0) {
        QByteArray line = buffer.left(index);
        buffer.remove(0, index + 1);
        if (line.endsWith('\r'))
            line.chop(1);
        onLine(QString::fromUtf8(line));
        index = buffer.indexOf('\n');
    }
}

} // namespace

HorizonModsService *HorizonModsService::instance()
{
    static HorizonModsService *service = new HorizonModsService();
    return service;
}

HorizonModsService::HorizonModsService(QObject *parent)
    : QObject(parent)
{
}

QString HorizonModsService::launcherPath() const
{
    const QString detected = HorizonRuntimeService::instance()->launcherPath();
    if (!detected.isEmpty() && QFileInfo::exists(detected))
        return detected;
    const QString path = HorizonPaths::launcherExe();
    return QFileInfo::exists(path) ? path : QString();
}

QString HorizonModsService::kindArgument(Kind kind)
{
    switch (kind) {
    case Kind::Mod:          return QStringLiteral("mod");
    case Kind::ResourcePack: return QStringLiteral("resource");
    case Kind::ShaderPack:   return QStringLiteral("shader");
    case Kind::DataPack:     return QStringLiteral("datapack");
    case Kind::Modpack:      return QStringLiteral("modpack");
    }
    return QStringLiteral("resource");
}

QString HorizonModsService::supportText(const HorizonModItem &item)
{
    if (item.support.compare(QStringLiteral("Works"), Qt::CaseInsensitive) == 0)
        return tr("支持");
    if (item.support.compare(QStringLiteral("Partly"), Qt::CaseInsensitive) == 0)
        return tr("部分支持");
    if (item.support.compare(QStringLiteral("No"), Qt::CaseInsensitive) == 0
        || item.support.compare(QStringLiteral("Doesn't run"), Qt::CaseInsensitive) == 0)
        return tr("不支持");
    return item.support;
}

void HorizonModsService::search(Kind kind, const QString &query, const QString &source)
{
    if (m_searchProcess) {
        m_searchProcess->kill();
        m_searchProcess->deleteLater();
        m_searchProcess = nullptr;
    }

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit searchFinished(false, {}, tr("还没有安装 Rust 版运行时。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(HorizonPaths::processEnvironment());
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    QStringList args{QStringLiteral("mods"), QStringLiteral("search")};
    const QStringList terms = QProcess::splitCommand(query.trimmed());
    for (const QString &term : terms) {
        if (!term.isEmpty())
            args << term;
    }
    args << QStringLiteral("--kind") << kindArgument(kind)
         << QStringLiteral("--source") << source
         << QStringLiteral("--json");

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, kind, source](int exitCode, QProcess::ExitStatus) {
                const QByteArray output = process->readAll();
                process->deleteLater();
                m_searchProcess = nullptr;

                if (exitCode != 0) {
                    const QString message = QString::fromUtf8(output).trimmed();
                    emit searchFinished(false, {},
                                        message.isEmpty() ? tr("搜索失败。") : message);
                    return;
                }

                QVector<HorizonModItem> items;
                const int jsonStart = output.indexOf('[');
                const QJsonDocument doc =
                    QJsonDocument::fromJson(jsonStart >= 0 ? output.mid(jsonStart) : output);
                const QJsonArray array = doc.isArray() ? doc.array()
                                                       : QJsonArray();
                for (const QJsonValue &value : array) {
                    const QJsonObject obj = value.toObject();
                    HorizonModItem item;
                    item.id = obj.value(QStringLiteral("id")).toString();
                    item.slug = obj.value(QStringLiteral("slug")).toString();
                    item.title = obj.value(QStringLiteral("title")).toString();
                    item.summary = obj.value(QStringLiteral("summary")).toString();
                    item.author = obj.value(QStringLiteral("author")).toString();
                    item.support = obj.value(QStringLiteral("support")).toString();
                    item.reason = obj.value(QStringLiteral("reason")).toString();
                    item.page = obj.value(QStringLiteral("page")).toString();
                    item.source = source;
                    item.downloads = static_cast<qint64>(
                        obj.value(QStringLiteral("downloads")).toDouble());
                    if (!item.id.isEmpty())
                        items.append(item);
                }
                Q_UNUSED(kind)
                emit searchFinished(true, items, QString());
            });

    connect(process, &QProcess::errorOccurred, this,
            [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                const QString message = process->errorString();
                process->deleteLater();
                m_searchProcess = nullptr;
                emit searchFinished(false, {}, message);
            });

    m_searchProcess = process;
    process->start(exe, args);
}

void HorizonModsService::install(const HorizonModItem &item, Kind kind,
                                 const QString &instanceId, const QString &world,
                                 const QString &source)
{
    if (m_installProcess) {
        emit installFinished(false, tr("已经有安装任务在进行中。"));
        return;
    }

    const QString exe = launcherPath();
    if (exe.isEmpty()) {
        emit installFinished(false, tr("还没有安装 Rust 版运行时。"));
        return;
    }
    if (instanceId.isEmpty()) {
        emit installFinished(false, tr("先在实例管理里选择一个 Rust 实例。"));
        return;
    }
    if (kind == Kind::DataPack && world.trimmed().isEmpty()) {
        emit installFinished(false, tr("数据包需要先指定要装进哪个存档。"));
        return;
    }

    auto *process = new QProcess(this);
    HorizonPaths::hideConsoleWindow(process);
    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setProcessEnvironment(
        HorizonPaths::processEnvironment(HorizonPaths::instanceDir(instanceId)));
    process->setWorkingDirectory(HorizonPaths::runtimeRoot());

    // 按搜索结果来自哪个源去装：Horizon 注册表与 Modrinth 的项目 ID 不通用
    QString installSource = source.trimmed();
    if (installSource.isEmpty())
        installSource = item.source.trimmed();
    if (installSource.isEmpty())
        installSource = QStringLiteral("modrinth");

    QStringList args{QStringLiteral("mods"), QStringLiteral("install"), item.id,
                     QStringLiteral("--source"), installSource};
    if (kind == Kind::DataPack && !world.trimmed().isEmpty())
        args << QStringLiteral("--world") << world.trimmed();

    m_installBuffer.clear();
    connect(process, &QProcess::readyRead, this, [process, this]() {
        consumeLines(m_installBuffer, process->readAll(), [this](const QString &line) {
            emit installLog(line);
        });
    });

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process](int exitCode, QProcess::ExitStatus) {
                const QByteArray tail = process->readAll();
                consumeLines(m_installBuffer, tail, [this](const QString &line) {
                    emit installLog(line);
                });
                const QString message = QString::fromUtf8(tail).trimmed();
                process->deleteLater();
                m_installProcess = nullptr;

                if (exitCode == 0)
                    emit installFinished(true, tr("已下载并安装。"));
                else
                    emit installFinished(false,
                                         message.isEmpty() ? tr("安装失败。") : message);
            });

    connect(process, &QProcess::errorOccurred, this,
            [this, process](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                const QString message = process->errorString();
                process->deleteLater();
                m_installProcess = nullptr;
                emit installFinished(false, message);
            });

    m_installProcess = process;
    emit installLog(tr("正在下载：%1").arg(item.title));
    process->start(exe, args);
}
