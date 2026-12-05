# 文字描边 + 滚动 视觉探针
# 复现「启动游戏详情页」的启动日志控件（OutlinedTextEdit）在滚动之后的描边错位，
# 并程序化校验：滚到任意位置重新整幅重绘后，描边层必须与正文逐像素重合。
# 构建：qmake outline_scroll_probe.pro && mingw32-make && ./release/outline_scroll_probe.exe
QT       += core gui widgets

CONFIG   += c++17 console release
CONFIG   -= app_bundle debug_and_release

TEMPLATE  = app
TARGET    = outline_scroll_probe

# fake 目录在前，让 #include "utils/ThemeManager.h" 命中探针桩
INCLUDEPATH += $$PWD/fake $$PWD/../.. $$PWD/../../components

SOURCES += outline_scroll_probe.cpp \
           ../../components/OutlinedTextEdit.cpp \
           ../../components/TextOutlineLayer.cpp

HEADERS += ../../components/OutlinedTextEdit.h \
           ../../components/TextOutlineLayer.h \
           fake/utils/ThemeManager.h
