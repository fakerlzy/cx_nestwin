/*****************************************************************************
 * @file     module.cpp
 * @author   
 * @email    
 * @version  
 * @date     
 * @brief    实现结构性的Module功能，仅具备基础通用功能，不实现功能拓展
 * @note     1.公用变量功能：方便各个模块共用一些参数或者函数
 *           2.参数设置功能：往基础的Para中读写参数，兼容QML
 *           3.日志打印功能：往QML打印日志，兼容QML
 *           4.模块间通讯
 *              + 一组广播，一种简单通讯，两种阻塞通讯
 *              + 修改 M_NAME 就能自动注册，通过 M_NAME 发送
 *           5.自身结构部分
 *              + 通过Builder可以很方便就实现Module构建与初始化，都是自动实现
 *              + 自带 get_module 函数，可以方便获取到其他模块的对象
 *****************************************************************************/

#include "Include/Base/BaseModule.h"
#include <QStringList>
#include "enhanced_logging.h"

QMap<QString, Folderparam*> BaseModule::map_fast; //快捷方式存储常用的参数目录
//Folderparam * Module::folder_para =  nullptr;
BaseModule::BaseModule(QString name, QString hint)
    : M_NAME(name), M_HINT(hint)
{
    /************ 功能2,3：读写参数与标志量 *************/
    _global_para = GlobalPara::get_instance();
    _motion_data = MotionMidData::get_instance();
    _global_para->set_module(name, this);
    MAIN_THREAD = _global_para->MAIN_THREAD;

    //folder_para = _global_para->folder_para;
    regist_local_para();

    m_trans = QmlSignal::get_instance();
    /************ 功能4：进行数据库参数的读写 *************/
    _sql = SqlPara::get_instance();

    // 初始化公用变量部分
    _init_pubulic_para();
    // 初始化模块间通讯部分
    _init_module_communication();
    // 初始化参数
    if (M_HINT != "null") {
        m_para->set_para(M_NAME, M_HINT);
    }
}

BaseModule::~BaseModule() {
    qDebug() << M_NAME << "Module release";
    // 尝试释放子线程
    _local_para->m_set->sync();
    _release_child_thread();
}

template<typename T>
T* BaseModule::_regist_module(QThread* thread, QString module_id) {
    //        if(!_threads.contains(thread) && thread!=QThread::currentThread()){
    //            _threads.append(thread);
    //        }
    BaseModule* m = (module_id == "default") ? new T() : new T(module_id);
    
    if (!thread) {
        LOG_WARNING("Thread is null for module: " << module_id.toStdString());
    } else {
        m->moveToThread(thread);
    }
    
    return (T*)m;
}
void BaseModule::break_task() {
    if (_task_thread != nullptr && _task_thread->isRunning()) {
        _task_thread->quit();
        _task_thread->wait();
        //_task_thread->deleteLater();
        _task_thread = nullptr;
    }
}
bool BaseModule::is_task_running() {
    if (_task_thread != nullptr) {
        return _task_thread->isRunning();
    }
    else {
        return false;
    }
}
//template<typename Module_T>
BaseModule* BaseModule::get_module(QString module_id) {           //静态方式获取一个BaseModule
    GlobalPara* tpara = GlobalPara::get_instance();
    if (!tpara) {
        LOG_ERROR("GlobalPara instance is null");
        return nullptr;
    }
    
    try {
        QObject* tObj = tpara->get_module(module_id);
        if (!tObj) {
            LOG_WARNING("Module not found: " << module_id.toStdString());
            return nullptr;
        }
        
        BaseModule* target = (BaseModule*)tObj;
        return target;
    }
    catch (QString str) {
        LOG_ERROR("Exception getting module " << module_id.toStdString() << ": " << str.toStdString());
        emit tpara->qml_elog(str);
        qDebug() << "elog" << str;
    }

    return nullptr;
}

