TARGET = NestWin_MaxPhotonics

CONFIG += c++17
CONFIG += resources_big
QT += opengl
QT += widgets
QT       += core gui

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

include(MaxLaserCam/MaxLaserCam.pri)

#include(../Standard/MainFrame/MainFrame.pri)
include(AppMainFram/AppMainFram.pri)
include(ProcessCad2D/ProcessCad2D.pri)
include(Cad2D/Cad2D.pri)
include(ParamMge/ParamMge.pri)
include(FileMgeCad2D/FileMgeCad2D.pri)
include(NestCad2D/NestCad2D.pri)
include(VisionCad2D/VisionCad2D.pri)
#include(../../CopyDll/CopyDll.pri)
include(../../third_party/glog/glog.pri)

# RC_ICONS = $$PWD/QML/Image/icon.ico

DEFINES += PARA_PATH=$${PWD}
DEFINES += PRO_PATH=$${PWD}

QMAKE_CXXFLAGS += /permissive-
QMAKE_CXXFLAGS += /await
win32-msvc*: {
    QMAKE_CFLAGS *= /utf-8
    QMAKE_CXXFLAGS *= /utf-8
    # 确保DbgHelp库正确链接 - 移到最前面
    LIBS = DbgHelp.lib $$LIBS
	LIBS += -lDbgHelp
    QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
    QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO
    # 生成dump文件所需的最小调试信息配置
    QMAKE_CXXFLAGS_RELEASE += /Zi
    QMAKE_LFLAGS_RELEASE += /DEBUG /OPT:REF /OPT:ICF
    # Debug版本保持基本调试信息，但移除可能影响QML的配置
    CONFIG(debug, debug|release) {
        QMAKE_CXXFLAGS_DEBUG += /Zi
        QMAKE_LFLAGS_DEBUG += /DEBUG
    }
}

#CONFIG +=  console c++17

RESOURCES += \
    $$PWD/MaxLaserCam/QML/MaxLaserCam.qrc

INCLUDEPATH += $$PWD/MaxLaserCam/CPP/
INCLUDEPATH += $$PWD/MaxLaserCam/CPP/Interface

message(Current SoftWare: $$TARGET)
DEFINES += SOFTWARE=$${TARGET}

SOURCES += $$PWD/MaxLaserCam/CPP/main.cpp

HEADERS += \
    $$PWD/MaxLaserCam/CPP/Tools/acppmain.h
SOURCES += \
    $$PWD/MaxLaserCam/CPP/Tools/acppmain.cpp

QMAKE_LFLAGS += -lOpenGL
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# 复制第三方库 DLL 到 bin 目录
# 注意：这是唯一拷贝第三方 DLL 的地方，避免在各个模块中重复拷贝
win32 {
    CONFIG(debug, debug|release) {
        THIRD_PARTY_DLL_DIR = $$PWD/../../third_party/other/debug
        GLOG_DLL_DIR = $$PWD/../../third_party/glog/bin/Debug
        BIN_TARGET_DIR = $$PWD/../../bin/debug
    } else {
        THIRD_PARTY_DLL_DIR = $$PWD/../../third_party/other/release
        GLOG_DLL_DIR = $$PWD/../../third_party/glog/bin/Release
        BIN_TARGET_DIR = $$PWD/../../bin/release
    }
    
    message("=== Third-party DLL Copy Configuration ===")
    message("Source - third_party/other: $$THIRD_PARTY_DLL_DIR")
    message("Source - glog: $$GLOG_DLL_DIR")
    message("Target - bin: $$BIN_TARGET_DIR")
    
    # 复制 gmp/mpfr DLL
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/gmp-10.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/gmpxx-4.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$THIRD_PARTY_DLL_DIR/mpfr-6.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
    
    # 复制 glog DLL
    CONFIG(debug, debug|release) {
        QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$GLOG_DLL_DIR/glogd.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
        
        # 复制 MSVC Debug 运行时 DLL（如果存在）
        MSVC_DEBUG_DLLS = msvcp140d.dll msvcp140_1d.dll msvcp140_2d.dll msvcp140d_atomic_wait.dll msvcp140d_codecvt_ids.dll vcruntime140d.dll vcruntime140_1d.dll vcruntime140_threadsd.dll vccorlib140d.dll concrt140d.dll
        for(dll, MSVC_DEBUG_DLLS) {
            exists($$GLOG_DLL_DIR/$$dll) {
                QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$GLOG_DLL_DIR/$$dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
            }
        }
    } else {
        QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$GLOG_DLL_DIR/glog.dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
        
        # 复制 MSVC Release 运行时 DLL（如果存在）
        MSVC_RELEASE_DLLS = msvcp140.dll msvcp140_1.dll msvcp140_2.dll msvcp140_atomic_wait.dll msvcp140_codecvt_ids.dll vcruntime140.dll vcruntime140_1.dll vcruntime140_threads.dll vccorlib140.dll concrt140.dll
        for(dll, MSVC_RELEASE_DLLS) {
            exists($$GLOG_DLL_DIR/$$dll) {
                QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$GLOG_DLL_DIR/$$dll)) $$shell_quote($$shell_path($$BIN_TARGET_DIR)) $$escape_expand(\\n\\t)
            }
        }
    }
    
    message("Will copy all third-party DLLs (glog, gmp, mpfr, MSVC runtime) to bin directory after build")
    message("==========================================")
}




