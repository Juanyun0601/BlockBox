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
#include <QSet>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "utils/SearchSuggestRemote.h"
#include "utils/ThemeManager.h"

namespace {

/** 阴影留白：卡片四边的投影要在窗口里画得下，否则会被窗口边缘裁掉 */
constexpr int kShadowMargin = 10;
/** 一次最多给几条：再多就盖住结果区，反而不好看 */
constexpr int kMaxRows = 10;
/** 本地联想给到这么多条就算够用，不再联网补充 */
constexpr int kRemoteTargetRows = 8;
/** 输入停顿多久后再去问外部接口，避免每敲一个字就发一次请求 */
constexpr int kRemoteDebounceMs = 260;
/** 弹窗与输入框之间的缝隙 */
constexpr int kGap = 6;

/** 去重用的归一化：忽略大小写与全角 / 半角差异 */
QString suggestionKey(const QString &text)
{
    return text.trimmed().normalized(QString::NormalizationForm_KC).toLower();
}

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

    // 本地候选不够时，延后一小会儿去外部联想词接口补几条
    m_remote = new SearchSuggestRemote(this);
    m_remoteTimer = new QTimer(this);
    m_remoteTimer->setSingleShot(true);
    m_remoteTimer->setInterval(kRemoteDebounceMs);
    connect(m_remoteTimer, &QTimer::timeout, this, [this]() {
        if (!m_remote || !m_edit)
            return;
        const QString query = m_prefix.trimmed();
        if (query.isEmpty() || query != m_remoteQuery)
            return;
        if (m_edit->text().trimmed() != query)
            return;
        if (!m_edit->hasFocus() || !m_edit->isVisible())
            return;
        if (m_localEntries.size() >= kRemoteTargetRows)
            return;
        m_remoteRequested = true;
        m_remote->request(query);
    });
    connect(m_remote, &SearchSuggestRemote::suggestionsReady, this,
            [this](const QString &query, const QStringList &suggestions) {
                onRemoteSuggestions(query, suggestions);
            });
}

SearchSuggestPopup::~SearchSuggestPopup() = default;

void SearchSuggestPopup::attachTo(QLineEdit *edit)
{
    if (m_edit == edit)
        return;
    if (m_edit)
        m_edit->removeEventFilter(this);

    // 换了一个输入框：上一轮的外部联想不再适用
    stopRemote();
    m_remoteEntries.clear();
    m_remoteQuery.clear();
    m_prefix.clear();
    m_localEntries.clear();
    m_dismissed = true;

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
        "QLabel#searchSuggestSection {"
        "  background: transparent;"
        "  border: none;"
        "  color: @TEXT_TERTIARY@;"
        "  font-size: 11px;"
        "  font-weight: 600;"
        "  padding: 7px 8px 3px 8px;"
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
    if (!m_edit || !m_edit->isVisible() || !m_edit->hasFocus()) {
        dismiss();
        return;
    }

    const QString query = prefix.trimmed();
    if (query.isEmpty() && entries.isEmpty()) {
        dismiss();
        return;
    }

    const bool queryChanged = (m_remoteQuery != query);
    m_dismissed = false;
    m_hideForPendingRemote = false;
    m_prefix = prefix;
    m_localEntries = entries.mid(0, kMaxRows);

    if (queryChanged) {
        stopRemote();
        m_remoteEntries.clear();
        m_remoteQuery = query;
    }

    if (query.isEmpty()) {
        // 空输入展示的是历史搜索 / 猜你想搜，不调用外部联想
        m_remoteEntries.clear();
        m_remoteQuery.clear();
    } else if (m_localEntries.size() >= kRemoteTargetRows) {
        // 本地已经够用：不用联网，之前补上的网络候选也让位给本地
        stopRemote();
        m_remoteEntries.clear();
    } else if (m_remoteEntries.isEmpty()) {
        const QStringList cached = m_remote ? m_remote->cached(query) : QStringList();
        if (!cached.isEmpty()) {
            m_remoteEntries = makeRemoteEntries(cached);
        } else if (!m_remoteRequested && m_remoteTimer && !m_remoteTimer->isActive()) {
            m_remoteTimer->start();
        }
    }

    refreshDisplay();
}

void SearchSuggestPopup::dismiss()
{
    m_dismissed = true;
    m_hideForPendingRemote = false;
    m_remoteEntries.clear();
    stopRemote();
    m_entries.clear();
    m_active = -1;
    if (isVisible())
        hide();   // 行控件在 hideEvent 里一起收掉
}

void SearchSuggestPopup::stopRemote()
{
    if (m_remoteTimer)
        m_remoteTimer->stop();
    if (m_remote)
        m_remote->cancel();
    m_remoteRequested = false;
}

QVector<SearchSuggestEntry> SearchSuggestPopup::makeRemoteEntries(const QStringList &words) const
{
    QVector<SearchSuggestEntry> out;
    for (const QString &word : words) {
        const QString trimmed = word.trimmed();
        if (trimmed.isEmpty())
            continue;
        SearchSuggestEntry entry;
        entry.text = trimmed;
        entry.display = trimmed;
        entry.section = tr("网络联想");
        out.append(entry);
    }
    return out;
}

