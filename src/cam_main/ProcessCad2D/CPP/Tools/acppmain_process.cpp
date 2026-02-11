#include "acppmain_process.h"

#include "process_cad_2d.h"

#include <QWindow>
#include <QQmlContext>

ACppMain::ACppMain()
    : BaseCppMain()
{
    _engine = new QQmlApplicationEngine();
    qDebug() << "ACppMain Construct --- ID" << M_NAME;
}

ACppMain::~ACppMain()
{
    ImageProviderNest* pImageNest = ProcessCad2D::get_nest_img_provider();
    ImageProviderTemplate* pImageVision = ProcessCad2D::get_vision_img_provider();
    pImageNest->m_imgPartList.clear();
    pImageNest->m_imgBoardList.clear();
    pImageNest->m_imgResultList.clear();
    pImageVision->m_imgTemplateList.clear();

    qDebug() << "ACppMain Release";
}

void ACppMain::create_all_obj()
{
    // 注册CAD2D的主模块
    QThread* tChildThread = nullptr;


    tChildThread = new QThread();
    regist_module<ProcessCad2D>(tChildThread);

    qDebug() << "已注册Cad2D模块";
}
/** 初始化界面部分
 * @brief ACppMain::_init_window
 */
void ACppMain::_init_window()
{
    // 设置软件的环境变量
    _engine->rootContext()->setContextProperty("SOFTWARE", STR_MACRO(SOFTWARE));
    // 将自己注册到QML访问对象中去
    _engine->rootContext()->setContextProperty("cpp_main", this);
    // 加载CPP端的参数配置项
    _engine->rootContext()->setContextProperty("cpp_para", GlobalPara::get_instance());
    // 加载CPP端的信号收集对象
    _engine->rootContext()->setContextProperty("cpp_signal", m_trans);
    // 加载CPP端的工具函数
    _engine->rootContext()->setContextProperty("cpp_tool", _cpp_tool);

    //    ImageProviderNest * pImage = new ImageProviderNest();
    //    ProcessCad2D::set_nest_img_provider(pImage);
    _engine->addImageProvider("process_nest_img", ProcessCad2D::get_nest_img_provider());
    _engine->addImageProvider("process_template_img", ProcessCad2D::get_vision_img_provider());

    // 加载CPP端的数据库部分
    //_engine.rootContext()->setContextProperty("cpp_sql", SqlPara::get_instance());

    //加载QML路径导入
    _engine->addImportPath(QStringLiteral("qrc:/"));
    // 加载CPP的主界面
    QString qmlsrc;// = QString("qrc:/%1/main.qml").arg(STR_MACRO(SOFTWARE));
    qmlsrc = "qrc:/MaxLaserCam/main.qml";
    _engine->load(QUrl(qmlsrc));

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

void ACppMain::handle_broadcast(QString cmd, QObject* obj)
{
    Q_UNUSED(cmd); Q_UNUSED(obj);
}
