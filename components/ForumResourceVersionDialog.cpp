/**
 * @file   ForumResourceVersionDialog.cpp
 * @brief  「上传新版本」弹窗实现
 * @author BlockBox Team
 * @date   2026-12-20
 */

#include "ForumResourceVersionDialog.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include "components/ForumKit.h"
#include "components/NotificationManager.h"
#include "utils/StyleKit.h"

namespace
{
/** 资源文件单个上限，和服务端 maxResourceBytes 一致 */
constexpr qint64 kMaxResourceBytes = 300 * 1024 * 1024;
}

ForumResourceVersionDialog::ForumResourceVersionDialog(const QString &kind, int resourceId,
                                                       const QString &resourceName,
                                                       bool rustEdition, QWidget *parent)
    : QDialog(parent)
    , m_kind(kind)
    , m_resourceId(resourceId)
    , m_resourceName(resourceName)
    , m_rustEdition(rustEdition)
{
    buildUi();
}

QString ForumResourceVersionDialog::kindLabel(const QString &kind)
{
    if (kind == QLatin1String("mod"))
        return tr("模组");
    if (kind == QLatin1String("resourcepack"))
        return tr("资源包");
    if (kind == QLatin1String("shader"))
        return tr("光影包");
    if (kind == QLatin1String("datapack"))
        return tr("数据包");
    return tr("资源");
}

QStringList ForumResourceVersionDialog::splitList(const QString &text, int maxItems)
{
    QStringList list;
    const QStringList parts = text.split(QRegularExpression(QStringLiteral("[,，、]")),
                                         Qt::SkipEmptyParts);
    for (const QString &part : parts)
    {
        const QString value = part.trimmed();
        if (!value.isEmpty() && !list.contains(value))
            list.append(value);
        if (list.size() >= maxItems)
            break;
    }
    return list;
}

