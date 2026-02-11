# Google Glog 使用手册

## 概述

本包提供了预编译的 Google Glog 日志库，包含头文件、库文件和示例代码，支持 Windows 平台的 Debug 和 Release 版本。

## 版本信息

- Glog 版本: 0.8.0
- 编译器: Visual Studio 2022 (MSVC)
- 架构: x64
- C++ 标准: C++14

## 目录结构

```
glog_package/
├── include/glog/          # 头文件
│   ├── logging.h          # 主要日志接口
│   ├── flags.h            # 标志定义
│   ├── log_severity.h     # 日志级别
│   ├── config.h           # 配置文件
│   └── ...
├── lib/                   # 库文件
│   ├── Debug/
│   │   └── glogd.lib      # Debug 版本库文件
│   └── Release/
│       └── glog.lib       # Release 版本库文件
├── bin/                   # DLL文件
│   ├── Debug/
│   │   └── glogd.dll      # Debug 版本DLL
│   └── Release/
│       └── glog.dll       # Release 版本DLL
├── cmake/                 # CMake 配置文件
│   ├── GlogConfig.cmake   # 简化配置文件
│   └── FindGlog.cmake     # 查找模块
└── examples/              # 示例代码
    ├── simple_example.cpp
    └── CMakeLists.txt
```

## 快速开始

### 方法1: 使用提供的CMake配置文件（推荐）

1. 在你的项目CMakeLists.txt中添加：

```cmake
cmake_minimum_required(VERSION 3.10)
project(YourProject)

# 设置C++标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置glog路径并包含配置
set(GLOG_ROOT "path/to/glog_package")
include("${GLOG_ROOT}/cmake/GlogConfig.cmake")

# 创建可执行文件
add_executable(your_app main.cpp)

# 链接glog库
target_link_libraries(your_app glog::glog)

# 复制DLL到输出目录 (Windows)
glog_copy_dll(your_app)
```

### 方法2: 手动配置

```cmake
cmake_minimum_required(VERSION 3.10)
project(YourProject)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置glog路径
set(GLOG_ROOT "path/to/glog_package")

# 添加头文件目录
include_directories("${GLOG_ROOT}/include")

# 创建可执行文件
add_executable(your_app main.cpp)

# 根据构建类型链接不同的库
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_link_libraries(your_app "${GLOG_ROOT}/lib/Debug/glogd.lib")
    set(GLOG_DLL "${GLOG_ROOT}/bin/Debug/glogd.dll")
else()
    target_link_libraries(your_app "${GLOG_ROOT}/lib/Release/glog.lib")
    set(GLOG_DLL "${GLOG_ROOT}/bin/Release/glog.dll")
endif()

# Windows系统库
if(WIN32)
    target_link_libraries(your_app DbgHelp)
    target_compile_definitions(your_app PRIVATE 
        GLOG_NO_ABBREVIATED_SEVERITIES
        GLOG_USE_GLOG_EXPORT
    )
    
    # 复制DLL
    add_custom_command(TARGET your_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${GLOG_DLL}"
        $<TARGET_FILE_DIR:your_app>
    )
endif()
```

## C++ 代码示例

### 基本使用

```cpp
#include <glog/logging.h>
#include <iostream>

int main(int argc, char* argv[]) {
    // 初始化glog
    google::InitGoogleLogging(argv[0]);
    
    // 设置日志配置
    FLAGS_alsologtostderr = true;  // 同时输出到控制台
    FLAGS_max_log_size = 5;        // 最大5MB
    FLAGS_logbufsecs = 0;          // 立即输出
    
    // 记录日志
    LOG(INFO) << "程序启动";
    LOG(WARNING) << "这是一个警告";
    LOG(ERROR) << "这是一个错误";
    
    // 条件日志
    int value = 10;
    LOG_IF(INFO, value > 5) << "值大于5: " << value;
    
    // 检查宏
    CHECK_GT(value, 0) << "值应该大于0";
    
    // 清理
    google::ShutdownGoogleLogging();
    return 0;
}
```

