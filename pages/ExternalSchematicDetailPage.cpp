/**
 * @file   ExternalSchematicDetailPage.cpp
 * @brief  外部站点投影详情页实现（Reden / BuildSchematics）
 * @author BlockBox Team
 * @date   2026-12-11
 */

#include "ExternalSchematicDetailPage.h"

#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>

#include "components/ForumKit.h"
#include "components/NotificationManager.h"
#include "components/ProjectionMaterialDialog.h"
#include "components/ProjectionPreviewDialog.h"
#include "components/SchematicDetailShell.h"
#include "components/ScreenshotViewer.h"
#include "utils/DownloadTaskManager.h"
#include "utils/ForumImageStore.h"
#include "utils/IconHelper.h"
#include "utils/Schematic/ProjectionPreviewCache.h"
#include "utils/Schematic/SchematicDownloadTarget.h"
#include "utils/ThemeManager.h"

namespace {

/** Reden 的更新时间戳（毫秒）转成年月日 */
QString dateOfMillis(qint64 millis)
{
    if (millis <= 0)
        return QString();
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(millis);
    return dt.isValid() ? dt.toString(QStringLiteral("yyyy-MM-dd")) : QString();
}

/** 「1.21.7 · 1.21.8 · …」版本列表，太长时用 +N 收尾 */
QString versionLine(const QStringList &versions, int limit = 8)
{
    if (versions.isEmpty())
        return QString();
    QStringList shown = versions.mid(0, limit);
    if (versions.size() > limit)
        shown.append(QObject::tr("+%1").arg(versions.size() - limit));
    return shown.join(QStringLiteral(" · "));
}

/** 方块数带千分位：4005 → 4,005，页面上一眼看出量级 */
QString countText(int value)
{
    return QLocale(QLocale::English).toString(value);
}

/** 弹窗标题用的投影名：优先文件名，缺了就退回站点给的标题 */
QString projectionDisplayName(const QString &fileName, const QString &fallback)
{
    QString name = QFileInfo(fileName).completeBaseName().trimmed();
    if (name.isEmpty())
        name = fallback.trimmed();
    return name.isEmpty() ? QObject::tr("未命名投影") : name;
}

/** 下载卡里的次操作按钮（投影预览 / 材料列表），与论坛投影帖同款 */
QPushButton *makeRailActionButton(QWidget *parent, const QString &text, const QString &iconPath,
                                  const QString &objectName)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(objectName);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(36);
    button->setIcon(IconHelper::loadColoredIcon(
        iconPath, QColor(ThemeManager::instance()->currentThemeColor()), 16));
    button->setIconSize(QSize(16, 16));
    return button;
}

/**
 * @brief 预览图标签：随卡片宽度等比缩放（竖图限高），点击交给页面 eventFilter 放大
 */
class PreviewImageLabel : public QLabel
{
public:
    explicit PreviewImageLabel(QWidget *parent = nullptr)
        : QLabel(parent)
    {
        setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        setCursor(Qt::PointingHandCursor);
    }

    void setImage(const QImage &image)
    {
        m_image = image;
        setFixedHeight(heightForWidth(width()));
        updateScaled();
    }

    bool hasHeightForWidth() const override { return !m_image.isNull(); }

