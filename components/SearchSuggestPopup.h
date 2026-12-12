#ifndef SEARCHSUGGESTPOPUP_H
#define SEARCHSUGGESTPOPUP_H

#include <QString>
#include <QVector>
#include <QWidget>

#include "utils/SearchSuggestTypes.h"

class QKeyEvent;
class QLineEdit;
class QVBoxLayout;

/**
 * @brief 搜索框的「联想词」下拉弹窗
 *
 * 输入框里一边打字，一边在下面挂一条候选列表：最近搜过的词、当前列表里
 * 已经有的条目、内置名称表里的中英文项目名都往里凑。列表开着时 ↑↓ 选、
 * 回车或鼠标点一下就填回输入框并通知页面去搜，Esc 收起。
 *
 * 为什么是 Qt::Popup + setFocusProxy：联想词弹窗不能抢输入框的焦点，
 * 否则用户接着打字会打不进输入框；Qt::Popup 负责「点外面就收起」，
 * focusProxy 再把键盘重新指回输入框，两件事一起才对。
 *
 * 页面只做三件事：attachTo(输入框)、算出候选后 showEntries()、
 * 在输入框的按键里把 handleKeyPress() 问一遍。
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
     * @brief 设定候选并展示
     * @param entries 候选（最多展示 8 条；空列表等于收起）
     * @param prefix  当前输入，用于给候选里命中的那段上色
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

    QLineEdit *m_edit = nullptr;
    QWidget *m_card = nullptr;
    QVBoxLayout *m_rowsLayout = nullptr;
    QVector<QWidget *> m_rows;
    QVector<SearchSuggestEntry> m_entries;
    QString m_prefix;
    int m_active = -1;
};

#endif // SEARCHSUGGESTPOPUP_H
