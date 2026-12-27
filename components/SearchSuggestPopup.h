#ifndef SEARCHSUGGESTPOPUP_H
#define SEARCHSUGGESTPOPUP_H

#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "utils/SearchSuggestTypes.h"

class QKeyEvent;
class QLineEdit;
class QTimer;
class QVBoxLayout;
class SearchSuggestRemote;

/**
 * @brief 搜索框的候选下拉弹窗（历史搜索 / 猜你想搜 / 联想词）
 *
 * 点进还没输入时，页面给它「历史搜索 / 猜你想搜」两组候选；输入后换成
 * 最近搜过的词、当前列表里已有的条目、内置名称表里的中英文项目名。
 * 本地候选不够时会自动向外部联想词接口补几条，够用或断网时不打扰。
 * 列表开着时 ↑↓ 选、回车或鼠标点一下就填回输入框并通知页面去搜，Esc 收起。
 *
 * 为什么是 Qt::Popup + setFocusProxy：联想词弹窗不能抢输入框的焦点，
 * 否则用户接着打字会打不进输入框；Qt::Popup 负责「点外面就收起」，
 * focusProxy 再把键盘重新指回输入框，两件事一起才对。
 *
 * 页面只做三件事：attachTo(输入框)、算出候选后 showEntries()、
 * 接住 suggestionRequested / entryActivated 两个信号；搜索框的按键
 * 由本类在事件过滤器里统一处理，页面不用再挂一份。
 */
class SearchSuggestPopup : public QWidget
{
    Q_OBJECT

public:
    /** @param owner 生命周期跟随的页面（弹窗自身是独立的顶层窗口） */
    explicit SearchSuggestPopup(QWidget *owner);
    ~SearchSuggestPopup() override;

    /** 绑定输入框：之后输入框隐藏、移动、缩放时弹窗会跟着收 / 跟位置 */
    void attachTo(QLineEdit *edit);
    QLineEdit *attachedEdit() const { return m_edit; }

    /**
     * @brief 设定本地候选并展示
     * @param entries 候选（最多展示 10 条；输入已清空且候选为空时收起）
     * @param prefix  当前输入，用于给候选里命中的那段上色
     *        entry.section 非空时会在该条前插入分组小标题
     *
     * 输入非空、本地候选不足时会延后一小段时间联网补充，结果回来后再
     * 合并展示；联网失败就保持本地候选，弹窗不会因此收起。
     */
    void showEntries(const QVector<SearchSuggestEntry> &entries, const QString &prefix);
    void dismiss();
    bool isOpen() const;

    /**
     * @brief 输入框的按键先问这里
     * @return true 表示弹窗已经消费掉这个按键（页面不要再处理）
     */
    bool handleKeyPress(QKeyEvent *event);

signals:
    /** 某条候选被选中（文本已经填进输入框，页面据此发起搜索） */
    void entryActivated(const QString &text);

    /**
     * 用户点到输入框（或键盘焦点落到输入框）时发出
     *
     * 页面在这里算「历史搜索 + 猜你想搜」并调 showEntries；
     * 已经输入了文字时也可以按当前文字回联想词。弹窗会先把时机延后一拍，
     * 保证收到信号时输入框确实已经拿到焦点。
     */
    void suggestionRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    /** 兜底：个别平台会把焦点放到弹窗上，这里把按键转回输入框，用户不会打出空白 */
    void keyPressEvent(QKeyEvent *event) override;

private:
    void applyStyling();
    void rebuildRows();
    void clearRows();
    void reposition();
    void setActiveRow(int row);
    void activateRow(int row);
    /** 把候选文本生成带高亮的富文本（HTML 已转义） */
    QString highlighted(const QString &text, const QString &prefix) const;

    /** 把本地候选和外部补充合并后重新展示（为空时先收起来） */
    void refreshDisplay();
    /** 停止等待 / 取消在途的外部联想请求 */
    void stopRemote();
    /** 网络结果回来：只接受当前输入对应的那一批 */
    void onRemoteSuggestions(const QString &query, const QStringList &suggestions);
    QVector<SearchSuggestEntry> makeRemoteEntries(const QStringList &words) const;

    QLineEdit *m_edit = nullptr;
    QWidget *m_card = nullptr;
    QVBoxLayout *m_rowsLayout = nullptr;
    QVector<QWidget *> m_rows;
    QVector<SearchSuggestEntry> m_entries;
    /** 页面这一轮给的本地候选、以及网络补充回来的候选 */
    QVector<SearchSuggestEntry> m_localEntries;
    QVector<SearchSuggestEntry> m_remoteEntries;
    QString m_prefix;
    /** 当前这一轮外部联想对应的输入（去掉首尾空格） */
    QString m_remoteQuery;
    int m_active = -1;
    /** 已经排了一次「问页面要候选」的延后调用，避免 FocusIn / 点击重复触发 */
    bool m_requestPending = false;
    /** 这一轮输入已经在等网络结果，不再重复发请求 */
    bool m_remoteRequested = false;
    /** 用户已经收起弹窗，迟到的网络结果不能再把它弹出来 */
    bool m_dismissed = true;
    /** 因为本地暂时没候选而收起时，保留在途请求，等结果回来再展示 */
    bool m_hideForPendingRemote = false;

    SearchSuggestRemote *m_remote = nullptr;
    QTimer *m_remoteTimer = nullptr;
};

#endif // SEARCHSUGGESTPOPUP_H
