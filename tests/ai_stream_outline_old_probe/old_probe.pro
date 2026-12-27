# 旧版 OutlinedTextEdit 基线探针（优化前对照，仅用于测速）
QT       += core gui widgets
CONFIG   += c++17 console
CONFIG   -= app_bundle
TEMPLATE  = app
TARGET    = old_probe

INCLUDEPATH += $$PWD/old $$PWD/../outline_redo_probe/fake $$PWD/../.. $$PWD/../../components
DEPENDPATH  += $$PWD/../.. $$PWD/../../components

SOURCES += old_probe.cpp \
           old/OutlinedTextEdit.cpp \
           ../../components/TextOutlineLayer.cpp

HEADERS += old/OutlinedTextEdit.h \
           ../../components/TextOutlineLayer.h \
           ../outline_redo_probe/fake/utils/ThemeManager.h
