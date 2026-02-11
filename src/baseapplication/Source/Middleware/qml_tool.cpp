#include "Include/Middleware/qml_tool.h"

#include <QTextCodec>
#include <QStandardPaths>
#include <QStorageInfo>

QmlTool::QmlTool(QString name)
    : BaseModule(name)
{
    qDebug() << "QmlTool construct";
}

void QmlTool::handle_cmd(QString cmd) {
    QStringList list = cmd.split("#");
    if (list.at(0) == "vlog") {
        vlog(list.at(1));
    }
    else if (list.at(0) == "dlog") {
        dlog(list.at(1));
    }
    else if (list.at(0) == "elog") {
        elog(list.at(1));
    }
}

// 通用功能函数
QString QmlTool::get_base_path() {
    //#ifdef Q_OS_WIN  //windows下
    //    QString base = "D:/";
    //#elif __arm__    //正点原子下
    //    return qApp->applicationDirPath()+"/";
    //#endif
    //    //[2]获取路径下的所有文件夹

    //    return base;

    //    QString base;
    //#ifdef Q_OS_WIN32  //windows下
    //     base = "D:/work/UDisk/";
    //#elif __ARM_ARCH    //
    //     base =  "/home/xrd/Public/YSGlue/LocalDisk/";
    //#elif __linux__  //ubuntu虚拟机下
    //     base = "/home/jack/Work/UDisk/";
    //#endif

    QString base;
#ifdef Q_OS_WIN32
    base = "D:/work/LocalDisk/";
#elif __ARM_ARCH
    base = "/home/xrd/Public/YSGlue/LocalDisk/";
    QDir tPath;
    if (!tPath.exists(base)) {
        tPath.mkdir(base);
    }
#endif
    return base;
    //return qApp->applicationDirPath()+"/";
}

QString QmlTool::get_udisk_path() {
    //[1]获取基础路径
#ifdef Q_OS_WIN32  //windows下
    QString base = "D:/work/UDisk/";
#elif __ARM_ARCH    //orangepi
    QString base = "/mnt/disk/";
#elif __linux__  //ubuntu虚拟机下
    QString base = "/home/jack/Work/UDisk/";
#endif
    //    QString base =  "/mnt/disk/";
        //[2]获取路径下的所有文件夹
    QVariantList dirs = get_all_dirs(base);
    QString dir;
    if (dirs.count() > 0) {
        dir = dirs.at(0).toString().toUtf8();
        dir = base + dir + "/";
    }
    dir = base;
    return dir;
}

QStringList QmlTool::get_all_file(QString path, QString filter)
{
    QDir searchDir = QDir(path);
    QStringList files = searchDir.entryList(QDir::Files | QDir::Readable, QDir::Name);

    QStringList list;
    foreach(QString str, files) {
        if (filter == "*" || str.endsWith(filter)) {
            list.append(str);
        }
    }

    return list;

    //    QFileInfoList infolist = searchDir.entryInfoList();
    //    QFileInfoList::const_iterator cit = infolist.begin();
    //    while(cit != infolist.end()){
    //        qDebug()<<"file"<<(*cit).fileName()<<(*cit).fileName().toLocal8Bit()<<(*cit).fileName().toUtf8();
    //        QString str = (*cit++).fileName().toUtf8();
    //        if(filter=="*" || str.endsWith(filter)){
    //            list.append(str);
    //        }
    //    }
}
/**
 * @brief QmlTool::get_all_files
 * @param path
 * @param filter
 * @param nAndDir 0.不输出目录名称  1.目录名称输出在末尾
 * @return
 */
QStringList QmlTool::get_all_files(QString path, QString filter, int nAndDir)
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

QVariantList QmlTool::get_all_dirs(QString path)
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

QStringList QmlTool::tool_GetDiskName()
{
    QStringList listDiskName;
    foreach(const QStorageInfo & storage, QStorageInfo::mountedVolumes())
    {
        listDiskName << storage.rootPath();
    }
    listDiskName.append("桌面");
    return listDiskName;
}

QString QmlTool::tool_GetUserPath(QString strPathName)
{
    QStringList strList = strPathName.split(":");

    if (strList[0] == "0") {
        return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    }
    else if (strList[0] == "1") {
        return m_strYstPath;
    }

    return m_strYstPath;
}

QString QmlTool::choose_file(QString title, QString path, QString filter) {
    return QFileDialog::getOpenFileName(nullptr, title, path, filter);
}

