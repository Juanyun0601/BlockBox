/**
 * @file   StarlingSettingsPage.h
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）设置页
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 直接读写内置引擎的 android-launcher.json：渲染器、渲染比例、界面缩放、
 * 横竖屏、输入方式、性能开关和资源下载源。设置由同一份引擎配置共享。
 */

#ifndef STARLINGSETTINGSPAGE_H
#define STARLINGSETTINGSPAGE_H

#include <QJsonObject>
#include <QPair>
#include <QString>
#include <QVector>
#include <QWidget>

class CustomCheckBox;
class QComboBox;
class QHBoxLayout;
class QLabel;
class QVBoxLayout;

class StarlingSettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit StarlingSettingsPage(QWidget *parent = nullptr);

    /** 重新读取 android-launcher.json 并刷新所有控件 */
    void refresh();

    /** 左侧子导航的搜索框过滤设置行 */
    Q_INVOKABLE void applyPageFilter(const QString &query);

signals:
    void settingChanged();

private:
    struct Row
    {
        QWidget *widget = nullptr;
        QString searchText;
    };

    QVBoxLayout *createCard(QVBoxLayout *parentLayout, const QString &title);
    QHBoxLayout *appendRow(QVBoxLayout *cardLayout, const QString &title,
                           const QString &desc, const QString &help = QString());
    QComboBox *makeCombo(QWidget *parent,
                         const QVector<QPair<QString, QString>> &items);
    CustomCheckBox *makeCheck(QWidget *parent);
    void bindCombo(QComboBox *combo, const QString &key, bool numeric = false);
    void bindCheck(CustomCheckBox *check, const QString &key);
    void save(const QJsonObject &patch);
    void setStatus(const QString &text, bool error = false);

    QVector<Row> m_rows;

    QComboBox *m_renderer = nullptr;
    QComboBox *m_renderScale = nullptr;
    QComboBox *m_uiScale = nullptr;
    QComboBox *m_orientation = nullptr;
    QComboBox *m_inputHost = nullptr;
    QComboBox *m_shaderSource = nullptr;
    QComboBox *m_modSource = nullptr;

    CustomCheckBox *m_keypadControls = nullptr;
    CustomCheckBox *m_disableLauncherAnimations = nullptr;
    CustomCheckBox *m_disableGameAnimations = nullptr;
    CustomCheckBox *m_superPerf = nullptr;
    CustomCheckBox *m_batteryPerf = nullptr;
    CustomCheckBox *m_maxFps = nullptr;
    CustomCheckBox *m_fastChunkUpload = nullptr;
    CustomCheckBox *m_leafCulling = nullptr;
    CustomCheckBox *m_recordPerformance = nullptr;
    CustomCheckBox *m_gpuProfile = nullptr;

    QLabel *m_status = nullptr;
};

#endif // STARLINGSETTINGSPAGE_H
