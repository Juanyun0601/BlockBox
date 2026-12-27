#ifndef SEARCHSUGGESTTYPES_H
#define SEARCHSUGGESTTYPES_H

#include <QString>

/**
 * @brief 搜索框「联想词」的一条候选
 *
 * text 与 display 分开：内置名称表里的条目（如 Jade / 玉）展示的是用户敲的那种
 * 语言，填进搜索框、交给下载源检索的也可能是同一个词——但两者仍分开存，
 * 方便以后做成「展示中文名、实际拿英文名去搜」这种更细的映射。
 */
struct SearchSuggestEntry
{
    QString text;      ///< 选中后填入搜索框的文本
    QString display;   ///< 列表里显示的主文本（空表示与 text 相同）
    QString hint;      ///< 右侧小字提示：最近搜索 / 当前列表 / 英文项目名…
    /**
     * 分组标题：非空时弹窗会在这一条前面插一条小标题（如「历史搜索」「猜你想搜」）。
     * 空字符串表示不分组；分组只影响显示，不影响键盘选择。
     */
    QString section;
};

#endif // SEARCHSUGGESTTYPES_H
