cmake_minimum_required(VERSION 3.27)
project(DataAlgorithm VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOMOC ON)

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
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Network PrintSupport Qml Quick Sql Widgets)

# 设置 glog 根目录并包含其配置
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

if(MSVC)
    add_compile_options(/wd5045)
endif()

add_library(DataAlgorithm SHARED
    DataAlgorithm_global.h
    Include/BusinessUtility.h
    Include/CoEdgeAlgo.h
    Include/ContourHierarchy.h
    Include/ContourHierarchyImpl.h
    # Q_OBJECT headers for MOC processing
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/LayerInfo.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/TemplateLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/PartsLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/BoardLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include/DataBasic/NestResult.h
    Include/CurveOptm/IDataOutput.h
    Include/CurveOptm/dl_attributes.h
    Include/CurveOptm/dl_codes.h
    Include/CurveOptm/dl_creationadapter.h
    Include/CurveOptm/dl_creationinterface.h
    Include/CurveOptm/dl_dxf.h
    Include/CurveOptm/dl_entities.h
    Include/CurveOptm/dl_exception.h
    Include/CurveOptm/dl_extrusion.h
    Include/CurveOptm/dl_global.h
    Include/CurveOptm/dl_writer.h
    Include/CurveOptm/dl_writer_ascii.h
    Include/CurveOptm/dxfBase.h
    Include/CurveOptm/midDataOut.h
    Include/CurveOptm/shxRead.h
    Include/CurveOptm/smoothing.hpp
    Include/CurveOptm/vbscript.h
    Include/CutAndHealAlgo.h
    Include/DuplicateEdgeRemoveAlgo.h
    Include/EdgeCombineAlgo.h
    Include/EdgeCutAlgo.h
    Include/EdgeExtensionAlgo.h
    Include/EllipseSplitor.h
    Include/FillAlg.h
    Include/FlyCut.h
    Include/GeoUtility.h
    Include/ObstacleAvoidAlgo.h
    Include/PolygonBridgeAlgo.h
    Include/PolygonSegInterImpl.h
    Include/PolygonSplitAlgo.h
    Include/RTree.h
    Include/RingCutAlgo.h
    Include/SortAlgo.h
    Include/TechParams.h
    Include/clipper2/clipper.h
    Include/clipper2/clipper.core.h
    Include/clipper2/clipper.engine.h
    Include/clipper2/clipper.export.h
    Include/clipper2/clipper.minkowski.h
    Include/clipper2/clipper.offset.h
    Include/clipper2/clipper.rectclip.h
    Include/clipper2/clipper.simplify.hpp
    Include/clipper2/clipper.version.h
    Include/curveOptimization.h
    Include/unordered_dense.h
    Source/BusinessUtility.cpp
    Source/CoEdgeAlgo.cpp
    Source/ContourHierarchy.cpp
    Source/ContourHierarchyImpl.cpp
    Source/CurveOptm/DataOutput.cpp
    Source/CurveOptm/dl_dxf.cpp
    Source/CurveOptm/dl_writer_ascii.cpp
    Source/CurveOptm/dxfBase.cpp
    Source/CurveOptm/midDataOut.cpp
    Source/CurveOptm/shxRead.cpp
    Source/CurveOptm/smoothing.cpp
    Source/CurveOptm/vbscript.cpp
    Source/CutAndHealAlgo.cpp
    Source/DuplicateEdgeRemoveAlgo.cpp
    Source/EdgeCombineAlgo.cpp
    Source/EdgeCutAlgo.cpp
    Source/EdgeExtensionAlgo.cpp
    Source/EllipseSplitor.cpp
    Source/FillAlg.cpp
    Source/FlyCut.cpp
    Source/GeoUtility.cpp
    Source/ObstacleAvoidAlgo.cpp
    Source/PolygonBridgeAlgo.cpp
    Source/PolygonSegInterImpl.cpp
    Source/PolygonSplitAlgo.cpp
    Source/RingCutAlgo.cpp
    Source/SortAlgo.cpp
    Source/clipper2/clipper.engine.cpp
    Source/clipper2/clipper.offset.cpp
    Source/clipper2/clipper.rectclip.cpp
    Source/clipper2/clipper.simplify.cpp
    Source/curveOptimization.cpp
)

# 添加 Glog 增强日志系统源文件
glog_add_enhanced_sources(DataAlgorithm)

target_include_directories(DataAlgorithm PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Eigen
    ${CMAKE_CURRENT_SOURCE_DIR}/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Include/clipper2
    ${CMAKE_CURRENT_SOURCE_DIR}/image
    ${CMAKE_CURRENT_SOURCE_DIR}/matrix
    ${CMAKE_CURRENT_SOURCE_DIR}/numerical
    ${CMAKE_CURRENT_SOURCE_DIR}/nurbs
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct
    ${CMAKE_CURRENT_SOURCE_DIR}/../basestruct/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty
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
)

# 根据构建类型设置库目录
# 使用生成器表达式来支持多配置生成器（如 Visual Studio）
set(BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/$<IF:$<CONFIG:Debug>,debug,release>)

link_directories(${BIN_DIR})

target_compile_definitions(DataAlgorithm PUBLIC
    DATA_ALGORITHM_LIBRARY
    QT_DEPRECATED_WARNINGS
)

# DataAlgorithm 依赖 BaseStruct 和 BaseApplication
add_dependencies(DataAlgorithm 
    BaseStruct
    BaseApplication
)

target_link_libraries(DataAlgorithm PUBLIC
    Qt5::Concurrent
    Qt5::Core
    Qt5::Network
    Qt5::PrintSupport
    Qt5::Qml
    Qt5::Quick
    Qt5::Sql
    Qt5::Widgets
    
    # Glog 库 - 使用现代 CMake 目标
    glog::glog
)

# 链接 BaseStruct 库
if(WIN32)
    target_link_libraries(DataAlgorithm PUBLIC
        ${BIN_DIR}/BaseStruct.lib
    )
endif()

if(MSVC)
    target_compile_options(DataAlgorithm PUBLIC
        /utf-8
    )
endif()

# 使用 glog 提供的宏来复制 DLL 文件到输出目录
glog_copy_dll(DataAlgorithm)


#---------------------------- copy dll & lib after build ------------------------------------
set(CURRENT_TARGET "DataAlgorithm")
set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CURRENT_TARGET}/${CMAKE_BUILD_TYPE})

install(
    FILES ${SOURCE_DIR}/${CURRENT_TARGET}.dll
    FILES ${SOURCE_DIR}/${CURRENT_TARGET}.lib
    DESTINATION ${CMAKE_INSTALL_PREFIX}
    #DESTINATION ${BUILD_EXE_DIR}
)

# 创建自定义目标，用于执行安装操作
add_custom_target(install_after_build
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target install
    DEPENDS ${CURRENT_TARGET}
)

set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    list(APPEND FILE_NAMES "${CURRENT_TARGET}.pdb")
endif()
set(TARGET_DIR ${CAD2DBASE_LIBS_DIR})
set(TARGET_DIR ${BUILD_EXE_DIR})