/**
 * @file   RustInstanceLogPage.h
 * @brief  Rust 版实例的日志与诊断页（版式对齐 Java 版 InstanceLogPage）
 * @author BlockBox Team
 * @date   2026-12-18
 */

#ifndef RUSTINSTANCELOGPAGE_H
#define RUSTINSTANCELOGPAGE_H

#include <QString>
#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QStackedWidget;
class QTabBar;
class QVBoxLayout;

class RustInstanceLogPage : public QWidget
{
    Q_OBJECT

public:
    explicit RustInstanceLogPage(QWidget *parent = nullptr);

    void setInstanceId(const QString &instanceId);
    QString instanceId() const { return m_instanceId; }
    void refresh();

    /** 实例助手小窗模式：缩小外边距（头部按钮已分两行排列，窄窗也能完整显示） */
    void setCompactMode(bool compact);

    /** 子导航搜索框分发：只显示包含关键词的日志行 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

private slots:
    void copyDiagnostics();
    void onTabChanged(int index);

private:
    QString readLogFile(const QString &path, int maxLines) const;
    void applyFilterToViews();
    void updateLineCount();

    QVBoxLayout *m_outerLayout = nullptr;
    bool m_compact = false;

    QString m_instanceId;
    QString m_filterQuery;
    QString m_gameLog;
    QString m_launchLog;

    QLabel *m_crashLabel = nullptr;
    QTabBar *m_tabBar = nullptr;
    QLabel *m_lineCountLabel = nullptr;
    QStackedWidget *m_stack = nullptr;
    QPlainTextEdit *m_gameLogView = nullptr;
    QPlainTextEdit *m_launchLogView = nullptr;
};

#endif // RUSTINSTANCELOGPAGE_H
