cmake_minimum_required(VERSION 3.27)
project(Cad2dBase VERSION 1.0 LANGUAGES C CXX)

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

add_library(Cad2dBase SHARED
    CPP/DataDraw/data_draw.cpp CPP/DataDraw/data_draw.h
    CPP/DataOperate/data_operate.cpp CPP/DataOperate/data_operate.h
    CPP/DataSource/data_source.cpp CPP/DataSource/data_source.h
    Cad2dBase.cpp Cad2dBase.h
    Cad2dBase_global.h
    # Q_OBJECT headers for MOC processing
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/LayerInfo.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/TemplateLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/PartsLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/BoardLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/NestResult.h
)

# 添加 glog 增强日志源文件
glog_add_enhanced_sources(Cad2dBase)

target_include_directories(Cad2dBase PUBLIC
    Cpp
    Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../dataalgorithm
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
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/DataAlgorithm
)

target_compile_definitions(Cad2dBase PUBLIC
    CAD2DBASE_LIBRARY
    QT_DEPRECATED_WARNINGS
)

# Cad2dBase 依赖 BaseStruct, BaseApplication 和 DataAlgorithm
add_dependencies(Cad2dBase 
    BaseStruct
    BaseApplication
    DataAlgorithm
)

target_link_libraries(Cad2dBase PUBLIC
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

# Resources: 直接使用 picture.qrc 文件
qt5_add_resources(PICTURE_RESOURCES picture.qrc)

# 将生成的资源文件添加到目标
target_sources(Cad2dBase PRIVATE ${PICTURE_RESOURCES})

if(win32-msvc_x_)
    target_link_libraries(Cad2dBase PUBLIC
        DbgHelp
    )

    target_compile_options(Cad2dBase
        /utf-8
    )
endif()

if(MSVC)
    target_compile_options(Cad2dBase PUBLIC
        /utf-8
    )
endif()

# 根据构建类型设置库目录
# 使用生成器表达式来支持多配置生成器（如 Visual Studio）
set(BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/$<IF:$<CONFIG:Debug>,debug,release>)

target_link_libraries(Cad2dBase PUBLIC
    ${BIN_DIR}/BaseStruct.lib
    ${BIN_DIR}/DataAlgorithm.lib
)

# 复制 glog DLL 到输出目录
glog_copy_dll(Cad2dBase)

#---------------------------- copy dll & lib after build ------------------------------------
set(CURRENT_TARGET "Cad2dBase")
set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CURRENT_TARGET}/${CMAKE_BUILD_TYPE})

set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
set(TARGET_DIR ${CAD2DBASE_LIBS_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
set(TARGET_DIR ${BUILD_EXE_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
