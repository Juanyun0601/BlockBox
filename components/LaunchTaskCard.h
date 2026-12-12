#ifndef LAUNCHTASKCARD_H
#define LAUNCHTASKCARD_H

#include <QEnterEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

class QPushButton;

class LaunchTaskCard : public QWidget
{
    Q_OBJECT

public:
    enum LaunchStatus {
        Idle,
        Launching,
        Running,
        Failed,
        Stopped
    };

    explicit LaunchTaskCard(QWidget *parent = nullptr);
    ~LaunchTaskCard();

    void setStatus(LaunchStatus status);
    LaunchStatus status() const { return m_status; }
    // 卡片归属的实例名（多实例并行启动时区分多张启动卡片）；
    // 非空时会拼进状态行显示
    void setName(const QString &name) { m_name = name; }
    QString name() const { return m_name; }
    void setProgress(int progress);
    void setMessage(const QString &message);
    void addDetail(const QString &detail);
    void clearDetails();
    QStringList details() const;

signals:
    void showDetailsPageRequested();
    /// 点卡片右侧的助手图标：打开该实例的实例助手
    void instanceAssistantRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onContextMenu(const QPoint &pos);

private:
    void initUI();
    void applyChrome();
    void refreshAssistantIcon();
    void refreshElidedText();
    void updateAnimationState();
    void paintStatusBadge(QPainter &painter);
    void paintProgressBar(QPainter &painter);

    QVBoxLayout *m_mainLayout;
    QHBoxLayout *m_headerLayout;
    QHBoxLayout *m_metaLayout;

    QLabel *m_statusTextLabel;
    QLabel *m_progressLabel;
    QLabel *m_messageLabel;
    QPushButton *m_assistantBtn;  ///< 卡片右下的实例助手入口

    LaunchStatus m_status;
    QString m_name;
    int m_progress;
    QString m_message;
    QStringList m_details;
    bool m_hovered;
    QTimer *m_spinTimer;
};

#endif // LAUNCHTASKCARD_H
