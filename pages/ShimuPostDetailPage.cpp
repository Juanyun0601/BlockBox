/**
 * @file   ShimuPostDetailPage.cpp
 * @brief  拾木空间投影帖详情页实现
 * @author BlockBox Team
 * @date   2026-11-29
 */

#include "ShimuPostDetailPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

#include "components/ForumKit.h"
#include "components/NotificationManager.h"
#include "components/ScreenshotViewer.h"
#include "utils/DownloadTaskManager.h"
#include "utils/ForumImageStore.h"
#include "utils/IconHelper.h"
#include "utils/Schematic/SchematicDownloadTarget.h"
#include "utils/Shimu/ShimuAuth.h"
#include "utils/ThemeManager.h"

namespace {

/** 拾木帖子的价格文案：免费不显示，付费分「已购买 / 未购买」（与列表页同款） */
QString priceText(const ShimuPostInfo &post)
{
    if (!post.isPaid)
        return QString();
    if (post.purchased)
        return QObject::tr("已购买");
    return QObject::tr("¥%1").arg(QString::number(post.payAmount, 'f', 2));
}

/** 头部元信息行：分类 · 作者 · 发布时间（空段自动跳过） */
QStringList heroMetaBits(const ShimuPostInfo &post)
{
    QStringList bits;
    if (!post.categoryName.trimmed().isEmpty())
        bits << post.categoryName.trimmed();
    bits << (post.authorName.trimmed().isEmpty() ? QObject::tr("作者未知")
                                                 : post.authorName.trimmed());
    if (!post.createTime.trimmed().isEmpty())
        bits << post.createTime.trimmed();
    return bits;
}

/** 头部统计行：浏览 / 点赞 / 评论 / 收藏（购买人数有人买过才显示） */
QString heroStatsText(const ShimuPostInfo &post)
{
    QStringList bits;
    bits << QObject::tr("%1 次浏览").arg(qMax(0, post.viewCount));
    bits << QObject::tr("%1 点赞").arg(qMax(0, post.likeCount));
    bits << QObject::tr("%1 评论").arg(qMax(0, post.commentCount));
    bits << QObject::tr("%1 收藏").arg(qMax(0, post.collectCount));
    if (post.purchaseCount > 0)
        bits << QObject::tr("%1 人购买").arg(post.purchaseCount);
    return bits.join(QStringLiteral(" · "));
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
        // 竖版截图别把页面拉成一条长卷轴：限高 460，剩下的空间居中留白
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

ShimuPostDetailPage::ShimuPostDetailPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void ShimuPostDetailPage::buildUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 10, 20, 10);
    mainLayout->setSpacing(10);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea{background:transparent;}"));

    m_content = new QWidget(m_scroll);
    m_content->setAttribute(Qt::WA_StyledBackground, false);
    m_contentLayout = new QVBoxLayout(m_content);
    m_contentLayout->setContentsMargins(6, 4, 6, 4);
    m_contentLayout->setSpacing(10);

    // ── 状态行 + 重试按钮（加载中 / 失败时显示） ──
    m_statusLabel = ForumKit::makeMuted(m_content);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    m_contentLayout->addWidget(m_statusLabel);

    m_retryButton = new QPushButton(tr("重试"), m_content);
    m_retryButton->setObjectName(QStringLiteral("modSearchBtn"));
    m_retryButton->setFixedHeight(32);
    m_retryButton->setFixedWidth(120);
    m_retryButton->setCursor(Qt::PointingHandCursor);
    connect(m_retryButton, &QPushButton::clicked, this, &ShimuPostDetailPage::loadDetail);
    m_contentLayout->addWidget(m_retryButton, 0, Qt::AlignHCenter);
    m_retryButton->hide();
    m_statusLabel->hide();

    // ── 头部卡（与论坛资源帖头部同款皮肤） ──
    m_heroCard = ForumKit::makeCard(m_content, QStringLiteral("forumPluginHero"));
    m_heroBody = new QVBoxLayout(m_heroCard);
    m_heroBody->setContentsMargins(22, 22, 22, 20);
    m_heroBody->setSpacing(10);
    m_contentLayout->addWidget(m_heroCard);

    // ── 介绍卡 ──
    m_summaryCard = ForumKit::makeCard(m_content);
    m_summaryBody = new QVBoxLayout(m_summaryCard);
    m_summaryBody->setContentsMargins(18, 14, 18, 14);
    m_summaryBody->setSpacing(8);
    m_contentLayout->addWidget(m_summaryCard);

    // ── 预览图卡 ──
    m_imagesCard = ForumKit::makeCard(m_content);
    m_imagesBody = new QVBoxLayout(m_imagesCard);
    m_imagesBody->setContentsMargins(18, 14, 18, 14);
    m_imagesBody->setSpacing(10);
    m_contentLayout->addWidget(m_imagesCard);

