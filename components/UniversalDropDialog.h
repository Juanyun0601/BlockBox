/**
 * @file   UniversalDropDialog.h
 * @brief  万能拖确认弹窗：告诉用户「这些东西要装到哪」，再决定继续
 * @author BlockBox Team
 * @date   2026-11-28
 */
#ifndef UNIVERSALDROPDIALOG_H
#define UNIVERSALDROPDIALOG_H

#include "AppDialogBase.h"

#include <QList>
#include <QString>

class QLabel;
class QListWidget;
class QPushButton;
class QWidget;

/**
 * @brief 拖放确认弹窗
 *
 * 与 AppMessageBox 的区别：这里要把「一堆文件分别会变成什么、装到哪」
 * 一次列清楚，并且允许在弹窗里更换目标实例。
 */
class UniversalDropDialog : public AppDialogBase
{
    Q_OBJECT

public:
    /** 列表里的一行 */
    struct Row
    {
        QString title;   ///< 文件名 / 链接名
        QString detail;  ///< 类型与目标，例如「模组 → mods/」
    };

    /** 弹窗内容 */
    struct Request
    {
        QString title;                 ///< 标题，例如「安装到当前实例」
        QString summary;               ///< 说明，例如「当前实例：1.20.1-Fabric」
        QString primaryText;           ///< 主按钮文字
        QList<Row> rows;               ///< 待处理项
        QString instancePath;          ///< 目标实例（空 = 不显示实例行）
        bool allowChooseInstance = false; ///< 是否显示「更换实例」
        QString warning;               ///< 额外的风险说明（可空）
    };

    /**
     * @brief 弹出确认；用户点主按钮返回 true
     * @param instancePath 传入当前实例，用户更换后回写新实例（可为 nullptr）
     */
    static bool confirm(QWidget *parent, const Request &request,
                        QString *instancePath = nullptr);

private:
    explicit UniversalDropDialog(QWidget *parent, const Request &request);

    void initUI();
    void refreshInstanceLabel();
    void chooseInstance();

    Request m_request;
    QString m_instancePath;

    QLabel *m_instanceLabel = nullptr;
    QPushButton *m_changeInstanceBtn = nullptr;
    QListWidget *m_list = nullptr;
};

#endif // UNIVERSALDROPDIALOG_H
