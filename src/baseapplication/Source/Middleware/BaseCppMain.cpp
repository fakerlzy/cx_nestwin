#include "Include/Middleware/BaseCppMain.h"

#include <QFileDialog>
#include <QQmlContext>
#include <QStorageInfo>
#include <QStandardPaths>

#include "Include/Middleware/qml_tool.h"
BaseCppMain::BaseCppMain(QString name)
    : BaseModule(name)
{
    _cpp_tool = new QmlTool;
    _apps.append(_cpp_tool);

    // 将QML处理引擎注册到共享对象中去
    if(_engine==nullptr){
        _engine = new QQmlApplicationEngine();
    }
    regist_obj("qml_engine", _engine);
}

BaseCppMain::~BaseCppMain()
{
    // 释放所有线程
    foreach(QThread * t, _threads) {
        t->quit();
        t->wait();
        delete t;
    }
    _threads.clear();
    // 释放所有对象
    foreach(BaseModule * t, _apps) {
        delete t;
    }
    _apps.clear();
    //delete _engine;
}

void BaseCppMain::handle_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "") {
    }
}

// 进行整套软件的初始化
void BaseCppMain::init_all()
{
    //构建架构里面的对象
    _create_keyring_obj();
    //创建用户自定义的Module对象
    create_all_obj();
    //开始线程，并且init
    _start_thread();
    //启动图形界面
    _init_window();
}

/** 弹窗，让用户选择他们想要的文件名
 * @brief CppMain::get_filename
 * @param title  弹窗的标题
 * @param path   需要选择文件的路径
 * @param type   需要加载的文件类型
 * @return
 */
QString BaseCppMain::get_filename(QString title, QString path, QString type)
{
    return QFileDialog::getOpenFileName(nullptr, title, path, type);
}

void BaseCppMain::regist_module_sub(QThread* thread, BaseModule* pModule)
{
    if (!_threads.contains(thread) && thread != QThread::currentThread()) {
        _threads.append(thread);
    }
    _apps.append(pModule);
    pModule->m_thread = thread;
    if(_engine==nullptr){
        _engine = new QQmlApplicationEngine();
    }
    _engine->rootContext()->setContextProperty(pModule->M_NAME, pModule);

    qDebug() << "注册" << pModule->M_NAME << "到QML环境";
    pModule->moveToThread(thread);
}

/** 创建架构里面需要使用到的对象
 * @brief CppMain::_create_keyring_obj
 */
void BaseCppMain::_create_keyring_obj()
{
    // 创建架构默认的SoftPara
    GlobalPara* g_para = GlobalPara::get_instance();

    // 在主线程注册QML的专属Module，执行QML端在C++层的操作
    //regist_module<QmlMain>(QThread::currentThread()); //注册在主线程
}

/** 开启所有Module的线程，并且调用init启动
 * @brief CppMain::_start_thread
 */
void BaseCppMain::_start_thread()
{
    //将线程都开启起来
    foreach(QThread * th, _threads) {
        th->start();
    }
    //通知所有Module进入init
    broadcast("init");
}

/** 初始化界面部分
 * @brief CppMain::_init_window
 */
void BaseCppMain::_init_window()
{
    if(_engine==nullptr){
        _engine = new QQmlApplicationEngine();
    }
    // 设置软件的环境变量
    _engine->rootContext()->setContextProperty("SOFTWARE", STR_MACRO(SOFTWARE));
    // 将自己注册到QML访问对象中去
    _engine->rootContext()->setContextProperty("cpp_main", this);
    // 加载CPP端的参数配置项
    _engine->rootContext()->setContextProperty("cpp_para", GlobalPara::get_instance());
    // 加载CPP端的数据库部分
    //_engine.rootContext()->setContextProperty("cpp_sql", SqlPara::get_instance());
    //加载QML路径导入
    _engine->addImportPath(QStringLiteral("qrc:/"));
    // 加载CPP的主界面
    QString qmlsrc = QString("qrc:/%1/main.qml").arg(STR_MACRO(SOFTWARE));
    _engine->load(QUrl(qmlsrc));
}

void BaseCppMain::release_all_memory()
{
    // 释放所有线程
    foreach(QThread * t, _threads) {
        t->quit();
        t->wait();
        delete t;
    }
    _threads.clear();
    // 释放所有对象
    foreach(BaseModule * t, _apps) {
        delete t;
    }
    _apps.clear();
}


/**
 * @brief QmlTool::get_all_files
 * @param path
 * @param filter
 * @param nAndDir 0.不输出目录名称  1.目录名称输出在末尾
 * @return
 */
QStringList BaseCppMain::get_all_files(QString path, QString filter, int nAndDir)
{
    QDir searchDir = QDir(path);
    QStringList files = searchDir.entryList(QDir::Files | QDir::Readable, QDir::Name);
    QStringList filterList = filter.split("#");
    QStringList list;

    if (nAndDir == 1) {
        QVariantList dirlist = get_all_dirs(path);
        int ndir = dirlist.count();
        for (int i = 0; i < ndir; i++) {
            list.append(dirlist.at(i).toString() + ".floder");
        }
    }
    foreach(QString str, files) {
        if (filter == "*") {
            list.append(str);
        }
        else {
            bool bShow = false;
            int nCount = filterList.count();
            for (int i = 0; i < nCount; i++) {
                if (filterList.at(i) == "") {
                    continue;
                }
                if (str.endsWith(filterList.at(i))) {
                    bShow = true;
                    break;
                }
            }
            if (bShow) {
                list.append(str);
            }
        }
    }

    return list;
}

QVariantList BaseCppMain::get_all_dirs(QString path)
{
    QVariantList list;

    QDir searchDir = QDir(path);
    searchDir.setFilter(QDir::AllDirs | QDir::NoDotAndDotDot);
    searchDir.setSorting(QDir::Name);
    QFileInfoList infolist = searchDir.entryInfoList();
    QFileInfoList::const_iterator cit = infolist.begin();
    while (cit != infolist.end()) {
        list.append((*cit++).fileName());
    }

    return list;
}

QStringList BaseCppMain::tool_GetDiskName()
{
    QStringList listDiskName;

    QString strImportFolder = try_get_ini_para("m_strImportFolder", "").toString();

    if (strImportFolder == "") {
        foreach(const QStorageInfo & storage, QStorageInfo::mountedVolumes())
        {
            listDiskName << storage.rootPath();
        }
        listDiskName.append(tr("0:桌面"));
        listDiskName.append(tr("1:本地"));
    }
    else {
        listDiskName = get_all_files(strImportFolder.mid(8));
        int nLen = listDiskName.count();
        for (int i = 0; i < nLen; i++) {
            listDiskName[i] = strImportFolder + listDiskName[i];
        }
    }
    return listDiskName;
}

QString BaseCppMain::tool_GetSelPath()
{
    QString strImportFolder = try_get_ini_para("m_strImportFolder", "").toString();

    if (strImportFolder.indexOf("file:///") == -1) {
        strImportFolder = "file:///" + strImportFolder;
    }
    return strImportFolder;
}

QString BaseCppMain::tool_GetUserPath(QString strPathName)
{
    QStringList strlist = strPathName.split(":");
    if (strlist[0] == "0") {
        return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    }
    else if (strlist[0] == "1") {
        QString strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
        return strProjectPath.left(strProjectPath.length() - 1);
    }
}