    int heightForWidth(int width) const override
    {
        if (m_image.isNull() || m_image.width() <= 0)
            return 0;
        // 竖图别把页面拉成一条长卷轴：限高 460，剩下的空间居中留白
        return qBound(40, int(qreal(width) * m_image.height() / m_image.width()), 460);
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLabel::resizeEvent(event);
        if (m_image.isNull())
            return;
        setFixedHeight(heightForWidth(width()));
        updateScaled();
    }

private:
    void updateScaled()
    {
        if (m_image.isNull())
            return;
        const qreal dpr = devicePixelRatioF();
        const int targetW = qMax(1, int(width() * dpr));
        const int targetH = qMax(1, int(height() * dpr));
        setPixmap(QPixmap::fromImage(m_image).scaled(
            targetW, targetH, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    QImage m_image;
};

} // namespace

ExternalSchematicDetailPage::ExternalSchematicDetailPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void ExternalSchematicDetailPage::buildUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_shell = new SchematicDetailShell(this);
    layout->addWidget(m_shell, 1);

    // 详情拉取失败时状态行里给一个「重试」链接
    connect(m_shell->statusLabel(), &QLabel::linkActivated, this, [this](const QString &) {
        loadDetail();
    });
}

void ExternalSchematicDetailPage::setInstancePath(const QString &path)
{
    m_instancePath = path;
}

void ExternalSchematicDetailPage::clearContent()
{
    m_source = Source::None;
    m_reden = RedenSchematicInfo();
    m_build = BuildSchematicDetail();
    m_buildListed = BuildSchematicInfo();
    m_detailLoaded = false;
    m_loading = false;
    m_busy = false;
    m_previewBusy = false;
    m_previewButton = nullptr;
    m_materialButton = nullptr;
    m_railStatus = nullptr;
    m_imageCache.clear();
    m_imageLabels.clear();
    m_shell->clearSections();
    m_shell->clearStatus();
}

void ExternalSchematicDetailPage::openRedenItem(const RedenSchematicInfo &item)
{
    clearContent();
    m_source = Source::Reden;
    m_reden = item;
    renderPage();
    loadDetail();
}

void ExternalSchematicDetailPage::openBuildSchematicItem(const BuildSchematicInfo &item)
{
    clearContent();
    m_source = Source::BuildSchematics;
    m_buildListed = item;

    // 列表只给了标题 / 分类 / 尺寸，先按这些把页面撑起来，详情回来再补齐
    m_build = BuildSchematicDetail();
    m_build.slug = item.slug;
    m_build.title = item.title;
    m_build.category = item.category;
    m_build.dimension = item.dimension;
    m_build.previewUrl = item.previewUrl;

    renderPage();
    loadDetail();
}

void ExternalSchematicDetailPage::loadDetail()
{
    if (m_source == Source::None)
        return;

    const int generation = ++m_loadGeneration;
    // 重新拉详情意味着上一轮预览取回不算数了，按钮恢复可用
    m_previewBusy = false;
    setPreviewButtonsEnabled(true);
    m_loading = true;
    m_shell->setStatus(m_source == Source::Reden ? tr("正在加载 Reden 的投影详情…")
                                                 : tr("正在加载 BuildSchematics 的详情…"));

    auto failed = [this, generation](const QString &message, int) {
        if (generation != m_loadGeneration)
            return;
        m_loading = false;
        m_shell->setStatus(tr("详情加载失败：%1<br>点<a href=\"retry\">这里</a>重试").arg(message),
                           true);
    };

    if (m_source == Source::Reden)
    {
        RedenSchematicApi::instance()->fetchDetail(
            m_reden,
            [this, generation](const RedenSchematicInfo &detail) {
                if (generation != m_loadGeneration)
                    return;
                m_loading = false;
                m_reden = detail;
                m_detailLoaded = true;
                renderPage();
                m_shell->clearStatus();
            },
            failed);
        return;
    }

    BuildSchematicsApi::instance()->fetchDetail(
        m_buildListed,
        [this, generation](const BuildSchematicDetail &detail) {
            if (generation != m_loadGeneration)
                return;
            m_loading = false;
            m_build = detail;
            m_detailLoaded = true;
            renderPage();
            m_shell->clearStatus();
        },
        failed);
}

void ExternalSchematicDetailPage::renderPage()
{
    m_imageLabels.clear();
    m_imageCache.clear();
    m_railStatus = nullptr;
    m_shell->clearSections();

    if (m_source == Source::None)
        return;

    renderHero();
    renderRail();
    renderMain();
    m_shell->setHeroVisible(true);
}

void ExternalSchematicDetailPage::renderHero()
{
    const bool reden = (m_source == Source::Reden);
    const QString title = (reden ? m_reden.name : m_build.title).trimmed();
    if (title.isEmpty())
        return;

    QWidget *hero = m_shell->heroCard();

    // ── 徽章行：来源 + 类型 / 分类 ──
    auto *flags = m_shell->addHeroFlagsRow();
    flags->addWidget(ForumKit::makeBadge(hero, reden ? tr("Reden") : tr("BuildSchematics")));
    if (reden)
    {
        flags->addWidget(
            ForumKit::makeBadge(hero, m_reden.isGenerator() ? tr("参数生成") : tr("文件分享")));
        if (!m_reden.tags.isEmpty())
            flags->addWidget(ForumKit::makeBadge(hero, m_reden.tags.first()));
    }
    else if (!m_build.category.trimmed().isEmpty())
    {
        flags->addWidget(ForumKit::makeBadge(hero, m_build.category.trimmed()));
    }
    flags->addStretch(1);

    // ── 标题 ──
    auto *titleLabel = new QLabel(title, hero);
    titleLabel->setObjectName(QStringLiteral("forumPluginHeroTitle"));
    titleLabel->setWordWrap(true);
    titleLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_shell->heroBody()->addWidget(titleLabel);

    // ── 副标题：投影名 / 文件名（和标题不一样时才显示） ──
    QStringList subBits;
    if (reden)
    {
        const QString projectionName = m_reden.name.trimmed();
        if (!projectionName.isEmpty() && projectionName != title && !m_reden.attachments.isEmpty())
            subBits << m_reden.attachments.first().name;
    }
    else if (!m_build.downloadFile.trimmed().isEmpty())
    {
        subBits << m_build.downloadFile.trimmed();
    }
    if (!subBits.isEmpty())
    {
        auto *sub = new QLabel(subBits.join(QStringLiteral("  ·  ")), hero);
        sub->setObjectName(QStringLiteral("forumPluginHeroSub"));
        sub->setWordWrap(true);
        m_shell->heroBody()->addWidget(sub);
    }

    // ── 元信息：作者 · 更新 / 尺寸 · 方块数 · 大小 ──
    QStringList metaBits;
    const QString author = (reden ? m_reden.authorName : m_build.authorName).trimmed();
    metaBits << (author.isEmpty() ? tr("作者未知") : tr("作者 %1").arg(author));
    if (reden)
    {
        const QString updated = dateOfMillis(m_reden.updatedAt);
        if (!updated.isEmpty())
            metaBits << tr("%1 更新").arg(updated);
        if (m_reden.downloads > 0)
            metaBits << tr("%1 次下载").arg(m_reden.downloads);
    }
    else
    {
        if (!m_build.dimension.trimmed().isEmpty())
            metaBits << m_build.dimension.trimmed();
        if (m_build.blockCount > 0)
            metaBits << tr("%1 个方块").arg(countText(m_build.blockCount));
        if (!m_build.fileSizeText.trimmed().isEmpty())
            metaBits << m_build.fileSizeText.trimmed();
    }
    auto *meta = new QLabel(metaBits.join(QStringLiteral(" · ")), hero);
    meta->setObjectName(QStringLiteral("forumPluginHeroMeta"));
    meta->setWordWrap(true);
    m_shell->heroBody()->addWidget(meta);

    // ── 适配版本 / 标签 ──
    const QStringList versions = reden ? m_reden.versions : m_build.versions;
    if (!versions.isEmpty())
    {
        auto *versionLabel = new QLabel(tr("适配版本：%1").arg(versionLine(versions)), hero);
        versionLabel->setObjectName(QStringLiteral("forumPluginHint"));
        versionLabel->setWordWrap(true);
        m_shell->heroBody()->addWidget(versionLabel);
    }

    if (reden && m_reden.tags.size() > 1)
    {
        auto *tagLabel =
            new QLabel(tr("标签：%1").arg(versionLine(m_reden.tags, 6)), hero);
        tagLabel->setObjectName(QStringLiteral("forumPluginHint"));
        tagLabel->setWordWrap(true);
        m_shell->heroBody()->addWidget(tagLabel);
    }
    else if (!reden && !m_build.theme.trimmed().isEmpty())
    {
        auto *themeLabel = new QLabel(tr("主题：%1").arg(m_build.theme.trimmed()), hero);
        themeLabel->setObjectName(QStringLiteral("forumPluginHint"));
        themeLabel->setWordWrap(true);
        m_shell->heroBody()->addWidget(themeLabel);
    }
}

QPushButton *ExternalSchematicDetailPage::makePrimaryButton(QWidget *parent, const QString &text)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(QStringLiteral("forumPluginInstallBtn"));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(42);
    button->setIcon(IconHelper::loadColoredIcon(QStringLiteral(":/Images/Icons/download.svg"),
                                                QColor(QStringLiteral("#ffffff")), 18));
    button->setIconSize(QSize(18, 18));
    return button;
}