//template<typename Obj_T>
//Obj_T* BaseModule::get_obj(QString module_id, QString obj_id) {      //静态方式获取另一个BaseModule注册的对象
//    BaseModule* module = get_module<BaseModule>(module_id);
//    return  qobject_cast<Obj_T*>(module->get_obj(obj_id));
//}
/******************************** 公用变量部分 ********************************/
void BaseModule::_init_pubulic_para() {
    // 获取当前的主线程
    MAIN_THREAD = QThread::currentThread();
    // 构建内部broadcast
    m_broadcast = Broadcast::get_instance();
    // 构建para
    m_para = GlobalPara::get_instance();
    // 构建基础的Transmit
    m_log = PrintLog::get_instance();

    //folder_para = Folderparam::get_instance();

//    m_msg_para = MsgParameter::get_instance();
}

/******************************** 子类接口部分 ********************************/
void BaseModule::init() {
    qDebug() << M_NAME << "Module init";
}

void BaseModule::handle_cmd(QString cmd) {
    vlog(M_NAME + " 收到命令: " + cmd);
}

/******************************** 参数设置部分 ********************************/
void BaseModule::create_table(QString table_name) {
    QMetaObject::invokeMethod(m_para, "create_table", Qt::QueuedConnection, Q_ARG(QString, table_name));
}

void BaseModule::add_para(QString name, QString value, QString table, int v_type, QString tip) {
    QMetaObject::invokeMethod(m_para, "add_para", Qt::QueuedConnection,
        Q_ARG(QString, name),
        Q_ARG(QString, value),
        Q_ARG(QString, table),
        Q_ARG(int, v_type),
        Q_ARG(QString, tip)
    );
}

void BaseModule::set_para(QString name, QString value, QString table) {
    QMetaObject::invokeMethod(m_para, "set_para", Qt::QueuedConnection,
        Q_ARG(QString, name),
        Q_ARG(QString, value),
        Q_ARG(QString, table)
    );
}

QVariant BaseModule::get_para(QString name, QString table, QString target, QString where) const {
    if (QThread::currentThread() == MAIN_THREAD) {
        //        return m_para->get_para(name, table, target, where);
    }
    else {
        QVariant retVal;
        QMetaObject::invokeMethod(m_para, "get_para", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariant, retVal),
            Q_ARG(QString, name),
            Q_ARG(QString, table),
            Q_ARG(QString, target),
            Q_ARG(QString, where)
        );
        return retVal;
    }

    return -1;
}

void BaseModule::regist_local_para()
{
    _local_para = new BaseParameter(M_NAME + ".ini");
    _local_para->init_parameters(_global_para->get_para_path());
}

void BaseModule::set_local_para(QString name, QVariant value)
{
    _local_para->set_para(name, value);
}

QVariant BaseModule::get_local_para(QString name) const
{
    return _local_para->get_para(name);
}

QVariant BaseModule::try_get_local_para(QString name, QVariant def_value)
{
    return _local_para->try_get_para(name, def_value);
}

void BaseModule::set_ini_para(QString name, QString value, QString table)
{
    _global_para->set_para(name, value);
}
QVariant BaseModule::get_ini_para(QString name, QString table) const
{
    return _global_para->get_para(name);
}
QVariant BaseModule::try_get_ini_para(QString name, QString value)
{
    return _global_para->try_get_para(name, value);
}

void BaseModule::set_global_para(QString name, QString value, QString table)
{
    _global_para->set_para(name, value);
}
QVariant BaseModule::get_global_para(QString name, QString table) const
{
    return _global_para->get_para(name);
}
QVariant BaseModule::try_get_global_para(QString name, QString value)
{
    return _global_para->try_get_para(name, value);
}

void BaseModule::save_ini_para()
{
    _global_para->m_set->sync();
}

QVariantList BaseModule::get_table_keys(QString table_name) const {
    if (QThread::currentThread() == MAIN_THREAD) {
        //return m_para->get_table_keys(table_name);
    }
    else {
        QVariantList retVal;
        QMetaObject::invokeMethod(m_para, "get_table_keys", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariantList, retVal),
            Q_ARG(QString, table_name)
        );
        return retVal;
    }

    return QVariantList();
}

