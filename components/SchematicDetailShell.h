/**
 * @file   SchematicDetailShell.h
 * @brief  投影详情页骨架：与论坛投影帖详情页同一套结构与样式
 * @author BlockBox Team
 * @date   2026-12-11
 *
 * 「资源 > 投影」四个来源的详情页都用这一套骨架，样式与结构对齐方块盒子论坛的投影帖：
 *   - 页面：滚动区 + 内容宽度收在 1240 内居中，外边距 26/16/26/28，卡片间距 14；
 *   - 主题头：通栏一张头卡（forumHero），顶部一条品牌渐变，里面由页面填徽章 / 标题 / 信息；
 *   - 主体：左栏 320 宽（下载 / 数据，「forumPluginSection」小节），右栏放宽（展示图 / 详细介绍）；
 *   - 窄窗口（< 1080）两栏自动叠成一栏，左栏在上。
 */
#pragma once

#include <QWidget>

class QBoxLayout;
class QFrame;
class QHBoxLayout;
class QLabel;
class QResizeEvent;
class QScrollArea;
class QVBoxLayout;
class ForumHeroFrame;

class SchematicDetailShell : public QWidget
{
    Q_OBJECT

public:
    explicit SchematicDetailShell(QWidget *parent = nullptr);

    /** 加载中 / 出错的状态行（forumStatus，平时不占位） */
    QLabel *statusLabel() const { return m_statusLabel; }

    /** 主题头卡片与它的内容布局 */
    QFrame *heroCard() const;
    QVBoxLayout *heroBody() const { return m_heroBody; }
    /** 主题头里的一行徽章，返回已接到头卡上的布局 */
    QHBoxLayout *addHeroFlagsRow();

    /** 左栏：下载 / 数据，320 宽；窄窗口时叠到上面 */
    QVBoxLayout *railLayout() const { return m_railLayout; }
    /** 右栏：展示图 / 详细介绍 */
    QVBoxLayout *mainLayout() const { return m_mainLayout; }

    /** 左栏小节（标题样式与论坛下载卡一致），返回小节的布局容器卡片 */
    QFrame *addRailSection(const QString &title);
    /** 左栏小节里的键值行 */
    void addRailKeyValue(QFrame *section, const QString &key, const QString &value);
    /** 右栏小标题（论坛同款「详细信息」） */
    QLabel *addSectionTitle(const QString &text);
    /** 右栏正文卡（forumBodyCard），调用方自己往里加布局 */
    QFrame *addBodyCard();

    /** 清空主题头 / 左栏 / 右栏（换一份投影时重新渲染用） */
    void clearSections();

    void setHeroVisible(bool visible);
    void setStatus(const QString &text, bool error = false);
    void clearStatus();

    /** 窄窗口下是否是叠成一栏 */
    bool isStacked() const { return m_stacked; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void applyPageWidth();
    void applyLayoutMode();

    QScrollArea *m_scroll = nullptr;
    QWidget *m_content = nullptr;
    QVBoxLayout *m_pageLayout = nullptr;
    QLabel *m_statusLabel = nullptr;

    ForumHeroFrame *m_heroCard = nullptr;
    QVBoxLayout *m_heroBody = nullptr;

    QBoxLayout *m_bodyLayout = nullptr;
    QWidget *m_railHost = nullptr;
    QVBoxLayout *m_railLayout = nullptr;
    QWidget *m_mainHost = nullptr;
    QVBoxLayout *m_mainLayout = nullptr;

    bool m_stacked = false;
    int m_layoutMode = -1;
};
