# 「下载 FCL 布局」弹窗尺寸探针：手机横屏 / 竖屏铺满整屏、桌面尺寸不变
# 用法：qmake fcl_layout_dialog_probe.pro && mingw32-make && ./release/fcl_layout_dialog_probe.exe
QT       += core gui widgets svg network concurrent testlib

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE  = app
TARGET    = fcl_layout_dialog_probe

RESOURCES += ../style_probe.qrc

ROOT      = ../..

INCLUDEPATH += $$ROOT

SOURCES += fcl_layout_dialog_probe.cpp \
    $$ROOT/components/FclLayoutDownloadDialog.cpp \
    $$ROOT/components/AppDialogBase.cpp \
    $$ROOT/components/AppMessageBox.cpp \
    $$ROOT/utils/FclLayout.cpp \
    $$ROOT/utils/LanguageManager.cpp \
    $$ROOT/utils/ThemeManager.cpp \
    $$ROOT/utils/BackgroundManager.cpp \
    $$ROOT/utils/IconHelper.cpp \
    $$ROOT/utils/plugin/PluginManager.cpp \
    $$ROOT/utils/plugin/PluginZip.cpp

HEADERS += \
    $$ROOT/components/FclLayoutDownloadDialog.h \
    $$ROOT/components/AppDialogBase.h \
    $$ROOT/components/AppMessageBox.h \
    $$ROOT/utils/FclLayout.h \
    $$ROOT/utils/LanguageManager.h \
    $$ROOT/utils/ThemeManager.h \
    $$ROOT/utils/BackgroundManager.h \
    $$ROOT/utils/IconHelper.h \
    $$ROOT/utils/plugin/PluginManager.h

MOC_DIR     = .moc
OBJECTS_DIR = .obj