void SearchSuggestPopup::onRemoteSuggestions(const QString &query, const QStringList &suggestions)
{
    if (query != m_remoteQuery)
        return;
    m_remoteRequested = false;
    if (m_dismissed || !m_edit || !m_edit->hasFocus() || !m_edit->isVisible())
        return;
    if (m_prefix.trimmed() != query || m_edit->text().trimmed() != query)
        return;
    if (m_localEntries.size() >= kRemoteTargetRows)
        return;

    m_remoteEntries = makeRemoteEntries(suggestions);
    refreshDisplay();
}

void SearchSuggestPopup::refreshDisplay()
{
    QVector<SearchSuggestEntry> merged = m_localEntries;
    if (!m_prefix.trimmed().isEmpty() && merged.size() < kRemoteTargetRows
        && !m_remoteEntries.isEmpty()) {
        QSet<QString> seen;
        for (const SearchSuggestEntry &entry : merged)
            seen.insert(suggestionKey(entry.text));

        for (const SearchSuggestEntry &entry : m_remoteEntries) {
            if (merged.size() >= kRemoteTargetRows)
                break;
            const QString key = suggestionKey(entry.text);
            if (key.isEmpty() || seen.contains(key))
                continue;
            seen.insert(key);
            merged.append(entry);
        }
    }

    m_entries = merged.mid(0, kMaxRows);
    m_active = -1;

    if (m_entries.isEmpty()) {
        // 本地一条都没有、正在等网络结果：先收起来，等结果回来再展示。
        // 这里不能走 dismiss()，否则在途结果会被当成已经取消。
        m_hideForPendingRemote = true;
        if (isVisible())
            hide();
        else
            clearRows();
        return;
    }

    m_hideForPendingRemote = false;
    rebuildRows();
    // 先摆好位置再显示，避免弹窗先在左上角闪一下再跳过来
    reposition();
    if (!isVisible())
        show();
}

bool SearchSuggestPopup::isOpen() const
{
    return isVisible() && !m_entries.isEmpty();
}

void SearchSuggestPopup::rebuildRows()
{
    clearRows();

    QString currentSection;
    for (int i = 0; i < m_entries.size(); ++i) {
        const SearchSuggestEntry &entry = m_entries.at(i);
        const QString mainText = entry.display.isEmpty() ? entry.text : entry.display;

        // 分组标题只占一行小字，不参与 ↑↓ 选择：m_rows 仍然和 m_entries 一一对应
        if (!entry.section.isEmpty() && entry.section != currentSection) {
            auto *sectionLabel = new QLabel(entry.section, m_card);
            sectionLabel->setObjectName(QStringLiteral("searchSuggestSection"));
            sectionLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            m_rowsLayout->addWidget(sectionLabel);
            currentSection = entry.section;
        } else if (entry.section.isEmpty()) {
            currentSection.clear();
        }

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
    // 行控件与分组标题都挂在同一个布局里：整块摘掉，避免标题残留在后续候选前面
    while (QLayoutItem *item = m_rowsLayout->takeAt(0)) {
        if (QWidget *widget = item->widget()) {
            widget->removeEventFilter(this);
            widget->hide();
            widget->deleteLater();
        }
        delete item;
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
        case QEvent::FocusIn:
            // 键盘切进来：补「历史搜索 + 猜你想搜」。点击时焦点可能还没切过来，
            // 所以延后一拍再问，页面才能判断 hasFocus；已经在显示时不用重来。
            if (!isOpen() && !m_requestPending) {
                m_requestPending = true;
                QTimer::singleShot(0, this, [this]() {
                    m_requestPending = false;
                    if (m_edit && m_edit->hasFocus())
                        emit suggestionRequested();
                });
            }
            break;
        case QEvent::MouseButtonPress:
            // 点搜索框：即使焦点先落在别处、或上一次按 Esc 收起了，也重新展示一次；
            // 紧接着的 FocusIn 会被上面的 pending 标记合并掉，不会连续刷两遍
            if (!m_requestPending) {
                m_requestPending = true;
                QTimer::singleShot(0, this, [this]() {
                    m_requestPending = false;
                    if (m_edit && m_edit->hasFocus())
                        emit suggestionRequested();
                });
            }
            break;
        case QEvent::KeyPress:
            // 弹窗开着时方向键 / 回车 / Esc 先归弹窗；页面不用再自己挂事件过滤器
            if (handleKeyPress(static_cast<QKeyEvent *>(event)))
                return true;
            // 正等外部结果、弹窗还没显示出来时，Esc 也算取消这一轮联想
            if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape
                && (m_remoteRequested || (m_remoteTimer && m_remoteTimer->isActive()))) {
                stopRemote();
                m_remoteEntries.clear();
                m_dismissed = true;
            }
            break;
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
    if (!m_hideForPendingRemote) {
        // 用户点外面 / 按 Esc / 页面切走把弹窗收了：迟到的网络结果不能再弹回来
        m_dismissed = true;
        m_remoteEntries.clear();
        stopRemote();
    }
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
