#include "ParamMge.h"
#include <QFileDialog>
#include <QTextCodec>
#include "enhanced_logging.h"
#define LAYERNUM 24 //图层数量

ParamMge::ParamMge(QString name)
    : BaseModule(name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    vlog("参数管理ParamMge注册完成");
    m_trans = QmlSignal::get_instance();
    if (!m_trans) {
        LOG_ERROR("Failed to get QmlSignal instance");
    }
}
ParamMge::~ParamMge()
{
}

void ParamMge::init()
{
    LOG_INFO("");
    
    // 获取视觉的根目录 （先尝试程序运行根目录，再尝试工程目录）
    QString pathTech = qApp->applicationDirPath() + "/Config/TechLibrary";
    QFileInfo infoTech(pathTech);
    if (infoTech.exists()) {
        m_strTechPath = pathTech + "/";
    } else {
        LOG_WARNING("TechLibrary path does not exist: " << pathTech.toStdString());
    }

    // 确定PATH
    QString pathPara = qApp->applicationDirPath() + "/Config";
    //[1]获取基础路径
    QFileInfo infoConfig(pathPara);
    if (infoConfig.exists()) {
        // 说明处于运行模式，开发模式下用工程底下的路径，运行模式使用当前路径
        m_strParaPath = pathPara + "/";
        QString pathRoot = qApp->applicationDirPath();
        m_strRootPath = pathRoot + "/";
    } else {
        LOG_WARNING("Config path does not exist: " << pathPara.toStdString());
    }

    QString pathVision = qApp->applicationDirPath() + "/Vision";
    QFileInfo infoVision(pathVision);
    if (infoVision.exists()) {
        m_strVisionPath = pathVision + "/";
    }

    QVariantList packname = get_all_pack_dirs();
    if (packname.count() != 0) {
        //set_local_para("m_strPackName",packname[0].toString());
    }
    else if (packname.count() == 0) {
        LOG_WARNING("工艺库缺失");
        show_info_mesgbox("参数模块异常", "工艺库缺失");
    }
}

void ParamMge::handle_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
    QStringList list = cmd.split("##");
    if (list.at(0) == "importFile") {
        importFile();
    }
    else if (list.at(0) == "exportFile") {
        exportFile();
    }
    else if (list.at(0) == "tranFileToArm") {
        tranFileToArm();
    }
    else if (list.at(0) == "getFileFromArm") {
        getFileFromArm();
    }
    else if (list.at(0) == "Tcp_FileTransfer") {
        TcpFileTransfer_cmd(cmd.mid(18));
    }
    else if (list.at(0) == "ComTcpClient") {
        TcpFileTransfer_cmd(cmd.mid(14));
    }
    else if (list.at(0) == "HalconDKJ") {
        HalconDKJ_cmd(cmd.mid(11));
    }
    else if (list.at(0) == "delete_material") {
        deleteMaterial(list.at(1), list.at(2));
    }
    else if (list.at(0) == "Qml") {
        Qml_cmd(cmd.mid(5));
    }
    else if (list.at(0) == "reload_para_pack") {
        reload_para_pack();
    }
}
void ParamMge::TcpFileTransfer_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "importFile") {
        importFile(list.at(1));
    }
}

void ParamMge::ComTcpClient_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "importFile") {
        importFile(list.at(1));
    }
}
void ParamMge::HalconDKJ_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "materialInfo") {
        int nMaterial = list.at(1).toInt();
        double dThick = list.at(2).toInt() * 0.5;
        //QVariant tvar = try_get_ini_para(QString("material_%1").arg(nMaterial),"0");
        QVariant tvar = try_get_path_fp_para(m_strParaPath + "TechLibrary", "UP530", "material.ini", QString("material_%1").arg(nMaterial), "0");
        QString strMaterialName = tvar.toString();
        QString strThick = QString(" %1 mm").arg(dThick);
        QString strTextureName = strMaterialName + strThick;

        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "UP530/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
            //创建工艺目录
            AddNewMaterial(strCurPath, strTextureName, 0);
        }

        set_local_para("m_strMaterialName", strTextureName);
        //刷新页面显示
        emit m_trans->update_texturename(strTextureName);
    }
}

