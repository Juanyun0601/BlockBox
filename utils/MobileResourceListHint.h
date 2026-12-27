#ifndef MOBILERESOURCELISTHINT_H
#define MOBILERESOURCELISTHINT_H

#include <QCoreApplication>
#include <QEvent>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWidget>

#include "components/NotificationManager.h"
#include "platform.h"
#include "utils/SettingsManager.h"

/**
 * @brief 手机端首次打开本地资源列表时的操作提示
 *
 * 资源列表（模组 / 文件 / 投影 / 服务器）支持「左侧滑动滚动、右侧滑动多选」，
 * 第一次显示任一列表时用提示条说明一次，之后不再打扰。
 */
namespace MobileResourceListHint {

class FirstShowFilter : public QObject
{
public:
    explicit FirstShowFilter(QWidget *page)
        : QObject(page)
        , m_page(page)
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_page && event->type() == QEvent::Show && !m_done)
        {
            m_done = true;
            if (Platform::isMobile())
            {
                SettingsManager *settings = SettingsManager::instance();
                const QString key = QStringLiteral("hints/mobileResourceListSwipeShown");
                if (!settings->getProperty(key, false).toBool())
                {
                    settings->setProperty(key, true);
                    QPointer<QWidget> guard(m_page);
                    QTimer::singleShot(350, m_page, [guard]() {
                        if (!guard)
                            return;
                        NotificationManager::showInfo(
                            guard.data(),
                            QCoreApplication::translate(
                                "MobileResourceListHint",
                                "在左边滑动为滑动，在右边滑动为选中"));
                    });
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QWidget *m_page = nullptr;
    bool m_done = false;
};

inline void attach(QWidget *page)
{
    if (!page || page->property("mobileListHintAttached").toBool())
        return;
    page->setProperty("mobileListHintAttached", true);
    page->installEventFilter(new FirstShowFilter(page));
}

} // namespace MobileResourceListHint

#endif // MOBILERESOURCELISTHINT_H
