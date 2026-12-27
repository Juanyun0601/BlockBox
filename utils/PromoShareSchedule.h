/**
 * @file   PromoShareSchedule.h
 * @brief  推荐分享页的展示时机：第三次启动方块盒子时展示一次
 * @author BlockBox Team
 * @date   2026-12-27
 *
 * 启动次数保存在 startup/launchCount；推荐分享页是否已经展示过保存在
 * promo/shareShown。逻辑独立成纯函数，方便探针直接验证「第 1、2 次不弹，
 * 第 3 次弹，展示过之后不再弹」以及「第三次时引导还没走完就先不弹」。
 */
#ifndef PROMOSHARESCHEDULE_H
#define PROMOSHARESCHEDULE_H

#include <QSettings>
#include <QString>

namespace PromoShareSchedule {

/** 记一次启动并返回这次是否应该展示推荐分享页 */
inline bool dueOnLaunch(QSettings &settings, bool onboardingCompleted)
{
    const int launchCount =
        settings.value(QStringLiteral("startup/launchCount"), 0).toInt() + 1;
    settings.setValue(QStringLiteral("startup/launchCount"), launchCount);
    settings.sync();

    if (!onboardingCompleted || launchCount < 3)
        return false;
    return !settings.value(QStringLiteral("promo/shareShown"), false).toBool();
}

/** 页面已经展示：记下标记，之后不再重复弹出 */
inline void markShown(QSettings &settings)
{
    settings.setValue(QStringLiteral("promo/shareShown"), true);
    settings.sync();
}

} // namespace PromoShareSchedule

#endif // PROMOSHARESCHEDULE_H
