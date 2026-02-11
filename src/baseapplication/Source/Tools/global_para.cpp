#include "Include/Tools/global_para.h"

#include <QMutex>
#include <QDir>
#include "./Global.h"
#include "enhanced_logging.h"

GlobalPara::GlobalPara()
    : BaseParameter("global.ini")
{
    // 记录主线程
    MAIN_THREAD = QThread::currentThread();

    qDebug() << "GlobalPara Construct";
    m_set = new QSettings();
}

GlobalPara::~GlobalPara()
{
    if (m_set != nullptr) {
        delete m_set;
        m_set = nullptr;
    }
    if (folder_para) {
        delete folder_para;
        folder_para = nullptr;
    }
    map_fast.clear();//删除参数快捷访问
    qDebug() << "GlobalPara Release";
}

GlobalPara* GlobalPara::get_instance()
{
    return m_instance_globalpara;
}

void GlobalPara::set_logfile_path(QString strPath)
{
    m_strLogFilePath = strPath;
}

/******************************** 日志打印 ********************************/
void GlobalPara::vlog(QString str,bool bWrite)
{
    emit qml_vlog(str);
    if(bWrite){
        wlog("run_log==>>" + str);
    }
    qDebug() << "vlog" << str;
}

void GlobalPara::dlog(QString str,bool bWrite)
{
    emit qml_dlog(str);
    if(bWrite){
        wlog("debug_log==>>" + str);
    }
    qDebug() << "dlog" << str;
}

void GlobalPara::elog(QString str,bool bWrite)
{
    emit qml_elog(str);
    if(bWrite){
        wlog("error_log==>>" + str);
    }
    qDebug() << "elog" << str;
}

void GlobalPara::wlog(QString str)
{
    static QMutex mutex;
    static QMutexLocker locker(&mutex);
    //mutex.lock();

    QFile file(m_strLogFilePath + "camlog.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        //mutex.unlock();
        qDebug() << "Failed to open log file:" << m_strLogFilePath + "camlog.txt";
        return;
    }
    QTextStream text_stream(&file);
    str = get_time_z().toString() + ": " + str + '\n';
    text_stream << str;
    file.flush();
    file.close();

    //mutex.unlock();
    qDebug() << "wlog" << str;
}

QVariant GlobalPara::get_time() {
    return QTime::currentTime().toString("hh:mm:ss ");
}
QVariant GlobalPara::get_time_z() {
    return QTime::currentTime().toString("hh:mm:ss.zzz ");
}

/** 获取当前的代码运行的系统环境：ARM Linux Windows Mac
 * @brief GlobalPara::get_env
 * @return
 */
QString GlobalPara::get_env()
{
#if __arm__
    return "ARM";
#endif

#ifdef Q_OS_LINUX
    return "Linux";
#endif

#ifdef Q_OS_WIN
    return "Windows";
#endif

#ifdef Q_OS_MAC
    return "Mac";
#endif
}

/** 注册Module（Module构造函数自动调用）
 * @brief GlobalPara::register_module
 * @param module_id  Module的ID，一般是类名小写的字符串
 * @param module     Module的对象实体指针
 */
void GlobalPara::set_module(QString module_id, QObject* module)
{
    if (!module) {
        LOG_WARNING("Attempting to register null module: " << module_id.toStdString());
        return;
    }
    
    QWriteLocker locker(&_module_mutex);
    _modules.insert(module_id, module);
}

/** 获取Module
 * @brief GlobalPara::get_module
 * @param module_id  Module的ID，一般是类名小写的字符串
 * @return           Module对象实体指针
 */
QObject* GlobalPara::get_module(QString module_id)
{
    QReadLocker locker(&_module_mutex);
    if (_modules.contains(module_id)) {
        QObject* pResult = _modules.value(module_id);
        return pResult;
    }
    else {
        return nullptr;
        //throw tr("%1模块未找到").arg(module_id);
    }
    return nullptr;
}

QString GlobalPara::get_para_path()
{
    return _folder_para_path;
}

/** 设置软件参数目录 非开发模式，模块参数目录自动获取当前exe同目录
 * @brief GlobalPara::set_para_path
 * @param strPath 开发模式下此数值直接传进global模块
 */
void GlobalPara::set_para_path(QString strPath)
{
    QString tpath = qApp->applicationDirPath() + "/Config/";
    QDir tdir(tpath);
    if (!tdir.exists()) {
        // 说明处于开发模式
        _folder_para_path = strPath;
    }
    else {
        _folder_para_path = tpath;
    }
}

/** 显示AppMessageBox弹窗
 * @brief GlobalPara::show_mesgbox
 * @param mesgbox
 * @return
 */
int GlobalPara::show_mesgbox(QMessageBox& mesgbox)
{
    if (!m_pMesgBox)
    {
        m_pMesgBox = new AppMessageBox();
        // 设置窗口属性，避免抢焦点导致闪屏
        m_pMesgBox->setWindowFlags(m_pMesgBox->windowFlags() | Qt::WindowStaysOnTopHint);
        m_pMesgBox->setAttribute(Qt::WA_ShowWithoutActivating);
    }
    m_pMesgBox->setIcon(mesgbox.icon());
    m_pMesgBox->setWindowTitle(mesgbox.windowTitle());
    m_pMesgBox->setText(mesgbox.text());
    m_pMesgBox->show();
    int ret = m_pMesgBox->isVisible();
    return ret;
}

