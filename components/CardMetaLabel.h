/**
 * @file   CardMetaLabel.h
 * @brief  卡片信息标签：小图标 + 文字（无胶囊底色）
 *
 * 对齐参考样式：版本、加载器、下载量、更新时间、大小、来源这类信息直接用小图标加灰色文字排成一行，
 * 不再用带底色的圆角胶囊。标签仍是 QLabel，带 chipStyle="meta" 属性，
 * 列表卡片默认 objectName 为 "modChip"，瀑布流卡片用 makeMasonryChip 生成 "contentChip"，
 * 所以按标签文字查找 / 异步更新文字的旧代码不用改；只有外观变成图标 + 文字。
 *
 * 状态徽标（已禁用、可更新、运行中之类）不属于信息标签，继续用原来的胶囊样式。
 */
#ifndef CARDMETALABEL_H
#define CARDMETALABEL_H

#include <QLabel>
#include <QPixmap>
#include <QString>

namespace CardMetaIcons {

inline QString loader() { return QStringLiteral(":/Images/Icons/plugin.svg"); }
inline QString version() { return QStringLiteral(":/Images/Icons/nav_instance.svg"); }
inline QString category() { return QStringLiteral(":/Images/Icons/folder.svg"); }
inline QString time() { return QStringLiteral(":/Images/Icons/refresh.svg"); }
inline QString size() { return QStringLiteral(":/Images/Icons/size.svg"); }
inline QString download() { return QStringLiteral(":/Images/Icons/download.svg"); }
inline QString source() { return QStringLiteral(":/Images/Icons/globe.svg"); }
inline QString author() { return QStringLiteral(":/Images/Icons/nav_account.svg"); }
inline QString type() { return QStringLiteral(":/Images/Icons/list.svg"); }
inline QString world() { return QStringLiteral(":/Images/Icons/nav_worlds.svg"); }
inline QString format() { return QStringLiteral(":/Images/Icons/list.svg"); }
inline QString dimension() { return QStringLiteral(":/Images/Icons/size.svg"); }
inline QString link() { return QStringLiteral(":/Images/Icons/link.svg"); }

} // namespace CardMetaIcons

class CardMetaLabel : public QLabel
{
    Q_OBJECT

public:
    explicit CardMetaLabel(const QString &iconPath, const QString &text = QString(),
                           QWidget *parent = nullptr);

    /** 瀑布流卡片的信息标签（objectName 为 contentChip，沿用瀑布流卡片样式表命名） */
    static CardMetaLabel *makeMasonryChip(const QString &iconPath, const QString &text = QString(),
                                          QWidget *parent = nullptr);

    /** 换一个前置小图标（例如按内容类型切换图标） */
    void setIconPath(const QString &iconPath);
    QString iconPath() const { return m_iconPath; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void refreshIcon();

    QString m_iconPath;
    QPixmap m_pixmap;   ///< 缓存当前主题下的小图标，绘制时不再逐次向 QIcon 取图
    const int m_iconSize = 14;
    const int m_gap = 5;
};

#endif // CARDMETALABEL_H