QPushButton *ExternalSchematicDetailPage::makeSecondaryButton(QWidget *parent, const QString &text)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(QStringLiteral("forumSchematicPreviewBtn"));
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(36);
    button->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/external_link.svg"),
        QColor(ThemeManager::instance()->currentThemeColor()), 16));
    button->setIconSize(QSize(16, 16));
    return button;
}

void ExternalSchematicDetailPage::renderRail()
{
    const bool reden = (m_source == Source::Reden);
    m_previewButton = nullptr;
    m_materialButton = nullptr;

    // ── 「下载」小节：和论坛投影帖详情页同一个位置、同一个主按钮 ──
    QFrame *downloadSection = m_shell->addRailSection(tr("下载"));
    auto *downloadLayout = qobject_cast<QVBoxLayout *>(downloadSection->layout());
    if (!downloadLayout)
        return;

    if (reden)
    {
        if (m_reden.isGenerator())
        {
            auto *hint = new QLabel(
                tr("这是参数生成型投影：作者只给了生成参数，要按你要的尺寸在 Reden 网站上现场生成，"
                   "启动器里存不了文件。"),
                downloadSection);
            hint->setObjectName(QStringLiteral("forumPluginHint"));
            hint->setWordWrap(true);
            downloadLayout->addWidget(hint);

            auto *generateButton = makePrimaryButton(downloadSection, tr("去 Reden 生成"));
            generateButton->setIcon(IconHelper::loadColoredIcon(
                QStringLiteral(":/Images/Icons/globe.svg"), QColor(QStringLiteral("#ffffff")), 18));
            connect(generateButton, &QPushButton::clicked, this,
                    &ExternalSchematicDetailPage::openWebPage);
            downloadLayout->addWidget(generateButton);
        }
        else if (!m_reden.attachments.isEmpty())
        {
            // 一份投影挂了多份文件：先挑版本，再下载
            QComboBox *versionCombo = nullptr;
            if (m_reden.attachments.size() > 1)
            {
                versionCombo = new QComboBox(downloadSection);
                versionCombo->setObjectName(QStringLiteral("forumField"));
                versionCombo->setToolTip(tr("挑要下载的版本：主世界 / 下界等各是一份投影"));
                for (int i = 0; i < m_reden.attachments.size(); ++i)
                {
                    const RedenAttachmentInfo &file = m_reden.attachments.at(i);
                    versionCombo->addItem(tr("%1 · %2").arg(file.name,
                                                            ForumKit::humanFileSize(file.size)),
                                          i);
                }
                downloadLayout->addWidget(versionCombo);
            }

            auto *downloadButton = makePrimaryButton(
                downloadSection,
                versionCombo ? tr("下载选中的版本") : tr("下载投影"));
            connect(downloadButton, &QPushButton::clicked, this, [this, versionCombo]() {
                const int index = versionCombo ? versionCombo->currentData().toInt() : 0;
                if (index < 0 || index >= m_reden.attachments.size())
                    return;
                downloadRedenAttachment(m_reden.attachments.at(index));
            });
            downloadLayout->addWidget(downloadButton);

            // 不想先下载也能看看长什么样：点一下就三维预览（文件会先悄悄取回本机缓存）
            auto *previewButton = makeRailActionButton(
                downloadSection, tr("投影预览"),
                QStringLiteral(":/Images/Icons/nav_projection.svg"),
                QStringLiteral("forumSchematicPreviewBtn"));
            previewButton->setToolTip(tr("不用先保存文件：直接在这里用三维视图看这份投影"));
            connect(previewButton, &QPushButton::clicked, this, [this, versionCombo]() {
                const int index = versionCombo ? versionCombo->currentData().toInt() : 0;
                previewRedenAttachment(index);
            });
            downloadLayout->addWidget(previewButton);
            m_previewButton = previewButton;

            // 备料前先看一眼要准备什么：同样不用先下载，点一下把整份投影的材料数出来
            auto *materialButton = makeRailActionButton(
                downloadSection, tr("材料列表"), QStringLiteral(":/Images/Icons/list.svg"),
                QStringLiteral("forumSchematicMaterialBtn"));
            materialButton->setToolTip(tr("不用先保存文件：看看这份投影要用哪些方块、各要多少个"));
            connect(materialButton, &QPushButton::clicked, this, [this, versionCombo]() {
                const int index = versionCombo ? versionCombo->currentData().toInt() : 0;
                showRedenMaterials(index);
            });
            downloadLayout->addWidget(materialButton);
            m_materialButton = materialButton;
        }
        else
        {
            auto *hint = new QLabel(m_loading ? tr("正在取回文件清单…")
                                              : tr("这份投影没带可下载的文件，去 Reden 原帖看看作者放的链接"),
                                    downloadSection);
            hint->setObjectName(QStringLiteral("forumPluginHint"));
            hint->setWordWrap(true);
            downloadLayout->addWidget(hint);
        }

        auto *openButton = makeSecondaryButton(downloadSection, tr("在浏览器打开原帖"));
        connect(openButton, &QPushButton::clicked, this,
                &ExternalSchematicDetailPage::openWebPage);
        downloadLayout->addWidget(openButton);
    }
    else
    {
        auto *downloadButton = makePrimaryButton(downloadSection, tr("下载投影"));
        downloadButton->setEnabled(m_detailLoaded && !m_busy);
        connect(downloadButton, &QPushButton::clicked, this,
                &ExternalSchematicDetailPage::downloadBuildSchematic);
        downloadLayout->addWidget(downloadButton);

        // 和论坛投影帖同款：不用先保存文件，直接三维预览 / 数材料
        auto *previewButton = makeRailActionButton(
            downloadSection, tr("投影预览"), QStringLiteral(":/Images/Icons/nav_projection.svg"),
            QStringLiteral("forumSchematicPreviewBtn"));
        previewButton->setToolTip(tr("不用先保存文件：直接在这里用三维视图看这份投影"));
        connect(previewButton, &QPushButton::clicked, this,
                &ExternalSchematicDetailPage::previewBuildSchematic);
        downloadLayout->addWidget(previewButton);
        m_previewButton = previewButton;

        auto *materialButton = makeRailActionButton(
            downloadSection, tr("材料列表"), QStringLiteral(":/Images/Icons/list.svg"),
            QStringLiteral("forumSchematicMaterialBtn"));
        materialButton->setToolTip(tr("不用先保存文件：看看这份投影要用哪些方块、各要多少个"));
        connect(materialButton, &QPushButton::clicked, this,
                &ExternalSchematicDetailPage::showBuildMaterials);
        downloadLayout->addWidget(materialButton);
        m_materialButton = materialButton;

        auto *openButton = makeSecondaryButton(downloadSection, tr("在浏览器打开官网详情"));
        connect(openButton, &QPushButton::clicked, this,
                &ExternalSchematicDetailPage::openWebPage);
        downloadLayout->addWidget(openButton);
    }

    // 详情没到 / 正在下载 / 正在取回预览时，这两个按钮先禁用
    setPreviewButtonsEnabled(!m_previewBusy);

    auto *hint = new QLabel(
        reden ? tr("下载会直接存进当前实例的 schematics 文件夹，Litematica 就能加载；"
                   "还没选实例时会先让你挑保存位置")
              : tr("下载会经过 BuildSchematics 的下载中转页，启动器自动替你走完；"
                   "文件同样存进当前实例的 schematics 文件夹"),
        downloadSection);
    hint->setObjectName(QStringLiteral("forumPluginHint"));
    hint->setWordWrap(true);
    downloadLayout->addWidget(hint);

    m_railStatus = new QLabel(downloadSection);
    m_railStatus->setObjectName(QStringLiteral("forumPluginStatus"));
    m_railStatus->setWordWrap(true);
    m_railStatus->hide();
    downloadLayout->addWidget(m_railStatus);

    // ── 「作品信息」/「构建信息」小节 ──
    if (reden)
    {
        QFrame *infoSection = m_shell->addRailSection(tr("作品信息"));
        const QString typeText = m_reden.type.trimmed().isEmpty()
                                     ? QString()
                                     : (m_reden.isGenerator() ? tr("参数生成（LitematicaGen）")
                                                              : tr("文件分享（LitematicaShare）"));
        m_shell->addRailKeyValue(infoSection, tr("作者"),
                                 m_reden.authorName.isEmpty() ? tr("未知") : m_reden.authorName);
        m_shell->addRailKeyValue(infoSection, tr("类型"), typeText);
        m_shell->addRailKeyValue(infoSection, tr("更新"), dateOfMillis(m_reden.updatedAt));
        m_shell->addRailKeyValue(infoSection, tr("下载"),
                                 m_reden.downloads > 0 ? tr("%1 次").arg(m_reden.downloads)
                                                       : QString());
        m_shell->addRailKeyValue(infoSection, tr("点赞"),
                                 m_reden.upVotes > 0 ? tr("%1 次").arg(m_reden.upVotes)
                                                     : QString());
        m_shell->addRailKeyValue(infoSection, tr("适配版本"), versionLine(m_reden.versions, 6));
        m_shell->addRailKeyValue(infoSection, tr("标签"), versionLine(m_reden.tags, 8));
        if (!m_reden.sourceLink.trimmed().isEmpty())
            m_shell->addRailKeyValue(infoSection, tr("原作者"), m_reden.sourceLink.trimmed());
    }
    else
    {
        QFrame *infoSection = m_shell->addRailSection(tr("构建信息"));
        m_shell->addRailKeyValue(infoSection, tr("分类"), m_build.category);
        m_shell->addRailKeyValue(infoSection, tr("主题"), m_build.theme);
        m_shell->addRailKeyValue(infoSection, tr("尺寸"), m_build.dimension);
        m_shell->addRailKeyValue(infoSection, tr("方块数"),
                                 m_build.blockCount > 0 ? tr("%1 个").arg(countText(m_build.blockCount))
                                                        : QString());
        m_shell->addRailKeyValue(infoSection, tr("格式"), m_build.format);
        m_shell->addRailKeyValue(infoSection, tr("大小"), m_build.fileSizeText);
        m_shell->addRailKeyValue(infoSection, tr("材料种类"),
                                 m_build.materialTypes > 0 ? tr("%1 种").arg(m_build.materialTypes)
                                                           : QString());
        m_shell->addRailKeyValue(infoSection, tr("适配版本"), versionLine(m_build.versions, 6));
    }

    // 左栏内容比右栏短时，卡片保持自己的高度，不被拉长
    m_shell->railLayout()->addStretch(1);
}