void ForumResourceVersionDialog::buildUi()
{
    setWindowTitle(tr("上传新版本"));
    setMinimumWidth(520);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(10);

    const QString kind = kindLabel(m_kind);

    auto *title = new QLabel(m_resourceName.trimmed().isEmpty()
                                 ? tr("上传%1新版本").arg(kind)
                                 : tr("为《%1》上传新版本").arg(m_resourceName.trimmed()),
                             this);
    title->setObjectName(QStringLiteral("forumSectionTitle"));
    title->setWordWrap(true);
    layout->addWidget(title);

    auto *hint = new QLabel(
        tr("上传后会成为最新版本，旧版本仍保留在版本列表里；以后有更新随时可以在这里再传。"), this);
    hint->setObjectName(QStringLiteral("forumMuted"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    // ── 文件 ──
    auto *fileRow = new QHBoxLayout();
    fileRow->setSpacing(8);
    m_fileLabel = new QLabel(tr("还没有选择%1文件").arg(kind), this);
    m_fileLabel->setObjectName(QStringLiteral("forumStatus"));
    m_fileLabel->setWordWrap(true);
    fileRow->addWidget(m_fileLabel, 1);
    m_pickButton = new QPushButton(tr("选择文件…"), this);
    m_pickButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_pickButton->setCursor(Qt::PointingHandCursor);
    m_pickButton->setFixedHeight(30);
    connect(m_pickButton, &QPushButton::clicked, this, &ForumResourceVersionDialog::pickFile);
    fileRow->addWidget(m_pickButton);
    layout->addLayout(fileRow);

    // ── 版本号 + 发布通道 ──
    auto *versionRow = new QHBoxLayout();
    versionRow->setSpacing(8);
    m_versionEdit = new QLineEdit(this);
    m_versionEdit->setObjectName(QStringLiteral("forumField"));
    m_versionEdit->setPlaceholderText(tr("版本号，如 1.2.0（必填）"));
    m_versionEdit->setMaxLength(40);
    versionRow->addWidget(m_versionEdit, 1);
    m_releaseTypeCombo = new QComboBox(this);
    m_releaseTypeCombo->setObjectName(QStringLiteral("forumField"));
    m_releaseTypeCombo->addItem(tr("正式版"), QStringLiteral("release"));
    m_releaseTypeCombo->addItem(tr("测试版"), QStringLiteral("beta"));
    m_releaseTypeCombo->addItem(tr("快照 / Alpha"), QStringLiteral("alpha"));
    m_releaseTypeCombo->setFixedHeight(36);
    versionRow->addWidget(m_releaseTypeCombo);
    layout->addLayout(versionRow);

    // ── 支持的游戏版本 ──
    m_gameVersionsEdit = new QLineEdit(this);
    m_gameVersionsEdit->setObjectName(QStringLiteral("forumField"));
    m_gameVersionsEdit->setPlaceholderText(
        m_rustEdition
            ? tr("支持的游戏版本，用逗号分隔，如：26.3（Horizon 版本，可空 = 不限）")
            : tr("支持的游戏版本，用逗号分隔，如：1.20.1, 1.21（可空 = 不限）"));
    layout->addWidget(m_gameVersionsEdit);

    // ── 加载器（只有 Java 版模组才有） ──
    if (m_kind == QLatin1String("mod") && !m_rustEdition)
    {
        m_loaderRow = new QWidget(this);
        m_loaderRow->setAttribute(Qt::WA_StyledBackground, false);
        auto *loaderRow = new QHBoxLayout(m_loaderRow);
        loaderRow->setContentsMargins(0, 0, 0, 0);
        m_loadersEdit = new QLineEdit(m_loaderRow);
        m_loadersEdit->setObjectName(QStringLiteral("forumField"));
        m_loadersEdit->setPlaceholderText(
            tr("支持的加载器，用逗号分隔，如：fabric, forge（可空 = 不限）"));
        loaderRow->addWidget(m_loadersEdit, 1);
        layout->addWidget(m_loaderRow);
    }

    // ── 更新日志 ──
    m_changelogEdit = new QPlainTextEdit(this);
    m_changelogEdit->setObjectName(QStringLiteral("forumField"));
    m_changelogEdit->setPlaceholderText(tr("这个版本的更新日志（可空，支持 Markdown）"));
    m_changelogEdit->setFixedHeight(90);
    layout->addWidget(m_changelogEdit);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("forumStatus"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->hide();
    layout->addWidget(m_statusLabel);

    // ── 按钮 ──
    auto *buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    buttons->addStretch(1);
    m_cancelButton = new QPushButton(tr("取消"), this);
    m_cancelButton->setObjectName(QStringLiteral("forumGhostButton"));
    m_cancelButton->setCursor(Qt::PointingHandCursor);
    m_cancelButton->setFixedHeight(30);
    connect(m_cancelButton, &QPushButton::clicked, this, [this]() { reject(); });
    buttons->addWidget(m_cancelButton);
    m_submitButton = new QPushButton(tr("上传新版本"), this);
    m_submitButton->setObjectName(QStringLiteral("forumPrimaryButton"));
    m_submitButton->setCursor(Qt::PointingHandCursor);
    m_submitButton->setFixedHeight(30);
    connect(m_submitButton, &QPushButton::clicked, this, &ForumResourceVersionDialog::submit);
    buttons->addWidget(m_submitButton);
    layout->addLayout(buttons);
}

void ForumResourceVersionDialog::pickFile()
{
    if (m_busy)
        return;

    const QString kind = kindLabel(m_kind);
    QString filter;
    if (m_kind == QLatin1String("mod"))
        filter = tr("模组文件 (*.jar)");
    else if (m_kind == QLatin1String("datapack"))
        filter = tr("数据包 (*.zip *.jar)");
    else
        filter = tr("压缩包 (*.zip)");

    const QString path = QFileDialog::getOpenFileName(
        this, tr("选择%1文件").arg(kind), QString(), filter);
    if (path.isEmpty())
        return;

    QStringList allowedExts;
    if (m_kind == QLatin1String("mod"))
        allowedExts = { QStringLiteral("jar") };
    else if (m_kind == QLatin1String("datapack"))
        allowedExts = { QStringLiteral("zip"), QStringLiteral("jar") };
    else
        allowedExts = { QStringLiteral("zip") };

    const QFileInfo info(path);
    if (info.size() > kMaxResourceBytes)
    {
        NotificationManager::showInfo(
            this, tr("%1文件超过 300 MB，服务器不收这么大，先删减一下").arg(kind));
        return;
    }
    if (!allowedExts.contains(info.suffix().toLower()))
    {
        NotificationManager::showInfo(
            this, tr("%1只接受这些格式：%2").arg(kind, allowedExts.join(QStringLiteral(" / "))));
        return;
    }

    m_filePath = path;
    m_fileLabel->setText(tr("%1（%2）").arg(info.fileName(), ForumKit::humanFileSize(info.size())));
}

void ForumResourceVersionDialog::submit()
{
    if (m_busy)
        return;

    if (m_filePath.isEmpty())
    {
        NotificationManager::showInfo(this, tr("请先选择%1文件").arg(kindLabel(m_kind)));
        return;
    }
    const QString versionText = m_versionEdit ? m_versionEdit->text().trimmed() : QString();
    if (versionText.isEmpty())
    {
        NotificationManager::showInfo(this, tr("请填写版本号（如 1.2.0）"));
        if (m_versionEdit)
            m_versionEdit->setFocus();
        return;
    }
    if (versionText.size() > 40)
    {
        NotificationManager::showInfo(this, tr("版本号太长了，最多 40 个字"));
        return;
    }

    ForumResourceVersionInfo version;
    version.version = versionText;
    version.gameVersions =
        m_gameVersionsEdit ? splitList(m_gameVersionsEdit->text(), 64) : QStringList();
    version.loaders = (m_loaderRow && m_loadersEdit) ? splitList(m_loadersEdit->text(), 8)
                                                     : QStringList();
    version.releaseType = m_releaseTypeCombo
                              ? m_releaseTypeCombo->currentData().toString()
                              : QStringLiteral("release");
    version.changelog = m_changelogEdit ? m_changelogEdit->toPlainText().trimmed() : QString();

    setBusy(true);
    setStatus(tr("正在上传资源文件…"));

    QPointer<ForumResourceVersionDialog> self(this);
    ForumContentService::instance()->uploadResourceFile(
        m_kind, m_filePath,
        [self](int percent) {
            if (self)
                self->setStatus(tr("正在上传资源文件 %1%").arg(percent));
        },
        [self, version](const ForumResourceUpload &upload) mutable {
            if (!self)
                return;
            if (!upload.isValid())
            {
                self->setBusy(false);
                self->setStatus(tr("资源文件上传失败，请重试"), true);
                return;
            }
            const int resourceId = self->m_resourceId;
            self->setStatus(tr("文件已传上去，正在登记新版本…"));
            ForumContentService::instance()->addResourceVersion(
                resourceId, upload.uploadId, version,
                [self](const ForumResourceVersionInfo &uploaded) {
                    if (!self)
                        return;
                    self->m_uploadedVersion = uploaded;
                    self->m_busy = false;
                    self->accept();
                },
                [self](const QString &message, int) {
                    if (!self)
                        return;
                    self->setBusy(false);
                    self->setStatus(message, true);
                });
        },
        [self](const QString &message, int) {
            if (!self)
                return;
            self->setBusy(false);
            self->setStatus(message, true);
        });
}

void ForumResourceVersionDialog::setBusy(bool busy)
{
    m_busy = busy;
    if (m_pickButton)
        m_pickButton->setEnabled(!busy);
    if (m_cancelButton)
        m_cancelButton->setEnabled(!busy);
    if (m_submitButton)
        m_submitButton->setEnabled(!busy);
}

void ForumResourceVersionDialog::setStatus(const QString &text, bool error)
{
    if (!m_statusLabel)
        return;
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(error ? StyleKit::resolve(QStringLiteral("color: @WARNING_TEXT@;"))
                                       : QString());
    m_statusLabel->setVisible(!text.isEmpty());
}

void ForumResourceVersionDialog::reject()
{
    if (m_busy)
        return;
    QDialog::reject();
}
