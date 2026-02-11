# GlogConfig.cmake
# 简化的 glog 配置文件
#
# 使用方法：
#   set(GLOG_ROOT "path/to/glog_package")
#   include(path/to/glog_package/cmake/GlogConfig.cmake)
#   
#   # 添加 glog 增强日志系统到你的目标
#   # 这个宏会自动：
#   #   1. 链接 glog 库
#   #   2. 添加增强日志系统源文件
#   #   3. 自动定义 MODULE_NAME 为目标名称（用于日志显示）
#   glog_add_enhanced_sources(your_target)
#   
#   # 如果需要自定义模块名，可以在调用宏之后覆盖：
#   # target_compile_definitions(your_target PRIVATE MODULE_NAME="CustomName")

cmake_minimum_required(VERSION 3.10)

# 获取当前文件所在目录
get_filename_component(GLOG_CMAKE_DIR "${CMAKE_CURRENT_LIST_FILE}" PATH)
get_filename_component(GLOG_ROOT "${GLOG_CMAKE_DIR}/.." ABSOLUTE)

# 设置路径
set(GLOG_INCLUDE_DIR "${GLOG_ROOT}/include")

# Glog 增强日志系统源文件
file(GLOB GLOG_ENHANCED_FILES
    "${GLOG_ROOT}/src/enhanced_logging.h"
    "${GLOG_ROOT}/src/enhanced_logging.cpp"
)

# 将增强日志系统的头文件目录添加到包含路径
set(GLOG_ENHANCED_INCLUDE_DIR "${GLOG_ROOT}/src")

# 为多配置生成器（如 Visual Studio）设置库和 DLL 路径
set(GLOG_LIBRARY_DEBUG "${GLOG_ROOT}/lib/Debug/glogd.lib")
set(GLOG_LIBRARY_RELEASE "${GLOG_ROOT}/lib/Release/glog.lib")
set(GLOG_DLL_DEBUG "${GLOG_ROOT}/bin/Debug/glogd.dll")
set(GLOG_DLL_RELEASE "${GLOG_ROOT}/bin/Release/glog.dll")

# 检查文件是否存在
if(NOT EXISTS "${GLOG_INCLUDE_DIR}")
    message(FATAL_ERROR "Glog include directory not found: ${GLOG_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${GLOG_LIBRARY_RELEASE}")
    message(WARNING "Glog Release library not found: ${GLOG_LIBRARY_RELEASE}")
endif()

if(NOT EXISTS "${GLOG_LIBRARY_DEBUG}")
    message(WARNING "Glog Debug library not found: ${GLOG_LIBRARY_DEBUG}")
endif()

# 创建导入目标
if(NOT TARGET glog::glog)
    add_library(glog::glog SHARED IMPORTED)
    
    # 为多配置生成器设置不同配置的属性
    set_target_properties(glog::glog PROPERTIES
        IMPORTED_LOCATION_DEBUG "${GLOG_DLL_DEBUG}"
        IMPORTED_LOCATION_RELEASE "${GLOG_DLL_RELEASE}"
        IMPORTED_LOCATION_RELWITHDEBINFO "${GLOG_DLL_RELEASE}"
        IMPORTED_LOCATION_MINSIZEREL "${GLOG_DLL_RELEASE}"
        IMPORTED_IMPLIB_DEBUG "${GLOG_LIBRARY_DEBUG}"
        IMPORTED_IMPLIB_RELEASE "${GLOG_LIBRARY_RELEASE}"
        IMPORTED_IMPLIB_RELWITHDEBINFO "${GLOG_LIBRARY_RELEASE}"
        IMPORTED_IMPLIB_MINSIZEREL "${GLOG_LIBRARY_RELEASE}"
        INTERFACE_INCLUDE_DIRECTORIES "${GLOG_INCLUDE_DIR};${GLOG_ENHANCED_INCLUDE_DIR}"
    )
    
    # Windows 特定设置
    if(WIN32)
        set_target_properties(glog::glog PROPERTIES
            INTERFACE_COMPILE_DEFINITIONS "GLOG_NO_ABBREVIATED_SEVERITIES;GLOG_USE_GLOG_EXPORT"
        )
        
        # 需要链接的系统库
        set_target_properties(glog::glog PROPERTIES
            INTERFACE_LINK_LIBRARIES "DbgHelp"
        )
    endif()
endif()

# 辅助宏：复制DLL到输出目录
macro(glog_copy_dll target)
    if(WIN32)
        # 使用生成器表达式在构建时选择正确的 DLL
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<$<CONFIG:Debug>:${GLOG_DLL_DEBUG}>$<$<NOT:$<CONFIG:Debug>>:${GLOG_DLL_RELEASE}>"
            $<TARGET_FILE_DIR:${target}>
            COMMENT "Copying glog DLL to output directory for $<CONFIG>"
        )
    endif()
endmacro()

# 设置变量
set(GLOG_FOUND TRUE)
set(GLOG_INCLUDE_DIRS "${GLOG_INCLUDE_DIR};${GLOG_ENHANCED_INCLUDE_DIR}")
set(GLOG_LIBRARIES "${GLOG_LIBRARY}")

# 辅助宏：添加增强 glog 源文件到目标
macro(glog_add_enhanced_sources target)
    # 创建静态库来避免重复定义问题
    if(NOT TARGET glog_enhanced)
        add_library(glog_enhanced STATIC ${GLOG_ENHANCED_FILES})
        target_include_directories(glog_enhanced PUBLIC ${GLOG_ENHANCED_INCLUDE_DIR} ${GLOG_INCLUDE_DIR})
        target_link_libraries(glog_enhanced PUBLIC glog::glog)
        
        # Qt 支持 - 确保能找到 Qt5
        find_package(QT NAMES Qt5 REQUIRED COMPONENTS Core)
        find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)
        target_link_libraries(glog_enhanced PUBLIC Qt${QT_VERSION_MAJOR}::Core)
        
        message(STATUS "Created glog_enhanced static library")
    endif()
    
    # 使用 PUBLIC 让调用者也能访问到 include 路径
    target_link_libraries(${target} PUBLIC glog_enhanced)
    
    # 自动为目标定义 MODULE_NAME 和 ACPP_MODULE_NAME，使用目标名称作为模块名
    # 这样就像 glog.pri 中的 DEFINES += "MODULE_NAME=\\\"$$TARGET\\\"" 一样
    target_compile_definitions(${target} PRIVATE
        MODULE_NAME="${target}"
        ACPP_MODULE_NAME="${target}"
    )
    
    message(STATUS "Added enhanced glog library to ${target}")
    message(STATUS "Set MODULE_NAME=${target} for glog logging")
endmacro()

message(STATUS "Found Glog: ${GLOG_ROOT}")
message(STATUS "  Include: ${GLOG_INCLUDE_DIR}")
message(STATUS "  Library: ${GLOG_LIBRARY}")
if(WIN32)
    message(STATUS "  DLL: ${GLOG_DLL}")
endif()
