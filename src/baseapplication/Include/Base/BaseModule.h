/*****************************************************************************
 * @file     module.h
 * @author
 * @email
 * @version  V4.0.3
 * @date     2020/12/23
 * @brief    实现结构性的BaseModule功能，仅具备基础通用功能，不实现功能拓展
 * @note     1.公用变量功能：方便各个模块共用一些参数或者函数
 *           2.参数设置功能：往基础的Para中读写参数，兼容QML
 *           3.日志打印功能：往QML打印日志，兼容QML
 *           4.模块间通讯
 *              + 一组广播，一种简单通讯，两种阻塞通讯
 *              + 修改 M_NAME 就能自动注册，通过 M_NAME 发送
 *           5.自身结构部分
 *              + 通过Builder可以很方便就实现BaseModule构建与初始化，都是自动实现
 *              + 自带 get_module 函数，可以方便获取到其他模块的对象
 *****************************************************************************/

#ifndef MODULE_H
#define MODULE_H

#include "BaseParameter.h"
#include "PrintLog.h"
#include "Tool/BroadCast.h"
#include "global_para.h"
#include "QmlSignal.h"
#include "SqlPara.h"

#include <qhash.h>
#include <qlogging.h>
#include <qmap.h>
#include <qmetatype.h>
#include <qmutex.h>
#include <qobject.h>
#include <qobjectdefs.h>
#include <qstring.h>
#include <qthread.h>
#include <qvariant.h>
#include <qwaitcondition.h>
#include <qsqlquery.h>
#include <qmessagebox.h>
#include "MotionMidData.h"

#define MACRO2STR(R)    #R
#define STR_MACRO(R)    MACRO2STR(R)
#define LAYERNUM 24 //图层数量

class TaskThread : public QThread
{
    Q_OBJECT
public:
    TaskThread(QObject* parent, QThread* thread)
        : QThread(parent), thread(thread)
    {
        //setTerminationEnabled(true);
    }

    ~TaskThread() {
        disconnect(thread, &QThread::finished, this, &TaskThread::thread_finish);
        //thread->terminate();
        thread->wait();
        thread->deleteLater();
    }

    void run() override {
        //绑定信号槽
        connect(thread, &QThread::finished, this, &TaskThread::thread_finish);
        // 开启线程
        thread->start();
        // 本线程进入时间循环
        this->exec();
    }

signals:
    void task_finished();

private:
    QThread* thread;
    void thread_finish() {
        emit task_finished();
        this->quit();
        this->wait();
        this->deleteLater();
    }
};

class BASEAPPLICATION_EXPORT BaseModule : public QObject
{
    Q_OBJECT
public:
    BaseModule(QString name = "null", QString hint = "null");
    virtual ~BaseModule();

    /******************************** 公用变量部分 ********************************/
public:
    QString            M_NAME;                                  //模块名
    QString            M_HINT;                                  //模块提示（模块的中文名）
    GlobalPara* m_para;                                  //基本参数模块
    QmlSignal* m_trans = nullptr;                         //处理CPP通知QML的信号
    PrintLog* m_log;                                   //处理log和qml之间交互
    QWaitCondition     m_wait;                                  //线程异步等待变量
    Broadcast* m_broadcast;                             //Module间广播的交互
    QThread* m_thread;
    //内存池的操作
//    static Folderparam*       folder_para;                            //目录参数，用于管理系统所有参数
    static QMap<QString, Folderparam*> map_fast; //快捷方式存储常用的参数目录
    //    MsgParameter* m_msg_para;
    GlobalPara* _global_para;         //全局唯一共有参数
    MotionMidData* _motion_data;
    SqlPara* _sql;                 //全局数据库操作的函数
    BaseParameter* _local_para = nullptr;  //本地参数
private:
    void _init_pubulic_para();                                  //初始化公用变量

    /******************************** 子类接口部分 ********************************/
public:
    virtual void init();                                        //创建模块后，自动在线程中进行初始化的函数
    virtual void handle_cmd(QString cmd);                       //子类处理指令函数

    /******************************** 参数设置部分 ********************************/
public:
    Q_INVOKABLE void     set_flag(QString name, bool state);
    Q_INVOKABLE bool     get_flag(QString name) const;

