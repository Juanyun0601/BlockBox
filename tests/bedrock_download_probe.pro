QT += core network
QT -= gui

CONFIG += console c++17
CONFIG -= app_bundle

TEMPLATE = app
TARGET = bedrock_download_probe

INCLUDEPATH += ..

SOURCES += bedrock_download_probe.cpp \
           github_accelerator_stub.cpp \
           ../utils/MultiThreadDownloader.cpp \
           ../utils/bedrock/BedrockVersionService.cpp

HEADERS += ../utils/MultiThreadDownloader.h \
           ../utils/GithubAccelerator.h \
           ../utils/bedrock/BedrockVersionService.h
