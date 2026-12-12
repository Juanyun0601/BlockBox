#include "SearchSuggestPopup.h"

#include <QApplication>
#include <QEvent>
#include <QFocusEvent>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QScreen>
#include <QStyle>
#include <QVBoxLayout>

#include "utils/ThemeManager.h"

namespace {

/** 阴影留白：卡片四边的投影要在窗口里画得下，否则会被窗口边缘裁掉 */
constexpr int kShadowMargin = 10;
/** 一次最多给几条：再多就盖住结果区，反而不好看 */
constexpr int kMaxRows = 8;
/** 弹窗与输入框之间的缝隙 */
constexpr int kGap = 6;

} // namespace

SearchSuggestPopup::SearchSuggestPopup(QWidget *owner)
    : QWidget(owner, Qt::Popup | Qt::FramelessWindowHint)
{
    setObjectName(QStringLiteral("searchSuggestPopup"));
    setAttribute(Qt::WA_TranslucentBackground, true);
    // 不抢激活：输入框要一直握着键盘，用户才能接着打字（同 QCompleter 的做法）
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setFocusPolicy(Qt::NoFocus);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(kShadowMargin, kShadowMargin, kShadowMargin, kShadowMargin);
    outer->setSpacing(0);

    m_card = new QWidget(this);
    m_card->setObjectName(QStringLiteral("searchSuggestCard"));
    m_card->setAttribute(Qt::WA_StyledBackground, true);
    outer->addWidget(m_card);

    auto *shadow = new QGraphicsDropShadowEffect(m_card);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 6);
    const bool darkTheme = ThemeManager::instance()
                           && ThemeManager::instance()->currentTheme() != ThemeManager::LightTheme;
    shadow->setColor(QColor(0, 0, 0, darkTheme ? 130 : 55));
    m_card->setGraphicsEffect(shadow);

    m_rowsLayout = new QVBoxLayout(m_card);
    m_rowsLayout->setContentsMargins(5, 5, 5, 5);
    m_rowsLayout->setSpacing(1);

    applyStyling();

    // 换肤 / 换主题色后重新贴一遍样式（两者都可能改到卡片与命中色）
    if (ThemeManager *tm = ThemeManager::instance()) {
        connect(tm, &ThemeManager::themeChanged, this, [this](ThemeManager::ThemeType) { applyStyling(); });
        connect(tm, &ThemeManager::themeColorChanged, this, [this](const QString &) { applyStyling(); });
    }
}

SearchSuggestPopup::~SearchSuggestPopup() = default;

void SearchSuggestPopup::attachTo(QLineEdit *edit)
{
    if (m_edit == edit)
        return;
    if (m_edit)
        m_edit->removeEventFilter(this);

    m_edit = edit;
    if (!m_edit)
        return;

    // 关键：弹窗是独立顶层窗口，把焦点代理回输入框，用户才能接着打字
    setFocusProxy(m_edit);
    m_edit->installEventFilter(this);
}

void SearchSuggestPopup::applyStyling()
{
    ThemeManager *tm = ThemeManager::instance();
    if (!tm)
        return;

    const QString qss = QStringLiteral(
        "QWidget#searchSuggestCard {"
        "  background-color: @BG_CARD@;"
        "  border: 1px solid @BORDER_STRONG@;"
        "  border-radius: 12px;"
        "}"
        "QWidget#searchSuggestRow {"
        "  background: transparent;"
        "  border: none;"
        "  border-radius: 8px;"
        "}"
        "QWidget#searchSuggestRow[active=\"true\"] {"
        "  background-color: @BG_HOVER@;"
        "}"
        "QLabel#searchSuggestText {"
        "  background: transparent;"
        "  border: none;"
        "  color: @TEXT_PRIMARY@;"
        "  font-size: 13px;"
        "}"
        "QLabel#searchSuggestHint {"
        "  background: transparent;"
        "  border: none;"
        "  color: @TEXT_TERTIARY@;"
        "  font-size: 11px;"
        "}");
    setStyleSheet(tm->resolveTokens(qss));
}

