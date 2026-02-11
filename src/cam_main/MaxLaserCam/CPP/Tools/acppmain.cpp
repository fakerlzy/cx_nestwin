#include "acppmain.h"

#include "MaxLaserCam.h"
#include "ParamMge.h"
#include "process_cad_2d.h"
#include "file_mge_cad_2d.h"
#include "nest_cad_2d.h"
#include "vision_cad_2d.h"
#include <QWindow>
#include <QQmlContext>
#include <QQuickWindow>
#include <QApplication>
#include <QTimer>

#ifdef Q_OS_WIN
#include <Windows.h>
#endif

// 引入增强的glog日志系统
#include "enhanced_logging.h"

// 定义模块名称
#define MODULE_NAME "ACppMain"

ACppMain::ACppMain()
    : BaseCppMain()
{
    _engine = new QQmlApplicationEngine();
    LOGI << "ACppMain constructor - ID: " << M_NAME.toStdString() << " - QQmlApplicationEngine created";
}

ACppMain::~ACppMain()
{
    LOGI << "ACppMain destructor started - cleaning up resources";
    
    ImageProviderNest* pImageNest = ProcessCad2D::get_nest_img_provider();
    ImageProviderTemplate* pImageVision = ProcessCad2D::get_vision_img_provider();
    ImageProviderThumbnali* pImageThumbnali = ProcessCad2D::get_thumbnali_img_provider();
    pImageNest->m_imgPartList.clear();
    pImageNest->m_imgBoardList.clear();
    pImageNest->m_imgResultList.clear();
    pImageVision->m_imgTemplateList.clear();
    pImageThumbnali->m_imgStandardList.clear();

    LOGI << "ACppMain destructor completed - all resources cleaned";
}

void ACppMain::create_all_obj()
{
    // 注册CAD2D的主模块
    QThread* tChildThread = nullptr;

    regist_module<MaxLaserCam>(QThread::currentThread());
    regist_module<ParamMge>(QThread::currentThread());

    tChildThread = new QThread();
    regist_module<ProcessCad2D>(tChildThread);
    regist_module<FileMgeCad2D>(tChildThread);
    regist_module<NestCad2D>(tChildThread);
    regist_module<VisionCad2D>(tChildThread);
    qDebug() << "已注册Cad2D模块";
}
/** 初始化界面部分
 * @brief ACppMain::_init_window
 */
void ACppMain::_init_window()
{
    LOG_INFO("");
    
    if (!_engine) {
        LOG_ERROR("_engine is null");
        return;
    }
    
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
    _engine->addImageProvider("nestcad_nest_img", NestCad2D::get_nest_img_provider());
    _engine->addImageProvider("process_template_img", ProcessCad2D::get_vision_img_provider());
    _engine->addImageProvider("thumbnali_img", ProcessCad2D::get_thumbnali_img_provider());

    // 加载CPP端的数据库部分
    //_engine.rootContext()->setContextProperty("cpp_sql", SqlPara::get_instance());

    //加载QML路径导入
    _engine->addImportPath(QStringLiteral("qrc:/"));
    // 加载CPP的主界面
    QString qmlsrc;// = QString("qrc:/%1/main.qml").arg(STR_MACRO(SOFTWARE));
    qmlsrc = "qrc:/MaxLaserCam/main.qml";
    _engine->load(QUrl(qmlsrc));

    //获取进程句柄并传给上位机
    if (_engine->rootObjects().isEmpty()) {
        LOG_ERROR("No root objects in QML engine");
        return;
    }
    
    QObject* m_rootObject = _engine->rootObjects().first();
    if (!m_rootObject) {
        LOG_ERROR("Root object is null");
        return;
    }
    
    if (m_rootObject) {
        QWindow* window = qobject_cast<QWindow*>(m_rootObject);
        if (window) {
            WId wid = window->winId();
            ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
            if (!pProcessCad2D) {
                LOG_ERROR("Failed to get ProcessCad2D module");
                return;
            }
            int64_t iHandle = (int64_t)wid;
            QStringList params;
            QString param = QString::number(1);
            params.push_back(param);
            param = QString::number(iHandle);
            params.push_back(param);
            pProcessCad2D->sendCommand(0, params);

#ifdef Q_OS_WIN
            // 解决Windows系统下，当其他进程占据全屏时，点击任务栏图标无法置顶的问题
            // 连接窗口激活信号，确保窗口能够正确置顶
            QObject::connect(window, &QWindow::activeChanged, [window]() {
                if (window && window->isActive()) {
                    HWND hwnd = reinterpret_cast<HWND>(window->winId());
                    if (hwnd) {
                        // 确保窗口在前台
                        if (IsIconic(hwnd)) {
                            ShowWindow(hwnd, SW_RESTORE);
                        }
                        SetForegroundWindow(hwnd);
                        BringWindowToTop(hwnd);
                        SetActiveWindow(hwnd);
                        // 强制刷新窗口状态
                        SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, 
                                    SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
                    }
                }
            });

            // 同时监听应用程序焦点变化，处理从任务栏点击的情况
            QObject::connect(qApp, &QApplication::focusWindowChanged, [window](QWindow* focusWindow) {
                if (focusWindow == window && window) {
                    HWND hwnd = reinterpret_cast<HWND>(window->winId());
                    if (hwnd) {
                        // 延迟一点时间，确保窗口状态已经更新
                        QTimer::singleShot(50, [hwnd]() {
                            if (IsIconic(hwnd)) {
                                ShowWindow(hwnd, SW_RESTORE);
                            }
                            SetForegroundWindow(hwnd);
                            BringWindowToTop(hwnd);
                            SetActiveWindow(hwnd);
                            SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, 
                                        SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
                        });
                    }
                }
            });
            
            LOG_INFO("Windows window activation handler registered");
#endif
        }
    }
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
