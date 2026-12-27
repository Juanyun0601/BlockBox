/**
 * @file   StarlingSkinsPage.h
 * @brief  安卓端内置 Rust 版（Starling/Sunrise）本地皮肤页
 * @author BlockBox Team
 * @date   2026-12-26
 *
 * 管理 engine 的本地衣柜（wardrobe）：导入 64×64 / 64×32 PNG、查看缩略图，
 * 以及为当前角色选择本地皮肤和手臂模型。云端皮肤仍由账号服务管理。
 */

#ifndef STARLINGSKINSPAGE_H
#define STARLINGSKINSPAGE_H

#include <QShowEvent>
#include <QWidget>

class QComboBox;
class QLabel;
class QVBoxLayout;

class StarlingSkinsPage : public QWidget
{
    Q_OBJECT

public:
    explicit StarlingSkinsPage(QWidget *parent = nullptr);

    void refresh();

protected:
    void showEvent(QShowEvent *event) override;

private:
    void rebuildList();
    void importSkin();
    void useSkin(const QString &id);

    QVBoxLayout *m_listLayout = nullptr;
    QComboBox *m_modelCombo = nullptr;
    QLabel *m_accountLabel = nullptr;
};

#endif // STARLINGSKINSPAGE_H
