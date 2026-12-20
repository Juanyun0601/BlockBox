/**
 * @file   HorizonWebTranslate.h
 * @brief  方块盒子内置网页里的 Horizon 控件文字中文化脚本
 *
 * 只翻译 Horizon 网站里的按钮、导航、筛选和菜单等控件文字，正文保持原文。
 * 脚本只对 playhorizon.dev 生效；其它网站内嵌打开时保持原样。
 */
#pragma once

#include <QString>

/// 返回可注入内置网页的 JavaScript；脚本自带域名判断和重复注入保护。
QString horizonWebTranslateScript();
