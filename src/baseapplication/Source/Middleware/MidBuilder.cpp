#include "Include/Middleware/MidBuilder.h"
#include "Include/Middleware/qml_tool.h"
#include <QMessageBox>
#include <QStringLiteral>

// 创建架构里的一些对象
void MidBuilder::create_keyring_obj() {
    //regist_keyring_module(new TMotor());
}

// Builder的处理函数
void MidBuilder::handle_cmd(QString cmd) {
    if (cmd == "close") {
        vlog("需要关闭软件");
        //        m_interaction->close_module();
        //        broadcast("deinit");
        //        while(m_interaction->get_module_num()>0) {
        //            qDebug()<<"num"<<m_interaction->get_module_num();
        //            QThread::sleep(1);
        //        }
        //        vlog("关闭完毕");
        //        QGuiApplication::quit();
    }
}

MidBuilder::MidBuilder()
    : _cpp_tool(new QmlTool)
{
    //m_para->init_settings();
    //m_para->init_sqlite();
}

MidBuilder::~MidBuilder() {
}

/******************************** 子类接口部分 ********************************/
void MidBuilder::init_all() {
    // 显示启动界面
    //show_splash();
    // 创建架构里的对象
    create_keyring_obj();
    // 注册cpp_signal
    regist_cpp_signal();
    // 创建对象
    create_all_obj();
    // 自动建立信号槽机制，自带初始化效果
    this->broadcast("connect");
    // 开始让各个模块进行init
    this->broadcast("init");
    // 初始化主界面
    init_window();
    // 关闭启动界面
    //splash.close();

    //
    QString path = qApp->applicationDirPath() + "/Config/";
    QDir tdir(path);
    if (!tdir.exists())
    {
        //说明处于开发模式
        path = QString("%1/Config/").arg(STR_MACRO(PARA_PATH));
    }
}

void MidBuilder::init_window() {
    if(_engine==nullptr){
        _engine = new QQmlApplicationEngine();
    }

#if __arm__
    _engine.rootContext()->setContextProperty("PCenv", false);
#else
    _engine->rootContext()->setContextProperty("PCenv", true);
#endif
    // 注册绘图界面
    //qmlRegisterType<PaintFrame2D>("JH.PaintFrame2D", 1, 0, "PaintFrame2D");
    // 加载CPP端的信号收集对象
    _engine->rootContext()->setContextProperty("cpp_signal", cpp_signal);
    // 加载CPP端的工具函数
    _engine->rootContext()->setContextProperty("cpp_tool", _cpp_tool);
    // 加载CPP端的日志注册
    _engine->rootContext()->setContextProperty("cpp_log", m_log);
    // 加载CPP端的参数配置项
    _engine->rootContext()->setContextProperty("cpp_para", m_para);

    //    // 加载QML导入路径
    //    _engine.addImportPath(JHQML_PATH);
    //    // 加载CPP的主界面
    //    _engine.load(QUrl(QStringLiteral("qrc:/main.qml")));
}

void MidBuilder::show_splash() {
    QPixmap pixmap(":/Image/pages/splash.png");
    splash.setPixmap(pixmap);
    splash.show();
}

// 检查软件环境
bool MidBuilder::check_environment() {
    //    if(_check_env.check_local_ok()){
    //        _check_env.start_check(10);
    //        return true;
    //    }
    //    else {
    //        return false;
    //    }
    return true;
}