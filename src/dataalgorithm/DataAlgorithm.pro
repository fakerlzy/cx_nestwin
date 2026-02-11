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
# load official Qt modules
QT += qml quick core network widgets gui sql concurrent
QT -= gui
QT += printsupport
TEMPLATE = lib
DEFINES += DATA_ALGORITHM_LIBRARY

CONFIG += c++17

# 包含 glog 增强日志系统
include(../../third_party/glog/glog.pri)

# 添加 /FS 标志以支持多个编译器进程同时写入 PDB 文件
win32-msvc*: QMAKE_CXXFLAGS += /FS

# 为 release 版本生成 PDB 文件
win32:CONFIG(release, debug|release): QMAKE_CXXFLAGS_RELEASE += /Zi
win32:CONFIG(release, debug|release): QMAKE_LFLAGS_RELEASE += /DEBUG /OPT:REF /OPT:ICF

INCLUDEPATH += $$PWD/Eigen
INCLUDEPATH += $$PWD/image
INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/matrix
INCLUDEPATH += $$PWD/numerical
INCLUDEPATH += $$PWD/nurbs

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
    Source/CurveOptm/DataOutput.cpp \
    Source/CurveOptm/dl_dxf.cpp \
    Source/CurveOptm/dl_writer_ascii.cpp \
    Source/CurveOptm/dxfBase.cpp \
    Source/CurveOptm/midDataOut.cpp \
    Source/CurveOptm/shxRead.cpp \
    Source/CurveOptm/smoothing.cpp \
    Source/CurveOptm/vbscript.cpp \
    Source/clipper2/clipper.engine.cpp \
    Source/clipper2/clipper.offset.cpp \
    Source/clipper2/clipper.rectclip.cpp \
    Source/clipper2/clipper.simplify.cpp \
    Source/GeoUtility.cpp \
    Source/BusinessUtility.cpp \
    Source/CoEdgeAlgo.cpp \
    Source/ContourHierarchy.cpp \
    Source/ContourHierarchyImpl.cpp \
    Source/CutAndHealAlgo.cpp \
    Source/DuplicateEdgeRemoveAlgo.cpp \
    Source/EdgeCombineAlgo.cpp \
    Source/EdgeCutAlgo.cpp \
    Source/EdgeExtensionAlgo.cpp \
    Source/EllipseSplitor.cpp \
    Source/FillAlg.cpp \
    Source/FlyCut.cpp \
    Source/ObstacleAvoidAlgo.cpp \
    Source/PolygonBridgeAlgo.cpp \
    Source/PolygonSegInterImpl.cpp \
    Source/PolygonSplitAlgo.cpp \
    Source/RingCutAlgo.cpp \
    Source/SortAlgo.cpp \
    Source/curveOptimization.cpp

HEADERS += \
    DataAlgorithm_global.h \
    Include/CurveOptm/IDataOutput.h \
    Include/CurveOptm/dl_attributes.h \
    Include/CurveOptm/dl_codes.h \
    Include/CurveOptm/dl_creationadapter.h \
    Include/CurveOptm/dl_creationinterface.h \
    Include/CurveOptm/dl_dxf.h \
    Include/CurveOptm/dl_entities.h \
    Include/CurveOptm/dl_exception.h \
    Include/CurveOptm/dl_extrusion.h \
    Include/CurveOptm/dl_global.h \
    Include/CurveOptm/dl_writer.h \
    Include/CurveOptm/dl_writer_ascii.h \
    Include/CurveOptm/dxfBase.h \
    Include/CurveOptm/midDataOut.h \
    Include/CurveOptm/shxRead.h \
    Include/CurveOptm/smoothing.hpp \
    Include/CurveOptm/vbscript.h \
    Include/clipper2/clipper.core.h \
    Include/clipper2/clipper.engine.h \
    Include/clipper2/clipper.export.h \
    Include/clipper2/clipper.h \
    Include/clipper2/clipper.minkowski.h \
    Include/clipper2/clipper.offset.h \
    Include/clipper2/clipper.rectclip.h \
    Include/clipper2/clipper.simplify.hpp \
    Include/clipper2/clipper.version.h \
    Include/GeoUtility.h \
    Include/BusinessUtility.h \
    Include/CoEdgeAlgo.h \
    Include/ContourHierarchy.h \
    Include/ContourHierarchyImpl.h \
    Include/CutAndHealAlgo.h \
    Include/DuplicateEdgeRemoveAlgo.h \
    Include/EdgeCombineAlgo.h \
    Include/EdgeCutAlgo.h \
    Include/EdgeExtensionAlgo.h \
    Include/EllipseSplitor.h \
    Include/FillAlg.h \
    Include/FlyCut.h \
    Include/ObstacleAvoidAlgo.h \
    Include/PolygonBridgeAlgo.h \
    Include/PolygonSegInterImpl.h \
    Include/PolygonSplitAlgo.h \
    Include/RingCutAlgo.h \
    Include/RTree.h \
    Include/SortAlgo.h \
    Include/TechParams.h \
    Include/curveOptimization.h \
    Include/unordered_dense.h

TARGET_ARCH = $${QT_ARCH}

INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/../basestruct
INCLUDEPATH += $$PWD/../basestruct/Include
INCLUDEPATH += $$PWD/../../include
INCLUDEPATH += $$PWD/../../include/BaseStruct
INCLUDEPATH += $$PWD/Include/clipper2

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

# matrix lib
#INCLUDEPATH += $$PWD/Libs/Include
#INCLUDEPATH += $$PWD/Libs/Include/BaseStruct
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

# add header files
HEADERS += \
    $$PWD/../../include/BaseStruct_global.h \
    $$PWD/../../include/BaseStruct/DataBasic/global.h \
    $$PWD/../../include/BaseStruct/DataBasic/CadMath.h \
    $$PWD/../../include/BaseStruct/DataBasic/BaseGeoUtil.h \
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
    $$PWD/../../include/BaseStruct/DataBasic/ElementPolyline.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementSpline.h \
    $$PWD/../../include/BaseStruct/DataBasic/ElementText.h \
    $$PWD/../../include/BaseStruct/DataBasic/FiberLaserTech.h \
    $$PWD/../basestruct/Include/DataBasic/LayerInfo.h \
    $$PWD/../basestruct/Include/DataBasic/TemplateLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/PartsLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/BoardLibrary.h \
    $$PWD/../basestruct/Include/DataBasic/NestResult.h \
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



# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
