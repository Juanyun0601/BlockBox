QT += core network
QT -= gui

CONFIG += console c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = bedrock_install_probe

INCLUDEPATH += ..

SOURCES += bedrock_install_probe.cpp \
           ../utils/bedrock/BedrockVersionService.cpp

HEADERS += ../utils/bedrock/BedrockVersionService.h
