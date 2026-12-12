/**
 * @file   ForumDraftStore.h
 * @brief  发布页草稿的本地存储：按账号一份，按发布类型分开存
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 发布作品 / 帖子 / 教程时，写了一半的内容可以「存草稿」留在本机：
 *   - 一个账号一份文件，换账号不会串；
 *   - 快捷键按发布类型分开：帖子、资源（再按分类）、教程、问答、导航各存一份；
 *   - 只存表单里填的内容和选过的本机文件路径，附件本身还是发布时现传。
 * 草稿是纯本地的，换设备看不到；发出去之后对应那份会自动清掉。
 */

#pragma once

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class ForumDraftStore : public QObject
{
    Q_OBJECT

public:
    static ForumDraftStore *instance();

    /** 切换当前账号：换账号读另一份草稿文件，未登录时清空 */
    void setAccount(int userId);
    int accountId() const { return m_accountId; }

    bool hasDraft(const QString &key) const;
    QJsonObject draft(const QString &key) const { return m_drafts.value(key); }

    /** 这份草稿最近一次保存的时间（秒级时间戳），没有草稿返回 0 */
    qint64 savedAt(const QString &key) const;

    /** 有草稿的发布类型，新的排在前面 */
    QStringList keys() const;

    void saveDraft(const QString &key, const QJsonObject &draft);
    void removeDraft(const QString &key);

signals:
    /** 草稿增删 / 覆盖后发出，界面可以刷新草稿提示条 */
    void changed();

private:
    explicit ForumDraftStore(QObject *parent = nullptr);

    QString filePath() const;
    void load();
    void save();

    int m_accountId = 0;
    QHash<QString, QJsonObject> m_drafts;
};