    //    Q_INVOKABLE void     create_table(QString table_name); //创建一张表，用于存储参数，默认已经有General表
    Q_INVOKABLE void     add_para(QString name, QString value, QString table = "General", int v_type = 0, QString tip = ""); //添加一个参数（）

    Q_INVOKABLE void     set_para(QString name, QString value, QString table = "General"); //设置一个参数
    Q_INVOKABLE QVariant get_para(QString name, QString table = "General", QString target = "value", QString where = "name") const;

    Q_INVOKABLE void     regist_local_para();
    Q_INVOKABLE void     set_local_para(QString name, QVariant value);
    Q_INVOKABLE QVariant get_local_para(QString name) const;
    Q_INVOKABLE QVariant try_get_local_para(QString name, QVariant def_value);

    Q_INVOKABLE void     set_ini_para(QString name, QString value, QString table = "General"); //设置一个参数
    Q_INVOKABLE QVariant get_ini_para(QString name, QString table = "General") const;
    Q_INVOKABLE QVariant try_get_ini_para(QString name, QString value);
    Q_INVOKABLE void     set_global_para(QString name, QString value, QString table = "General"); //设置一个参数
    Q_INVOKABLE QVariant get_global_para(QString name, QString table = "General") const;
    Q_INVOKABLE QVariant try_get_global_para(QString name, QString value);

    Q_INVOKABLE void     save_ini_para();
    Q_INVOKABLE QVariantList get_table_keys(QString table_name) const;
    Q_INVOKABLE QVariantList get_ui_items(QString table_name) const;

    void Msleep(int ntime);

    /**
     * @brief try_get_path_fp_para
     * @param strConfig Config文件夹绝对路径
     * @param pathName Config下一级目录名称
     * @param foldername 二级目录名称
     * @param filename 二级目录下文件名称
     * @param para 参数名
     * @param value 默认参数值
     * @return
     */
    QVariant try_get_path_fp_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value);
    void set_path_fp_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value);

    //自动使用Config路径，不需要外部传入
    QVariant try_get_path_fp_para(QString pathName, QString foldername, QString filename, QString para, QVariant value);
    void set_path_fp_para(QString pathName, QString foldername, QString filename, QString para, QVariant value);

    QVariant try_get_module_para(QString filename, QString para, QVariant value);
    void set_module_para(QString filename, QString para, QVariant value);

    QVariantList get_para_by_name(QString table, QString note, QString paras = "*");     //通过name获取控件参数
    bool set_para_by_name(QString table, QString note, QString paras, QString values); //通过ID设置控件参数

    /**************************** 功能4：进行数据库参数的读写 *****************************/
public:
    void     monitor_pvalue();
    void     set_sql_para(QString name, QString value, QString table = "General");
    QVariant get_sql_para(QString name, QString table = "General") const;
    QVariant get_sql_para(QString name, QString table, QString target, QString where) const;
    QVariant try_get_sql_para(QString name, QVariant def_value, QString table = "General");

    Q_INVOKABLE void     create_table(QString table_name);
    void     sql_query(QSqlQuery& query, QString sql);

    void     set_pvalue_by_id(QString ptype, int id, QString value);
    QVariant get_pvalue_by_id(QString ptype, int id);
    bool set_pvalue_by_name(QString table, QString note, QString values); //通过ID设置控件参数
    QVariant get_pvalue_by_name(QString table, QString note);     //通过name获取控件参数

public slots:
    virtual void handle_pvalue_changed(QString ttype, int tid, QString value);

    /******************************** 日志打印部分 ********************************/
public:
    Q_INVOKABLE void vlog(QString str, bool bWrite=true);
    Q_INVOKABLE void dlog(QString str, bool bWrite=true);
    Q_INVOKABLE void elog(QString str, bool bWrite=true);
    Q_INVOKABLE void wlog(QString str);

    /******************************** 任务线程部分 ********************************/
signals:
    void task_finished();       //任务运行结束的信号