QVariantList BaseModule::get_ui_items(QString table_name) const {
    if (QThread::currentThread() == MAIN_THREAD) {
        //return m_para->get_ui_items(table_name);
    }
    else {
        QVariantList retVal;
        QMetaObject::invokeMethod(m_para, "get_ui_items", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariantList, retVal),
            Q_ARG(QString, table_name)
        );
        return retVal;
    }

   return QVariantList();
}

void BaseModule::Msleep(int ntime)
{
#ifdef Q_OS_WIN32
    ntime *= 1;
#elif __ARM_ARCH
    ntime *= 1000;
#endif
    int nStart = clock();
    while (clock() - nStart < ntime) {
        QCoreApplication::processEvents();
    }
}

void BaseModule::set_flag(QString name, bool state) {
    m_para->set_flag(name, state);
}

bool BaseModule::get_flag(QString name) const {
    return m_para->get_flag(name);
}

QVariant BaseModule::try_get_path_fp_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    QVariant tvar = "";
    QString strfile = configPath + pathName + "/" + foldername + "/" + filename;

    QSettings tSet(strfile, QSettings::IniFormat);
    tvar = tSet.value(para);

    if (tvar == QVariant()) {
        tvar = tSet.value(para);
    }
    else if (tvar == "Infinity") {
        tvar = value;
    }
    return tvar;
}
void BaseModule::set_path_fp_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    QString strfile = configPath + pathName + "/" + foldername + "/" + filename;

    QSettings tSet(strfile, QSettings::IniFormat);

    tSet.setValue(para, value);
}

QVariant BaseModule::try_get_path_fp_para(QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    QVariant tvar = "";
    QString strConfigPath = _global_para->get_para_path();
    QString strfile = strConfigPath + pathName + "/" + foldername + "/" + filename;

    QSettings tSet(strfile, QSettings::IniFormat);
    tvar = tSet.value(para);

    if (tvar == QVariant() || tvar == "Infinity") {
        _global_para->m_set->setValue(para, value);
        tvar = value;
    }


    return tvar;
}

void BaseModule::set_path_fp_para(QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    QString strConfigPath = _global_para->get_para_path();
    QString strfile = strConfigPath + pathName + "/" + foldername + "/" + filename;

    QSettings tSet(strfile, QSettings::IniFormat);

    tSet.setValue(para, value);
    //tSet.sync();
}

QVariant BaseModule::try_get_module_para(QString filename, QString para, QVariant value)
{
    QVariant tvar = "";
    QString strConfigPath = _global_para->get_para_path();
    QString strfile = strConfigPath + filename;

    QSettings tSet(strfile, QSettings::IniFormat);
    tvar = tSet.value(para);

    if (tvar == QVariant()) {
        tvar = tSet.value(para);
    }
    else if (tvar == "Infinity") {
        tvar = value;
    }
    return tvar;
}

void BaseModule::set_module_para(QString filename, QString para, QVariant value)
{
    QString strConfigPath = _global_para->get_para_path();
    QString strfile = strConfigPath + filename;
    QSettings tSet(strfile, QSettings::IniFormat);

    tSet.setValue(para, value);
}

QVariantList BaseModule::get_para_by_name(QString table, QString note, QString paras)
{
    QVariantList tvarlist;

    return tvarlist;
}

bool BaseModule::set_para_by_name(QString table, QString note, QString paras, QString values)
{
    bool bRes = false;

    return bRes;
}

/**************************** 功能4：进行数据库参数的读写 *****************************/
/** 启动监听P类型控件的value变化，虚函数handle_pvalue_changed会自动被调用
 * @brief Module::monitor_pvalue
 */
void BaseModule::monitor_pvalue()
{
    connect(_sql, &SqlPara::pvalue_changed, this, &BaseModule::handle_pvalue_changed, Qt::QueuedConnection);
}

