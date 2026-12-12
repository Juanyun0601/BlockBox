/**
 * @file   stubs.cpp
 * @brief  探针替身：只补几个「不在本页依赖链上」的静态符号，避免拉入整条界面依赖
 * @author BlockBox Team
 * @date   2026-12-11
 */
#include <QString>
#include <QTextDocument>
#include <QWidget>

#include "components/NetworkCheckDialog.h"
#include "pages/LaunchDetailsPage.h"
#include "utils/AndroidBridge.h"

QString LaunchDetailsPage::formatLogMessage(const QString &message)
{
    return message;
}

void LaunchDetailsPage::applyLogStyleSheet(QTextDocument *document)
{
    Q_UNUSED(document)
}

void NetworkCheckDialog::runCheck(QWidget *parent)
{
    Q_UNUSED(parent)
}

// 桌面探针：安卓相关调用一律当成「不支持」
namespace AndroidBridge {

bool installApk(const QString &apkPath)
{
    Q_UNUSED(apkPath)
    return false;
}

bool shareFile(const QString &filePath, const QString &mimeType)
{
    Q_UNUSED(filePath)
    Q_UNUSED(mimeType)
    return false;
}

bool isAndroidRuntime()
{
    return false;
}

} // namespace AndroidBridge