void SearchSuggestPopup::showEntries(const QVector<SearchSuggestEntry> &entries, const QString &prefix)
{
    if (!m_edit || entries.isEmpty() || !m_edit->isVisible() || !m_edit->hasFocus()) {
        dismiss();
        return;
    }

    m_prefix = prefix;
    m_entries = entries.mid(0, kMaxRows);
    m_active = -1;

    rebuildRows();
    // 先摆好位置再显示，避免弹窗先在左上角闪一下再跳过来
    reposition();
    if (!isVisible())
        show();
}

void SearchSuggestPopup::dismiss()
{
    m_entries.clear();
    m_active = -1;
    if (isVisible())
        hide();   // 行控件在 hideEvent 里一起收掉
}

bool SearchSuggestPopup::isOpen() const
{
    return isVisible() && !m_entries.isEmpty();
}

void SearchSuggestPopup::rebuildRows()
{
    clearRows();

    for (int i = 0; i < m_entries.size(); ++i) {
        const SearchSuggestEntry &entry = m_entries.at(i);
        const QString mainText = entry.display.isEmpty() ? entry.text : entry.display;

        auto *row = new QWidget(m_card);
        row->setObjectName(QStringLiteral("searchSuggestRow"));
        row->setAttribute(Qt::WA_StyledBackground, true);
        row->setProperty("active", false);
        row->setCursor(Qt::PointingHandCursor);
        row->installEventFilter(this);

        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(10, 7, 10, 7);
        rowLayout->setSpacing(10);

        auto *textLabel = new QLabel(row);
        textLabel->setObjectName(QStringLiteral("searchSuggestText"));
        textLabel->setTextFormat(Qt::RichText);
        textLabel->setText(highlighted(mainText, m_prefix));
        // 文本不接鼠标：整行的 hover / 点击都交给行控件，免得指针压在字上就丢事件
        textLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        rowLayout->addWidget(textLabel, 1);

        if (!entry.hint.isEmpty()) {
            auto *hintLabel = new QLabel(entry.hint, row);
            hintLabel->setObjectName(QStringLiteral("searchSuggestHint"));
            hintLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            rowLayout->addWidget(hintLabel, 0, Qt::AlignRight | Qt::AlignVCenter);
        }

        m_rowsLayout->addWidget(row);
        m_rows.append(row);
    }
}

void SearchSuggestPopup::clearRows()
{
    for (QWidget *row : m_rows) {
        if (!row)
            continue;
        m_rowsLayout->removeWidget(row);
        row->removeEventFilter(this);
        row->deleteLater();
    }
    m_rows.clear();
    m_active = -1;
}

void SearchSuggestPopup::reposition()
{
    if (!m_edit)
        return;

    // 卡片宽度跟输入框对齐（输入框多宽，联想词就多宽），高度按条数自适应
    m_card->setFixedWidth(qMax(240, m_edit->width()));
    adjustSize();

    const QPoint anchor = m_edit->mapToGlobal(QPoint(0, m_edit->height() + kGap));
    int x = anchor.x() - kShadowMargin;
    int y = anchor.y() - kShadowMargin;

    QScreen *screen = m_edit->screen();
    const QRect avail = screen ? screen->availableGeometry() : QRect(x, y, 0, 0);
    if (!avail.isEmpty()) {
        if (x + width() > avail.right())
            x = avail.right() - width();
        // 下方放不下就翻到输入框上方，仍然放不下就贴着屏幕底
        if (y + height() > avail.bottom()) {
            const int above = m_edit->mapToGlobal(QPoint(0, 0)).y() - height() + kShadowMargin - kGap;
            y = above > avail.top() ? above : avail.bottom() - height();
        }
        x = qMax(x, avail.left());
        y = qMax(y, avail.top());
    }
    move(x, y);
}

void SearchSuggestPopup::setActiveRow(int row)
{
    const int clamped = (row >= 0 && row < m_rows.size()) ? row : -1;
    if (clamped == m_active)
        return;

    auto repolish = [](QWidget *widget, bool active) {
        if (!widget || !widget->style())
            return;
        widget->setProperty("active", active);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
        widget->update();
    };

    if (m_active >= 0 && m_active < m_rows.size())
        repolish(m_rows.at(m_active), false);

    m_active = clamped;

    if (m_active >= 0)
        repolish(m_rows.at(m_active), true);
}