### 自定义日志文件名（无进程ID）

```cpp
#include <glog/logging.h>
#include <iostream>
#include <ctime>
#include <sstream>
#include <iomanip>

std::string getCurrentTimeString() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d-%H%M%S");
    return oss.str();
}

int main(int argc, char* argv[]) {
    // 创建日志目录
    std::string logPath = "./logs";
    #ifdef _WIN32
        _mkdir(logPath.c_str());
    #else
        mkdir(logPath.c_str(), 0777);
    #endif
    
    // 生成自定义文件名
    std::string timeStr = getCurrentTimeString();
    std::string logFileName = logPath + "/" + timeStr + ".log";
    
    // 初始化glog
    google::InitGoogleLogging("");
    
    // 关键设置：禁用时间戳和进程ID
    FLAGS_timestamp_in_logfile_name = false;
    FLAGS_alsologtostderr = true;
    FLAGS_logbufsecs = 0;
    
    // 指定完整文件名
    google::SetLogDestination(google::GLOG_INFO, logFileName.c_str());
    google::SetLogDestination(google::GLOG_WARNING, "");
    google::SetLogDestination(google::GLOG_ERROR, "");
    google::SetLogDestination(google::GLOG_FATAL, "");
    
    LOG(INFO) << "日志文件: " << logFileName;
    LOG(INFO) << "这是自定义文件名的日志";
    
    google::FlushLogFiles(google::GLOG_INFO);
    google::ShutdownGoogleLogging();
    
    std::cout << "日志已写入: " << logFileName << std::endl;
    return 0;
}
```

## 日志级别

- `LOG(INFO)` - 信息级别
- `LOG(WARNING)` - 警告级别  
- `LOG(ERROR)` - 错误级别
- `LOG(FATAL)` - 致命错误级别（会终止程序）

## 条件日志

- `LOG_IF(level, condition)` - 条件日志
- `LOG_EVERY_N(level, n)` - 每N次记录
- `LOG_FIRST_N(level, n)` - 只记录前N次

## 检查宏

- `CHECK(condition)` - 检查条件，失败时致命错误
- `CHECK_EQ(a, b)` - 检查相等
- `CHECK_NE(a, b)` - 检查不等
- `CHECK_LT(a, b)` - 检查小于
- `CHECK_GT(a, b)` - 检查大于

## 常用配置标志

```cpp
FLAGS_alsologtostderr = true;        // 同时输出到控制台
FLAGS_logtostderr = true;            // 只输出到控制台
FLAGS_max_log_size = 100;            // 最大日志文件大小(MB)
FLAGS_logbufsecs = 0;                // 日志缓冲时间(秒)，0表示立即输出
FLAGS_stop_logging_if_full_disk = true;  // 磁盘满时停止日志
FLAGS_timestamp_in_logfile_name = false; // 文件名中不包含时间戳
FLAGS_log_dir = "./logs";            // 日志目录
```

## 编译要求

- Windows 10 或更高版本
- Visual Studio 2017 或更高版本
- CMake 3.10 或更高版本
- C++14 标准

## 注意事项

1. **DLL依赖**: 程序运行时需要相应的glog DLL文件，建议使用提供的CMake宏自动复制。

2. **线程安全**: glog是线程安全的，可以在多线程环境中使用。

3. **性能**: 建议在Release版本中关闭不必要的日志级别以提高性能。

4. **文件权限**: 确保程序有权限在指定目录创建和写入日志文件。

## 故障排除

### 链接错误
- 确保链接了正确版本的库文件（Debug/Release）
- 确保定义了必要的预处理宏

### 运行时DLL错误
- 确保程序目录中有对应的glog DLL文件
- 检查DLL版本是否与库文件匹配

### 日志文件权限错误
- 检查日志目录是否存在且可写
- 确保程序有足够的文件系统权限

## 技术支持

如有问题，请参考：
1. 示例代码: `examples/simple_example.cpp`
2. Google Glog 官方文档: https://github.com/google/glog
3. 检查CMake配置文件: `cmake/GlogConfig.cmake`
