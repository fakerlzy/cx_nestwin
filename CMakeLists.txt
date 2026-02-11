cmake_minimum_required(VERSION 3.16)
project(MaxLaserCam VERSION 1.0.0)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Qml Quick QuickControls2)

# 设置输出目录 - 所有文件统一输出到项目根目录的 bin 下
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin/$<CONFIG>)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin/$<CONFIG>)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin/$<CONFIG>)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

# 确保PDB文件也输出到正确位置
set(CMAKE_PDB_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin/$<CONFIG>)

# 添加公共包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party
)

# 设置库搜索路径 - third_party/other 优先于 bin 目录
link_directories(
    ${CMAKE_SOURCE_DIR}/third_party/other/$<LOWER_CASE:$<CONFIG>>
    ${CMAKE_SOURCE_DIR}/bin/$<CONFIG>
)

# 添加子项目 - 按照依赖顺序编译
# 1. BaseStruct - 基础数据结构模块（所有模块的基础）
message(STATUS "Adding subproject: basestruct")
add_subdirectory(src/basestruct)

# 2. BaseApplication - 基础应用模块（所有模块依赖）
message(STATUS "Adding subproject: baseapplication")
add_subdirectory(src/baseapplication)

# 3. DataAlgorithm - 数据算法模块（依赖 BaseStruct 和 BaseApplication）
message(STATUS "Adding subproject: dataalgorithm")
add_subdirectory(src/dataalgorithm)

# 4. Cad2dBase - 2D CAD 基础模块（依赖 BaseStruct, BaseApplication, DataAlgorithm）
message(STATUS "Adding subproject: cad2dbase")
add_subdirectory(src/cad2dbase)

# 5. CadMotion - 运动控制模块（依赖 BaseStruct, BaseApplication）
message(STATUS "Adding subproject: cadmotion")
add_subdirectory(src/cadmotion)

# 6. CadNest - 排样模块（依赖 BaseStruct, BaseApplication）
message(STATUS "Adding subproject: cadnest")
add_subdirectory(src/cadnest)

# 7. ReadFile - 文件读取模块（依赖 BaseStruct, BaseApplication）
message(STATUS "Adding subproject: readfile")
add_subdirectory(src/readfile)

# 8. MaxLaserCam - 主程序（依赖所有上述模块）
message(STATUS "Adding main application: cam_main")
add_subdirectory(src/cam_main)

# 设置 MaxLaserCam 为 Visual Studio 的默认启动项目
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT MaxLaserCam)

# 创建独立的第三方库 DLL 复制目标
# 这个目标独立于主程序构建，避免干扰模块 DLL 的生成
add_custom_target(copy_third_party_dlls
    COMMAND ${CMAKE_COMMAND} -E echo "Copying third-party DLLs to bin directories"
    
    # 复制 gmp/mpfr DLLs (Debug)
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/debug/gmp-10.dll"
        "${CMAKE_SOURCE_DIR}/bin/Debug/gmp-10.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/debug/gmpxx-4.dll"
        "${CMAKE_SOURCE_DIR}/bin/Debug/gmpxx-4.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/debug/mpfr-6.dll"
        "${CMAKE_SOURCE_DIR}/bin/Debug/mpfr-6.dll"
    
    # 复制 gmp/mpfr DLLs (Release)
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/release/gmp-10.dll"
        "${CMAKE_SOURCE_DIR}/bin/Release/gmp-10.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/release/gmpxx-4.dll"
        "${CMAKE_SOURCE_DIR}/bin/Release/gmpxx-4.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different 
        "${CMAKE_SOURCE_DIR}/third_party/other/release/mpfr-6.dll"
        "${CMAKE_SOURCE_DIR}/bin/Release/mpfr-6.dll"
    
    COMMAND ${CMAKE_COMMAND} -E echo "Third-party DLLs copied successfully"
    COMMENT "Copying third-party DLLs to bin directories"
    COMMAND ${CMAKE_COMMAND} -E echo "Third-party DLLs copied successfully"
    COMMENT "Copying third-party DLLs to bin directories"
)

# 打印配置信息
message(STATUS "")
message(STATUS "===================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Output Directories:")
message(STATUS "  - Libraries: ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")
message(STATUS "  - DLLs: ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
message(STATUS "  - Executables: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "")
message(STATUS "编译顺序 (按依赖关系):")
message(STATUS "  1. BaseStruct      - 基础数据结构模块")
message(STATUS "  2. BaseApplication - 基础应用模块")
message(STATUS "  3. DataAlgorithm   - 数据算法模块")
message(STATUS "  4. Cad2dBase       - 2D CAD 基础模块")
message(STATUS "  5. CadMotion       - 运动控制模块")
message(STATUS "  6. CadNest         - 排样模块")
message(STATUS "  7. ReadFile        - 文件读取模块")
message(STATUS "  8. MaxLaserCam     - 主程序")
message(STATUS "===================================")
message(STATUS "")

