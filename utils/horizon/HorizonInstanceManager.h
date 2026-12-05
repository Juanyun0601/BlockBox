/**
 * @file   HorizonInstanceManager.h
 * @brief  Rust 版（Horizon）实例注册表
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 一个实例 = 一套游戏数据目录（HORIZON_HOME）+ 一个版本 tag。
 * 版本本体在 runtime/versions 里共享，实例只隔离存档、设置与日志。
 * 注册表落在 <数据目录>/horizon/meta.json。
 */

#ifndef HORIZONINSTANCEMANAGER_H
#define HORIZONINSTANCEMANAGER_H

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>

struct HorizonInstance
{
    QString id;              ///< 目录名，同时是唯一 ID
    QString name;            ///< 显示名
    QString tag;             ///< 使用的版本 tag
    QString minecraftDir;    ///< 最近一次准备资源用的 26.3 目录
    QDateTime createdAt;
    QDateTime lastPlayed;
};

class HorizonInstanceManager : public QObject
{
    Q_OBJECT

public:
    static HorizonInstanceManager *instance();

    QVector<HorizonInstance> instances() const { return m_instances; }
    HorizonInstance instanceById(const QString &id) const;
    bool contains(const QString &id) const;

    /** 新建实例：建目录，tag 为空时取最近安装的版本 */
    HorizonInstance createInstance(const QString &name, const QString &tag);
    bool renameInstance(const QString &id, const QString &newName);
    /** 删除实例：目录与注册表一起清掉（调用方负责先确认） */
    bool removeInstance(const QString &id);
    bool setInstanceTag(const QString &id, const QString &tag);
    bool setInstanceMinecraftDir(const QString &id, const QString &dir);
    void markLaunched(const QString &id);

    /** 最近使用的实例（没有实例时返回空） */
    HorizonInstance mostRecent() const;

signals:
    void changed();

private:
    explicit HorizonInstanceManager(QObject *parent = nullptr);

    void load();
    bool save() const;
    QString generateId() const;
    int indexOf(const QString &id) const;

    QVector<HorizonInstance> m_instances;
};

#endif // HORIZONINSTANCEMANAGER_H
