/**
 * @file   CartManager.cpp
 * @brief  在线资源购物车实现
 * @author BlockBox Team
 * @date   2026-12-05
 */

#include "CartManager.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>

#include "../platform.h"

CartManager *CartManager::s_instance = nullptr;
QMutex CartManager::s_instanceMutex;

QString CartItem::displayName() const
{
    if (!info.chineseName.isEmpty())
        return info.chineseName;
    if (!info.name.isEmpty())
        return info.name;
    return info.englishName;
}

QString CartItem::displayType() const
{
    return ContentTypeConfig::getConfig(contentType).displayName;
}

CartManager::CartManager(QObject *parent)
    : QObject(parent)
{
    load();
}

CartManager::~CartManager() = default;

CartManager *CartManager::instance()
{
    if (!s_instance)
    {
        QMutexLocker locker(&s_instanceMutex);
        if (!s_instance)
            s_instance = new CartManager();
    }
    return s_instance;
}

QString CartManager::filePath() const
{
    return Platform::getDataDirectory() + QStringLiteral("/cart.json");
}

void CartManager::load()
{
    QMutexLocker locker(&m_mutex);

    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    m_items.clear();
    const QJsonArray arr = doc.object().value(QStringLiteral("items")).toArray();
    for (const QJsonValue &v : arr)
    {
        if (!v.isObject())
            continue;
        const QJsonObject obj = v.toObject();
        CartItem item;
        item.info = modInfoFromJson(obj.value(QStringLiteral("info")).toObject());
        item.contentType = static_cast<ContentType>(
            obj.value(QStringLiteral("contentType")).toInt(static_cast<int>(ContentType::Mod)));
        item.addedAt = static_cast<qint64>(
            obj.value(QStringLiteral("addedAt")).toDouble());
        // 没有 source/id 的旧数据没法下载，直接丢掉
        if (item.info.id.isEmpty() || item.info.source.isEmpty())
            continue;
        m_items.append(item);
    }
}

void CartManager::save()
{
    QJsonArray arr;
    for (const CartItem &item : m_items)
    {
        QJsonObject obj;
        obj[QStringLiteral("contentType")] = static_cast<int>(item.contentType);
        obj[QStringLiteral("addedAt")] = static_cast<double>(item.addedAt);
        obj[QStringLiteral("info")] = modInfoToJson(item.info);
        arr.append(obj);
    }

    QJsonObject root;
    root[QStringLiteral("items")] = arr;

    QDir().mkpath(QFileInfo(filePath()).absolutePath());
    QFile file(filePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        qWarning() << "[CartManager] 购物车文件写入失败:" << filePath()
                   << file.errorString();
        return;
    }
    file.write(QJsonDocument(root).toJson());
    file.close();
}

QList<CartItem> CartManager::items() const
{
    QMutexLocker locker(&m_mutex);
    return m_items;
}

int CartManager::count() const
{
    QMutexLocker locker(&m_mutex);
    return m_items.size();
}

bool CartManager::isEmpty() const
{
    return count() == 0;
}

bool CartManager::contains(const QString &source, const QString &id) const
{
    QMutexLocker locker(&m_mutex);
    for (const CartItem &item : m_items)
    {
        if (item.info.source == source && item.info.id == id)
            return true;
    }
    return false;
}

bool CartManager::contains(const ModInfo &info) const
{
    return contains(info.source, info.id);
}

bool CartManager::addItem(const ModInfo &info, ContentType contentType)
{
    if (info.id.isEmpty() || info.source.isEmpty())
        return false;

    CartItem added;
    {
        QMutexLocker locker(&m_mutex);
        for (const CartItem &item : m_items)
        {
            if (item.info.source == info.source && item.info.id == info.id)
                return false;
        }

        added.info = info;
        added.contentType = contentType;
        added.addedAt = QDateTime::currentMSecsSinceEpoch();
        m_items.append(added);
        save();
    }

    emit itemAdded(added);
    emit cartChanged(count());
    return true;
}

bool CartManager::removeItem(const QString &source, const QString &id)
{
    const QString key = source + QStringLiteral(":") + id;
    bool removed = false;
    {
        QMutexLocker locker(&m_mutex);
        for (int i = 0; i < m_items.size(); ++i)
        {
            if (m_items.at(i).info.source == source && m_items.at(i).info.id == id)
            {
                m_items.removeAt(i);
                removed = true;
                break;
            }
        }
        if (removed)
            save();
    }

    if (removed)
    {
        emit itemRemoved(key);
        emit cartChanged(count());
    }
    return removed;
}

void CartManager::clear()
{
    {
        QMutexLocker locker(&m_mutex);
        if (m_items.isEmpty())
            return;
        m_items.clear();
        save();
    }
    emit cartChanged(0);
}

CartManager::ToggleResult CartManager::toggleItem(const ModInfo &info, ContentType contentType)
{
    if (info.id.isEmpty() || info.source.isEmpty())
        return ToggleResult::Invalid;

    if (contains(info))
    {
        removeItem(info.source, info.id);
        return ToggleResult::Removed;
    }

    addItem(info, contentType);
    return ToggleResult::Added;
}