void BaseModule::set_sql_para(QString name, QString value, QString table)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        _sql->set_para(name, value, table);
    }
    else {
        QMetaObject::invokeMethod(_sql, "set_para", Qt::QueuedConnection,
            Q_ARG(QString, name),
            Q_ARG(QString, value),
            Q_ARG(QString, table));
    }
}

QVariant BaseModule::get_sql_para(QString name, QString table) const
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return _sql->get_para(name, table);
    }
    else {
        QVariant ret;
        QMetaObject::invokeMethod(_sql, "get_para", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariant, ret),
            Q_ARG(QString, name),
            Q_ARG(QString, table),
            Q_ARG(QString, "value"),
            Q_ARG(QString, "name"));
        return ret;
    }
}

QVariant BaseModule::get_sql_para(QString name, QString table, QString target, QString where)const
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return _sql->get_para(name, table, target, where);
    }
    else {
        QVariant ret;
        QMetaObject::invokeMethod(_sql, "get_para", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariant, ret),
            Q_ARG(QString, name),
            Q_ARG(QString, table),
            Q_ARG(QString, target),
            Q_ARG(QString, where));
        return ret;
    }
}

QVariant BaseModule::try_get_sql_para(QString name, QVariant def_value, QString table)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return _sql->try_get_para(name, def_value, table);
    }
    else {
        QVariant ret;
        QMetaObject::invokeMethod(_sql, "try_get_para", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariant, ret),
            Q_ARG(QString, name),
            Q_ARG(QVariant, def_value),
            Q_ARG(QString, table));
        return ret;
    }
}

//void Module::create_table(QString table_name)
//{
//    if(QThread::currentThread() == MAIN_THREAD){
//        _sql->create_table(table_name);
//    }
//    else {
//        QMetaObject::invokeMethod(_sql, "create_table", Qt::QueuedConnection, Q_ARG(QString, table_name));
//    }
//}

void BaseModule::sql_query(QSqlQuery& query, QString sql)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        _sql->sql_query(query, sql);
    }
    else {
        QMetaObject::invokeMethod(_sql, "sql_query", Qt::BlockingQueuedConnection,
            Q_ARG(QSqlQuery&, query),
            Q_ARG(QString, sql));
    }
}

void BaseModule::set_pvalue_by_id(QString ptype, int id, QString value)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        _sql->set_pvalue_by_id(ptype, id, value);
    }
    else {
        QMetaObject::invokeMethod(_sql, "set_pvalue_by_id", Qt::QueuedConnection,
            Q_ARG(QString, ptype),
            Q_ARG(int, id),
            Q_ARG(QString, value));
    }
}

QVariant BaseModule::get_pvalue_by_id(QString ptype, int id)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return _sql->get_pvalue_by_id(ptype, id);
    }
    else {
        QVariant ret;
        QMetaObject::invokeMethod(_sql, "get_pvalue_by_id", Qt::BlockingQueuedConnection,
            Q_ARG(QString, ptype),
            Q_ARG(int, id));
        return ret;
    }
}

bool BaseModule::set_pvalue_by_name(QString table, QString note, QString values)
{
    bool bRes = false;
    if (QThread::currentThread() == MAIN_THREAD) {
        bRes = _sql->set_pvalue_by_name(table, note, values);
    }
    else {
        QMetaObject::invokeMethod(_sql, "set_pvalue_by_name", Qt::QueuedConnection,
            Q_RETURN_ARG(bool, bRes),
            Q_ARG(QString, table),
            Q_ARG(QString, note),
            Q_ARG(QString, values));
    }
    return bRes;
}

QVariant BaseModule::get_pvalue_by_name(QString table, QString note)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return _sql->get_pvalue_by_name(table, note);
    }
    else {
        QVariant ret;
        QMetaObject::invokeMethod(_sql, "get_pvalue_by_name", Qt::BlockingQueuedConnection,
            Q_ARG(QString, table),
            Q_ARG(QString, note));
        return ret;
    }
}