    // ── 投影文件卡 ──
    m_filesCard = ForumKit::makeCard(m_content);
    m_filesBody = new QVBoxLayout(m_filesCard);
    m_filesBody->setContentsMargins(18, 14, 18, 14);
    m_filesBody->setSpacing(8);
    m_contentLayout->addWidget(m_filesCard);

    // ── 底部：浏览器原帖入口 ──
    auto *webButton = new QPushButton(tr("在浏览器打开原帖"), m_content);
    webButton->setObjectName(QStringLiteral("modSearchBtn"));
    webButton->setFixedHeight(36);
    webButton->setCursor(Qt::PointingHandCursor);
    webButton->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/external_link.svg"),
        QColor(ThemeManager::instance()->currentThemeColor()), 16));
    webButton->setIconSize(QSize(16, 16));
    connect(webButton, &QPushButton::clicked, this, &ShimuPostDetailPage::openWebPost);
    m_contentLayout->addWidget(webButton);

    m_contentLayout->addStretch(1);

    m_heroCard->hide();
    m_summaryCard->hide();
    m_imagesCard->hide();
    m_filesCard->hide();

    m_scroll->setWidget(m_content);
    mainLayout->addWidget(m_scroll, 1);
}

void ShimuPostDetailPage::clearContent()
{
    m_post = ShimuPostInfo();
    m_postLoaded = false;
    m_loading = false;
    m_imageCache.clear();
    m_imageLabels.clear();
    m_statusLabel->hide();
    m_retryButton->hide();
    m_heroCard->hide();
    m_summaryCard->hide();
    m_imagesCard->hide();
    m_filesCard->hide();
}

void ShimuPostDetailPage::openPost(const ShimuPostInfo &post)
{
    m_post = post;
    m_postLoaded = false;
    m_imageCache.clear();
    m_imageLabels.clear();
    m_retryButton->hide();

    // 列表带来的数据先上屏，详情接口回来后再补齐文件清单与预览图
    renderPost();
    loadDetail();
}

void ShimuPostDetailPage::loadDetail()
{
    if (m_post.postId <= 0)
        return;

    // 换帖时旧请求回来直接丢掉，避免把上一帖的文件清单混进来
    const int generation = ++m_loadGeneration;
    m_loading = true;
    m_statusLabel->setText(tr("正在加载帖子详情…"));
    m_statusLabel->show();

    ShimuProjectionApi::instance()->fetchPost(
        m_post.postId,
        [this, generation](const ShimuPostInfo &post) {
            if (generation != m_loadGeneration)
                return;
            m_loading = false;
            m_post = post;
            m_postLoaded = true;
            m_imageCache.clear();
            m_imageLabels.clear();
            renderPost();
            m_statusLabel->hide();
        },
        [this, generation](const QString &message, int) {
            if (generation != m_loadGeneration)
                return;
            m_loading = false;
            setStatus(tr("详情加载失败：%1").arg(message), true);
            m_retryButton->show();
        });
}

void ShimuPostDetailPage::renderPost()
{
    ForumKit::clearLayout(m_heroBody);
    ForumKit::clearLayout(m_summaryBody);
    ForumKit::clearLayout(m_imagesBody);
    ForumKit::clearLayout(m_filesBody);
    m_imageLabels.clear();

    if (!m_post.isValid())
        return;

    renderHero();
    renderSummary();
    renderImages();
    renderFiles();

    m_heroCard->setVisible(m_heroBody->count() > 0);
    m_summaryCard->setVisible(m_summaryBody->count() > 0);
    m_imagesCard->setVisible(m_imagesBody->count() > 0);
    m_filesCard->setVisible(m_filesBody->count() > 0);
}