bool QmlTool::delete_file(QString strPath) {
    if (strPath.isEmpty() || !QDir().exists(strPath))//是否传入了空的路径||路径是否存在
        return false;

    QFileInfo FileInfo(strPath);

    if (FileInfo.isFile()) //如果是文件
    {
        QFile::remove(strPath);
        qDebug() << "删除文件" << strPath;
    }
    else if (FileInfo.isDir()) //如果是文件夹
    {
        QDir qDir(strPath);
        qDir.removeRecursively();
        qDebug() << "删除文件夹" << strPath;
    }
    return true;
}

bool QmlTool::copy_file(QString src, QString tarDir)
{
    // 判断是否是自己拷贝自己
    if (src.startsWith(tarDir)) {
        return true;
    }
    // 判断源文件是否存在
    if (!QFile::exists(src)) {  //源目录不存在
        return false;
    }
    // 判断是否需要创建目标文件夹
    QDir dir;
    if (!dir.exists(tarDir)) {
        dir.mkpath(tarDir);
    }
    // 组装文件名
    QString tarName = tarDir + QFileInfo(src).fileName();
    // 存在目标文件则先删除
    if (QFile::exists(tarName)) {
        QFile::remove(tarName);
    }
    // 进行文件的拷贝
    if (!QFile::copy(src, tarName)) {
        qDebug() << "文件拷贝失败";
        return false;
    }
    qDebug() << "文件拷贝成功";
    return true;
}

QString QmlTool::choose_dir(QString title, QString path, QString filter)
{
    return QFileDialog::getSaveFileName(nullptr, title, path, filter);
}

QString QmlTool::executeLinuxCmd(QString strCmd)
{
    QProcess p;
    p.start("bash", QStringList() << "-c" << strCmd);
    p.waitForFinished();
    QString strResult = p.readAllStandardOutput();
    return strResult;
}

void QmlTool::create_profile(QString filename) {
    //创建对应的文件
    filename.remove(0, 8);
    QFile file(filename);
    file.open(QIODevice::WriteOnly);
    file.close();
    vlog(tr("导出工程文件:%1").arg(filename));
    //创建对应的setting文件
    m_set = new QSettings(filename, QSettings::IniFormat);
    m_set->setIniCodec(QTextCodec::codecForName("UTF-8"));
}

void QmlTool::set_proj_para(QString name, QString value) {
    m_set->setValue(name, value);
}

void QmlTool::change_group(QString group) {
    m_set->beginGroup(group);
}

void QmlTool::end_group() {
    m_set->endGroup();
}

void QmlTool::save_file() {
    m_set->sync();
}

void QmlTool::load_profile(QString filename) {
    //[1]确定JH工程文件的路径名
    if (filename == "default") {
        filename = m_para->get_para("jh_pro_path").toString();
    }
    else {
        filename.remove(0, 8);
    }
    //[2]判断文件是否存在
    QFileInfo file(filename);
    if (file.exists()) {
        m_para->set_para("jh_pro_path", filename);
        vlog(tr("导入工程文件：%1").arg(filename));
    }
    else {
        elog("JH工程文件不存在");
        return;
    }
    //[3]创建对应的setting文件
    m_set = new QSettings(filename, QSettings::IniFormat);
    m_set->setIniCodec(QTextCodec::codecForName("UTF-8"));
    //[4]创建工程
    create_software();
}

void QmlTool::create_software() {
    //设置软件基本参数
    emit qml_set_para("software_title", m_set->value("software_title").toString());
    emit qml_set_para("software_width", m_set->value("software_width").toString());
    emit qml_set_para("software_height", m_set->value("software_height").toString());
    //开始创建QML内部对象
    int count = m_set->value("count").toInt();
    for (int i = 0; i < count; i++) {
        //[1]开始轮询
        m_set->beginGroup(QString("%1").arg(i));
        //[2]获取URL参数
        QString obj_url = m_set->value("tool_url").toString();
        //[3]获取其它的 Key
        QStringList klist = m_set->allKeys();
        klist.removeOne("tool_url");
        //[4]记录参数
        QVariantList paras;
        foreach(QString key, klist) {
            paras.append(key);
            paras.append(m_set->value(key));
        }
        //[5]通知QML添加对象
        emit create_qml_obj(obj_url, paras);
        //[6]结束轮询
        m_set->endGroup();
    }
}