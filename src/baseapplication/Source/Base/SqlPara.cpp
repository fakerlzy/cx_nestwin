#include "Include/Base/SqlPara.h"

#define MACRO2STR(R)    #R
#define STR_MACRO(R)    MACRO2STR(R)

SqlPara::SqlPara()
{
    qDebug() << "SqlPara Construct";
    _init_sqlite();
}

SqlPara::~SqlPara()
{
    qDebug() << "SqlPara Release";
}

void SqlPara::_init_sqlite()
{
    // 创建一个数据库
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    // 获取数据库的路径
    QString path = qApp->applicationDirPath() + "/Config/config.db";
    QFileInfo info(path);
    if (!info.exists()) {
        path = QString("%1/Config/config.db").arg(STR_MACRO(PARA_PATH)); //如果没有path对应的文件，则说明处于编写代码的环境
    }
    qDebug() << "数据库路径" << path;
    // 打开对应路径下的数据库
    m_db.setDatabaseName(path);
    if (m_db.open())
        qDebug() << "数据库加载成功";
    else
        qDebug() << "数据库加载失败";
}

bool SqlPara::add_para(QString name, QString value, QString table)
{
    QSqlQuery query;
    QString cmd = QString("INSERT INTO %1 (name, value) VALUES ('%2', '%3')")
        .arg(table).arg(name).arg(value);
    bool rtn = query.exec(cmd);
    if (!rtn)
        qDebug() << "添加参数" << name << "失败" << query.lastError();
    else
        qDebug() << "添加参数" << name << "成功";
    return rtn;
}

bool SqlPara::set_para(QString name, QString value, QString table)
{
    QSqlQuery query;
    // 进行设置数据（本质是更新数据）
    QString cmd = QString("UPDATE %1 SET value='%2' WHERE name='%3'").arg(table).arg(value).arg(name);
    query.exec(cmd);
    if (query.numRowsAffected() > 0) {
        return true;
    }
    // 能运行到此，说明还没有该参数，需要添加
    return add_para(name, value, table);
}

QVariant SqlPara::get_para(QString cur_name, QString table, QString value_filed, QString name_filed)
{
    // SELECT value_filed FROM table WHERE name_file=cur_name
    QSqlQuery query;
    QString cmd = QString("SELECT %1 FROM %2 WHERE %3='%4'").arg(value_filed).arg(table).arg(name_filed).arg(cur_name);
    bool bRes = false;
    bRes = query.exec(cmd);
    if (query.next()) {
        return query.value(0);
    }
    return "";
}

QVariant SqlPara::try_get_para(QString name, QVariant def_value, QString table)
{
    // SELECT value_filed FROM table WHERE name_file=cur_name
    QSqlQuery query;
    QString cmd = QString("SELECT value FROM %2 WHERE name='%4'").arg(table).arg(name);
    query.exec(cmd);
    if (query.next()) {
        return query.value(0);
    }
    else {
        add_para(name, def_value.toString(), table);
        return def_value;
    }
}

/** 创建一张表（类似键值对的表）
 * @brief SqlPara::create_table
 * @param table_name  表名
 * @return            返回状态
 */
bool SqlPara::create_table(QString table_name)
{
    QSqlQuery query;
    bool rtn = query.exec("create table " + table_name + " (id integer primary key, name text not null unique, value text)");
    if (!rtn)
        qDebug() << "创建表" << table_name << "失败" << query.lastError();
    else
        qDebug() << "创建表" << table_name << "成功";
    return rtn;
}

/** 通用型数据库查询函数
 * @brief SqlPara::sql_query  通用型数据库查询函数
 * @param query               返回查询结果的SQL对象
 * @param sql                 sql语句
 */
void SqlPara::sql_query(QSqlQuery& query, QString sql)
{
    query.exec(sql);
}

/**
 * @brief SqlPara::set_pvalue_by_id
 * @param ptype
 * @param id
 * @param value
 * @return
 */
bool SqlPara::set_pvalue_by_id(QString ptype, int id, QString value)
{
    // 开始设置
    QSqlQuery query;
    QString cmd = QString("UPDATE %1 SET value='%2' WHERE id='%3'").arg(ptype).arg(value).arg(id);
    query.exec(cmd);
    // 返回结果
    if (query.numRowsAffected() > 0) {
        // 发送信号通知改变
        emit pvalue_changed(ptype, id, value);
        return true;
    }
    else {
        return false;
    }
}

/**
 * @brief SqlPara::get_pvalue_by_id 通过ID号获取P控件的value值
 * @param ptype  P开头的控件类型（也是对应控件的表名）
 * @param id     P开头的控件对应的id号
 * @return       返回对应的value值
 */
QVariant SqlPara::get_pvalue_by_id(QString ptype, int id)
{
    QSqlQuery query;
    QString cmd = QString("SELECT value FROM %1 WHERE id=%2").arg(ptype).arg(id);
    query.exec(cmd);
    if (query.next()) {
        return query.value(0);
    }
    return QVariant();
}

QVariant SqlPara::get_pvalue_by_name(QString table, QString note) {
    QVariantList list;
    QSqlQuery query;
    QString ptype;
    int id;
    // 先获取 ptype 和 id
    QString cmd = QString("SELECT para_type, para_id FROM %1 WHERE para_note='%2'").arg(table).arg(note);
    query.exec(cmd);
    if (query.next()) {
        ptype = query.value(0).toString();
        id = query.value(1).toInt();
    }
    else {
        return list;
    }
    // 再获取参数值
    return get_pvalue_by_id(ptype, id);
}

