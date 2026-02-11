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

# 确保 Release 模式也生成 PDB 文件
win32-msvc* {
    QMAKE_CXXFLAGS_RELEASE += /Zi
    QMAKE_LFLAGS_RELEASE += /DEBUG /OPT:REF /OPT:ICF
}

# 加载Qt官方模块
QT += qml quick core network widgets gui sql concurrent
# 定义编译模式 EHa是异步模式 Ehs是同步模式 同步模式不能捕获内存访问错误
QMAKE_CFLAGS += /EHa
# 允许程序申请超过2G的内存
QMAKE_LFLAGS_WINDOWS += /LARGEADDRESSAWARE

# 加载Qt官方需要的一些定义
DEFINES += QT_DEPRECATED_WARNINGS \
           QT_NO_WARNING_OUTPUT

# 日志完整信息
DEFINES += QT_MESSAGELOGCONTEXT


# 日志完整信息
DEFINES += QT_MESSAGELOGCONTEXT

QT -= gui

TEMPLATE = lib
DEFINES += BASEAPPLICATION_LIBRARY

CONFIG += c++17

DEFINES += PARA_PATH=$${PWD}
DEFINES += PRO_PATH=$${PWD}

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

msvc {
    QMAKE_CFLAGS += /utf-8
    QMAKE_CXXFLAGS += /utf-8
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

# 包含 glog 增强日志系统
include(../../third_party/glog/glog.pri)

# 添加头文件导入路径
#INCLUDEPATH += $$PWD/Include
INCLUDEPATH += $$PWD/Include/Base
INCLUDEPATH += $$PWD/Include/Middleware
INCLUDEPATH += $$PWD/Include/Tools

SOURCES += \
    BaseApplication.cpp \
    Source/Base/BaseBuilder.cpp \
    Source/Base/BaseModule.cpp \
    Source/Base/BaseParameter.cpp \
    Source/Base/CircleList.cpp \
    Source/Base/MotionMidData.cpp \
    Source/Base/PrintLog.cpp \
    Source/Base/SqlPara.cpp \
    Source/Base/Tool/BroadCast.cpp \
    Source/Middleware/BaseCppMain.cpp \
    Source/Middleware/MidBuilder.cpp \
    Source/Middleware/QmlSignal.cpp \
    Source/Middleware/qml_tool.cpp \
    Source/Tools/global_para.cpp \
    Global.cpp

HEADERS += \
    BaseApplication.h \
    BaseApplication_global.h \
    Include/Base/BaseBuilder.h \
    Include/Base/BaseModule.h \
    Include/Base/BaseParameter.h \
    Include/Base/CircleList.h \
    Include/Base/MotionMidData.h \
    Include/Base/PrintLog.h \
    Include/Base/SqlPara.h \
    Include/Base/Tool/BroadCast.h \
    Include/Middleware/BaseCppMain.h \
    Include/Middleware/MidBuilder.h \
    Include/Middleware/QmlSignal.h \
    Include/Middleware/qml_tool.h \
    Include/Tools/global_para.h \
    Global.h

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
