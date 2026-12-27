/**
 * 探针用 ThemeManager 桩：只提供卡片构建链真正引用到的接口，
 * 避免拉入 BackgroundManager / PluginManager 依赖链。
 */
#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QString>

class ThemeManager : public QObject
{
    Q_OBJECT
public:
    enum ThemeType { LightTheme, DarkTheme };

    static ThemeManager *instance()
    {
        static ThemeManager m;
        return &m;
    }

    QString currentThemeColor() const { return QStringLiteral("#2E7D32"); }
    ThemeType currentTheme() const
    {
        return qEnvironmentVariableIsSet("BB_PROBE_DARK") ? DarkTheme : LightTheme;
    }

signals:
    void themeChanged(ThemeType theme);
    void textBorderColorChanged(const QString &color);
};

#endif // THEMEMANAGER_H