void ExternalSchematicDetailPage::renderMain()
{
    const bool reden = (m_source == Source::Reden);

    QStringList urls;
    if (reden)
        urls = m_reden.images;
    else if (!m_build.previewUrl.trimmed().isEmpty())
        urls << m_build.previewUrl.trimmed();
    urls.removeDuplicates();

    if (!urls.isEmpty())
    {
        m_shell->addSectionTitle(tr("展示图"));
        appendImages(urls);
    }

    QString description = reden ? m_reden.description.trimmed() : m_build.description.trimmed();
    if (description.isEmpty() && reden)
        description = m_reden.summary.trimmed();
    appendDescription(description);

    // ── 材料清单（BuildSchematics 才有）──
    if (!reden && !m_build.materials.isEmpty())
    {
        m_shell->addSectionTitle(tr("材料清单"));
        QFrame *card = m_shell->addBodyCard();
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(20, 16, 20, 18);
        cardLayout->setSpacing(8);

        QStringList summaryBits;
        if (m_build.materialTypes > 0)
            summaryBits << tr("%1 种材料").arg(m_build.materialTypes);
        if (m_build.blockCount > 0)
            summaryBits << tr("共 %1 个方块").arg(countText(m_build.blockCount));
        if (!summaryBits.isEmpty())
        {
            auto *summary = new QLabel(summaryBits.join(QStringLiteral(" · ")), card);
            summary->setObjectName(QStringLiteral("forumPluginHint"));
            summary->setWordWrap(true);
            cardLayout->addWidget(summary);
        }

        auto *scroll = new QScrollArea(card);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setMaximumHeight(420);
        scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

        auto *host = new QWidget(scroll);
        auto *hostLayout = new QVBoxLayout(host);
        hostLayout->setContentsMargins(0, 0, 16, 0);
        hostLayout->setSpacing(4);

        for (const BuildSchematicMaterial &material : m_build.materials)
        {
            auto *row = new QWidget(host);
            auto *rowLayout = new QHBoxLayout(row);
            rowLayout->setContentsMargins(0, 2, 14, 2);
            rowLayout->setSpacing(10);

            auto *name = ForumKit::makeElided(row, material.name);
            name->setToolTip(material.name);
            // 材料名可能很长：允许压到 0 宽再用省略号，不然整行会把右侧数量顶出可视区
            name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            rowLayout->addWidget(name, 1);

            auto *count = new QLabel(QString::number(material.count), row);
            count->setMinimumWidth(64);
            count->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            rowLayout->addWidget(count, 0);

            hostLayout->addWidget(row);
        }
        hostLayout->addStretch(1);

        scroll->setWidget(host);
        cardLayout->addWidget(scroll);
    }

    // 右栏内容比左栏短时同样别把最后一张卡拉长
    m_shell->mainLayout()->addStretch(1);
}

