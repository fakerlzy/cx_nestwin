#include "MaxLaserCam.h"
#include "enhanced_logging.h"
#include <QTextCodec>
#include <QStorageInfo>
#include <QStandardPaths>

#include "process_cad_2d.h"
#include "file_mge_cad_2d.h"
#include <DataAlgorithm/curveOptimization.h>
#include <../../../Cad2D/CPP/ReadFile/readfile.h>

MaxLaserCam::MaxLaserCam(QString name)
    : BaseModule(name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    vlog("参数管理MaxLaserCam注册完成");
    m_trans = QmlSignal::get_instance();
    if (!m_trans) {
        LOG_ERROR("Failed to get QmlSignal instance");
    }
    
    m_strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
    m_fileDialog = new FileDialog(nullptr, tr("保存文件"), m_strProjectPath, tr("DXF file(*.dxf);;NC file(*.nc);;YZT file(*.yzt)"));
    m_fileDialog->setLabelText(QFileDialog::Accept, "保存");

    // 修改 "取消" 按钮的文本
    m_fileDialog->setLabelText(QFileDialog::Reject, "取消");
    connect(m_fileDialog, &FileDialog::saveBtnClicked, this, &MaxLaserCam::getSavedFilePath);

    m_fileDialog1 = new FileDialog(nullptr, tr("选择文件夹"));
    m_fileDialog1->setFileMode(QFileDialog::Directory);
    m_fileDialog1->setOption(QFileDialog::ShowDirsOnly, true);
    m_fileDialog1->setLabelText(QFileDialog::Reject, "取消");
    connect(m_fileDialog1, &FileDialog::saveBtnClicked, this, &MaxLaserCam::getSavedPath);
}

MaxLaserCam::~MaxLaserCam()
{
    LOG_INFO("");
}

void MaxLaserCam::init()
{
    LOG_INFO("");
    
    QString pathProject = qApp->applicationDirPath() + "/Project";
    QFileInfo infoProject(pathProject);
    if (infoProject.exists()) {
        m_strYstPath = pathProject + "/";
    }

    // 获取视觉的根目录 （先尝试程序运行根目录，再尝试工程目录）
    QString pathTech = qApp->applicationDirPath() + "/Config/TechLibrary";
    QFileInfo infoTech(pathTech);
    if (infoTech.exists()) {
        m_strTechPath = pathTech + "/";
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
        show_info_mesgbox("参数模块异常", "工艺库缺失");
    }
}

void MaxLaserCam::handle_cmd(QString cmd)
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
    else if (list.at(0) == "ProcessCad2D") {
        ProcessCad2D_cmd(cmd.mid(14));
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
void MaxLaserCam::TcpFileTransfer_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
    QStringList list = cmd.split("##");
    if (list.at(0) == "importFile") {
        importFile(list.at(1));
    }
}

void MaxLaserCam::ComTcpClient_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
    QStringList list = cmd.split("##");
    if (list.at(0) == "importFile") {
        importFile(list.at(1));
    }
}
void MaxLaserCam::HalconDKJ_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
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

