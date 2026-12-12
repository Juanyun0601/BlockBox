/**
 * @file   CartManager.h
 * @brief  在线资源购物车 - 单例
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 资源列表页卡片上的「加入购物车」把在线资源（CurseForge / Modrinth）放进来，
 * 之后在账户页 / 资源页打开购物车，勾选一批一起下载。
 * 本地持久化到数据目录 cart.json，重启启动器后还在。
 */
#pragma once

#include <QList>
#include <QMutex>
#include <QObject>
#include <QRecursiveMutex>
#include <QString>

#include "content/ContentData.h"

/** 购物车里的一条资源（只存展示信息，下载时按 source + id 重新拉详情/版本） */
struct CartItem
{
    ModInfo info;
    ContentType contentType = ContentType::Mod;
    qint64 addedAt = 0;

    /** 全局唯一键：source:id，同一资源在购物车里只会有一条 */
    QString key() const { return info.source + QStringLiteral(":") + info.id; }
    QString displayName() const;
    QString displayType() const;
};

class CartManager : public QObject
{
    Q_OBJECT

public:
    static CartManager *instance();

    QList<CartItem> items() const;
    int count() const;
    bool isEmpty() const;

    bool contains(const QString &source, const QString &id) const;
    bool contains(const ModInfo &info) const;

    /** 加入购物车；信息不完整或已在车里返回 false */
    bool addItem(const ModInfo &info, ContentType contentType);
    /** 按 source + id 移除；本来就不在车里返回 false */
    bool removeItem(const QString &source, const QString &id);
    /** 清空购物车 */
    void clear();

    /** 加入 / 移出购物车（已在车里就移除）：卡片上的购物车按钮用 */
    enum class ToggleResult { Added, Removed, Invalid };
    ToggleResult toggleItem(const ModInfo &info, ContentType contentType);

signals:
    /** 购物车内容有变化（数量作为便捷参数） */
    void cartChanged(int count);
    void itemAdded(const CartItem &item);
    void itemRemoved(const QString &key);

private:
    explicit CartManager(QObject *parent = nullptr);
    ~CartManager() override;

    void load();
    void save();
    QString filePath() const;

    static CartManager *s_instance;
    static QMutex s_instanceMutex;

    mutable QRecursiveMutex m_mutex;
    QList<CartItem> m_items;
};
