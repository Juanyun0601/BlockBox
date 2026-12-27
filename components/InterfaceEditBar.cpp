#include "InterfaceEditBar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "utils/UiLayoutStore.h"

InterfaceEditBar::InterfaceEditBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("uiEditBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setCursor(Qt::ArrowCursor);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 6, 8, 6);
    layout->setSpacing(8);

    auto *title = new QLabel(tr("界面编辑"), this);
    title->setObjectName(QStringLiteral("uiEditBarTitle"));
    layout->addWidget(title);

    m_contextLabel = new QLabel(this);
    m_contextLabel->setObjectName(QStringLiteral("uiEditBarContext"));
    m_contextLabel->setTextInteractionFlags(Qt::NoTextInteraction);
    layout->addWidget(m_contextLabel, 1);

    m_prevBtn = new QPushButton(this);
    m_prevBtn->setObjectName(QStringLiteral("uiEditBarBtn"));
    m_prevBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_prevBtn);

    m_nextBtn = new QPushButton(this);
    m_nextBtn->setObjectName(QStringLiteral("uiEditBarBtn"));
    m_nextBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_nextBtn);

    m_crossBtn = new QPushButton(this);
    m_crossBtn->setObjectName(QStringLiteral("uiEditBarBtn"));
    m_crossBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_crossBtn);

    m_hideBtn = new QPushButton(this);
    m_hideBtn->setObjectName(QStringLiteral("uiEditBarBtn"));
    m_hideBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_hideBtn);

    m_doneBtn = new QPushButton(tr("完成"), this);
    m_doneBtn->setObjectName(QStringLiteral("uiEditBarDone"));
    m_doneBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(m_doneBtn);

    connect(m_prevBtn, &QPushButton::clicked, this, [this]() { applyMove(-1); });
    connect(m_nextBtn, &QPushButton::clicked, this, [this]() { applyMove(1); });
    connect(m_crossBtn, &QPushButton::clicked, this, [this]() { applyMoveToOther(); });
    connect(m_hideBtn, &QPushButton::clicked, this, []() {
        UiLayoutStore *store = UiLayoutStore::instance();
        store->setSelectedHidden(!store->isSelectedHidden());
    });
    connect(m_doneBtn, &QPushButton::clicked, this, []() {
        UiLayoutStore::instance()->setEditMode(false);
    });

    UiLayoutStore *store = UiLayoutStore::instance();
    connect(store, &UiLayoutStore::editModeChanged, this, [this](bool enabled) {
        if (!enabled) {
            hide();
            return;
        }
        updateFromSelection();
        show();
        updateFloatGeometry();
        raise();
    });
    connect(store, &UiLayoutStore::selectionChanged, this, &InterfaceEditBar::updateFromSelection);
    connect(store, &UiLayoutStore::layoutChanged, this,
            [this](const QString &) { updateFromSelection(); });

    hide();
}

void InterfaceEditBar::updateFromSelection()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    if (!store->isEditMode())
        return;

    const QString kind = store->selectionKind();
    const bool hasSelection = !kind.isEmpty();

    if (!hasSelection) {
        m_contextLabel->setText(tr("点选或拖拽要调整的项目；首页卡片可点右上角「调整」"));
        m_prevBtn->setText(tr("前移"));
        m_nextBtn->setText(tr("后移"));
        m_prevBtn->setEnabled(false);
        m_nextBtn->setEnabled(false);
        m_crossBtn->setVisible(false);
        m_hideBtn->setVisible(false);
    } else {
        m_contextLabel->setText(store->selectionLabel());

        const bool vertical = (kind == QLatin1String("sidebar")
                               || kind == QLatin1String("subnav")
                               || kind == QLatin1String("homeCard"));
        m_prevBtn->setText(vertical ? tr("上移") : tr("前移"));
        m_nextBtn->setText(vertical ? tr("下移") : tr("后移"));
        m_prevBtn->setEnabled(store->canMoveSelected(-1));
        m_nextBtn->setEnabled(store->canMoveSelected(1));

        if (kind == QLatin1String("sidebar")) {
            m_crossBtn->setText(tr("移到更多"));
            m_crossBtn->setVisible(true);
            m_crossBtn->setEnabled(store->canMoveSelectedToOtherContainer());
        } else if (kind == QLatin1String("more")) {
            m_crossBtn->setText(tr("移到左栏"));
            m_crossBtn->setVisible(true);
            m_crossBtn->setEnabled(store->canMoveSelectedToOtherContainer());
        } else {
            m_crossBtn->setVisible(false);
        }

        if (store->canToggleSelectedHidden()) {
            m_hideBtn->setText(store->isSelectedHidden() ? tr("显示") : tr("隐藏"));
            m_hideBtn->setVisible(true);
            m_hideBtn->setEnabled(true);
        } else {
            m_hideBtn->setVisible(false);
        }
    }

    updateFloatGeometry();
}

void InterfaceEditBar::applyMove(int delta)
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const QString kind = store->selectionKind();
    const QString id = store->selectionId();

    if (kind == QLatin1String("sidebar"))
        store->moveSidebarItem(id, delta);
    else if (kind == QLatin1String("more"))
        store->moveMoreItem(id, delta);
    else if (kind == QLatin1String("topbar"))
        store->moveTopbarItem(id, delta);
    else if (kind == QLatin1String("homeCard"))
        store->moveHomeCard(id, delta);
    else if (kind == QLatin1String("homeSmall"))
        store->moveHomeSmallItem(store->selectionParent(), id, delta);
    else if (kind == QLatin1String("subnav"))
        store->moveSubnavItem(id, delta);
}

void InterfaceEditBar::applyMoveToOther()
{
    UiLayoutStore *store = UiLayoutStore::instance();
    const QString kind = store->selectionKind();
    const QString id = store->selectionId();

    if (kind == QLatin1String("sidebar"))
        store->moveToMore(id);
    else if (kind == QLatin1String("more"))
        store->moveToSidebar(id);
}

void InterfaceEditBar::updateFloatGeometry()
{
    QWidget *parent = parentWidget();
    if (!parent)
        return;

    const int maxWidth = qMax(320, parent->width() - 32);
    const int width = qMin(sizeHint().width(), maxWidth);
    const int height = qMax(sizeHint().height(), 40);
    const int x = (parent->width() - width) / 2;
    const int y = qMax(8, parent->height() - height - 24);
    setGeometry(x, y, width, height);
    raise();
}
