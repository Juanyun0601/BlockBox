/**
 * @file   FclLayoutDownloadDialog.h
 * @brief  在线下载 FCL 键位布局的弹窗
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * FCL（Fold Craft Launcher）官方仓库里有一批玩家分享的触控布局。这里按
 * 分类 / 关键词列出这些布局，点「使用」会取回最新版本并直接套进触屏键位
 * 编辑器；下载完不落盘成文件，导入结果只交给调用方。
 */
#ifndef FCLLAYOUTDOWNLOADDIALOG_H
#define FCLLAYOUTDOWNLOADDIALOG_H

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

#include "AppDialogBase.h"
#include "utils/FclLayout.h"
#include "utils/MobileControlSettings.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QScrollArea;
class QVBoxLayout;

class FclLayoutDownloadDialog : public AppDialogBase
{
    Q_OBJECT

public:
    explicit FclLayoutDownloadDialog(QWidget *parent = nullptr);

    /// 选中并下载成功的布局（未下载时为空）
    QVector<MobileControlSettings::TouchControl> layout() const { return m_layout; }
    /// 布局名（下载失败时为空）
    QString layoutName() const { return m_layoutName; }
    /// 导入时产生的提示（忽略了哪些东西）
    QStringList warnings() const { return m_warnings; }

private:
    void buildUi();
    void initStyle();

    /// 拉取仓库列表（index.json + category.json）
    void reload();
    /// 抓一份 JSON，先试当前源，失败再自动换另一个源
    void fetchJson(const QString &relativePath, int generation,
                   const std::function<void(bool ok, const QByteArray &data)> &done);
    /// fetchJson 的多源回退实现：按顺序尝试 urls 里的地址
    void fetchJsonAt(const QStringList &urls, int index, int generation,
                     const std::function<void(bool ok, const QByteArray &data)> &done);
    /// 列表重排（按关键词 / 分类过滤）
    void rebuildList();
    /// 下载某个布局的最新版本并导入
    void downloadEntry(const QString &id, const QString &name);
    /// 从本地文件导入（和编辑器里的「导入 FCL 布局」同一套解析）
    void importFromFile();
    void applyResult(const FclLayout::ImportResult &result);
    void setStatus(const QString &text, bool busy = false);
    void setLoading(bool loading);

    bool isChinese() const;

    QNetworkAccessManager *m_network = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_sourceCombo = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_retryBtn = nullptr;
    QPushButton *m_refreshBtn = nullptr;
    QPushButton *m_fileBtn = nullptr;
    QScrollArea *m_scroll = nullptr;
    QWidget *m_listBody = nullptr;
    QVBoxLayout *m_listLayout = nullptr;
    QLabel *m_emptyLabel = nullptr;

    bool m_mobileMode = false; ///< 手机形态：卡片铺满整屏、筛选行竖排、列表可手指拖动

    QVector<FclLayout::RepoEntry> m_entries;
    QVector<FclLayout::RepoCategory> m_categories;
    int m_generation = 0;   ///< 每次重新拉列表自增，用来丢弃过期回调
    bool m_loadFailed = false;
    bool m_busy = false;

    QVector<MobileControlSettings::TouchControl> m_layout;
    QString m_layoutName;
    QStringList m_warnings;
};

#endif // FCLLAYOUTDOWNLOADDIALOG_H
