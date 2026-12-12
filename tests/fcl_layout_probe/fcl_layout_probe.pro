QT += core
QT -= gui
CONFIG += console c++11
CONFIG -= app_bundle
TEMPLATE = app
TARGET = fcl_layout_probe

INCLUDEPATH += ../..

SOURCES += main.cpp \
    ../../utils/FclLayout.cpp

HEADERS += ../../utils/FclLayout.h
