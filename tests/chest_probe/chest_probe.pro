# 投影预览「箱子渲染」验证探针：
# 用真实实例 jar 的箱子展开贴图渲染 箱子 / 陷阱箱 / 末影箱 / 双箱，输出截图与统计，
# 用于核对箱体朝向（facing 转向）、双箱左右半合缝、锁扣位置是否与原版一致。
# 用法：qmake chest_probe.pro && mingw32-make
#       release/chest_probe.exe <实例 versions/版本 目录> <输出目录>
QT       += core gui widgets opengl openglwidgets

CONFIG   += c++17 console
CONFIG   -= app_bundle
TEMPLATE  = app
TARGET    = chest_probe

INCLUDEPATH += $$PWD/../.. $$PWD/../../components

HEADERS += ../../components/VoxelViewWidget.h \
           ../../components/GlslCompat.h \
           ../../utils/Schematic/SchematicDocument.h \
           ../../utils/Schematic/InstanceTextureLoader.h \
           ../../utils/Schematic/BlockShapeLoader.h \
           ../../utils/Schematic/ChestModel.h \
           ../../utils/Schematic/InstanceEntityTextures.h \
           ../../utils/Schematic/EntityModelLoader.h

SOURCES += chest_probe.cpp \
           ../../components/VoxelViewWidget.cpp \
           ../../utils/Schematic/SchematicDocument.cpp \
           ../../utils/Schematic/InstanceTextureLoader.cpp \
           ../../utils/Schematic/BlockShapeLoader.cpp \
           ../../utils/Schematic/ChestModel.cpp \
           ../../utils/Schematic/InstanceEntityTextures.cpp \
           ../../utils/Schematic/EntityModelLoader.cpp \
           ../../utils/Schematic/NbtCodec.cpp \
           ../../utils/JarUtils.cpp
