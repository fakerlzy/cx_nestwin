/*****************************************************************************
 * @file     print_log.h
 * @author
 * @email
 * @version  V4.0.1
 * @date     2020/12/22
 * @brief    1.用于发送需要QML打印日志的信号
 *           2.对应QML的全局变量是cpp_log
 *           3.集成了QML显示日志时的时间功能
 *           4.真正的CPP的打印函数，封装在了BaseModule类中
 *****************************************************************************/

#ifndef PRINTLOG_H
#define PRINTLOG_H

#include <QDebug>
#include <QTime>

#include "BaseApplication_global.h"

class BASEAPPLICATION_EXPORT PrintLog : public QObject
{
    Q_OBJECT
public:
    PrintLog();
    ~PrintLog();
    static PrintLog* get_instance();

    // 创建QML可以调用的通用的函数
    Q_INVOKABLE QVariant  get_time() { return QTime::currentTime().toString("hh:mm:ss "); }
    Q_INVOKABLE QVariant  get_time_z() { return QTime::currentTime().toString("hh:mm:ss.zzz "); }

signals:
    // QML默认具备的信号
    void qml_vlog(QString str);  //QML界面打印 Normal Log
    void qml_elog(QString str);  //QML界面打印 Error  Log
    void qml_dlog(QString str);  //QML界面打印 Debug  Log

    // 通用的功能拓展
    void qml_fresh_parameter();  //QML界面刷新参数

    //private:
    //    static PrintLog* m_instance;
};

#endif // PRINTLOG_H
