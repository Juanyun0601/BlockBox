/**
 * @file   StarlingResourcesPage.h
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）版本与资源页
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 显示随方块盒子内置的引擎版本、26.3 官方/准备资源的路径和状态，
 * 并打开内置启动器完成资源准备。
 */

#ifndef STARLINGRESOURCESPAGE_H
#define STARLINGRESOURCESPAGE_H

#include <QFutureWatcher>
#include <QPair>
#include <QShowEvent>
#include <QWidget>

class QLabel;
class QPushButton;

class StarlingResourcesPage : public QWidget
{
    Q_OBJECT

public:
    explicit StarlingResourcesPage(QWidget *parent = nullptr);

    void refresh();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void startSizeCalculation();

    QLabel *m_versionLabel = nullptr;
    QLabel *m_packageLabel = nullptr;
    QLabel *m_abiLabel = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLabel *m_manifestLabel = nullptr;
    QLabel *m_resourcesPath = nullptr;
    QLabel *m_minecraftPath = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QPushButton *m_prepareBtn = nullptr;

    QFutureWatcher<QPair<qint64, qint64>> m_sizeWatcher;
};

#endif // STARLINGRESOURCESPAGE_H