void MaxLaserCam::Qml_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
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
            send_cmd("VisionFunc", "MaxLaserCam#CreateAdaptiveMap#" + QString("%1").arg(m_dLastMaterialThick + m_dLastThcikOffset));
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
        send_cmd("VisionFunc", "MaxLaserCam#CreateAdaptiveMap#" + QString("%1").arg(m_dLastMaterialThick + m_dLastThcikOffset));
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
    else if (list.at(0) == "export_file") {
        if(list.count()>1){
            export_file(list.at(1).toInt());
        }else{
            export_file();
        }
    }
    else if (list.at(0) == "set_project_path") {//设置yzt默认保存路径
        m_optionType = 1;
        m_fileDialog1->show();
        //        QString import_dir = try_get_ini_para("m_strProjectPath", "D:\\").toString();
        //        if (import_dir == "0") {
        //            import_dir = "D:\\";
        //        }
        //        QString filepath = FileDialog::getExistingDirectory(nullptr, "文件路径", import_dir, QFileDialog::ShowDirsOnly);
        //        int nErr = filepath.indexOf("C:");
        //        if (nErr != -1) {
        //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
        //            return;
        //        }
        //        if(filepath!=""){
        //            set_ini_para("m_strProjectPath", filepath + "/");
        //            emit m_trans->qml_fresh_parameter();
        //        }
    }
    else if (list.at(0) == "set_project_path_auto") {//设置yzt默认保存路径
        m_optionType = 2;
        m_fileDialog1->show();
        //        QString import_dir = try_get_ini_para("m_strProjectAutoPath", "D:\\").toString();
        //        if (import_dir == "0") {
        //            import_dir = "D:\\";
        //        }
        //        QString filepath = FileDialog::getExistingDirectory(nullptr, "文件路径", import_dir, QFileDialog::ShowDirsOnly);
        ////        int nErr = filepath.indexOf("C:");
        ////        if (nErr != -1) {
        ////            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
        ////            return;
        ////        }
        //        if(filepath!=""){
        //            set_ini_para("m_strProjectAutoPath", filepath + "/");
        //            emit m_trans->qml_fresh_parameter();
        //        }
    }
    else if (list.at(0) == "set_file_export_path") {
        m_optionType = 3;
        m_fileDialog1->show();
        //        QString import_dir = try_get_ini_para("m_strFileExportPath", "D:\\").toString();
        //        if (import_dir == "0") {
        //            import_dir = "D:\\";
        //        }
        //        QString filepath = FileDialog::getExistingDirectory(nullptr, "文件路径", import_dir, QFileDialog::ShowDirsOnly);
        //        int nErr = filepath.indexOf("C:");
        //        if (nErr != -1) {
        //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
        //            return;
        //        }
        //        if(filepath!=""){
        //            set_ini_para("m_strFileExportPath", filepath + "/");
        //            emit m_trans->qml_fresh_parameter();
        //        }
    }
    else if (list.at(0) == "set_log_path") {//设置yzt默认保存路径
        m_optionType = 4;
        m_fileDialog1->show();
        //        QString import_dir = try_get_ini_para("m_strLogFilePath", "D:\\").toString();
        //        if (import_dir == "0") {
        //            import_dir = "D:\\";
        //        }
        //        QString filepath = FileDialog::getExistingDirectory(nullptr, "文件路径", import_dir, QFileDialog::ShowDirsOnly);
        //        int nErr = filepath.indexOf("C:");
        //        if (nErr != -1) {
        //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
        //            return;
        //        }
        //        if(filepath!=""){
        //            set_ini_para("m_strLogFilePath", filepath + "/");
        //            set_log_path(filepath);
        //            emit m_trans->qml_fresh_parameter();
        //        }
    }
    else if (list.at(0) == "save_file") {//弹保存框
        m_mbxType = 0;
        save_file();
    }
    else if (list.at(0) == "save_file_and_creat") {
        m_mbxType = 1;
        vlog(tr("新建"));
        /*QString filepath = */save_file();
        //        if (filepath != "") {//只有点保存按钮才能创建新文件
        //            send_cmd("ProcessCad2D", "Qml##creat_new_page##cancle##default");
        //        }
        //        else {
        //            //show_info_mesgbox(tr("文件操作"),tr("文件未保存，取消创建操作"));
        //            QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
        //            vlog(strCurFileName + ".yzt" + tr("文件未保存，已取消创建操作"));
        //        }
    }
    else if (list.at(0) == "autoSaveDxfFile") {
        autoSaveDxfFile();
    }
}
void MaxLaserCam::ProcessCad2D_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
    QStringList list = cmd.split("##");
    if (list.at(0) == "save_file") {//弹保存框
        m_mbxType = 0;
        save_file(1);
    }
    else if (list.at(0) == "save_file_and_open_yzt") {
        m_mbxType = 0;
        save_file(1);
        emit m_trans->open_import_manage_yzt();
    }
}


/** 获取激光加工工艺
 * @brief MaxLaserCam::get_laser_tech
 * @return
 */
QVariantList MaxLaserCam::get_laser_tech()
{
    LOG_INFO("");
    
    QVariantList tlist;
    tlist.append("LaserCut");
    tlist.append("Engraving");
    return tlist;
}

QStringList MaxLaserCam::get_single_line_fonts()
{
    LOG_INFO("");
    
    QStringList tlist;
    tlist.append(tr("伪单线"));
    return tlist;
}


