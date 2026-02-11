# FindGlog.cmake
# 查找 glog 库的 CMake 模块
#
# 使用方法：
#   find_package(Glog REQUIRED)
#   target_link_libraries(your_target glog::glog)
#
# 定义的变量：
#   GLOG_FOUND          - 是否找到 glog
#   GLOG_INCLUDE_DIRS   - glog 头文件目录
#   GLOG_LIBRARIES      - glog 库文件
#   GLOG_VERSION        - glog 版本
#
# 定义的目标：
#   glog::glog - 导入目标

cmake_minimum_required(VERSION 3.10)

# 查找头文件
find_path(GLOG_INCLUDE_DIR
    NAMES glog/logging.h
    HINTS
        ${GLOG_ROOT}/include
        ${CMAKE_CURRENT_LIST_DIR}/../include
    PATHS
        /usr/include
        /usr/local/include
        /opt/local/include
        /sw/include
)

# 查找库文件
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(GLOG_LIB_NAME glogd)
    set(GLOG_DLL_NAME glogd.dll)
else()
    set(GLOG_LIB_NAME glog)
    set(GLOG_DLL_NAME glog.dll)
endif()

find_library(GLOG_LIBRARY
    NAMES ${GLOG_LIB_NAME}
    HINTS
        ${GLOG_ROOT}/lib/${CMAKE_BUILD_TYPE}
        ${CMAKE_CURRENT_LIST_DIR}/../lib/${CMAKE_BUILD_TYPE}
        ${CMAKE_CURRENT_LIST_DIR}/../lib/Release
        ${CMAKE_CURRENT_LIST_DIR}/../lib/Debug
    PATHS
        /usr/lib
        /usr/local/lib
        /opt/local/lib
        /sw/lib
)

# 查找DLL文件（Windows）
if(WIN32)
    find_file(GLOG_DLL
        NAMES ${GLOG_DLL_NAME}
        HINTS
            ${GLOG_ROOT}/bin/${CMAKE_BUILD_TYPE}
            ${CMAKE_CURRENT_LIST_DIR}/../bin/${CMAKE_BUILD_TYPE}
            ${CMAKE_CURRENT_LIST_DIR}/../bin/Release
            ${CMAKE_CURRENT_LIST_DIR}/../bin/Debug
    )
endif()

# 检查是否找到
include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Glog
    REQUIRED_VARS GLOG_LIBRARY GLOG_INCLUDE_DIR
    VERSION_VAR GLOG_VERSION
)

if(GLOG_FOUND)
    set(GLOG_LIBRARIES ${GLOG_LIBRARY})
    set(GLOG_INCLUDE_DIRS ${GLOG_INCLUDE_DIR})
    
    # 创建导入目标
    if(NOT TARGET glog::glog)
        add_library(glog::glog SHARED IMPORTED)
        
        set_target_properties(glog::glog PROPERTIES
            IMPORTED_LOCATION "${GLOG_DLL}"
            IMPORTED_IMPLIB "${GLOG_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${GLOG_INCLUDE_DIR}"
        )
        
        # Windows 特定设置
        if(WIN32)
            set_target_properties(glog::glog PROPERTIES
                INTERFACE_COMPILE_DEFINITIONS "GLOG_NO_ABBREVIATED_SEVERITIES;GLOG_USE_GLOG_EXPORT"
            )
        endif()
    endif()
    
    # 定义辅助宏来复制DLL
    if(WIN32 AND GLOG_DLL)
        macro(glog_copy_dll target)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${GLOG_DLL}"
                $<TARGET_FILE_DIR:${target}>
                COMMENT "Copying glog DLL to output directory"
            )
        endmacro()
    else()
        macro(glog_copy_dll target)
            # 非Windows平台不需要复制DLL
        endmacro()
    endif()
endif()

mark_as_advanced(GLOG_INCLUDE_DIR GLOG_LIBRARY GLOG_DLL)