void ParamMge::Qml_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "new_texture") {
        QString strTextureName = list.at(1);
        //是否启用图层独立参数 启用-1  不启用-0
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "UP530/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
            AddNewMaterial(strCurPath, strTextureName, m_nUseLayerSelfParam);
        }
        else {
            int n_Ret = show_question_mesgbox(tr("新建材质"),
                tr("材质【(%1)】已存在，"
                    "<br>是否修改参数？").arg(strTextureName));
            if (n_Ret == 1) {
                //选择确认修改参数，就更新材质参数。
                AddNewMaterial(strCurPath, strTextureName, m_nUseLayerSelfParam);
            }
        }
        //show_warning_mesgbox(tr("新建材质"),tr("该材质已存在请勿重复创建"));
    }
    else if (list.at(0) == "GlueVision_new_texture") {
        QString strTextureName = list.at(1);
        //是否启用图层独立参数 启用-1  不启用-0
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "YSGlue1080/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
            AddNewMaterial_Glue(strCurPath, strTextureName, m_nUseLayerSelfParam);
        }
        else {
            int n_Ret = show_question_mesgbox(tr("新建材质"),
                tr("材质【(%1)】已存在，"
                    "<br>是否修改参数？").arg(strTextureName));
            if (n_Ret == 1) {
                //选择确认修改参数，就更新材质参数。
                AddNewMaterial_Glue(strCurPath, strTextureName, m_nUseLayerSelfParam);
            }
        }
    }
    else if (list.at(0) == "modify_texture") {
        QString strTextureName = list.at(1);
        //是否启用图层独立参数 启用-1  不启用-0
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "UP530/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
        }
        modifyMaterial(strCurPath, strTextureName, m_nUseLayerSelfParam);
    }
    else if (list.at(0) == "GlueVision_modify_texture") {
        QString strTextureName = list.at(1);
        //是否启用图层独立参数 启用-1  不启用-0
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "YSGlue1080/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
        }
        modifyMaterial_Glue(strCurPath, strTextureName, m_nUseLayerSelfParam);
    }
    else if (list.at(0) == "GlueVision_modify_texture") {
        QString strTextureName = list.at(1);
        //是否启用图层独立参数 启用-1  不启用-0
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        //在目录下查看是否有该材质目录，没有就创建
        QString strCurPath = m_strTechPath + "UP530/" + strTextureName;
        QDir tpath(strCurPath);
        if (tpath.exists() == false) {
            tpath.mkdir(strCurPath);//创建目录
        }
        modifyMaterial(strCurPath, strTextureName, m_nUseLayerSelfParam);
    }
    else if (list.at(0) == "material_change") {
        QStringList namelist = list.at(1).split(" ");
        int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
        if (nMachType != 3) {
            int ncount = namelist.count();
            if (ncount < 2) {
                show_warning_mesgbox("材质名称格式错误", "材质名称与厚度数值之间没有空格隔开：如 ABC 1 mm");
                return;
            }

            double dLen = namelist.at(ncount - 2).toDouble();
            QString sLen = QString::number(dLen, 'f', 1);
            dLen = sLen.toDouble();
            send_cmd("Tcp_FileTransfer", "HalconDKJ#material_thick#" + QString("%1").arg(dLen));
            if (m_dLastMaterialThick == dLen) {    //厚度不变不重复执行自适应map
                return;
            }
            m_dLastMaterialThick = dLen;

            QFile sfile(m_strTechPath + "UP530/VisionOffset.ini"); //材质厚度偏移文件
            if (!sfile.exists()) {
                sfile.open(QIODevice::WriteOnly | QIODevice::Truncate);//Truncate表示清空文件再写入
                sfile.close();
            }
            //切换材质厚度时 更新 【材质厚度偏移量】的值
            emit m_trans->update_VisionOffset(m_dLastMaterialThick);
            m_dLastThcikOffset = try_get_path_fp_para(m_strParaPath + "TechLibrary", "UP530", "VisionOffset.ini", "thickoffset_" + QString::number(m_dLastMaterialThick, 'f', 1), "0.0").toDouble();
            send_cmd("VisionFunc", "ParamMge#CreateAdaptiveMap#" + QString("%1").arg(m_dLastMaterialThick + m_dLastThcikOffset));
        }
        //刷新页面显示
        emit m_trans->update_texturename(list.at(1));
    }
    else if (list.at(0) == "thickoffset") {
        if (m_dLastThcikOffset == list.at(1).toDouble()) {
            return;
        }
        m_dLastThcikOffset = list.at(1).toDouble();
        QFile sfile(m_strTechPath + "UP530/VisionOffset.ini");
        if (!sfile.exists()) {
            sfile.open(QIODevice::WriteOnly | QIODevice::Truncate);//Truncate表示清空文件再写入
            sfile.close();
        }
        set_path_fp_para(m_strParaPath + "TechLibrary", "UP530", "VisionOffset.ini", "thickoffset_" + QString::number(m_dLastMaterialThick, 'f', 1), m_dLastThcikOffset);
        send_cmd("VisionFunc", "ParamMge#CreateAdaptiveMap#" + QString("%1").arg(m_dLastMaterialThick + m_dLastThcikOffset));
        qDebug() << "材质厚度=" << m_dLastMaterialThick << " 厚度偏移=" << m_dLastThcikOffset;
    }
    else if (list.at(0) == "current_material") { //单纯截取材质厚度发给qml
        QStringList namelist = list.at(1).split(" ");
        int ncount = namelist.count();
        int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
        if (nMachType != 3) {
            if (ncount < 2) {
                show_warning_mesgbox("材质名称格式错误", "材质名称与厚度数值之间没有空格隔开：如 ABC 1 mm");
                return;
            }
            m_dLastMaterialThick = namelist.at(ncount - 2).toDouble();
            emit m_trans->update_VisionOffset(m_dLastMaterialThick);
        }
    }
    else if (list.at(0) == "fresh_parameter") {
        m_trans->qml_fresh_parameter();
    }
    else if (list.at(0) == "uppack_lockzip") {
        //检查路径是否存在
        QString UDisk_dir = try_get_ini_para("m_strUDiskPath", "D:\\").toString();
        QDir dir(UDisk_dir);
        if (!dir.exists())
        {
            show_warning_mesgbox("未检测到U盘", "请重新拔插U盘并等待5秒钟再操作");
            return;
        }
        QString strLockZip = UDisk_dir + '\\' + "LockInfo.yszip";
        QFile tfile(strLockZip);
        if (tfile.exists() == false) {
            show_warning_mesgbox("导入锁机时间参数异常", "参数包不存在");
            return;
        }

        importLockFile(strLockZip);
        Msleep(1000);
        show_info_mesgbox("导入锁机时间参数", "导入完成");
    }
    else if (list.at(0) == "make_lockzip") {
        QString UDisk_dir = try_get_ini_para("m_strUDiskPath", "D:\\").toString();

        //检查路径是否存在
        QDir dir(UDisk_dir);
        if (!dir.exists())
        {
            show_warning_mesgbox("未检测到U盘", "请重新拔插U盘并等待5秒钟再操作");
            return;
        }

        //make_zipfile();

        QString strLockZip = UDisk_dir + '\\' + "LockInfo.yszip";
        exportLockFile(strLockZip);
        QFile tfile(strLockZip);
        if (tfile.exists() == false) {
            show_warning_mesgbox("导出锁机时间参数异常", "导出失败");
            return;
        }

        show_info_mesgbox("导出锁机时间参数", "导出完成");
    }
    else if (list.at(0) == "make_work_para_zip") {
        QString UDisk_dir = try_get_ini_para("m_strUDiskPath", "D:\\").toString();

        //检查路径是否存在
        QDir dir(UDisk_dir);
        if (!dir.exists())
        {
            show_warning_mesgbox("未检测到U盘", "请重新拔插U盘并等待5秒钟再操作");
            return;
        }

        //make_zipfile();

        QString strParaZip = UDisk_dir + '\\' + "ParaInfo.yszip";
        QString strTechZip = UDisk_dir + '\\' + "TechInfo.yszip";
        exportFile(strParaZip);
        exportTechFile(strTechZip);
        QFile tfile(strParaZip);
        if (tfile.exists() == false) {
            show_warning_mesgbox("导出参数异常", "导出失败");
            return;
        }

        show_info_mesgbox("导出参数", "导出完成");
    }
    else if (list.at(0) == "uppack_work_para_zip") {
        //检查路径是否存在
        QString UDisk_dir = try_get_ini_para("m_strUDiskPath", "D:\\").toString();
        QDir dir(UDisk_dir);
        if (!dir.exists())
        {
            show_warning_mesgbox("未检测到U盘", "请重新拔插U盘并等待5秒钟再操作");
            return;
        }
        QString strParaZip = UDisk_dir + '\\' + "ParaInfo.yszip";
        QString strTechZip = UDisk_dir + '\\' + "TechInfo.yszip";
        QFile tfile(strParaZip);
        if (tfile.exists() == false) {
            show_warning_mesgbox("导入参数异常", "参数包不存在");
            return;
        }

        //unpack_zipfile();
        importFile(strParaZip);
        importTechFile(strTechZip);
        Msleep(1000);
        show_info_mesgbox("导入参数", "导入完成,重启系统参数才能生效");
    }
}

/** 获取激光加工工艺
 * @brief ParamMge::get_laser_tech
 * @return
 */
QVariantList ParamMge::get_laser_tech()
{
    QVariantList tlist;
    tlist.append("LaserCut");
    tlist.append("Engraving");
    return tlist;
}

/** 设置当前接收参数的moduleID
 * @brief ParamMge::set_cur_module
 * @param strModuleID
 */
void ParamMge::set_cur_module(QString strModuleID)
{
    m_strCurModuleID = strModuleID;
}

/** 通过写对应module的ini文件实现参数传递
 * @brief ParamMge::send_para
 * @param strParaName 参数名
 * @param varValue 参数值
 */
void ParamMge::send_para(QString strParaName, QVariant varValue)
{
    BaseModule* pBase = get_module_base(m_strCurModuleID);
    pBase->set_ini_para(strParaName, varValue.toString());
}

/** 读取Config目录下的ini文件
 * @brief ParamMge::exportSubFile
 * @param ini_file
 * @param pSet
 */
void ParamMge::exportSubFile(QString ini_file, QSettings* pSet)
{
    pSet->beginGroup(ini_file);

    QString filepath = m_strParaPath + ini_file;
    QString strValue = "";
    // 加载ini配置文件
    QFile file(filepath);
    if (file.open(QIODevice::ReadOnly)) {
        QSettings set(filepath, QSettings::IniFormat);
        set.setIniCodec(QTextCodec::codecForName("UTF-8"));
        QStringList keyList = set.allKeys();
        foreach(QString key, keyList) {
            //            pSet->setValue(key,set.value(key));
            if (ini_file == "param_mge.ini") {
                strValue = get_local_para(key).toString();
            }
            else {
                strValue = get_ini_para(key).toString();
            }
            //            if(key=="m_strMaterialName"){
            //                qDebug()<<"m_strMaterialName:"<<strValue;
            //            }
            pSet->setValue(key, strValue);
        }
    }
    else {
        qDebug() << "配置文件打开失败:" << filepath;
    }
    file.close();

    pSet->endGroup();
    //pSet->sync();
}

void ParamMge::importSubFile(QString ini_file, QSettings* pSet)
{
    QString filepath = m_strParaPath + ini_file;
    //删除文件
    QFile::remove(filepath);

    //创建文件
    QFile file(filepath);
    if (!file.exists()) {
        file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
        file.close();
    }

    //读取目标文件对应的组
    // 加载ini配置文件
    if (file.open(QIODevice::ReadOnly)) {
        file.close();
        QSettings set(filepath, QSettings::IniFormat);
        set.setIniCodec(QTextCodec::codecForName("UTF-8"));
        //读取导入的ini信息
        pSet->beginGroup(ini_file);
        QStringList keyList = pSet->allKeys();
        foreach(QString key, keyList) {
            set.setValue(key, pSet->value(key));
        }
        pSet->endGroup();
    }
    else {
        qDebug() << "配置文件打开失败:" << filepath;
    }
}
void ParamMge::importSubFile_para(QString ini_file, QSettings* pSet)
{
    //读取导入的ini信息
    pSet->beginGroup(ini_file);
    QStringList keyList = pSet->allKeys();
    foreach(QString key, keyList) {
        if (ini_file == "global.ini") {
            QString str = pSet->value(key).toString();
            if (key == "m_nPCLanguage") { //不修改当前语言
                continue;
            }
            set_ini_para(key, str);
        }
        else if (ini_file == "param_mge.ini") {
            if (key == "m_strMaterialName") {
                QString sValue = get_local_para(key).toString();
                if (sValue.isEmpty()) {
                    set_local_para(key, pSet->value(key).toString());
                }
            }
            else {
                set_local_para(key, pSet->value(key).toString());
            }
        }
        else if (ini_file == "GtsGlueMotion.ini") {
            QString str = pSet->value(key).toString();
            set_module_para("GtsGlueMotion.ini", key, str);
        }
    }
    pSet->endGroup();
}

