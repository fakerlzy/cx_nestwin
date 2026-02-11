# glog.pri  
# Google Glog 配置文件
# 用于将 glog 库集成到 QMake 项目中

# ============================================================================
# 重要提示：Visual Studio 运行时库版本兼容性
# ============================================================================
# VS2019 使用 MSVC 14.2x (VC142) 运行时库
# VS2022 使用 MSVC 14.3x/14.4x (VC143) 运行时库
# 这两个版本不兼容！
#
# 如果你的 glog 是用 VS2022 编译的，但目标机器只有 VS2019：
#   1. 运行 copy_vs2019_runtime.bat 复制 VS2019 的运行时库到 glog/bin 目录
#   2. 或者重新用 VS2019 编译 glog
#
# 如果你的 glog 是用 VS2019 编译的，但目标机器只有 VS2022：
#   1. 运行 copy_vs2022_runtime.bat 复制 VS2022 的运行时库到 glog/bin 目录
#   2. 或者重新用 VS2022 编译 glog
#
# 使用 switch_runtime.bat 可以快速切换运行时库版本
#
# 详细说明请参考：RUNTIME_VERSION_README.md
# ============================================================================

# 设置 glog 包路径
isEmpty(GLOG_ROOT) {
    # 使用相对于此 .pri 文件的路径
    GLOG_ROOT = $$PWD
}

# 检查 glog 路径是否存在
!exists($$GLOG_ROOT/include/glog/logging.h) {
    error("Glog not found at: $$GLOG_ROOT. Please check glog installation.")
}

# 添加头文件搜索路径
INCLUDEPATH += $$GLOG_ROOT/include

# Glog 增强日志系统 - 确保这些行存在且正确
INCLUDEPATH += $$GLOG_ROOT/src
HEADERS += $$GLOG_ROOT/src/enhanced_logging.h
SOURCES += $$GLOG_ROOT/src/enhanced_logging.cpp

# 为所有使用 glog 的模块设置兼容性编译和链接选项（MSVC2017 兼容）
win32-msvc* {
    CONFIG(debug, debug|release) {
        # Debug 模式：完全重置编译选项，禁用 VS2019+ 符号
        # 使用 = 而不是 += 来完全替换默认选项
        QMAKE_CXXFLAGS_DEBUG =
        QMAKE_CXXFLAGS_DEBUG = /Zi /GS- /Od /MDd /EHsc /utf-8
        
        # 强制链接器忽略默认库，明确指定使用 MD Debug 运行时
        QMAKE_LFLAGS_DEBUG += /NODEFAULTLIB:libcmt.lib /NODEFAULTLIB:libcmtd.lib
        
        message("Using MSVC2017 compatible compiler flags (Debug): /GS- /MDd /EHsc")
    }
}

# 确保模块名被定义（如果没有在主项目中定义）
isEmpty(MODULE_NAME) {
    DEFINES += "MODULE_NAME=\\\"$$TARGET\\\""
}
isEmpty(ACPP_MODULE_NAME) {
    DEFINES += "ACPP_MODULE_NAME=\\\"$$TARGET\\\""
}

# 根据编译模式选择库文件
CONFIG(debug, debug|release) {
    # Debug 模式
    GLOG_LIB_DIR = $$GLOG_ROOT/lib/Debug
    GLOG_BIN_DIR = $$GLOG_ROOT/bin/Debug
    GLOG_LIB_NAME = glogd
    GLOG_DLL_NAME = glogd.dll
    message("Using Debug glog library")
} else {
    # Release 模式
    GLOG_LIB_DIR = $$GLOG_ROOT/lib/Release  
    GLOG_BIN_DIR = $$GLOG_ROOT/bin/Release
    GLOG_LIB_NAME = glog
    GLOG_DLL_NAME = glog.dll
    message("Using Release glog library")
}

# 链接 glog 库
win32 {
    CONFIG(debug, debug|release) {
        # Debug 模式：使用绝对路径，避免链接器搜索 lib 目录中不兼容的运行时库
        LIBS += $$PWD/lib/Debug/glogd.lib
        message("Linking glog (Debug) with absolute path: $$PWD/lib/Debug/glogd.lib")
    } else {
        # Release 模式：使用原来的方式（原来就能编译通过）
        LIBS += -L$$GLOG_LIB_DIR -l$$GLOG_LIB_NAME
        message("Linking glog (Release) normally: -L$$GLOG_LIB_DIR -l$$GLOG_LIB_NAME")
    }
} else {
    LIBS += -L$$GLOG_LIB_DIR -l$$GLOG_LIB_NAME
}

