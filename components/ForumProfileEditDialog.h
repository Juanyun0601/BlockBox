/**
 * @file   ForumProfileEditDialog.h
 * @brief  编辑资料弹窗：账户管理页点「编辑资料」弹出的居中卡片
 * @author BlockBox Team
 * @date   2026-11-28
 *
 * 在弹窗里改头像、昵称、邮箱和个人简介，保存走论坛 /api/me，
 * 成功后自动关掉（「个人资料已保存」的提示由页面统一弹）；
 * 失败时弹窗留在原地，把原因写在卡片底部。
 */
#pragma once

#include "AppDialogBase.h"

class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QPlainTextEdit;
class QPushButton;

class ForumAccountService;

/** 账户管理页「编辑资料」弹窗：头像 + 昵称 / 邮箱 / 简介，居中卡片 */
class ForumProfileEditDialog : public AppDialogBase
{
    Q_OBJECT

public:
    /** 未登录时直接不弹，所以调用方不用先判断登录状态 */
    static void showDialog(QWidget *parent, ForumAccountService *service);

private:
    ForumProfileEditDialog(ForumAccountService *service, QWidget *parent);

    void buildUi();
    void applyStyle();
    /** 按当前账号画头像：有站内头像就下载，否则画首字母头像 */
    void refreshAvatar();
    void pickAvatar();
    void save();

    ForumAccountService *m_service = nullptr;
    /** 拉站内头像预览用的小型网络访问器，随弹窗生灭 */
    QNetworkAccessManager *m_network = nullptr;
    /** 按下「保存资料」后置位：requestSucceeded / requestFailed 只在这时归到本弹窗头上 */
    bool m_pendingSave = false;

    QLabel *m_avatarLabel = nullptr;
    QPushButton *m_changeAvatarButton = nullptr;
    QPushButton *m_removeAvatarButton = nullptr;
    QLineEdit *m_displayNameEdit = nullptr;
    QLineEdit *m_emailEdit = nullptr;
    QPlainTextEdit *m_bioEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_saveButton = nullptr;
};
