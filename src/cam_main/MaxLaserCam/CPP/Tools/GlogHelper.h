#ifndef GLOGHELPER_H
#define GLOGHELPER_H

#include <string>
#include <glog/logging.h>

class GlogHelper
{
public:
    /**
     * @brief 初始化 Google Glog
     * @param appName 应用程序名称
     * @param logDir 日志目录，如果为空则使用默认目录 "./logs"
     * @param logToConsole 是否同时输出到控制台
     * @return 初始化是否成功
     */
    static bool initGlog(const std::string& appName = "", 
                        const std::string& logDir = "", 
                        bool logToConsole = true);
    
    /**
     * @brief 清理 Google Glog
     */
    static void shutdownGlog();
    
    /**
     * @brief 强制刷新所有日志到文件
     */
    static void flushLogs();
    
    /**
     * @brief 获取当前时间字符串
     * @return 格式化的时间字符串 (YYYYMMDD-HHMMSS)
     */
    static std::string getCurrentTimeString();
    
    /**
     * @brief 跨平台创建目录
     * @param path 目录路径
     * @return 创建是否成功
     */
    static bool createDirectory(const std::string& path);

private:
    static bool m_isInitialized;
    static std::string m_logFileName;
};

#endif // GLOGHELPER_H
