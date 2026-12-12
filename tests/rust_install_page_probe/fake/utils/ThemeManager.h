/**
 * @file   ThemeManager.h
 * @brief  探针用 ThemeManager 桩：只提供探针依赖链上引用到的接口
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 真实 ThemeManager 会拉起 BackgroundManager / PluginManager 两条依赖链，
 * 视觉探针只关心本页排版，用最小的桩替代，颜色由探针自己的调色板决定。
 */
#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QObject>
#include <QString>

class QApplication;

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

    static void setTheme(QApplication *app, ThemeType theme)
    {
        Q_UNUSED(app)
        s_dark = (theme == DarkTheme);
    }
    static void setTheme(QApplication *app, const QString &themeName)
    {
        Q_UNUSED(app)
        s_dark = (themeName == QLatin1String("dark"));
    }
    void loadTheme(ThemeType theme) { s_dark = (theme == DarkTheme); }
    QString currentThemeName() const { return s_dark ? QStringLiteral("dark") : QStringLiteral("light"); }

    static void setProbeDark(bool dark) { s_dark = dark; }

    ThemeType currentTheme() const { return s_dark ? DarkTheme : LightTheme; }

    QString currentThemeColor() const
    {
        return s_dark ? QStringLiteral("#4ADE80") : QStringLiteral("#2E7D32");
    }
    QString getThemeColorHover() const
    {
        return s_dark ? QStringLiteral("#86EFAC") : QStringLiteral("#256428");
    }
    QString currentTextColor() const
    {
        return s_dark ? QStringLiteral("#E5E7EB") : QStringLiteral("#1F2937");
    }
    QString currentTextBorderColor() const
    {
        return s_dark ? QStringLiteral("#333B4A") : QStringLiteral("#E5E7EB");
    }
    QString currentInfoAccentColor() const
    {
        return s_dark ? QStringLiteral("#60A5FA") : QStringLiteral("#2563EB");
    }
    QString getInfoColorHover() const { return currentInfoAccentColor(); }
    QString getInfoColorPressed() const
    {
        return s_dark ? QStringLiteral("#3B82F6") : QStringLiteral("#1D4ED8");
    }
    QString getInfoColorLight() const
    {
        return s_dark ? QStringLiteral("#1E2A3D") : QStringLiteral("#EFF6FF");
    }
    QString getInfoColorLightAccent() const
    {
        return s_dark ? QStringLiteral("#24344D") : QStringLiteral("#DBEAFE");
    }
    QString getInfoColorMediumAccent() const
    {
        return s_dark ? QStringLiteral("#60A5FA") : QStringLiteral("#1D4ED8");
    }

    static bool s_dark;

signals:
    void themeChanged();
    void textColorChanged(const QString &color);
    void textBorderColorChanged(const QString &color);
};

#endif // THEMEMANAGER_H