void ShimuPostDetailPage::renderHero()
{
    // ── 徽章行：来源 + 精华 / 置顶 ──
    auto *flagsRow = new QHBoxLayout();
    flagsRow->setSpacing(6);
    flagsRow->addWidget(ForumKit::makeBadge(m_heroCard, tr("拾木空间")));
    if (m_post.isTop)
        flagsRow->addWidget(ForumKit::makeBadge(m_heroCard, tr("置顶")));
    if (m_post.isFeatured)
        flagsRow->addWidget(ForumKit::makeBadge(m_heroCard, tr("精华")));
    flagsRow->addStretch(1);
    m_heroBody->addLayout(flagsRow);

    // ── 标题行：标题 + 付费价格徽章 ──
    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(8);
    auto *title = new QLabel(m_post.title.trimmed().isEmpty() ? tr("未命名投影")
                                                              : m_post.title.trimmed(),
                             m_heroCard);
    title->setObjectName(QStringLiteral("forumPluginHeroTitle"));
    title->setWordWrap(true);
    title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    titleRow->addWidget(title, 1);
    if (!priceText(m_post).isEmpty())
    {
        // 已购买是普通徽章；没买的把价格标红，提醒先去原帖购买
        titleRow->addWidget(ForumKit::makeBadge(m_heroCard, priceText(m_post),
                                                !m_post.purchased),
                            0, Qt::AlignTop);
    }
    m_heroBody->addLayout(titleRow);

    // ── 元信息行：分类 · 作者 · 发布时间 ──
    auto *meta = new QLabel(heroMetaBits(m_post).join(QStringLiteral(" · ")), m_heroCard);
    meta->setObjectName(QStringLiteral("forumPluginHeroMeta"));
    meta->setWordWrap(true);
    m_heroBody->addWidget(meta);

    // ── 统计行：浏览 / 点赞 / 评论 / 收藏 ──
    auto *stats = new QLabel(heroStatsText(m_post), m_heroCard);
    stats->setObjectName(QStringLiteral("forumPluginHeroMeta"));
    stats->setWordWrap(true);
    m_heroBody->addWidget(stats);
}

void ShimuPostDetailPage::renderSummary()
{
    const QString summary = m_post.summary.trimmed();
    if (summary.isEmpty())
        return;

    auto *sectionTitle = ForumKit::makeSectionTitle(m_summaryCard, tr("介绍"));
    m_summaryBody->addWidget(sectionTitle);

    auto *body = new QLabel(summary, m_summaryCard);
    body->setWordWrap(true);
    body->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_summaryBody->addWidget(body);
}

void ShimuPostDetailPage::renderImages()
{
    const QStringList urls = m_post.imageUrls;
    if (urls.isEmpty())
        return;

    auto *sectionTitle =
        ForumKit::makeSectionTitle(m_imagesCard, tr("预览图"));
    m_imagesBody->addWidget(sectionTitle);

    m_imageCache.clear();
    m_imageCache.resize(urls.size());   // 默认空图占位，加载完逐张回填

    // 图片异步加载：同一张图所有等待者一起回调（ForumImageStore 自带去重与缓存）
    for (int i = 0; i < urls.size(); ++i)
    {
        auto *label = new PreviewImageLabel(m_imagesCard);
        m_imagesBody->addWidget(label);
        m_imageLabels.append(label);
        label->installEventFilter(this);

        QPointer<PreviewImageLabel> guard(label);
        const QString url = urls.at(i);
        ForumImageStore::instance()->requestImage(url, [this, guard, i](const QImage &image) {
            if (guard.isNull() || i >= m_imageCache.size())
                return;
            m_imageCache[i] = image;
            guard->setImage(image);
        });
    }

    auto *hint = ForumKit::makeMuted(m_imagesCard, tr("点击图片可以放大翻看"));
    m_imagesBody->addWidget(hint);
}

void ShimuPostDetailPage::renderFiles()
{
    if (m_post.files.isEmpty())
        return;

    auto *sectionTitle = ForumKit::makeSectionTitle(m_filesCard, tr("投影文件"));
    m_filesBody->addWidget(sectionTitle);

    const QColor themeColor(ThemeManager::instance()->currentThemeColor());
    for (const ShimuFileInfo &file : m_post.files)
    {
        auto *row = new QWidget(m_filesCard);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 4, 0, 4);
        rowLayout->setSpacing(10);

        auto *icon = new QLabel(row);
        icon->setFixedSize(28, 28);
        icon->setAlignment(Qt::AlignCenter);
        icon->setText(QStringLiteral("📄"));
        rowLayout->addWidget(icon);

        auto *nameColumn = new QVBoxLayout();
        nameColumn->setContentsMargins(0, 0, 0, 0);
        nameColumn->setSpacing(2);
        auto *name = ForumKit::makeElided(row, file.name);
        name->setObjectName(QStringLiteral("modCardName"));
        name->setToolTip(file.name);
        nameColumn->addWidget(name);
        QStringList bits;
        if (file.size > 0)
            bits << ForumKit::humanFileSize(file.size);
        if (!file.tag.trimmed().isEmpty())
            bits << file.tag.trimmed();
        if (!bits.isEmpty())
            nameColumn->addWidget(ForumKit::makeMuted(row, bits.join(QStringLiteral(" · "))));
        rowLayout->addLayout(nameColumn, 1);

        auto *downloadButton = new QPushButton(tr("下载"), row);
        downloadButton->setObjectName(QStringLiteral("modSearchBtn"));
        downloadButton->setFixedHeight(30);
        downloadButton->setFixedWidth(84);
        downloadButton->setCursor(Qt::PointingHandCursor);
        downloadButton->setIcon(IconHelper::loadColoredIcon(
            QStringLiteral(":/Images/Icons/download.svg"), themeColor, 14));
        downloadButton->setIconSize(QSize(14, 14));
        downloadButton->setToolTip(file.name);
        const ShimuFileInfo fileCopy = file;
        connect(downloadButton, &QPushButton::clicked, this,
                [this, fileCopy]() { downloadFile(fileCopy); });
        rowLayout->addWidget(downloadButton, 0, Qt::AlignVCenter);

        m_filesBody->addWidget(row);
    }

    if (m_post.files.size() > 1)
        m_filesBody->addWidget(
            ForumKit::makeMuted(m_filesCard, tr("一帖挂了多份投影，挑需要的下载")));
}

