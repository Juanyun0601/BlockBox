/**
 * @file   ExternalSchematicDetailPage.h
 * @brief  外部站点的投影详情页（Reden / BuildSchematics）
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 「资源 > 投影」四个来源的详情页现在是同一套版式（见 SchematicDetailShell）：
 * 通栏主题头 + 左栏下载 / 数据 + 右栏展示图与详细介绍，窄窗口叠成一栏。
 * 这一页负责 Reden 与 BuildSchematics：能直接下的就地存进当前实例的 schematics，
 * 只能去网站的给「在浏览器打开」兜底。
 */
#pragma once

#include <functional>

#include <QImage>
#include <QList>
#include <QVector>
#include <QWidget>

#include "utils/Schematic/BuildSchematicsApi.h"
#include "utils/Schematic/ProjectionPreviewCache.h"
#include "utils/Schematic/RedenSchematicApi.h"

class QLabel;
class QPushButton;
class SchematicDetailShell;

class ExternalSchematicDetailPage : public QWidget
{
    Q_OBJECT

public:
    explicit ExternalSchematicDetailPage(QWidget *parent = nullptr);

    /** 当前实例路径：决定投影下载到哪个实例的 schematics 目录 */
    void setInstancePath(const QString &path);

    /** 打开一份 Reden 投影（列表带过来的信息先上屏，详情回来再补） */
    void openRedenItem(const RedenSchematicInfo &item);

    /** 打开一份 BuildSchematics 投影（详情页在加载完时抓回来） */
    void openBuildSchematicItem(const BuildSchematicInfo &item);

signals:
    /** 有投影存进了当前实例（实例管理的投影列表可据此刷新） */
    void projectionSaved();

    /** 实例还没有投影目录、也没装投影模组：请求自动装好并把目录建出来 */
    void projectionModMissing();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum class Source
    {
        None,
        Reden,
        BuildSchematics
    };

    void buildUi();
    /** 换一份投影前的复位（清空三块区域与图片缓存） */
    void clearContent();
    void loadDetail();
    void renderPage();

    void renderHero();
    void renderRail();
    void renderMain();
    void appendImages(const QStringList &urls);
    void appendDescription(const QString &text);

    QPushButton *makePrimaryButton(QWidget *parent, const QString &text);
    QPushButton *makeSecondaryButton(QWidget *parent, const QString &text);
    void setRailStatus(const QString &text, bool error = false);

    void openWebPage();
    /** 下载落点：有实例进 schematics，没实例弹保存框；建不出目录返回空 */
    QString resolveTargetPath(const QString &fileName);

    void downloadRedenAttachment(const RedenAttachmentInfo &attachment);
    void downloadBuildSchematic();

    /** 把选中的投影取回临时缓存，用于预览 / 材料清单（不用先保存文件） */
    void ensureCachedForPreview(const QString &sourceKey, const QString &fileName,
                                const QString &purpose,
                                const ProjectionPreviewCache::StartFn &start,
                                const std::function<void(const QString &)> &onReady);
    void previewRedenAttachment(int index);
    void showRedenMaterials(int index);
    void previewBuildSchematic();
    void showBuildMaterials();
    void setPreviewButtonsEnabled(bool enabled);

    SchematicDetailShell *m_shell = nullptr;
    QLabel *m_railStatus = nullptr;
    QPushButton *m_previewButton = nullptr;   ///< 「投影预览」按钮（下载卡里）
    QPushButton *m_materialButton = nullptr;  ///< 「材料列表」按钮（下载卡里）
    bool m_previewBusy = false;               ///< 正在取回投影用于预览 / 材料清单

    Source m_source = Source::None;
    RedenSchematicInfo m_reden;
    BuildSchematicDetail m_build;
    BuildSchematicInfo m_buildListed;
    bool m_detailLoaded = false;
    bool m_loading = false;
    bool m_busy = false;
    int m_loadGeneration = 0;
    QString m_instancePath;

    QVector<QImage> m_imageCache;
    QList<QLabel *> m_imageLabels;
};
