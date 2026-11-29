# 万能拖识别探针：构造真实 zip / 版本 JSON 等文件，验证每种拖入内容的分类
# 用法：qmake universal_drop_probe.pro && mingw32-make && ./universal_drop_probe.exe
QT       += core gui

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE = app
TARGET    = universal_drop_probe

INCLUDEPATH += ../..

SOURCES += \
    universal_drop_probe.cpp \
    stubs.cpp \
    ../../utils/drop/UniversalDrop.cpp \
    ../../utils/FileImportRouter.cpp \
    ../../utils/modpack/ModpackDetector.cpp

HEADERS += \
    ../../utils/drop/UniversalDrop.h \
    ../../utils/FileImportRouter.h \
    ../../utils/modpack/ModpackDetector.h

LIBS += -lz