void SearchSuggestPopup::activateRow(int row)
{
    if (row < 0 || row >= m_entries.size())
        return;

    const QString text = m_entries.at(row).text;
    QLineEdit *edit = m_edit;
    dismiss();
    if (edit) {
        edit->setText(text);
        edit->setCursorPosition(text.size());
        edit->setFocus();
    }
    emit entryActivated(text);
}

bool SearchSuggestPopup::handleKeyPress(QKeyEvent *event)
{
    if (!isOpen() || m_rows.isEmpty())
        return false;

    switch (event->key()) {
    case Qt::Key_Down:
        setActiveRow(m_active < 0 ? 0 : qMin(m_active + 1, m_rows.size() - 1));
        return true;
    case Qt::Key_Up:
        setActiveRow(m_active < 0 ? m_rows.size() - 1 : qMax(0, m_active - 1));
        return true;
    case Qt::Key_PageDown:
        setActiveRow(m_active < 0 ? 0 : qMin(m_active + 5, m_rows.size() - 1));
        return true;
    case Qt::Key_PageUp:
        setActiveRow(m_active < 0 ? m_rows.size() - 1 : qMax(0, m_active - 5));
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        // 没选中任何一条时交回页面：按输入框里的原文去搜
        if (m_active >= 0) {
            activateRow(m_active);
            return true;
        }
        return false;
    case Qt::Key_Tab:
        if (m_active >= 0) {
            activateRow(m_active);
            return true;
        }
        return false;
    case Qt::Key_Escape:
        dismiss();
        return true;
    default:
        break;
    }
    return false;
}

bool SearchSuggestPopup::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_edit && m_edit) {
        switch (event->type()) {
        case QEvent::Hide:
        case QEvent::Close:
            // 页面切走 / 输入框被隐藏：弹窗是独立窗口，不会自己跟着消失
            dismiss();
            break;
        case QEvent::FocusOut: {
            // 焦点被弹窗自己拿走时不算（否则弹窗刚出来就把自己收了）
            auto *focusEvent = static_cast<QFocusEvent *>(event);
            if (focusEvent && focusEvent->reason() == Qt::PopupFocusReason)
                break;
            dismiss();
            break;
        }
        case QEvent::Resize:
        case QEvent::Move:
            if (isVisible())
                reposition();
            break;
        default:
            break;
        }
        return QWidget::eventFilter(watched, event);
    }

    if (auto *row = qobject_cast<QWidget *>(watched)) {
        const int index = m_rows.indexOf(row);
        if (index >= 0) {
            if (event->type() == QEvent::MouseButtonRelease) {
                auto *mouseEvent = static_cast<QMouseEvent *>(event);
                if (mouseEvent->button() == Qt::LeftButton) {
                    activateRow(index);
                    return true;
                }
            } else if (event->type() == QEvent::Enter) {
                setActiveRow(index);
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SearchSuggestPopup::hideEvent(QHideEvent *event)
{
    m_active = -1;
    clearRows();
    QWidget::hideEvent(event);
}

void SearchSuggestPopup::keyPressEvent(QKeyEvent *event)
{
    if (handleKeyPress(event))
        return;

    // 焦点万一落在弹窗上：把按键送回输入框，接着打字 / 回车搜索都照常
    if (m_edit) {
        QApplication::sendEvent(m_edit, event);
        return;
    }
    QWidget::keyPressEvent(event);
}

QString SearchSuggestPopup::highlighted(const QString &text, const QString &prefix) const
{
    const QString escaped = text.toHtmlEscaped();
    const QString needle = prefix.trimmed();
    if (needle.isEmpty())
        return escaped;

    const int pos = text.indexOf(needle, 0, Qt::CaseInsensitive);
    if (pos < 0)
        return escaped;

    const QString color = ThemeManager::instance()
                              ? ThemeManager::instance()->accentTextColor().name()
                              : QStringLiteral("#1a73e8");
    const QString before = text.left(pos).toHtmlEscaped();
    const QString match = text.mid(pos, needle.size()).toHtmlEscaped();
    const QString after = text.mid(pos + needle.size()).toHtmlEscaped();
    return before + QStringLiteral("<span style=\"color:%1;font-weight:600;\">%2</span>").arg(color, match)
           + after;
}
