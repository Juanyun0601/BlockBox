/**
 * @file   SurveyService.h
 * @brief  问卷轮询与弹窗调度：管理后台发起后，启动器在右下角弹窗收答卷
 *
 * 启动后在后台定时问论坛「现在有没有进行中的问卷」（/api/app/surveys/active），
 * 拿到后创建 SurveyPopup；用户提交后服务端按账号 / 本机标识去重，不会重复收到。
 * 用户点关闭或「稍后再说」会记下时间，24 小时内不再提醒；收到新问卷或同一份
 * 问卷被重新发布时仍会正常弹出。断网 / 接口出错时静默跳过，不打扰用户。
 */
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>

class QSettings;
class QTimer;
class QWidget;
class SurveyPopup;

class SurveyService : public QObject
{
    Q_OBJECT

public:
    static SurveyService *instance();

    /** 开始定时取问卷（在主窗口显示、启动公告走完后调用） */
    void start(QWidget *host);

    /** 本机稳定的客户端标识，用于未登录论坛账号时的防重复提交 */
    QString clientId();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit SurveyService(QObject *parent = nullptr);
    ~SurveyService() override;

    void checkNow();
    void applyActive(const QJsonObject &root);
    void hidePopup();
    bool submittedLocally(int surveyId, qint64 updatedAt) const;
    bool dismissedRecently(int surveyId) const;

    QPointer<QWidget> m_host;
    QPointer<SurveyPopup> m_popup;
    QTimer *m_timer = nullptr;
    QSettings *m_settings = nullptr;
    QString m_clientId;
    bool m_checking = false;
    quint64 m_generation = 0;
    bool m_started = false;
};
