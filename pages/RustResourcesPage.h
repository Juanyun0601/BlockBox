/**
 * @file   RustResourcesPage.h
 * @brief  Rust 版资源页：通过 Horizon 官方启动器搜索并安装整合包 / 模组 / 资源包 / 光影包 / 数据包
 * @author BlockBox Team
 * @date   2026-12-06
 */

#ifndef RUSTRESOURCESPAGE_H
#define RUSTRESOURCESPAGE_H

#include <QStringList>
#include <QVector>
#include <QWidget>

#include "utils/horizon/HorizonModsService.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class SearchSuggestPopup;
class QTimer;

class RustResourcesPage : public QWidget
{
    Q_OBJECT

public:
    enum class Category {
        Modpacks = 0,
        Mods,
        ResourcePacks,
        ShaderPacks,
        DataPacks
    };

    explicit RustResourcesPage(QWidget *parent = nullptr);

    void setCategory(Category category);
    /** 导入整合包：直接弹出本地文件选择 */
    void openModpackImport();
    void refresh();

private:
    void buildUi();
    void startSearch();
    void showResults(bool ok, const QVector<HorizonModItem> &items,
                     const QString &message);
    void installSelected();
    void openSelectedPage();
    void installLocalFile();
    void updateButtons();
    /** 搜索框联想词：点到空框看历史 / 猜你想搜，输入后看候选 */
    void setupSearchSuggestions();
    void refreshSearchSuggestions();
    void rememberSearchKeyword(const QString &keyword);

    HorizonModsService::Kind serviceKind() const;
    /** 当前分类对应的内容类型键（mod / resourcepack / shader / datapack / modpack） */
    QString kindKey() const;
    QString categoryTitle(Category category) const;
    QString categoryHint(Category category) const;
    QString instanceId() const;
    QString selectedWorld() const;

    Category m_category = Category::Modpacks;
    QVector<HorizonModItem> m_items;

    QLabel *m_title = nullptr;
    QLabel *m_subtitle = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    SearchSuggestPopup *m_suggest = nullptr;
    QTimer *m_suggestTimer = nullptr;
    QStringList m_recentSearches;
    QComboBox *m_sourceCombo = nullptr;
    QPushButton *m_searchBtn = nullptr;
    QLabel *m_status = nullptr;
    QListWidget *m_resultList = nullptr;
    QPushButton *m_installBtn = nullptr;
    QPushButton *m_openPageBtn = nullptr;
    QPushButton *m_localInstallBtn = nullptr;
    QPushButton *m_importModpackBtn = nullptr;
    QPlainTextEdit *m_log = nullptr;
};

#endif // RUSTRESOURCESPAGE_H
