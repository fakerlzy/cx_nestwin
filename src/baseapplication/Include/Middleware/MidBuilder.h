/*****************************************************************************
 * @file     mbuilder.h
 * @author
 * @email
 * @version  V4.0.1
 * @date     2020/12/23
 * @brief    在Builder的基础上不断组装新的功能模块，构建整个软件启动时的框架逻辑
 * @note     1.结构方面
 *              + 在实例化的时候，注册了自己这个模块的模块名 Builder
 *              + 析构的时候，注销了线程，和单例的Parameter
 *           2.子类接口方面
 *              + 需要子类使用 regist_obj 去在 create_all_obj 中创建所有的对象
 *              + 需要含有软件加密环境监测的功能（具体在MBuilder中实现）
 *           3.自身结构方面
 *              + 仅仅需要将创建的BaseModule注册到Thread中
 *****************************************************************************/

#ifndef MBUILDER_H
#define MBUILDER_H

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QPixmap>
#include <QSplashScreen>

#include "BaseBuilder.h"

class BASEAPPLICATION_EXPORT MidBuilder : public BaseBuilder
{
    Q_OBJECT
public:
    MidBuilder();
    virtual ~MidBuilder() override;

    /******************************** 子类接口部分 ********************************/
    void init_all();                               //初始化所有
    virtual void regist_cpp_signal() = 0;  //注册cpp给qml发信号的对象

    /******************************** 自身结构部分 ********************************/
    void handle_cmd(QString cmd) override;    //命令函数，用于执行特殊操作

private:
    void init_window();                    //初始化软件界面
    void show_splash();                    //显示启动 界面
    void create_keyring_obj();             //创建架构里的一些对象
    bool check_environment() override;     //初始化检测环境

public:
    QObject* cpp_signal;    //给QML发送信号的函数
    QQmlApplicationEngine* _engine;        //存放界面
private:
    //    CheckEnvironment       _check_env;     //环境状态检测模块
    BaseModule* _cpp_tool;      //供QML使用的工具函数

    // 拓展功能
    QSplashScreen splash;  //启动界面
};

#endif // MBUILDER_H