void MaxLaserCam::autoSaveDxfFile()
{
    ProcessCad2D* m_pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    QString import_dir = try_get_ini_para("m_strAutoSaveDxf", "D:\\").toString();
    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    QString strfile = import_dir+strCurFileName+".dxf";
    QList<CDraw*> tSelList;
    foreach(auto pDraw, m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->m_DrawList) {
        if (pDraw->isSelected() && pDraw->getLayer()!=0) {
            tSelList.append(pDraw);
        }
    }


    if (tSelList.empty())
    {
        tSelList = m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->m_DrawList;
    }

    QList<CDraw*> tDrawList;
    foreach(auto pDraw, tSelList) {
        if (pDraw->getLayer()!=0) {
            if(pDraw->getDrawType()==DRAWTYPE_CURVE){//只保存单独曲线，群组不支持
                Curve* pCurve = (Curve*)pDraw;
                //两个值都是-1表示单独图形，没有包含关系。  iParentLevel值不等于-1表示被包含  iChildLevel值不等于-1表示包含的图形数量
                if((pCurve->iParentLevel==-1 && pCurve->iChildLevel==-1) || (pCurve->iParentLevel!=-1)){//表示图形没被包含，保存图形本色
                    Curve * pNewCurve = new Curve();//新建的图形用于保存内缩后的曲线
                    pNewCurve->SetDrawPen(pCurve->getColor().name(),pCurve->getLayer());

                    auto compEles = pCurve->getCompensateList();
                    int nComp = compEles.size();

                    if (nComp != 0) {
                        for (auto tElement : compEles)
                        {
                            pNewCurve->append(tElement->Clone());
                        }
                        tDrawList.append(pNewCurve);
                    }
                    else{
                        for(auto tElement:pCurve->GetEleList()){
                            pNewCurve->append(tElement->Clone());
                        }
                        tDrawList.append(pNewCurve);
                    }
                }
            }
        }
    }
    tSelList = tDrawList;
    class ReadFile rdf;
    CurveOptm cvoptm;
    rdf.saveFile(strfile.toStdWString().c_str(), cvoptm.convertData(tSelList));

    for(auto pDraw:tDrawList){
        delete pDraw;
    }
    tDrawList.clear();

}

/** 设置当前接收参数的moduleID
 * @brief MaxLaserCam::set_cur_module
 * @param strModuleID
 */
void MaxLaserCam::set_cur_module(QString strModuleID)
{
    LOG_INFO(QString("strModuleID = %1").arg(strModuleID).toStdString());
    
    m_strCurModuleID = strModuleID;
}

/** 通过写对应module的ini文件实现参数传递
 * @brief MaxLaserCam::send_para
 * @param strParaName 参数名
 * @param varValue 参数值
 */
void MaxLaserCam::send_para(QString strParaName, QVariant varValue)
{
    LOG_INFO(QString("strParaName = %1, varValue = %2").arg(strParaName).arg(varValue.toString()).toStdString());
    
    BaseModule* pBase = get_module_base(m_strCurModuleID);
    pBase->set_ini_para(strParaName, varValue.toString());
}

/** 读取Config目录下的ini文件
 * @brief MaxLaserCam::exportSubFile
 * @param ini_file
 * @param pSet
 */
