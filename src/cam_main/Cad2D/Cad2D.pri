CONFIG += c++17

# 添加 Qt Quick 模块 (QQuickImageProvider 需要)
QT += quick

# 打印一条当前工程路径的消息
message(Cad2D Path: $$PWD)

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

# 添加资源文件
RESOURCES += \
#    $$PWD/QMl/Cad2D.qrc

#QMAKE_CXXFLAGS += /permissive -Zc:preprocessor
#QMAKE_CFLAGS += -Zc:preprocessor
#QMAKE_LFLAGS += -Zc:preprocessor

TARGET_ARCH = $${QT_ARCH}
# 添加头文件导入路径
INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/Cpp
INCLUDEPATH += $$PWD/../../../include
INCLUDEPATH += $$PWD/../../../include/BaseStruct

win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lBaseStruct
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lBaseStruct
    }

}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lBaseStruct
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lBaseStruct
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lBaseStruct
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lBaseStruct
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lDataAlgorithm
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lDataAlgorithm
    }
}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lDataAlgorithm
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lDataAlgorithm
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lDataAlgorithm
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lDataAlgorithm
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lCad2dBase
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lCad2dBase
    }

}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lCad2dBase
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lCad2dBase
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lCad2dBase
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lCad2dBase
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lCadMotion
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lCadMotion
    }
}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lCadMotion
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lCadMotion
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lCadMotion
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lCadMotion
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lCadNest
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lCadNest
    }
}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lCadNest
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lCadNest
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lCadNest
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lCadNest
        }
    }

}
win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/../../../bin/debug -lReadFile
    }
    else{
        LIBS += -L$$PWD/../../../bin/release -lReadFile
    }
}
else{
    contains(TARGET_ARCH,arm){
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_arm -lReadFile
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_arm -lReadFile
        }
    }else{
        CONFIG(debug,debug|relese){
            LIBS += -L$$PWD/../../../bin/debug_ubuntu -lReadFile
        }
        else{
            LIBS += -L$$PWD/../../../bin/release_ubuntu -lReadFile
        }
    }

}




# 矩阵库
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/eigen-3.4.0
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/cppcoro
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/GSL
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/Clipper2

INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/cppcoro/include
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/Clipper2/CPP/Clipper2Lib/include
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/concepts
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/meta
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/std
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/std/detail
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/action
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm/aux_
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/detail
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/utility
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/view
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/functional
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/iterator
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/numeric
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/range
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/utility
INCLUDEPATH += $$PWD/../../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/view

# 添加头文件
HEADERS += \
    $$PWD/CPP/Cad2dBase_global.h \
    $$PWD/CPP/CadMotion_global.h \
    $$PWD/CPP/CadNest_global.h \
    $$PWD/CPP/DataDraw/data_draw.h \
    $$PWD/CPP/DataOperate/data_operate.h \
    $$PWD/CPP/DataSource/data_source.h \
    $$PWD/CPP/MotionControl/CadMotion.h \
    $$PWD/CPP/MotionControl/motionControl.h \
    $$PWD/CPP/NestControl/CadNest.h \
    $$PWD/CPP/NestControl/NestControl.h \
    $$PWD/CPP/ReadFile/readfile.h \
    $$PWD/CPP/ReadFile_global.h \
    $$PWD/../../../include/BaseStruct_global.h \
    $$PWD/../../../include/BaseStruct/DataBasic/BaseGeoUtil.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CCurve.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CDraw.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CGroup.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CLineEx.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CPiece.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CRectEx.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CSortFunc.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CadMath.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ColorInit.h \
    $$PWD/../../../include/BaseStruct/DataBasic/CommonHeader.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementArc.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementBase.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementBezier.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementCircle.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementEllipse.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementImage.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementPoint.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementPolyline.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementSpline.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ElementText.h \
    $$PWD/../../../include/BaseStruct/DataBasic/FiberLaserTech.h \
    $$PWD/../../../include/BaseStruct/DataBasic/ImageProvider.h \
    $$PWD/../../../src/basestruct/Include/DataBasic/LayerInfo.h \
    $$PWD/../../../src/basestruct/Include/DataBasic/TemplateLibrary.h \
    $$PWD/../../../src/basestruct/Include/DataBasic/PartsLibrary.h \
    $$PWD/../../../src/basestruct/Include/DataBasic/BoardLibrary.h \
    $$PWD/../../../src/basestruct/Include/DataBasic/NestResult.h \
    $$PWD/../../../include/BaseStruct/DataBasic/global.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxDatabase.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxElemIdManager.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxElement.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxElementId.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxElementRec.h \
    $$PWD/../../../include/BaseStruct/LightDB/MxElementTable.h \
    $$PWD/../../../include/BaseStruct/SPLineSrc/CBSpline_1.h \
    $$PWD/../../../include/BaseStruct/SPLineSrc/parson.h \
    $$PWD/../../../include/BaseStruct/SPLineSrc/tinyspline.h \
    $$PWD/../../../include/BaseStruct/SPLineSrc/tinysplinecxx.h


# 添加源文件 (已移至 Cad2dBase 库中编译)
# SOURCES += $$PWD/CPP/DataDraw/data_draw.cpp
# SOURCES += $$PWD/CPP/DataOperate/data_operate.cpp
# SOURCES += $$PWD/CPP/DataSource/data_source.cpp
