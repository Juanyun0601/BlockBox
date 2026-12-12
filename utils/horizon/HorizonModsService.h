/**
 * @file   HorizonModsService.h
 * @brief  Rust 版资源下载：调用 Horizon 官方启动器的 mods search / mods install
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 方块盒子不自己维护模组/资源索引，直接让官方启动器去 Modrinth / Horizon 注册表
 * 搜索与安装：搜索结果由 `mods search --json` 给出，安装由 `mods install` 完成。
 * 安装时的 HORIZON_HOME 指向当前 Rust 实例，所以资源会落进该实例对应目录。
 */

#ifndef HORIZONMODSSERVICE_H
#define HORIZONMODSSERVICE_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QVector>

class QProcess;

struct HorizonModItem
{
    QString id;
    QString slug;
    QString title;
    QString summary;
    QString author;
    QString support;  ///< Works / Partly / No
    QString reason;   ///< 不兼容时的原因
    QString page;
    QString source;   ///< 来自哪个源：modrinth / horizon（安装要用同一个源）
    qint64 downloads = 0;
};

class HorizonModsService : public QObject
{
    Q_OBJECT

public:
    enum class Kind {
        Mod = 0,
        ResourcePack,
        ShaderPack,
        DataPack,
        Modpack
    };

    static HorizonModsService *instance();

    /** 搜索（query 为空时列出热门）；source 为 modrinth 或 horizon */
    void search(Kind kind, const QString &query = QString(),
                const QString &source = QStringLiteral("modrinth"));
    /** 安装到指定 Rust 实例；source 留空时用搜索结果自带的来源 */
    void install(const HorizonModItem &item, Kind kind, const QString &instanceId,
                 const QString &world = QString(),
                 const QString &source = QString());

    bool isSearching() const { return m_searchProcess != nullptr; }
    bool isInstalling() const { return m_installProcess != nullptr; }

    /** 官方支持状态的中文文案 */
    static QString supportText(const HorizonModItem &item);

signals:
    void searchFinished(bool ok, const QVector<HorizonModItem> &items,
                        const QString &message);
    void installLog(const QString &line);
    void installFinished(bool ok, const QString &message);

private:
    explicit HorizonModsService(QObject *parent = nullptr);

    QString launcherPath() const;
    static QString kindArgument(Kind kind);

    QProcess *m_searchProcess = nullptr;
    QProcess *m_installProcess = nullptr;
    QByteArray m_installBuffer;
};

#endif // HORIZONMODSSERVICE_H