void ExternalSchematicDetailPage::appendImages(const QStringList &urls)
{
    QFrame *card = m_shell->addBodyCard();
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 14, 14, 12);
    cardLayout->setSpacing(10);

    m_imageCache.resize(urls.size());

    // Reden 的图床有防盗链：不带 Referer 一律 403
    const QString referer = (m_source == Source::Reden) ? QStringLiteral("https://redenmc.com/")
                                                        : QString();

    for (int i = 0; i < urls.size(); ++i)
    {
        auto *label = new PreviewImageLabel(card);
        cardLayout->addWidget(label);
        m_imageLabels.append(label);
        label->installEventFilter(this);

        QPointer<PreviewImageLabel> guard(label);
        const QString url = urls.at(i);
        ForumImageStore::instance()->requestImage(
            url,
            [this, guard, i](const QImage &image) {
                if (guard.isNull() || i >= m_imageCache.size())
                    return;
                m_imageCache[i] = image;
                guard->setImage(image);
            },
            referer);
    }

    auto *hint = new QLabel(tr("点击图片可以放大翻看"), card);
    hint->setObjectName(QStringLiteral("forumPluginHint"));
    cardLayout->addWidget(hint);
}

void ExternalSchematicDetailPage::appendDescription(const QString &text)
{
    m_shell->addSectionTitle(tr("详细信息"));

    QFrame *card = m_shell->addBodyCard();
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 18);
    cardLayout->setSpacing(0);

    if (text.trimmed().isEmpty())
    {
        auto *empty = new QLabel(tr("站点这边没有写介绍，想了解更多可以去网站上的原帖看看。"), card);
        empty->setObjectName(QStringLiteral("forumPluginHint"));
        empty->setWordWrap(true);
        cardLayout->addWidget(empty);
        return;
    }

    auto *body = new QLabel(text, card);
    body->setWordWrap(true);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    cardLayout->addWidget(body);
}

