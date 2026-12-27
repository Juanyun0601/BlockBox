# 搜索联想词数据源探针（不需要界面）：内置名称表联想 + 下载页候选合成 + 最近搜索落盘
# 用法：
#   cd tests
#   qmake search_suggest_probe.pro && mingw32-make release
#   release/search_suggest_probe.exe
QT       += core network

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE = app
TARGET   = search_suggest_probe

INCLUDEPATH += $$PWD/..

SOURCES += search_suggest_probe.cpp \
           ../utils/mod/SearchQueryResolver.cpp \
           ../utils/SearchSuggestSource.cpp \
           ../utils/SearchSuggestRemote.cpp \
           ../utils/SettingsManager.cpp \
           ../utils/GameEdition.cpp \
           ../platform.cpp

HEADERS += ../utils/mod/SearchQueryResolver.h \
           ../utils/SearchSuggestSource.h \
           ../utils/SearchSuggestRemote.h \
           ../utils/SearchSuggestTypes.h \
           ../utils/GameEdition.h \
           ../utils/SettingsManager.h

# 名称表（mcmod_names.json）在资源里，探针也要能读到
RESOURCES += ../resources_data.qrc
