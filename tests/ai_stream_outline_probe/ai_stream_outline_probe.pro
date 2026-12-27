# AI 助手流式描边性能探针
QT       += core gui widgets
CONFIG   += c++17 console
CONFIG   -= app_bundle
TEMPLATE  = app
TARGET    = ai_stream_outline_probe

INCLUDEPATH += $$PWD/../outline_redo_probe/fake $$PWD/../.. $$PWD/../../components
DEPENDPATH  += $$PWD/../.. $$PWD/../../components

SOURCES += ai_stream_outline_probe.cpp \
           ../../components/OutlinedTextEdit.cpp \
           ../../components/TextOutlineLayer.cpp

HEADERS += ../../components/OutlinedTextEdit.h \
           ../../components/TextOutlineLayer.h \
           ../outline_redo_probe/fake/utils/ThemeManager.h
