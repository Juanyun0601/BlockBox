/**
 * @file   CommandCategories.h
 * @brief  快捷指令分类映射与彩色徽章图标
 * @author BlockBox Team
 * @date   2026-11-29
 *
 * 内置指令数据库（command_database.json）的指令条目本身没有分类字段，
 * 这里用一张静态映射表给每条指令归入一个中文分类（传送 / 物品 / 实体…），
 * 并提供分类颜色与单字徽章图标，供实例助手「快捷指令」页的
 * 分类筛选条和候选列表图形化使用。
 */

#pragma once

#include <QColor>
#include <QIcon>
#include <QString>
#include <QStringList>

namespace CommandCategories {

/**
 * @brief 指令分类名（按筛选条显示顺序）
 * @return 全部分类列表，"其他" 固定排在最后
 */
QStringList allCategories();

/**
 * @brief 查询指令所属分类
 * @param englishName 英文指令名（如 "tp"，大小写不敏感）
 * @return 分类名（如 "传送"）；映射表未收录时返回 "其他"
 */
QString commandCategory(const QString &englishName);

/**
 * @brief 分类对应的主色（候选徽章、筛选条圆点共用）
 * @param category 分类名
 * @return 固定颜色；未知分类返回灰色
 */
QColor categoryColor(const QString &category);

/**
 * @brief 分类徽章上显示的单字（如 "传"、"物"；"其他" 显示省略号）
 * @param category 分类名
 */
QString categoryChar(const QString &category);

/**
 * @brief 参数类型对应的徽章颜色（selector/item/enum/pos…）
 * @param paramType 参数类型字符串（与 CommandInfo 参数的 type 字段一致）
 * @return 固定颜色；未知类型返回灰色
 */
QColor typeColor(const QString &paramType);

/**
 * @brief 参数类型徽章上显示的单字（如 "选"、"物"、"坐"）
 * @param paramType 参数类型字符串
 */
QString typeChar(const QString &paramType);

/**
 * @brief 生成圆角方形徽章图标（彩色底 + 白色单字）
 * @param text  徽章上的单个字符
 * @param color 底色
 * @param size  图标边长（像素）
 * @return 圆角徽章图标（QPixmapCache 缓存，重复调用开销极低）
 */
QIcon badgeIcon(const QString &text, const QColor &color, int size = 18);

} // namespace CommandCategories
