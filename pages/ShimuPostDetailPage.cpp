/**
 * @file   ShimuPostDetailPage.cpp
 * @brief  拾木空间投影帖详情页实现
 * @author BlockBox Team
 * @date   2026-11-29
 */

#include "ShimuPostDetailPage.h"

#include <QComboBox>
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
#include "utils/Shimu/ShimuAuth.h"
#include "utils/ThemeManager.h"

namespace {

/** 拾木帖子的价格文案：免费不显示，付费分「已购买 / 未购买」 */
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
                                                 : QObject::tr("作者 %1").arg(post.authorName.trimmed()));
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
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_shell = new SchematicDetailShell(this);
    layout->addWidget(m_shell, 1);

    // 详情拉取失败时状态行里给一个「重试」链接
    connect(m_shell->statusLabel(), &QLabel::linkActivated, this,
            [this](const QString &) { loadDetail(); });
}

void ShimuPostDetailPage::clearContent()
{
    m_post = ShimuPostInfo();
    m_postLoaded = false;
    m_loading = false;
    m_previewBusy = false;
    m_previewButton = nullptr;
    m_materialButton = nullptr;
    m_railStatus = nullptr;
    m_imageCache.clear();
    m_imageLabels.clear();
    m_shell->clearSections();
    m_shell->clearStatus();
}

void ShimuPostDetailPage::openPost(const ShimuPostInfo &post)
{
    m_post = post;
    m_postLoaded = false;
    // 上一帖的预览取回还在路上：换帖后回调直接作废
    m_previewBusy = false;
    m_previewButton = nullptr;
    m_materialButton = nullptr;
    m_railStatus = nullptr;
    m_imageCache.clear();
    m_imageLabels.clear();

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
    // 重新拉详情意味着上一轮预览取回不算数了，按钮恢复可用
    m_previewBusy = false;
    setPreviewButtonsEnabled(true);
    m_loading = true;
    m_shell->setStatus(tr("正在加载帖子详情…"));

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
            m_shell->clearStatus();
        },
        [this, generation](const QString &message, int) {
            if (generation != m_loadGeneration)
                return;
            m_loading = false;
            m_shell->setStatus(
                tr("详情加载失败：%1<br>点<a href=\"retry\">这里</a>重试").arg(message), true);
        });
}

void ShimuPostDetailPage::renderPost()
{
    m_imageLabels.clear();
    m_imageCache.clear();
    m_railStatus = nullptr;
    m_shell->clearSections();

    if (!m_post.isValid())
        return;

    renderHero();
    renderRail();
    renderMain();
    m_shell->setHeroVisible(true);
}

void ShimuPostDetailPage::renderHero()
{
    QWidget *hero = m_shell->heroCard();
    const QString title = m_post.title.trimmed().isEmpty() ? tr("未命名投影")
                                                           : m_post.title.trimmed();

    // ── 徽章行：来源 + 置顶 / 精华 ──
    auto *flags = m_shell->addHeroFlagsRow();
    flags->addWidget(ForumKit::makeBadge(hero, tr("拾木空间")));
    if (m_post.isTop)
        flags->addWidget(ForumKit::makeBadge(hero, tr("置顶")));
    if (m_post.isFeatured)
        flags->addWidget(ForumKit::makeBadge(hero, tr("精华")));
    if (!priceText(m_post).isEmpty())
    {
        // 已购买是普通徽章；没买的把价格标红，提醒先去原帖购买
        flags->addWidget(
            ForumKit::makeBadge(hero, priceText(m_post), !m_post.purchased));
    }
    flags->addStretch(1);

    // ── 标题 ──
    auto *titleLabel = new QLabel(title, hero);
    titleLabel->setObjectName(QStringLiteral("forumPluginHeroTitle"));
    titleLabel->setWordWrap(true);
    titleLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_shell->heroBody()->addWidget(titleLabel);

    // ── 副标题：挂了几个投影文件 / 总大小 ──
    if (!m_post.files.isEmpty())
    {
        QStringList subBits;
        subBits << tr("%1 个投影文件").arg(m_post.files.size());
        if (m_post.totalSize() > 0)
            subBits << ForumKit::humanFileSize(m_post.totalSize());
        auto *sub = new QLabel(subBits.join(QStringLiteral("  ·  ")), hero);
        sub->setObjectName(QStringLiteral("forumPluginHeroSub"));
        sub->setWordWrap(true);
        m_shell->heroBody()->addWidget(sub);
    }

    // ── 元信息：分类 · 作者 · 时间 ──
    auto *meta = new QLabel(heroMetaBits(m_post).join(QStringLiteral(" · ")), hero);
    meta->setObjectName(QStringLiteral("forumPluginHeroMeta"));
    meta->setWordWrap(true);
    m_shell->heroBody()->addWidget(meta);

    // ── 统计行：浏览 / 点赞 / 评论 / 收藏 ──
    auto *stats = new QLabel(heroStatsText(m_post), hero);
    stats->setObjectName(QStringLiteral("forumPluginHint"));
    stats->setWordWrap(true);
    m_shell->heroBody()->addWidget(stats);
}

