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
QT += qml quick core network widgets gui sql concurrent
QT -= gui
QT += printsupport
TEMPLATE = lib

CONFIG += c++17
QMAKE_CXXFLAGS += /bigobj

# 包含 glog 增强日志系统
include(../../third_party/glog/glog.pri)

# 解决使用VS编译代码的时候，汉字编码出现乱码的问题
win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
    # 添加 /FS 标志以支持多个编译器进程同时写入 PDB 文件
    QMAKE_CXXFLAGS += /FS
    # 添加崩溃日志的库
    LIBS += -lDbgHelp
    QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
    QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO
}
DEFINES += BUILDING_DLL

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
    Source/basic_placement_rules.cpp \
    Source/clipper2/clipper.engine.cpp \
    Source/clipper2/clipper.offset.cpp \
    Source/clipper2/clipper.rectclip.cpp \
    Source/clipper2/clipper.simplify.cpp \
    Source/cmath/appr_rect_math.cpp \
    Source/cmath/envelope_math.cpp \
    Source/cmath/global_math.cpp \
    Source/cmath/hull_math.cpp \
    Source/cmath/rect_math.cpp \
    Source/config_para.cpp \
    Source/data_unit.cpp \
    Source/local_nest_alg.cpp \
    Source/nfp_alg.cpp \
    Source/process_geo_shapes_alg.cpp \
    Source/result_unit.cpp \
    Source/unit_mgr.cpp

HEADERS += \
    Include/basic_placement_rules.h \
    Include/clipper2/clipper.core.h \
    Include/clipper2/clipper.engine.h \
    Include/clipper2/clipper.export.h \
    Include/clipper2/clipper.h \
    Include/clipper2/clipper.minkowski.h \
    Include/clipper2/clipper.offset.h \
    Include/clipper2/clipper.rectclip.h \
    Include/clipper2/clipper.simplify.hpp \
    Include/clipper2/clipper.version.h \
    Include/cmath/appr_rect_math.h \
    Include/cmath/envelope_math.h \
    Include/cmath/global_math.h \
    Include/cmath/hull_math.h \
    Include/cmath/rect_math.h \
    Include/config_para.h \
    Include/data_unit.h \
    Include/global.h \
    Include/local_nest_alg.h \
    Include/nfp_alg.h \
    Include/process_geo_shapes_alg.h \
    Include/result_unit.h \
    Include/unit_mgr.h


CONFIG(debug,debug|release){
    # gmp 和 mpfr 库从 third_party/other 目录链接（已在上面的 QMAKE_LIBDIR 中设置）
    LIBS += -lgmp
    LIBS += -lmpfr
}
else{
    # gmp 和 mpfr 库从 third_party/other 目录链接（已在上面的 QMAKE_LIBDIR 中设置）
    LIBS += -lgmp
    LIBS += -lmpfr
}


# 添加头文件导入路径
INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/Include/cmath
INCLUDEPATH += $$PWD/Include/clipper2


# Third party libs
INCLUDEPATH += $$PWD/Libs/include
INCLUDEPATH += $$PWD/Libs/Include/BaseStruct
INCLUDEPATH += $$PWD/Libs/Include/BaseStruct/DataBasic
INCLUDEPATH += $$PWD/Libs/Include/BaseStruct/ThirdParty
INCLUDEPATH += $$PWD/Libs/Include/BaseStruct/ThirdParty/polypartition
INCLUDEPATH += $$PWD/Libs/Include/boost_1_87_0
INCLUDEPATH += $$PWD/Libs/Include/boost_1_87_0/boost
INCLUDEPATH += $$PWD/Libs/Include/CGAL-6.0.1/include
INCLUDEPATH += $$PWD/Libs/Include/CGAL-6.0.1/auxiliary/gmp/include


# 复制第三方库 DLL 到 bin 目录
win32 {
    CONFIG(debug, debug|release) {
        THIRD_PARTY_DLL_DIR = $$PWD/../../third_party/other/debug
        BIN_TARGET_DIR = $$PWD/../../bin/debug
    } else {
        THIRD_PARTY_DLL_DIR = $$PWD/../../third_party/other/release
        BIN_TARGET_DIR = $$PWD/../../bin/release
    }
    
    # 使用 QMAKE_POST_LINK 复制 DLL
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/gmp-10.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/gmpxx-4.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/mpfr-6.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    
    message("Will copy third-party DLLs (gmp, mpfr) to bin directory after build")
}

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
