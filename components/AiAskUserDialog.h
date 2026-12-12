#ifndef AIASKUSERDIALOG_H
#define AIASKUSERDIALOG_H

#include "AppDialogBase.h"

#include <QString>
#include <QStringList>

class QLineEdit;

/**
 * @brief AI 助手「向用户提问」弹窗：软件内嵌的居中卡片
 *
 * 和软件里其它弹窗（AppMessageBox / HighRiskConfirmDialog）保持同一套观感：
 * 遮罩盖住整个宿主窗口、内容卡片居中，而不是另开一个系统对话框。
 * 外观全部由 style.qss 的 aiAskUser* / aiQuestion* 规则提供，跟随主题。
 *
 * 用法是非阻塞的：show() 之后用户在卡片里点选项 / 输入回答，
 * 弹窗以 finished() 收尾，调用方在 finished 里读 answer() 回填给模型。
 */
class AiAskUserDialog : public AppDialogBase
{
    Q_OBJECT

public:
    AiAskUserDialog(const QString &question, const QStringList &options,
                    const QString &defaultValue, bool allowOther,
                    QWidget *parent = nullptr);

    /// 用户给出的回答；取消 / 关闭弹窗时为空字符串
    QString answer() const { return m_answer; }

private:
    void initUI(const QString &question, const QStringList &options,
                const QString &defaultValue, bool allowOther);
    /// 记下回答并关闭弹窗（accept）
    void submit(const QString &answer);

    QString m_answer;
    QLineEdit *m_inputEdit;
    QWidget *m_card;
};

#endif // AIASKUSERDIALOG_H