void ShimuPostDetailPage::renderRail()
{
    m_previewButton = nullptr;
    m_materialButton = nullptr;

    // ── 「下载」小节：和方块盒子投影帖详情页同一个位置、同一个主按钮 ──
    QFrame *downloadSection = m_shell->addRailSection(tr("下载"));
    auto *downloadLayout = qobject_cast<QVBoxLayout *>(downloadSection->layout());
    if (!downloadLayout)
        return;

    if (m_post.files.isEmpty())
    {
        auto *hint = new QLabel(m_loading ? tr("正在取回文件清单…")
                                          : tr("这条帖子里没有可下载的投影文件"),
                                downloadSection);
        hint->setObjectName(QStringLiteral("forumPluginHint"));
        hint->setWordWrap(true);
        downloadLayout->addWidget(hint);
    }
    else
    {
        // 一帖挂了好几份（主世界 / 下界…）：先挑版本再下载
        QComboBox *versionCombo = nullptr;
        if (m_post.files.size() > 1)
        {
            versionCombo = new QComboBox(downloadSection);
            versionCombo->setObjectName(QStringLiteral("forumField"));
            versionCombo->setToolTip(tr("挑要下载的版本：主世界 / 下界等各是一份投影"));
            for (int i = 0; i < m_post.files.size(); ++i)
            {
                const ShimuFileInfo &file = m_post.files.at(i);
                versionCombo->addItem(
                    tr("%1 · %2").arg(file.name, ForumKit::humanFileSize(file.size)), i);
            }
            downloadLayout->addWidget(versionCombo);
        }

        const bool paidLocked = m_post.isPaid && !m_post.purchased;
        auto *downloadButton = new QPushButton(
            paidLocked ? tr("购买后下载")
                       : (versionCombo ? tr("下载选中的版本") : tr("下载投影")),
            downloadSection);
        downloadButton->setObjectName(QStringLiteral("forumPluginInstallBtn"));
        downloadButton->setCursor(Qt::PointingHandCursor);
        downloadButton->setMinimumHeight(42);
        downloadButton->setIcon(IconHelper::loadColoredIcon(
            QStringLiteral(":/Images/Icons/download.svg"), QColor(QStringLiteral("#ffffff")), 18));
        downloadButton->setIconSize(QSize(18, 18));
        connect(downloadButton, &QPushButton::clicked, this, [this, versionCombo]() {
            const int index = versionCombo ? versionCombo->currentData().toInt() : 0;
            if (index < 0 || index >= m_post.files.size())
                return;
            downloadFile(m_post.files.at(index));
        });
        downloadLayout->addWidget(downloadButton);

        // 不想先下载也能看看长什么样：点一下就三维预览（文件会先悄悄取回本机缓存）
        auto *previewButton = makeRailActionButton(
            downloadSection, tr("投影预览"), QStringLiteral(":/Images/Icons/nav_projection.svg"),
            QStringLiteral("forumSchematicPreviewBtn"));
        previewButton->setToolTip(tr("不用先保存文件：直接在这里用三维视图看这份投影"));
        connect(previewButton, &QPushButton::clicked, this, [this, versionCombo]() {
            previewFile(versionCombo ? versionCombo->currentData().toInt() : 0);
        });
        downloadLayout->addWidget(previewButton);
        m_previewButton = previewButton;

        // 备料前先看一眼要准备什么：同样不用先下载，点一下把整份投影的材料数出来
        auto *materialButton = makeRailActionButton(
            downloadSection, tr("材料列表"), QStringLiteral(":/Images/Icons/list.svg"),
            QStringLiteral("forumSchematicMaterialBtn"));
        materialButton->setToolTip(tr("不用先保存文件：看看这份投影要用哪些方块、各要多少个"));
        connect(materialButton, &QPushButton::clicked, this, [this, versionCombo]() {
            showFileMaterials(versionCombo ? versionCombo->currentData().toInt() : 0);
        });
        downloadLayout->addWidget(materialButton);
        m_materialButton = materialButton;

        setPreviewButtonsEnabled(!m_previewBusy);
    }

    auto *openButton = new QPushButton(tr("在浏览器打开原帖"), downloadSection);
    openButton->setObjectName(QStringLiteral("forumSchematicPreviewBtn"));
    openButton->setCursor(Qt::PointingHandCursor);
    openButton->setMinimumHeight(36);
    openButton->setIcon(IconHelper::loadColoredIcon(
        QStringLiteral(":/Images/Icons/external_link.svg"),
        QColor(ThemeManager::instance()->currentThemeColor()), 16));
    openButton->setIconSize(QSize(16, 16));
    connect(openButton, &QPushButton::clicked, this, &ShimuPostDetailPage::openWebPost);
    downloadLayout->addWidget(openButton);

    auto *hint = new QLabel(tr("下载会直接存进当前实例的 schematics 文件夹，Litematica 就能加载；"
                              "还没选实例时会先让你挑保存位置"),
                            downloadSection);
    hint->setObjectName(QStringLiteral("forumPluginHint"));
    hint->setWordWrap(true);
    downloadLayout->addWidget(hint);

    m_railStatus = new QLabel(downloadSection);
    m_railStatus->setObjectName(QStringLiteral("forumPluginStatus"));
    m_railStatus->setWordWrap(true);
    m_railStatus->hide();
    downloadLayout->addWidget(m_railStatus);

    // ── 「帖子信息」小节 ──
    QFrame *infoSection = m_shell->addRailSection(tr("帖子信息"));
    m_shell->addRailKeyValue(infoSection, tr("作者"),
                             m_post.authorName.isEmpty() ? tr("未知") : m_post.authorName);
    m_shell->addRailKeyValue(infoSection, tr("分类"), m_post.categoryName);
    m_shell->addRailKeyValue(infoSection, tr("发布"), m_post.createTime.left(10));
    m_shell->addRailKeyValue(infoSection, tr("浏览"), tr("%1 次").arg(qMax(0, m_post.viewCount)));
    m_shell->addRailKeyValue(infoSection, tr("点赞"), tr("%1 次").arg(qMax(0, m_post.likeCount)));
    m_shell->addRailKeyValue(infoSection, tr("评论"), tr("%1 条").arg(qMax(0, m_post.commentCount)));
    m_shell->addRailKeyValue(infoSection, tr("收藏"), tr("%1 次").arg(qMax(0, m_post.collectCount)));
    m_shell->addRailKeyValue(infoSection, tr("价格"), priceText(m_post));

    // 左栏内容比右栏短时，卡片保持自己的高度，不被拉长
    m_shell->railLayout()->addStretch(1);
}

