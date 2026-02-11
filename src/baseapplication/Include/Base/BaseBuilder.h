/*****************************************************************************
 * @file     builder.h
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

#ifndef BUILDER_H
#define BUILDER_H

#include "BaseModule.h"

#include <QApplication>

class BASEAPPLICATION_EXPORT BaseBuilder : public BaseModule
{
    Q_OBJECT
public:
    BaseBuilder(QString name = "Builder");
    virtual ~BaseBuilder() override;

    /******************************** 子类接口部分 ********************************/
public:
    virtual void create_all_obj() = 0;             //创建所有的对象
    virtual bool check_environment() = 0;          //检查软件加密环境

    template<typename T1, typename T2>
    void regist_child_thread_obj();

    template<typename T1, typename T2>
    BaseModule* regist_main_thread_obj();

    //注册架构模块
    void regist_keyring_module(BaseModule* m);

    /******************************** 自身结构部分 ********************************/
private:
    void _release_threads();                      //自动释放所有线程
    void _release_all_obj();                      //自动释放所有对象
private:
    QList<QThread*>  _threads;                    //存放所有线程 自动添加与清理
    QList<BaseModule*>   _apps;
};

#endif // BUILDER_H
