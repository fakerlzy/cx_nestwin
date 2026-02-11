#include "enhanced_logging.h"
#include <glog/logging.h>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <direct.h>  // For _mkdir on Windows
#include <sys/stat.h>  // For mkdir on Unix

namespace GlogConfig {

// 跨平台创建目录
bool createDirectory(const std::string& path) {
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
#else
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
}

// 获取当前时间字符串
std::string getCurrentTimeString() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d-%H%M%S");
    return oss.str();
}

// 初始化 Google Glog
bool initGoogleLogging(const std::string& appName, 
                      const std::string& logDir, 
                      bool logToConsole) {
    try {
        // 设置日志文件路径
        std::string logPath = logDir.empty() ? "./logs" : logDir;
        
        // 创建日志目录
        if (!createDirectory(logPath)) {
            std::cerr << "Failed to create log directory: " << logPath << std::endl;
            return false;
        }
        
        // 初始化 glog - 使用应用名称
        google::InitGoogleLogging(appName.c_str());
        
        // 设置详细的日志配置 - 利用 glog 原生功能
        FLAGS_alsologtostderr = logToConsole;         // 是否同时输出到控制台
        FLAGS_colorlogtostderr = true;                // 彩色输出到 stderr
        FLAGS_max_log_size = 5;                       // 最大日志大小5MB
        FLAGS_logbufsecs = 0;                         // 缓冲日志输出，0表示立即输出
        FLAGS_stop_logging_if_full_disk = true;      // 磁盘满时停止日志记录
        FLAGS_log_prefix = true;                      // 添加日志前缀（包含时间、线程ID、文件名、行号）
        FLAGS_minloglevel = google::GLOG_INFO;        // 最小日志级别
        FLAGS_v = 2;                                  // 详细日志级别（VLOG）
        FLAGS_timestamp_in_logfile_name = false;     // 不在文件名中包含时间戳
        
        // 设置日志目录和自定义文件名
        FLAGS_log_dir = logPath;                      // 设置日志目录
        FLAGS_logtostderr = false;                    // 不仅输出到stderr
        FLAGS_stderrthreshold = google::GLOG_WARNING; // WARNING及以上级别同时输出到stderr
        
        // 生成简洁的文件名格式：AppName_YYYYMMDD-HHMMSS.log
        std::string timeStr = getCurrentTimeString();
        std::string logFileName = logPath + "/" + appName + "_" + timeStr + ".log";
        
        // 设置自定义日志文件名
        google::SetLogDestination(google::GLOG_INFO, logFileName.c_str());
        
        std::cout << "Glog initialized with enhanced format" << std::endl;
        std::cout << "Log file: " << logFileName << std::endl;
        
        LOG(INFO) << "=== " << appName << " Glog initialized ===";
        LOG(INFO) << "Log file: " << logFileName;
        LOG(INFO) << "Log to console: " << (logToConsole ? "enabled" : "disabled");
        
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "Failed to initialize glog: " << e.what() << std::endl;
        return false;
    }
}

// 清理 Google Glog
void shutdownGoogleLogging() {
    LOG(INFO) << "=== MaxLaserCam Glog shutting down ===";
    // 强制刷新所有日志
    google::FlushLogFiles(google::GLOG_INFO);
    // 清理 Google Glog
    google::ShutdownGoogleLogging();
}

} // namespace GlogConfig

// FunctionTimer 类实现
FunctionTimer::FunctionTimer(const std::string& name) : func_name(name) {
    start_time = std::chrono::steady_clock::now();
    LOGI << func_name << " started";
}

FunctionTimer::~FunctionTimer() {
    auto end_time = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    LOGI << func_name << " completed in " << duration.count() << "μs";
}
