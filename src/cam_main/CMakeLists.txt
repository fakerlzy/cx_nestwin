# 定义一个函数用于递归查找包含头文件的目录
function(find_header_directories root_dir result)
    file(GLOB_RECURSE all_headers "${root_dir}/*.h" "${root_dir}/*.hpp")
    set(header_dirs "")
    foreach(header ${all_headers})
        get_filename_component(dir ${header} DIRECTORY)
        list(FIND header_dirs ${dir} index)
        if(index EQUAL -1)
            list(APPEND header_dirs ${dir})
        endif()
    endforeach()
    set(${result} ${header_dirs} PARENT_SCOPE)
endfunction()

cmake_minimum_required(VERSION 3.16)
project(MaxLaserCam VERSION 1.0 LANGUAGES C CXX)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CAM_MAIN_PATH "${CMAKE_CURRENT_SOURCE_DIR}")
set(MAX_PATH "${CAM_MAIN_PATH}/MaxLaserCam")
set(FRAME_PATH "${CAM_MAIN_PATH}/AppMainFram")
set(PARAM_PATH "${CAM_MAIN_PATH}/ParamMge")
set(PROCESS_PATH "${CAM_MAIN_PATH}/ProcessCad2D")
set(FILE_MNG_PATH "${CAM_MAIN_PATH}/FileMgeCad2D")
set(NEST_PATH "${CAM_MAIN_PATH}/NestCad2D")
set(VISION_PATH "${CAM_MAIN_PATH}/VisionCad2D")
set(CAD_PATH "${CAM_MAIN_PATH}/Cad2D")
set(GLOG_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")

add_definitions(-DPARA_PATH=${CAM_MAIN_PATH})
add_definitions(-DPRO_PATH=${CAM_MAIN_PATH})
add_definitions(-DApp_PATH=${CAM_MAIN_PATH})

# 定义模块名，用于日志系统 - 从项目名获取
add_definitions(-DMODULE_NAME="${PROJECT_NAME}")
add_definitions(-DACPP_MODULE_NAME="${PROJECT_NAME}")

# 定义软件名称，用于加载 QML 资源 (qrc:/MaxLaserCam/main.qml)
# 这个定义在 QMake 中是 DEFINES += SOFTWARE=$${TARGET}
add_definitions(-DSOFTWARE=${PROJECT_NAME})

# Qt 相关定义 - 对应 QMake 的 DEFINES
add_definitions(-DQT_DEPRECATED_WARNINGS)
add_definitions(-DQT_NO_WARNING_OUTPUT)
add_definitions(-DQT_MESSAGELOGCONTEXT)  # 日志完整信息（文件名、行号）
add_definitions(-DJHQML_PATH="qrc:///")  # QML 资源路径

find_package(QT NAMES Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Concurrent Gui Network OpenGL Qml Quick Sql Widgets SerialPort)

# 设置 glog 根目录并包含其配置 - 参考 glog 示例
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

# 定义 QRC 文件列表，递归搜索所有 QRC 资源文件
file(GLOB_RECURSE QRC_FILES "*.qrc")
# 添加 communication 模块的资源文件
set(COMMUNICATION_QRC "${CMAKE_CURRENT_SOURCE_DIR}/../../src/communication/communication.qrc")
if(EXISTS ${COMMUNICATION_QRC})
    list(APPEND QRC_FILES ${COMMUNICATION_QRC})
endif()
qt5_add_resources(QT_RESOURCES_FILES ${QRC_FILES})

#set(LIBS_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/Libs/Include")
#find_header_directories(${LIBS_INCLUDE_ROOT} LIBS_INCLUDE_DIRS)

#set(CAD2D_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/CPP")
#find_header_directories(${CAD2D_INCLUDE_ROOT} CAD2D_INCLUDE_DIRS)

set(CAD2D_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/CPP")
find_header_directories(${CAD2D_INCLUDE_ROOT} CAD2D_INCLUDE_DIRS)

set(CAD2D_THIRD_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/Libs/Include/ThirdParty")
find_header_directories(${CAD2D_THIRD_INCLUDE_ROOT} CAD2D_THIRD_INCLUDE_DIRS)

#set(MAIN_FRAME_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/AppMainFram/Include")
#find_header_directories(${MAIN_FRAME_INCLUDE_ROOT} MAIN_FRAME_INCLUDE_DIRS)

#set(MAX_LASER_CAM_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/cam_main/MaxLaserCam")
#find_header_directories(${MAX_LASER_CAM_INCLUDE_ROOT} MAX_LASER_CAM_INCLUDE_DIRS)

#set(NEST_CAD2D_INCLUDE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/cam_main/NestCad2D/CPP")
#find_header_directories(${NEST_CAD2D_INCLUDE_ROOT} NEST_CAD2D_INCLUDE_DIRS)

set(INCLUDE_DIRS 
    ${LIBS_INCLUDE_DIRS}
    ${MAIN_FRAME_INCLUDE_DIRS}
    ${PROCESS_CAD2D_INCLUDE_DIRS}
    ${CAD2D_INCLUDE_DIRS}
    ${CAD2D_THIRD_INCLUDE_DIRS}
    ${FILE_MNG_CAD2D_INCLUDE_DIRS}
    ${MAX_LASER_CAM_INCLUDE_DIRS}
    ${PARAM_MNG_INCLUDE_DIRS}
    ${NEST_CAD2D_INCLUDE_DIRS}
    ${VISION_CAD2D_INCLUDE_DIRS}
)
list(REMOVE_DUPLICATES INCLUDE_DIRS)

include_directories(
    ${INCLUDE_DIRS}

    #MaxLaserCam
    ${CMAKE_CURRENT_SOURCE_DIR}/MaxLaserCam
    ${CMAKE_CURRENT_SOURCE_DIR}/MaxLaserCam/CPP/Interface
    ${CMAKE_CURRENT_SOURCE_DIR}/MaxLaserCam/CPP/Tools

    #AppMainFram - 使用 nestwin/include/BaseApplication 目录
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseApplication
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseApplication/Base
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseApplication/Middleware
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseApplication/Tools

    # 使用最外层统一的 include 目录
    # 注意: include/BaseStruct 是符号链接，指向 src/basestruct/Include
    # 从 src/cam_main 到项目根的 include 目录需要上两级
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/eigen-3.4.0
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/cppcoro
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/cppcoro/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/range-v3/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/GSL
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/Clipper2
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include/BaseStruct/ThirdParty/Clipper2/CPP/Clipper2Lib/include
    
    # basestruct 源码头文件目录，用于解析相对路径 include，如 "DataBasic/CLineEx.h"
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include

    #Cad2D - 本地源码目录
    ${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/Cad2D/CPP

    #FileMgeCad2D
    ${CMAKE_CURRENT_SOURCE_DIR}/FileMgeCad2D/CPP

    #NestCad2D
    ${CMAKE_CURRENT_SOURCE_DIR}/NestCad2D/CPP
    ${CMAKE_CURRENT_SOURCE_DIR}/NestCad2D/CPP/Nest/clipper2
    ${CMAKE_CURRENT_SOURCE_DIR}/NestCad2D/CPP/Nest/cmath
    ${CMAKE_CURRENT_SOURCE_DIR}/NestCad2D/CPP/Nest

    #ParamMge
    ${CMAKE_CURRENT_SOURCE_DIR}/ParamMge/CPP
    ${CMAKE_CURRENT_SOURCE_DIR}/ParamMge/CPP/Interface/

    #ProcessCad2D
    ${CMAKE_CURRENT_SOURCE_DIR}/ProcessCad2D/CPP

    ${CMAKE_CURRENT_SOURCE_DIR}/VisionCad2D/CPP

    # Communication - 串口通讯模块
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/communication
)

file(GLOB MAIN_FRAME_FILES
    AppMainFram/Include/Base/*.h
    AppMainFram/Include/Middleware/*.h
    AppMainFram/Include/Middleware/*.h
    AppMainFram/BaseApplication.cpp 
)

file(GLOB CAD2D_H_FILES
   Cad2D/CPP/*.h
)

file(GLOB CAD2D_LIB_H_FILES
   Cad2D/Libs/Include/BaseStruct_global.h
   Cad2D/Libs/Include/DataBasic/*.h
   Cad2D/Libs/Include/LightDB/*.h
   Cad2D/Libs/Include/Tools/*.h
)

file(GLOB PARAM_MNG_FILES
    ParamMge/CPP/Interface/ParamMge.cpp 
    ParamMge/CPP/Interface/ParamMge.h
)

file(GLOB FILE_MNG_FILES
    FileMgeCad2D/CPP/*.h
    FileMgeCad2D/CPP/*.cpp
)

file(GLOB PROCESS_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/ProcessCad2D/CPP/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ProcessCad2D/CPP/*.cpp
)

file(GLOB VISION_FILES
    VisionCad2D/CPP/*.h
    VisionCad2D/CPP/*.cpp
)

file(GLOB NEST_FILES
    NestCad2D/CPP/*.h
    NestCad2D/CPP/*.cpp
)
list(REMOVE_ITEM NEST_FILES "NestCad2D/CPP/main_nest.cpp")

file(GLOB MAX_CAM_FILES
    MaxLaserCam/CPP/*.h
    MaxLaserCam/CPP/*.cpp
)

add_executable(MaxLaserCam WIN32 
    ${QT_RESOURCES_FILES}
    
    # Windows 资源文件 - 用于设置应用程序图标
    #${CMAKE_CURRENT_SOURCE_DIR}/MaxLaserCam.rc

    #${MAIN_FRAME_FILES}
    #${CAD2D_H_FILES}
    #${CAD2D_LIB_H_FILES}
    #${FILE_MNG_FILES}
    #${PROCESS_FILES}
    #${VISION_FILES}
    #${NEST_FILES}
    #${PARAM_MNG_FILES}
    #${MAX_CAM_FILES}

    # 注意：BaseBuilder, BaseModule, BaseCppMain, MidBuilder, QmlTool, global_para 等
    # 已经在 BaseApplication.dll 中导出，这里不应该重复包含它们的头文件，
    # 否则 MOC 会尝试生成重复的 staticMetaObject 定义
    AppMainFram/BaseApplication.cpp  AppMainFram/BaseApplication.h
    AppMainFram/Global.h

    Cad2D/CPP/Cad2dBase_global.h
    Cad2D/CPP/CadMotion_global.h
    Cad2D/CPP/CadNest_global.h
    Cad2D/CPP/DataDraw/data_draw.h
    Cad2D/CPP/DataOperate/data_operate.h
    Cad2D/CPP/DataSource/data_source.h
    Cad2D/CPP/MotionControl/CadMotion.h
    Cad2D/CPP/MotionControl/motionControl.h
    Cad2D/CPP/ReadFile/readfile.h
    Cad2D/CPP/ReadFile_global.h
    # 使用最外层统一的 include 目录中的头文件
    # 这些头文件现在从 ${CMAKE_SOURCE_DIR}/include 引入，不再使用 Cad2D/Libs/Include
    
    # 添加来自 basestruct 的包含 Q_OBJECT 宏的头文件,以便 AUTOMOC 处理
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include/DataBasic/LayerInfo.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include/DataBasic/TemplateLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include/DataBasic/PartsLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include/DataBasic/BoardLibrary.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/basestruct/Include/DataBasic/NestResult.h

    FileMgeCad2D/CPP/DataDraw/file_mge_draw_2d.cpp  FileMgeCad2D/CPP/DataDraw/file_mge_draw_2d.h
    FileMgeCad2D/CPP/DataOperate/file_mge_operate_2d.cpp  FileMgeCad2D/CPP/DataOperate/file_mge_operate_2d.h
    FileMgeCad2D/CPP/DataSource/file_mge_source_2d.cpp  FileMgeCad2D/CPP/DataSource/file_mge_source_2d.h
    FileMgeCad2D/CPP/QmlShow/file_mge_imageprovider_2d.h
    FileMgeCad2D/CPP/QmlShow/file_mge_qmlcad_2d.cpp  FileMgeCad2D/CPP/QmlShow/file_mge_qmlcad_2d.h
    FileMgeCad2D/CPP/file_mge_cad_2d.cpp  FileMgeCad2D/CPP/file_mge_cad_2d.h

    NestCad2D/CPP/DataDraw/nest_draw_2d.cpp  NestCad2D/CPP/DataDraw/nest_draw_2d.h
    NestCad2D/CPP/DataOperate/nest_operate_2d.cpp  NestCad2D/CPP/DataOperate/nest_operate_2d.h
    NestCad2D/CPP/DataSource/nest_source_2d.cpp  NestCad2D/CPP/DataSource/nest_source_2d.h
    NestCad2D/CPP/Nest/basic_placement_rules.h
    NestCad2D/CPP/Nest/cmath/appr_rect_math.h
    NestCad2D/CPP/Nest/cmath/envelope_math.h
    NestCad2D/CPP/Nest/cmath/global_math.h
    NestCad2D/CPP/Nest/cmath/hull_math.h
    NestCad2D/CPP/Nest/cmath/rect_math.h
    NestCad2D/CPP/Nest/config_para.h
    NestCad2D/CPP/Nest/data_unit.h
    NestCad2D/CPP/Nest/global.h
    NestCad2D/CPP/Nest/local_nest_alg.h
    NestCad2D/CPP/Nest/nfp_alg.h
    NestCad2D/CPP/Nest/process_geo_shapes_alg.h
    NestCad2D/CPP/Nest/result_unit.h
    NestCad2D/CPP/Nest/unit_mgr.h
    NestCad2D/CPP/QmlShow/nest_qmlcad_2d.cpp  NestCad2D/CPP/QmlShow/nest_qmlcad_2d.h
    NestCad2D/CPP/nest_cad_2d.cpp  NestCad2D/CPP/nest_cad_2d.h

    ParamMge/CPP/Interface/ParamMge.cpp  ParamMge/CPP/Interface/ParamMge.h

    ProcessCad2D/CPP/DataDraw/process_draw_2d.cpp  ProcessCad2D/CPP/DataDraw/process_draw_2d.h
    ProcessCad2D/CPP/DataOperate/process_operate_2d.cpp  ProcessCad2D/CPP/DataOperate/process_operate_2d.h
    ProcessCad2D/CPP/DataSource/process_source_2d.cpp  ProcessCad2D/CPP/DataSource/process_source_2d.h
    ProcessCad2D/CPP/QmlShow/process_qmlcad_2d.cpp  ProcessCad2D/CPP/QmlShow/process_qmlcad_2d.h
    ProcessCad2D/CPP/process_cad_2d.cpp  ProcessCad2D/CPP/process_cad_2d.h

    VisionCad2D/CPP/DataDraw/vision_draw_2d.cpp  VisionCad2D/CPP/DataDraw/vision_draw_2d.h
    VisionCad2D/CPP/DataOperate/vision_operate_2d.cpp  VisionCad2D/CPP/DataOperate/vision_operate_2d.h
    VisionCad2D/CPP/DataSource/vision_source_2d.cpp  VisionCad2D/CPP/DataSource/vision_source_2d.h
    VisionCad2D/CPP/QmlShow/vision_qmlcad_2d.cpp  VisionCad2D/CPP/QmlShow/vision_qmlcad_2d.h
    VisionCad2D/CPP/vision_cad_2d.cpp  VisionCad2D/CPP/vision_cad_2d.h

   MaxLaserCam/CPP/Interface/MaxLaserCam.cpp MaxLaserCam/CPP/Interface/MaxLaserCam.h
   MaxLaserCam/CPP/Tools/acppmain.cpp MaxLaserCam/CPP/Tools/acppmain.h
   MaxLaserCam/CPP/main.cpp
)

# 设置可执行文件输出名称
set_target_properties(MaxLaserCam PROPERTIES OUTPUT_NAME "NestWin_MaxPhotonics")

# 添加 Glog 增强日志系统源文件
glog_add_enhanced_sources(MaxLaserCam)

# 添加依赖关系，确保在编译主程序前先编译所有依赖模块
# 这样在 Visual Studio 中点击"开始编译"时会自动按顺序编译所有依赖
add_dependencies(MaxLaserCam
    BaseStruct
    BaseApplication
    DataAlgorithm
    Cad2dBase
    CadMotion
    CadNest
    ReadFile
)

target_link_libraries(MaxLaserCam PRIVATE DbgHelp)
target_compile_options(MaxLaserCam PUBLIC /utf-8)

# 添加 /FS 标志以支持多个编译器进程同时写入 PDB 文件
if(MSVC)
    target_compile_options(MaxLaserCam PRIVATE /FS)
endif()

# 为 Release 版本生成 PDB 文件
if(MSVC)
    target_compile_options(MaxLaserCam PRIVATE 
        $<$<CONFIG:Release>:/Zi>
    )
    target_link_options(MaxLaserCam PRIVATE 
        $<$<CONFIG:Release>:/DEBUG>
        $<$<CONFIG:Release>:/OPT:REF>
        $<$<CONFIG:Release>:/OPT:ICF>
    )
endif()

message("顶级 CMakeLists.txt 文件所在源目录: ${CMAKE_SOURCE_DIR}")
message("顶级构建目录: ${CMAKE_BINARY_DIR}")
message("当前 CMakeLists.txt 所在目录: ${CMAKE_CURRENT_SOURCE_DIR}")
message("include 目录路径: ${CMAKE_SOURCE_DIR}/include")
message("验证 include 目录是否存在: ${CMAKE_SOURCE_DIR}/include")

# 根据构建配置选择库文件目录 (debug 或 release)
# 使用生成器表达式来支持多配置生成器（如 Visual Studio）
set(CAD_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/$<IF:$<CONFIG:Debug>,debug,release>)

message("库文件目录: ${CAD_LIB_DIR}")

link_directories(
    ${CAD_LIB_DIR}
    # 注意：glog 的库文件路径由 glog::glog 目标自动处理
)

target_link_libraries(MaxLaserCam PRIVATE
    ${CAD_LIB_DIR}/BaseApplication.lib
    ${CAD_LIB_DIR}/BaseStruct.lib
    ${CAD_LIB_DIR}/Cad2dBase.lib
    ${CAD_LIB_DIR}/CadMotion.lib
    ${CAD_LIB_DIR}/CadNest.lib
    ${CAD_LIB_DIR}/DataAlgorithm.lib
    ${CAD_LIB_DIR}/ReadFile.lib

    # gmp 和 mpfr 库可能不存在于 release 目录,暂时注释
    # ${CAD_LIB_DIR}/gmp.lib
    # ${CAD_LIB_DIR}/mpfr.lib

    Qt5::Qml 
    Qt5::Quick 
    Qt5::Network 
    Qt5::OpenGL 
    Qt5::Widgets 
    Qt5::Core 
    Qt5::Gui 
    Qt5::Sql 
    Qt5::Concurrent
    
    # Glog 库 - 使用现代 CMake 目标
    glog::glog
    
    # 串口通讯库
    Qt5::SerialPort
)

# 使用 glog 提供的宏来复制 DLL 文件到输出目录
glog_copy_dll(MaxLaserCam)

# 注意：第三方库 DLL (gmp, mpfr) 需要通过顶层 CMakeLists.txt 中的
# copy_third_party_dlls 目标手动复制到 bin/Debug 或 bin/Release 目录
# 命令：cmake --build . --target copy_third_party_dlls

# 复制 Config 目录到输出目录 - 程序运行时需要 Config/TechLibrary
# 参考 MaxLaserCam.cpp:50 - QString pathTech = qApp->applicationDirPath() + "/Config/TechLibrary";
add_custom_command(TARGET MaxLaserCam POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Config"
        "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>/Config"
    COMMENT "Copying Config directory (including TechLibrary) to bin/$<CONFIG>"
)