void BaseModule::handle_pvalue_changed(QString ttype, int tid, QString value)
{
    Q_UNUSED(ttype); Q_UNUSED(tid); Q_UNUSED(value);
}

/******************************** 日志打印部分 ********************************/
#include <QFile>
/******************************** 功能1：日志打印 ********************************/
void BaseModule::vlog(QString str,bool bWrite)  //打印普通日志
{
    GlobalPara::get_instance()->vlog(str,bWrite);
}

void BaseModule::dlog(QString str,bool bWrite)  //打印调试日志
{
    GlobalPara::get_instance()->dlog(str,bWrite);
}

void BaseModule::elog(QString str,bool bWrite)  //打印错误日志
{
    GlobalPara::get_instance()->elog(str,bWrite);
}

void BaseModule::wlog(QString str)  //将日志内容直接写入到运行根目录下的log.txt中
{
    GlobalPara::get_instance()->wlog(str);
}

/******************************** 模块通讯部分 ********************************/
// 发布广播函数
void BaseModule::broadcast(QString cmd, QObject* obj) {
    emit m_broadcast->broadcast(cmd, obj);
}

// 简单指令，不阻塞，传统queue模式
void BaseModule::send_cmd(QString module_id, QString cmd)
{
    GlobalPara* para = GlobalPara::get_instance();
    try {
        BaseModule* target = nullptr;//qobject_cast<BaseModule*>(para->get_module(module_id));
        QObject* pResult = para->get_module(module_id);
        target = (BaseModule*)pResult;
        if (target != nullptr) {
            emit target->queue_cmd(cmd); // 发送信号
        }
    }
    catch (QString str) {
        //elog(QString("%1 %2 %3").arg(str).arg(module_id).arg(cmd));
    }
}

// 阻塞指令，通过queue的方式阻塞，在目标线程运行，本线程负责等待
void BaseModule::send_queue_cmd(QString name, QString cmd) 
{
    try
    {
        // 获取目标对象
        BaseModule* target = _get_module(name);
        // 发送信号
        //_mutex.lock();
        QMutexLocker locker(&_mutex);
        emit target->queue_cmd(cmd, this);
        m_wait.wait(locker.mutex());
        //_mutex.unlock();
    }
    catch (QString str) 
    {
        elog(QString("%1 %2 %3").arg(str).arg(name).arg(cmd));
    }
}

// 阻塞指令，通过direct追加的方式阻塞，在本线程运行，目标线程空闲
void BaseModule::send_direct_cmd(QString name, QString cmd) {
    try {
        // 获取目标对象
        BaseModule* target = _get_module(name);
        // 发送信号
        emit target->direct_cmd(cmd);
    }
    catch (QString str) {
        elog(QString("%1 %2 %3").arg(str).arg(name).arg(cmd));
    }
}

// 广播信号处理
void BaseModule::handle_broadcast(QString cmd, QObject* obj) {
    if (cmd.startsWith("regist")) {
        QStringList list = cmd.split("#");
        _regist_friend_signal(list.at(1), static_cast<BaseModule*>(obj));
    }
    else if (cmd == "connect") {
        _broadcast_myself_for_regist();
    }
    else if (cmd == "init") {
        init();
    }
    else if (cmd == "deinit") {
        deinit();
    }
    else if (cmd == "thread") {
        qDebug() << M_NAME << QThread::currentThread() << QThread::currentThreadId();
    }
    else if (cmd == "name") {
        qDebug() << M_NAME;
    }
}

void BaseModule::_queue_cmd_slot(QString cmd, BaseModule* obj) {
    // 软件正常则进行操作
    if (m_broadcast->is_soft_ok()) {
        try {
            handle_cmd(cmd);
            //进行解锁
            if (obj != nullptr) {
                obj->m_wait.wakeOne();
            }
        }
        catch (...) {
            elog("消息接收异常");
        }
    }
    // 软件已经关闭，则丢弃指令
    else {
        elog(M_NAME + " drop " + cmd);
    }
}