void ExternalSchematicDetailPage::setRailStatus(const QString &text, bool error)
{
    if (!m_railStatus)
        return;
    m_railStatus->setText(text);
    m_railStatus->show();
    if (error)
        NotificationManager::showError(this, text);
}

void ExternalSchematicDetailPage::openWebPage()
{
    if (m_source == Source::Reden)
        QDesktopServices::openUrl(QUrl(RedenSchematicApi::webUrlFor(m_reden)));
    else if (m_source == Source::BuildSchematics)
        QDesktopServices::openUrl(QUrl(BuildSchematicsApi::webUrlForSlug(m_build.slug)));
}

QString ExternalSchematicDetailPage::resolveTargetPath(const QString &fileName)
{
    QString targetName = QFileInfo(fileName).fileName().trimmed();
    if (targetName.isEmpty())
        targetName = QStringLiteral("projection.litematic");

    if (m_instancePath.isEmpty())
        return QFileDialog::getSaveFileName(window(), tr("保存投影文件"), targetName);

    const QString dirPath = SchematicDownloadTarget::schematicsDir(m_instancePath);
    if (!QDir(dirPath).exists())
    {
        if (!SchematicDownloadTarget::hasProjectionMod(m_instancePath))
            emit projectionModMissing();
    }
    if (!QDir().mkpath(dirPath))
        return QString();

    return SchematicDownloadTarget::uniquePath(dirPath, targetName);
}

void ExternalSchematicDetailPage::downloadRedenAttachment(const RedenAttachmentInfo &attachment)
{
    if (m_busy)
        return;
    const QString targetPath = resolveTargetPath(attachment.name);
    if (targetPath.isEmpty())
    {
        setRailStatus(tr("已取消保存"));
        return;
    }

    const bool intoInstance = !m_instancePath.isEmpty();
    const QString taskId = DownloadTaskManager::instance()->addTaskWithType(
        intoInstance ? QFileInfo(m_instancePath).fileName() : QString(),
        intoInstance ? m_instancePath : QString(), QString(), QStringList(),
        intoInstance ? TaskType::ContentDownload : TaskType::DirectDownload);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("正在下载「%1」").arg(attachment.name));
    DownloadTaskManager::instance()->updateTaskCurrentFile(taskId, attachment.name);

    m_busy = true;
    const QString displayName = attachment.name;
    const QString downloadId = RedenSchematicApi::instance()->downloadAttachment(
        m_reden, attachment.index, targetPath,
        [taskId, displayName](qint64 received, qint64 total) {
            if (total <= 0)
                return;
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, displayName, received,
                                                                    total);
            DownloadTaskManager::instance()->updateTaskProgressPercent(
                taskId, static_cast<int>(received * 100 / total));
        },
        [this, taskId, targetPath]() {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Completed,
                                                              tr("已保存"));
            setRailStatus(tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId](const QString &message, int httpStatus) {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                                              message);
            setRailStatus(message, true);
            // 文件在网盘 / 要在网站上现生成：直接把用户送到原帖
            if (httpStatus == RedenSchematicApi::kNeedsBrowserStatus)
                openWebPage();
        },
        [this, taskId]() {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Cancelled);
            if (m_railStatus)
                m_railStatus->hide();
        });
    if (downloadId.isEmpty())
    {
        m_busy = false;
        return; // 同步就失败了：fail 回调已经把任务标成失败并给出原因
    }

    DownloadTaskManager::instance()->bindTaskController(
        taskId, this, [downloadId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            RedenSchematicApi::instance()->cancelDownload(downloadId);
            return true;
        });
}

