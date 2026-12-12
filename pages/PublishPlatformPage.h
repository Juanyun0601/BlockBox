/**
 * @file   PublishPlatformPage.h
 * @brief  发布平台页 —— 模组类显示「跳转 CurseForge / 跳转 Modrinth」，投影显示「方块盒子 / 拾木空间」
 * @author BlockBox Team
 * @date   2026-11-07
 *
 * 从发布资源页选择资源类型后进入（插件除外）。
 *   - 模组 / 整合包 / 资源包 / 光影 / 数据包 / 世界：方块盒子不托管文件，
 *     这里列出对应平台分类页，点击后用浏览器打开（世界在 Modrinth 没有分类，该入口置灰）。
 *   - 投影：方块盒子与拾木空间都能发，前者在启动器里直接进发布详情页，后者跳浏览器。
 */
#pragma once

#include <QWidget>

#include "components/PublishKit.h"

class QLabel;
class QVBoxLayout;
class FlowLayout;
class OutlinedLabel;

class PublishPlatformPage : public QWidget
{
    Q_OBJECT

public:
    explicit PublishPlatformPage(QWidget *parent = nullptr);

    /** 设置当前要发布的资源类型（刷新标题、平台入口与提示） */
    void setKind(PublishKit::ResourceKind kind);

    /** 当前选中的资源类型（方块盒子站内发布时用它决定发布详情页的分类） */
    PublishKit::ResourceKind kind() const { return m_kind; }

    /** Rust 版：Horizon 只认 Modrinth，平台列表里不再列 CurseForge */
    void setRustEdition(bool rust);

signals:
    /** 用户点了「在浏览器里发布」的平台入口（CurseForge / Modrinth / 拾木空间） */
    void jumpRequested(const QString &url);

    /** 用户选了在方块盒子里发布（投影 → 社区「投影分享」板块） */
    void composeRequested();

private:
    void buildUi();
    void rebuildPlatformCards();
    void rebuildTips();
    QWidget *buildTipsCard(QWidget *parent);

    PublishKit::ResourceKind m_kind = PublishKit::ResourceKind::Mod;
    bool m_rustEdition = false;
    OutlinedLabel *m_pageTitle = nullptr;
    OutlinedLabel *m_sectionTitle = nullptr;
    QLabel *m_subtitle = nullptr;
    QLabel *m_hint = nullptr;
    QWidget *m_cardsHost = nullptr;
    FlowLayout *m_cardsLayout = nullptr;
    QVBoxLayout *m_tipsLayout = nullptr;   ///< 只装提示条目；小标题固定不重建
};