/** 显示消息弹窗
 * @brief GlobalPara::show_info_mesgbox
 * @param title
 * @param info
 */
void GlobalPara::show_info_mesgbox(QString title, QString info)
{
    LOG_INFO(QString("title = %1, info = %2").arg(title).arg(info).toStdString());
    // 使用 QML 消息框，避免与 QML 抢焦点
    emit showQmlInfoMesgbox(title, info);
}

/** 显示警告弹窗
 * @brief GlobalPara::show_warning_mesgbox
 * @param title
 * @param info
 */
void GlobalPara::show_warning_mesgbox(QString title, QString info)
{
    LOG_INFO(QString("title = %1, info = %2").arg(title).arg(info).toStdString());
    // 使用 QML 消息框，避免与 QML 抢焦点
    emit showQmlWarningMesgbox(title, info);
}

/** 显示询问弹窗
 * @brief GlobalPara::show_question_mesgbox
 * @param title
 * @param info
 */
void GlobalPara::show_question_mesgbox(QString title, QString info)
{
    LOG_INFO(QString("title = %1, info = %2").arg(title).arg(info).toStdString());
    // 使用 QML 消息框，避免与 QML 抢焦点
    emit showQmlQuestionMesgbox(title, info);
}

/** QML消息框按钮点击回调
 * @brief GlobalPara::onQmlMsgBoxBtnClicked
 * @param btnIdx 0:保存 1:不保存 2:取消
 */
void GlobalPara::onQmlMsgBoxBtnClicked(int btnIdx)
{
    LOG_INFO(QString("btnIdx = %1").arg(btnIdx).toStdString());
    emit qmlMsgBoxBtnClicked(btnIdx);
}

int GlobalPara::show_mesgbox(QMessageBox &mesgbox, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
//    if (!m_pMesgBox)
//    {
//        m_pMesgBox = new AppMessageBox();
//    }
//    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
//    m_pMesgBox->setStyleSheet(stylesheet);
//    m_pMesgBox->setIcon(mesgbox.icon());
//    m_pMesgBox->setWindowTitle(mesgbox.windowTitle());
//    m_pMesgBox->setText(mesgbox.text());
//    m_pMesgBox->show();
//    int ret = m_pMesgBox->isVisible();
//    return ret;
    QMessageBox box;
    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
    box.setStyleSheet(stylesheet);
    box.setIcon(mesgbox.icon());
    box.setWindowTitle(mesgbox.windowTitle());
    box.setText(mesgbox.text());
    box.setStandardButtons(mesgbox.standardButtons());
    box.setDefaultButton(mesgbox.defaultButton());
    int ret = box.exec();
    return ret;
}

void GlobalPara::show_info_mesgbox(QString title, QString info, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
//    if (!m_pMesgBox)
//    {
//        m_pMesgBox = new AppMessageBox();
//    }
//    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
//    m_pMesgBox->setStyleSheet(stylesheet);
//    m_pMesgBox->setIcon(AppMessageBox::Information);
//    m_pMesgBox->setWindowTitle(title);
//    m_pMesgBox->setText(info);
//    m_pMesgBox->show();
    QMessageBox mesgBox;
    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
    mesgBox.setStyleSheet(stylesheet);
    mesgBox.setIcon(QMessageBox::Information);
    mesgBox.setWindowTitle(title);
    mesgBox.setText(info);
    mesgBox.setStandardButtons(QMessageBox::Ok);
    mesgBox.setButtonText(QMessageBox::Ok, tr("确 定"));
    mesgBox.exec();
}

void GlobalPara::show_warning_mesgbox(QString title, QString info, int nLB_FontSize, int nBtnMinWidth, int nBtnFontSize)
{
//    if (!m_pMesgBox)
//    {
//        m_pMesgBox = new AppMessageBox();
//    }
//    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
//    m_pMesgBox->setStyleSheet(stylesheet);
//    m_pMesgBox->setIcon(AppMessageBox::Warning);
//    m_pMesgBox->setWindowTitle(title);
//    m_pMesgBox->setText(info);
//    m_pMesgBox->show();
    QMessageBox mesgBox;
    QString stylesheet = QString("QLabel{font-size: %1px;} QPushButton{min-width: %2px;font-size: %3px; }").arg(nLB_FontSize).arg(nBtnMinWidth).arg(nBtnFontSize);
    mesgBox.setStyleSheet(stylesheet);
    mesgBox.setIcon(QMessageBox::Warning);
    mesgBox.setWindowTitle(title);
    mesgBox.setText(info);
    mesgBox.setStandardButtons(QMessageBox::Ok);
    mesgBox.setButtonText(QMessageBox::Ok, tr("确 定"));
    mesgBox.exec();
}
