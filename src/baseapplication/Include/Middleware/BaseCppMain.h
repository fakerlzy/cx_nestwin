#ifndef CPPMAIN_H
#define CPPMAIN_H

#include "../Base/BaseModule.h"

#include <qlist.h>
#include <qlogging.h>
#include <qobjectdefs.h>
#include <qstring.h>
#include <qthread.h>
#include "QmlSignal.h"
#include <qqmlapplicationengine.h>
#include <QQmlContext>

class BASEAPPLICATION_EXPORT BaseCppMain : public BaseModule
{
    Q_OBJECT
public:
    BaseCppMain(QString name = "cpp_main");
    virtual ~BaseCppMain() override;

    void init() override {};
    void handle_cmd(QString cmd) override;
    //void handle_broadcast(QString cmd, QObject *obj) override{};

    virtual void init_all();                 //按照规定的顺序去实现软件的初始化规则
    virtual void create_all_obj() = 0;  //注册软件需要去运行的BaseModule对象

    // 工具函数
    Q_INVOKABLE QStringList get_all_files(QString path, QString filter = "*", int nAndDir = 0);
    Q_INVOKABLE QVariantList get_all_dirs(QString path);
    Q_INVOKABLE QStringList tool_GetDiskName();
    Q_INVOKABLE QString tool_GetSelPath();
    Q_INVOKABLE QString tool_GetUserPath(QString strPathName);

    Q_INVOKABLE static QString get_filename(QString title, QString path, QString type);

    Q_INVOKABLE void set_cursor(QString path)
    {
        emit m_para->set_cursor(path);
    }

    /** 注册BaseModule，用于告诉架构，需要使用哪些BaseModule
     * @brief regist_module 函数名
     * @param thread        线程指针，告诉架构这个BaseModule需要运行在哪个线程中
     * @param module_id     默认"default"，说明使用构造函数里自带的名字
     */
    template<typename T>
    void regist_module(QThread* thread, QString module_id = "default") {
        BaseModule* m = (module_id == "default") ? new T() : new T(module_id);
        regist_module_sub(thread, m);
    }
    void regist_module_sub(QThread* thread, BaseModule* pModule);

public:
    void _create_keyring_obj();
    void _start_thread();
    virtual void _init_window();
    void release_all_memory();

private:
    QList<QThread*>        _threads;       //存放所有线程 自动添加与清理
    QList<BaseModule*>         _apps;          //存放所有模块 自动添加与清理
public:
    QmlSignal* cpp_signal;    //给QML发送信号的函数
    QQmlApplicationEngine* _engine = nullptr;        //存放QML处理引擎
    BaseModule* _cpp_tool;      //供QML使用的工具函数
};

#endif // CPPMAIN_H
