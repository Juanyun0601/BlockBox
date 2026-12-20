#pragma once

#include <QObject>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPointer>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QStackedWidget>
#include <QWidget>

class PageTransitionAnimator : public QObject
{
    Q_OBJECT

public:
    enum TransitionType {
        Fade,
        SlideLeft,
        SlideRight,
        SlideUp,
        SlideDown,
        ZoomIn,
        ZoomOut,
        FadeSlideUp
    };

    explicit PageTransitionAnimator(QStackedWidget *stackedWidget, QObject *parent = nullptr);
    ~PageTransitionAnimator();

    void setTransitionType(TransitionType type);
    void setDuration(int ms);
    void setEasingCurve(const QEasingCurve &curve);
    void setEnabled(bool enabled);

    bool isEnabled() const;
    bool isAnimating() const;

    void animateToIndex(int index);
    void animateToWidget(QWidget *widget);

signals:
    void transitionStarted();
    void transitionFinished();

private:
    QStackedWidget *m_stackedWidget;
    TransitionType m_transitionType;
    int m_duration;
    QEasingCurve m_easingCurve;
    bool m_enabled;
    bool m_animating;

    // 当前正在播放的切换动画及其两端页面：用于快速连续点击时立刻收尾、
    // 以及动画结束后统一清理透明度效果。
    QPointer<QParallelAnimationGroup> m_activeGroup;
    QPointer<QWidget> m_activeFrom;
    QPointer<QWidget> m_activeTo;
    bool m_activeFromHadEffect = false;
    bool m_activeToHadEffect = false;

    void finishActiveAnimation(bool notify);
    void cleanupActiveEffects();

    QParallelAnimationGroup* createFadeAnimation(QWidget *from, QWidget *to);
    QParallelAnimationGroup* createSlideAnimation(QWidget *from, QWidget *to, Qt::Orientation orientation, int direction);
    QParallelAnimationGroup* createZoomAnimation(QWidget *from, QWidget *to, bool zoomIn);
    QParallelAnimationGroup* createFadeSlideUpAnimation(QWidget *from, QWidget *to);
};
