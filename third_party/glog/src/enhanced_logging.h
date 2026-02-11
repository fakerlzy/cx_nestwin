#ifndef GLOG_ENHANCED_LOGGING_H
#define GLOG_ENHANCED_LOGGING_H

#include <glog/logging.h>
#include <iostream>
#include <string>
#include <chrono>

// Google Glog 配置和管理函数声明
namespace GlogConfig {
    // 跨平台创建目录
    bool createDirectory(const std::string& path);
    
    // 获取当前时间字符串
    std::string getCurrentTimeString();
    
    // 初始化 Google Glog
    bool initGoogleLogging(const std::string& appName = "MaxLaserCam", 
                          const std::string& logDir = "", 
                          bool logToConsole = true);
    
    // 清理 Google Glog
    void shutdownGoogleLogging();
}

// 确保宏被定义
#ifndef MODULE_NAME
#define MODULE_NAME "Unknown"
#endif

// 函数执行时间跟踪类
class FunctionTimer {
private:
    std::chrono::steady_clock::time_point start_time;
    std::string func_name;
    
public:
    FunctionTimer(const std::string& name);
    ~FunctionTimer();
};

// 日志宏定义 - 简化版本，不需要指定等级
// 基础宏（保留原有功能）
#define LOG_MODULE(level) LOG(level) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "

// 简化的日志宏 - 不需要指定等级
#define LOGI LOG(INFO) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "
#define LOGW LOG(WARNING) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "
#define LOGE LOG(ERROR) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "
#define LOGF LOG(FATAL) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "

// Debug模式日志宏（仅在DEBUG模式下生效）
#define LOGD DLOG(INFO) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "

// Verbose日志宏（可控详细级别）
#define LOGV(level) VLOG(level) << "[" << MODULE_NAME << "][" << __FUNCTION__ << "] "

// 便捷的消息宏
#define LOG_INFO(message) LOGI << message
#define LOG_WARNING(message) LOGW << message  
#define LOG_ERROR(message) LOGE << message
#define LOG_FATAL(message) LOGF << message
#define LOG_DEBUG(message) LOGD << message
#define LOG_VERBOSE(level, message) LOGV(level) << message

// 函数执行时间跟踪宏
#define FUNCTION_TIMER() FunctionTimer timer(__FUNCTION__)

#endif // GLOG_ENHANCED_LOGGING_H