void ExternalSchematicDetailPage::downloadBuildSchematic()
{
    if (m_busy)
        return;

    if (m_build.downloadUrl.trimmed().isEmpty())
    {
        setRailStatus(tr("这一份还没拿到下载地址：详情还在加载，或者站点没给，"
                         "可以点下面的「在浏览器打开官网详情」自己下"));
        return;
    }

    QString targetName = QFileInfo(m_build.downloadFile).fileName().trimmed();
    if (targetName.isEmpty())
        targetName = QStringLiteral("projection.litematic");

    const QString targetPath = resolveTargetPath(targetName);
    if (targetPath.isEmpty())
    {
        setRailStatus(tr("已取消保存"));
        return;
    }

    const bool intoInstance = !m_instancePath.isEmpty();
    const QString taskId = DownloadTaskManager::instance()->addTaskWithType(
        intoInstance ? QFileInfo(m_instancePath).fileName() : QString(),
        intoInstance ? m_instancePath : QString(), QString(), QStringList(),
        intoInstance ? TaskType::ContentDownload : TaskType::DirectDownload);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("正在下载「%1」").arg(targetName));
    DownloadTaskManager::instance()->updateTaskCurrentFile(taskId, targetName);

    m_busy = true;
    const QString displayName = targetName;
    const BuildSchematicDetail detail = m_build;
    const QString downloadId = BuildSchematicsApi::instance()->downloadFile(
        detail, targetPath,
        [taskId, displayName](qint64 received, qint64 total) {
            if (total <= 0)
                return;
            DownloadTaskManager::instance()->updateTaskFileProgress(taskId, displayName, received,
                                                                    total);
            DownloadTaskManager::instance()->updateTaskProgressPercent(
                taskId, static_cast<int>(received * 100 / total));
        },
        [this, taskId, targetPath]() {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Completed,
                                                              tr("已保存"));
            setRailStatus(tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId](const QString &message, int httpStatus) {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId, DownloadTaskStatus::Failed,
                                                              message);
            setRailStatus(message, true);
            // 站点改了下载流程：退回让用户去浏览器点一次
            if (httpStatus == BuildSchematicsApi::kNeedsBrowserStatus)
                openWebPage();
        },
        [this, taskId]() {
            m_busy = false;
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Cancelled);
            if (m_railStatus)
                m_railStatus->hide();
        });
    if (downloadId.isEmpty())
    {
        m_busy = false;
        return;
    }

    DownloadTaskManager::instance()->bindTaskController(
        taskId, this, [downloadId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            BuildSchematicsApi::instance()->cancelDownload(downloadId);
            return true;
        });
}

void ExternalSchematicDetailPage::setPreviewButtonsEnabled(bool enabled)
{
    bool on = enabled;
    // BuildSchematics 要等详情拿到下载地址，才能取回文件做预览 / 材料清单
    if (m_source == Source::BuildSchematics)
        on = on && m_detailLoaded && !m_busy && !m_build.downloadUrl.trimmed().isEmpty();

    if (m_previewButton)
        m_previewButton->setEnabled(on);
    if (m_materialButton)
        m_materialButton->setEnabled(on);
}

void ExternalSchematicDetailPage::ensureCachedForPreview(
    const QString &sourceKey, const QString &fileName, const QString &purpose,
    const ProjectionPreviewCache::StartFn &start,
    const std::function<void(const QString &)> &onReady)
{
    if (m_previewBusy || !start || !onReady)
        return;

    const Source source = m_source;
    const int generation = m_loadGeneration;

    m_previewBusy = true;
    setPreviewButtonsEnabled(false);
    setRailStatus(tr("正在取回投影，用于%1…").arg(purpose));

    QPointer<ExternalSchematicDetailPage> guard(this);
    const auto isCurrent = [guard, source, generation]() {
        return guard && guard->m_source == source && guard->m_loadGeneration == generation;
    };
    const auto restore = [guard, isCurrent]() {
        if (!isCurrent())
            return;
        guard->m_previewBusy = false;
        guard->setPreviewButtonsEnabled(true);
    };

    ProjectionPreviewCache::fetch(
        sourceKey, fileName, start,
        [guard, isCurrent](qint64 received, qint64 total) {
            if (!isCurrent() || total <= 0 || !guard->m_railStatus)
                return;
            guard->m_railStatus->setText(
                tr("正在取回投影 %1%").arg(int(received * 100 / total)));
        },
        [guard, isCurrent, restore, onReady](const QString &cachePath) {
            restore();
            if (!isCurrent())
                return;
            if (guard->m_railStatus)
                guard->m_railStatus->hide();
            onReady(cachePath);
        },
        [guard, isCurrent, restore](const QString &message, int httpStatus) {
            restore();
            if (!isCurrent())
                return;
            guard->setRailStatus(tr("投影取回失败，%1").arg(message), true);
            // 文件在网盘里 / 下载流程改版：和下载失败一样把用户送去网页
            if (httpStatus == RedenSchematicApi::kNeedsBrowserStatus
                || httpStatus == BuildSchematicsApi::kNeedsBrowserStatus)
                guard->openWebPage();
        });
}

