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
    m_categories.clear();

    QFile file(HorizonPaths::metaFile());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;

    const QJsonObject root = doc.object();
    const QString savedActive = root.value(QStringLiteral("activeInstance")).toString();

    const QJsonArray categoryArray = root.value(QStringLiteral("categories")).toArray();
    for (const QJsonValue &value : categoryArray) {
        const QString name = value.toString().trimmed();
        if (!name.isEmpty() && !m_categories.contains(name))
            m_categories.append(name);
    }

    const QJsonArray array = root.value(QStringLiteral("instances")).toArray();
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
        instance.iconPath = obj.value(QStringLiteral("iconPath")).toString();
        if (!instance.iconPath.isEmpty() && !QFile::exists(instance.iconPath))
            instance.iconPath.clear(); // 图标被用户删掉时不至于卡片空白
        instance.previousTag = obj.value(QStringLiteral("previousTag")).toString();
        instance.category = obj.value(QStringLiteral("category")).toString().trimmed();
        // 老版本 meta.json 没有分类清单：实例身上带的新分类也补进列表，别丢
        if (!instance.category.isEmpty() && !m_categories.contains(instance.category))
            m_categories.append(instance.category);
        instance.minecraftDir = obj.value(QStringLiteral("minecraftDir")).toString();
        instance.serverAddress = obj.value(QStringLiteral("serverAddress")).toString();
        instance.extraArgs = obj.value(QStringLiteral("extraArgs")).toString();
        instance.autoBackup = obj.value(QStringLiteral("autoBackup")).toBool();
        instance.closeAfterLaunch = obj.value(QStringLiteral("closeAfterLaunch")).toBool();
        instance.createdAt = QDateTime::fromString(obj.value(QStringLiteral("createdAt")).toString(),
                                                   Qt::ISODate);
        instance.lastPlayed = QDateTime::fromString(obj.value(QStringLiteral("lastPlayed")).toString(),
                                                    Qt::ISODate);
        m_instances.append(instance);
    }

    // 实例列表读完后才能校验激活实例是否还存在
    m_activeInstanceId = contains(savedActive) ? savedActive : QString();
}

bool HorizonInstanceManager::save() const
{
    QJsonArray array;
    for (const HorizonInstance &instance : m_instances) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), instance.id);
        obj.insert(QStringLiteral("name"), instance.name);
        obj.insert(QStringLiteral("iconPath"), instance.iconPath);
        obj.insert(QStringLiteral("tag"), instance.tag);
        obj.insert(QStringLiteral("previousTag"), instance.previousTag);
        obj.insert(QStringLiteral("category"), instance.category);
        obj.insert(QStringLiteral("minecraftDir"), instance.minecraftDir);
        obj.insert(QStringLiteral("serverAddress"), instance.serverAddress);
        obj.insert(QStringLiteral("extraArgs"), instance.extraArgs);
        obj.insert(QStringLiteral("autoBackup"), instance.autoBackup);
        obj.insert(QStringLiteral("closeAfterLaunch"), instance.closeAfterLaunch);
        obj.insert(QStringLiteral("createdAt"), instance.createdAt.toString(Qt::ISODate));
        obj.insert(QStringLiteral("lastPlayed"), instance.lastPlayed.toString(Qt::ISODate));
        array.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("activeInstance"), m_activeInstanceId);
    root.insert(QStringLiteral("categories"), QJsonArray::fromStringList(m_categories));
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
                               QStringLiteral("crash-reports"), QStringLiteral("resourcepacks"),
                               QStringLiteral("shaderpacks"), QStringLiteral("datapacks"),
                               QStringLiteral("mods"),
                               QStringLiteral("backups"), QStringLiteral("screenshots")}) {
        QDir().mkpath(HorizonPaths::instanceDir(instance.id) + QLatin1Char('/') + sub);
    }

    m_instances.append(instance);
    if (m_activeInstanceId.isEmpty())
        m_activeInstanceId = instance.id;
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