void BaseModule::_direct_cmd_slot(QString cmd) {
    // 软件正常则进行操作
    if (m_broadcast->is_soft_ok()) {
        try {
            handle_cmd(cmd);
        }
        catch (...) {
            elog("消息接收异常");
        }
    }
    // 软件已经关闭，则丢弃指令
    else {
        elog(M_NAME + " drop " + cmd);
    }
}

void BaseModule::_broadcast_myself_for_regist() {
    // 把自己注册给别的线程
    if (M_NAME != "null") {
        broadcast("regist#" + M_NAME, this);
        qDebug() << "申请注册" << M_NAME;
    }
}

void BaseModule::_regist_friend_signal(QString name, BaseModule* obj) {
    _modules.insert(name, obj);
}

BaseModule* BaseModule::_get_module(QString name) {
    if (_modules.contains(name)) {
        return _modules.value(name);
    }
    else {
        throw tr("No Cmd Target");
    }
}

void BaseModule::_init_module_communication() {
    // 连接广播
    connect(m_broadcast, &Broadcast::broadcast, this, &BaseModule::handle_broadcast, Qt::QueuedConnection);
    // 连接命令信号槽
    connect(this, &BaseModule::queue_cmd, this, &BaseModule::_queue_cmd_slot, Qt::QueuedConnection);
    connect(this, &BaseModule::direct_cmd, this, &BaseModule::_direct_cmd_slot, Qt::DirectConnection);
}

/** 获取父类指针
 * @brief Module::get_module_base
 * @param module_id
 * @return
 */
BaseModule* BaseModule::get_module_base(QString module_id)
{
    GlobalPara* tpara = GlobalPara::get_instance();
    BaseModule* target = nullptr;
    try {
        target = static_cast<BaseModule*>(tpara->get_module(module_id));
    }
    catch (QString str) {
        emit tpara->qml_elog(str);
        qDebug() << "elog" << str;
    }
    return target;
}

/**************************** 功能7: Module间对象传递 *****************************/
void BaseModule::regist_obj(QString obj_id, QObject* obj)
{
    _objs.insert(obj_id, obj);
}

QObject* BaseModule::get_obj(QString obj_id)
{
    if (_objs.contains(obj_id)) {
        return _objs.value(obj_id);
    }
    else {
        return nullptr;
    }
}

int BaseModule::show_mesgbox(QMessageBox& mesgbox) {
    if (QThread::currentThread() == MAIN_THREAD) {
        return mesgbox.exec();
    }
    else {
        int ret;
        QMetaObject::invokeMethod(m_para, "show_mesgbox", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(int, ret),
            Q_ARG(QMessageBox&, mesgbox)
        );
        return ret;
    }
}

void BaseModule::show_info_mesgbox(QString title, QString info) {
    QMetaObject::invokeMethod(m_para, "show_info_mesgbox", Qt::QueuedConnection, Q_ARG(QString, title), Q_ARG(QString, info));
}

void BaseModule::show_warning_mesgbox(QString title, QString info) {
    QMetaObject::invokeMethod(m_para, "show_warning_mesgbox", Qt::QueuedConnection,
        Q_ARG(QString, title), Q_ARG(QString, info));
}

/**
 * @brief Module::show_question_mesgbox
 * @param title
 * @param info
 * @return 1.按同意按钮  0.按取消按钮
 */
int BaseModule::show_question_mesgbox(QString title, QString info)
{
    QMessageBox MBox;
    MBox.setWindowTitle(title);
    MBox.setText(info);
    MBox.setIcon(QMessageBox::Question);
    QPushButton* rejectBut = MBox.addButton(tr("取消"), QMessageBox::RejectRole);
    QPushButton* agreeBut = MBox.addButton(tr("确认"), QMessageBox::AcceptRole);
    MBox.exec();
    if (MBox.clickedButton() == (QAbstractButton*)agreeBut) {
        return 1;
    }
    else {
        return 0;
    }
}

