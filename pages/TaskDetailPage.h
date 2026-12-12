/**
 * @file   TaskDetailPage.h
 * @brief  任务详情页面类声明（现代化重构版）
 * @author BlockBox Team
 * @date   2026-08-15
 */
#ifndef TASKDETAILPAGE_H
#define TASKDETAILPAGE_H

#include <QBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QList>
#include <QMap>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "components/TaskProgressWidgets.h"
#include "utils/DownloadTaskManager.h"

class QResizeEvent;

/**
 * @class TaskDetailPage
 * @brief 任务详情页（现代化布局）
 *
 * 布局自上而下：
 *  - 顶栏：返回按钮 + 标题 + 状态胶囊
 *  - 滚动区域（Hero 卡 / 进度卡(阶段步骤条+大进度条) / 文件清单 / 任务信息 / 任务日志 / 操作栏）
 *
 * 阶段步条与文案按任务类型切换：在线整合包走「下载压缩包 → 装本体 → 装加载器 →
 * 下模组 → 解压覆盖 → 完成」，不再是资源下载那两步。
 */
class TaskDetailPage : public QWidget
{
    Q_OBJECT

public:
    explicit TaskDetailPage(QWidget *parent = nullptr);
    ~TaskDetailPage();

    void setTaskId(const QString &taskId);

signals:
    void backToTaskListRequested();
    void taskCancelled(const QString &taskId);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onTaskProgressUpdated(const QString &taskId, double progress);
    void onTaskStatusChanged(const QString &taskId, DownloadTaskStatus status);
    void onTaskSpeedUpdated(const QString &taskId, qint64 speed);
    void onTaskStageChanged(const QString &taskId, DownloadStage stage, int stageProgress);
    void onTaskFileProgressUpdated(const QString &taskId, const QString &fileName,
                                   qint64 bytesReceived, qint64 bytesTotal);
    void onTaskRemoved(const QString &taskId);
    void onCancelButtonClicked();
    void onPauseButtonClicked();
    void onBackClicked();
    void onAnimationTick();

private:
    void initUI();
    void applyTaskTypeLayout();
    /// 整合包的阶段名：没加载器的包少一步，别让步条上挂一个永远不走的阶段
    QStringList modpackStageNames() const;
    /// 当前进度落在整合包流水线的第几步
    int modpackStepForPercent(double percent) const;
    QString currentStageLabel(int stepIndex) const;
    void updateDisplay();
    void updateButtons();
    void updateStatusPill();
    void updateThemeColors();
    /// 文件清单高度跟着行数走，超过上限就内部滚动，别把整页顶长
    void updateFileListHeight();
    /// Hero 卡按宽度换排法：宽窗口左右分栏，窄窗口上下堆叠，避免右侧被切掉
    void updateHeroLayout();
    void resetFileList();
    void upsertFileRow(const QString &fileName, qint64 received, qint64 total);
    void appendLog(const QString &text, const QString &color = QString());
    QWidget *createCard(QWidget *content, const QString &title, const QString &subtitle = QString(),
                        const QString &cardTitleObject = QStringLiteral("tdCardTitle"),
                        QLabel **subLabelOut = nullptr);
    QLabel *createStatTile(const QString &label, const QString &id);
    QLabel *createChip(const QString &text);
    void setPillState(const QString &state);
    static QString stageToString(DownloadStage stage);

    // 按任务类型渲染：阶段步条名称 / 标题动词 / 信息卡行名
    QStringList m_stageNames;
    QString m_typeLabel;
    int m_currentStepIndex = 0;
    bool m_modpackHasLoader = false;
    QString m_lastLoggedStep;
    QList<QLabel *> m_heroChips;
    QMap<QString, QLabel *> m_infoLabels;

    struct FileRow
    {
        QWidget *row = nullptr;
        QLabel *nameLabel = nullptr;
        QProgressBar *bar = nullptr;
        QLabel *stateLabel = nullptr;
        qint64 received = 0;
        qint64 total = 0;
    };

    QString m_taskId;
    DownloadTask m_currentTask;
    bool m_simulating;
    double m_animProgress;
    double m_animSpeed;
    int m_smoothEta;

    // 顶栏
    QPushButton *m_backButton;
    QLabel *m_pageTitleLabel;
    QLabel *m_statusPill;

    // Hero
    QLabel *m_heroTitleLabel;
    QLabel *m_heroSubLabel;
    QWidget *m_heroChipsRow;
    QHBoxLayout *m_heroChipsLayout;
    QLabel *m_statSpeed;
    QLabel *m_statSize;
    QLabel *m_statEta;
    QLabel *m_statThreads;
    QBoxLayout *m_heroLayout;
    QBoxLayout *m_heroRight;
    bool m_heroStacked = false;
    RingProgressWidget *m_ring;

    // 进度卡
    QLabel *m_stageChip;
    QLabel *m_stageCardSub;
    StageStepperWidget *m_stepper;
    QLabel *m_bigPctLabel;
    QProgressBar *m_bigBar;
    QLabel *m_footLeft;
    QLabel *m_footRight;
    SpeedChartWidget *m_speedChart;

    // 文件清单
    QLabel *m_fileCountChip;
    QLabel *m_filesCardSub;
    QScrollArea *m_fileScroll;
    QWidget *m_fileListContainer;
    QVBoxLayout *m_fileListLayout;
    QMap<QString, FileRow> m_fileRows;

    // 任务信息
    QGridLayout *m_infoGrid;
    QMap<QString, QLabel *> m_infoValues;

    // 日志
    QPlainTextEdit *m_logView;
    int m_logCount;

    // 操作栏
    QPushButton *m_pauseButton;
    QPushButton *m_cancelButton;
    QPushButton *m_restartButton;
    QLabel *m_actionTitle;
    QLabel *m_actionSub;

    QTimer m_animationTimer;
};

#endif // TASKDETAILPAGE_H
