/**
 * @file   ContentCartDialog.h
 * @brief  在线资源购物车弹窗：勾选若干资源后批量下载
 * @author BlockBox Team
 * @date   2026-12-05
 *
 * 从账户页 / 资源列表页的「购物车」打开。每一行都带复选框，
 * 默认全选；点「批量下载」后由主窗口按当前实例逐个走一键下载流程。
 */
#pragma once

#include <QList>
#include <QString>

#include "AppDialogBase.h"
#include "utils/CartManager.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QNetworkAccessManager;

class ContentCartDialog : public AppDialogBase
{
    Q_OBJECT

public:
    explicit ContentCartDialog(QWidget *parent = nullptr);

    /** 用户勾选并确认要批量下载的资源（按购物车顺序） */
    QList<CartItem> selectedItems() const;

private:
    void buildUi();
    void rebuildRows();
    void removeRowAt(int index);
    void updateSelectionSummary();
    void setAllChecked(bool checked);
    QWidget *createItemRow(const CartItem &item, int index);
    void refreshEmptyState();

    QNetworkAccessManager *m_networkManager = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_rowContainer = nullptr;
    QVBoxLayout *m_rowLayout = nullptr;
    QCheckBox *m_selectAll = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QLabel *m_emptyHint = nullptr;
    QPushButton *m_clearBtn = nullptr;
    QPushButton *m_downloadBtn = nullptr;

    QList<CartItem> m_items;
    QList<QCheckBox *> m_rowChecks;
    QList<QWidget *> m_rowWidgets;
    QList<QPushButton *> m_rowRemoveButtons;
};
