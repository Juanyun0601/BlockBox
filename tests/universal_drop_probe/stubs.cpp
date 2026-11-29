// 探针用的替身：只满足 UniversalDrop 引用到的两个静态函数，
// 不把 UpdateChecker / QuickLaunchManager 整套依赖拖进探针。
#include "utils/UpdateChecker.h"
#include "utils/QuickLaunchManager.h"

#include <QFileInfo>

bool UpdateChecker::isUpdatePackageFile(const QString &filePath)
{
    const QFileInfo fi(filePath);
    const QString lower = fi.fileName().toLower();
    return lower.contains(QStringLiteral("blockbox"))
        && (lower.endsWith(QStringLiteral(".exe")) || lower.endsWith(QStringLiteral(".zip")));
}

bool QuickLaunchManager::parseQuickLaunchFile(const QString &filePath,
                                              Target *target, QString *errorMessage)
{
    Q_UNUSED(filePath);
    Q_UNUSED(target);
    if (errorMessage)
        *errorMessage = QStringLiteral("stub");
    return false;
}
