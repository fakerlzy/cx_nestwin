cmake_minimum_required(VERSION 3.27)
project(BaseStruct VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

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

add_library(BaseStruct SHARED
        BaseStruct.cpp BaseStruct.h
        BaseStruct_global.h
        Include/DataBasic/BaseGeoUtil.h
        Include/DataBasic/BoardLibrary.h
        Include/DataBasic/CCurve.h
        Include/DataBasic/CDraw.h
        Include/DataBasic/CGroup.h
        Include/DataBasic/CLayer.h
        Include/DataBasic/CLineEx.h
        Include/DataBasic/CPiece.h
        Include/DataBasic/CRectEx.h
        Include/DataBasic/CSortFunc.h
        Include/DataBasic/CadMath.h
        Include/DataBasic/ColorInit.h
        Include/DataBasic/CommonHeader.h
        Include/DataBasic/ElementArc.h
        Include/DataBasic/ElementBase.h
        Include/DataBasic/ElementBezier.h
        Include/DataBasic/ElementCircle.h
        Include/DataBasic/ElementEllipse.h
        Include/DataBasic/ElementImage.h
        Include/DataBasic/ElementPoint.h
        Include/DataBasic/ElementPolyline.h
        Include/DataBasic/ElementSpline.h
        Include/DataBasic/ElementText.h
        Include/DataBasic/FiberLaserTech.h
        Include/DataBasic/ImageProvider.h
        Include/DataBasic/LayerInfo.h
        Include/DataBasic/NestResult.h
        Include/DataBasic/PartsLibrary.h
        Include/DataBasic/TemplateLibrary.h
        Include/DataBasic/global.h
        Include/LightDB/MxDatabase.h
        Include/LightDB/MxElemIdManager.h
        Include/LightDB/MxElement.h
        Include/LightDB/MxElementId.h
        Include/LightDB/MxElementRec.h
        Include/LightDB/MxElementTable.h
        Include/SPLineSrc/CBSpline_1.h
        Include/SPLineSrc/parson.h
        Include/SPLineSrc/tinyspline.h
        Include/SPLineSrc/tinysplinecxx.h
        Source/DataBasic/BaseGeoUtil.cpp
        Source/DataBasic/BoardLibrary.cpp
        Source/DataBasic/CCurve.cpp
        Source/DataBasic/CDraw.cpp
        Source/DataBasic/CGroup.cpp
        Source/DataBasic/CLayer.cpp
        Source/DataBasic/CLineEx.cpp
        Source/DataBasic/CPiece.cpp
        Source/DataBasic/CRectEx.cpp
        Source/DataBasic/CSortFunc.cpp
        Source/DataBasic/CadMath.cpp
        Source/DataBasic/ColorInit.cpp
        Source/DataBasic/CommonHeader.cpp
        Source/DataBasic/ElementArc.cpp
        Source/DataBasic/ElementBase.cpp
        Source/DataBasic/ElementBezier.cpp
        Source/DataBasic/ElementCircle.cpp
        Source/DataBasic/ElementEllipse.cpp
        Source/DataBasic/ElementImage.cpp
        Source/DataBasic/ElementPoint.cpp
        Source/DataBasic/ElementPolyline.cpp
        Source/DataBasic/ElementSpline.cpp
        Source/DataBasic/ElementText.cpp
        Source/DataBasic/FiberLaserTech.cpp
        Source/DataBasic/ImageProvider.cpp
        Source/DataBasic/LayerInfo.cpp
        Source/DataBasic/NestResult.cpp
        Source/DataBasic/PartsLibrary.cpp
        Source/DataBasic/TemplateLibrary.cpp
        Source/DataBasic/global.cpp
        Source/LightDB/MxDatabase.cpp
        Source/LightDB/MxElemIdManager.cpp
        Source/LightDB/MxElement.cpp
        Source/LightDB/MxElementId.cpp
        Source/LightDB/MxElementRec.cpp
        Source/LightDB/MxElementTable.cpp
        Source/SPLineSrc/CBSpline_1.cpp
        Source/SPLineSrc/parson.cpp
        Source/SPLineSrc/tinyspline.cpp
        Source/SPLineSrc/tinysplinecxx.cpp
)

# 添加 Glog 增强日志系统源文件
glog_add_enhanced_sources(BaseStruct)

target_include_directories(BaseStruct PUBLIC
        Include
)

target_compile_definitions(BaseStruct PUBLIC
        BASESTRUCT_LIBRARY
        QT_DEPRECATED_WARNINGS
)

target_link_libraries(BaseStruct PUBLIC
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

# Resources:
set(font_resource_files
        "Font/伪单线.ttf"
)

#qt5_add_resources(RESOURCES ${CMAKE_CURRENT_SOURCE_DIR}/${font_resource_files} ${CMAKE_CURRENT_SOURCE_DIR}/Font/font.qrc)
qt5_add_resources(RESOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Font/font.qrc)

target_sources(BaseStruct PRIVATE ${RESOURCES})

if (win32-msvc_x_)
    target_link_libraries(BaseStruct PUBLIC
            DbgHelp
    )

    target_compile_options(BaseStruct
            /utf-8
    )
endif ()

# 使用 glog 提供的宏来复制 DLL 文件到输出目录
glog_copy_dll(BaseStruct)

#install(TARGETS BaseStruct
#    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    FRAMEWORK DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#)

#---------------------------- copy dll & lib after build ------------------------------------
set(CURRENT_TARGET "BaseStruct")
set(SOURCE_DIR ${CMAKE_BINARY_DIR}/${CURRENT_TARGET}/${CMAKE_BUILD_TYPE})
#message("BaseStruct SOURCE_DIR : ${SOURCE_DIR}")

set(FILE_NAMES "${CURRENT_TARGET}.dll" "${CURRENT_TARGET}.lib")
set(TARGET_DIR ${CAD2DBASE_LIBS_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
set(TARGET_DIR ${CADMOTION_LIBS_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
set(TARGET_DIR ${DATAALGO_LIBS_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})
set(TARGET_DIR ${BUILD_EXE_DIR})
#copy_files_after_build(${CURRENT_TARGET} ${SOURCE_DIR} "${FILE_NAMES}" ${TARGET_DIR})

#---------------------------- copy header after build ------------------------------------
#set(SOURCE_HEADER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Include)

#set(DEST_HEADER_DIR ${CAD2DBASE_LIBS_INC_DIR}/${CURRENT_TARGET})
#add_custom_command(TARGET ${CURRENT_TARGET} POST_BUILD
 #       COMMAND ${CMAKE_COMMAND} -E make_directory ${DEST_HEADER_DIR}
#        COMMAND ${CMAKE_COMMAND} -E copy_directory ${SOURCE_HEADER_DIR} ${DEST_HEADER_DIR}
 #       COMMENT "Copying files from ${SOURCE_HEADER_DIR} to ${DEST_HEADER_DIR} if newer"
#)

#set(DEST_HEADER_DIR ${DATAALGO_LIBS_INC_DIR}/${CURRENT_TARGET})
#add_custom_command(TARGET ${CURRENT_TARGET} POST_BUILD
     #   COMMAND ${CMAKE_COMMAND} -E make_directory ${DEST_HEADER_DIR}
     #   COMMAND ${CMAKE_COMMAND} -E copy_directory ${SOURCE_HEADER_DIR} ${DEST_HEADER_DIR}
     #   COMMENT "Copying files from ${SOURCE_HEADER_DIR} to ${DEST_HEADER_DIR} if newer"
#)

#set(DEST_HEADER_DIR ${CAD2D_LIBS_INC_DIR}/${CURRENT_TARGET})
#set(DEST_HEADER_DIR ${CAD2D_LIBS_INC_DIR}/)
#add_custom_command(TARGET ${CURRENT_TARGET} POST_BUILD
      #  COMMAND ${CMAKE_COMMAND} -E make_directory ${DEST_HEADER_DIR}
    #    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SOURCE_HEADER_DIR} ${DEST_HEADER_DIR}
    #    COMMENT "Copying files from ${SOURCE_HEADER_DIR} to ${DEST_HEADER_DIR} if newer"
#)