void ExternalSchematicDetailPage::previewRedenAttachment(int index)
{
    if (m_source != Source::Reden || index < 0 || index >= m_reden.attachments.size())
        return;

    const RedenSchematicInfo info = m_reden;
    const RedenAttachmentInfo attachment = m_reden.attachments.at(index);
    const QString displayName = projectionDisplayName(attachment.name, info.name);

    ensureCachedForPreview(
        QStringLiteral("reden_%1_%2").arg(info.key).arg(index), attachment.name, tr("预览"),
        [info, attachment](const QString &targetPath, ProjectionPreviewCache::ProgressFn progress,
                           ProjectionPreviewCache::DoneFn done,
                           ProjectionPreviewCache::FailFn fail,
                           ProjectionPreviewCache::CancelFn cancelled) -> QString {
            return RedenSchematicApi::instance()->downloadAttachment(
                info, attachment.index, targetPath, progress, done, fail, cancelled);
        },
        [this, displayName](const QString &cachePath) {
            ProjectionPreviewDialog::preview(this, cachePath, m_instancePath, displayName);
        });
}

void ExternalSchematicDetailPage::showRedenMaterials(int index)
{
    if (m_source != Source::Reden || index < 0 || index >= m_reden.attachments.size())
        return;

    const RedenSchematicInfo info = m_reden;
    const RedenAttachmentInfo attachment = m_reden.attachments.at(index);
    const QString displayName = projectionDisplayName(attachment.name, info.name);

    ensureCachedForPreview(
        QStringLiteral("reden_%1_%2").arg(info.key).arg(index), attachment.name, tr("统计材料"),
        [info, attachment](const QString &targetPath, ProjectionPreviewCache::ProgressFn progress,
                           ProjectionPreviewCache::DoneFn done,
                           ProjectionPreviewCache::FailFn fail,
                           ProjectionPreviewCache::CancelFn cancelled) -> QString {
            return RedenSchematicApi::instance()->downloadAttachment(
                info, attachment.index, targetPath, progress, done, fail, cancelled);
        },
        [this, displayName](const QString &cachePath) {
            ProjectionMaterialDialog::open(this, cachePath, m_instancePath, displayName);
        });
}

void ExternalSchematicDetailPage::previewBuildSchematic()
{
    if (m_source != Source::BuildSchematics || !m_detailLoaded
        || m_build.downloadUrl.trimmed().isEmpty())
        return;

    const BuildSchematicDetail detail = m_build;
    const QString fileName = QFileInfo(detail.downloadFile).fileName().trimmed().isEmpty()
                                 ? QStringLiteral("projection.litematic")
                                 : QFileInfo(detail.downloadFile).fileName().trimmed();
    const QString displayName = projectionDisplayName(fileName, detail.title);

    ensureCachedForPreview(
        QStringLiteral("build_%1").arg(detail.slug), fileName, tr("预览"),
        [detail](const QString &targetPath, ProjectionPreviewCache::ProgressFn progress,
                 ProjectionPreviewCache::DoneFn done, ProjectionPreviewCache::FailFn fail,
                 ProjectionPreviewCache::CancelFn cancelled) -> QString {
            return BuildSchematicsApi::instance()->downloadFile(detail, targetPath, progress, done,
                                                                fail, cancelled);
        },
        [this, displayName](const QString &cachePath) {
            ProjectionPreviewDialog::preview(this, cachePath, m_instancePath, displayName);
        });
}

void ExternalSchematicDetailPage::showBuildMaterials()
{
    if (m_source != Source::BuildSchematics || !m_detailLoaded
        || m_build.downloadUrl.trimmed().isEmpty())
        return;

    const BuildSchematicDetail detail = m_build;
    const QString fileName = QFileInfo(detail.downloadFile).fileName().trimmed().isEmpty()
                                 ? QStringLiteral("projection.litematic")
                                 : QFileInfo(detail.downloadFile).fileName().trimmed();
    const QString displayName = projectionDisplayName(fileName, detail.title);

    ensureCachedForPreview(
        QStringLiteral("build_%1").arg(detail.slug), fileName, tr("统计材料"),
        [detail](const QString &targetPath, ProjectionPreviewCache::ProgressFn progress,
                 ProjectionPreviewCache::DoneFn done, ProjectionPreviewCache::FailFn fail,
                 ProjectionPreviewCache::CancelFn cancelled) -> QString {
            return BuildSchematicsApi::instance()->downloadFile(detail, targetPath, progress, done,
                                                                fail, cancelled);
        },
        [this, displayName](const QString &cachePath) {
            ProjectionMaterialDialog::open(this, cachePath, m_instancePath, displayName);
        });
}

bool ExternalSchematicDetailPage::eventFilter(QObject *watched, QEvent *event)
{
    // 点预览图放大：把已加载的图都送进大图查看器，翻页浏览
    if (event->type() == QEvent::MouseButtonRelease && m_imageLabels.contains(watched))
    {
        const int index = static_cast<int>(m_imageLabels.indexOf(watched));
        QVector<QPixmap> pixmaps;
        int initial = 0;
        for (int i = 0; i < m_imageCache.size(); ++i)
        {
            if (m_imageCache.at(i).isNull())
                continue;
            if (i == index)
                initial = pixmaps.size();
            pixmaps.append(QPixmap::fromImage(m_imageCache.at(i)));
        }
        if (!pixmaps.isEmpty())
        {
            ScreenshotViewer viewer(pixmaps, initial, window());
            viewer.exec();
        }
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
