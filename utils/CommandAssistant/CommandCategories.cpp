/**
 * @file   CommandCategories.cpp
 * @brief  快捷指令分类映射与彩色徽章图标
 * @author BlockBox Team
 * @date   2026-11-29
 */

#include "CommandCategories.h"

#include <QApplication>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>

namespace {

// 分类显示顺序（"其他" 由 allCategories() 固定补在最后）
const QStringList kCategories = {
    QStringLiteral("传送"),
    QStringLiteral("物品"),
    QStringLiteral("实体"),
    QStringLiteral("状态效果"),
    QStringLiteral("世界方块"),
    QStringLiteral("天气时间"),
    QStringLiteral("消息互动"),
    QStringLiteral("游戏规则"),
    QStringLiteral("服务器"),
};

const QString kOtherCategory = QStringLiteral("其他");

// 指令英文名 → 分类。覆盖内置数据库中的全部指令，
// 未收录的指令包指令会落入 "其他"。
const QHash<QString, QString> &categoryMap()
{
    static const QHash<QString, QString> map = {
        // 传送
        {QStringLiteral("tp"), QStringLiteral("传送")},
        {QStringLiteral("teleport"), QStringLiteral("传送")},
        {QStringLiteral("spawn"), QStringLiteral("传送")},
        {QStringLiteral("home"), QStringLiteral("传送")},
        {QStringLiteral("sethome"), QStringLiteral("传送")},
        {QStringLiteral("tpa"), QStringLiteral("传送")},
        {QStringLiteral("tpaccept"), QStringLiteral("传送")},
        {QStringLiteral("tpahere"), QStringLiteral("传送")},
        {QStringLiteral("tpdeny"), QStringLiteral("传送")},
        {QStringLiteral("warp"), QStringLiteral("传送")},
        {QStringLiteral("setwarp"), QStringLiteral("传送")},
        {QStringLiteral("back"), QStringLiteral("传送")},
        {QStringLiteral("setworldspawn"), QStringLiteral("传送")},
        {QStringLiteral("spawnpoint"), QStringLiteral("传送")},
        {QStringLiteral("spreadplayers"), QStringLiteral("传送")},
        {QStringLiteral("locate"), QStringLiteral("传送")},
        {QStringLiteral("locatebiome"), QStringLiteral("传送")},
        {QStringLiteral("clearspawnpoint"), QStringLiteral("传送")},

        // 物品
        {QStringLiteral("give"), QStringLiteral("物品")},
        {QStringLiteral("clear"), QStringLiteral("物品")},
        {QStringLiteral("item"), QStringLiteral("物品")},
        {QStringLiteral("loot"), QStringLiteral("物品")},
        {QStringLiteral("replaceitem"), QStringLiteral("物品")},
        {QStringLiteral("recipe"), QStringLiteral("物品")},
        {QStringLiteral("kit"), QStringLiteral("物品")},
        {QStringLiteral("repair"), QStringLiteral("物品")},
        {QStringLiteral("hat"), QStringLiteral("物品")},

        // 实体
        {QStringLiteral("summon"), QStringLiteral("实体")},
        {QStringLiteral("kill"), QStringLiteral("实体")},
        {QStringLiteral("ride"), QStringLiteral("实体")},
        {QStringLiteral("damage"), QStringLiteral("实体")},
        {QStringLiteral("spectate"), QStringLiteral("实体")},
        {QStringLiteral("entitydata"), QStringLiteral("实体")},

        // 状态效果
        {QStringLiteral("effect"), QStringLiteral("状态效果")},
        {QStringLiteral("enchant"), QStringLiteral("状态效果")},
        {QStringLiteral("xp"), QStringLiteral("状态效果")},
        {QStringLiteral("experience"), QStringLiteral("状态效果")},
        {QStringLiteral("attribute"), QStringLiteral("状态效果")},
        {QStringLiteral("heal"), QStringLiteral("状态效果")},
        {QStringLiteral("feed"), QStringLiteral("状态效果")},
        {QStringLiteral("fly"), QStringLiteral("状态效果")},
        {QStringLiteral("god"), QStringLiteral("状态效果")},
        {QStringLiteral("suicide"), QStringLiteral("状态效果")},

        // 世界方块
        {QStringLiteral("setblock"), QStringLiteral("世界方块")},
        {QStringLiteral("fill"), QStringLiteral("世界方块")},
        {QStringLiteral("fillbiome"), QStringLiteral("世界方块")},
        {QStringLiteral("clone"), QStringLiteral("世界方块")},
        {QStringLiteral("place"), QStringLiteral("世界方块")},
        {QStringLiteral("particle"), QStringLiteral("世界方块")},
        {QStringLiteral("worldborder"), QStringLiteral("世界方块")},
        {QStringLiteral("seed"), QStringLiteral("世界方块")},
        {QStringLiteral("forceload"), QStringLiteral("世界方块")},
        {QStringLiteral("datapack"), QStringLiteral("世界方块")},
        {QStringLiteral("function"), QStringLiteral("世界方块")},
        {QStringLiteral("schedule"), QStringLiteral("世界方块")},
        {QStringLiteral("tick"), QStringLiteral("世界方块")},
        {QStringLiteral("random"), QStringLiteral("世界方块")},
        {QStringLiteral("return"), QStringLiteral("世界方块")},
        {QStringLiteral("blockdata"), QStringLiteral("世界方块")},
        {QStringLiteral("data"), QStringLiteral("世界方块")},

        // 天气时间
        {QStringLiteral("time"), QStringLiteral("天气时间")},
        {QStringLiteral("weather"), QStringLiteral("天气时间")},
        {QStringLiteral("toggledownfall"), QStringLiteral("天气时间")},

        // 消息互动
        {QStringLiteral("say"), QStringLiteral("消息互动")},
        {QStringLiteral("msg"), QStringLiteral("消息互动")},
        {QStringLiteral("tell"), QStringLiteral("消息互动")},
        {QStringLiteral("w"), QStringLiteral("消息互动")},
        {QStringLiteral("me"), QStringLiteral("消息互动")},
        {QStringLiteral("tellraw"), QStringLiteral("消息互动")},
        {QStringLiteral("title"), QStringLiteral("消息互动")},
        {QStringLiteral("teammsg"), QStringLiteral("消息互动")},
        {QStringLiteral("tm"), QStringLiteral("消息互动")},
        {QStringLiteral("announce"), QStringLiteral("消息互动")},
        {QStringLiteral("mail"), QStringLiteral("消息互动")},
        {QStringLiteral("playsound"), QStringLiteral("消息互动")},
        {QStringLiteral("stopsound"), QStringLiteral("消息互动")},

        // 游戏规则
        {QStringLiteral("gamemode"), QStringLiteral("游戏规则")},
        {QStringLiteral("defaultgamemode"), QStringLiteral("游戏规则")},
        {QStringLiteral("gamerule"), QStringLiteral("游戏规则")},
        {QStringLiteral("difficulty"), QStringLiteral("游戏规则")},
        {QStringLiteral("trigger"), QStringLiteral("游戏规则")},
        {QStringLiteral("scoreboard"), QStringLiteral("游戏规则")},
        {QStringLiteral("team"), QStringLiteral("游戏规则")},
        {QStringLiteral("tag"), QStringLiteral("游戏规则")},
        {QStringLiteral("bossbar"), QStringLiteral("游戏规则")},
        {QStringLiteral("advancement"), QStringLiteral("游戏规则")},
        {QStringLiteral("achievement"), QStringLiteral("游戏规则")},
        {QStringLiteral("stats"), QStringLiteral("游戏规则")},

        // 服务器
        {QStringLiteral("op"), QStringLiteral("服务器")},
        {QStringLiteral("deop"), QStringLiteral("服务器")},
        {QStringLiteral("kick"), QStringLiteral("服务器")},
        {QStringLiteral("ban"), QStringLiteral("服务器")},
        {QStringLiteral("ban-ip"), QStringLiteral("服务器")},
        {QStringLiteral("pardon"), QStringLiteral("服务器")},
        {QStringLiteral("pardon-ip"), QStringLiteral("服务器")},
        {QStringLiteral("banlist"), QStringLiteral("服务器")},
        {QStringLiteral("whitelist"), QStringLiteral("服务器")},
        {QStringLiteral("save-all"), QStringLiteral("服务器")},
        {QStringLiteral("save-on"), QStringLiteral("服务器")},
        {QStringLiteral("save-off"), QStringLiteral("服务器")},
        {QStringLiteral("stop"), QStringLiteral("服务器")},
        {QStringLiteral("reload"), QStringLiteral("服务器")},
        {QStringLiteral("setidletimeout"), QStringLiteral("服务器")},
        {QStringLiteral("perf"), QStringLiteral("服务器")},
        {QStringLiteral("jfr"), QStringLiteral("服务器")},
        {QStringLiteral("debug"), QStringLiteral("服务器")},
        {QStringLiteral("publish"), QStringLiteral("服务器")},
        {QStringLiteral("transfer"), QStringLiteral("服务器")},
        {QStringLiteral("testfor"), QStringLiteral("服务器")},
        {QStringLiteral("testforblock"), QStringLiteral("服务器")},
        {QStringLiteral("testforblocks"), QStringLiteral("服务器")},
    };
    return map;
}

} // namespace

