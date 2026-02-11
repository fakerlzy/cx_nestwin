cmake_minimum_required(VERSION 3.16)
project(ReadFile VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 定义模块名，用于日志系统 - 从项目名获取
add_definitions(-DMODULE_NAME="${PROJECT_NAME}")
add_definitions(-DACPP_MODULE_NAME="${PROJECT_NAME}")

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
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Gui)

# 设置 glog 根目录并包含其配置
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

add_library(ReadFile SHARED
    CGKShapeList.cpp CGKShapeList.h
    IDataOutput.h
    ReadFile_global.h
    dl_attributes.h
    dl_codes.h
    dl_creationadapter.h
    dl_creationinterface.h
    dl_dxf.cpp dl_dxf.h
    dl_entities.h
    dl_exception.h
    dl_extrusion.h
    dl_global.h
    dl_writer.h
    dl_writer_ascii.cpp dl_writer_ascii.h
    dxfBase.cpp dxfBase.h
    graphMath.cpp graphMath.h
    midDataOut.cpp midDataOut.h
    optimize.cpp optimize.h
    readfile.cpp readfile.h
    shxRead.cpp shxRead.h
    smoothing.cpp smoothing.hpp
    textProcess.cpp textProcess.h
    vbscript.cpp vbscript.h
)

# 添加 Glog 增强日志系统源文件
glog_add_enhanced_sources(ReadFile)

target_include_directories(ReadFile PUBLIC
    Eigen
    Include
    image
    matrix
    numerical
    nurbs
)

target_compile_definitions(ReadFile PUBLIC
    QT_DEPRECATED_WARNINGS
)

#使用 UNICODE 字符集
target_compile_definitions(ReadFile PRIVATE UNICODE _UNICODE)

# ReadFile 依赖 BaseStruct 和 BaseApplication
add_dependencies(ReadFile 
    BaseStruct
    BaseApplication
)

target_link_libraries(ReadFile PUBLIC
    Qt5::Core
    Qt5::Gui
    
    # Glog 库 - 使用现代 CMake 目标
    glog::glog
)

if(win32-msvc_x_)
    target_link_libraries(ReadFile PUBLIC
        DbgHelp
    )

    target_compile_options(ReadFile PRIVATE /utf-8)
endif()

# 使用 glog 提供的宏来复制 DLL 文件到输出目录
glog_copy_dll(ReadFile)

#install(TARGETS ReadFile
#    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    FRAMEWORK DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#)

#---------------------------- copy dll & lib after build ------------------------------------
set(CURRENT_TARGET "ReadFile")
set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CURRENT_TARGET}/${CMAKE_BUILD_TYPE})

set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
set(TARGET_DIR ${BUILD_EXE_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