void ParamMge::deleteMaterial(QString strPack, QString strMaterial)
{
    QString strPath = m_strTechPath + strPack + "/" + strMaterial;
    delete_file(strPath);
    emit update_paralist();//更新材质列表
    //更新材质下载到终端
    int nisConneted = try_get_ini_para("m_nConnectStd", "0").toUInt();
    if (nisConneted) {
        tranTechFileToArm();
    }
}
/** 根据材质名路径 和材质名，新建LaserCut.ini和Engraving.ini参数
 * @brief ParamMge::modifyMaterial
 * @param strPath
 * @param strTextureName
 */
void ParamMge::AddNewMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    //不管有没有启用图层参数独立，下列的参数都得生成。避免启用参数独立时，访问不到数据
//    if(nUseLayerSelfParam==0){
    //1、生成通用图层参数
        //①修改切割参数
    QString LaserCutpath = strMaterialPath + QString("/LaserCut.ini");
    QFileInfo info(LaserCutpath);
    if (!info.exists()) {
        QFile file(LaserCutpath);
        file.open(QIODevice::WriteOnly);
        file.close();
    }
    // 创建ini配置库
    QSettings ini(LaserCutpath, QSettings::IniFormat);
    ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
    // [3-1]设置基础参数
    ini.setValue("m_dCutSpeed", try_get_ini_para("m_dNewCutSpeed", "10"));
    ini.setValue("m_dCutJumpSpeed", 100);
    ini.setValue("m_nCutLaserPower", try_get_ini_para("m_nNewCutLaserPower", "50"));
    ini.setValue("m_nCutGasPower", try_get_ini_para("m_nNewCutGasPower", "50"));
    // [3-4]同步INI，写入文件中去
    ini.sync();

    //②修改雕刻参数
    QString Engravingpath = strMaterialPath + QString("/Engraving.ini");
    QFileInfo info1(Engravingpath);
    if (!info1.exists()) {
        QFile file(Engravingpath);
        file.open(QIODevice::WriteOnly);
        file.close();
    }
    // 创建ini配置库
    QSettings ini1(Engravingpath, QSettings::IniFormat);
    ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
    ini1.setValue("m_dEngSpeed", try_get_ini_para("m_dNewEngSpeed", "200"));
    ini1.setValue("m_dEngJumpSpeed", 100);
    ini1.setValue("m_nMinLaserPower", 0);
    ini1.setValue("m_nMaxLaserPower", try_get_ini_para("m_nNewMaxLaserPower", "50"));
    ini1.setValue("m_nEngGasPower", try_get_ini_para("m_nNewEngGasPower", "50"));
    ini1.setValue("m_dEngPrecision", try_get_ini_para("m_dNewEngPrecision", "0.2"));
    ini1.setValue("m_dBlankSize", 2);
    ini1.setValue("m_nEnableBlank", 0);
    ini1.setValue("m_nEnableFram", 0);
    // 同步INI，写入文件中去
    ini1.sync();
    //    }
    //    else if(nUseLayerSelfParam==1){   //启用图层参数独立
            //2、生成独立图层参数
    QString strCutpath = strMaterialPath + "/" + "LaserCut/";
    QString strEngpath = strMaterialPath + "/" + "Engraving/";
    QFileInfo infocut(strCutpath);
    QFileInfo infoeng(strEngpath);
    QDir tp;
    if (!infocut.exists()) {
        tp.mkdir(strCutpath);
    }
    if (!infoeng.exists()) {
        tp.mkdir(strEngpath);
    }
    //创建配置文件
    for (int i = 0; i < 12; i++) {
        QString path = strCutpath + QString("%1.ini").arg(i);
        QFileInfo info(path);
        if (!info.exists()) {
            // [3]需要创建ini配置库
            QFile file(path);
            file.open(QIODevice::WriteOnly);
            file.close();
        }
        QSettings ini(path, QSettings::IniFormat);
        ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
        // [3-1]设置基础参数
        ini.setValue("m_dCutSpeed", try_get_ini_para("m_dNewCutSpeed", "10"));
        ini.setValue("m_dCutJumpSpeed", 100);
        ini.setValue("m_nCutLaserPower", try_get_ini_para("m_nNewCutLaserPower", "50"));
        ini.setValue("m_nCutGasPower", try_get_ini_para("m_nNewCutGasPower", "50"));
        // [3-4]同步INI，写入文件中去
        ini.sync();
    }
    for (int i = 0; i < 12; i++) {
        QString path = strEngpath + QString("%1.ini").arg(i);
        QFileInfo info(path);
        if (!info.exists()) {
            // [3]需要创建ini配置库
            QFile file(path);
            file.open(QIODevice::WriteOnly);
            file.close();
        }
        QSettings ini(path, QSettings::IniFormat);
        ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
        // [3-1]设置基础参数
        ini.setValue("m_dEngSpeed", try_get_ini_para("m_dNewEngSpeed", "200"));
        ini.setValue("m_dEngJumpSpeed", 100);
        ini.setValue("m_nMinLaserPower", 0);
        ini.setValue("m_nMaxLaserPower", try_get_ini_para("m_nNewMaxLaserPower", "50"));
        ini.setValue("m_nEngGasPower", try_get_ini_para("m_nNewEngGasPower", "50"));
        ini.setValue("m_dEngPrecision", try_get_ini_para("m_dNewEngPrecision", "0.2"));
        ini.setValue("m_dBlankSize", 2);
        ini.setValue("m_nEnableBlank", 0);
        ini.setValue("m_nEnableFram", 0);
        // [3-4]同步INI，写入文件中去
        ini.sync();
    }

    //    }
    set_local_para("m_strMaterialName", strMaterialName);
    //刷新页面显示
    emit m_trans->update_texturename(strMaterialName);
    //更新材质下载到终端
    int nisConneted = try_get_ini_para("m_nConnectStd", "0").toUInt();
    if (nisConneted) {
        tranTechFileToArm();
    }
}
/** 根据材质名路径 和材质名，更新LaserCut.ini和Engraving.ini参数
 * @brief ParamMge::modifyMaterial
 * @param strPath
 * @param strTextureName
 */
