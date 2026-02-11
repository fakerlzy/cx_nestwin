cmake_minimum_required(VERSION 3.27)
project(CadMotion VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

# 设置 glog 根目录并包含配置
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_INCLUDE_CURRENT_DIR ON)
 
# Set up AUTOMOC and some sensible defaults for runtime execution
# When using Qt 6.3, you can replace the code block below with
# qt_standard_project_setup()
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)

find_package(QT NAMES Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Network PrintSupport Qml Quick Sql Widgets)

add_library(CadMotion SHARED
    CadMotion_global.h
    Include/MotionControl/CadMotion.h
    Include/MotionControl/MotionControl.h
    # Q_OBJECT headers for MOC processing
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/LayerInfo.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/TemplateLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/PartsLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/BoardLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/NestResult.h
    Source/MotionControl/CadMotion.cpp
    Source/MotionControl/MotionControl.cpp
)

# 添加 glog 增强日志源文件
glog_add_enhanced_sources(CadMotion)

target_include_directories(CadMotion PUBLIC
    Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/Clipper2
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/Clipper2/CPP/Clipper2Lib/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/GSL
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/cppcoro
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/cppcoro/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/eigen-3.4.0
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/concepts
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/meta
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/action
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/algorithm/aux_
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/detail
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/utility
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/experimental/view
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/functional
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/iterator
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/numeric
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/range
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/utility
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/range/v3/view
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/std
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include/std/detail
    ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog/src
)

target_compile_definitions(CadMotion PUBLIC
    CADMOTION_LIBRARY
    QT_DEPRECATED_WARNINGS
)

# CadMotion 依赖 BaseStruct 和 BaseApplication
add_dependencies(CadMotion 
    BaseStruct
    BaseApplication
)

target_link_libraries(CadMotion PUBLIC
    Qt5::Concurrent
    Qt5::Core
    Qt5::Network
    Qt5::PrintSupport
    Qt5::Qml
    Qt5::Quick
    Qt5::Sql
    Qt5::Widgets
    glog::glog
)

# 根据构建类型设置库目录
# 使用生成器表达式来支持多配置生成器（如 Visual Studio）
set(BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/$<IF:$<CONFIG:Debug>,debug,release>)

if(WIN32)
    target_link_libraries(CadMotion PUBLIC
        ${BIN_DIR}/BaseStruct.lib
    )
endif()

# 复制 glog DLL 到输出目录
glog_copy_dll(CadMotion)

#install(TARGETS CadMotion
#    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    FRAMEWORK DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#)

#---------------------------- copy dll & lib after build ------------------------------------
# 注释掉，因为顶层 CMakeLists.txt 已经设置了统一的输出目录到 bin/$<CONFIG>
set(CURRENT_TARGET "CadMotion")

# set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CMAKE_BUILD_TYPE})
# 
# # 根据构建类型设置输出目录
# if(CMAKE_BUILD_TYPE MATCHES "Debug")
#     set(TARGET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/debug)
# else()
#     set(TARGET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/release)
# endif()
# 
# set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
# 
# # 使用标准的CMake命令复制文件
# add_custom_command(TARGET ${CURRENT_TARGET} POST_BUILD
#     COMMAND ${CMAKE_COMMAND} -E make_directory ${TARGET_DIR}
#     COMMAND ${CMAKE_COMMAND} -E copy_if_different 
#         ${SOURCE_DIR}/${CURRENT_TARGET}.dll ${TARGET_DIR}/
#     COMMAND ${CMAKE_COMMAND} -E copy_if_different 
#         ${SOURCE_DIR}/${CURRENT_TARGET}.lib ${TARGET_DIR}/
#     COMMENT "Copying ${CURRENT_TARGET} DLL and LIB files to ${TARGET_DIR}"
# )
