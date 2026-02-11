/*****************************************************************************
 * @file     module_interaction.cpp
 * @author   魏俊杰（New HouseBear）
 * @email    1134316665@qq.com
 * @version  V4.0.0
 * @date     2020/12/22
 * @brief    1.软件启动时广播 2.自带基础para参数 3.自带界面打印日志信号
 *****************************************************************************/

#include "Include/Base/Tool/BroadCast.h"
#include <QDateTime>
#include "./Global.h"
 // 进行static变量初始化
//Broadcast* Broadcast::m_instance = new Broadcast;

Broadcast::Broadcast() {
    qDebug() << "ModuleInteraction construct";
    m_para = GlobalPara::get_instance();
}

Broadcast::~Broadcast() {
    qDebug() << "ModuleInteraction release";
}

Broadcast* Broadcast::get_instance()
{
    return m_instance_broadcast;
}

// 软件状态标致
bool Broadcast::is_soft_ok() {
    QReadLocker locker(&_mutex);
    return _isOk;
}

void Broadcast::close_module() {
    QWriteLocker locker(&_mutex);
    _isOk = false;
}

// 软件数量操作
void Broadcast::push_module() {
    QWriteLocker locker(&_mutex);
    _module_num++;
    qDebug() << "push module " << _module_num;
}

void Broadcast::pop_module() {
    QWriteLocker locker(&_mutex);
    _module_num--;
    qDebug() << "pop module " << _module_num;
}

int Broadcast::get_module_num() {
    QReadLocker locker(&_mutex);
    //qDebug()<<"module num"<<_module_num;
    return _module_num;
}