void ShimuPostDetailPage::setStatus(const QString &text, bool error)
{
    m_statusLabel->setText(text);
    m_statusLabel->show();
    if (error)
        NotificationManager::showError(this, text);
}

void ShimuPostDetailPage::openWebPost()
{
    if (!m_post.isValid())
        return;
    QDesktopServices::openUrl(QUrl(ShimuProjectionApi::webUrlFor(m_post)));
}

void ShimuPostDetailPage::downloadFile(const ShimuFileInfo &file)
{
    // 付费没买过：引导去原帖购买，这里不放行（与列表页同款）
    if (m_post.isPaid && !m_post.purchased)
    {
        const QString message = tr("这份投影是付费内容（¥%1），要先去拾木空间买过才能下载。")
                                    .arg(QString::number(m_post.payAmount, 'f', 2));
        setStatus(message);
        NotificationManager::showInfo(this, message);
        QDesktopServices::openUrl(QUrl(ShimuProjectionApi::webUrlFor(m_post)));
        return;
    }

    QString targetName = QFileInfo(file.name).fileName().trimmed();
    if (targetName.isEmpty())
        targetName = QStringLiteral("projection.litematic");

    QString targetPath;
    if (!m_instancePath.isEmpty())
    {
        const QString dirPath = SchematicDownloadTarget::schematicsDir(m_instancePath);
        if (!QDir(dirPath).exists())
        {
            if (!SchematicDownloadTarget::hasProjectionMod(m_instancePath))
                emit projectionModMissing();
        }
        if (!QDir().mkpath(dirPath))
        {
            setStatus(tr("实例的 schematics 文件夹建不出来，检查一下实例目录"), true);
            return;
        }
        targetPath = SchematicDownloadTarget::uniquePath(dirPath, targetName);
    }
    else
    {
        targetPath = QFileDialog::getSaveFileName(window(), tr("保存投影文件"), targetName);
        if (targetPath.isEmpty())
        {
            setStatus(tr("已取消保存"));
            return;
        }
    }

    // 与列表页同一条链路：底部任务栏有进度、速度，还能随时取消
    const bool intoInstance = !m_instancePath.isEmpty();
    const QString taskId = DownloadTaskManager::instance()->addTaskWithType(
        intoInstance ? QFileInfo(m_instancePath).fileName() : QString(),
        intoInstance ? m_instancePath : QString(),
        QString(), QStringList(),
        intoInstance ? TaskType::ContentDownload : TaskType::DirectDownload);
    DownloadTaskManager::instance()->updateTaskStatus(
        taskId, DownloadTaskStatus::Downloading, tr("正在下载「%1」").arg(file.name));
    DownloadTaskManager::instance()->updateTaskCurrentFile(taskId, file.name);

    const QString displayName = file.name;
    const QString downloadId = ShimuProjectionApi::instance()->downloadFile(
        m_post, file, targetPath,
        [taskId, displayName](qint64 received, qint64 total) {
            if (total <= 0)
                return;
            DownloadTaskManager::instance()->updateTaskFileProgress(
                taskId, displayName, received, total);
            DownloadTaskManager::instance()->updateTaskProgressPercent(
                taskId, static_cast<int>(received * 100 / total));
        },
        [this, taskId, targetPath]() {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Completed, tr("已保存"));
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId](const QString &message, int httpStatus) {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Failed, message);
            setStatus(message, true);
            if (httpStatus == 401)
                emit loginRequested();
        },
        [this, taskId]() {
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Cancelled);
            m_statusLabel->hide();
        });
    if (downloadId.isEmpty())
        return; // 同步就失败了：fail 回调已经把任务标成失败并给出原因

    DownloadTaskManager::instance()->bindTaskController(
        taskId, this, [downloadId](TaskControlAction action) {
            if (action != TaskControlAction::Cancel)
                return false;
            ShimuProjectionApi::instance()->cancelDownload(downloadId);
            return true;
        });
}

bool ShimuPostDetailPage::eventFilter(QObject *watched, QEvent *event)
{
    // 点预览图放大：把已加载的图都送进大图查看器，翻页浏览
    if (event->type() == QEvent::MouseButtonRelease
        && m_imageLabels.contains(watched))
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
