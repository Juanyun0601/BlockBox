# Rust 版「安装新实例」全流程探针：真实网络下载并核对磁盘结果
# 用法：qmake rust_install_flow_probe.pro && mingw32-make && ./release/rust_install_flow_probe.exe
QT       += core network concurrent svg widgets

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE = app
TARGET   = rust_install_flow_probe

INCLUDEPATH += $$PWD/../..

SOURCES += main.cpp \
           ../../platform.cpp \
           ../../utils/SettingsManager.cpp \
           ../../utils/DownloadTaskManager.cpp \
           ../../utils/DownloadUtils.cpp \
           ../../utils/ManifestCache.cpp \
           ../../utils/FileReuse.cpp \
           ../../utils/RuntimeArchive.cpp \
           ../../utils/VersionDownloader.cpp \
           ../../utils/net/Task.cpp \
           ../../utils/net/NetJob.cpp \
           ../../utils/net/Download.cpp \
           ../../utils/net/FileSink.cpp \
           ../../utils/net/MetaCacheSink.cpp \
           ../../utils/net/HttpMetaCache.cpp \
           ../../utils/plugin/PluginZip.cpp \
           ../../utils/horizon/HorizonPaths.cpp \
           ../../utils/horizon/HorizonCatalog.cpp \
           ../../utils/horizon/HorizonDownload.cpp \
           ../../utils/horizon/HorizonRuntimeService.cpp \
           ../../utils/horizon/HorizonGameInstaller.cpp \
           ../../utils/horizon/HorizonInstanceManager.cpp \
           ../../utils/horizon/HorizonSession.cpp \
           ../../utils/horizon/HorizonHealth.cpp \
           ../../utils/horizon/HorizonInstallFlow.cpp

HEADERS += ../../platform.h \
           ../../utils/SettingsManager.h \
           ../../utils/DownloadTaskManager.h \
           ../../utils/DownloadUtils.h \
           ../../utils/ManifestCache.h \
           ../../utils/FileReuse.h \
           ../../utils/RuntimeArchive.h \
           ../../utils/VersionDownloader.h \
           ../../utils/plugin/PluginZip.h \
           ../../utils/net/Task.h \
           ../../utils/net/NetAction.h \
           ../../utils/net/NetJob.h \
           ../../utils/net/Download.h \
           ../../utils/net/FileSink.h \
           ../../utils/net/MetaCacheSink.h \
           ../../utils/net/HttpMetaCache.h \
           ../../utils/net/Sink.h \
           ../../utils/net/Validator.h \
           ../../utils/net/ChecksumValidator.h \
           ../../utils/net/ByteArraySink.h \
           ../../utils/net/FileSystem.h \
           ../../utils/net/QObjectPtr.h \
           ../../utils/net/NetworkAccess.h \
           ../../utils/horizon/HorizonPaths.h \
           ../../utils/horizon/HorizonCatalog.h \
           ../../utils/horizon/HorizonDownload.h \
           ../../utils/horizon/HorizonRuntimeService.h \
           ../../utils/horizon/HorizonGameInstaller.h \
           ../../utils/horizon/HorizonInstanceManager.h \
           ../../utils/horizon/HorizonSession.h \
           ../../utils/horizon/HorizonHealth.h \
           ../../utils/horizon/HorizonInstallFlow.h

LIBS += -lz