void ParamMge::modifyMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    if (nUseLayerSelfParam == 0) {
        //①修改切割参数
        QString LaserCutpath = strMaterialPath + QString("/LaserCut.ini");
        QFileInfo info(LaserCutpath);
        if (!info.exists()) {
            QFile file(LaserCutpath);
            file.open(QIODevice::WriteOnly);
            file.close();
        }
        // 创建ini配置库
        QSettings ini(LaserCutpath, QSettings::IniFormat);
        ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
        // [3-1]设置基础参数
        ini.setValue("m_dCutSpeed", try_get_ini_para("m_dCutSpeed", "10"));
        ini.setValue("m_dCutJumpSpeed", 100);
        ini.setValue("m_nCutLaserPower", try_get_ini_para("m_nCutLaserPower", "50"));
        ini.setValue("m_nCutGasPower", try_get_ini_para("m_nCutGasPower", "50"));
        // [3-4]同步INI，写入文件中去
        ini.sync();

        //②修改雕刻参数
        QString Engravingpath = strMaterialPath + QString("/Engraving.ini");
        QFileInfo info1(Engravingpath);
        if (!info1.exists()) {
            QFile file(Engravingpath);
            file.open(QIODevice::WriteOnly);
            file.close();
        }
        // 创建ini配置库
        QSettings ini1(Engravingpath, QSettings::IniFormat);
        ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
        ini1.setValue("m_dEngSpeed", try_get_ini_para("m_dEngSpeed", "200"));
        ini1.setValue("m_dEngJumpSpeed", 100);
        ini1.setValue("m_nMinLaserPower", 0);
        ini1.setValue("m_nMaxLaserPower", try_get_ini_para("m_nMaxLaserPower", "50"));
        ini1.setValue("m_nEngGasPower", try_get_ini_para("m_nEngGasPower", "50"));
        ini1.setValue("m_dEngPrecision", try_get_ini_para("m_dEngPrecision", "0.2"));
        ini1.setValue("m_dBlankSize", 2);
        ini1.setValue("m_nEnableBlank", 0);
        ini1.setValue("m_nEnableFram", 0);
        // 同步INI，写入文件中去
        ini1.sync();
    }
    else if (nUseLayerSelfParam == 1) {   //启用图层参数独立
        QString strCutpath = strMaterialPath + "/" + "LaserCut/";
        QString strEngpath = strMaterialPath + "/" + "Engraving/";
        QFileInfo infocut(strCutpath);
        QFileInfo infoeng(strEngpath);
        QDir tp;
        if (!infocut.exists()) {
            tp.mkdir(strCutpath);
        }
        if (!infoeng.exists()) {
            tp.mkdir(strEngpath);
        }
        //创建配置文件
        for (int i = 0; i < 12; i++) {
            QString path = strCutpath + QString("%1.ini").arg(i);
            QFileInfo info(path);
            if (!info.exists()) {
                // [3]需要创建ini配置库
                QFile file(path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            QSettings ini(path, QSettings::IniFormat);
            ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
            // [3-1]设置基础参数
            ini.setValue("m_dCutSpeed", try_get_ini_para("m_dCutSpeed", "10"));
            ini.setValue("m_dCutJumpSpeed", 100);
            ini.setValue("m_nCutLaserPower", try_get_ini_para("m_nCutLaserPower", "50"));
            ini.setValue("m_nCutGasPower", try_get_ini_para("m_nCutGasPower", "50"));
            // [3-4]同步INI，写入文件中去
            ini.sync();
        }
        for (int i = 0; i < 12; i++) {
            QString path = strEngpath + QString("%1.ini").arg(i);
            QFileInfo info(path);
            if (!info.exists()) {
                // [3]需要创建ini配置库
                QFile file(path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            QSettings ini(path, QSettings::IniFormat);
            ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
            // [3-1]设置基础参数
            ini.setValue("m_dEngSpeed", try_get_ini_para("m_dEngSpeed", "200"));
            ini.setValue("m_dEngJumpSpeed", 100);
            ini.setValue("m_nMinLaserPower", 0);
            ini.setValue("m_nMaxLaserPower", try_get_ini_para("m_nMaxLaserPower", "50"));
            ini.setValue("m_nEngGasPower", try_get_ini_para("m_nEngGasPower", "50"));
            ini.setValue("m_dEngPrecision", try_get_ini_para("m_dEngPrecision", "0.2"));
            ini.setValue("m_dBlankSize", 2);
            ini.setValue("m_nEnableBlank", 0);
            ini.setValue("m_nEnableFram", 0);
            // [3-4]同步INI，写入文件中去
            ini.sync();
        }
    }
    set_local_para("m_strMaterialName", strMaterialName);
    //刷新页面显示
    emit m_trans->update_texturename(strMaterialName);
    //更新材质下载到终端
    int nisConneted = try_get_ini_para("m_nConnectStd", "0").toUInt();
    if (nisConneted) {
        tranTechFileToArm();
    }
}

void ParamMge::deleteMaterial_Glue(QString strPack, QString strMaterial)
{
    QString strPath = m_strTechPath + strPack + "/" + strMaterial;
    delete_file(strPath);
    emit update_paralist();//更新材质列表
}

void ParamMge::AddNewMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    //点胶视觉只用通用参数，不生成独立图层参数
    if (true) {
        QString GlueVisionpath = strMaterialPath + QString("/VisionParams.ini");
        QFileInfo info(GlueVisionpath);
        if (!info.exists()) {
            QFile file(GlueVisionpath);
            file.open(QIODevice::WriteOnly);
            file.close();
        }
        // 创建ini配置库
        QSettings ini(GlueVisionpath, QSettings::IniFormat);
        ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
        // [3-1]设置基础参数
        ini.setValue("m_dMatchScore", try_get_ini_para("m_dNewMatchScore", "0.8"));
        ini.setValue("m_dDefMatchScore", try_get_ini_para("m_dNewDefMatchScore", "0.95"));
        ini.setValue("m_nSmooth", try_get_ini_para("m_nNewSmooth", "30"));
        ini.setValue("m_dAngleStar", try_get_ini_para("m_dNewAngleStar", "-45"));
        ini.setValue("m_dAngleExternt", try_get_ini_para("m_dNewAngleExternt", "360"));
        ini.setValue("m_dOverLapVal", try_get_ini_para("m_dNewOverLapVal", "0.9"));
        ini.setValue("m_dScaleNum", try_get_ini_para("m_dNewScaleNum", "0.04"));
        ini.setValue("m_dGreedNum", try_get_ini_para("m_dNewGreedNum", "0.9"));
        ini.setValue("m_nDeformation", try_get_ini_para("m_nNewDeformation", "2"));
        ini.setValue("m_dDefAreaPercent", try_get_ini_para("m_dNewDefAreaPercent", "10"));
        ini.setValue("m_nDifferenceArea", try_get_ini_para("m_nNewDifferenceArea", "15000"));
        ini.setValue("m_nGlueExposure", try_get_ini_para("m_nNewGlueExposure", "35000"));
        ini.setValue("m_dGlueGain", try_get_ini_para("m_dNewGlueGain", "0"));
        // [3-4]同步INI，写入文件中去
        ini.sync();
    }
    //1、生成通用点胶参数
    if (true) {
        //①Point
        if (true) {
            QString GluePointpath = strMaterialPath + QString("/Point.ini");
            QFileInfo info(GluePointpath);
            if (!info.exists()) {
                QFile file(GluePointpath);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            // 创建ini配置库
            QSettings ini(GluePointpath, QSettings::IniFormat);
            ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
            // [3-1]设置基础参数
            ini.setValue("m_dGluePointSpeed", 13000);
            ini.setValue("m_dPointPspLen", 3);
            ini.setValue("m_nPointHighTime", 22);
            ini.setValue("m_dExtensionStartLen", 0);
            ini.setValue("m_dExtensionEndingLen", 0);
            ini.setValue("m_nCircleDelayPoint", 0);
            // [3-4]同步INI，写入文件中去
            ini.sync();
        }
        //②Line
        if (true) {
            QString GlueLinepath = strMaterialPath + QString("/Line.ini");
            QFileInfo info1(GlueLinepath);
            if (!info1.exists()) {
                QFile file(GlueLinepath);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            // 创建ini配置库
            QSettings ini1(GlueLinepath, QSettings::IniFormat);
            ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
            ini1.setValue("m_dGlueLineSpeed", 100);
            ini1.setValue("m_dLinePspLen", 3);
            ini1.setValue("m_dAdvanceOpenGlueTime", 0);
            ini1.setValue("m_dAdvanceCloseGlueTime", 35);
            ini1.setValue("m_dExtensionStartLen", 3);
            ini1.setValue("m_dExtensionEndingLen", 2);
            ini1.setValue("m_dDrawingHeight", 10);
            ini1.setValue("m_dDrawingSpeed", 120);
            ini1.setValue("m_nCircleDelayLine", 0);
            ini1.setValue("m_dLinePauseLen", 1.5);
            // 同步INI，写入文件中去
            ini1.sync();
        }
        //③Line
        if (true) {
            QString GlueLine1path = strMaterialPath + QString("/Line1.ini");
            QFileInfo info1(GlueLine1path);
            if (!info1.exists()) {
                QFile file(GlueLine1path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            // 创建ini配置库
            QSettings ini1(GlueLine1path, QSettings::IniFormat);
            ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
            ini1.setValue("m_dGlueLineSpeed", 100);
            ini1.setValue("m_dLinePspLen", 3);
            ini1.setValue("m_dAdvanceOpenGlueTime", 0);
            ini1.setValue("m_dAdvanceCloseGlueTime", 35);
            ini1.setValue("m_dExtensionStartLen", 3);
            ini1.setValue("m_dExtensionEndingLen", 2);
            ini1.setValue("m_dDrawingHeight", 10);
            ini1.setValue("m_dDrawingSpeed", 120);
            ini1.setValue("m_nCircleDelayLine", 0);
            ini1.setValue("m_dLinePauseLen", 1.5);
            // 同步INI，写入文件中去
            ini1.sync();
        }
    }
    //2、生成独立图层参数
    if (true) {
        QString GluePointpath = strMaterialPath + "/Point/";
        QString GlueLinepath = strMaterialPath + "/Line/";
        QString GlueLine1path = strMaterialPath + "/Line1/";

        QFileInfo infoPoint(GluePointpath);
        QFileInfo infoLine(GlueLinepath);
        QFileInfo infoLine1(GlueLine1path);
        QDir tp;
        if (!infoPoint.exists()) {
            tp.mkdir(GluePointpath);
        }
        if (!infoLine.exists()) {
            tp.mkdir(GlueLinepath);
        }
        if (!infoLine1.exists()) {
            tp.mkdir(GlueLine1path);
        }
        //创建配置文件
        for (int i = 0; i < LAYERNUM; i++) { //Point
            QString path = GluePointpath + QString("%1.ini").arg(i);
            QFileInfo info(path);
            if (!info.exists()) {
                // [3]需要创建ini配置库
                QFile file(path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            QSettings ini(path, QSettings::IniFormat);
            ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
            // [3-1]设置基础参数
            ini.setValue("m_dGluePointSpeed", 13000);
            ini.setValue("m_dPointPspLen", 3);
            ini.setValue("m_nPointHighTime", 22);
            ini.setValue("m_dExtensionStartLen", 0);
            ini.setValue("m_dExtensionEndingLen", 0);
            ini.setValue("m_nCircleDelayPoint", 0);
            // [3-4]同步INI，写入文件中去
            ini.sync();
        }
        for (int i = 0; i < LAYERNUM; i++) { //Line
            QString path = GlueLinepath + QString("%1.ini").arg(i);
            QFileInfo info(path);
            if (!info.exists()) {
                // [3]需要创建ini配置库
                QFile file(path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            QSettings ini1(path, QSettings::IniFormat);
            ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
            ini1.setValue("m_dGlueLineSpeed", 100);
            ini1.setValue("m_dLinePspLen", 3);
            ini1.setValue("m_dAdvanceOpenGlueTime", 0);
            ini1.setValue("m_dAdvanceCloseGlueTime", 35);
            ini1.setValue("m_dExtensionStartLen", 3);
            ini1.setValue("m_dExtensionEndingLen", 2);
            ini1.setValue("m_dDrawingHeight", 10);
            ini1.setValue("m_dDrawingSpeed", 120);
            ini1.setValue("m_nCircleDelayLine", 0);
            ini1.setValue("m_dLinePauseLen", 1.5);
            // [3-4]同步INI，写入文件中去
            ini1.sync();
        }
        for (int i = 0; i < LAYERNUM; i++) { //Line1
            QString path = GlueLine1path + QString("%1.ini").arg(i);
            QFileInfo info(path);
            if (!info.exists()) {
                // [3]需要创建ini配置库
                QFile file(path);
                file.open(QIODevice::WriteOnly);
                file.close();
            }
            QSettings ini1(path, QSettings::IniFormat);
            ini1.setIniCodec(QTextCodec::codecForName("UTF-8"));
            ini1.setValue("m_dGlueLineSpeed", 100);
            ini1.setValue("m_dLinePspLen", 3);
            ini1.setValue("m_dAdvanceOpenGlueTime", 0);
            ini1.setValue("m_dAdvanceCloseGlueTime", 35);
            ini1.setValue("m_dExtensionStartLen", 3);
            ini1.setValue("m_dExtensionEndingLen", 2);
            ini1.setValue("m_dDrawingHeight", 10);
            ini1.setValue("m_dDrawingSpeed", 120);
            ini1.setValue("m_nCircleDelayLine", 0);
            ini1.setValue("m_dLinePauseLen", 1.5);
            // [3-4]同步INI，写入文件中去
            ini1.sync();
        }
    }
    set_local_para("m_strMaterialName", strMaterialName);
    //刷新页面显示
    emit m_trans->update_texturename(strMaterialName);
}

void ParamMge::modifyMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    //①修改切割参数
    QString GlueVisionpath = strMaterialPath + QString("/VisionParams.ini");
    QFileInfo info(GlueVisionpath);
    if (!info.exists()) {
        QFile file(GlueVisionpath);
        file.open(QIODevice::WriteOnly);
        file.close();
    }
    // 创建ini配置库
    QSettings ini(GlueVisionpath, QSettings::IniFormat);
    ini.setIniCodec(QTextCodec::codecForName("UTF-8"));
    // [3-1]设置基础参数
    ini.setValue("m_dMatchScore", try_get_ini_para("m_dMatchScore", "0.8"));
    ini.setValue("m_dDefMatchScore", try_get_ini_para("m_dDefMatchScore", "0.95"));
    ini.setValue("m_nSmooth", try_get_ini_para("m_nSmooth", "30"));
    ini.setValue("m_dAngleStar", try_get_ini_para("m_dAngleStar", "-45"));
    ini.setValue("m_dAngleExternt", try_get_ini_para("m_dAngleExternt", "360"));
    ini.setValue("m_dOverLapVal", try_get_ini_para("m_dOverLapVal", "0.9"));
    ini.setValue("m_dScaleNum", try_get_ini_para("m_dScaleNum", "0.04"));
    ini.setValue("m_dGreedNum", try_get_ini_para("m_dGreedNum", "0.9"));
    ini.setValue("m_nDeformation", try_get_ini_para("m_nDeformation", "2"));
    ini.setValue("m_dDefAreaPercent", try_get_ini_para("m_dDefAreaPercent", "10"));
    ini.setValue("m_nDifferenceArea", try_get_ini_para("m_nNewDifferenceArea", "15000"));
    ini.setValue("m_nGlueExposure", try_get_ini_para("m_nGlueExposure", "35000"));
    ini.setValue("m_dGlueGain", try_get_ini_para("m_dGlueGain", "0"));
    // [3-4]同步INI，写入文件中去
    ini.sync();

    set_local_para("m_strMaterialName", strMaterialName);
    //刷新页面显示
    emit m_trans->update_texturename(strMaterialName);
}
bool ParamMge::delete_file(QString strPath) {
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

bool ParamMge::_clearDir(QString path)
{
    if (path.isEmpty())
    {
        return false;
    }

    QDir dir(path);
    if (!dir.exists())
    {
        return false;
    }

    dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot); //设置过滤

    QFileInfoList fileList = dir.entryInfoList(); // 获取所有的文件信息

    //遍历文件信息
    foreach(QFileInfo file, fileList)
    {
        // 是文件，删除
        if (file.isFile())
        {
            file.dir().remove(file.fileName());
        }
        else // 递归删除
        {
            _clearDir(file.absoluteFilePath());
            file.dir().rmdir(file.absoluteFilePath());
        }
    }

    return true;
}

QFileInfoList ParamMge::ergodic_compression_my(QDataStream& t_stream, QString rootPath, QString filePath)
{
    QDir dir(filePath);          //遍历各级子目录
    QDir fileDir(filePath);    //遍历子目录中所有文件

    //先遍历文件夹 添加进widget
    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::Hidden | QDir::NoSymLinks);
    QFileInfoList folderList = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);   //获取当前所有目录 QDir::Dirs 0x001 列出目录；

    int nFolderLen = folderList.size();
    t_stream << nFolderLen;
    for (int i = 0; i != folderList.size(); i++)         //自动递归添加各目录到上一级目录
    {
        QString namepath = folderList.at(i).absoluteFilePath();    //获取路径
        QFileInfo folderinfo = folderList.at(i);
        QString name = folderinfo.fileName();      //获取目录名

        QStringList list = folderinfo.absoluteFilePath().split(rootPath);
        //qDebug()<<"Dir:"<<folderinfo.absoluteFilePath().remove(list.at(0));
        QString dirName = "dir##" + name;
        t_stream << dirName;
        QFileInfoList child_file_list = ergodic_compression_my(t_stream, rootPath, namepath);          //进行递归 递归这个文件夹
        fileList.append(child_file_list);
        //  file_list.append(name);
    }
    /*添加path路径文件*/

    fileDir.setFilter(QDir::Files | QDir::Hidden | QDir::NoSymLinks);        //获取当前所有文件
    fileDir.setSorting(QDir::Name);
    QFileInfoList _fileList = fileDir.entryInfoList();
    int nFileLen = _fileList.size();
    t_stream << nFileLen;//文件数量
    for (int i = 0; i < nFileLen; ++i) //将当前目录中所有文件添加到treewidget中
    {
        QFileInfo fileInfo = _fileList.at(i);

        QString tfilename = "file##" + fileInfo.fileName();
        t_stream << tfilename;
        QString tfilepath = fileInfo.filePath();
        tfilename = fileInfo.fileName();
        QFile file(tfilepath);
        file.open(QIODevice::ReadOnly);//
        if (true)
        {
            t_stream << file.readAll();
            file.close();
        }
    }
    return fileList;
}

void ParamMge::compression_file_my(QString srcPath, QString destPath, QString strSuffix)
{
    qDebug() << QThread::currentThreadId();
    if (srcPath == nullptr || destPath == nullptr)
    {
        //emit compression_res_signal(ResultE::failed,100,tr("路径为空！"));
        vlog("路径为空，压缩数据失败");
        return;
    }
    QFileInfo fileDistInfo(destPath);
    if (fileDistInfo.isFile() && !(strSuffix == ".tech" || strSuffix == ".yszip" || strSuffix == ".dir" || strSuffix == ".upd"))   //目的路径不能为文件名
    {
        //emit compression_res_signal(ResultE::failed,100,tr("路径不能为文件！"));
        vlog("文件非.tech .dir .udp,目标路径不能是文件名");
        return;
    }

    QFileInfo fileInfo(srcPath);
    if (!fileInfo.isFile())//压缩的是一个文件夹 不是文件名
    {
        QString folderStr = srcPath.mid(srcPath.lastIndexOf("/")).remove("/");
        if (folderStr == nullptr)
        {
            //emit compression_res_signal(ResultE::failed,100,tr("压缩文件路径错误！"));
            return;
        }
        QString saveFileName;
        if (strSuffix == ".tech" || strSuffix == ".dir" || strSuffix == ".upd") {
            saveFileName = destPath;
        }
        else if (strSuffix == ".yszip") {
            saveFileName = destPath + "/" + folderStr + strSuffix;
        }
        qDebug() << "saveFileName:" << saveFileName;

        QFile file(saveFileName);
        if (!file.open(QIODevice::ReadWrite | QIODevice::Truncate)) {//Truncate表示清空文件再写入
            vlog("文件写入失败" + saveFileName);
            return;
        }
        //格式：目录数量 目录名称    文件数量 文件名称
        QDataStream t_stream(&file);
        t_stream << 1;
        QString dirName = "dir##" + folderStr;
        t_stream << dirName;
        vlog("压缩文件源" + folderStr);
        vlog("目标位置" + srcPath);
        this->ergodic_compression_my(t_stream, folderStr, srcPath);

        t_stream << 0;//文件数量0

        file.close();
        emit m_trans->update_tech_para_trans_progress(0.5);
    }
}

void ParamMge::decompression_file_my(QString srcPathAndName, QString destPath)
{
    qDebug() << QThread::currentThreadId();
    if (srcPathAndName == nullptr || destPath == nullptr)
    {
        //        emit decompression_res_signal(ResultE::failed,100,tr("路径为空！"));
        return;
    }
    QFileInfo destInfo(destPath);
    if (destInfo.isFile() || !destInfo.exists())
    {
        //        emit decompression_res_signal(ResultE::failed,100,tr("目的路径异常！"));
        show_warning_mesgbox("", tr("目的路径异常！"));
        return;
    }

    QFileInfo fileInfo(srcPathAndName);
    if (!fileInfo.isFile() || (fileInfo.suffix() != "yszip" && fileInfo.suffix() != "tech" && fileInfo.suffix() != "dir" && fileInfo.suffix() != "upd"))
    {
        //        emit decompression_res_signal(ResultE::failed,100,tr("压缩文件为空！"));
        show_warning_mesgbox("", tr("原路径异常！"));
        return;
    }
    //    emit decompression_res_signal(ResultE::running,50,tr("正在解压缩..."));

    QFile file(srcPathAndName);
    file.open(QIODevice::ReadOnly);//Truncate表示清空文件再写入
    QDataStream t_stream(&file);

    int dirlen;
    t_stream >> dirlen;
    for (int i = 0; i < dirlen; i++) {
        QString strName;
        t_stream >> strName;
        QStringList strlist = strName.split("##");
        if (strlist[0] == "dir") {
            QString resultPath = destPath + "/" + strlist[1];
            QDir destdir = QDir(resultPath);
            if (destdir.exists() == false) {
                destdir.mkdir(resultPath);
            }
            ergodic_decompression_my(t_stream, destPath, strlist[1]);
        }
    }

    file.close();
}

void ParamMge::ergodic_decompression_my(QDataStream& t_stream, QString rootPath, QString filePath)
{
    int nFolderLen = 0;
    t_stream >> nFolderLen;
    for (int i = 0; i < nFolderLen; i++) {
        QString strName;
        t_stream >> strName;
        QStringList strlist = strName.split("##");
        if (strlist[0] == "dir") {
            QString resultPath = rootPath + "/" + filePath + "/" + strlist[1];
            QDir destdir = QDir(resultPath);
            if (destdir.exists() == false) {
                destdir.mkdir(resultPath);
            }

            ergodic_decompression_my(t_stream, rootPath + "/" + filePath, strlist[1]);
        }
    }

    int nFileLen = 0;
    t_stream >> nFileLen;
    for (int j = 0; j < nFileLen; j++) {
        QString strName;
        t_stream >> strName;
        QStringList strlist = strName.split("##");
        if (strlist[0] == "file") {
            QString filepath = rootPath + "/" + filePath + "/" + strlist[1];
            //创建文件
            QFile file(filepath);
            if (!file.exists()) {
                file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
                file.close();
            }
            file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
            QByteArray tData;
            t_stream >> tData;
            file.write(tData);
            file.close();
        }
    }
}

QStringList ParamMge::get_all_file(QString path, QString filter)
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
QStringList ParamMge::get_all_files(QString path, QString filter, int nAndDir)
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

QVariantList ParamMge::get_all_dirs(QString path)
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

QVariantList ParamMge::get_dest_dirs(QString para_name)
{
    QVariantList tlist;
    if (para_name == "m_strPackName") {
        tlist = get_all_pack_dirs();
    }
    else if (para_name == "m_strMaterialName") {
        tlist = get_all_material_dirs();
    }
    else if (para_name == "m_strTechName") {
        int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
        QString packname = get_local_para("m_strPackName").toString();
        QString materialname = get_local_para("m_strMaterialName").toString();
        if (materialname.isEmpty()) {
            QVariantList list = get_all_material_dirs();
            if (list.count() > 0) {
                materialname = list[0].toString();
                set_local_para("m_strMaterialName", materialname);
            }
        }
        QString path = m_strTechPath + packname + "/" + materialname;
        if (m_nUseLayerSelfParam == 1) {
            tlist = get_all_tech_dirs();
        }
        else {
            QStringList slist = get_all_file(path, ".ini");
            foreach(QString item, slist) {
                tlist.append(item.remove(".ini"));
            }
        }
        //工艺类型筛选
        int nMachType = try_get_ini_para("m_nMachType", "0").toUInt();
        if (nMachType == 3) {
            int nGlueMachType = try_get_ini_para("m_nGlueMachType", "0").toInt();
            switch (nGlueMachType) {
            case 0: //("单头点胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 1: //("双头点胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 2: //qsTr("AB胶涂胶气缸")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Line") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 3: //qsTr("单头涂胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Line") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 4: //qsTr("双头涂胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 5: //qsTr("单头点胶+单头涂胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 6: //qsTr("单头点胶+双头涂胶")
                break;
            case 7: //qsTr("单头涂胶带扁胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Line") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 8: //qsTr("双头涂胶带扁胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;

            case 9: //qsTr("单头点胶+单头涂胶带扁胶")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;

            case 10: //qsTr("单头点胶+双头涂胶带扁胶")

                break;

            case 11: //("单头点胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 12: //("单头点胶+单头涂胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 13: //("双坐标系双点胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] != "Point") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 14: //("双坐标系双点胶双涂胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 15: //("双坐标系双点胶双涂胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            case 16: //("双坐标系双点胶双涂胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            default: //("双坐标系双点胶双涂胶+视觉")
                for (int i = 0; i < tlist.count(); i++) {
                    if (tlist[i] == "Line_1") {
                        tlist.removeAt(i);
                        i--;
                    }
                }
                break;
            }
        }
    }
    return tlist;
}

QVariantList ParamMge::get_all_pack_dirs()
{
    QString path = m_strTechPath;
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

QVariantList ParamMge::get_all_material_dirs()
{
    QString packname = get_local_para("m_strPackName").toString();
    QString path = m_strTechPath + packname;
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

QVariantList ParamMge::get_all_tech_dirs()
{
    QString packname = get_local_para("m_strPackName").toString();
    QString materialname = get_local_para("m_strMaterialName").toString();
    if (materialname.isEmpty()) {
        QVariantList list = get_all_material_dirs();
        if (list.count() > 0) {
            materialname = list[0].toString();
            set_local_para("m_strMaterialName", materialname);
        }
    }
    QString path = m_strTechPath + packname + "/" + materialname;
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

QVariantList ParamMge::get_para_selector(QString paratile)
{
    QVariantList tlist;
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    paratile = paratile.mid(0, 1);
    if (paratile == tr("0.软件参数") || paratile == "0") {
        tlist.append(tr("0.界面参数"));
        tlist.append(tr("1.系统信息"));

        //        tlist.append(tr("0.引线默认参数"));
        //        tlist.append(tr("1.微连默认参数"));
        //        tlist.append(tr("2.环切默认参数"));
        //        tlist.append(tr("3.缺口默认参数"));
        //        tlist.append(tr("4.补偿默认参数"));
    }
    else if (paratile == tr("1.用户参数") || paratile == "1") {
        tlist.append(tr("0.导图优化"));
        tlist.append(tr("1.绘图板"));
        tlist.append(tr("2.图层颜色"));
        tlist.append(tr("3.操作习惯"));
        tlist.append(tr("4.功能参数"));
        tlist.append(tr("5.排序辅助参数"));
    }
    else if (paratile == tr("2.CAM参数") || paratile == "2") {
        tlist.append(tr("0.界面参数"));
        tlist.append(tr("1.系统信息"));
    }
    else if (paratile == tr("3.调机测试") || paratile == "3") {
        tlist.append(tr("0.测试"));
    }
    return tlist;
}

QVariant ParamMge::get_foldernum(QString title)
{
    QVariant tvar;
    QStringList tlist = title.split(".");
    tvar = tlist.at(0);
    return tvar;
}

/**
 * @brief ParamMge::refresh_para
 */
void ParamMge::refresh_para()
{
    emit m_trans->qml_fresh_parameter();
}

/** 根据不同机型重新加载参数库
 * @brief ParamMge::reload_para_pack
 */
void ParamMge::reload_para_pack()
{
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 1) {//蓝光
        set_local_para("m_strPackName", "UP530");
        QVariantList MaterialList = get_all_material_dirs();
        if (MaterialList.count() != 0) {
            set_local_para("m_strMaterialName", MaterialList[0].toString());
        }
    }
    else if (nMachType == 2) {//marlin卡
        set_local_para("m_strPackName", "UP530");
        QVariantList MaterialList = get_all_material_dirs();
        if (MaterialList.count() != 0) {
            set_local_para("m_strMaterialName", MaterialList[0].toString());
        }
    }
    else if (nMachType == 0) {//白光
        set_local_para("m_strPackName", "UP530");
        QVariantList MaterialList = get_all_material_dirs();
        if (MaterialList.count() != 0) {
            set_local_para("m_strMaterialName", MaterialList[0].toString());
        }
    }
    else if (nMachType == 3) {//点胶机
        set_local_para("m_strPackName", "YSGlue1080");
        set_local_para("m_strMaterialName", "Cloth");
    }
    else if (nMachType == 4) {//热转印机
        set_local_para("m_strPackName", "UP530");
        QVariantList MaterialList = get_all_material_dirs();
        if (MaterialList.count() != 0) {
            set_local_para("m_strMaterialName", MaterialList[0].toString());
        }
    }
}

void ParamMge::updateCameraVisible(bool bStd)
{
    emit m_trans->updata_camera_visible(bStd);
}

QVariant ParamMge::get_config_path()
{
    return m_strParaPath;
}

QVariant ParamMge::try_get_path_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    return try_get_path_fp_para(configPath,pathName,foldername,filename,para,value);
}

void ParamMge::set_path_para(QString configPath, QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    set_path_fp_para(configPath,pathName,foldername,filename,para,value);
}

QVariant ParamMge::try_get_path_para(QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    return try_get_path_fp_para(pathName,foldername,filename,para,value);
}

void ParamMge::set_path_para(QString pathName, QString foldername, QString filename, QString para, QVariant value)
{
    set_path_fp_para(pathName,foldername,filename,para,value);
}

void ParamMge::importFile(QString strPath)
{
    QString para_dir = try_get_ini_para("para_dir", "").toString();

    QString filepath;
    if (strPath == "") {
        filepath = QFileDialog::getOpenFileName(nullptr, "导入参数", para_dir, tr("YSP Files (*.ysp )"));
        set_ini_para("para_dir", filepath);
    }
    else {
        filepath = strPath;
    }

    if (filepath == "") {
        return;
    }
    // 加载ini配置文件
    QSettings* t_set = new QSettings(filepath, QSettings::IniFormat);
    t_set->setIniCodec(QTextCodec::codecForName("UTF-8"));
    QString sUseType = try_get_ini_para("m_nUserType", "0").toString();
    importSubFile_para("global.ini", t_set);
    importSubFile_para("param_mge.ini", t_set);
    set_ini_para("m_nUserType", sUseType);//登录状态默认按上位机当前状态
    t_set->sync();
    t_set->deleteLater();

    emit m_trans->qml_fresh_parameter();
    //    show_info_mesgbox("导入参数","参数从文件导入完成");
    send_cmd("CadMgr2D", "ParamMge##initMachinePara");//更新运动参数
    emit m_trans->update_machine_para_trans_progress(1.0);
}

void ParamMge::exportFile(QString strPath)
{
    QString filename;
    if (strPath == "") {
        filename = QFileDialog::getSaveFileName(nullptr, "另存参数文件", "./default.ysp", tr("YSP file(*.ysp)"));
    }
    else {
        filename = strPath;
    }
    if (filename == "") {
        return;
    }
    // 确保文件存在，如果不存在则创建
    QFile file(filename);
    //if(!file.exists()){
    file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
    file.close();
    //}
    //file.open(QIODevice::WriteOnly);
    // 加载ini配置文件
    QSettings* t_set = new QSettings(filename, QSettings::IniFormat);
    t_set->setIniCodec(QTextCodec::codecForName("UTF-8"));

    exportSubFile("global.ini", t_set);
    exportSubFile("param_mge.ini", t_set);
    //file.close();
    t_set->sync();
    t_set->deleteLater();

    //    show_info_mesgbox("导出参数","参数导出文件完成");
    send_cmd("CadMgr2D", "ParamMge##initMachinePara");//更新运动参数
}

void ParamMge::tranFileToArm()
{
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 0) { // 白光
        //        int nUseAxisW = try_get_ini_para("m_nUseAxisW","0").toInt();
        int nUseSingleGlobal = try_get_ini_para("m_nUseSingleGlobal", "0").toUInt();
        if (nUseSingleGlobal) {
            QString strToArm = m_strParaPath + "ysp_to_arm.ini";
            exportFile(strToArm);
            emit m_trans->update_machine_para_trans_progress(0.5);
            //发送到下位机
            send_cmd("communicate_mge", "ParamMge##tranFileToArm##" + strToArm);
        }
        else { //一键下载 参数，图层参数，视觉文件.
            //0.清空AllParam文件夹
            QString strTran = m_strParaPath + "AllParam";
            _clearDir(strTran);
            //①压缩全局参数
            QString sGlobalFile = m_strParaPath + "AllParam/ysp_to_arm.ini";
            exportFile(sGlobalFile);
            emit m_trans->update_machine_para_trans_progress(0.2);
            //②压缩图层参数
            QString stechup530 = m_strTechPath + "UP530";
            QDir dir(stechup530);
            bool isempty = dir.entryList(QDir::NoDotAndDotDot | QDir::AllDirs | QDir::Files).isEmpty();
            if (!isempty) {//防止传空文件到终端
                QString sTechFile = m_strParaPath + "AllParam/TechLibrary.tech";

                int nLen = m_strTechPath.length();
                QString strfile = m_strTechPath.mid(0, nLen - 1);
                compression_file_my(strfile, sTechFile, ".tech");
            }
            emit m_trans->update_machine_para_trans_progress(0.4);
            //③压缩视觉文件
            //原来的视觉文件拷贝
            QString strBottom = m_strVisionPath + "Tup/BottomCal.calpixel";
            QString strTop = m_strVisionPath + "Tup/TopCal.calpixel";
            QFileInfo strBmInfo(strBottom);
            QFileInfo strTopInfo(strTop);
            if (strBmInfo.exists() == false || strTopInfo.exists() == false) {
                show_warning_mesgbox(tr("视觉文件异常"), tr("点集文件缺失无法传送"));
            }
            else {
                QString strTranVision = m_strRootPath + "Vision/Tup/TranTmp";
                _clearDir(strTranVision);
                QFile::copy(strBottom, m_strVisionPath + "Tup/TranTmp/BottomCal.calpixel");
                QFile::copy(strTop, m_strVisionPath + "Tup/TranTmp/TopCal.calpixel");

                QString strTrantemp = m_strVisionPath + "Tup/TranTmp/VisionFile.dir";
                compression_file_my(strTranVision, strTrantemp, ".dir");  //源路径，目标路径，文件后缀
                QString sVisionPath = m_strParaPath + "AllParam/VisionFile.dir";

                QFile::copy(strTrantemp, sVisionPath);
            }
            emit m_trans->update_machine_para_trans_progress(0.6);
            //压缩整个文件
            QString strconfig = m_strParaPath.left(m_strParaPath.length() - 1);
            compression_file_my(strTran, strconfig, ".yszip");  //压缩到config目录下
            emit m_trans->update_machine_para_trans_progress(0.7);
            //发送到下位机
            send_cmd("ComTcpClient", "ParamMge##SendAllParamFile##" + m_strParaPath + "AllParam.yszip");
        }
    }
    else if (nMachType == 1) { //蓝光
        //把参数生效到Motion类,并通过串口发送参数文件
        send_cmd("GrblLaserMotion", "ParamMge##updataParam");
    }
    else if (nMachType == 2) { //3D打印
        //把参数生效到Motion类,并通过串口发送参数文件
        send_cmd("MarlinPrintMotion", "ParamMge##updataParam");
    }

    send_cmd("preview_cad_2d", "ParamMge##init_CadPage");
    send_cmd("CadMgr2D", "ParamMge##initMachinePara");
}

void ParamMge::getFileFromArm()
{
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 0) { // 白光
        int nUseSingleGlobal = try_get_ini_para("m_nUseSingleGlobal", "0").toUInt();
        if (nUseSingleGlobal) {
            QString strFromArm = m_strParaPath + "ysp_from_arm.ini";
            exportFile(strFromArm);
            //发送到下位机
            send_cmd("communicate_mge", "ParamMge##getFileFromArm##ysp_from_arm.ini");
            emit m_trans->update_machine_para_trans_progress(0.5);
        }
        else { //一键下载 参数，图层参数，视觉文件
            //240515 每次联机 读取视觉文件+配置参数+图层参数
            send_cmd("communicate_mge", "getAllParamFromArm");
            emit m_trans->update_machine_para_trans_progress(0.1);
        }
    }
    else if (nMachType == 1) { //蓝光
        send_cmd("GrblLaserMotion", "ParamMge##getParam");
    }
    else if (nMachType == 2) { //3D打印
        send_cmd("MarlinPrintMotion", "ParamMge##getParam");
    }
}

void ParamMge::tranRestoreSettingsToArm()
{
    //0.清空RestoreSettings文件夹
    QString strTran = m_strParaPath + "RestoreSettings";
    _clearDir(strTran);
    //①压缩全局参数
    QString sGlobalFile = strTran + "/ysp_to_arm.ini";
    exportFile(sGlobalFile);
    emit m_trans->update_machine_para_trans_progress(0.2);
    //②压缩图层参数
    QString stechup530 = m_strTechPath + "UP530";
    QDir dir(stechup530);
    bool isempty = dir.entryList(QDir::NoDotAndDotDot | QDir::AllDirs | QDir::Files).isEmpty();
    if (!isempty) {//防止传空文件到终端
        QString sTechFile = strTran + "/TechLibrary.tech";

        int nLen = m_strTechPath.length();
        QString strfile = m_strTechPath.mid(0, nLen - 1);
        compression_file_my(strfile, sTechFile, ".tech");
    }
    emit m_trans->update_machine_para_trans_progress(0.4);
    //③压缩视觉文件
    //原来的视觉文件拷贝
    QString strBottom = m_strVisionPath + "Tup/BottomCal.calpixel";
    QString strTop = m_strVisionPath + "Tup/TopCal.calpixel";
    QFileInfo strBmInfo(strBottom);
    QFileInfo strTopInfo(strTop);
    if (strBmInfo.exists() == false || strTopInfo.exists() == false) {
        show_warning_mesgbox(tr("视觉文件异常"), tr("点集文件缺失无法传送"));
    }
    else {
        QString strTranVision = m_strRootPath + "Vision/Tup/TranTmp";
        _clearDir(strTranVision);
        QFile::copy(strBottom, m_strVisionPath + "Tup/TranTmp/BottomCal.calpixel");
        QFile::copy(strTop, m_strVisionPath + "Tup/TranTmp/TopCal.calpixel");

        QString strTrantemp = m_strVisionPath + "Tup/TranTmp/VisionFile.dir";
        compression_file_my(strTranVision, strTrantemp, ".dir");  //源路径，目标路径，文件后缀
        QString sVisionPath = strTran + "/VisionFile.dir";

        QFile::copy(strTrantemp, sVisionPath);
    }
    emit m_trans->update_machine_para_trans_progress(0.6);
    //压缩整个文件
    QString strconfig = m_strParaPath.left(m_strParaPath.length() - 1);
    compression_file_my(strTran, strconfig, ".yszip");  //源路径，目标路径，文件后缀
    emit m_trans->update_machine_para_trans_progress(0.7);
    //发送到下位机
    send_cmd("ComTcpClient", "ParamMge##SendRestoreSettingsFile##" + m_strParaPath + "RestoreSettings.yszip");
}

/** 导入工艺包
 * @brief ParamMge::importTechFile
 * @param strPath
 */
void ParamMge::importTechFile(QString strPath)
{
    QString para_dir = try_get_ini_para("tech_para_dir", "").toString();

    QString filepath;
    if (strPath == "") {
        filepath = QFileDialog::getOpenFileName(nullptr, "导入参数", para_dir, tr("TECH Files (*.tech )"));
        set_ini_para("tech_para_dir", filepath);
    }
    else {
        filepath = strPath;
    }

    if (filepath == "") {
        return;
    }

    send_cmd("communicate_mge", "ParamMge##importTechFile##" + filepath);
}

/** 导出工艺包
 * @brief ParamMge::exportTechFile
 * @param strPath
 */
void ParamMge::exportTechFile(QString strPath)
{
    QString filename;
    if (strPath == "") {
        filename = QFileDialog::getSaveFileName(nullptr, "另存参数文件", "./default.tech", tr("TECH file(*.tech)"));
    }
    else {
        filename = strPath;
    }
    if (filename == "") {
        return;
    }
    send_cmd("communicate_mge", "ParamMge##exportTechFile##" + filename);
}

/** 从上位机传到下位机
 * @brief ParamMge::tranTechFileToArm
 */
void ParamMge::tranTechFileToArm()
{
    send_cmd("communicate_mge", "ParamMge##tranTechFileToArm");
}

/** 从下位机读取工艺包
 * @brief ParamMge::getTechFileFromArm
 */
void ParamMge::getTechFileFromArm()
{
    send_cmd("communicate_mge", "ParamMge##getTechFileFromArm");
}

void ParamMge::importLockFile(QString strPath)
{
    QString para_dir = try_get_ini_para("para_dir", "").toString();

    QString filepath;
    if (strPath == "") {
        filepath = QFileDialog::getOpenFileName(nullptr, "导入参数", para_dir, tr("YSP Files (*.ysp )"));
        set_ini_para("para_dir", filepath);
    }
    else {
        filepath = strPath;
    }

    if (filepath == "") {
        return;
    }
    // 加载ini配置文件
    QSettings* t_set = new QSettings(filepath, QSettings::IniFormat);
    t_set->setIniCodec(QTextCodec::codecForName("UTF-8"));

    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 3) {  //点胶
        int nCardType = try_get_ini_para("m_nGlueCardType", "0").toInt();
        if (nCardType == 0) {//固高卡
            importSubFile_para("GtsGlueMotion.ini", t_set);
        }
    }

    t_set->sync();
    t_set->deleteLater();

    emit m_trans->qml_fresh_parameter();
    //    show_info_mesgbox("导入参数","参数从文件导入完成");
}

void ParamMge::exportLockFile(QString strPath)
{
    QString filename;
    if (strPath == "") {
        filename = QFileDialog::getSaveFileName(nullptr, "另存参数文件", "./default.ysp", tr("YSP file(*.ysp)"));
    }
    else {
        filename = strPath;
    }
    if (filename == "") {
        return;
    }
    // 确保文件存在，如果不存在则创建
    QFile file(filename);
    if (!file.exists()) {
        file.open(QIODevice::WriteOnly);//若文件存在会清空其内容
        file.close();
    }
    // 加载ini配置文件
    QSettings* t_set = new QSettings(filename, QSettings::IniFormat);
    t_set->setIniCodec(QTextCodec::codecForName("UTF-8"));

    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 3) {  //点胶
        int nCardType = try_get_ini_para("m_nGlueCardType", "0").toInt();
        if (nCardType == 0) {//固高卡
            exportSubFile("GtsGlueMotion.ini", t_set);
        }
    }

    t_set->sync();
    t_set->deleteLater();

    //    show_info_mesgbox("导出参数","参数导出文件完成");
}

QVariantList ParamMge::get_curTextureValue() {
    //获取到当前工艺包名称
    QVariantList resList;
    //使用当前工艺包名称，查看目录下材质类型
    QString strPath = m_strTechPath + "UP530/";

    resList = get_all_dirs(strPath);

    return resList;
}

QVariant ParamMge::get_curTextureIndex() {
    //获取到当前工艺包名称

    QVariant res;
    return res;
}
