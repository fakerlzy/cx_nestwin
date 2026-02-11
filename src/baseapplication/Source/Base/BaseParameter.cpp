#include "Include/Base/BaseParameter.h"

#include <QDir>
#include <QTextCodec>

/**
 * @brief Parameter::Parameter 参数构造函数
 * @param name 参数ini配置文件的名字
 */
BaseParameter::BaseParameter(QString name)
    : m_name(name)
{
    // 初始化参数
    //init_parameters();
    qDebug() << name << "Parameter Construct";
}

/**
 * @brief Parameter::~Parameter 析构函数，永久保存ini
 */
BaseParameter::~BaseParameter()
{
    m_set->sync();
    m_set->deleteLater();
    qDebug() << m_name << "Parameter Release";
}

/**
 * @brief Parameter::set_para  设置参数
 * @param name                 参数名
 * @param value                参数值
 */
void BaseParameter::set_para(QString name, QVariant value)
{
    QWriteLocker locker(&para_mutex);
    m_set->setValue(name, value);
}

/**
 * @brief Parameter::get_para  获取参数
 * @param name                 参数名
 * @return                     参数值
 */
QVariant BaseParameter::get_para(QString name)
{
    QReadLocker locker(&para_mutex);
    return  m_set->value(name);
}

/**
 * @brief Parameter::try_get_para 尝试获取参数，存在参数则返回参数，如果获取不到参数，则设置一个默认值并把默认值返回
 * @param name                 参数名
 * @param def_value            默认参数值
 * @return                     返回参数值
 */
QVariant BaseParameter::try_get_para(QString name, QVariant def_value)
{
    QWriteLocker locker(&para_mutex);
    QVariant tVar = m_set->value(name);

    if (tVar == QVariant()) {
        m_set->setValue(name, def_value);
        qDebug() << "initPara" << name << def_value;
    }
    else if (tVar == "Infinity") {
        tVar = def_value;
    }
    return  tVar;
}

/**
 * @brief Parameter::set_flag   设置标志量
 * @param name                  参数名
 * @param state                 当前状态
 */
void BaseParameter::set_flag(QString name, bool state)
{
    QWriteLocker locker(&flag_mutex);
    m_flag.insert(name, state);
}

/**
 * @brief Parameter::get_flag    获取标志量
 * @param name                   参数名
 * @return                       返回的状态
 */
bool BaseParameter::get_flag(QString name)
{
    QReadLocker locker(&flag_mutex);
    return m_flag.value(name);
}

/**
 * @brief Parameter::try_get_flag 尝试获取标志量，存在则返回，不存在则设置一个默认值返回
 * @param name   参数名
 * @param state  状态值
 * @return       返回值
 */
bool BaseParameter::try_get_flag(QString name, bool state)
{
    QWriteLocker locker(&flag_mutex);
    if (m_flag.contains(name)) {
        return m_flag.value(name);
    }
    else {
        m_flag.insert(name, state);
        return state;
    }
}

/**
 * @brief Parameter::init_parameters 初始化ini配置文件
 */
void BaseParameter::init_parameters(QString strPath)
{
    // 确定PATH
    QString path = qApp->applicationDirPath() + "/Config/";
    //[1]获取基础路径
#ifdef Q_OS_WIN32  //windows下
    QDir dir(path);
    if (!dir.exists()) {
        // 说明处于开发模式，开发模式下用工程底下的路径，运行模式使用当前路径
        path = strPath;
    }
#elif __ARM_ARCH    //orangepi
    path = "/home/xrd/Public/FireGrind/Config/";
#elif __linux__  //ubuntu虚拟机下
    QDir dir(path);
    if (!dir.exists()) {
        // 说明处于开发模式，开发模式下用工程底下的路径，运行模式使用当前路径
        path = strPath;
    }
#endif

    // 确定文件名
    QString filename = path + m_name;
    //    qDebug()<<"参数路径名"<<filename;

    QFile tmpfile("D:/path.ini");
    if (!tmpfile.exists()) {
        tmpfile.open(QIODevice::WriteOnly);//若文件存在会清空其内容
        tmpfile.close();
    }
    QSettings* t_set = new QSettings("D:/path.ini", QSettings::IniFormat);
    t_set->setIniCodec(QTextCodec::codecForName("UTF-8"));
    t_set->setValue(m_name, filename);
    t_set->sync();

    // 确保文件存在，如果不存在则创建
    QFile file(filename);
    if (!file.exists()) {
        file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
        file.close();
    }
    // 加载ini配置文件
    m_set = new QSettings(filename, QSettings::IniFormat);
    m_set->setIniCodec(QTextCodec::codecForName("UTF-8"));
}