/**
 * @file   SurveyPopup.h
 * @brief  问卷弹窗：方块盒子右下角弹出的填答卡片
 *
 * 管理后台发起问卷后，启动器定时问论坛要当前进行中的问卷；拿到后由 SurveyService
 * 在窗口右下角弹出这张卡片。题目和选项全部来自服务端，这里只负责把答案原样交回去。
 * 关闭 /「稍后再说」由 SurveyService 记下时间，24 小时内不会反复打扰；提交成功后
 * 同一份问卷也不再弹出。
 */
#pragma once

#include <QJsonObject>
#include <QPointer>
#include <QString>
#include <QVector>
#include <QWidget>

class QButtonGroup;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;

class SurveyPopup : public QWidget
{
    Q_OBJECT

public:
    SurveyPopup(const QJsonObject &survey, const QString &clientId, QWidget *host);
    ~SurveyPopup() override;

    /** 计算右下角落点并显示 / 置顶 */
    void showAtCorner();

    int surveyId() const { return m_surveyId; }
    qint64 updatedAt() const { return m_updatedAt; }

signals:
    /** 用户点了关闭或「稍后再说」 */
    void dismissed(int surveyId, qint64 updatedAt);
    /** 已经成功提交（或服务端告知之前提交过） */
    void submitted(int surveyId, qint64 updatedAt);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct QuestionInput
    {
        QString id;
        QString type;
        QString title;
        bool required = false;
        QWidget *anchor = nullptr;          ///< 必答题没填时滚到这里
        QButtonGroup *singleGroup = nullptr;
        QVector<QCheckBox *> checks;        ///< 多选题的复选框
        QLineEdit *lineEdit = nullptr;
        QPlainTextEdit *textEdit = nullptr;
        QButtonGroup *ratingGroup = nullptr;
    };

    void buildUi(const QJsonObject &survey);
    void submit();
    void finishAsSubmitted();
    void dismiss();
    void reposition();
    void setBusy(bool busy);
    void showError(const QString &message);

    QPointer<QWidget> m_host;
    QScrollArea *m_scroll = nullptr;
    QLabel *m_error = nullptr;
    QPushButton *m_closeButton = nullptr;
    QPushButton *m_laterButton = nullptr;
    QPushButton *m_submitButton = nullptr;
    QVector<QuestionInput> m_inputs;

    int m_surveyId = 0;
    qint64 m_updatedAt = 0;
    QString m_clientId;
    bool m_busy = false;
    bool m_finished = false;
};
