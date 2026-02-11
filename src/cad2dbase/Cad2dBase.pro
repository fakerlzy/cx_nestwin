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
QT += printsupport
TEMPLATE = lib
DEFINES += CAD2DBASE_LIBRARY

CONFIG += c++17

# 包含 glog 增强日志系统
include(../../third_party/glog/glog.pri)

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

TARGET_ARCH = $${QT_ARCH}
# 添加头文件导入路径
INCLUDEPATH += $$PWD/Cpp
INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/../basestruct
INCLUDEPATH += $$PWD/../basestruct/Include
INCLUDEPATH += $$PWD/../dataalgorithm
INCLUDEPATH += $$PWD/../../include
INCLUDEPATH += $$PWD/../../include/BaseStruct
INCLUDEPATH += $$PWD/../../include/DataAlgorithm
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../bin/debug -lBaseStruct
        LIBS += -L$$PWD/../../bin/debug
    }
    else{
        LIBS += -L$$PWD/../../bin/release -lBaseStruct
        LIBS += -L$$PWD/../../bin/release
    }

}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../bin/debug_arm -lBaseStruct
        }
        else{
            LIBS += -L$$PWD/../../bin/release_arm -lBaseStruct
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../bin/debug_ubuntu -lBaseStruct
        }
        else{
            LIBS += -L$$PWD/../../bin/release_ubuntu -lBaseStruct
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../bin/debug -lDataAlgorithm
    }
    else{
        LIBS += -L$$PWD/../../bin/release -lDataAlgorithm
    }
}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../bin/debug_arm -lDataAlgorithm
        }
        else{
            LIBS += -L$$PWD/../../bin/release_arm -lDataAlgorithm
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../bin/debug_ubuntu -lDataAlgorithm
        }
        else{
            LIBS += -L$$PWD/../../bin/release_ubuntu -lDataAlgorithm
        }
    }

}

HEADERS += \
    $$PWD/../../include/DataAlgorithm/BusinessUtility.h \
    $$PWD/../../include/DataAlgorithm/CoEdgeAlgo.h \
    $$PWD/../../include/DataAlgorithm/ContourHierarchy.h \
    $$PWD/../../include/DataAlgorithm/ContourHierarchyImpl.h \
    $$PWD/../../include/DataAlgorithm/CutAndHealAlgo.h \
    $$PWD/../../include/DataAlgorithm/DuplicateEdgeRemoveAlgo.h \
    $$PWD/../../include/DataAlgorithm/EdgeCombineAlgo.h \
    $$PWD/../../include/DataAlgorithm/EdgeCutAlgo.h \
    $$PWD/../../include/DataAlgorithm/EdgeExtensionAlgo.h \
    $$PWD/../../include/DataAlgorithm/EllipseSplitor.h \
    $$PWD/../../include/DataAlgorithm/FillAlg.h \
    $$PWD/../../include/DataAlgorithm/FlyCut.h \
    $$PWD/../../include/DataAlgorithm/ObstacleAvoidAlgo.h \
    $$PWD/../../include/DataAlgorithm/PolygonBridgeAlgo.h \
    $$PWD/../../include/DataAlgorithm/PolygonSegInterImpl.h \
    $$PWD/../../include/DataAlgorithm/PolygonSplitAlgo.h \
    $$PWD/../../include/DataAlgorithm/RTree.h \
    $$PWD/../../include/DataAlgorithm/RingCutAlgo.h \
    $$PWD/../../include/DataAlgorithm/SortAlgo.h \
    $$PWD/../../include/DataAlgorithm/GeoUtility.h \
    $$PWD/../../include/DataAlgorithm/DataAlgorithm_global.h \
    Cad2dBase_global.h \
    Cad2dBase.h \
    $$PWD/../../include/DataAlgorithm/unordered_dense.h

SOURCES += \
    Cad2dBase.cpp \


# 矩阵库
INCLUDEPATH += $$PWD/../../include/BaseStruct
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/eigen-3.4.0
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/cppcoro
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/GSL
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/Clipper2

INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/cppcoro/include
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/Clipper2/CPP/Clipper2Lib/include
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/concepts
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/meta
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/std
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/std/detail
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/action
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm/aux_
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/detail
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/utility
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/view
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/functional
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/iterator
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/numeric
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/range
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/utility
INCLUDEPATH += $$PWD/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/view

# 添加头文件
HEADERS += \
    $$PWD/CPP/DataDraw/data_draw.h \
    $$PWD/CPP/DataOperate/data_operate.h \
    $$PWD/CPP/DataSource/data_source.h \
    $$PWD/../../include/BaseStruct_global.h \
    $$PWD/../../include/BaseStruct/DataBasic/global.h \
    $$PWD/../../include/BaseStruct/DataBasic/BaseGeoUtil.h\
    $$PWD/../../include/BaseStruct/DataBasic/CadMath.h \
    $$PWD/../../include/BaseStruct/DataBasic/CCurve.h \
    $$PWD/../../include/BaseStruct/DataBasic/CDraw.h \
    $$PWD/../../include/BaseStruct/DataBasic/CGroup.h \
    $$PWD/../../include/BaseStruct/DataBasic/CLineEx.h \
    $$PWD/../../include/BaseStruct/DataBasic/CPiece.h \
    $$PWD/../../include/BaseStruct/DataBasic/CRectEx.h \
    $$PWD/../../include/BaseStruct/DataBasic/CSortFunc.h \
    $$PWD/../../include/BaseStruct/DataBasic/ColorInit.h \
    $$PWD/../../include/BaseStruct/DataBasic/CommonHeader.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementArc.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementBase.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementBezier.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementCircle.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementEllipse.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementImage.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementPoint.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementPolyLine.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementSpline.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementText.h \
    $$PWD/../../include/BaseStruct/DataBasic/FiberLaserTech.h \
    $$PWD/../../include/BaseStruct/DataBasic/ImageProvider.h \
    $$PWD/../basestruct/Include/DataBasic/ImageProvider.h \
    $$PWD/../basestruct/Include/DataBasic/LayerInfo.h \
    $$PWD/../basestruct/Include/DataBasic/TemplateLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/PartsLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/BoardLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/NestResult.h \
    $$PWD/../../include/BaseStruct/DataDraw/data_draw.h \
    $$PWD/../../include/BaseStruct/DataOperate/data_operate.h \
    $$PWD/../../include/BaseStruct/DataSource/data_source.h \
    $$PWD/../../include/BaseStruct/SPLineSrc/CBSpline_1.h \
    $$PWD/../../include/BaseStruct/SPLineSrc/parson.h \
    $$PWD/../../include/BaseStruct/SPLineSrc/tinyspline.h \
    $$PWD/../../include/BaseStruct/SPLineSrc/tinysplinecxx.h \
    $$PWD/../../include/BaseStruct/LightDB/MxElementId.h \
    $$PWD/../../include/BaseStruct/LightDB/MxElement.h \
    $$PWD/../../include/BaseStruct/LightDB/MxDatabase.h \
    $$PWD/../../include/BaseStruct/LightDB/MxElementTable.h \
    $$PWD/../../include/BaseStruct/LightDB/MxElementRec.h \
    $$PWD/../../include/BaseStruct/LightDB/MxElemIdManager.h \

# 添加源文件
SOURCES += \
    $$PWD/CPP/DataDraw/data_draw.cpp \
    $$PWD/CPP/DataOperate/data_operate.cpp \
    $$PWD/CPP/DataSource/data_source.cpp

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    picture.qrc