void MaxLaserCam::exportSubFile(QString ini_file, QSettings* pSet)
{
    LOG_INFO(QString("ini_file = %1").arg(ini_file).toStdString());
    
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

void MaxLaserCam::importSubFile(QString ini_file, QSettings* pSet)
{
    LOG_INFO(QString("ini_file = %1").arg(ini_file).toStdString());
    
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
void MaxLaserCam::importSubFile_para(QString ini_file, QSettings* pSet)
{
    LOG_INFO(QString("ini_file = %1").arg(ini_file).toStdString());
    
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

void MaxLaserCam::deleteMaterial(QString strPack, QString strMaterial)
{
    LOG_INFO(QString("strPack = %1, strMaterial = %2").arg(strPack).arg(strMaterial).toStdString());
    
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
 * @brief MaxLaserCam::modifyMaterial
 * @param strPath
 * @param strTextureName
 */
void MaxLaserCam::AddNewMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    LOG_INFO(QString("strMaterialPath = %1, strMaterialName = %2, nUseLayerSelfParam = %3").arg(strMaterialPath).arg(strMaterialName).arg(nUseLayerSelfParam).toStdString());
    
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
 * @brief MaxLaserCam::modifyMaterial
 * @param strPath
 * @param strTextureName
 */
void MaxLaserCam::modifyMaterial(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    LOG_INFO(QString("strMaterialPath = %1, strMaterialName = %2, nUseLayerSelfParam = %3").arg(strMaterialPath).arg(strMaterialName).arg(nUseLayerSelfParam).toStdString());
    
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

void MaxLaserCam::deleteMaterial_Glue(QString strPack, QString strMaterial)
{
    LOG_INFO(QString("strPack = %1, strMaterial = %2").arg(strPack).arg(strMaterial).toStdString());
    
    QString strPath = m_strTechPath + strPack + "/" + strMaterial;
    delete_file(strPath);
    emit update_paralist();//更新材质列表
}

void MaxLaserCam::AddNewMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    LOG_INFO(QString("strMaterialPath = %1, strMaterialName = %2, nUseLayerSelfParam = %3").arg(strMaterialPath).arg(strMaterialName).arg(nUseLayerSelfParam).toStdString());
    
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

void MaxLaserCam::modifyMaterial_Glue(QString strMaterialPath, QString strMaterialName, int nUseLayerSelfParam)
{
    LOG_INFO(QString("strMaterialPath = %1, strMaterialName = %2, nUseLayerSelfParam = %3").arg(strMaterialPath).arg(strMaterialName).arg(nUseLayerSelfParam).toStdString());
    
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
bool MaxLaserCam::delete_file(QString strPath) {
    LOG_INFO(QString("strPath = %1").arg(strPath).toStdString());
    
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

bool MaxLaserCam::_clearDir(QString path)
{
    LOG_INFO(QString("path = %1").arg(path).toStdString());
    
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

QFileInfoList MaxLaserCam::ergodic_compression_my(QDataStream& t_stream, QString rootPath, QString filePath)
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

void MaxLaserCam::compression_file_my(QString srcPath, QString destPath, QString strSuffix)
{
    LOG_INFO(QString("srcPath = %1, destPath = %2, strSuffix = %3").arg(srcPath).arg(destPath).arg(strSuffix).toStdString());
    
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

void MaxLaserCam::decompression_file_my(QString srcPathAndName, QString destPath)
{
    LOG_INFO(QString("srcPathAndName = %1, destPath = %2").arg(srcPathAndName).arg(destPath).toStdString());
    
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

void MaxLaserCam::ergodic_decompression_my(QDataStream& t_stream, QString rootPath, QString filePath)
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



/** 关联CAM主界面导出按钮，把cad主页面的数据导出成文件
 * @brief MaxLaserCam::export_file
 * @param nType 0.ProcessCad2D  1.FileMgeCad2D
 * @return 0.函数执行正确
 */
int MaxLaserCam::export_file(int nType)
{
    LOG_INFO(QString("nType = %1").arg(nType).toStdString());
    ProcessCad2D* m_pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    FileMgeCad2D* m_pFileMgeCad2D = (FileMgeCad2D*)BaseModule::get_module("FileMgeCad2D");
    if (m_pProcessCad2D == nullptr || m_pFileMgeCad2D == nullptr) {
        return 1;
    }

    if (m_pProcessCad2D->m_strCurSelCadId == "") {
        return 2;
    }
    DataSource* pSource = m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId);
    if (pSource == nullptr && nType==0) {
        return 3;
    }
    else if(pSource!=nullptr && nType==0){
        if (pSource->m_DrawList.isEmpty() && nType==0) {
            //show_warning_mesgbox(tr("Save File"),tr("Error: Empty file."));
            return 4;
        }
    }
    DataSource* pSource_file = m_pFileMgeCad2D->_sources.value(m_pFileMgeCad2D->m_strCurSelCadId);
    if (pSource_file == nullptr && nType==1) {
        return 5;
    }
    else if(pSource_file!=nullptr && nType ==1){
        if (pSource->m_DrawList.isEmpty() && nType==1) {
            //show_warning_mesgbox(tr("Save File"),tr("Error: Empty file."));
            return 6;
        }
    }


    QString filepath;
    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();

    m_openType = 0;
    m_strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
    //    m_fileDialog->setNameFilter("YZT file(*.yzt)");
    m_fileDialog->setNameFilter("DXF file(*.dxf);;NC file(*.nc);;YZT file(*.yzt)");
    m_fileDialog->m_currentSuffix = ".dxf";//弹框之前必须设置默认文件类型
    m_fileDialog->setDirectory(m_strProjectPath);
    //设置默认选中文件
    m_fileDialog->m_nType = nType;
    m_fileDialog->selectFile(m_strProjectPath+strCurFileName+m_fileDialog->m_currentSuffix);
    m_fileDialog->show();
    //    filepath = QFileDialog::getSaveFileName(m_fileDialog, tr("1111111"), "", tr("DXF file(*.dxf);;NC file(*.nc);;YZT file(*.yzt)"));

    return 0;
}
/**
 * @brief MaxLaserCam::save_file
 * @return
 */
/** 操作Messbox必须在主线程，所以弹框保存文件函数适合放在此模块，而不是放在ProcessCad2D
  * @brief MaxLaserCam::save_file
  * @param nType 0.新建文件弹询问框  1.手动保存文件命名冲突弹询问框
  * @return
  */
QString MaxLaserCam::save_file(int nType)
{
    LOG_INFO(QString("nType = %1").arg(nType).toStdString());
    //m_strCurFileName.clear();
    m_strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
    QString strDest = m_strProjectPath + m_strCurFileName;
    m_strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();

    QString strInfo;
    ProcessCad2D* m_pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->m_DrawList.count() == 0) {
        if (m_mbxType == 1)
        {
            send_cmd("ProcessCad2D", "Qml##creat_new_page##cancle##default");
        }
        return "";
    }

    // 使用 QML 消息框，避免与 QML 抢焦点
    static bool bConnected = false;
    if (!bConnected) {
        connect(GlobalPara::get_instance(), &GlobalPara::qmlMsgBoxBtnClicked, this, &MaxLaserCam::newDrawBtnClicked);
        bConnected = true;
    }

    QString strTitle;
    if (nType == 0) {
        strInfo = tr("是否保存对“") + m_strCurFileName + tr("”的修改");
        strTitle = tr("新建文件");
    }
    else if (nType == 1) {
        strInfo = tr("文件名冲突，是否保存对“") + m_strCurFileName + tr("”的修改");
        strTitle = tr("手动保存");
    }

    GlobalPara::get_instance()->show_question_mesgbox(strTitle, strInfo);
    //        m_openType = 1;
    //        m_fileDialog->show();
    //        filepath = QFileDialog::getSaveFileName(nullptr, tr("Save File"), strDest, tr("YZT file(*.yzt)"));
    //        if (filepath != "") {
    //            ProcessCad2D* m_pProcessCad2D = BaseModule::get_module<ProcessCad2D>(MODULE_PROCESS_CAD2D);

    //            int nPos = filepath.lastIndexOf("/");
    //            QString strNewFileName = filepath.right(filepath.length() - nPos - 1);
    //            if (strNewFileName.right(4) == ".yzt") {
    //                strNewFileName = strNewFileName.replace(".yzt", "");
    //            }
    //            m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->WriteDataFile(strProjectPath + strNewFileName + ".yzt");
    //            //            show_info_mesgbox(tr("保存文件")+strNewFileName+".yzt", tr("文件保存完成，再次打开程序时会自动加载"));
    //            vlog(tr("保存文件") + strNewFileName + ".yzt");
    //            vlog(tr("文件保存完成，再次打开程序时会自动加载"));

    //            set_ini_para("m_strCurFileName", strNewFileName);
    //            set_ini_para("m_nFinishSaveFile", "1");//设置保存状态
    //            emit m_trans->qml_fresh_parameter();
    //        }
    //        return "filepath";
    //    }
    //    else if (MBox.clickedButton() == (QAbstractButton*)rejectBut) {
    //        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    //        vlog(strCurFileName + ".yzt" + tr("文件未保存"));
    //        return "123";
    //    }
    //    else if (MBox.clickedButton() == (QAbstractButton*)calBut) {
    //        return "";
    //    }

    return "";
}

void MaxLaserCam::getSavedFilePath(const QString& filepath, const QString &currentSuffix, const int &nType)
{
    LOG_INFO(QString("filepath = %1, currentSuffix = %2, nType = %3").arg(filepath, currentSuffix).arg(nType).toStdString());
    if(nType==0){
        ProcessCad2D* m_pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        int nPos = filepath.lastIndexOf("/");
        QString strNewFileName = filepath.right(filepath.length() - nPos - 1);//获取到文件名
        QString strNewPath = filepath.left(nPos+1);//获取路径
        //如果保存的文件名称已经附带了文件后缀，需要检查并且去掉重复
        strNewFileName = strNewFileName.replace(currentSuffix, "");//实现文件名出现多个.yzt都一次性消除掉

        set_ini_para("m_strProjectPath",strNewPath);
        m_strProjectPath = strNewPath;
        if (m_openType == 0)//导出文件，不修改当前文件名
        {
            DataSource* pSource = m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId);
            QString strfile = strNewPath+strNewFileName+currentSuffix;
            if (!filepath.isEmpty()) {
                //            int nPos = filepath.size() - (filepath.lastIndexOf(".") + 1);
                //            QString strKind = filepath.right(nPos);

                if (currentSuffix == ".yzt") {
                    pSource->WriteDataFile(strfile);
                }
                else {
                    QList<CDraw*> tSelList;
                    foreach(auto pDraw, m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->m_DrawList) {
                        //if (pDraw->isSelected()) {
                        tSelList.append(pDraw);
                        //}
                    }

                    if (tSelList.empty())
                    {
                        tSelList = m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->m_DrawList;
                    }

                    ReadFile rdf;
                    CurveOptm cvoptm;
                    rdf.saveFile(strfile.toStdWString().c_str(), cvoptm.convertData(tSelList));
                }

                show_info_mesgbox(tr("另存文件"), tr("文件保存成功。"));
            }
            else {
                show_info_mesgbox(tr("路径为空"), tr("文件保存失败。"));
            }
        }
        else
        {//保存文件需要修改当前文件名
            QString strfile = m_strProjectPath + strNewFileName + ".yzt";

            m_pProcessCad2D->_sources.value(m_pProcessCad2D->m_strCurSelCadId)->WriteDataFile(strfile);
            vlog(tr("保存文件") + strNewFileName + ".yzt");
            vlog(tr("文件路径：")+strfile);
            vlog(tr("文件保存完成，再次打开程序时会自动加载"));

            set_ini_para("m_strCurFileName", strNewFileName);
            m_strCurFileName = strNewFileName;
            set_ini_para("m_nFinishSaveFile", "1");//设置保存状态
            emit m_trans->qml_fresh_parameter();

            if (m_mbxType == 1)
            {
                send_cmd("ProcessCad2D", "Qml##creat_new_page##cancle##default");
            }
        }
    }
    else if(nType == 1){
        FileMgeCad2D* m_pFileMgeCad2D = (FileMgeCad2D*)BaseModule::get_module("FileMgeCad2D");
        int nPos = filepath.lastIndexOf("/");
        QString strNewFileName = filepath.right(filepath.length() - nPos - 1);//获取到文件名
        QString strNewPath = filepath.left(nPos+1);//获取路径
        //如果保存的文件名称已经附带了文件后缀，需要检查并且去掉重复
        strNewFileName = strNewFileName.replace(currentSuffix, "");//实现文件名出现多个.yzt都一次性消除掉

        set_ini_para("m_strProjectPath",strNewPath);
        m_strProjectPath = strNewPath;
        if (m_openType == 0)//导出文件，不修改当前文件名
        {
            DataSource* pSource = m_pFileMgeCad2D->_sources.value(m_pFileMgeCad2D->m_strCurSelCadId);
            QString strfile = strNewPath+strNewFileName+currentSuffix;
            if (!filepath.isEmpty()) {
                //            int nPos = filepath.size() - (filepath.lastIndexOf(".") + 1);
                //            QString strKind = filepath.right(nPos);

                if (currentSuffix == ".yzt") {
                    pSource->WriteDataFile(strfile);
                }
                else {
                    QList<CDraw*> tSelList;
                    foreach(auto pDraw, m_pFileMgeCad2D->_sources.value(m_pFileMgeCad2D->m_strCurSelCadId)->m_DrawList) {
                        if (pDraw->isSelected()) {
                            tSelList.append(pDraw);
                        }
                    }

                    if (tSelList.empty())
                    {
                        tSelList = m_pFileMgeCad2D->_sources.value(m_pFileMgeCad2D->m_strCurSelCadId)->m_DrawList;
                    }

                    ReadFile rdf;
                    CurveOptm cvoptm;
                    rdf.saveFile(strfile.toStdWString().c_str(), cvoptm.convertData(tSelList));
                }

                show_info_mesgbox(tr("另存文件"), tr("文件保存成功。"));
            }
            else {
                show_info_mesgbox(tr("路径为空"), tr("文件保存失败。"));
            }
        }
    }
}

void MaxLaserCam::getSavedPath(const QString &filepath, const QString &currentSuffix, const int &nType)
{
    if (m_optionType == 1)
    {
        QString import_dir = try_get_ini_para("m_strProjectPath", "D:\\").toString();
        if (import_dir == "0") {
            import_dir = "D:\\";
        }
        int nErr = filepath.indexOf("C:");
        if (nErr != -1) {
            //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
            //            return;
        }
        if(filepath!=""){
            set_ini_para("m_strProjectPath", filepath + "/");
            emit m_trans->qml_fresh_parameter();
        }
    }
    else if (m_optionType == 2)
    {
        QString import_dir = try_get_ini_para("m_strProjectAutoPath", "D:\\").toString();
        if (import_dir == "0") {
            import_dir = "D:\\";
        }
        //        int nErr = filepath.indexOf("C:");
        //        if (nErr != -1) {
        //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
        //            return;
        //        }
        if(filepath!=""){
            set_ini_para("m_strProjectAutoPath", filepath + "/");
            emit m_trans->qml_fresh_parameter();
        }
    }
    else if (m_optionType == 3)
    {
        QString import_dir = try_get_ini_para("m_strFileExportPath", "D:\\").toString();
        if (import_dir == "0") {
            import_dir = "D:\\";
        }
        int nErr = filepath.indexOf("C:");
        if (nErr != -1) {
            //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
            //            return;
        }
        if(filepath!=""){
            set_ini_para("m_strFileExportPath", filepath + "/");
            emit m_trans->qml_fresh_parameter();
        }

    }
    else if (m_optionType == 4)
    {
        QString import_dir = try_get_ini_para("m_strLogFilePath", "D:\\").toString();
        if (import_dir == "0") {
            import_dir = "D:\\";
        }
        int nErr = filepath.indexOf("C:");
        if (nErr != -1) {
            //            show_info_mesgbox(tr("误操作提醒"), tr("禁止保存yzt文件到C盘"));
            //            return;
        }
        if(filepath!=""){
            set_ini_para("m_strLogFilePath", filepath + "/");
            set_log_path(filepath);
            emit m_trans->qml_fresh_parameter();
        }
    }
}

void MaxLaserCam::newDrawBtnClicked(int btnIdx)
{
    LOG_INFO(QString("btnIdx = %1").arg(btnIdx).toStdString());
    if (btnIdx == 0)
    {
        m_openType = 1;
        m_strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();

        m_fileDialog->m_currentSuffix = ".yzt";//弹框之前必须设置默认文件类型
        m_fileDialog->setNameFilter("YZT file(*.yzt)");
        m_fileDialog->setDirectory(m_strProjectPath);
        m_fileDialog->selectFile(m_strProjectPath+strCurFileName+m_fileDialog->m_currentSuffix);
        //            strDest.append(".yzt");
        m_fileDialog->show();
    }
    else if (btnIdx == 1)
    {
        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
        vlog(strCurFileName + ".yzt" + tr("文件未保存"));

        if (m_mbxType == 1)
        {
            send_cmd("ProcessCad2D", "Qml##creat_new_page##cancle##default");
        }
    }
    else
    {
        if (m_mbxType == 1)
        {
            //show_info_mesgbox(tr("文件操作"),tr("文件未保存，取消创建操作"));
            QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
            vlog(strCurFileName + ".yzt" + tr("文件未保存，已取消创建操作"));
        }
    }
}

QStringList MaxLaserCam::get_all_file(QString path, QString filter)
{
    LOG_INFO(QString("path = %1, filter = %2").arg(path, filter).toStdString());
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
QStringList MaxLaserCam::get_all_files(QString path, QString filter, int nAndDir)
{
    LOG_INFO(QString("path = %1, filter = %2, nAndDir = %3").arg(path, filter).arg(nAndDir).toStdString());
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

QVariantList MaxLaserCam::get_all_dirs(QString path)
{
    LOG_INFO(QString("path = %1").arg(path).toStdString());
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

QVariantList MaxLaserCam::get_dest_dirs(QString para_name)
{
    LOG_INFO(QString("para_name = %1").arg(para_name).toStdString());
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

QVariantList MaxLaserCam::get_all_pack_dirs()
{
    LOG_INFO("");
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

QVariantList MaxLaserCam::get_all_material_dirs()
{
    LOG_INFO("");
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

QVariantList MaxLaserCam::get_all_tech_dirs()
{
    LOG_INFO("");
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

QVariantList MaxLaserCam::get_para_selector(QString paratile)
{
    LOG_INFO(QString("paratile = %1").arg(paratile).toStdString());
    QVariantList tlist;
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    paratile = paratile.mid(0, 1);
    if (paratile == tr("0.软件参数") || paratile == "0") {
        tlist.append(tr("0.机器配置"));
        tlist.append(tr("1.界面参数"));
        tlist.append(tr("2.导入图设置"));
        tlist.append(tr("3.系统信息"));
    }
    else if (paratile == tr("1.用户参数") || paratile == "1") {
        tlist.append(tr("0.运动参数"));
        tlist.append(tr("1.雕刻参数"));
        tlist.append(tr("2.加工参数"));
        //        tlist.append(tr("3.送料参数"));
    }
    else if (paratile == tr("2.厂家参数") || paratile == "2") {
        //        tlist.append(tr("0.IO控制参数"));
        tlist.append(tr("0.激光参数"));
        tlist.append(tr("1.电机参数"));
        tlist.append(tr("2.相机参数"));
        if (nMachType == 2) {
            tlist.append(tr("3.通信参数"));
        }
    }
    else if (paratile == tr("3.调机测试") || paratile == "3") {
        tlist.append(tr("0.测试"));
    }
    return tlist;
}

QVariant MaxLaserCam::get_foldernum(QString title)
{
    LOG_INFO(QString("title = %1").arg(title).toStdString());
    QVariant tvar;
    QStringList tlist = title.split(".");
    tvar = tlist.at(0);
    return tvar;
}

/**
 * @brief MaxLaserCam::refresh_para
 */
void MaxLaserCam::refresh_para()
{
    LOG_INFO("");
    emit m_trans->qml_fresh_parameter();
}

/** 根据不同机型重新加载参数库
 * @brief MaxLaserCam::reload_para_pack
 */
void MaxLaserCam::reload_para_pack()
{
    LOG_INFO("");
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

void MaxLaserCam::updateCameraVisible(bool bStd)
{
    LOG_INFO(QString("bStd = %1").arg(bStd).toStdString());
    emit m_trans->updata_camera_visible(bStd);
}

QVariant MaxLaserCam::get_config_path()
{
    LOG_INFO("");
    return m_strParaPath;
}

void MaxLaserCam::importFile(QString strPath)
{
    LOG_INFO(QString("strPath = %1").arg(strPath).toStdString());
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
    send_cmd("CadMgr2D", "MaxLaserCam##initMachinePara");//更新运动参数
    emit m_trans->update_machine_para_trans_progress(1.0);
}

void MaxLaserCam::exportFile(QString strPath)
{
    LOG_INFO(QString("strPath = %1").arg(strPath).toStdString());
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
    send_cmd("CadMgr2D", "MaxLaserCam##initMachinePara");//更新运动参数
}

void MaxLaserCam::tranFileToArm()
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
            send_cmd("communicate_mge", "MaxLaserCam##tranFileToArm##" + strToArm);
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
            send_cmd("ComTcpClient", "MaxLaserCam##SendAllParamFile##" + m_strParaPath + "AllParam.yszip");
        }
    }
    else if (nMachType == 1) { //蓝光
        //把参数生效到Motion类,并通过串口发送参数文件
        send_cmd("GrblLaserMotion", "MaxLaserCam##updataParam");
    }
    else if (nMachType == 2) { //3D打印
        //把参数生效到Motion类,并通过串口发送参数文件
        send_cmd("MarlinPrintMotion", "MaxLaserCam##updataParam");
    }

    send_cmd("preview_cad_2d", "MaxLaserCam##init_CadPage");
    send_cmd("CadMgr2D", "MaxLaserCam##initMachinePara");
}

void MaxLaserCam::getFileFromArm()
{
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 0) { // 白光
        int nUseSingleGlobal = try_get_ini_para("m_nUseSingleGlobal", "0").toUInt();
        if (nUseSingleGlobal) {
            QString strFromArm = m_strParaPath + "ysp_from_arm.ini";
            exportFile(strFromArm);
            //发送到下位机
            send_cmd("communicate_mge", "MaxLaserCam##getFileFromArm##ysp_from_arm.ini");
            emit m_trans->update_machine_para_trans_progress(0.5);
        }
        else { //一键下载 参数，图层参数，视觉文件
            //240515 每次联机 读取视觉文件+配置参数+图层参数
            send_cmd("communicate_mge", "getAllParamFromArm");
            emit m_trans->update_machine_para_trans_progress(0.1);
        }
    }
    else if (nMachType == 1) { //蓝光
        send_cmd("GrblLaserMotion", "MaxLaserCam##getParam");
    }
    else if (nMachType == 2) { //3D打印
        send_cmd("MarlinPrintMotion", "MaxLaserCam##getParam");
    }
}

void MaxLaserCam::tranRestoreSettingsToArm()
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
    send_cmd("ComTcpClient", "MaxLaserCam##SendRestoreSettingsFile##" + m_strParaPath + "RestoreSettings.yszip");
}

/** 导入工艺包
 * @brief MaxLaserCam::importTechFile
 * @param strPath
 */
void MaxLaserCam::importTechFile(QString strPath)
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

    send_cmd("communicate_mge", "MaxLaserCam##importTechFile##" + filepath);
}

/** 导出工艺包
 * @brief MaxLaserCam::exportTechFile
 * @param strPath
 */
void MaxLaserCam::exportTechFile(QString strPath)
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
    send_cmd("communicate_mge", "MaxLaserCam##exportTechFile##" + filename);
}

/** 从上位机传到下位机
 * @brief MaxLaserCam::tranTechFileToArm
 */
void MaxLaserCam::tranTechFileToArm()
{
    send_cmd("communicate_mge", "MaxLaserCam##tranTechFileToArm");
}

/** 从下位机读取工艺包
 * @brief MaxLaserCam::getTechFileFromArm
 */
void MaxLaserCam::getTechFileFromArm()
{
    send_cmd("communicate_mge", "MaxLaserCam##getTechFileFromArm");
}

void MaxLaserCam::importLockFile(QString strPath)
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

void MaxLaserCam::exportLockFile(QString strPath)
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

QVariantList MaxLaserCam::get_curTextureValue() {
    LOG_INFO("");
    //获取到当前工艺包名称
    QVariantList resList;
    //使用当前工艺包名称，查看目录下材质类型
    QString strPath = m_strTechPath + "UP530/";

    resList = get_all_dirs(strPath);

    return resList;
}

QVariant MaxLaserCam::get_curTextureIndex() {
    LOG_INFO("");
    //获取到当前工艺包名称

    QVariant res;
    return res;
}

QStringList MaxLaserCam::tool_GetDiskName()
{
    LOG_INFO("");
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

QString MaxLaserCam::tool_GetSelPath()
{
    LOG_INFO("");
    QString strImportFolder = try_get_ini_para("m_strImportFolder", "").toString();

    if (strImportFolder.indexOf("file:///") == -1) {
        strImportFolder = "file:///" + strImportFolder;
    }
    return strImportFolder;
}

QString MaxLaserCam::tool_GetUserPath(QString strPathName)
{
    LOG_INFO(QString("strPathName = %1").arg(strPathName).toStdString());
    QStringList strlist = strPathName.split(":");
    if (strlist[0] == "0") {
        return QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    }
    else if (strlist[0] == "1") {
        QString strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
        return strProjectPath.left(strProjectPath.length() - 1);
    }
}