namespace CommandCategories {

QStringList allCategories()
{
    QStringList result = kCategories;
    result.append(kOtherCategory);
    return result;
}

QString commandCategory(const QString &englishName)
{
    return categoryMap().value(englishName.toLower(), kOtherCategory);
}

QColor categoryColor(const QString &category)
{
    // 与首页性能卡（CPU 绿 / GPU 紫 / 内存蓝）同源的扁平配色
    if (category == QStringLiteral("传送"))     return QColor(0x21, 0x96, 0xF3); // 蓝
    if (category == QStringLiteral("物品"))     return QColor(0x4C, 0xAF, 0x50); // 绿
    if (category == QStringLiteral("实体"))     return QColor(0x9C, 0x27, 0xB0); // 紫
    if (category == QStringLiteral("状态效果")) return QColor(0xE9, 0x1E, 0x63); // 粉
    if (category == QStringLiteral("世界方块")) return QColor(0xFF, 0x98, 0x00); // 橙
    if (category == QStringLiteral("天气时间")) return QColor(0x00, 0xBC, 0xD4); // 青
    if (category == QStringLiteral("消息互动")) return QColor(0x3F, 0x51, 0xB5); // 靛
    if (category == QStringLiteral("游戏规则")) return QColor(0xF4, 0x43, 0x36); // 红
    if (category == QStringLiteral("服务器"))   return QColor(0x60, 0x7D, 0x8B); // 灰蓝
    return QColor(0x9E, 0x9E, 0x9E);                                             // 其他 = 灰
}

QString categoryChar(const QString &category)
{
    if (category == QStringLiteral("传送"))     return QStringLiteral("传");
    if (category == QStringLiteral("物品"))     return QStringLiteral("物");
    if (category == QStringLiteral("实体"))     return QStringLiteral("实");
    if (category == QStringLiteral("状态效果")) return QStringLiteral("效");
    if (category == QStringLiteral("世界方块")) return QStringLiteral("世");
    if (category == QStringLiteral("天气时间")) return QStringLiteral("天");
    if (category == QStringLiteral("消息互动")) return QStringLiteral("消");
    if (category == QStringLiteral("游戏规则")) return QStringLiteral("规");
    if (category == QStringLiteral("服务器"))   return QStringLiteral("服");
    return QStringLiteral("…");
}

QColor typeColor(const QString &paramType)
{
    if (paramType == QStringLiteral("selector")) return QColor(0x21, 0x96, 0xF3); // 蓝
    if (paramType == QStringLiteral("item"))     return QColor(0x4C, 0xAF, 0x50); // 绿
    if (paramType == QStringLiteral("entity"))   return QColor(0x9C, 0x27, 0xB0); // 紫
    if (paramType == QStringLiteral("effect"))   return QColor(0xE9, 0x1E, 0x63); // 粉
    if (paramType == QStringLiteral("enchant"))  return QColor(0x00, 0x96, 0x88); // 青绿
    if (paramType == QStringLiteral("enum"))     return QColor(0x60, 0x7D, 0x8B); // 灰蓝
    if (paramType == QStringLiteral("int") || paramType == QStringLiteral("float"))
        return QColor(0xFF, 0x98, 0x00);                                          // 橙
    if (paramType == QStringLiteral("pos"))      return QColor(0x00, 0xBC, 0xD4); // 青
    if (paramType == QStringLiteral("block"))    return QColor(0x79, 0x55, 0x48); // 棕
    return QColor(0x9E, 0x9E, 0x9E);                                              // 其余 = 灰
}

QString typeChar(const QString &paramType)
{
    if (paramType == QStringLiteral("selector")) return QStringLiteral("选");
    if (paramType == QStringLiteral("item"))     return QStringLiteral("物");
    if (paramType == QStringLiteral("entity"))   return QStringLiteral("实");
    if (paramType == QStringLiteral("effect"))   return QStringLiteral("效");
    if (paramType == QStringLiteral("enchant"))  return QStringLiteral("附");
    if (paramType == QStringLiteral("enum"))     return QStringLiteral("值");
    if (paramType == QStringLiteral("int") || paramType == QStringLiteral("float"))
        return QStringLiteral("数");
    if (paramType == QStringLiteral("pos"))      return QStringLiteral("坐");
    if (paramType == QStringLiteral("block"))    return QStringLiteral("块");
    if (paramType == QStringLiteral("nbt"))      return QStringLiteral("N");
    return QStringLiteral("文");
}

QIcon badgeIcon(const QString &text, const QColor &color, int size)
{
    const QString cacheKey = QStringLiteral("cmdcat:%1:%2:%3")
                                 .arg(text, color.name(QColor::HexRgb)).arg(size);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached)) {
        return QIcon(cached);
    }

    const qreal dpr = qApp ? qApp->devicePixelRatio() : 1.0;
    QPixmap px(size * int(dpr), size * int(dpr));
    px.setDevicePixelRatio(dpr);
    px.fill(Qt::transparent);

    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);

    // 圆角方形底（半径约 1/4 边长，观感与小圆片标签一致）
    QPainterPath path;
    path.addRoundedRect(QRectF(0.5, 0.5, size - 1.0, size - 1.0), size / 4.0, size / 4.0);
    p.fillPath(path, color);

    // 白色单字居中
    QFont f = p.font();
    f.setPixelSize(qMax(9, int(size * 0.56)));
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(px.rect(), Qt::AlignCenter, text);
    p.end();

    QPixmapCache::insert(cacheKey, px);
    return QIcon(px);
}

} // namespace CommandCategories
