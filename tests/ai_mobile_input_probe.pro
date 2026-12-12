# 手机端 AI 助手页底部输入区视觉探针
# 用法：qmake ai_mobile_input_probe.pro && mingw32-make && ./ai_mobile_input_probe.exe
QT       += core gui widgets

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE  = app
TARGET    = ai_mobile_input_probe

SOURCES += ai_mobile_input_probe.cpp
