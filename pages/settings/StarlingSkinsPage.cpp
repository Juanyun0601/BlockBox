/**
 * @file   StarlingSkinsPage.cpp
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）本地皮肤页实现
 * @author BlockBox Team
 * @date   2026-12-26
 */
#include "StarlingSkinsPage.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>

#include "components/CollapsibleSectionCard.h"
#include "components/NotificationManager.h"
#include "pages/settings/StarlingCloudSkinsDialog.h"
#include "utils/horizon/HorizonAndroidApp.h"

StarlingSkinsPage::StarlingSkinsPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *content = new QWidget(scroll);
    QVBoxLayout *layout = new QVBoxLayout(content);
    layout->setContentsMargins(24, 8, 24, 24);
    layout->setSpacing(14);

    QLabel *title = new QLabel(tr("Rust 版皮肤"), content);
    title->setObjectName("listTitle");
    layout->addWidget(title);

    QLabel *subtitle = new QLabel(
        tr("管理 Starling 的本地皮肤：导入皮肤 PNG 后可以为当前角色选用，也可以选择经典或纤细手臂。"
           "云端皮肤和披风可以在「云端外观」里查看或修改。"),
        content);
    subtitle->setObjectName("sectionSubtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    QFrame *headerCard = new QFrame(content);
    headerCard->setObjectName("settingsHeaderCard");
    headerCard->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *headerLayout = new QVBoxLayout(headerCard);
    headerLayout->setContentsMargins(24, 14, 24, 14);
    headerLayout->setSpacing(10);

    m_accountLabel = new QLabel(headerCard);
    m_accountLabel->setObjectName("editionInfoText");
    m_accountLabel->setWordWrap(true);
    headerLayout->addWidget(m_accountLabel);

    QHBoxLayout *controlRow = new QHBoxLayout();
    controlRow->setContentsMargins(0, 0, 0, 0);
    controlRow->setSpacing(8);

    QLabel *modelLabel = new QLabel(tr("手臂模型:"), headerCard);
    modelLabel->setObjectName("settingTitle");
    controlRow->addWidget(modelLabel);

    m_modelCombo = new QComboBox(headerCard);
    m_modelCombo->addItem(tr("经典（4 像素）"), QStringLiteral("classic"));
    m_modelCombo->addItem(tr("纤细（3 像素）"), QStringLiteral("slim"));
    m_modelCombo->setMinimumWidth(190);
    controlRow->addWidget(m_modelCombo);
    controlRow->addStretch();

    QPushButton *cloudBtn = new QPushButton(tr("云端外观"), headerCard);
    cloudBtn->setObjectName("browseBtn");
    connect(cloudBtn, &QPushButton::clicked, this, [this]() {
        StarlingCloudSkinsDialog dialog(this);
        dialog.exec();
        refresh();
    });
    controlRow->addWidget(cloudBtn);

    QPushButton *importBtn = new QPushButton(tr("导入 PNG 皮肤"), headerCard);
    importBtn->setObjectName("primaryButton");
    connect(importBtn, &QPushButton::clicked, this, &StarlingSkinsPage::importSkin);
    controlRow->addWidget(importBtn);

    QPushButton *refreshBtn = new QPushButton(tr("刷新"), headerCard);
    refreshBtn->setObjectName("browseBtn");
    connect(refreshBtn, &QPushButton::clicked, this, &StarlingSkinsPage::refresh);
    controlRow->addWidget(refreshBtn);

    QPushButton *folderBtn = new QPushButton(tr("打开皮肤目录"), headerCard);
    folderBtn->setObjectName("browseBtn");
    connect(folderBtn, &QPushButton::clicked, this, []() {
        const QString dir = HorizonAndroidApp::gameFolder() + QStringLiteral("/wardrobe");
        QDir().mkpath(dir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    });
    controlRow->addWidget(folderBtn);
    headerLayout->addLayout(controlRow);

    QLabel *note = new QLabel(
        tr("导入的图片必须是 64×64（或旧的 64×32）像素的 PNG，大小不超过 1 MiB。"
           "选好皮肤后点「设为当前」，下次启动游戏时生效。"),
        headerCard);
    note->setObjectName("settingDesc");
    note->setWordWrap(true);
    headerLayout->addWidget(note);
    layout->addWidget(headerCard);

    CollapsibleSectionCard *gallery =
        new CollapsibleSectionCard(tr("本地皮肤"), false, content);
    m_listLayout = gallery->contentLayout();
    layout->addWidget(gallery);
    layout->addStretch();

    scroll->setWidget(content);
    outer->addWidget(scroll);

    refresh();
}

void StarlingSkinsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

void StarlingSkinsPage::refresh()
{
    if (m_modelCombo) {
        QSignalBlocker blocker(m_modelCombo);
        const QString model = HorizonAndroidApp::currentLocalSkinModel();
        const int index = m_modelCombo->findData(model);
        m_modelCombo->setCurrentIndex(index >= 0 ? index : 0);
    }

    QString accountName;
    const QVector<HorizonAndroidApp::AccountInfo> accounts =
        HorizonAndroidApp::starlingAccounts();
    for (const HorizonAndroidApp::AccountInfo &account : accounts) {
        if (account.selected) {
            accountName = account.name;
            break;
        }
    }
    if (m_accountLabel) {
        m_accountLabel->setText(accountName.isEmpty()
                                    ? tr("还没有选中的角色；先在账号页选择一个角色，再为它选用本地皮肤。")
                                    : tr("当前角色：%1").arg(accountName));
    }
    rebuildList();
}

void StarlingSkinsPage::rebuildList()
{
    if (!m_listLayout)
        return;
    while (QLayoutItem *item = m_listLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    const QVector<HorizonAndroidApp::LocalSkinInfo> skins = HorizonAndroidApp::localSkins();
    const QString selectedId = HorizonAndroidApp::currentLocalSkinId();
    const bool hasAccount = !HorizonAndroidApp::currentWardrobeAccountKey().isEmpty();

    if (skins.isEmpty()) {
        QLabel *empty = new QLabel(
            tr("本地衣柜里还没有皮肤，点上面的「导入 PNG 皮肤」添加一张。"), this);
        empty->setObjectName("settingDesc");
        empty->setWordWrap(true);
        m_listLayout->addWidget(empty);
        return;
    }

    for (const HorizonAndroidApp::LocalSkinInfo &skin : skins) {
        QFrame *row = new QFrame(this);
        row->setObjectName("settingRow");
        row->setAttribute(Qt::WA_StyledBackground, true);
        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(16, 10, 16, 10);
        rowLayout->setSpacing(12);

        QLabel *preview = new QLabel(row);
        preview->setFixedSize(56, 56);
        preview->setAlignment(Qt::AlignCenter);
        const QPixmap pixmap(HorizonAndroidApp::localSkinImagePath(skin.id));
        if (!pixmap.isNull()) {
            preview->setPixmap(pixmap.scaled(56, 56, Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation));
        } else {
            preview->setText(tr("无图"));
        }
        rowLayout->addWidget(preview);

        QWidget *info = new QWidget(row);
        QVBoxLayout *infoLayout = new QVBoxLayout(info);
        infoLayout->setContentsMargins(0, 0, 0, 0);
        infoLayout->setSpacing(2);
        QLabel *name = new QLabel(skin.title.isEmpty() ? tr("未命名皮肤") : skin.title, info);
        name->setObjectName("settingTitle");
        infoLayout->addWidget(name);
        QLabel *idLabel = new QLabel(skin.id.left(12) + QStringLiteral("…"), info);
        idLabel->setObjectName("settingDesc");
        infoLayout->addWidget(idLabel);
        rowLayout->addWidget(info, 1);

        if (skin.id == selectedId) {
            QLabel *current = new QLabel(tr("当前使用"), row);
            current->setObjectName("settingTitle");
            current->setStyleSheet(QStringLiteral("color:#16A34A;"));
            rowLayout->addWidget(current);
        } else {
            QPushButton *useBtn = new QPushButton(tr("设为当前"), row);
            useBtn->setObjectName("browseBtn");
            useBtn->setEnabled(hasAccount);
            if (!hasAccount)
                useBtn->setToolTip(tr("先在账号页选择一个角色。"));
            const QString id = skin.id;
            connect(useBtn, &QPushButton::clicked, this, [this, id]() { useSkin(id); });
            rowLayout->addWidget(useBtn);
        }
        m_listLayout->addWidget(row);
    }
}

void StarlingSkinsPage::useSkin(const QString &id)
{
    const QString model = m_modelCombo ? m_modelCombo->currentData().toString()
                                       : QStringLiteral("classic");
    QString error;
    if (!HorizonAndroidApp::selectLocalSkin(id, model, &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(this, tr("已为当前角色设置本地皮肤；下次启动游戏时生效。"));
    refresh();
}

void StarlingSkinsPage::importSkin()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("选择皮肤 PNG"), QString(),
                                                      tr("PNG 图片 (*.png)"));
    if (path.isEmpty())
        return;
    QString error;
    if (!HorizonAndroidApp::importLocalSkin(path, QString(), &error)) {
        NotificationManager::showError(this, error);
        return;
    }
    NotificationManager::showSuccess(this, tr("已导入本地皮肤。"));
    refresh();
}