bool SqlPara::set_pvalue_by_name(QString table, QString note, QString values) {
    QSqlQuery query;
    QString ptype;
    int id;
    // 先获取 ptype 和 id
    QString cmd = QString("SELECT para_type, para_id FROM %1 WHERE para_note='%2'").arg(table).arg(note);
    query.exec(cmd);
    if (query.next()) {
        ptype = query.value(0).toString();
        id = query.value(1).toInt();
    }
    else {
        return false;
    }
    // 再设置参数
    return set_pvalue_by_id(ptype, id, values);
}

/*

QMap<QString, QVariant> SqlPara::get_ini_key_value(QString table_name)
{
    QMap<QString, QVariant> map;
    // [1]获取参数
    QVariantList keys;
    QVariantList tabs;
    QVariantList ids;
    QSqlQuery query;
    QString cmd = QString("SELECT id,para_type,para_id FROM %1 WHERE para_type!='PSegLine' AND para_type!='PGroupBox' ORDER BY id").arg(table_name);
    query.exec(cmd);
    while(query.next()){
        keys.append(query.value(0));
        tabs.append(query.value(1));
        ids.append(query.value(2));
    }
    // [2]依次获取参数
    for(int i=0; i<keys.count(); i++){
        map.insert(keys.at(i).toString(), get_para(ids.at(i).toString(), tabs.at(i).toString(), "value", "id"));
    }
    return map;
}

QVariantList SqlPara::get_table_keys(QString table_name)
{
    QVariantList list;
    QSqlQuery query;
    QString cmd = QString("SELECT child_para,visible FROM %1 ORDER BY id").arg(table_name);
    query.exec(cmd);
    while(query.next()){
        if(query.value(1).toString().contains(machine)){
            list.append(query.value(0));
        }
    }
    return list;
}

QVariantList SqlPara::get_ui_items(QString table_name)
{
    QVariantList list;
    QSqlQuery query;
    QString cmd = QString("SELECT * FROM %1").arg(table_name);
    query.exec(cmd);
    while(query.next()){
        QSqlRecord rec = query.record();
        for(int i=1; i<rec.count(); i++){
            list.append(rec.value(i));
        }
        //把每条记录的ID号记录再末尾
        list.append(rec.value(0));
    }
    return list;
}

QVariantList SqlPara::get_para_by_id(QString ptype, int id, QString paras)
{
    QVariantList list;
    QSqlQuery query;
    QString cmd = QString("SELECT %1 FROM %2 WHERE id=%3").arg(paras).arg(ptype).arg(id);
    query.exec(cmd);
    if(query.next()){
        QSqlRecord rec = query.record();
        for(int i=0; i<rec.count(); i++){
            list.append(rec.value(i));
        }
    }
    return list;
}

bool SqlPara::set_para_by_id(QString ptype, int id, QString paras, QString values)
{
    // 对参数进行拆解
    QStringList plist = paras.split(",");
    QStringList vlist = values.split(",");
    int count = plist.count();
    if(count != vlist.count()){
        int nLen = plist.count();//把combo框选项恢复成一个QString
        if(nLen !=1){
            for(int i=0;i<nLen;i++){
                if(plist[i]=="models"){
                    QString str;
                    for(int j=i;j<vlist.count();j++){
                        str +=(vlist[j]);
                        str +=(",");
                        vlist.removeAt(j);
                        j--;
                    }
                    str.remove(str.length()-1,1);
                    vlist.append(str);
                }
            }
            if(count != vlist.count())
                return false;
        }
        else if(paras!="models"){
            return false;
        }
    }
    // 对参数进行拼凑
    QString sets;
    for(int i=0; i<count; i++){
        sets.append(QString("%1='%2', ").arg(plist.at(i)).arg(vlist.at(i)));
    }
    sets.chop(2);
    if(paras=="models"){//如果是设置combo选项集，就得单独设置单个参数段
        sets = "models='"+ values+"'";
    }
    // 开始设置
    QSqlQuery query;
    QString cmd = QString("UPDATE %1 SET %2 WHERE id='%3'")
            .arg(ptype).arg(sets).arg(id);
    query.exec(cmd);
    // 返回结果
    if(query.numRowsAffected()>0){
        // 发送信号通知改变
        //emit para_changed(ptype, id, plist, vlist);
        return true;
    }
    else {
        return false;
    }
}

QVariantList SqlPara::get_para_by_name(QString table, QString note, QString paras)
{
    QVariantList list;
    QSqlQuery query;
    QString ptype;
    int id;
    // 先获取 ptype 和 id
    QString cmd = QString("SELECT para_type, para_id FROM %1 WHERE para_note='%2'").arg(table).arg(note);
    query.exec(cmd);
    if(query.next()){
        ptype = query.value(0).toString();
        id    = query.value(1).toInt();
    }
    else {
        return list;
    }
    // 再获取参数值
    return get_para_by_id(ptype, id, paras);
}

bool SqlPara::set_para_by_name(QString table, QString note, QString paras, QString values)
{
    QSqlQuery query;
    QString ptype;
    int id;
    // 先获取 ptype 和 id
    QString cmd = QString("SELECT para_type, para_id FROM %1 WHERE para_note='%2'").arg(table).arg(note);
    query.exec(cmd);
    if(query.next()){
        ptype = query.value(0).toString();
        id    = query.value(1).toInt();
    }
    else {
        return false;
    }
    // 再设置参数
    return set_para_by_id(ptype, id, paras, values);
}

*/