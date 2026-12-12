# Rust 版「安装新实例」页视觉探针：渲染真实 RustEditionPage + 真实 style.qss
# 用法：qmake rust_install_page_probe.pro && mingw32-make && ./release/rust_install_page_probe.exe <输出目录>
QT       += core gui widgets svg network concurrent

CONFIG   += c++17 console
CONFIG   -= app_bundle

TEMPLATE = app
TARGET   = rust_install_page_probe

INCLUDEPATH += $$PWD/fake $$PWD/../..

SOURCES += main.cpp \
           stubs.cpp \
           ../../platform.cpp \
           ../../pages/RustEditionPage.cpp \
           ../../pages/settings/RustInstanceSettingsPage.cpp \
           ../../components/AppDialogBase.cpp \
           ../../components/AppInputDialog.cpp \
           ../../components/AppMessageBox.cpp \
           ../../components/CollapsibleSectionCard.cpp \
           ../../components/CustomCheckBox.cpp \
           ../../utils/IconHelper.cpp \
           ../../components/LaunchLogDialog.cpp \
           ../../components/NotificationCard.cpp \
           ../../components/NotificationManager.cpp \
           ../../utils/LanguageManager.cpp \
           ../../components/OutlinedLabel.cpp \
           ../../utils/DownloadTaskManager.cpp \
           ../../utils/DownloadUtils.cpp \
           ../../utils/FileReuse.cpp \
           ../../utils/ManifestCache.cpp \
           ../../utils/RuntimeArchive.cpp \
           ../../utils/SettingsManager.cpp \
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
           ../../utils/horizon/HorizonInstallFlow.cpp \
           ../../utils/horizon/HorizonAndroidApp.cpp

HEADERS += ../../platform.h \
           fake/utils/ThemeManager.h \
           ../../pages/RustEditionPage.h \
           ../../pages/settings/RustInstanceSettingsPage.h \
           ../../components/AppDialogBase.h \
           ../../components/AppInputDialog.h \
           ../../components/AppMessageBox.h \
           ../../components/CollapsibleSectionCard.h \
           ../../components/CustomCheckBox.h \
           ../../utils/IconHelper.h \
           ../../components/LaunchLogDialog.h \
           ../../components/NotificationCard.h \
           ../../components/NotificationManager.h \
           ../../utils/LanguageManager.h \
           ../../components/OutlinedLabel.h \
           ../../utils/DownloadTaskManager.h \
           ../../utils/FileReuse.h \
           ../../utils/ManifestCache.h \
           ../../utils/RuntimeArchive.h \
           ../../utils/SettingsManager.h \
           ../../utils/VersionDownloader.h \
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
           ../../utils/plugin/PluginZip.h \
           ../../utils/horizon/HorizonPaths.h \
           ../../utils/horizon/HorizonCatalog.h \
           ../../utils/horizon/HorizonDownload.h \
           ../../utils/horizon/HorizonRuntimeService.h \
           ../../utils/horizon/HorizonGameInstaller.h \
           ../../utils/horizon/HorizonInstanceManager.h \
           ../../utils/horizon/HorizonSession.h \
           ../../utils/horizon/HorizonHealth.h \
           ../../utils/horizon/HorizonInstallFlow.h \
           ../../utils/horizon/HorizonAndroidApp.h

RESOURCES += ../../resources_data.qrc ../../resources.qrc

LIBS += -lz