void ShimuPostDetailPage::renderMain()
{
    if (!m_post.imageUrls.isEmpty())
    {
        m_shell->addSectionTitle(tr("展示图"));
        appendImages(m_post.imageUrls);
    }

    m_shell->addSectionTitle(tr("详细信息"));
    QFrame *card = m_shell->addBodyCard();
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 16, 20, 18);
    cardLayout->setSpacing(0);

    const QString summary = m_post.summary.trimmed();
    if (summary.isEmpty())
    {
        auto *empty = new QLabel(tr("这条帖子没有写文字介绍，去原帖看看作者怎么说。"), card);
        empty->setObjectName(QStringLiteral("forumPluginHint"));
        empty->setWordWrap(true);
        cardLayout->addWidget(empty);
    }
    else
    {
        auto *body = new QLabel(summary, card);
        body->setWordWrap(true);
        body->setTextInteractionFlags(Qt::TextSelectableByMouse);
        cardLayout->addWidget(body);
    }

    // 右栏内容比左栏短时同样别把最后一张卡拉长
    m_shell->mainLayout()->addStretch(1);
}

void ShimuPostDetailPage::appendImages(const QStringList &urls)
{
    QFrame *card = m_shell->addBodyCard();
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 14, 14, 12);
    cardLayout->setSpacing(10);

    m_imageCache.fill(QImage(), urls.size());

    // 图片异步加载：同一张图所有等待者一起回调（ForumImageStore 自带去重与缓存）
    for (int i = 0; i < urls.size(); ++i)
    {
        auto *label = new PreviewImageLabel(card);
        cardLayout->addWidget(label);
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

    auto *hint = new QLabel(tr("点击图片可以放大翻看"), card);
    hint->setObjectName(QStringLiteral("forumPluginHint"));
    cardLayout->addWidget(hint);
}

