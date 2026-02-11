/*****************************************************************************
 * @file     broadcast.h
 * @author
 * @email
 * @version  V4.0.1
 * @date     2020/12/22
 * @brief    1.软件各个模块之间广播
 *           2.自带基础para参数
 *           3.包含软件运行状态的全局标致，并包含其对应的操作
 *           4.包含注册和注销Thread BaseModule，且查询数量的操作
 *****************************************************************************/

#ifndef BROADCAST_H
#define BROADCAST_H

#include <QDebug>
#include <QReadWriteLock>
#include <QReadLocker>
#include <QWriteLocker>

#include "BaseParameter.h"
#include "global_para.h"
#include "BaseApplication_global.h"

class BASEAPPLICATION_EXPORT Broadcast : public QObject
{
    Q_OBJECT
public:
    Broadcast();
    ~Broadcast();
    GlobalPara* m_para;

    // 建立与销毁 采用单例模式
    static Broadcast* get_instance();

    // 标致软件状态的函数
    bool is_soft_ok();
    void close_module();

    // 软件数量操作
    void push_module();     //注册一个BaseModule
    void pop_module();      //注销一个BaseModule
    int  get_module_num();  //获取当前存活的BaseModule数量

signals:
    // 广播
    void broadcast(QString cmd, QObject* obj = nullptr);

private:
    QReadWriteLock _mutex;
    bool _isOk = true;
    int _module_num = 0;
    //static Broadcast* m_instance;
};

#endif // BROADCAST_H
