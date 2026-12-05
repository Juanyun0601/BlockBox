/**
 * @file   HorizonInstanceManager.cpp
 * @brief  Rust 版（Horizon）实例注册表实现
 * @author BlockBox Team
 * @date   2026-12-05
 */
#include "HorizonInstanceManager.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QSaveFile>

#include "HorizonPaths.h"

HorizonInstanceManager *HorizonInstanceManager::instance()
{
    static HorizonInstanceManager *manager = new HorizonInstanceManager();
    return manager;
}

HorizonInstanceManager::HorizonInstanceManager(QObject *parent)
    : QObject(parent)
{
    load();
}

void HorizonInstanceManager::load()
{
    m_instances.clear();

    QFile file(HorizonPaths::metaFile());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;

    const QJsonArray array = doc.object().value(QStringLiteral("instances")).toArray();
    for (const QJsonValue &value : array) {
        const QJsonObject obj = value.toObject();
        HorizonInstance instance;
        instance.id = obj.value(QStringLiteral("id")).toString();
        if (instance.id.isEmpty())
            continue;
        instance.name = obj.value(QStringLiteral("name")).toString();
        if (instance.name.isEmpty())
            instance.name = instance.id;
        instance.tag = obj.value(QStringLiteral("tag")).toString();
        instance.minecraftDir = obj.value(QStringLiteral("minecraftDir")).toString();
        instance.createdAt = QDateTime::fromString(obj.value(QStringLiteral("createdAt")).toString(),
                                                   Qt::ISODate);
        instance.lastPlayed = QDateTime::fromString(obj.value(QStringLiteral("lastPlayed")).toString(),
                                                    Qt::ISODate);
        m_instances.append(instance);
    }
}

bool HorizonInstanceManager::save() const
{
    QJsonArray array;
    for (const HorizonInstance &instance : m_instances) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), instance.id);
        obj.insert(QStringLiteral("name"), instance.name);
        obj.insert(QStringLiteral("tag"), instance.tag);
        obj.insert(QStringLiteral("minecraftDir"), instance.minecraftDir);
        obj.insert(QStringLiteral("createdAt"), instance.createdAt.toString(Qt::ISODate));
        obj.insert(QStringLiteral("lastPlayed"), instance.lastPlayed.toString(Qt::ISODate));
        array.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("instances"), array);

    QDir().mkpath(HorizonPaths::dataRoot());
    QSaveFile file(HorizonPaths::metaFile());
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

int HorizonInstanceManager::indexOf(const QString &id) const
{
    for (int i = 0; i < m_instances.size(); ++i) {
        if (m_instances.at(i).id == id)
            return i;
    }
    return -1;
}

bool HorizonInstanceManager::contains(const QString &id) const
{
    return indexOf(id) >= 0;
}

HorizonInstance HorizonInstanceManager::instanceById(const QString &id) const
{
    const int index = indexOf(id);
    return index >= 0 ? m_instances.at(index) : HorizonInstance();
}

QString HorizonInstanceManager::generateId() const
{
    // 目录名只用 ASCII：时间戳 + 随机数，避免中文/空格在不同系统上出问题
    for (int attempt = 0; attempt < 20; ++attempt) {
        const QString id = QStringLiteral("rust-%1-%2")
                               .arg(QDateTime::currentSecsSinceEpoch())
                               .arg(QRandomGenerator::global()->bounded(1000, 9999));
        if (!contains(id) && !QFileInfo::exists(HorizonPaths::instanceDir(id)))
            return id;
    }
    return QStringLiteral("rust-%1").arg(QDateTime::currentMSecsSinceEpoch());
}

HorizonInstance HorizonInstanceManager::createInstance(const QString &name, const QString &tag)
{
    HorizonInstance instance;
    instance.id = generateId();
    instance.name = name.trimmed().isEmpty() ? tr("Rust 版实例") : name.trimmed();
    instance.tag = tag;
    instance.createdAt = QDateTime::currentDateTime();

    QDir().mkpath(HorizonPaths::instanceDir(instance.id));
    for (const QString &sub : {QStringLiteral("logs"), QStringLiteral("saves"),
                               QStringLiteral("crash-reports")}) {
        QDir().mkpath(HorizonPaths::instanceDir(instance.id) + QLatin1Char('/') + sub);
    }

    m_instances.append(instance);
    save();
    emit changed();
    return instance;
}

bool HorizonInstanceManager::renameInstance(const QString &id, const QString &newName)
{
    const int index = indexOf(id);
    if (index < 0 || newName.trimmed().isEmpty())
        return false;
    m_instances[index].name = newName.trimmed();
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::removeInstance(const QString &id)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;

    QDir dir(HorizonPaths::instanceDir(id));
    if (dir.exists() && !dir.removeRecursively())
        return false;

    m_instances.removeAt(index);
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::setInstanceTag(const QString &id, const QString &tag)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    if (m_instances[index].tag == tag)
        return true;
    m_instances[index].tag = tag;
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::setInstanceMinecraftDir(const QString &id, const QString &dir)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    m_instances[index].minecraftDir = dir;
    save();
    emit changed();
    return true;
}

void HorizonInstanceManager::markLaunched(const QString &id)
{
    const int index = indexOf(id);
    if (index < 0)
        return;
    m_instances[index].lastPlayed = QDateTime::currentDateTime();
    save();
    emit changed();
}

HorizonInstance HorizonInstanceManager::mostRecent() const
{
    if (m_instances.isEmpty())
        return HorizonInstance();

    const HorizonInstance *best = &m_instances.first();
    for (const HorizonInstance &instance : m_instances) {
        if (instance.lastPlayed > best->lastPlayed)
            best = &instance;
    }
    return *best;
}
