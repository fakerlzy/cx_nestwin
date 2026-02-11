cmake_minimum_required(VERSION 3.27)
project(BaseApplication VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Set up AUTOMOC and some sensible defaults for runtime execution
# When using Qt 6.3, you can replace the code block below with
# qt_standard_project_setup()
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)

# 对所有构建类型都添加生成调试信息的标志
if(MSVC)
    # 为 MSVC 编译器设置：强制即使是在 Release 也生成调试信息
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /Zi")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /DEBUG")
    set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "${CMAKE_SHARED_LINKER_FLAGS_RELEASE} /DEBUG")
else()
    # 对于 GCC/Clang，使用 -g 标志，但可能会和优化冲突，效果不如 MSVC 好
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -g")
endif()

find_package(QT NAMES Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Network Qml Quick Sql Widgets)

# 设置 glog 根目录并包含其配置
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

add_library(BaseApplication SHARED
    BaseApplication.cpp BaseApplication.h
    BaseApplication_global.h
    Global.cpp Global.h
    Include/Base/BaseBuilder.h
    Include/Base/BaseModule.h
    Include/Base/BaseParameter.h
    Include/Base/MotionMidData.h
    Include/Base/PrintLog.h
    Include/Base/SqlPara.h
    Include/Base/Tool/BroadCast.h
    Include/Middleware/BaseCppMain.h
    Include/Middleware/MidBuilder.h
    Include/Middleware/QmlSignal.h
    Include/Middleware/qml_tool.h
    Include/Tools/global_para.h
    Source/Base/BaseBuilder.cpp
    Source/Base/BaseModule.cpp
    Source/Base/BaseParameter.cpp
    Source/Base/MotionMidData.cpp
    Source/Base/PrintLog.cpp
    Source/Base/SqlPara.cpp
    Source/Base/Tool/BroadCast.cpp
    Source/Middleware/BaseCppMain.cpp
    Source/Middleware/MidBuilder.cpp
    Source/Middleware/QmlSignal.cpp
    Source/Middleware/qml_tool.cpp
    Source/Tools/global_para.cpp
)

# 添加 Glog 增强日志系统源文件
glog_add_enhanced_sources(BaseApplication)

target_include_directories(BaseApplication PUBLIC
    Include/Base
    Include/Middleware
    Include/Tools
)

target_compile_definitions(BaseApplication PRIVATE
    BASEAPPLICATION_LIBRARY
)

target_compile_definitions(BaseApplication PUBLIC
    PARA_PATH=${CMAKE_CURRENT_SOURCE_DIR}
    PRO_PATH=${CMAKE_CURRENT_SOURCE_DIR}
    QT_DEPRECATED_WARNINGS QT_DEPRECATED_WARNINGS
    QT_MESSAGELOGCONTEXT QT_MESSAGELOGCONTEXT
    QT_NO_WARNING_OUTPUT
)

# BaseApplication 依赖 BaseStruct
add_dependencies(BaseApplication BaseStruct)

target_link_libraries(BaseApplication PUBLIC
    Qt5::Concurrent
    Qt5::Core
    Qt5::Network
    Qt5::Qml
    Qt5::Quick
    Qt5::Sql
    Qt5::Widgets
    
    # Glog 库 - 使用现代 CMake 目标
    glog::glog
)

if(win32-msvc_x_)
    target_link_libraries(BaseApplication PUBLIC
        DbgHelp
    )

    target_compile_options(BaseApplication
        /utf-8
    )
endif()

if(MSVC)
    target_compile_options(BaseApplication PUBLIC
        /utf-8
    )
endif()

# 使用 glog 提供的宏来复制 DLL 文件到输出目录
glog_copy_dll(BaseApplication)

#install(TARGETS BaseApplication
#    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    FRAMEWORK DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#)

#---------------------------- copy dll & lib after build ------------------------------------
set(CURRENT_TARGET "BaseApplication")
set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CURRENT_TARGET}/${CMAKE_BUILD_TYPE})
#message("${CURRENT_TARGET} dll SOURCE_DIR ---------------: ${SOURCE_DIR}")

set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
set(TARGET_DIR ${BUILD_EXE_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})