void ShimuPostDetailPage::setRailStatus(const QString &text, bool error)
{
    if (!m_railStatus)
        return;
    m_railStatus->setText(text);
    m_railStatus->show();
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
        setRailStatus(message);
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
            setRailStatus(tr("实例的 schematics 文件夹建不出来，检查一下实例目录"), true);
            return;
        }
        targetPath = SchematicDownloadTarget::uniquePath(dirPath, targetName);
    }
    else
    {
        targetPath = QFileDialog::getSaveFileName(window(), tr("保存投影文件"), targetName);
        if (targetPath.isEmpty())
        {
            setRailStatus(tr("已取消保存"));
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
            setRailStatus(tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            NotificationManager::showSuccess(
                this, tr("「%1」已保存").arg(QFileInfo(targetPath).fileName()));
            emit projectionSaved();
        },
        [this, taskId](const QString &message, int httpStatus) {
            DownloadTaskManager::instance()->updateTaskStatus(
                taskId, DownloadTaskStatus::Failed, message);
            setRailStatus(message, true);
            if (httpStatus == 401)
                emit loginRequested();
        },
        [this, taskId]() {
            DownloadTaskManager::instance()->updateTaskStatus(taskId,
                                                              DownloadTaskStatus::Cancelled);
            if (m_railStatus)
                m_railStatus->hide();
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

QString ShimuPostDetailPage::fileCacheKey(int index) const
{
    return QStringLiteral("shimu_%1_%2").arg(m_post.postId).arg(index);
}

QString ShimuPostDetailPage::fileDisplayName(int index) const
{
    if (index >= 0 && index < m_post.files.size())
    {
        const QString name = QFileInfo(m_post.files.at(index).name).completeBaseName().trimmed();
        if (!name.isEmpty())
            return name;
    }
    const QString title = m_post.title.trimmed();
    return title.isEmpty() ? tr("未命名投影") : title;
}

void ShimuPostDetailPage::setPreviewButtonsEnabled(bool enabled)
{
    if (m_previewButton)
        m_previewButton->setEnabled(enabled);
    if (m_materialButton)
        m_materialButton->setEnabled(enabled);
}

void ShimuPostDetailPage::previewFile(int index)
{
    if (index < 0 || index >= m_post.files.size())
        return;

    const QString displayName = fileDisplayName(index);
    ensureFileCached(index, tr("预览"), [this, displayName](const QString &cachePath) {
        ProjectionPreviewDialog::preview(this, cachePath, m_instancePath, displayName);
    });
}

void ShimuPostDetailPage::showFileMaterials(int index)
{
    if (index < 0 || index >= m_post.files.size())
        return;

    const QString displayName = fileDisplayName(index);
    ensureFileCached(index, tr("统计材料"), [this, displayName](const QString &cachePath) {
        ProjectionMaterialDialog::open(this, cachePath, m_instancePath, displayName);
    });
}

void ShimuPostDetailPage::ensureFileCached(int index, const QString &purpose,
                                           const std::function<void(const QString &)> &onReady)
{
    if (m_previewBusy || index < 0 || index >= m_post.files.size() || !onReady)
        return;

    // 付费没买过：和下载一样先引导去原帖购买，不在启动器里偷偷取
    if (m_post.isPaid && !m_post.purchased)
    {
        const QString message = tr("这份投影是付费内容（¥%1），要先去拾木空间买过才能%2。")
                                    .arg(QString::number(m_post.payAmount, 'f', 2), purpose);
        setRailStatus(message);
        NotificationManager::showInfo(this, message);
        QDesktopServices::openUrl(QUrl(ShimuProjectionApi::webUrlFor(m_post)));
        return;
    }

    const ShimuFileInfo file = m_post.files.at(index);
    const int generation = m_loadGeneration;
    const int postId = m_post.postId;

    m_previewBusy = true;
    setPreviewButtonsEnabled(false);
    setRailStatus(tr("正在取回投影，用于%1…").arg(purpose));

    QPointer<ShimuPostDetailPage> guard(this);
    const auto restore = [guard, generation, postId]() {
        if (!guard || generation != guard->m_loadGeneration || postId != guard->m_post.postId)
            return;
        guard->m_previewBusy = false;
        guard->setPreviewButtonsEnabled(true);
    };

    ProjectionPreviewCache::fetch(
        fileCacheKey(index), file.name,
        [this, file](const QString &targetPath, ProjectionPreviewCache::ProgressFn progress,
                     ProjectionPreviewCache::DoneFn done, ProjectionPreviewCache::FailFn fail,
                     ProjectionPreviewCache::CancelFn cancelled) -> QString {
            return ShimuProjectionApi::instance()->downloadFile(m_post, file, targetPath, progress,
                                                                done, fail, cancelled);
        },
        [guard, generation, postId](qint64 received, qint64 total) {
            if (!guard || generation != guard->m_loadGeneration || postId != guard->m_post.postId)
                return;
            if (total > 0 && guard->m_railStatus)
                guard->m_railStatus->setText(
                    tr("正在取回投影 %1%").arg(int(received * 100 / total)));
        },
        [guard, generation, postId, restore, onReady](const QString &cachePath) {
            restore();
            if (!guard || generation != guard->m_loadGeneration || postId != guard->m_post.postId)
                return;
            if (guard->m_railStatus)
                guard->m_railStatus->hide();
            onReady(cachePath);
        },
        [guard, generation, postId, restore](const QString &message, int httpStatus) {
            restore();
            if (!guard || generation != guard->m_loadGeneration || postId != guard->m_post.postId)
                return;
            guard->setRailStatus(tr("投影取回失败，%1").arg(message), true);
            if (httpStatus == 401)
                emit guard->loginRequested();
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
