/*****************************************************************************
 * @author     魏俊杰（New HouseBear）
 * @email      1134316665@qq.com
 * @version    V1.2.0
 * @date       2021-11-09
 * @brief      作为访问数据库的最基础的父类
 * @note
 * @attention  copyright(c)2020-2030>,Ltd
 * @attention  All rights reserved.
 *****************************************************************************/

#ifndef SQLPARA_H
#define SQLPARA_H

#include <QObject>
#include <QDebug>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlResult>
#include <QFileInfo>
#include <QCoreApplication>

#include "BaseApplication_global.h"

class BASEAPPLICATION_EXPORT SqlPara : public QObject
{
    Q_OBJECT

signals:
    void pvalue_changed(QString ttype, int tid, QString value); //P类型控件value值改变了
    void qml_fresh_parameter();                                 //通知QML界面刷新参数

public:
    ~SqlPara();
    static SqlPara* get_instance() { static SqlPara instance; return &instance; }

    // 数据库基础操作
    Q_INVOKABLE bool     add_para(QString name, QString value, QString table = "General");
    Q_INVOKABLE bool     set_para(QString name, QString value, QString table = "General");
    Q_INVOKABLE QVariant get_para(QString cur_name, QString table = "General", QString value_filed = "value", QString name_filed = "name");
    Q_INVOKABLE QVariant try_get_para(QString name, QVariant def_value, QString table = "General");

    Q_INVOKABLE bool create_table(QString table_name);
    Q_INVOKABLE void sql_query(QSqlQuery& query, QString sql);

    Q_INVOKABLE bool set_pvalue_by_id(QString ptype, int id, QString value);
    Q_INVOKABLE QVariant get_pvalue_by_id(QString ptype, int id);
    Q_INVOKABLE QVariant get_pvalue_by_name(QString table, QString note);     //通过name获取控件参数
    Q_INVOKABLE bool set_pvalue_by_name(QString table, QString note, QString values); //通过ID设置控件参数

    //    // 标志该软件当前机台型号
    //    Q_PROPERTY(QString machine READ getMachine);
    //    QString machine  = "点胶机";  //决定设备是什么设备
    //    QString getMachine() const { return machine; }

    //    // 获取从数据库变换程ini的value
    //    QMap<QString, QVariant> get_ini_key_value(QString table_name); //专用模块

    //    // UI界面的参数相关的数据库操作
    //    Q_INVOKABLE QVariantList get_table_keys(QString table_name); //获取数据库中一张表的所有键值
    //    Q_INVOKABLE QVariantList get_ui_items(QString table_name);   //获取界面需要添加的控件
    //    // 用户可调用的 控件参数部分
    //    Q_INVOKABLE QVariantList get_para_by_id(QString ptype, int id, QString paras="*");             //通过ID获取控件参数
    //    Q_INVOKABLE bool set_para_by_id(QString ptype, int id, QString paras, QString values);         //通过ID设置控件参数
    //    Q_INVOKABLE QVariantList get_para_by_name(QString table, QString note, QString paras="*");     //通过name获取控件参数
    //    Q_INVOKABLE bool set_para_by_name(QString table, QString note, QString paras, QString values); //通过ID设置控件参数

private:
    SqlPara();
    void _init_sqlite();
    QSqlDatabase  m_db;
};

#endif // SQLPARA_H
