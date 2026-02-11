# 统一输出路径设置
win32 {
    CONFIG(debug,debug|release) {
        DESTDIR = $$PWD/../../bin/debug
        OBJECTS_DIR = $$PWD/build/debug/obj
        # 优先使用 third_party/other 目录下的库
        QMAKE_LIBDIR += $$PWD/../../third_party/other/debug
        QMAKE_LIBDIR += $$PWD/../../bin/debug
        LIBS += -L$$PWD/../../third_party/other/debug
        LIBS += -L$$PWD/../../bin/debug
    }
    else {
        DESTDIR = $$PWD/../../bin/release
        OBJECTS_DIR = $$PWD/build/release/obj
        # 优先使用 third_party/other 目录下的库
        QMAKE_LIBDIR += $$PWD/../../third_party/other/release
        QMAKE_LIBDIR += $$PWD/../../bin/release
        LIBS += -L$$PWD/../../third_party/other/release
        LIBS += -L$$PWD/../../bin/release
    }
}
# 加载Qt官方模块
QT += qml quick core network widgets gui sql concurrent
QT -= gui
QT += core
QT += widgets

# 打印一条当前工程路径的消息
message(Current Path: $$PWD)

TEMPLATE = lib
DEFINES += BASESTRUCT_LIBRARY

CONFIG += c++17
CONFIG += console

# 包含 glog 增强日志系统
include(../../third_party/glog/glog.pri)

INCLUDEPATH += $$PWD/Include


# 解决使用VS编译代码的时候，汉字编码出现乱码的问题
win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
    # 添加 /FS 标志以支持多个编译器进程同时写入 PDB 文件
    QMAKE_CXXFLAGS += /FS
    QMAKE_CXXFLAGS += /std:c++17
    # 添加崩溃日志的库
    LIBS += -lDbgHelp
    QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
    QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO
}


# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    BaseStruct.cpp \
    Source/DataBasic/BoardLibrary.cpp \
    Source/DataBasic/CLayer.cpp \
    Source/DataBasic/ImageProvider.cpp \
    Source/DataBasic/NestResult.cpp \
    Source/DataBasic/PartsLibrary.cpp \
    Source/DataBasic/CadMath.cpp \
    Source/DataBasic/CCurve.cpp \
    Source/DataBasic/CDraw.cpp \
    Source/DataBasic/CGroup.cpp \
    Source/DataBasic/CLineEx.cpp \
    Source/DataBasic/CPiece.cpp \
    Source/DataBasic/CRectEx.cpp \
    Source/DataBasic/CSortFunc.cpp \
    Source/DataBasic/ColorInit.cpp \
    Source/DataBasic/CommonHeader.cpp \
    Source/DataBasic/ElementArc.cpp \
    Source/DataBasic/ElementBase.cpp \
    Source/DataBasic/ElementBezier.cpp \
    Source/DataBasic/ElementCircle.cpp \
    Source/DataBasic/ElementEllipse.cpp \
    Source/DataBasic/ElementImage.cpp \
    Source/DataBasic/ElementPoint.cpp \
    Source/DataBasic/ElementPolyline.cpp \
    Source/DataBasic/ElementSpline.cpp \
    Source/DataBasic/ElementText.cpp \
    Source/DataBasic/FiberLaserTech.cpp \
    Source/DataBasic/LayerInfo.cpp \
    Source/DataBasic/TemplateLibrary.cpp \
    Source/DataBasic/global.cpp \
    Source/DataBasic/BaseGeoUtil.cpp \
    Source/SPLineSrc/CBSpline_1.cpp \
    Source/SPLineSrc/parson.cpp \
    Source/SPLineSrc/tinyspline.cpp \
    Source/SPLineSrc/tinysplinecxx.cpp \
    Source/LightDB/MxElementId.cpp \
    Source/LightDB/MxElement.cpp \
    Source/LightDB/MxDatabase.cpp \
    Source/LightDB/MxElementTable.cpp \
    Source/LightDB/MxElementRec.cpp \
    Source/LightDB/MxElemIdManager.cpp

HEADERS += \
    Include/DataBasic/BoardLibrary.h \
    Include/DataBasic/CLayer.h \
    Include/DataBasic/CadMath.h \
    Include/DataBasic/CCurve.h \
    Include/DataBasic/CDraw.h \
    Include/DataBasic/CGroup.h \
    Include/DataBasic/CLineEx.h \
    Include/DataBasic/CPiece.h \
    Include/DataBasic/CRectEx.h \
    Include/DataBasic/CSortFunc.h \
    Include/DataBasic/ColorInit.h \
    Include/DataBasic/CommonHeader.h \
    Include/DataBasic/ElementArc.h \
    Include/DataBasic/ElementBase.h \
    Include/DataBasic/ElementBezier.h \
    Include/DataBasic/ElementCircle.h \
    Include/DataBasic/ElementEllipse.h \
    Include/DataBasic/ElementImage.h \
    Include/DataBasic/ElementPoint.h \
    Include/DataBasic/ElementPolyline.h \
    Include/DataBasic/ElementSpline.h \
    Include/DataBasic/ElementText.h \
    Include/DataBasic/FiberLaserTech.h \
    Include/DataBasic/ImageProvider.h \
    Include/DataBasic/LayerInfo.h \
    Include/DataBasic/NestResult.h \
    Include/DataBasic/PartsLibrary.h \
    Include/DataBasic/TemplateLibrary.h \
    Include/DataBasic/global.h \
    Include/DataBasic/BaseGeoUtil.h \
    Include/SPLineSrc/CBSpline_1.h \
    Include/SPLineSrc/parson.h \
    Include/SPLineSrc/tinyspline.h \
    Include/SPLineSrc/tinysplinecxx.h \
    Include/LightDB/MxElementId.h \
    Include/LightDB/MxElement.h \
    Include/LightDB/MxDatabase.h \
    Include/LightDB/MxElementTable.h \
    Include/LightDB/MxElementRec.h \
    Include/LightDB/MxElemIdManager.h \
    BaseStruct.h \
    BaseStruct_global.h

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
win32{
    CONFIG(debug,debug|release){
        target.path = D:\\CAM\\cam_main\\Cad2D\\Libs\\
#        target.files += E:\\CAM\\cam_main\\Cad2D\\Libs\\MxGeoAlgo.dll
    }
}

!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    Font/font.qrc



