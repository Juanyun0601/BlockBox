# AI 回答 Markdown 渲染性能探针
# 用法：qmake ai_markdown_perf_probe.pro && mingw32-make && ./ai_markdown_perf_probe.exe [倍数...]
# 样本：同目录 sample_reply.md（一份真实结构的 AI 技术回答）
QT       += core gui widgets

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE  = app
TARGET    = ai_markdown_perf_probe

# fake 目录在前，让 #include "utils/ThemeManager.h" 命中探针桩
INCLUDEPATH += $$PWD/fake $$PWD/../.. $$PWD/../../components
DEPENDPATH  += $$PWD/../.. $$PWD/../../components

SOURCES += ai_markdown_perf_probe.cpp \
           ../../utils/AiMarkdownStyle.cpp \
           ../../components/MarkdownOutlinedLabel.cpp \
           ../../components/TextOutlineLayer.cpp

HEADERS += ../../utils/AiMarkdownStyle.h \
           ../../components/MarkdownOutlinedLabel.h \
           ../../components/TextOutlineLayer.h \
           fake/utils/ThemeManager.h
