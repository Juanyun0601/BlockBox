/**
 * @file   ForumDraftStore.cpp
 * @brief  发布页草稿本地存储的实现
 * @author BlockBox Team
 * @date   2026-12-06
 */
#include "ForumDraftStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QDateTime>

#include <algorithm>

#include "../platform.h"

namespace {
/** 草稿文件键名：草稿内容 + 保存时间各一份 */
constexpr auto kDraftsKey = "drafts";
constexpr auto kSavedAtKey = "savedAt";
} // namespace

ForumDraftStore *ForumDraftStore::instance()
{
    static ForumDraftStore *s_instance = new ForumDraftStore();
    return s_instance;
}

ForumDraftStore::ForumDraftStore(QObject *parent) : QObject(parent) {}

QString ForumDraftStore::filePath() const
{
    // 一个账号一份，换账号不会看到别人的草稿；未登录时没有文件
    return Platform::getDataDirectory() + QStringLiteral("/forum_drafts_%1.json").arg(m_accountId);
}

void ForumDraftStore::setAccount(int userId)
{
    const int accountId = userId > 0 ? userId : 0;
    if (m_accountId == accountId)
        return;
    m_accountId = accountId;
    m_drafts.clear();
    if (m_accountId > 0)
        load();
    emit changed();
}

void ForumDraftStore::load()
{
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonObject drafts = root.value(QString::fromLatin1(kDraftsKey)).toObject();
    for (auto it = drafts.constBegin(); it != drafts.constEnd(); ++it)
    {
        if (!it.key().isEmpty() && it.value().isObject())
            m_drafts.insert(it.key(), it.value().toObject());
    }
}

void ForumDraftStore::save()
{
    if (m_accountId <= 0)
        return;

    QJsonObject drafts;
    for (auto it = m_drafts.constBegin(); it != m_drafts.constEnd(); ++it)
    {
        if (!it.key().isEmpty() && !it.value().isEmpty())
            drafts.insert(it.key(), it.value());
    }
    QJsonObject root;
    root.insert(QString::fromLatin1(kDraftsKey), drafts);

    QDir().mkpath(QFileInfo(filePath()).absolutePath());
    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    // 写失败时 QSaveFile 不会覆盖原文件，之前的草稿还在
    file.commit();
}

bool ForumDraftStore::hasDraft(const QString &key) const
{
    return !key.isEmpty() && !m_drafts.value(key).isEmpty();
}

qint64 ForumDraftStore::savedAt(const QString &key) const
{
    const QJsonObject draft = m_drafts.value(key);
    if (draft.isEmpty())
        return 0;
    return static_cast<qint64>(draft.value(QString::fromLatin1(kSavedAtKey)).toDouble());
}

QStringList ForumDraftStore::keys() const
{
    QStringList result = m_drafts.keys();
    std::sort(result.begin(), result.end(), [this](const QString &a, const QString &b) {
        return savedAt(a) > savedAt(b);
    });
    return result;
}

void ForumDraftStore::saveDraft(const QString &key, const QJsonObject &draft)
{
    if (key.isEmpty() || m_accountId <= 0 || draft.isEmpty())
        return;

    QJsonObject stored = draft;
    stored.insert(QString::fromLatin1(kSavedAtKey),
                  static_cast<double>(QDateTime::currentSecsSinceEpoch()));
    m_drafts.insert(key, stored);
    save();
    emit changed();
}

void ForumDraftStore::removeDraft(const QString &key)
{
    if (key.isEmpty() || !m_drafts.contains(key))
        return;
    m_drafts.remove(key);
    save();
    emit changed();
}
