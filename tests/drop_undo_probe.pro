# 万能拖撤销逻辑探针
# 用法：qmake drop_undo_probe.pro && mingw32-make && ./drop_undo_probe.exe
QT       += core

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE  = app
TARGET    = drop_undo_probe

INCLUDEPATH += ..

SOURCES += drop_undo_probe.cpp \
           ../utils/drop/DropUndo.cpp