bool HorizonInstanceManager::setInstanceIcon(const QString &id, const QString &iconPath)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    if (m_instances[index].iconPath == iconPath)
        return true;
    m_instances[index].iconPath = iconPath;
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
    if (m_activeInstanceId == id)
        m_activeInstanceId = m_instances.isEmpty() ? QString() : m_instances.first().id;
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::setInstanceTag(const QString &id, const QString &tag,
                                            bool rememberPrevious)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    if (m_instances[index].tag == tag)
        return true;
    if (rememberPrevious && !m_instances[index].tag.isEmpty())
        m_instances[index].previousTag = m_instances[index].tag;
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

bool HorizonInstanceManager::setLaunchOptions(const QString &id, const QString &serverAddress,
                                              const QString &extraArgs, bool autoBackup,
                                              bool closeAfterLaunch)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;
    HorizonInstance &instance = m_instances[index];
    instance.serverAddress = serverAddress.trimmed();
    instance.extraArgs = extraArgs.trimmed();
    instance.autoBackup = autoBackup;
    instance.closeAfterLaunch = closeAfterLaunch;
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::setInstanceCategory(const QString &id, const QString &category)
{
    const int index = indexOf(id);
    if (index < 0)
        return false;

    const QString normalized = category.trimmed();
    if (m_instances[index].category == normalized)
        return true;

    // 归入一个还没建过的分类时顺手把它加到分类列表里
    if (!normalized.isEmpty() && !m_categories.contains(normalized))
        m_categories.append(normalized);

    m_instances[index].category = normalized;
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::addCategory(const QString &name)
{
    const QString normalized = name.trimmed();
    if (normalized.isEmpty() || m_categories.contains(normalized))
        return false;
    m_categories.append(normalized);
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::renameCategory(const QString &oldName, const QString &newName)
{
    const QString oldTrimmed = oldName.trimmed();
    const QString newTrimmed = newName.trimmed();
    if (oldTrimmed.isEmpty() || newTrimmed.isEmpty() || oldTrimmed == newTrimmed
        || !m_categories.contains(oldTrimmed) || m_categories.contains(newTrimmed)) {
        return false;
    }

    m_categories[m_categories.indexOf(oldTrimmed)] = newTrimmed;
    for (HorizonInstance &instance : m_instances) {
        if (instance.category == oldTrimmed)
            instance.category = newTrimmed;
    }
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::removeCategory(const QString &name)
{
    const QString normalized = name.trimmed();
    if (normalized.isEmpty() || !m_categories.removeOne(normalized))
        return false;
    for (HorizonInstance &instance : m_instances) {
        if (instance.category == normalized)
            instance.category.clear();
    }
    save();
    emit changed();
    return true;
}

bool HorizonInstanceManager::copyInstanceSettings(const QString &fromId, const QString &toId)
{
    const int fromIndex = indexOf(fromId);
    const int toIndex = indexOf(toId);
    if (fromIndex < 0 || toIndex < 0 || fromIndex == toIndex)
        return false;

    const HorizonInstance &source = m_instances.at(fromIndex);
    HorizonInstance &target = m_instances[toIndex];
    target.iconPath = source.iconPath;
    target.minecraftDir = source.minecraftDir;
    target.serverAddress = source.serverAddress;
    target.extraArgs = source.extraArgs;
    target.autoBackup = source.autoBackup;
    target.closeAfterLaunch = source.closeAfterLaunch;
    if (!source.category.isEmpty()) {
        if (!m_categories.contains(source.category))
            m_categories.append(source.category);
        target.category = source.category;
    }
    save();
    emit changed();
    return true;
}

void HorizonInstanceManager::setActiveInstanceId(const QString &id)
{
    if (id == m_activeInstanceId)
        return;
    m_activeInstanceId = contains(id) ? id : QString();
    save();
    emit changed();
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
