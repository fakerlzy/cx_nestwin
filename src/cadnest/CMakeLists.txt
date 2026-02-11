cmake_minimum_required(VERSION 3.27)
project(NestLib)

# 去掉 Debug 模式下库文件名的 'd' 后缀
set(CMAKE_DEBUG_POSTFIX "")

# 设置 glog 根目录并包含配置
set(GLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glog")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 设置路径
set(CGAL_DIR "${PROJECT_SOURCE_DIR}/Libs/Include/CGAL-6.0.1")
set(BOOST_ROOT "${PROJECT_SOURCE_DIR}/Libs/Include/boost_1_87_0")
set(BOOST_INCLUDEDIR "${PROJECT_SOURCE_DIR}/Libs/Include/boost_1_87_0/boost")
set(MPFR_DLL_DIR "${CGAL_DIR}/auxiliary/gmp/bin")

set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install")

# 设置CMake策略以避免警告
cmake_policy(SET CMP0167 NEW)

# 设置Boost路径 - 使用 Config 模式
set(BOOST_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/Libs/Include/boost_1_87_0)
set(Boost_DIR ${BOOST_ROOT})
set(Boost_NO_SYSTEM_PATHS ON)

# 告诉 CGAL 不要警告
set(CGAL_DO_NOT_WARN_ABOUT_CMAKE_BUILD_TYPE TRUE)
set(WITH_CGAL_Core FALSE)
set(WITH_CGAL_ImageIO FALSE)
set(WITH_CGAL_Qt5 FALSE)

# 寻找CGAL库
find_package(CGAL REQUIRED)

# 查找所有源文件
file(GLOB CLIPPER2_SRC
    ${PROJECT_SOURCE_DIR}/Source/clipper2/*.cpp
)

# 排样相关文件
file(GLOB SRC_FILES
    ${PROJECT_SOURCE_DIR}/Source/*.cpp
)

file(GLOB MATH_FILES
    ${PROJECT_SOURCE_DIR}/Source/cmath/*.cpp
)

# 移除 main.cpp
list(REMOVE_ITEM SRC_FILES ${PROJECT_SOURCE_DIR}/Source/main.cpp)

# 添加动态链接库 (DLL) SHARED STATIC
add_library(CadNest SHARED
    ${CLIPPER2_SRC}
    ${SRC_FILES}
    ${MATH_FILES}
)

# 添加 glog 增强日志源文件
glog_add_enhanced_sources(CadNest)

target_link_libraries(CadNest PUBLIC
    CGAL::CGAL 
    Boost::boost
    glog::glog
)

# CadNest 依赖 BaseStruct 和 BaseApplication
add_dependencies(CadNest 
    BaseStruct
    BaseApplication
)

# 指定头文件路径 PUBLIC作用域可以把头文件路径传递给调用的dll的exe
target_include_directories(CadNest PUBLIC 
    ${PROJECT_SOURCE_DIR}/Include
    ${CMAKE_SOURCE_DIR}/src/basestruct
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/BaseStruct
    ${PROJECT_SOURCE_DIR}/Include/clipper2
    ${PROJECT_SOURCE_DIR}/Include/cmath
)

#=====================调用编译出的dll配合main.cpp生成测试exe==================================================

# 新建一个用于测试的可执行文件
add_executable(TestExe ${PROJECT_SOURCE_DIR}/Source/main.cpp)

# 链接 DLL
target_link_libraries(TestExe PRIVATE CadNest)

# 安装目标和文件
#install(TARGETS TestExe CadNest
#    RUNTIME DESTINATION bin  # 可执行文件和 DLL 安装到 bin 目录
#)

install(FILES 
    "${MPFR_DLL_DIR}/mpfr-6.dll"
    "${MPFR_DLL_DIR}/gmp-10.dll"
    DESTINATION bin  # DLL 文件安装到 bin 目录
)

# 复制 glog DLL 到输出目录
glog_copy_dll(CadNest)    

set(CURRENT_TARGET "CadNest")
# 注释掉手动复制命令，因为顶层 CMakeLists.txt 已经设置了统一的输出目录
# Visual Studio 多配置生成器会自动输出到 bin/$<CONFIG> 目录，不需要手动复制

# # DLL 输出在 Debug 或 Release 子目录
# set(SOURCE_DIR ${CMAKE_BINARY_DIR}/Debug)
# 
# # 根据构建类型设置输出目录
# if(CMAKE_BUILD_TYPE MATCHES "Debug")
#     set(TARGET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/debug)
#     set(SOURCE_DIR ${CMAKE_BINARY_DIR}/Debug)
# else()
#     set(TARGET_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../bin/release)
#     set(SOURCE_DIR ${CMAKE_BINARY_DIR}/Release)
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