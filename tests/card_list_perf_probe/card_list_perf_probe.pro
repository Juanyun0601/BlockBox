# 卡片列表性能探针：构建大量 MasonryContentCard，统计构建 / 整页绘制 / 连续滚动耗时。
# 用法：qmake card_list_perf_probe.pro && mingw32-make release && release/card_list_perf_probe.exe
QT       += core gui widgets svg network
CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE = app
TARGET   = card_list_perf_probe

# fake 目录在前：#include "utils/ThemeManager.h" 命中探针桩
INCLUDEPATH += $$PWD/fake $$PWD/../..

SOURCES += card_list_perf_probe.cpp \
           ../../components/MasonryContentCard.cpp \
           ../../components/CardActionBar.cpp \
           ../../components/CardMetaLabel.cpp \
           ../../layouts/MasonryLayout.cpp \
           ../../layouts/FlowLayout.cpp \
           ../../utils/GameEdition.cpp \
           ../../utils/IconHelper.cpp \
           ../../utils/ResourceMeta.cpp \
           ../../utils/SettingsManager.cpp \
           ../../platform.cpp

HEADERS += ../../components/MasonryContentCard.h \
           ../../components/CardActionBar.h \
           ../../components/CardMetaLabel.h \
           ../../layouts/MasonryLayout.h \
           ../../utils/IconHelper.h \
           ../../utils/ResourceMeta.h \
           ../../utils/SettingsManager.h \
           ../../platform.h \
           fake/utils/ThemeManager.h

RESOURCES += ../../resources.qrc ../../resources_data.qrc
