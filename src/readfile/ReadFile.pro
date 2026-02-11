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
TEMPLATE = lib
DEFINES += READFILE_LIBRARY

CONFIG += c++17

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# 解决使用VS编译代码的时候，汉字编码出现乱码的问题
# 注意：MSVC 编译选项必须在 include(glog.pri) 之前设置
# 以避免覆盖 glog.pri 中的 MSVC2017 兼容性设置
win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
    # 添加 /FS 标志以支持多个编译器进程同时写入 PDB 文件
    QMAKE_CXXFLAGS += /FS
    # /std:c++17 标志将由 glog.pri 设置
    # 添加崩溃日志的库
    LIBS += -lDbgHelp
    QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
    QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO
}

# 引入 glog 配置 - 必须在 MSVC 编译选项之后引入
# 这样 glog.pri 可以在 debug 模式下正确设置 MSVC2017 兼容的编译选项
include(../../third_party/glog/glog.pri)

# 添加 glog 头文件路径 - 需要包含 third_party 目录以便找到 glog/src/enhanced_logging.h
INCLUDEPATH += $$PWD/../../third_party

INCLUDEPATH += $$PWD/Eigen
INCLUDEPATH += $$PWD/image
INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/matrix
INCLUDEPATH += $$PWD/numerical
INCLUDEPATH += $$PWD/nurbs


SOURCES += \
    CGKShapeList.cpp \
    dl_dxf.cpp \
    dl_writer_ascii.cpp \
    dxfBase.cpp \
    graphMath.cpp \
    midDataOut.cpp \
    optimize.cpp \
    readfile.cpp \
    shxRead.cpp \
    smoothing.cpp \
    textProcess.cpp \
    vbscript.cpp

HEADERS += \
    CGKShapeList.h \
    IDataOutput.h \
    ReadFile_global.h \
    dl_attributes.h \
    dl_codes.h \
    dl_creationadapter.h \
    dl_creationinterface.h \
    dl_dxf.h \
    dl_entities.h \
    dl_exception.h \
    dl_extrusion.h \
    dl_global.h \
    dl_writer.h \
    dl_writer_ascii.h \
    dxfBase.h \
    graphMath.h \
    midDataOut.h \
    optimize.h \
    readfile.h \
    shxRead.h \
    smoothing.hpp \
    textProcess.h \
    vbscript.h
# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
