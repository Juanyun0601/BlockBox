/**
 * @file   RustInstanceAssistantHomePage.h
 * @brief  Rust 版实例助手 - 首页（实例状态、启动、统计与快捷操作）
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 给 450px 宽的实例助手小窗用：只摆当前实例最关键的信息，
 * 启动 / 停止、存档与资源、日志诊断、实例设置都能一步点到。
 */

#ifndef RUSTINSTANCEASSISTANTHOMEPAGE_H
#define RUSTINSTANCEASSISTANTHOMEPAGE_H

#include <QFutureWatcher>
#include <QString>
#include <QWidget>

class QColor;
class QLabel;
class QPushButton;
class QShowEvent;

class RustInstanceAssistantHomePage : public QWidget
{
    Q_OBJECT

public:
    explicit RustInstanceAssistantHomePage(QWidget *parent = nullptr);

    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }

public slots:
    /** 重新读取实例信息、统计与启动状态 */
    void refresh();

signals:
    /** 请求启动当前实例（主窗口统一走体检 + 启动流程） */
    void launchRequested(const QString &instanceId);
    /** 请求切到内容页并定位到某类资源（取 RustInstanceAssistantContentPage::Kind） */
    void contentRequested(int kind);
    void logsRequested();
    void settingsRequested();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void initUI();
    void applyThemeStyles();
    QWidget *createStatCell(const QString &title, QLabel *&valueLabel);
    void refreshInfo();
    void refreshStats();
    void refreshOptions();
    void updateLaunchButton();
    bool isRunning() const;
    QString stateText(QColor *colorOut) const;
    void startSizeCalculation();
    void onSizeCalculated();
    void createDesktopShortcut();
    void openInstanceFolder();

    QString m_instanceId;

    QLabel *m_iconLabel = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_metaLabel = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLabel *m_lastPlayedLabel = nullptr;
    QPushButton *m_launchBtn = nullptr;
    QLabel *m_crashLabel = nullptr;
    QLabel *m_optionLabel = nullptr;

    QLabel *m_worldsValue = nullptr;
    QLabel *m_modsValue = nullptr;
    QLabel *m_resourcePacksValue = nullptr;
    QLabel *m_shaderPacksValue = nullptr;
    QLabel *m_dataPacksValue = nullptr;
    QLabel *m_sizeValue = nullptr;

    QFutureWatcher<qint64> m_sizeWatcher;
    QString m_sizeTargetId;
};

#endif // RUSTINSTANCEASSISTANTHOMEPAGE_H
