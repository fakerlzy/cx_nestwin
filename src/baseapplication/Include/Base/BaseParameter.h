/*****************************************************************************
 * @author     魏俊杰（New HouseBear）
 * @email      1134316665@qq.com
 * @version    V2.0.0
 * @date       2021-11-09
 * @brief      作为处理ini配置文件的最基础父类
 * @note
 * @attention  copyright(c)2020-2030>,Ltd
 * @attention  All rights reserved.
 *****************************************************************************/

#ifndef PARAMETER_H
#define PARAMETER_H

#define MACRO2STR(R)    #R
#define STR_MACRO(R)    MACRO2STR(R)

#include <QSettings>
#include <QReadWriteLock>
#include <QDebug>
#include <QCoreApplication>

#include "BaseApplication_global.h"

class BASEAPPLICATION_EXPORT BaseParameter : public QObject
{
    Q_OBJECT
public:
    BaseParameter(QString name = "default.ini");
    ~BaseParameter();

public:

    Q_INVOKABLE void     set_para(QString name = "null", QVariant value = "null");
    Q_INVOKABLE QVariant get_para(QString name = "null");
    Q_INVOKABLE QVariant try_get_para(QString name, QVariant def_value); //如果获取不到参数，则设置一个默认值返回

    void     set_flag(QString name, bool state);
    bool     get_flag(QString name);
    bool     try_get_flag(QString name, bool state);

public:
    void init_parameters(QString strPath);
    QSettings* m_set;        //记录ini的键值对

private:
    QHash<QString, bool> m_flag;       //记录标志量
    QReadWriteLock       para_mutex;   //获取参数时的互斥锁
    QReadWriteLock       flag_mutex;   //获取标志量时的互斥锁

    QString m_name;                                                     //ini文件名，一般和BaseModule名一致
};

#endif // PARAMETER_H
