#include "utils/SurveyService.h"

#include "components/SurveyPopup.h"
#include "utils/ForumAccountService.h"

#include <QApplication>
#include <QDateTime>
#include <QEvent>
#include <QSettings>
#include <QTimer>
#include <QUuid>
#include <QUrl>
#include <QWidget>

namespace
{
/// 取一次问卷后隔多久再看：管理后台发起后几分钟内就能弹到正在用的启动器
constexpr int kPollIntervalMs = 5 * 60 * 1000;
/// 错过关闭时机的保护：24 小时内不反复提醒同一份问卷
constexpr qint64 kDismissQuietSeconds = 24 * 60 * 60;
} // namespace

SurveyService *SurveyService::instance()
{
    static SurveyService *service = nullptr;
    if (!service)
        service = new SurveyService(qApp);
    return service;
}

SurveyService::SurveyService(QObject *parent)
    : QObject(parent)
    , m_settings(new QSettings(QStringLiteral("BlockBox"), QStringLiteral("BlockBox"), this))
{
    m_timer = new QTimer(this);
    m_timer->setInterval(kPollIntervalMs);
    connect(m_timer, &QTimer::timeout, this, &SurveyService::checkNow);
}

SurveyService::~SurveyService() = default;

void SurveyService::start(QWidget *host)
{
    if (!host)
        return;
    if (m_host == host)
    {
        if (m_started)
            checkNow();
        return;
    }

    if (m_host)
        m_host->removeEventFilter(this);
    m_host = host;
    m_host->installEventFilter(this);
    connect(host, &QObject::destroyed, this, [this, host]() {
        if (!m_host || m_host == host)
        {
            m_host = nullptr;
            hidePopup();
            if (m_timer)
                m_timer->stop();
            m_started = false;
        }
    });

    m_started = true;
    if (m_timer)
        m_timer->start();
    // 给启动时的引导 / 公告 / 更新检查让一点时间，不要一上来就叠在它们上面
    QTimer::singleShot(1500, this, [this]() {
        if (m_host && m_host->isVisible())
            checkNow();
    });
}

QString SurveyService::clientId()
{
    if (!m_clientId.isEmpty())
        return m_clientId;

    if (m_settings)
        m_clientId = m_settings->value(QStringLiteral("survey/clientId")).toString().trimmed();
    if (m_clientId.isEmpty())
    {
        m_clientId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        if (m_settings)
        {
            m_settings->setValue(QStringLiteral("survey/clientId"), m_clientId);
            m_settings->sync();
        }
    }
    return m_clientId;
}

void SurveyService::checkNow()
{
    if (m_checking || !m_host || !m_host->isVisible())
        return;

    m_checking = true;
    const quint64 generation = ++m_generation;
    const QString path = QStringLiteral("/api/app/surveys/active?client_id=%1")
                             .arg(QString::fromLatin1(QUrl::toPercentEncoding(clientId())));
    ForumAccountService::instance()->getJson(
        path,
        [this, generation](const QJsonObject &root) {
            if (generation != m_generation)
                return;
            m_checking = false;
            applyActive(root);
        },
        [this, generation](const QString &, int) {
            if (generation != m_generation)
                return;
            m_checking = false;
            // 断网 / 接口没开时静默跳过，下次轮询再试；填问卷不该打断用户正在做的事
        });
}

void SurveyService::applyActive(const QJsonObject &root)
{
    if (!m_host)
        return;

    if (root.value(QStringLiteral("submitted")).toBool())
    {
        hidePopup();
        return;
    }

    const QJsonObject survey = root.value(QStringLiteral("survey")).toObject();
    const int id = survey.value(QStringLiteral("id")).toInt();
    if (id <= 0)
    {
        hidePopup();
        return;
    }

    const qint64 updatedAt = static_cast<qint64>(survey.value(QStringLiteral("updated_at")).toDouble());
    if (submittedLocally(id, updatedAt))
    {
        hidePopup();
        return;
    }
    if (dismissedRecently(id))
        return;
    if (m_popup && m_popup->surveyId() == id)
        return;
    if (m_host->isVisible() == false)
        return;

    hidePopup();
    auto *popup = new SurveyPopup(survey, clientId(), m_host);
    m_popup = popup;

    connect(popup, &SurveyPopup::dismissed, this, [this, popup](int surveyId, qint64) {
        if (m_settings)
        {
            m_settings->setValue(QStringLiteral("survey/dismissed/%1").arg(surveyId),
                                 QDateTime::currentSecsSinceEpoch());
            m_settings->sync();
        }
        if (m_popup == popup)
            m_popup = nullptr;
        popup->deleteLater();
    });
    connect(popup, &SurveyPopup::submitted, this, [this, popup](int surveyId, qint64 timestamp) {
        if (m_settings)
        {
            m_settings->setValue(QStringLiteral("survey/submitted/%1").arg(surveyId),
                                 QString::number(timestamp));
            m_settings->sync();
        }
        if (m_popup == popup)
            m_popup = nullptr;
        popup->hide();
        popup->deleteLater();
    });

    popup->showAtCorner();
}

void SurveyService::hidePopup()
{
    if (!m_popup)
        return;
    SurveyPopup *popup = m_popup;
    m_popup = nullptr;
    popup->hide();
    popup->deleteLater();
}

bool SurveyService::submittedLocally(int surveyId, qint64 updatedAt) const
{
    if (!m_settings)
        return false;
    return m_settings->value(QStringLiteral("survey/submitted/%1").arg(surveyId)).toString()
           == QString::number(updatedAt);
}

bool SurveyService::dismissedRecently(int surveyId) const
{
    if (!m_settings)
        return false;
    const qint64 dismissedAt =
        m_settings->value(QStringLiteral("survey/dismissed/%1").arg(surveyId)).toLongLong();
    if (dismissedAt <= 0)
        return false;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    return now >= dismissedAt && now - dismissedAt < kDismissQuietSeconds;
}

bool SurveyService::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_host && event->type() == QEvent::Show)
    {
        QTimer::singleShot(1500, this, [this]() {
            if (m_host && m_host->isVisible())
                checkNow();
        });
    }
    return QObject::eventFilter(watched, event);
}
