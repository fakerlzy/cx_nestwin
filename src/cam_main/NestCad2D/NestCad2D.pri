# 打印一条当前工程路径的消息
message(NestCad2DPath: $$PWD)

#TARGET = ImportDll

# 添加模块专属路径
DEFINES += App_PATH=$${PWD}

# 添加资源文件
RESOURCES += \
    $$PWD/QML/NestCad2D.qrc

# 添加头文件导入路径
INCLUDEPATH += $$PWD/CPP/
# 使用 nestwin/include 目录
INCLUDEPATH += $$PWD/../../../include/BaseApplication
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Base
INCLUDEPATH += $$PWD/../../../include/BaseApplication/Middleware
INCLUDEPATH += $$PWD/CPP/Nest/clipper2
INCLUDEPATH += $$PWD/CPP/Nest/cmath
INCLUDEPATH += $$PWD/CPP/Nest



win32{
    CONFIG(debug,debug|release){
        LIBS += -L$$PWD/Libs/debug -lCadNest
    }
    else{
        LIBS += -L$$PWD/Libs/release -lCadNest
    }

}

CONFIG(debug,debug|release){
    LIBS += -L$$PWD/Libs/debug -lgmp
    LIBS += -L$$PWD/Libs/debug -lmpfr
}
else{
    LIBS += -L$$PWD/Libs/release -lgmp
    LIBS += -L$$PWD/Libs/release -lmpfr
}


# 添加头文件
HEADERS += \
    $$PWD/CPP/DataDraw/nest_draw_2d.h \
    $$PWD/CPP/DataOperate/nest_operate_2d.h \
    $$PWD/CPP/DataSource/nest_source_2d.h \
    $$PWD/CPP/Nest/basic_placement_rules.h \
    $$PWD/CPP/Nest/config_para.h \
    $$PWD/CPP/Nest/data_unit.h \
    $$PWD/CPP/Nest/global.h \
    $$PWD/CPP/Nest/local_nest_alg.h \
    $$PWD/CPP/Nest/nfp_alg.h \
    $$PWD/CPP/Nest/process_geo_shapes_alg.h \
    $$PWD/CPP/Nest/result_unit.h \
    $$PWD/CPP/Nest/unit_mgr.h \
    $$PWD/CPP/Nest/cmath/appr_rect_math.h \
    $$PWD/CPP/Nest/cmath/envelope_math.h \
    $$PWD/CPP/Nest/cmath/global_math.h \
    $$PWD/CPP/Nest/cmath/hull_math.h \
    $$PWD/CPP/Nest/cmath/rect_math.h \
    $$PWD/CPP/QmlShow/nest_qmlcad_2d.h \
    $$PWD/CPP/nest_cad_2d.h

# 添加源文件
SOURCES += \
    $$PWD/CPP/DataDraw/nest_draw_2d.cpp \
    $$PWD/CPP/DataOperate/nest_operate_2d.cpp \
    $$PWD/CPP/DataSource/nest_source_2d.cpp \
    $$PWD/CPP/QmlShow/nest_qmlcad_2d.cpp \
    $$PWD/CPP/nest_cad_2d.cpp
