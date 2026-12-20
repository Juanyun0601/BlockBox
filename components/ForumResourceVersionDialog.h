/**
 * @file   ForumResourceVersionDialog.h
 * @brief  「上传新版本」弹窗：选文件、填版本信息，把文件绑成作品的新版本
 * @author BlockBox Team
 * @date   2026-12-20
 *
 * 发布中心不再收集版本信息，作者发布作品之后可以在创作中心或资源详情页
 * 打开这个弹窗补版本：选好模组 / 资源包 / 光影包 / 数据包文件，填版本号、发布通道、
 * 支持的游戏版本与加载器、更新日志，上传成功后弹窗自动关闭。
 */

#pragma once

#include <QDialog>
#include <QStringList>

#include "utils/ForumContentService.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class ForumResourceVersionDialog : public QDialog
{
    Q_OBJECT

public:
    ForumResourceVersionDialog(const QString &kind, int resourceId, const QString &resourceName,
                               bool rustEdition, QWidget *parent = nullptr);

    /** 上传成功后的版本信息（取消 / 失败时为空） */
    ForumResourceVersionInfo uploadedVersion() const { return m_uploadedVersion; }

protected:
    /** 上传中不允许关闭弹窗，避免回调落到已经销毁的窗口上 */
    void reject() override;

private:
    void buildUi();
    void pickFile();
    void submit();
    void setBusy(bool busy);
    void setStatus(const QString &text, bool error = false);
    static QString kindLabel(const QString &kind);
    static QStringList splitList(const QString &text, int maxItems);

    QString m_kind;
    int m_resourceId = 0;
    QString m_resourceName;
    bool m_rustEdition = false;
    bool m_busy = false;
    QString m_filePath;
    ForumResourceVersionInfo m_uploadedVersion;

    QLabel *m_fileLabel = nullptr;
    QPushButton *m_pickButton = nullptr;
    QLineEdit *m_versionEdit = nullptr;
    QComboBox *m_releaseTypeCombo = nullptr;
    QLineEdit *m_gameVersionsEdit = nullptr;
    QWidget *m_loaderRow = nullptr;
    QLineEdit *m_loadersEdit = nullptr;
    QPlainTextEdit *m_changelogEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_submitButton = nullptr;
    QPushButton *m_cancelButton = nullptr;
};