# 根据编译模式添加微软运行时库依赖（最小必需集合）
CONFIG(debug, debug|release) {
    # Debug 模式 - 链接 Debug 版本的微软库
    # 注释掉显式链接，避免链接器去 glog/lib 目录找到不兼容的版本
    # 让编译器自动链接系统的运行时库（MSVC2017 兼容版本）
    # LIBS += -lvcruntimed
    # LIBS += -lmsvcprtd
    
    message("Linking Debug Microsoft runtime libraries (auto-linked)")
    
    # Debug 模式需要的额外 DLL 列表 (VS2022 完整运行时)
    MSVC_DEBUG_DLLS = msvcp140d.dll msvcp140_1d.dll msvcp140_2d.dll \
                      msvcp140d_atomic_wait.dll msvcp140d_codecvt_ids.dll \
                      vcruntime140d.dll vcruntime140_1d.dll vcruntime140_threadsd.dll \
                      vccorlib140d.dll concrt140d.dll
} else {
    # Release 模式 - 链接 Release 版本的微软库（原来的方式，能正常工作）
    LIBS += -lvcruntime
    LIBS += -lmsvcprt
    
    message("Linking Release Microsoft runtime libraries")
    
    # Release 模式需要的额外 DLL 列表 (VS2022 完整运行时)
    MSVC_RELEASE_DLLS = msvcp140.dll msvcp140_1.dll msvcp140_2.dll \
                        msvcp140_atomic_wait.dll msvcp140_codecvt_ids.dll \
                        vcruntime140.dll vcruntime140_1.dll vcruntime140_threads.dll \
                        vccorlib140.dll concrt140.dll
}

# Windows 特定设置
win32 {
    # 添加预处理器定义
    DEFINES += GLOG_NO_ABBREVIATED_SEVERITIES
    DEFINES += GLOG_USE_GLOG_EXPORT
    DEFINES += NOMINMAX
    DEFINES += WIN32_LEAN_AND_MEAN
    
    # 添加 Windows 系统库支持
    # glog 需要这些库来支持日志、调试、符号解析等功能
    # 注意：DbgHelp 已在主项目中链接，这里不重复
    LIBS += -lShlwapi      # Shell 轻量级工具库（路径操作）
    LIBS += -lkernel32     # Windows 内核库（进程、线程、内存管理）
    LIBS += -luser32       # Windows 用户界面库
    LIBS += -ladvapi32     # 高级 Windows API（注册表、安全等）
    LIBS += -lshell32      # Windows Shell 库
    
    message("Linking Windows system libraries for glog")
    
    # 设置 C++ 标准和编译选项
    CONFIG += c++17
    QMAKE_CXXFLAGS += /utf-8
    QMAKE_CXXFLAGS += /std:c++17
    
    # 复制 DLL 到输出目录
    GLOG_DLL_PATH = $$GLOG_BIN_DIR/$$GLOG_DLL_NAME
    
    # 注意：DLL 拷贝已统一移至主程序 MaxLaserCam.pro 中进行
    # 这样可以避免每个模块都重复拷贝，减少构建时间和潜在的文件冲突
    # 只在这里检查 DLL 是否存在
    !exists($$GLOG_DLL_PATH) {
        warning("Glog DLL not found at: $$GLOG_DLL_PATH")
        warning("Please ensure glog library is properly built.")
    } else {
        message("Found glog DLL at: $$GLOG_DLL_PATH")
        message("Note: DLL will be copied by main application (MaxLaserCam.pro)")
    }
}

# Unix/Linux 特定设置
unix {
    # 可能需要的系统库
    LIBS += -lpthread
}

# 输出配置信息
message("=== Glog Configuration ===")
message("GLOG_ROOT: $$GLOG_ROOT")
message("Include path: $$GLOG_ROOT/include") 
message("Library path: $$GLOG_LIB_DIR")
message("Library name: $$GLOG_LIB_NAME")
win32 {
    message("DLL path: $$GLOG_DLL_PATH")
}
message("===========================")