public:
    template <typename Function, typename... Args>
    void start_task(Function&& f, Args &&... args) {
        //        // 创建任务的子线程
        //        _task_thread = new TaskThread(this, QThread::create(f, args...));
        //        // 绑定信号槽
        //        connect(_task_thread, &TaskThread::task_finished, [=](){_task_thread=nullptr; emit task_finished(); });
        //        // 开启线程
        //        _task_thread->start();
    }

    /** 注册BaseModule，用于告诉架构，需要使用哪些BaseModule
     * @brief regist_module 函数名
     * @param thread        线程指针，告诉架构这个Module需要运行在哪个线程中
     * @param module_id     默认"default"，说明使用构造函数里自带的名字
     */
    template<typename T>
    T* _regist_module(QThread* thread, QString module_id = "default");
    void break_task();

    bool is_task_running();

    /******************************** 模块通讯部分 ********************************/
public:
    // 功能函数部分
    Q_INVOKABLE void broadcast(QString cmd, QObject* obj = nullptr); //发布广播函数
    Q_INVOKABLE void send_cmd(QString name, QString cmd);         //传送简单指令，非阻塞
    void send_queue_cmd(QString name, QString cmd);               //传送阻塞指令，queue方式阻塞
    void send_direct_cmd(QString name, QString cmd);              //传送阻塞指令，direct方式阻塞
signals:
    // 信号部分
    void queue_cmd(QString cmd, BaseModule* obj = nullptr);
    void direct_cmd(QString cmd);

public slots:
    // 槽函数部分
    void handle_broadcast(QString cmd, QObject* obj);             //广播函数，目前仅在父类中进行init调用
    void _queue_cmd_slot(QString cmd, BaseModule* obj);               //真正执行命令函数
    void _direct_cmd_slot(QString cmd);                           //带阻塞的槽函数，直接将代码追加在本线程之后，目标线程反而畅通
private:
    // 工具函数部分
    void _broadcast_myself_for_regist();                          //把自己广播出去，以方便别人注册自己
    void _regist_friend_signal(QString name, BaseModule* obj);        //注册一个其他模块，以后期通讯
    BaseModule* _get_module(QString name);                            //获取模块
    void _init_module_communication();                            //初始化模块通讯

    /**************************** 功能7: Module间对象传递 *****************************/
public:
    BaseModule* get_module_base(QString module_id);
    void regist_obj(QString obj_id, QObject* obj);            //注册自己需要共享的对象
    //    template<typename Module_T>
    static BaseModule* get_module(QString module_id);
    //    template<typename Obj_T>
    //    static Obj_T* get_obj(QString module_id, QString obj_id);
    QObject* get_obj(QString obj_id);                              //获取自己注册的对象
private:
    QHash<QString, QObject*> _objs;                                //记录需要共享出去的对象

    /******************************** 拓展功能部分 ********************************/
public:
    Q_INVOKABLE int show_mesgbox(QMessageBox& mesgbox);                 //显示消息弹窗
    Q_INVOKABLE void show_info_mesgbox(QString title, QString info);    //显示通知消息
    Q_INVOKABLE void show_warning_mesgbox(QString title, QString info); //显示警告消息
    Q_INVOKABLE int show_question_mesgbox(QString title, QString info);//显示询问消息
    //可修改弹窗字体的
    Q_INVOKABLE int show_mesgbox(QMessageBox& mesgbox,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize);                 //显示消息弹窗
    Q_INVOKABLE void show_info_mesgbox(QString title, QString info,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize);   //显示通知消息
    Q_INVOKABLE void show_warning_mesgbox(QString title, QString info,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize); //显示警告消息
    Q_INVOKABLE int show_question_mesgbox(QString title, QString info,int nLB_FontSize,int nBtnMinWidth,int nBtnFontSize);//显示询问消息
   
    /******************************** 自身结构部分 ********************************/
public:
    // 功能函数
//    BaseModule* get_module(QString name);                             //获取其他模块对象

    void set_name(QString name);                                  //设置模块名
    void move_to_child_thread(QObject* obj);                      //将成员对象移入到子线程中
    void show_thread();                                           //打印模块自己的线程
    void set_log_path(QString strPath);
private:
    void _release_child_thread();                                 //释放子线程
protected:
    // 工具函数
    virtual void deinit();                                        //自动销毁模块
private:
    // 私有变量
    QHash<QString, BaseModule*>  _modules;                            //存放其他注册了信号的module
    QMutex _mutex;                                                //线程异步互斥量
    QThread* _child_thread = nullptr;                             //子线程
    QThread* MAIN_THREAD;                                         //记录主线程的指针
    TaskThread* _task_thread = nullptr;                           //任务线程
};

#endif // MODULE_H
