QT += core
QT -= gui
CONFIG += console c++17
CONFIG -= app_bundle
TEMPLATE = app
TARGET = harmony_java_probe_test

# 让 HarmonyJavaProbe.h 生效，并让 test 里的桩顶替鸿蒙实现
DEFINES += HARMONY_OS
INCLUDEPATH += ../..

SOURCES += main.cpp
