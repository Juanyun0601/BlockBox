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
#include <QStringList>
#include <QVector>

struct HorizonInstance
{
    QString id;              ///< 目录名，同时是唯一 ID
    QString name;            ///< 显示名
    QString iconPath;        ///< 自定义实例图标（可为空，空时卡片用 Rust 徽标）
    QString tag;             ///< 使用的版本 tag
    QString previousTag;     ///< 升级前用的版本 tag（用于一键回滚，可为空）
    QString category;        ///< 自定义分类（空 = 未分类）
    QString minecraftDir;    ///< 最近一次准备资源用的 26.3 目录
    QString serverAddress;   ///< 启动后自动进入的服务器（host:port，可为空）
    QString extraArgs;       ///< 透传给游戏本体的额外参数
    bool autoBackup = false; ///< 启动前自动备份存档
    bool closeAfterLaunch = false; ///< 游戏启动成功后自动关闭方块盒子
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
    /** 设置实例图标（空路径表示恢复默认 Rust 徽标） */
    bool setInstanceIcon(const QString &id, const QString &iconPath);
    /** 删除实例：目录与注册表一起清掉（调用方负责先确认） */
    bool removeInstance(const QString &id);
    /**
     * @brief 切换实例使用的版本
     * @param rememberPrevious 是否把旧版本记为「上一版」（升级留回滚点）
     */
    bool setInstanceTag(const QString &id, const QString &tag, bool rememberPrevious = true);
    bool setInstanceMinecraftDir(const QString &id, const QString &dir);
    /** 保存实例的启动选项（服务器地址 / 额外参数 / 自动备份 / 启动后关闭） */
    bool setLaunchOptions(const QString &id, const QString &serverAddress,
                          const QString &extraArgs, bool autoBackup, bool closeAfterLaunch);
    void markLaunched(const QString &id);

    // ── 实例分类（实例管理页左侧的分类区）──
    /** 已建好的分类（按创建顺序，不含「未分类」） */
    QStringList categories() const { return m_categories; }
    /** 把实例归入某个分类；传空字符串表示移回「未分类」 */
    bool setInstanceCategory(const QString &id, const QString &category);
    bool addCategory(const QString &name);
    /** 重命名分类：实例自己的分类字段跟着改 */
    bool renameCategory(const QString &oldName, const QString &newName);
    /** 删除分类：属于它的实例全部回到「未分类」 */
    bool removeCategory(const QString &name);

    /**
     * @brief 复制实例的设置（不含存档等数据）
     *
     * 「复制实例」先建一条新记录，再把图标、分类、版本、26.3 目录与启动选项
     * 一起抄过去，最后在后台复制实例目录。
     */
    bool copyInstanceSettings(const QString &fromId, const QString &toId);

    /** 当前激活实例（顶栏实例卡、首页启动入口共用） */
    QString activeInstanceId() const { return m_activeInstanceId; }
    void setActiveInstanceId(const QString &id);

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
    QString m_activeInstanceId;
    QStringList m_categories;
};

#endif // HORIZONINSTANCEMANAGER_H
