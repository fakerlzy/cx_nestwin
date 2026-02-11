/*****************************************************************************
 * @file     builder.cpp
 * @author   魏俊杰（New HouseBear）
 * @email    1134316665@qq.com
 * @version  V4.0.2
 * @date     2020/12/23
 * @brief    实现结构性的Builder功能，仅具备基础通用功能，不实现功能拓展
 * @note     1.结构方面
 *              + 在实例化的时候，注册了自己这个模块的模块名 Builder
 *              + 析构的时候，注销了线程，和单例的Parameter
 *           2.子类接口方面
 *              + 需要子类使用 regist_obj 去在 create_all_obj 中创建所有的对象
 *              + 需要含有软件加密环境监测的功能（具体在MBuilder中实现）
 *           3.自身结构方面
 *              + 仅仅需要将创建的Module注册到Thread中
 *****************************************************************************/

#include "Include/Base/BaseBuilder.h"
BaseBuilder::BaseBuilder(QString name)
    : BaseModule(name)
{
    qDebug() << "Builder construct";

    //    // 先把Para丢到子线程中运行
    //    QThread* thread = new QThread();
    //    _threads.append(thread);
    //    m_para->moveToThread(thread);
    //    thread->start();
    //    // 初始化数据库
    //    QMetaObject::invokeMethod(m_para, "init_sqlite", Qt::BlockingQueuedConnection);
}

BaseBuilder::~BaseBuilder() {
    qDebug() << "Builder release";
    // 释放线程
    _release_threads();
    // 释放Para
    //delete m_para;
}

template<typename T1, typename T2>

void BaseBuilder::regist_child_thread_obj() {             //注册一个运行在独立子线程中的BaseModule对象
    // 创建一个新的线程
    QThread* thread = new QThread();
    _threads.append(thread);
    // 创建一个新的模块，并构建其与QML通信的成员变量
    BaseModule* m = new T1();
    m->m_trans = T2::get_instance();
    _apps.append(m);
    // 将新的模块移入到线程中独立运行
    m->moveToThread(thread);
    thread->start();
}
template<typename T1, typename T2>
BaseModule* BaseBuilder::regist_main_thread_obj() {              //注册一个运行在主线程中的BaseModule对象
    // 创建一个新的模块，并构建其与QML通信的成员变量
    BaseModule* m = new T1();
    m->m_trans = T2::get_instance();
    _apps.append(m);
    return m;
}

//注册架构模块
void BaseBuilder::regist_keyring_module(BaseModule* m) {
    _apps.append(m);
}

/******************************** 自身结构部分 ********************************/
void BaseBuilder::_release_threads() {
    // 释放所有线程
    foreach(QThread * t, _threads) {
        t->quit();
        t->wait();
        delete t;
    }
    _threads.clear();
}

void BaseBuilder::_release_all_obj() {
    foreach(BaseModule * m, _apps) {
        delete m;
        m = nullptr;
    }
    _apps.clear();
}