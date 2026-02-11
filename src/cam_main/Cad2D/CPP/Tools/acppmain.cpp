#include "acppmain.h"
#include "cad_2d.h"

ACppMain::ACppMain()
    : CppMain()
{
    qDebug()<<"ACppMain Construct --- ID"<<M_NAME;
}

ACppMain::~ACppMain()
{
    qDebug()<<"ACppMain Release";
}

void ACppMain::create_all_obj()
{
    // 注册CAD2D的主模块
//    regist_module<Cad2D>(new QThread());
    regist_module<Cad2D>(QThread::currentThread());
    qDebug()<<"已注册Cad2D模块";
}
/** 初始化界面部分
 * @brief ACppMain::_init_window
 */
void ACppMain::_init_window()
{
    // 设置软件的环境变量
    _engine.rootContext()->setContextProperty("SOFTWARE", STR_MACRO(SOFTWARE));
    // 将自己注册到QML访问对象中去
    _engine.rootContext()->setContextProperty("cpp_main", this);
    // 加载CPP端的参数配置项
    _engine.rootContext()->setContextProperty("cpp_para", GlobalPara::get_instance());
    // 加载CPP端的信号收集对象
    _engine.rootContext()->setContextProperty("cpp_signal", m_trans);
    // 加载CPP端的工具函数
    _engine.rootContext()->setContextProperty("cpp_tool",_cpp_tool);

    // 加载CPP端的数据库部分
    //_engine.rootContext()->setContextProperty("cpp_sql", SqlPara::get_instance());


    //加载QML路径导入
    _engine.addImportPath(QStringLiteral("qrc:/"));
    // 加载CPP的主界面
    QString qmlsrc = QString("qrc:/%1/main.qml").arg(STR_MACRO(SOFTWARE));
    qmlsrc = "qrc:/Cad2D/main.qml";
    _engine.load(QUrl(qmlsrc));
}

void ACppMain::reloadSoft()
{
    release_all_memory();

}
void ACppMain::init()
{

}

void ACppMain::handle_cmd(QString cmd)
{
    Q_UNUSED(cmd);
}

void ACppMain::handle_broadcast(QString cmd, QObject *obj)
{
    Q_UNUSED(cmd); Q_UNUSED(obj);
}