int BaseModule::show_mesgbox(QMessageBox &mesgbox, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
    if (QThread::currentThread() == MAIN_THREAD) {
        return mesgbox.exec();
    }
    else {
        int ret;
        QMetaObject::invokeMethod(m_para, "show_mesgbox", Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(int, ret),
            Q_ARG(QMessageBox&, mesgbox),
            Q_ARG(int, nLB_FontSize),
            Q_ARG(int, nBtnMinWidth),
            Q_ARG(int, nBtnFontSize)
        );
        return ret;
    }
}

void BaseModule::show_info_mesgbox(QString title, QString info, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
    QMetaObject::invokeMethod(m_para, "show_info_mesgbox", Qt::QueuedConnection,
      Q_ARG(QString, title),
      Q_ARG(QString, info),
      Q_ARG(int, nLB_FontSize),
      Q_ARG(int, nBtnMinWidth),
      Q_ARG(int, nBtnFontSize));

}

void BaseModule::show_warning_mesgbox(QString title, QString info, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
    QMetaObject::invokeMethod(m_para, "show_warning_mesgbox", Qt::QueuedConnection,
      Q_ARG(QString, title),
      Q_ARG(QString, info),
      Q_ARG(int, nLB_FontSize),
      Q_ARG(int, nBtnMinWidth),
      Q_ARG(int, nBtnFontSize));
    qDebug()<<title<<info<<nLB_FontSize<<nBtnMinWidth<<nBtnFontSize;
}

int BaseModule::show_question_mesgbox(QString title, QString info, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
    QMessageBox MBox;
    QString stylesheet = QString("QLabel{font-size: %1;} QPushButton{min-width:%2;font-size:%3; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
    MBox.setStyleSheet(stylesheet);
    MBox.setWindowTitle(title);
    MBox.setText(info);
    MBox.setIcon(QMessageBox::Question);
    QPushButton* rejectBut = MBox.addButton(tr("取消"), QMessageBox::RejectRole);
    QPushButton* agreeBut = MBox.addButton(tr("确认"), QMessageBox::AcceptRole);
    MBox.exec();
    if (MBox.clickedButton() == (QAbstractButton*)agreeBut) {
        return 1;
    }
    else {
        return 0;
    }
}


/******************************** 自身结构部分 ********************************/
//Module* Module::get_module(QString name){
//    if(_modules.contains(name)){
//        return _modules.value(name);
//    }
//    else {
//        return nullptr;
//    }
//}

void BaseModule::set_name(QString name) {
    this->M_NAME = name;
}

void BaseModule::move_to_child_thread(QObject* obj) {
    if (_child_thread == nullptr) {
        _child_thread = new QThread();
    }
    obj->moveToThread(_child_thread);
    if (!_child_thread->isRunning()) {
        _child_thread->start();
    }
}

void BaseModule::show_thread() {
    qDebug() << "Show Thread" << M_NAME << QThread::currentThread() << QThread::currentThreadId();
}

void BaseModule::set_log_path(QString strPath)
{
    _global_para->set_logfile_path(strPath);
}

void BaseModule::_release_child_thread() {
    if (_child_thread != nullptr) {
        // 尝试释放子线程
        qDebug() << "Release Child Thread";
        _child_thread->quit();
        _child_thread->wait();
        delete _child_thread;
        _child_thread = nullptr;
    }
}

void BaseModule::deinit() {
    qDebug() << M_NAME << "Module deinit";
    // 断开广播
    // disconnect(m_interaction, &ModuleInteraction::broadcast, this, &Module::handle_broadcast);
    // 断开信号槽
    disconnect(this, &BaseModule::queue_cmd, this, &BaseModule::_queue_cmd_slot);
    disconnect(this, &BaseModule::direct_cmd, this, &BaseModule::_direct_cmd_slot);
}
