/**
 * 探针用 ThemeManager 桩：只提供 MarkdownOutlinedLabel 真正引用到的接口，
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
    QString currentTextBorderColor() const { return QStringLiteral("#e8e8e8"); }
    ThemeType currentTheme() const { return LightTheme; }

signals:
    void textBorderColorChanged(const QString &color);
};

#endif // THEMEMANAGER_H
