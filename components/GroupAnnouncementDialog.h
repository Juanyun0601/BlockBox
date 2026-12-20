/**
 * @file   GroupAnnouncementDialog.h
 * @brief  群公告弹窗：群里所有人看公告，群主在这里写 / 改 / 清空
 * @author BlockBox Team
 * @date   2026-12-13
 *
 * 聊天页群会话头部的「群公告」按钮和消息区顶上的公告横条都打开这一个弹窗。
 * 群主进来是可编辑的多行输入（最多 300 字，实时字数），其他人是只读展示；
 * 保存后通过回调把服务端返回的最新群信息交给页面，横条和会话列表随之刷新。
 */
#pragma once

#include <QString>

#include <functional>

#include "AppDialogBase.h"
#include "utils/ForumChatService.h"

class QLabel;
class QPushButton;
class QTextEdit;

class GroupAnnouncementDialog : public AppDialogBase
{
    Q_OBJECT

public:
    /** 群公告最多多少字（与服务端校验保持一致） */
    static constexpr int kMaxLength = 300;

    /**
     * @brief 打开群公告弹窗
     * @param group   目标群（带当前公告内容与群主 id）
     * @param onSaved 群主保存成功后回调最新群信息（其他人只读，不会回调）
     * @return 是否保存过公告（只读关闭返回 false）
     */
    static bool edit(QWidget *parent, const ForumGroupInfo &group,
                     const std::function<void(const ForumGroupInfo &)> &onSaved);

private:
    explicit GroupAnnouncementDialog(QWidget *parent, const ForumGroupInfo &group);

    void initUI();
    void initStyle();
    /** 刷新字数与按钮可用状态 */
    void refreshState();
    /** 把输入框里的内容提交给服务端（空内容 = 清空公告） */
    void submit();

    ForumGroupInfo m_group;
    bool m_owner = false;      ///< 群主才能编辑
    bool m_saved = false;      ///< 保存成功过（edit 用它决定返回值）

    QLabel *m_subtitle = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QTextEdit *m_edit = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QPushButton *m_closeBtn = nullptr;
};
