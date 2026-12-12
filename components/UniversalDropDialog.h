/**
 * @file   UniversalDropDialog.h
 * @brief  万能拖确认弹窗：一次把「这一堆东西会怎么处理」讲清楚，再决定继续
 * @author BlockBox Team
 * @date   2026-11-28
 */
#ifndef UNIVERSALDROPDIALOG_H
#define UNIVERSALDROPDIALOG_H

#include "AppDialogBase.h"

#include <QList>
#include <QString>

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;
class QWidget;

/**
 * @brief 拖放确认弹窗
 *
 * 与 AppMessageBox 的区别：这里要把「一堆文件分别会变成什么、装到哪」
 * 一次列清楚，并且允许在弹窗里更换目标实例。多种类型的拖入也会合并到这
 * 一个弹窗里，不再按类型连着弹好几个。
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
        /** 0 = 正常；1 = 有提醒（版本对不上、会覆盖同名文件）；2 = 做不了 */
        int severity = 0;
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
        QString hint;                  ///< 按钮上方的小字（可空）
        QString checkboxText;          ///< 勾选框文字（空 = 不显示）
        bool checkboxChecked = false;  ///< 勾选框初始状态
    };

    /**
     * @brief 弹出确认；用户点主按钮返回 true
     * @param instancePath   传入当前实例，用户更换后回写新实例（可为 nullptr）
     * @param checkboxChecked 回写勾选框状态（可为 nullptr）
     */
    static bool confirm(QWidget *parent, const Request &request,
                        QString *instancePath = nullptr,
                        bool *checkboxChecked = nullptr);

private:
    explicit UniversalDropDialog(QWidget *parent, const Request &request);

    void initUI();
    void refreshInstanceLabel();
    void chooseInstance();

    Request m_request;
    QString m_instancePath;
    bool m_checkboxChecked = false;

    QLabel *m_instanceLabel = nullptr;
    QPushButton *m_changeInstanceBtn = nullptr;
    QListWidget *m_list = nullptr;
    QCheckBox *m_checkbox = nullptr;
};

#endif // UNIVERSALDROPDIALOG_H
