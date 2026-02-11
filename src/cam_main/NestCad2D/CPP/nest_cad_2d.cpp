#include "nest_cad_2d.h"

#include "QmlShow/nest_qmlcad_2d.h"

#include <QFileDialog>
#include <data_unit.h>
#include <qtimer.h>

#include <DataAlgorithm/SortAlgo.h>
#include <DataAlgorithm/CoEdgeAlgo.h>
#include <DataAlgorithm/FlyCut.h>
#include <DataAlgorithm/ContourHierarchy.h>
#include <DataAlgorithm/CutAndHealAlgo.h>
#include <DataAlgorithm/RingCutAlgo.h>
#include <DataAlgorithm/BusinessUtility.h>

#include "qml_tool.h"
#include "BaseModule.h"
#include "local_nest_alg.h"
#include "enhanced_logging.h"

#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <ctime>

std::string getCurrentDateTime() {
    // 获取当前时间点
    auto now = std::chrono::system_clock::now();
    // 将时间点转换为 time_t 类型
    std::time_t currentTime = std::chrono::system_clock::to_time_t(now);

    // 将 time_t 类型的时间转换为本地时间
    std::tm* localTime = std::localtime(&currentTime);

    // 使用 stringstream 格式化日期和时间
    std::ostringstream oss;
    oss << std::put_time(localTime, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

template<typename _Val>
void setBitValue(_Val& __src, char __bit, char __val)
{
    _Val ref = 1;
    ref <<= __bit;
    if (__val == 0)
    {
        if ((__src & ref) == ref)
        {
            __src ^= ref;
        }
    }
    else if (__val == 1)
    {
        if ((__src & ref) == 0)
        {
            __src ^= ref;
        }
    }
    else
    {
        __src ^= ref;
    }
}

NestCad2D::NestCad2D(QString name)
    :BaseModule(name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    // 注册QML的CAD对象，这样QML部分，直接就可以使用JHCad2D控件
    qmlRegisterType<NestQmlCad2d>("YS.NestCad2D", 1, 0, "YSNestCad2D");
    // 注册一个文件操作对象
}

NestCad2D::~NestCad2D()
{
    LOG_INFO("");
    //auto_save_file();
}

void NestCad2D::init()
{
    LOG_INFO("");
    
    for (int i = 0; i < LAYERNUM; i++) { //12
        QString strcolor;
        QString strName;
        QString strColor = try_get_ini_para("Color_" + strName.setNum(i), "white").toString();
        CDraw::SetCadColor(QColor(strColor), i);
        //        strcolor = CadColor::m_CadColor[i].name();
        //        set_ini_para("Color_" + strName.setNum(i), strcolor);
    }

    QString pathProject = qApp->applicationDirPath() + "/Project";
    QFileInfo infoProject(pathProject);
    if (infoProject.exists()) {
        m_strYztPath = pathProject + "/";
    }

    QString pathVision = qApp->applicationDirPath() + "/Vision";
    QFileInfo infoVision(pathVision);
    if (infoVision.exists()) {
        m_strVisionPath = pathProject + "/";
    }
    QString pathConfig = qApp->applicationDirPath() + "/Config";
    QFileInfo infoConfig(pathConfig);
    if (infoConfig.exists()) {
        m_strConfigPath = pathConfig + "/";
    }

    QString pathLib = qApp->applicationDirPath() + "/Libs";
    QFileInfo infoLib(pathLib);
    if (infoProject.exists()) {
        m_strLibPath = pathLib + "/";
    }

    double dPageX = 1200, dPageY = 800, dPageZ = 30;
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 0) { //
        int nUseAxisW = try_get_ini_para("m_nUseAxisW", "0").toInt();
        dPageX = try_get_ini_para("m_dPage_Mach0_0", "500").toDouble();
        if (nUseAxisW) {
            dPageY = try_get_ini_para("m_dMaterialDiameter", "300").toDouble() * 3.1415926;
        }
        else {
            dPageY = try_get_ini_para("m_dPage_Mach0_1", "300").toDouble();
        }
        dPageZ = try_get_ini_para("m_dPage_Mach0_2", "500").toDouble();
    }

    if (dPageX == 0) dPageX = 1000;
    if (dPageY == 0) dPageY = 1500;
    if (dPageZ == 0) dPageZ = 100;
    m_dPageX = dPageX;
    m_dPageY = dPageY;
    m_dPageZ = dPageZ;
}

void NestCad2D::handle_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    
    QStringList list = cmd.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list");
        return;
    }
    
    if (list.at(0) == "dxf_thumbnali") {
        //        _file_manage->open_file(list.at(1), _sources.value(m_strCurSelCadId),_draws.value(m_strCurSelCadId));
        //缩略图赋值
        //        image_provider->thumbnali = _sources.value(m_strCurSelCadId)->m_imgThumbnali;
        send_cmd("craftexpress", "preview_cad_2d##thumbnali_end");
    }
    else if (list.at(0) == "close_win") {
        _sources.value(list.at(1))->m_DrawList.clear();
    }
    else if (list.at(0) == "savefileAs") {
        //        _file_manage->write_file_as(_sources.value(list.at(1)));
    }
    else if (list.at(0) == "craftexpress") {
        craftexpress_cmd(cmd.mid(14));
    }
    else if (list.at(0) == "Qml") {
        Qml_cmd(cmd.mid(5));
    }
    else if (list.at(0) == "FileMgeCad2D") {
        FileMgeCad2D_cmd(cmd.mid(14));
    }
    else if (list.at(0) == "showjumppath") {//显示空走路径
        CDraw::SetShowJumpPath(list.at(1).toShort());
    }
    else if (list.at(0) == "cmdpos") {//刷新CAD坐标
        int nAxisNum = list.at(list.count() - 1).toInt();
        double m_nCurPos[6];
        for (int i = 1; i < nAxisNum; i++) {
            m_nCurPos[i - 1] = list.at(i).toInt();
        }
        MPoint pt(m_nCurPos[0], m_nCurPos[1]);
        if (m_strCurSelCadId == "") {
            return;
        }
        _draws.value(m_strCurSelCadId)->SetCurLaserPos(MPoint(m_nCurPos[0],m_nCurPos[1]));
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "ParamMge") {
        ParamMge_cmd(cmd.mid(10));
    }
    else if (list.at(0) == "key") {
        if (list.at(1) == "DEL") {
            _sources.value(m_strCurSelCadId)->DeleteSelDraw();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        }
        else if (list.at(1) == "ESC") {
            // 选择模式
            if (DataSource::GetViewType() == VIEWTYPE_SEL) {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
                m_ClipList.clear();
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
            }
            // 拖动画布模式
            else if (DataSource::GetViewType() == VIEWTYPE_VIEW) {
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
            }
            // 绘图模式
            else if (DataSource::GetViewType() == VIEWTYPE_DRAW) {
                _operates.value(m_strCurSelCadId)->CurrentDrawEsc();
                _sources.value(m_strCurSelCadId)->updateLayerList();//刷新图层信息
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
            }
            //视觉操作
            else if (DataSource::GetViewType() == VIEWTYPE_VISION) {
                _operates.value(m_strCurSelCadId)->CurrentDrawEnd();
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_VISION);
            }
            //节点编辑
            else if (DataSource::GetViewType() == VIEWTYPE_PTEDIT) {
                _operates.value(m_strCurSelCadId)->CurrentDrawEnd();
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
            }
            else if (DataSource::GetViewType() == VIEWTYPE_ORDER) {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
                m_ClipList.clear();
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
                _sources.value(m_strCurSelCadId)->ClearSortList();
            }
            _sources.value(m_strCurSelCadId)->m_KeySts.nLButtonTimes = 0;
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
            }
            _sources.value(m_strCurSelCadId)->m_nCurveMeasure = 0;
            emit m_trans->qml_FinishDraw();
        }
        else if (list.at(1) == "SPACE") {
            _sources.value(m_strCurSelCadId)->ChangeSelAngle(90);
        }
        else if (list.at(1) == "CA") {
            int nLen = _sources.value(m_strCurSelCadId)->m_DrawList.count();
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
            for (int i = 0; i < nLen; i++) {
                _sources.value(m_strCurSelCadId)->AddSelectDraw(_sources.value(m_strCurSelCadId)->m_DrawList[i]);
            }
            _sources.value(m_strCurSelCadId)->CalSelectRect();
            _sources.value(m_strCurSelCadId)->SetCheckDrawType();
        }

        else if (list.at(1) == "CZ") {
            _sources.value(m_strCurSelCadId)->MoveBake();
            _sources.value(m_strCurSelCadId)->update();
        }
        else if (list.at(1) == "CY") {
            _sources.value(m_strCurSelCadId)->MoveForward();
            _sources.value(m_strCurSelCadId)->update();
        }
        else if (list.at(1) == "CC") {
            int nCopyCurveSerial = try_get_ini_para("m_nCopyCurveSerial", "0").toInt();
            if (nCopyCurveSerial == 1) {
                _sources.value(m_strCurSelCadId)->OnEditCopy();
            }
        }
        else if (list.at(1) == "CX") {
            _sources.value(m_strCurSelCadId)->OnEditCut();
        }
        else if (list.at(1) == "CV") {
            //            _sources.value(m_strCurSelCadId)->OnEditPaste(_sources.value(m_strCurSelCadId)->m_KeySts.m_mouseMovePt);
            _sources.value(m_strCurSelCadId)->OnEditCopy();
        }
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "update_function_progress") {
        emit m_trans->update_function_progress(list.at(1).toDouble());
    }
}

void NestCad2D::craftexpress_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "set_cur_cadname") {
        m_strCurSelCadId = list.at(1);
    }
    else if (list.at(0) == "refresh_fill") {
    }
    else if (list.at(0) == "creat_yst_file") {
        //在Project目录下创建加工文件
        //emit m_trans->update_file_trans_progress(0.1);
        //creat_yst_file(0);//创建YST格式文件

        send_cmd("communicate_mge", "PreviewCad2D##send_process_toArm");
    }
}

void NestCad2D::Qml_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "update") {
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "qml_fresh") {
        emit m_trans->qml_fresh_parameter();
    }
    else if (list.at(0) == "update_combo") {
        emit m_trans->qml_FinishDraw();
    }
    else if (list.at(0) == "set_tech_state") {
        int nIndex = list.at(1).toInt();
        int nType = list.at(2).toInt();
        int nVisible = list.at(3).toInt();
        _sources.value(m_strCurSelCadId)->m_pLayerInfo->m_LayerList[nIndex]->m_nTechNameType = nType;
        _sources.value(m_strCurSelCadId)->m_pLayerInfo->m_LayerList[nIndex]->m_nVisible = nVisible;
        _sources.value(m_strCurSelCadId)->updateLayerList();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "layer_select_by_qml") {
        QVariantList tIndexList;
        tIndexList.append(list.at(1));
        _sources.value(m_strCurSelCadId)->GetQmlSelLayer(tIndexList);
    }
    else if (list.at(0) == "move_layer_position") {
        QVariantList tIndexList;
        tIndexList.append(list.at(2));
        _sources.value(m_strCurSelCadId)->MoveLayerPosition(list.at(1).toInt(), tIndexList);
    }
    else if (list.at(0) == "run_gluepoint_index") {
        ElementBase::SetCurRunGluePointIndex(list.at(1).toInt());
    }
    else if (list.at(0) == "setTransparent") {
        if (m_strCurSelCadId != "") {
            _draws.value(m_strCurSelCadId)->m_nImageTransparent = list.at(1).toInt();
            _sources.value(m_strCurSelCadId)->update();
        }
    }
    else if (list.at(0) == "update_cur_pos") {
        MPoint curPt = MPoint(list.at(1).toInt(), list.at(2).toInt());
        _draws.value(m_strCurSelCadId)->SetCurLaserPos(curPt);
    }
    else if (list.at(0) == "open_setting") {
        QStringList params;
        sendCommand(1, params);
        emit m_trans->qml_FinishDraw();

        //测试
        //        FileData* ret = nullptr;
        //        CurveOptm cvoptm;
        //        cvoptm.IOpenFile(L"System\\AutoSave.nsln", true, 0.001, 0, 0.0);
        //        while (true)
        //        {
        //            ret = (FileData*)(cvoptm.IGetFileData(_sources.value(m_strCurSelCadId)->m_DrawList));
        //            if (ret) break;
        //            Sleep(100);
        //        }
        //        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
        //        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        //        _sources.value(m_strCurSelCadId)->update();
        //
    }
    else if (list.at(0) == "openfile") {
        int nImportFileType = try_get_ini_para("m_nImportFileType", "0").toInt();
        QStringList strPathList = list.at(1).split("file:///");
        QString strPath = strPathList[strPathList.count() - 1];
        QStringList strNameList = strPath.split("/");
        QString strName = strNameList[strNameList.count() - 1];
        QStringList strKindList = strName.split(".");
        QString strKind = strKindList[strKindList.count() - 1];
        if (strKind != "dxf" && strKind != "nc" && strKind != "yzt" &&
            strKind != "DXF" && strKind != "NC" && strKind != "YZT") {
            show_info_mesgbox(tr("文件导入"), tr("不支持该文件类型"));
            return;
        }
        set_ini_para("m_strCurCadName_bk", strName);

        if (strPath.indexOf(".yzt") != -1) {
            _sources.value(m_strCurSelCadId)->ReadDataFile(strPath);
        }
        else {
            QString strFile = strPath;
            //            m_strCurSelCadId = list.at(2);
            CurveOptm cvopt;
            //去除极小
            auto nAutoMicroCurve = try_get_ini_para("m_nAutoMicroCurve", "0").toInt();
            auto dMicroCurveLength = try_get_ini_para("m_dMicroCurveLength", "0").toDouble();
            if (nAutoMicroCurve == 0) dMicroCurveLength = 0.0;
            cvopt.IRmvTinySetting(dMicroCurveLength);

            //去除重复
            auto nEnableClearRepeat = try_get_ini_para("m_nEnableClearRepeat", "0").toInt();
            auto dClearRepeatMaxDist = try_get_ini_para("m_dClearRepeatMaxDist", "0").toDouble();
            if (nEnableClearRepeat == 0) dClearRepeatMaxDist = 0.0;
            cvopt.IRmvDupSetting(dClearRepeatMaxDist);

            //合并相连
            auto nEnableAutoCombine = try_get_ini_para("m_nEnableAutoCombine", "0").toInt();
            auto dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "0").toDouble();
            if (nEnableAutoCombine == 0) dCombineMaxDist = 0.0;
            cvopt.IMergeCurveSetting(dCombineMaxDist);

            //曲线平滑
            auto nEnableAutoSmooth = try_get_ini_para("m_nEnableAutoSmooth", "0").toInt();
            auto dSmoothPrecision = try_get_ini_para("m_dSmoothPrecision", "0").toDouble();
            if (nEnableAutoSmooth == 0) dSmoothPrecision = 0.0;
            cvopt.ICurveSmoothingSetting(0, dSmoothPrecision, 0, 0.0, 0.1);

            CurveOptm cvoptm;
            cvoptm.IOpenFile(strFile.toStdWString().c_str(), true, 0.001, 0, 0.0);
            QList<CDraw*> convertData;
            uint64_t ret = 0;
            while (true)
            {
                ret = cvoptm.IGetFileData(convertData);
                if (ret) break;
                QThread::msleep(100);
            }

            if (nImportFileType != 0)
            {
                _sources.value(m_strCurSelCadId)->RemoveAllCadData();
                _sources.value(m_strCurSelCadId)->m_DrawList = convertData;
                QString strName = try_get_ini_para("m_strCurCadName_bk", "").toString();
                set_para("m_strCurCadName", strName);
                emit m_trans->qml_fresh_parameter();

                int nImportLayerType = try_get_ini_para("m_nImportLayerType", "0").toInt();
                int nImportDefaultLayer = try_get_ini_para("m_nImportDefaultLayer", "0").toInt();
                if (nImportLayerType == 0) {
                    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                        pDraw->SetDrawPen(CDraw::GetCadColor(nImportDefaultLayer).name(), nImportDefaultLayer);
                    }
                }

                //让导入的图形自动显示在cad中心区域
                QPoint ptLeftTop(0, 0);
                QPoint ptRightBottom(_sources.value(m_strCurSelCadId)->m_nPageX, _sources.value(m_strCurSelCadId)->m_nPageY);
                _sources.value(m_strCurSelCadId)->m_PageRect.AddRect(CRectEx(ptLeftTop, ptRightBottom));
                QPoint pageCen = _sources.value(m_strCurSelCadId)->m_PageRect.CenterPoint();
                QPoint selCen = _sources.value(m_strCurSelCadId)->CalDrawRect().CenterPoint();
                _sources.value(m_strCurSelCadId)->TransMoveDraw(pageCen.x() - selCen.x(), pageCen.y() - selCen.y());
                _sources.value(m_strCurSelCadId)->init_drawView();
                _sources.value(m_strCurSelCadId)->updateLayerList();
                _sources.value(m_strCurSelCadId)->update();
            }
            else {
                m_ClipList.clear();
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
                m_ClipList = convertData;
                CRectEx tRect = _sources.value(m_strCurSelCadId)->CalClipRect();
                int nLen = m_ClipList.count();
                for (int i = 0; i < nLen; i++) {
                    CDraw* pDraw = m_ClipList[i];
                    pDraw->TransMove(-tRect.CenterPoint().x(), -tRect.CenterPoint().y());
                }
                int nImportLayerType = try_get_ini_para("m_nImportLayerType", "0").toInt();
                int nImportDefaultLayer = try_get_ini_para("m_nImportDefaultLayer", "0").toInt();
                if (nImportLayerType == 0) {
                    foreach(auto pDraw, m_ClipList) {
                        pDraw->SetDrawPen(CDraw::GetCadColor(nImportDefaultLayer).name(), nImportDefaultLayer);
                    }
                }
                set_para("m_strCurCadName_bk", strName);

                //                _sources.value(m_strCurSelCadId)->OnEditCopy_import();
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "CopyImport");//设置为导入图形粘贴模式
                _sources.value(m_strCurSelCadId)->update();
            }
        }
    }
    //排序功能
    else if (list.at(0) == "sort") {
        _sort(list.at(1));
    }
    else if (list.at(0) == "remove_cad") {
        QString strCurCadName = list.at(1);
        QString strAddDoDir = m_strYztPath + strCurCadName + "/AddDo";
        clearDiretory(strAddDoDir);
        release_qmlcad(_qmlcad_hash.value(list.at(1)), list.at(1));
    }
    else if (list.at(0) == "savefile") {
        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
        QString strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
        //检查目录下是否有名称冲突
        QmlTool* pQmlTool = (QmlTool*)BaseModule::get_module("QmlTool");
        QStringList filelist = pQmlTool->get_all_file(strProjectPath, ".yzt");
        int nLen = filelist.count();
        int nSameRes = 0;
        for (int i = 0; i < nLen; i++) {
            if ((strCurFileName + ".yzt") == filelist[i]) {
                nSameRes = 1;
                break;
            }
        }
        if (nSameRes == 1) {
            //名称有冲突使用MaxLaserCam模块的保存功能
            send_cmd("MaxLaserCam", "ProcessCad2D##save_file");
        }
        else {
            _sources.value(m_strCurSelCadId)->WriteDataFile(strProjectPath + strCurFileName + ".yzt");
            show_info_mesgbox(tr("保存文件") + strCurFileName + ".yzt", tr("文件保存完成，再次打开程序时会自动加载"));
            _sources.value(m_strCurSelCadId)->m_nFinishSaveFile = 1;
            set_ini_para("m_nFinishSaveFile", "1");
        }
    }
    else if (list.at(0) == "creat_new_page") {
        //判断当前文件是否已保存
        if (list.at(1) == "ok") {
            //文件未保存，提醒先保存文件再创建新文件
            Qml_cmd("savefile");
        }
        set_ini_para("m_strCurFileName", list.at(2));
        _sources.value(m_strCurSelCadId)->m_nFinishSaveFile = 0;
        set_ini_para("m_nFinishSaveFile", "0");

        _sources.value(m_strCurSelCadId)->RemoveAllCadData();//清空数据
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        emit m_trans->qml_fresh_parameter();
        vlog(tr("新建文件：") + list.at(2));
    }
    else if (list.at(0) == "set_current_sel_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID
        m_strMainSelCadId = list.at(1);
        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称
        set_ini_para("m_strCurCadName", strCurCadName);
        if (m_strCurSelCadId != "") {
            _qmlcad_hash.value(m_strCurSelCadId)->update_size();
        }
    }
    else if (list.at(0) == "add_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID
        m_strMainSelCadId = list.at(1);
        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称
        set_ini_para("m_strCurCadName", strCurCadName);
        QString strProjectPath = try_get_ini_para("m_strProjectPath", "D:\\Project\\").toString();
        QDir project_path(strProjectPath);
        if (project_path.exists() == false) {
            project_path.mkdir(strProjectPath);
        }

        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
        if (strCurFileName == "") {
            strCurFileName = strCurCadName;
            set_ini_para("m_strCurFileName", strCurFileName);
        }
        if (m_strCurSelCadId != "") {
            QString strFileDir = m_strYztPath + strCurCadName;
            QString strAddDoDir = m_strYztPath + strCurCadName + "/AddDo";
            if (strCurFileName == "") {
                return;
            }
            QDir path(strFileDir);
            if (path.exists() == false) {
                path.mkdir(strFileDir);
            }
            QDir adddo_path(strAddDoDir);
            if (adddo_path.exists() == false) {
                adddo_path.mkdir(strAddDoDir);
            }
            _sources.value(m_strCurSelCadId)->m_strAddDoDir = strAddDoDir;
            clearDiretory(strAddDoDir);
            //_sources.value(m_strCurSelCadId)->ReadDataFile(strProjectPath + strCurFileName + ".yzt");
            //auto_read_file();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _qmlcad_hash.value(m_strCurSelCadId)->update_size();
            emit m_trans->qml_fresh_parameter();

            _sources.value(m_strCurSelCadId)->m_nFinishSaveFile = 1;
            set_ini_para("m_nFinishSaveFile", "1");
        }
    }
    else if (list.at(0) == "import_file_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID

        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称
        set_ini_para("m_strCurCadName", strCurCadName);

        if (m_strCurSelCadId != "") {
            _qmlcad_hash.value(m_strCurSelCadId)->update_size();
        }
    }
    else if (list.at(0) == "openfile_tmp") {
        QFile file;
        QString filepath;
        filepath = QFileDialog::getOpenFileName(nullptr, tr("导入文件"), "", tr("YZT file(*.yzt)"));
        if (file.exists(filepath)) {
            qDebug() << "路径：" << filepath << "存在" << endl;
            set_para("m_strImportPath", filepath);
            _sources.value(m_strCurSelCadId)->ReadDataFile(filepath);

            if (_sources.value(m_strCurSelCadId)->m_nOrigin == 1) {
                foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                    _sources.value(m_strCurSelCadId)->AddSelectDraw(pDraw);
                }
                //                XMirror();
                //                YMirror();
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
            }
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->updateLayerList();
        }
    }
    else if (list.at(0) == "text") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }

        _text(strType);
    }
    else if (list.at(0) == "show") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }

        _show(strType);
    }
    else if (list.at(0) == "draw") {   //切换不同的图元绘制类型
        QString strType = list.at(1);
        if (strType == "Rectangle") {
            vlog("绘制矩形111");
        }

        _operates.value(m_strCurSelCadId)->change_style(list.at(1));
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "draw_cmd") {   //绘制立即生效指令
        QString strType = list.at(1);
        if (strType == "CircleToPoint") {
            double dCircleToPointRadius = list.at(2).toDouble();
            int nNum = _sources.value(m_strCurSelCadId)->CircleToPoint(_sources.value(m_strCurSelCadId)->m_DrawList, dCircleToPointRadius);
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            QString strNum = QString("%1").arg(nNum);
            vlog(tr("转换小圆为点的数量是：") + strNum + tr(";   小圆半径：") + QString("%1").arg(dCircleToPointRadius) + tr(" mm"));
            _sources.value(m_strCurSelCadId)->update();
        }
    }
    else if (list.at(0) == "draw_Text_tmp") {
        _sources.value(m_strCurSelCadId)->graph_handle("new", "Text");//创建新图元
        DataSource::ClearClipList();
        CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_DrawList.takeLast();
        DataSource::AppendClip(pDraw);
        emit m_trans->qml_edit_text_tmp();
    }
    else if (list.at(0) == "Polygon")
    {
        _operates.value(m_strCurSelCadId)->change_style("Polygon");
        _operates.value(m_strCurSelCadId)->m_nPolygonSideNum = list.at(1).toInt();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "pen") {
        if (list.count() == 4) {
            if (list.at(3) == "clearSel") {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
            }
        }
        _sources.value(m_strCurSelCadId)->SetDrawPen("#" + list.at(1), list.at(2).toShort());
        dlog(list.at(1));
    }
    else if (list.at(0) == "mouse") {   //选择鼠标操作模式
        int tViewType = list.at(1).toInt();
        _sources.value(m_strCurSelCadId)->SetViewType(tViewType);
        vlog(list.at(0) + list.at(1));

        if (DataSource::GetViewType() == VIEWTYPE_VISION) {
            //拍照
            //emit cad_tool->property_type("vision");
        }
        else if (DataSource::GetViewType() == VIEWTYPE_SEL) {
            //emit cad_tool->property_type("vector");
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "zoom_type") {
        if (list.at(1) == "breadth") {
            _draws.value(m_strCurSelCadId)->init_breadth();
            _sources.value(m_strCurSelCadId)->update();
        }
        else if (list.at(1) == "drawdatarange") {
            _sources.value(m_strCurSelCadId)->init_drawView();
            _sources.value(m_strCurSelCadId)->update();
        }
        else if (list.at(1) == "seldatarange") {
            _draws.value(m_strCurSelCadId)->init_selectView();
            _sources.value(m_strCurSelCadId)->update();
        }
        else if (list.at(1) == "rectdatarange") {
            _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "Viewrect");
        }
    }
    else if (list.at(0) == "user_copy") {
        //复制状态，需要动态绘制剪切板里的内容
        _sources.value(m_strCurSelCadId)->OnEditCopy();
    }
    else if (list.at(0) == "user_cut") {
        _sources.value(m_strCurSelCadId)->OnEditCut();
        //TellQmlStateChange();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "change_cad_size") {
        if (m_strCurSelCadId != "") {
            _draws.value(m_strCurSelCadId)->change_size(list.at(1).toDouble(), list.at(2).toDouble());
        }
    }
    else if (list.at(0) == "reload_cad_size") {
        if (m_strCurSelCadId != "") {
            _draws.value(m_strCurSelCadId)->resize(list.at(1).toDouble(), list.at(2).toDouble());
        }
    }
    else if (list.at(0) == "group") {
        if (list.at(1) == "set_sel_group") {//设为群组
            _sources.value(m_strCurSelCadId)->set_sel_group();
        }
        else if (list.at(1) == "set_sel_piece") {//设为零件
            _sources.value(m_strCurSelCadId)->set_sel_piece();
        }
        else if (list.at(1) == "sel_all_group") {//选择所有群组
            _sources.value(m_strCurSelCadId)->sel_all_group();
        }
        else if (list.at(1) == "sel_all_piece") {//选择所有零件
            _sources.value(m_strCurSelCadId)->sel_all_piece();
        }
        else if (list.at(1) == "break_sel_group") {//打散选中群组
            _sources.value(m_strCurSelCadId)->break_sel_group(1);
        }
        else if (list.at(1) == "break_all_group") {//打散全部群组
            _sources.value(m_strCurSelCadId)->break_sel_group(0);
        }
        else if (list.at(1) == "break_sel_piece") {//打散选中零件
            _sources.value(m_strCurSelCadId)->break_sel_piece(1);
        }
        else if (list.at(1) == "break_all_piece") {//打散全部零件
            _sources.value(m_strCurSelCadId)->break_sel_piece(0);
        }
        else if (list.at(1) == "explode_sel_draw") {//炸开选中图形
            _sources.value(m_strCurSelCadId)->explode_sel_draw(0);
        }
        else if (list.at(1) == "com_edge_grouop") {//多轮廓共切群组
            _sources.value(m_strCurSelCadId)->explode_sel_draw(1);
        }
        else if (list.at(1) == "break_sel_group") {//多轮廓共切群组
        }
        else if (list.at(1) == "break_sel_group") {//炸开多轮廓共切群组
        }
    }
    else if (list.at(0) == "Star")
    {
        QString strValue = list.at(1);
        QString strVertexCount = list.at(2);
        //        _sources.value(m_strCurSelCadId)->CamTech_Chamfer(strValue.toDouble(), strStartChamfer.toInt());
    }
    else if (list.at(0) == "chamfer")
    {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _chamfer(strType);
    }
    else if (list.at(0) == "micro_connect")
    {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _micro_connect(strType);
    }
    else if (list.at(0) == "clear_tech") {//清除工艺
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _clear_tech(strType);
    }
    else if (list.at(0) == "leader_line") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _leader_line(strType);
    }
    else if (list.at(0) == "align") {
        _align(list.at(1));
    }
    else if (list.at(0) == "mirror") {
        _mirror(list.at(1));
    }
    else if (list.at(0) == "rotate") {
        _rotate(list.at(1));
    }
    else if (list.at(0) == "moveto") {
        _moveto(list.at(1));
    }
    else if (list.at(0) == "size_align") {
        _size_align(list.at(1));
    }
    else if (list.at(0) == "make_array") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _make_array(strType);
    }
    else if (list.at(0) == "cal_sel_rect") {
        _sources.value(m_strCurSelCadId)->CalSelectRect();
        double dWidth = double(_sources.value(m_strCurSelCadId)->m_SelRect.Width()) / DATA_UNIT;
        double dHeight = double(_sources.value(m_strCurSelCadId)->m_SelRect.Height()) / DATA_UNIT;
        double dCenX = double(_sources.value(m_strCurSelCadId)->m_SelRect.CenterPoint().x()) / DATA_UNIT;
        double dCenY = double(_sources.value(m_strCurSelCadId)->m_SelRect.CenterPoint().y()) / DATA_UNIT;
        emit m_trans->set_selectsize_by_cpp(dWidth, dHeight, dCenX, dCenY, 1);
    }
    else if (list.at(0) == "size_modify") {
        CRectEx oldRc = _sources.value(m_strCurSelCadId)->CalSelectRect();

        double dcurWidth = double(oldRc.Width()) / DATA_UNIT;
        double dcurHeight = double(oldRc.Height()) / DATA_UNIT;
        double xoffset, yoffset, xratio, yratio, dWidth, dHeight;
        dWidth = list.at(1).toDouble();
        dHeight = list.at(2).toDouble();
        xoffset = 0;
        yoffset = 0;
        if (dcurWidth != 0.0) {
            xratio = dWidth / dcurWidth;
        }
        else { xratio = 1; }

        if (dcurHeight != 0.0) {
            yratio = dHeight / dcurHeight;
        }
        else { yratio = 1; }

        int nScaleOrigin = try_get_ini_para("m_nScaleOrigin", "0").toInt();
        int nScaleCenterX = oldRc.Xmin;
        int nScaleCenterY = oldRc.Ymin;
        int nOrigin = _sources.value(m_strCurSelCadId)->m_nOrigin;
        if (nOrigin == 1) {
            if (nScaleOrigin == 0) {//左上
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 2) {//右上
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 3) {//左中
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 4) {//中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 5) {//右
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 6) {//左下
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 7) {//下
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 8) {//右下
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymax;
            }
        }
        int nLen = _sources.value(m_strCurSelCadId)->m_SelList.size();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_SelList[i];
            //pDraw->TransMove(int(xoffset*1000),int(yoffset*1000));
            pDraw->TransDrag(xratio, yratio, nScaleCenterX, nScaleCenterY);
        }

        _sources.value(m_strCurSelCadId)->CalSelectRect();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_qml_new_pos") {//位置修改界面，快捷移动图形，更新位置到界面
        int nIndex = list.at(1).toInt();
        CRectEx oldRc = CRectEx(0, 0, _sources.value(m_strCurSelCadId)->m_nPageX, _sources.value(m_strCurSelCadId)->m_nPageY);
        CRectEx selRc = _sources.value(m_strCurSelCadId)->CalSelectRect();
        double nScaleCenterX = 0;
        double nScaleCenterY = 0;
        if (nIndex == 0) {//左上
            nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
            nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
        }
        else if (nIndex == 1) {//上中
            nScaleCenterX = oldRc.CenterPoint().x();
            nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
        }
        else if (nIndex == 2) {//右上
            nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
            nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
        }
        else if (nIndex == 3) {//左中
            nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
            nScaleCenterY = oldRc.CenterPoint().y();
        }
        else if (nIndex == 4) {//中
            nScaleCenterX = oldRc.CenterPoint().x();
            nScaleCenterY = oldRc.CenterPoint().y();
        }
        else if (nIndex == 5) {//右
            nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
            nScaleCenterY = oldRc.CenterPoint().y();
        }
        else if (nIndex == 6) {//左下
            nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
            nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
        }
        else if (nIndex == 7) {//下
            nScaleCenterX = oldRc.CenterPoint().x();
            nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
        }
        else if (nIndex == 8) {//右下
            nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
            nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
        }
        m_trans->set_new_pos_by_cpp(nScaleCenterX / DATA_UNIT, nScaleCenterY / DATA_UNIT);
    }
    else if (list.at(0) == "set_new_pos") {
        int nLen = _sources.value(m_strCurSelCadId)->m_SelList.size();
        double dNewPosX = list.at(1).toDouble();
        double dNewPosY = list.at(2).toDouble();
        CRectEx selRc = _sources.value(m_strCurSelCadId)->CalSelectRect();
        QPoint ptSelCenter = selRc.CenterPoint();
        int xoffset = dNewPosX * DATA_UNIT - ptSelCenter.x();
        int yoffset = dNewPosY * DATA_UNIT - ptSelCenter.y();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_SelList[i];
            pDraw->TransMove(xoffset, yoffset);
        }
        _sources.value(m_strCurSelCadId)->CalSelectRect();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "init_cad_para") {
        for (auto it = _sources.begin(); it != _sources.end(); ++it) {
            QString strCurSelCadId = it.key();
            init_paint_para(_sources.value(strCurSelCadId));
            _sources.value(strCurSelCadId)->init_breadth();
        }
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_default_color") {
        SetDefaultColor(0);
        for (auto it = _sources.begin(); it != _sources.end(); ++it) {
            QString strCurSelCadId = it.key();
            init_paint_para(_sources.value(strCurSelCadId));
            _sources.value(strCurSelCadId)->init_breadth();
        }
        emit m_trans->qml_fresh_parameter();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "curve_optimize") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _curve_optimize(strType);
    }
    else if (list.at(0) == "flycut") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _flycut(strType);
    }
    else if (list.at(0) == "coedge") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _coedge(strType);
    }
    else if (list.at(0) == "operator_dir") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _operator_dir(strType);
    }
    else if (list.at(0) == "interface_cut") {//过切、欠切、封口
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _interface_cut(strType);
    }
    else if (list.at(0) == "ring_cut") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _ring_cut(strType);
    }
    else if (list.at(0) == "bridge") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _bridge(strType);
    }
    else if (list.at(0) == "modify") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _modify(strType);
    }
    else if (list.at(0) == "cool_point") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _cool_point(strType);
    }
    else if (list.at(0) == "location") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _location(strType);
    }
    else if (list.at(0) == "simulate") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _simulate(strType);
    }
    else if (list.at(0) == "select") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _select(strType);
    }
    else if (list.at(0) == "open_watch")
    {
        if (list.at(1) == "1")
        {
            set_ini_para("m_nImportFileType", "0");
        }
        else
        {
            set_ini_para("m_nImportFileType", "2");
        }
    }
    else if (list.at(0) == "nesting") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _nesting(strType);
    }
    else if (list.at(0) == "nest_part") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _nest_part(strType);
    }
    else if (list.at(0) == "nest_board") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _nest_board(strType);
    }
    else if (list.at(0) == "nest_result") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _nest_result(strType);
    }
}

void NestCad2D::ParamMge_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "init_CadPage") {
        if (_sources.count() == 0) {
            return;
        }
        init_paint_para(_sources.value(m_strCurSelCadId));
        _sources.value(m_strCurSelCadId)->update();
    }
    //    else if(list.at(0)==""){
    //    }
}

void NestCad2D::FileMgeCad2D_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "send_data") {
        QString strfile = list.at(1);
        import_file(strfile);
    }
}

/** 初始化QML端的CAD对象，分配对应的资源
 * @brief Cad2D::init_qmlcad
 * @param qmlcad
 * @param name
 */
void NestCad2D::init_qmlcad(NestQmlCad2d* qmlcad, QString name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    if (!qmlcad) {
        LOG_ERROR("qmlcad is null");
        return;
    }
    
    //[1] 创建配套的资源组件
    DataOperate* operate = new DataOperate(name);
    NestDataDraw* draw = new NestDataDraw(name);
    DataSource* source = new DataSource(name);
    _qmlcad_hash.insert(name, qmlcad);
    QThread* pThread = QThread::currentThread();
    draw->moveToThread(pThread);
    //[2-1] CAD设置资源
    qmlcad->m_operate = operate;
    qmlcad->m_draw = draw;
    //[2-2] Draw设置资源
    draw->m_source = source;
    //[2-3] Operate设置资源
    operate->m_source = source;
    operate->m_draw = draw;
    //[3] 将资源托管在总模块接口中
    _operates.insert(name, operate);
    _draws.insert(name, draw);
    _sources.insert(name, source);
    //[4] 进行信号槽的连接
    connect(draw, &DataDraw::show_pic, qmlcad, &QQuickItem::update, Qt::QueuedConnection);
    connect(operate, &DataOperate::update, draw, &DataDraw::draw_all, Qt::QueuedConnection);
    connect(source, &DataSource::update, draw, &DataDraw::draw_all, Qt::QueuedConnection);
    connect(source, &DataSource::update_region, draw, &DataDraw::draw_all_region, Qt::QueuedConnection);
    connect(source, &DataSource::start_timer, draw, &DataDraw::start_timer, Qt::QueuedConnection);
    connect(source, &DataSource::stop_timer, draw, &DataDraw::stop_timer, Qt::QueuedConnection);
    connect(source, &DataSource::set_cursor, qmlcad, &NestQmlCad2d::set_cursor, Qt::QueuedConnection);

    connect(source, &DataSource::setFinishSaveFile, this, &NestCad2D::setFinishSaveFile, Qt::QueuedConnection);
    connect(source, &DataSource::update_work_path_len, this, &NestCad2D::update_work_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::update_fastmove_path_len, this, &NestCad2D::update_fastmove_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::layer_clearall, this, &NestCad2D::layer_clearall, Qt::QueuedConnection);
    connect(operate, &DataOperate::update_cur_filename, this, &NestCad2D::update_cur_filename, Qt::QueuedConnection);
    connect(source, &DataSource::layer_add, this, &NestCad2D::layer_add, Qt::QueuedConnection);
    bool connected = connect(source, &DataSource::set_algorithm_run_std, this, &NestCad2D::SetAlgorithmRunStd, Qt::QueuedConnection);
    if (!connected) {
        LOG_ERROR("CRITICAL: NestCad2D failed to connect set_algorithm_run_std signal!");
    }
    connect(source, &DataSource::updata_progress_dxf, this, &NestCad2D::updata_progress_dxf, Qt::QueuedConnection);
    connect(source, &DataSource::set_text_by_cpp, this, &NestCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(operate, &DataOperate::set_text_by_cpp, this, &NestCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(source, &DataSource::set_image, this, &NestCad2D::set_image, Qt::QueuedConnection);
    connect(source, &DataSource::property_type, this, &NestCad2D::property_type, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_edit_text, this, &NestCad2D::qml_edit_text, Qt::QueuedConnection);
    connect(operate, &DataOperate::setStopPos, this, &NestCad2D::setStopPos, Qt::QueuedConnection);
    connect(operate, &DataOperate::setMovePos, this, &NestCad2D::setMovePos, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_FinishDraw, this, &NestCad2D::qml_FinishDraw, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_fresh_parameter, this, &NestCad2D::qml_fresh_parameter, Qt::QueuedConnection);
    connect(operate, &DataOperate::measure_dist_result, this, &NestCad2D::measure_dist_result, Qt::QueuedConnection);
    connect(operate, &DataOperate::measure_curve_result, this, &NestCad2D::measure_curve_result, Qt::QueuedConnection);

    connect(draw, &DataDraw::part_clearall, this, &NestCad2D::part_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_add, this, &NestCad2D::part_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_delete, this, &NestCad2D::part_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_setName, this, &NestCad2D::part_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::board_clearall, this, &NestCad2D::board_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_add, this, &NestCad2D::board_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_delete, this, &NestCad2D::board_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_setName, this, &NestCad2D::board_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::result_clearall, this, &NestCad2D::result_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_add, this, &NestCad2D::result_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_delete, this, &NestCad2D::result_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_setName, this, &NestCad2D::result_setName, Qt::QueuedConnection);

    void measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle);
    void measure_curve_result(QString strLength);

    //    connect(operate, &DataOperate::property_type, this, &Cad2D::property_type, Qt::QueuedConnection);
    //    connect(operate, &DataOperate::set_image, this, &Cad2D::set_image, Qt::QueuedConnection);
    //    connect(source, &DataSource::update_mouse_std, this, &Cad2D::update_mouse_std, Qt::QueuedConnection);

    //[5] 通知模块进行初始化
    draw->init();

    //更新停靠点坐标
    QVariant tVar;
    tVar = try_get_ini_para("m_dStopPosX", "0");
    draw->m_ptStopPos.setX(tVar.toDouble() * DATA_UNIT);
    tVar = try_get_ini_para("m_dStopPosY", "0");
    draw->m_ptStopPos.setY(tVar.toDouble() * DATA_UNIT);

    //更新定位点坐标
    tVar = try_get_ini_para("m_dMovePosX", "0");
    draw->m_ptLocation.setX(tVar.toDouble() * DATA_UNIT);
    tVar = try_get_ini_para("m_dMovePosY", "0");
    draw->m_ptLocation.setY(tVar.toDouble() * DATA_UNIT);

    init_paint_para(source);
}
/** 析构QML的CAD对象，回收对应的资源
 * @brief Cad2D::release_qmlcad
 * @param qmlcad
 * @param name
 */
void NestCad2D::release_qmlcad(NestQmlCad2d* qmlcad, QString name)
{
    if (m_strCurSelCadId == name) {
        m_strCurSelCadId = m_strMainSelCadId;
    }
    if (m_strMainSelCadId == name) {//选择哈希表里排列的前一个cad号
        if (_qmlcad_hash.count() == 1) {//只有一个cad页面，并且被删除
            m_strMainSelCadId = "";
            m_strCurSelCadId = m_strMainSelCadId;
        }
        else if (_qmlcad_hash.count() > 1) {
            for (auto it = _qmlcad_hash.begin(); it != _qmlcad_hash.end(); ++it) {
                if (it.key() != name) {
                    m_strMainSelCadId = it.key();
                    m_strCurSelCadId = m_strMainSelCadId;
                    break;
                }
            }
        }
    }

    _qmlcad_hash.remove(name);
    // 拿走资源
    DataOperate* operate = _operates.take(name);
    DataDraw* draw = _draws.take(name);
    DataSource* source = _sources.take(name);
    // 释放内存
    delete operate;
    delete draw;
    delete source;
}
/**
 * @brief Cad2D::append_draw
 * @param strCurCadName
 */
void NestCad2D::append_draw(QString strCurCadName, CDraw* pDraw)
{
    _sources.value(strCurCadName)->m_DrawList.append(pDraw);
}

void NestCad2D::InputClipList(QString strCurCadName) {
    _sources.value(strCurCadName)->InputClipList();
}

void NestCad2D::init_paint_para(DataSource* pSource)
{
    pSource->m_nCurStepIndex = 0;
    pSource->m_nCoorType = 0;//原点在四周

    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    if (nMachType == 0) {
        m_nOrigin = try_get_ini_para("m_nCO2Origin", "1").toInt();
    }
    else if (nMachType == 1) {
        m_nOrigin = try_get_ini_para("m_nBlueOrigin", "1").toInt();
    }
    else if (nMachType == 2) {
        m_nOrigin = try_get_ini_para("m_n3DOrigin", "1").toInt();
    }
    else if (nMachType == 3) {
        m_nOrigin = try_get_ini_para("m_nGlueOrigin", "1").toInt();
    }
    else if (nMachType == 4) {
        m_nOrigin = try_get_ini_para("m_nHotOrigin", "1").toInt();
    }
    //    m_nOrigin = try_get_ini_para("m_nOrigin","1").toInt();

    //0 1
    //因为qml的GridView排列方式注定是2 3 的序号排列方式，所以在
    //这边强制把3和2数值对调，就是qml传进来是2，说明这边得是3
    if (m_nOrigin == 2) {
        m_nOrigin = 3;
    }
    else if (m_nOrigin == 3) {
        m_nOrigin = 2;
    }

    pSource->SetOrigin(m_nOrigin);
    ElementBase::SetOrigin(m_nOrigin);
    CDraw::SetOrigin(m_nOrigin);

    //    double dPageX=try_get_ini_para("m_dPage_0","500").toDouble();
    //    double dPageY=try_get_ini_para("m_dPage_1","300").toDouble();
    //    double dPageZ=try_get_ini_para("m_dPage_2","500").toDouble();
    double dPageX = 300, dPageY = 300, dPageZ = 10;
    //    int nMachType = try_get_ini_para("m_nMachType","0").toInt();
    if (nMachType == 0) { // 白光 雕刻机系统
        int nUseAxisW = try_get_ini_para("m_nUseAxisW", "0").toInt();
        dPageX = try_get_ini_para("m_dPage_Mach0_0", "500").toDouble();
        if (nUseAxisW) {
            dPageY = try_get_ini_para("m_dMaterialDiameter", "300").toDouble() * 3.1415926;
        }
        else {
            dPageY = try_get_ini_para("m_dPage_Mach0_1", "300").toDouble();
        }
        dPageZ = try_get_ini_para("m_dPage_Mach0_2", "500").toDouble();
    }

    if (dPageX == 0) dPageX = 1000;
    if (dPageY == 0) dPageY = 1500;
    if (dPageZ == 0) dPageZ = 100;

    pSource->m_nPageX = dPageX * DATA_UNIT;
    pSource->m_nPageY = dPageY * DATA_UNIT;
    pSource->m_nPageZ = dPageZ * DATA_UNIT;
    pSource->paint_para->machine_width_mm = dPageX;
    pSource->paint_para->machine_width_um = pSource->m_nPageX;
    pSource->paint_para->machine_height_mm = dPageY;
    pSource->paint_para->machine_height_um = pSource->m_nPageY;

    pSource->m_nMouseHoverEnable = try_get_ini_para("m_nMouseHoverEnable", "1").toInt();
    pSource->m_nShowWorkFrame = try_get_ini_para("m_nShowWorkFrame", "1").toInt();//显示工作幅面外框
    pSource->m_nShowGrid = try_get_ini_para("m_nShowGrid", "1").toInt();
    pSource->m_nEnableCatchGridPt = try_get_ini_para("m_nEnableCatchGridPt", "1").toInt();
    pSource->m_nGridCatchWidth = try_get_ini_para("m_nGridCatchWidth", "4").toInt();
    pSource->m_nEnableCatchDrawPt = try_get_ini_para("m_nEnableCatchDrawPt", "1").toInt();
    pSource->m_nEnableCatchLineCenterPt = try_get_ini_para("m_nEnableCatchLineCenterPt", "1").toInt();
    pSource->m_nDrawCatchWidth = try_get_ini_para("m_nDrawCatchWidth", "4").toInt();

    pSource->m_nDefaultColorType = try_get_ini_para("m_nDefaultColorType", "0").toInt();
    pSource->m_nHideRuler = try_get_ini_para("m_nHideRuler", "0").toInt();
    pSource->m_nCalcRectWithoutTech = try_get_ini_para("m_nCalRectWithoutTech", "0").toInt();
    pSource->m_nCopyCurveSerial = try_get_ini_para("m_nCopyCurveSerial", "0").toInt();
    pSource->m_nModifyStartSerial = try_get_ini_para("m_nModifyStartSerial", "0").toInt();
    pSource->m_nModifyCutCurveSerial = try_get_ini_para("m_nModifyCutCurveSerial", "0").toInt();
    pSource->m_nBreakCurveSerial = try_get_ini_para("m_nBreakCurveSerial", "0").toInt();
    pSource->m_nManualChamferSerial = try_get_ini_para("m_nManualChamferSerial", "0").toInt();
    pSource->m_nCoolPointSerial = try_get_ini_para("m_nCoolPointSerial", "0").toInt();
    pSource->m_nDrawPointSerial = try_get_ini_para("m_nDrawPointSerial", "0").toInt();
    pSource->m_nEnableAlignSingleCurve = try_get_ini_para("m_nEnableAlignSingleCurve", "0").toInt();
    pSource->m_nEnableSelCurveIcon = try_get_ini_para("m_nEnableSelCurveIcon", "0").toInt();
    pSource->m_nTextLayerType = try_get_ini_para("m_nTextLayerType", "0").toInt();
    pSource->m_nTextDefaultLayer = try_get_ini_para("m_nTextDefaultLayer", "0").toInt();
    pSource->m_nEnableVisionTemplate = try_get_ini_para("m_nEnableVisionTemplate", "0").toInt();
    pSource->m_nEnableNest = try_get_ini_para("m_nEnableNest", "0").toInt();
    pSource->m_nDrawUseLargeLayer = try_get_ini_para("m_nDrawUseLargeLayer", "1").toInt();
    pSource->m_nUnprocessedDisableSort = try_get_ini_para("m_nUnprocessedDisableSort", "1").toInt();
    pSource->m_nEnableSortExtract = try_get_ini_para("m_nEnableSortExtract", "1").toInt();
    pSource->m_nMachType = try_get_ini_para("m_nMachType", "0").toInt();
    pSource->m_nAvoidLayer = try_get_ini_para("m_nAvoidLayer", "0").toInt(); //获取避让线颜色图层序号
    pSource->m_nEnableAvoidLine = try_get_ini_para("m_nEnableAvoidLine", "0").toInt();
    pSource->m_nGlueMachType = try_get_ini_para("m_nGlueMachType", "0").toInt();
    pSource->m_nGlueUseVision = try_get_ini_para("m_nGlueUseVision", "0").toInt();
    pSource->m_dGlueGridOffsetX = try_get_ini_para("m_dGlueGridOffsetX", "0").toDouble();
    pSource->m_dGlueGridOffsetY = try_get_ini_para("m_dGlueGridOffsetY", "0").toDouble();
    pSource->m_dVisionOffsetX = try_get_ini_para("m_dVisionOffsetX", "0").toDouble();
    pSource->m_dVisionOffsetY = try_get_ini_para("m_dVisionOffsetY", "0").toDouble();
    pSource->m_nShowBkPhoto = try_get_ini_para("m_nShowBkPhoto", "0").toInt();
    pSource->m_nUseAxisW = try_get_ini_para("m_nUseAxisW", "0").toInt();
    pSource->m_dMaterialDiameter = try_get_ini_para("m_dMaterialDiameter", "300").toDouble() * 3.1415926;
    pSource->m_dPage_Mach0_0 = try_get_ini_para("m_dPage_Mach0_0", "500").toDouble();
    pSource->m_dPage_Mach0_1 = try_get_ini_para("m_dPage_Mach0_1", "500").toDouble();
    pSource->m_dPage_Mach0_2 = try_get_ini_para("m_dPage_Mach0_2", "500").toDouble();
    pSource->m_dKey_WASD_MoveCurveStep = try_get_ini_para("m_dKey_WASD_MoveCurveStep", "10.0").toDouble();
    pSource->m_dKeyDir_MoveCurveStep = try_get_ini_para("m_dKeyDir_MoveCurveStep", "1.0").toDouble();
    pSource->m_dKey_R_RotateStep = try_get_ini_para("m_dKey_R_RotateStep", "15.0").toDouble();
    pSource->m_dKey_CR_RotateStep = try_get_ini_para("m_dKey_CR_RotateStep", "45.0").toDouble();
    pSource->m_nScalePictureSize = try_get_ini_para("m_nScalePictureSize", "0").toInt();
    pSource->m_nCursorType = try_get_ini_para("m_nCursorType", "0").toInt();

    //初始化显示模式
    ElementBase::SetShowStart(try_get_ini_para("user_showstart", "0").toString().toShort());              //显示起点
    ElementBase::SetShowCurvePath(try_get_ini_para("user_curvepath", "0").toString().toShort());               //显示方向
    ElementBase::SetShowRect(try_get_ini_para("user_showrect", "0").toString().toShort());				//是否显示外框
    ElementBase::SetShowNoClose(try_get_ini_para("user_showUnclosed", "0").toString().toShort());			//是否红色显示不闭合图形
    ElementBase::SetShowNode(try_get_ini_para("user_shownode", "0").toString().toShort());				//显示节点
    ElementBase::SetShowNum(try_get_ini_para("user_shownum", "0").toString().toShort());
    ElementBase::SetShowCurveNum(try_get_ini_para("user_show_curve_num", "0").toString().toShort());
    ElementBase::SetShowPieceNum(try_get_ini_para("user_show_piece_num", "0").toString().toShort());
    ElementBase::SetShowPiece(try_get_ini_para("user_showgroup", "0").toString().toShort());
    ElementBase::SetShowEquidisPoint(try_get_ini_para("user_showGluePoint", "0").toString().toShort());
    CDraw::SetShowJumpPath(try_get_ini_para("user_showjumppath", "0").toString().toShort());

    ElementBase::SetClrLeaderLine(QColor(try_get_ini_para("m_strLeaderLine", "#e6e6e6").toString()));
    ElementBase::SetClrMicro(QColor(try_get_ini_para("m_strMicroConnectClr", "#000000").toString()));
    ElementBase::SetClrOvercut(QColor(try_get_ini_para("m_strOvercutClr", "#000000").toString()));
    ElementBase::SetClrGapcut(QColor(try_get_ini_para("m_strGapcutClr", "#000000").toString()));
    ElementBase::SetClrUnCloseBorder(QColor(try_get_ini_para("m_strUncloseClr", "#000000").toString()));
    ElementBase::SetClrStartPoint(QColor(try_get_ini_para("m_strStartPointClr", "#000000").toString()));
    ElementBase::SetClrRingCut(QColor(try_get_ini_para("m_strRingCutClr", "#000000").toString()));
    ElementBase::SetClrFastMove(QColor(try_get_ini_para("m_strFastMoveClr", "#000000").toString()));
    ElementBase::SetClrTemporary(QColor(try_get_ini_para("m_strTemporaryClr", "#000000").toString()));
    ElementBase::SetClrMeasureDist(QColor(try_get_ini_para("m_strMeasureDistClr", "#000000").toString()));
    ElementBase::SetClrMeasureCurve(QColor(try_get_ini_para("m_strMeasureCurveClr", "#000000").toString()));
    ElementBase::SetClrCadBk(QColor(try_get_ini_para("m_strCadBkClr", "#000000").toString()));
    ElementBase::SetClrCadBkFram(QColor(try_get_ini_para("m_strCadBkFramClr", "#000000").toString()));
    ElementBase::SetClrCadGrid(QColor(try_get_ini_para("m_strCadGridClr", "#000000").toString()));
    ElementBase::SetClrRulerBk(QColor(try_get_ini_para("m_strRulerBkClr", "#000000").toString()));
    ElementBase::SetClrRulerBkFram(QColor(try_get_ini_para("m_strRulerBkFramClr", "#000000").toString()));
    ElementBase::SetClrRulerText(QColor(try_get_ini_para("m_strRulerTextClr", "#000000").toString()));
    ElementBase::SetClrFinishProcess(QColor(try_get_ini_para("m_strFinishProcessClr", "#000000").toString()));
    ElementBase::SetClrSimulateProcess(QColor(try_get_ini_para("m_strSimulateProcessClr", "#000000").toString()));
    ElementBase::SetClrGridCatch(QColor(try_get_ini_para("m_strGridCatchClr", "#000000").toString()));
    ElementBase::SetClrDrawCatch(QColor(try_get_ini_para("m_strDrawCatchClr", "#000000").toString()));
    ElementBase::SetClrFlycutOff(QColor(try_get_ini_para("m_strFlycutOffClr", "#000000").toString()));
}

void NestCad2D::import_file(QString strfile)
{
    int nImportFileType = try_get_ini_para("m_nImportFileType", "0").toInt();
    _sources.value(m_strCurSelCadId)->RemoveClipElement();
    _sources.value(m_strCurSelCadId)->ClearAllSelect();
    if (nImportFileType == 1 || nImportFileType == 2) {//清空原数据
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    }
    _sources.value(m_strCurSelCadId)->ReadDataFile(strfile, m_ClipList);
    int nLen = m_ClipList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = m_ClipList[i];
        if (pDraw == nullptr) {
            LOG_WARNING("Found nullptr in ClipList during file import");
            continue;
        }
        if (nImportFileType != 0) {
            _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
        }
        _sources.value(m_strCurSelCadId)->AddSelectDraw(pDraw);
    }
    m_ClipList.clear();

    if (nImportFileType != 0) {
        _sources.value(m_strCurSelCadId)->updateLayerList();
        _draws.value(m_strCurSelCadId)->init_selectView();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString strName = try_get_ini_para("m_strCurFileName_bk", "").toString();
        int tIndex = strName.lastIndexOf(".");
        strName = strName.left(tIndex);
        set_ini_para("m_strCurFileName", strName);
        emit m_trans->qml_fresh_parameter();
    }
    else {
        _sources.value(m_strCurSelCadId)->OnEditCopy_import(1);
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
    }
}

void NestCad2D::send_data_process()
{
    //写流数据文件到指定目录
    QString strfile = m_strYztPath + "send_data_process.yzt";
    _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    QString sNestNameValue = ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue;
    QString sNestIndexValue = ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue;

    //通知加工cad读取新数据
    send_cmd("ProcessCad2D", "NestCad2D##send_data##" + strfile + "##" + sNestNameValue + "_" + sNestIndexValue);
    _nesting("close_nest");
}

/**
 * @brief DataSource::SetDefaultColor
 * @param nType 0.设置黑色主题  1.设置白色主题
 */
void NestCad2D::SetDefaultColor(int nType)
{
    QColor clrColor;
    set_ini_para("m_nDefaultColorType", QString("%1").arg(nType));
    if (nType == 0) {
        //引线颜色
        clrColor = QColor("#dcdcdc");
        ElementBase::SetClrLeaderLine(clrColor);
        set_ini_para("m_strLeaderLine", clrColor.name());
        //微连颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrMicro(clrColor);
        set_ini_para("m_strMicroConnectClr", clrColor.name());
        //过切颜色
        clrColor = QColor("#55aa00");
        ElementBase::SetClrOvercut(clrColor);
        set_ini_para("m_strOvercutClr", clrColor.name());
        //欠切颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrGapcut(clrColor);
        set_ini_para("m_strGapcutClr", clrColor.name());
        //未闭合边框颜色
        clrColor = QColor("#ff0000");
        ElementBase::SetClrUnCloseBorder(clrColor);
        set_ini_para("m_strUncloseClr", clrColor.name());
        //起点颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrStartPoint(clrColor);
        set_ini_para("m_strStartPointClr", clrColor.name());
        //环切线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRingCut(clrColor);
        set_ini_para("m_strRingCutClr", clrColor.name());
        //空走线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrFastMove(clrColor);
        set_ini_para("m_strFastMoveClr", clrColor.name());
        //临时线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrTemporary(clrColor);
        set_ini_para("m_strTemporaryClr", clrColor.name());
        //测量直线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrMeasureDist(clrColor);
        set_ini_para("m_strMeasureDistClr", clrColor.name());
        //测量曲线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrMeasureCurve(clrColor);
        set_ini_para("m_strMeasureCurveClr", clrColor.name());
        //CAD工作区背景色
        clrColor = QColor("#000000");
        ElementBase::SetClrCadBk(clrColor);
        set_ini_para("m_strCadBkClr", clrColor.name());
        //CAD工作区外围颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrCadBkFram(clrColor);
        set_ini_para("m_strCadBkFramClr", clrColor.name());
        //网格颜色
        clrColor = QColor("#434343");
        ElementBase::SetClrCadGrid(clrColor);
        set_ini_para("m_strCadGridClr", clrColor.name());
        //刻度尺背景颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrRulerBk(clrColor);
        set_ini_para("m_strRulerBkClr", clrColor.name());
        //刻度尺边框颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRulerBkFram(clrColor);
        set_ini_para("m_strRulerBkFramClr", clrColor.name());
        //刻度尺字体和刻度线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRulerText(clrColor);
        set_ini_para("m_strRulerTextClr", clrColor.name());
        //完成加工曲线颜色
        clrColor = QColor("#aa557f");
        ElementBase::SetClrFinishProcess(clrColor);
        set_ini_para("m_strFinishProcessClr", clrColor.name());
        //模拟时曲线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrSimulateProcess(clrColor);
        set_ini_para("m_strSimulateProcessClr", clrColor.name());
        //捕捉网格节点颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrGridCatch(clrColor);
        set_ini_para("m_strGridCatchClr", clrColor.name());
        //捕捉曲线端点颜色
        clrColor = QColor("#55ff7f");
        ElementBase::SetClrDrawCatch(clrColor);
        set_ini_para("m_strDrawCatchClr", clrColor.name());
        //飞切关光线颜色
        clrColor = QColor("#ff5500");
        ElementBase::SetClrFlycutOff(clrColor);
        set_ini_para("m_strFlycutOffClr", clrColor.name());

        QVector<QString> strColorArray;
        strColorArray.resize(LAYERNUM);
        strColorArray[0] = "#bbbbbb";
        strColorArray[1] = "#55efef";
        strColorArray[2] = "#ef55ef";
        strColorArray[3] = "#00ef00";
        strColorArray[4] = "#5555ef";
        strColorArray[5] = "#efaa00";
        strColorArray[6] = "#1e90ff";
        strColorArray[7] = "#00805c";
        strColorArray[8] = "#808080";
        strColorArray[9] = "#db7698";
        strColorArray[10] = "#fa9057";
        strColorArray[11] = "#b09efa";
        strColorArray[12] = "#ead2db";
        strColorArray[13] = "#646ee6";
        strColorArray[14] = "#d5fbb4";
        strColorArray[15] = "#fa3c78";
        strColorArray[16] = "#db7627";
        strColorArray[17] = "#8873de";
        strColorArray[18] = "#75dd73";
        strColorArray[19] = "#b3a075";
        strColorArray[20] = "#c218b6";
        strColorArray[21] = "#0017a1";
        strColorArray[22] = "#a1157a";
        strColorArray[23] = "#8c496e";
        for (int i = 0; i < LAYERNUM; i++) { //12
            QString strColor = strColorArray[i];
            QString strName;
            set_ini_para("Color_" + strName.setNum(i), strColor);
            CDraw::SetCadColor(QColor(strColor), i);
        }
    }
    else if (nType == 1) {
        //引线颜色
        clrColor = QColor("#dcdcdc");
        ElementBase::SetClrLeaderLine(clrColor);
        set_ini_para("m_strLeaderLine", clrColor.name());
        //微连颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrMicro(clrColor);
        set_ini_para("m_strMicroConnectClr", clrColor.name());
        //过切颜色
        clrColor = QColor("#55aa00");
        ElementBase::SetClrOvercut(clrColor);
        set_ini_para("m_strOvercutClr", clrColor.name());
        //欠切颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrGapcut(clrColor);
        set_ini_para("m_strGapcutClr", clrColor.name());
        //未闭合边框颜色
        clrColor = QColor("#ff0000");
        ElementBase::SetClrUnCloseBorder(clrColor);
        set_ini_para("m_strUncloseClr", clrColor.name());
        //起点颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrStartPoint(clrColor);
        set_ini_para("m_strStartPointClr", clrColor.name());
        //环切线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRingCut(clrColor);
        set_ini_para("m_strRingCutClr", clrColor.name());
        //空走线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrFastMove(clrColor);
        set_ini_para("m_strFastMoveClr", clrColor.name());
        //临时线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrTemporary(clrColor);
        set_ini_para("m_strTemporaryClr", clrColor.name());
        //测量直线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrMeasureDist(clrColor);
        set_ini_para("m_strMeasureDistClr", clrColor.name());
        //测量曲线颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrMeasureCurve(clrColor);
        set_ini_para("m_strMeasureCurveClr", clrColor.name());
        //CAD工作区背景色
        clrColor = QColor("#000000");
        ElementBase::SetClrCadBk(clrColor);
        set_ini_para("m_strCadBkClr", clrColor.name());
        //CAD工作区外围颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrCadBkFram(clrColor);
        set_ini_para("m_strCadBkFramClr", clrColor.name());
        //网格颜色
        clrColor = QColor("#434343");
        ElementBase::SetClrCadGrid(clrColor);
        set_ini_para("m_strCadGridClr", clrColor.name());
        //刻度尺背景颜色
        clrColor = QColor("#000000");
        ElementBase::SetClrRulerBk(clrColor);
        set_ini_para("m_strRulerBkClr", clrColor.name());
        //刻度尺边框颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRulerBkFram(clrColor);
        set_ini_para("m_strRulerBkFramClr", clrColor.name());
        //刻度尺字体和刻度线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrRulerText(clrColor);
        set_ini_para("m_strRulerTextClr", clrColor.name());
        //完成加工曲线颜色
        clrColor = QColor("#aa557f");
        ElementBase::SetClrFinishProcess(clrColor);
        set_ini_para("m_strFinishProcessClr", clrColor.name());
        //模拟时曲线颜色
        clrColor = QColor("#ffffff");
        ElementBase::SetClrSimulateProcess(clrColor);
        set_ini_para("m_strSimulateProcessClr", clrColor.name());
        //捕捉网格节点颜色
        clrColor = QColor("#ffff7f");
        ElementBase::SetClrGridCatch(clrColor);
        set_ini_para("m_strGridCatchClr", clrColor.name());
        //捕捉曲线端点颜色
        clrColor = QColor("#55ff7f");
        ElementBase::SetClrDrawCatch(clrColor);
        set_ini_para("m_strDrawCatchClr", clrColor.name());
        //飞切关光线颜色
        clrColor = QColor("#ff5500");
        ElementBase::SetClrFlycutOff(clrColor);
        set_ini_para("m_strFlycutOffClr", clrColor.name());

        QVector<QString> strColorArray;
        strColorArray.resize(LAYERNUM);
        strColorArray[0] = "#bbbbbb";
        strColorArray[1] = "#55efef";
        strColorArray[2] = "#ef55ef";
        strColorArray[3] = "#00ef00";
        strColorArray[4] = "#5555ef";
        strColorArray[5] = "#efaa00";
        strColorArray[6] = "#1e90ff";
        strColorArray[7] = "#00805c";
        strColorArray[8] = "#808080";
        strColorArray[9] = "#db7698";
        strColorArray[10] = "#fa9057";
        strColorArray[11] = "#b09efa";
        strColorArray[12] = "#ead2db";
        strColorArray[13] = "#646ee6";
        strColorArray[14] = "#d5fbb4";
        strColorArray[15] = "#fa3c78";
        strColorArray[16] = "#db7627";
        strColorArray[17] = "#8873de";
        strColorArray[18] = "#75dd73";
        strColorArray[19] = "#b3a075";
        strColorArray[20] = "#c218b6";
        strColorArray[21] = "#0017a1";
        strColorArray[22] = "#a1157a";
        strColorArray[23] = "#8c496e";
        for (int i = 0; i < LAYERNUM; i++) { //12
            QString strColor = strColorArray[i];
            QString strName;
            set_ini_para("Color_" + strName.setNum(i), strColor);
            CDraw::SetCadColor(QColor(strColor), i);
        }
    }
}

/*********************** 对外数据接口 ***********************/

void NestCad2D::clearDiretory(QString strPath)
{
    QDir dir(strPath);
    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    foreach(QFileInfo fileInfo, fileList) {
        QString fileName = strPath + "/" + fileInfo.fileName();

        //删除文件
        if (!QFile::remove(fileName)) {
            qDebug() << "Failed to delete file:" << fileName;
        }
    }
}

#define CMD_OBJ_SIZE	(2008)
void NestCad2D::sendCommand(int32_t cmd, const QStringList& params)
{
    unsigned char buffer[CMD_OBJ_SIZE];
    memset(buffer, 0, sizeof(buffer));
    uint64_t shift = 0;
    memcpy(buffer + shift, &cmd, sizeof(cmd));
    shift += sizeof(cmd);
    unsigned char* wstrAddr = nullptr;
    uint64_t wstrLength = 0;
    for (const auto& wstr : params)
    {
        if (shift >= CMD_OBJ_SIZE) break;
        wstrLength = wstr.size() * 2 + 1;
        wstrAddr = new unsigned char[wstrLength];
        *wstrAddr = wstr.size() * 2;
        QChar qchr = 0;
        for (int i = 0; i < wstr.size(); i++)
        {
            qchr = wstr[i];
            memcpy(wstrAddr + 1 + i * 2, &qchr, sizeof(wchar_t));
        }
        memcpy(buffer + shift, wstrAddr, wstrLength);
        shift += wstrLength;
        delete[] wstrAddr;
    }
    CurveOptm cvoptm;
    cvoptm.ISendCmd((uint64_t)buffer);
}

void NestCad2D::createData()
{
    //获取库地址
    QList<CDraw*> tSelList;
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
        if (pDraw->isSelected()) {
            tSelList.append(pDraw);
        }
    }

    if (tSelList.empty())
    {
        LOG_WARNING("No selected items found in nest createData, using all DrawList");
        tSelList = _sources.value(m_strCurSelCadId)->m_DrawList;
    }

    //生成加工数据
    CurveOptm cvoptm;
    cvoptm.ICreateData(tSelList, false);

    //模拟进度条
    uint64_t progress = 0;
    while (true)
    {
        progress = cvoptm.ICreateDataProgress();
        if (progress <= 100)
        {
            //显示进度条
        }
        else
        {
            break;
        }
        QThread::msleep(10);
    }
}

void NestCad2D::saveData()
{
    QList<CDraw*> tSelList;
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
        if (pDraw->isSelected()) {
            tSelList.append(pDraw);
        }
    }

    if (tSelList.empty())
    {
        tSelList = _sources.value(m_strCurSelCadId)->m_DrawList;
    }

    CurveOptm cvoptm;
    cvoptm.ISaveFile(L"System\\AutoSave.nsln", tSelList);
}

void NestCad2D::auto_save_file()
{
    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    QString strProjectPath = try_get_ini_para("m_strProjectAutoPath", "").toString();
    //检查目录下是否有名称冲突

    _sources.value(m_strCurSelCadId)->WriteDataFile(strProjectPath + strCurFileName + ".yzt");
    //show_info_mesgbox(tr("保存文件")+strCurFileName+".yzt", tr("文件保存完成，再次打开程序时会自动加载"));
}

void NestCad2D::auto_read_file()
{
    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    QString strProjectPath = try_get_ini_para("m_strProjectAutoPath", "").toString();
    //检查目录下是否有名称冲突

    _sources.value(m_strCurSelCadId)->ReadDataFile(strProjectPath + strCurFileName + ".yzt");
}

// 鼠标操作
void NestCad2D::mousePressEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mousePressEvent(event);
}
void NestCad2D::mouseDoubleClickEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseDoubleClickEvent(event);
}
void NestCad2D::mouseMoveEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseMoveEvent(event);
}
void NestCad2D::mouseReleaseEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseReleaseEvent(event);
}
void NestCad2D::hoverMoveEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverMoveEvent(event);
}
void NestCad2D::hoverEnterEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverEnterEvent(event);
}
void NestCad2D::hoverLeaveEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverLeaveEvent(event);
}
void NestCad2D::wheelEvent(QWheelEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->wheelEvent(event);
}
//键盘操作
void NestCad2D::keyPressEvent(QKeyEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    if (event->modifiers() == Qt::ControlModifier) {
        ElementBase::SetKeyboardCtrl(1);
    }

    if (event->key() == Qt::Key_Escape) {
        _sources.value(m_strCurSelCadId)->set_cursor("default");
        handle_cmd("key##ESC");
        vlog(tr("ESC"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_A) {
        handle_cmd("key##CA");
        vlog(tr("全选"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_C) {
        handle_cmd("key##CC");
        vlog(tr("复制"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_V) {
        handle_cmd("key##CV");
        vlog(tr("粘贴"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Z) {
        handle_cmd("key##CZ");
        vlog(tr("撤销"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_X) {
        handle_cmd("key##CX");
        vlog(tr("剪切"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y) {
        handle_cmd("key##CY");
        vlog(tr("恢复"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_R) {
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(_sources.value(m_strCurSelCadId)->m_dKey_CR_RotateStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("旋转") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_CR_RotateStep, 'f', 3) + tr("度");
        vlog(str);
    }

    else if (event->key() == Qt::Key_Delete) {
        handle_cmd("key##DEL");
    }
    else if (event->key() == Qt::Key_Space) {
        handle_cmd("key##SPACE");
    }
    else if (event->key() == Qt::Key_Left) {
        _sources.value(m_strCurSelCadId)->OnKeyLeft(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向左移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_Right) {
        _sources.value(m_strCurSelCadId)->OnKeyRight(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向右移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_Up) {
        _sources.value(m_strCurSelCadId)->OnKeyUp(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向上移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_Down) {
        _sources.value(m_strCurSelCadId)->OnKeyDown(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向下移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKeyDir_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_R) {
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(_sources.value(m_strCurSelCadId)->m_dKey_R_RotateStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("旋转") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_R_RotateStep, 'f', 3) + tr("度");
        vlog(str);
    }
    else if (event->key() == Qt::Key_X) {
        _sources.value(m_strCurSelCadId)->XMirror();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("键盘-->镜像X");
        vlog(str);
    }
    else if (event->key() == Qt::Key_Y) {
        _sources.value(m_strCurSelCadId)->YMirror();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("键盘-->镜像X");
        vlog(str);
    }
    else if (event->key() == Qt::Key_W) {
        _sources.value(m_strCurSelCadId)->OnKeyUp(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向上移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_A) {
        _sources.value(m_strCurSelCadId)->OnKeyLeft(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向左移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_S) {
        _sources.value(m_strCurSelCadId)->OnKeyDown(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向下移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
    else if (event->key() == Qt::Key_D) {
        _sources.value(m_strCurSelCadId)->OnKeyRight(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("向右移动") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_WASD_MoveCurveStep, 'f', 3) + " mm";
        vlog(str);
    }
}
void NestCad2D::keyReleaseEvent(QKeyEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->keyReleaseEvent(event);

    if (event->modifiers() == Qt::ControlModifier) {
        ElementBase::SetKeyboardCtrl(1);
    }
    else {
        ElementBase::SetKeyboardCtrl(0);
    }
}
// 触摸屏操作
//单指按下
void NestCad2D::touch_pressed(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_pressed(x, y);
}
//触摸松开
void NestCad2D::touch_release(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_release(x, y);
}
//单指移动
void NestCad2D::touch_move(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_move(x, y);
}
//双指按下
void NestCad2D::touch_double_pressed() {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_double_pressed();
}
//双指移动
void NestCad2D::touch_double_move(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_double_move(x, y);
}
//双指缩放
void NestCad2D::touch_scale(double distance, double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_scale(distance, x, y);
}

ImageProviderNest* NestCad2D::get_nest_img_provider()
{
    return DataSource::get_nest_img_provider();
}

ImageProviderTemplate* NestCad2D::get_vision_img_provider()
{
    return DataSource::get_vision_img_provider();
}

void NestCad2D::addLeadEdges(QList<CDraw*>& drawings, int leadMode, bool onlyWhenHasLead)
{
    m_onlyWhenHasLead = onlyWhenHasLead;
    if (drawings.size() == 0)
    {
        return;
    }

    QList<CDraw*> tSelList;
    m_ids.clear();

    for (int i = 0; i < drawings.size(); i++)
    {
        auto pDraw = drawings[i];

        if (!pDraw->isSelected())
        {
            continue;
        }

        if (!onlyWhenHasLead || (onlyWhenHasLead && pDraw->HasLeadEdges()))
        {
            if (onlyWhenHasLead)
            {
                pDraw->ClearLeaderLine();
            }

            tSelList.append(pDraw);
            drawings[i] = nullptr;
            m_ids.push_back(i);
        }
    }

    _sources.value(m_strCurSelCadId)->ClearAllSelect();

    CurveOptm cvoptm;
    cvoptm.IAddLead(tSelList);
    m_processType = 2;
    m_smoothTimer->start();
    return;
}

void NestCad2D::_chamfer(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "auto_chamfer") {
        QString strValue = list.at(1);
        QString strStartChamfer = list.at(2);
        _sources.value(m_strCurSelCadId)->CamTech_Chamfer(strValue.toDouble(), strStartChamfer.toInt());
    }
    else if (list.at(0) == "manual_chamfer") {
        set_ini_para("m_dRectArcRadius", list.at(1));
        double tangentR = try_get_ini_para("m_dRectArcRadius", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dRectArcRadius = tangentR * DATA_UNIT;

        _operates.value(m_strCurSelCadId)->change_style("Chamfer");
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_clear_tech(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "all") {//清除选中图形的所有工艺
        int nClearTechFrame = list.at(1).toInt();
        if (nClearTechFrame == 0) {//所有图都生效
        }
        else if (nClearTechFrame == 1) {//对选中图生效
        }
    }
}

void NestCad2D::_micro_connect(QString strType)
{
    QStringList list = strType.split("##");

    if (list.at(0) == "auto_micro") {
        //修改起点至微连处
        int m_bAutoMicroChangeStart = try_get_ini_para("m_bAutoMicroChangeStart", "1").toInt();
        //微连处添加引线
        int m_bAutoMicroAddLeadLine = try_get_ini_para("m_bAutoMicroAddLeadLine", "1").toInt();
        //微连长度
        double m_bAutoMicroLen = try_get_ini_para("m_bAutoMicroLen", "10").toDouble();
        //微连类型
        int m_nMicroConnectType = try_get_ini_para("m_nMicroConnectType", "1").toInt();
        //微连数量
        int m_nAutoMicroCount = try_get_ini_para("m_nAutoMicroCount", "1").toInt();
        //微连间隔
        double m_dAutoMicroSpace = try_get_ini_para("m_dAutoMicroSpace", "10").toDouble();
        //拐角不微连
        int m_nAutoMicroCorner = try_get_ini_para("m_nAutoMicroCorner", "1").toInt();
        //最大夹角
        double m_dAutoMicroCornerMaxAngle = try_get_ini_para("m_dAutoMicroCornerMaxAngle", "10").toDouble();
        //避让长度
        double m_dAutoMicroCornerAvoidLen = try_get_ini_para("m_dAutoMicroCornerAvoidLen", "10").toDouble();
        //零件内轮廓应用范围-小
        int m_nEnableInsideSmall = try_get_ini_para("m_nEnableInsideSmall", "1").toInt();
        //零件内轮廓应用范围-中
        int m_nEnableInsideMiddle = try_get_ini_para("m_nEnableInsideMiddle", "1").toInt();
        //零件内轮廓应用范围-大
        int m_nEnableInsideLarge = try_get_ini_para("m_nEnableInsideLarge", "1").toInt();
        //零件外轮廓应用范围-小
        int m_nEnableOutsideSmall = try_get_ini_para("m_nEnableOutsideSmall", "1").toInt();
        //零件外轮廓应用范围-中
        int m_nEnableOutsideMiddle = try_get_ini_para("m_nEnableOutsideMiddle", "1").toInt();
        //零件外轮廓应用范围-大
        int m_nEnableOutsideLarge = try_get_ini_para("m_nEnableOutsideLarge", "1").toInt();
        //小轮廓最大宽度
        double m_dMicroSmallMaxWidth = try_get_ini_para("m_dMicroSmallMaxWidth", "10").toDouble();
        //小轮廓最大高度
        double m_dMicroSmallMaxHeight = try_get_ini_para("m_dMicroSmallMaxHeight", "10").toDouble();
        //大轮廓最小宽度
        double m_dMicroLargeMinWidth = try_get_ini_para("m_dMicroLargeMinWidth", "10").toDouble();
        //大轮廓最小高度
        double m_dMicroLargeMinHeight = try_get_ini_para("m_dMicroLargeMinHeight", "10").toDouble();
        Micro microSetting;
        microSetting.microNums = m_nAutoMicroCount;
        microSetting.spanLength = m_dAutoMicroSpace;
        if (m_nMicroConnectType == 1)
        {
            microSetting.microNums = 0;
        }
        else if (m_nMicroConnectType == 2)
        {
            microSetting.microNums = UINT64_MAX;
        }
        microSetting.microToStart = m_bAutoMicroChangeStart;
        microSetting.addLead = m_bAutoMicroAddLeadLine;
        microSetting.microLength = m_bAutoMicroLen;
        microSetting.cornerAngle = m_dAutoMicroCornerMaxAngle;
        microSetting.cornerLength = m_dAutoMicroCornerAvoidLen;
        if (m_nAutoMicroCorner == 0) microSetting.cornerAngle = 0;
        microSetting.smallHeight = m_dMicroSmallMaxHeight;
        microSetting.smallLength = m_dMicroSmallMaxWidth;
        microSetting.bigHeight = m_dMicroLargeMinHeight;
        microSetting.bigLength = m_dMicroLargeMinWidth;
        microSetting.innerSmall = m_nEnableInsideSmall;
        microSetting.innerMid = m_nEnableInsideMiddle;
        microSetting.innerBig = m_nEnableInsideLarge;
        microSetting.frameSmall = m_nEnableOutsideSmall;
        microSetting.frameMid = m_nEnableOutsideMiddle;
        microSetting.frameBig = m_nEnableOutsideLarge;

        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw->isSelected()) {
                tSelList.append(pDraw);
            }
            else {
                m_tDrawList.append(pDraw);
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();

        //判断内外膜
        ContourHierarchy contourHierarchy;
        contourHierarchy.sort(tSelList);

        //添加微连
        CurveOptm cvoptm;
        cvoptm.IAddMicroSetting(&microSetting);
        cvoptm.IAddMicro(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = 3;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "manual_micro") {
    }
    else if (list.at(0) == "close_micro") {
    }
    else if (list.at(0) == "set_line_color") {//设置引线颜色
        ElementBase::SetClrMicro(QColor(list.at(1)));
    }
    /*
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    */
}

void NestCad2D::_text(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "textToGroup") {//TextPart.qml 文字转曲线
        _sources.value(m_strCurSelCadId)->SelTextToGroup();
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
    }
    else if (list.at(0) == "set_text_by_qml") {
        QStringList textList;
        int nLen = list.count();
        for (int i = 1; i < nLen; i++) {
            textList.append(list.at(i));
        }
        _sources.value(m_strCurSelCadId)->ChangeTextInfo(textList);
    }
    else if (list.at(0) == "set_text_tmp_by_qml") {
        QStringList textList;
        int nLen = list.count();
        for (int i = 1; i < nLen; i++) {
            textList.append(list.at(i));
        }
        _sources.value(m_strCurSelCadId)->ChangeTextTmpInfo(textList);
    }
    else if (list.at(0) == "update_text_info") {
        _sources.value(m_strCurSelCadId)->UpdateTextInfo();
    }
    else if (list.at(0) == "update_text_tmp_info") {
        _sources.value(m_strCurSelCadId)->UpdateTextTmpInfo();
    }
    else if (list.at(0) == "delete_text_tmp") {
        DataSource::DeleteClipList();
        emit m_trans->qml_FinishDraw();
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_show(QString strType)
{
    QStringList list = strType.split("##");

    if (list.at(0) == "show_start") {//显示起点
        ElementBase::SetShowStart(list.at(1).toShort());
    }
    else if (list.at(0) == "show_node") {//显示节点
        ElementBase::SetShowNode(list.at(1).toShort());
    }
    else if (list.at(0) == "show_num") {//显示序号
        ElementBase::SetShowNum(list.at(1).toShort());
    }
    else if (list.at(0) == "show_piece_num") {//显示零件、群组内序号
        ElementBase::SetShowPieceNum(list.at(1).toShort());
    }
    else if (list.at(0) == "show_curve_num") {//显示零件、群组内序号
        ElementBase::SetShowCurveNum(list.at(1).toShort());
    }
    else if (list.at(0) == "show_curve_path") {//显示加工路径
        ElementBase::SetShowCurvePath(list.at(1).toShort());
    }
    else if (list.at(0) == "show_jump_path") {//显示空走路径
        CDraw::SetShowJumpPath(list.at(1).toShort());
    }
    else if (list.at(0) == "show_rect") {//显示外框
        ElementBase::SetShowRect(list.at(1).toShort());
    }
    else if (list.at(0) == "show_unclosed") {//显示非闭合
        ElementBase::SetShowNoClose(list.at(1).toShort());
    }
    else if (list.at(0) == "show_piece") {//显示零件外观
        ElementBase::SetShowPiece(list.at(1).toShort());
    }
    else if (list.at(0) == "show_glue_point") {//显示喷胶点
        ElementBase::SetShowEquidisPoint(list.at(1).toShort());
    }
    else if (list.at(0) == "show_equidis_point") {//显示等距点
        ElementBase::SetShowEquidisPoint(list.at(1).toShort());
    }
    else if (list.at(0) == "set_unclose_color") {
        ElementBase::SetClrUnCloseBorder(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_startpoint_color") {
        ElementBase::SetClrStartPoint(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_fastmove_color") {
        ElementBase::SetClrFastMove(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_temporary_color") {
        ElementBase::SetClrTemporary(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_messdist_color") {
        ElementBase::SetClrMeasureDist(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_messcurve_color") {
        ElementBase::SetClrMeasureCurve(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_cadbk_color") {
        ElementBase::SetClrCadBk(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_cadbkfram_color") {
        ElementBase::SetClrCadBkFram(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_rulerbkfram_color") {
        ElementBase::SetClrRulerBkFram(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_cadgrid_color") {
        ElementBase::SetClrCadGrid(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_rulerbk_color") {
        ElementBase::SetClrRulerBk(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_rulertext_color") {
        ElementBase::SetClrRulerText(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_grid_catch_color") {
        ElementBase::SetClrGridCatch(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_draw_catch_color") {
        ElementBase::SetClrDrawCatch(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_axisline_color") {
        ElementBase::SetClrAxisLine(QColor(list.at(1)));
    }

    m_trans->qml_fresh_parameter();
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_sort(QString strType)
{
    auto& shapes = _sources.value(m_strCurSelCadId)->m_DrawList;
    if (shapes.size() == 0)
    {
        return;
    }
    if (strType == "manual") {
        int tViewType = VIEWTYPE_ORDER;
        _sources.value(m_strCurSelCadId)->SetViewType(tViewType);
        return;
    }
    ParametersOfSort parameters;

    int iUseHierarchy = try_get_ini_para("m_bUseHierarchy", "0").toInt();
    parameters.bUseHierarchy = (iUseHierarchy == 1);

    int nDisableChangeCutDir = try_get_ini_para("m_nDisableChangeCutDir", "0").toInt();
    parameters.nDisableChangeCutDir = nDisableChangeCutDir;

    if (strType == "smart") {
        //使能零件间排序
        int nEnablePieceOutsideSort = try_get_ini_para("m_nEnablePieceOutsideSort", "0").toInt();
        //零件间排序类型 0.栅格排序 1.局部空移最短路径 2.小图优先 3.从内到外 4.从左到右 5.从右到左 6.从上到下
        //7.从下到上  8.顺时针  9.逆时针
        int nPieceOutsideSortType = try_get_ini_para("m_nPieceOutsideSortType", "0").toInt();
        //使能零件内排序
        int nEnablePieceInsideSort = try_get_ini_para("m_nEnablePieceInsideSort", "0").toInt();
        //零件内排序类型 0.局部空移最短路径 1.小图优先 2.从内到外 3.从左到右 4.从右到左 5.从上到下
        //7.从下到上  8.顺时针  9.逆时针
        int nPieceInsideSortType = try_get_ini_para("m_nPieceInsideSortType", "0").toInt();
        //禁止改变切割方向 0.不禁止  1.禁止
        int nDisableChangeCutDir = try_get_ini_para("m_nDisableChangeCutDir", "0").toInt();
        //使能优化起点 -针对外轮廓
        int nSmartSortOutsideFrame = try_get_ini_para("m_nSmartSortOutsideFrame", "0").toInt();
        //使能优化起点 -针对内轮廓
        int nSmartSortInsideFrame = try_get_ini_para("m_nSmartSortInsideFrame", "0").toInt();
        //栅格排序参数 划分方向 0.水平 1.垂直
        int nGridSortDir = try_get_ini_para("m_nGridSortDir", "0").toInt();
        //栅格排序参数 区域间距
        double dGridSortZoneSize = try_get_ini_para("m_dGridSortZoneSize", "0").toDouble();
        //栅格排序参数 路径类型 0.迂回 1.Z字型
        int nGridSortRouteStyle = try_get_ini_para("m_nGridSortRouteStyle", "0").toInt();
        //栅格排序参数 间隔切割
        int nEnableIntervalCut = try_get_ini_para("m_nEnableIntervalCut", "0").toInt();

        parameters.nEnablePieceOutsideSort = nEnablePieceOutsideSort;
        parameters.nPieceOutsideSortType = nPieceOutsideSortType;
        parameters.nEnablePieceInsideSort = nEnablePieceInsideSort;
        parameters.nPieceInsideSortType = nPieceInsideSortType;
        parameters.nDisableChangeCutDir = nDisableChangeCutDir;
        parameters.nSmartSortOutsideFrame = nSmartSortOutsideFrame;
        parameters.nSmartSortInsideFrame = nSmartSortInsideFrame;
        parameters.nGridSortDir = nGridSortDir;
        parameters.dGridSortZoneSize = dGridSortZoneSize;
        parameters.nGridSortRouteStyle = nGridSortRouteStyle;
        parameters.nEnableIntervalCut = nEnableIntervalCut;
    }

    std::string sortMethod = strType.toStdString();
    sort(shapes, parameters, sortMethod);
    m_processType = 7;
    m_smoothTimer->start();

    //    _sources.value(m_strCurSelCadId)->update();
    //    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_leader_line(QString strType)
{
    QStringList list = strType.split("##");
    uint8_t addLeadCmd = 0;
    if (list.at(0) == "AutoLeadLine")
    {
        auto& drawings = _sources.value(m_strCurSelCadId)->m_DrawList;

        //bit15.是否启用引线功能0-不启用 1-启用
        //bit14与bit13组合取值范围0~3分别表示，引入线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
        //bit12. 是否启用在引入线起点添加小圆孔 0.不启用 1.启用
        //bit11与bit10组合取值范围0~3分别表示：引出线类型：0.无 1.直线 2.圆弧 3.直线+圆弧
        //bit9. 因出线是否关光 0.不关光 1.关光
        //引线设置内容
        //bit8. 是否启用自动选择合适的引入位置0.不启用 1.启用
        //bit7. 0表示优先从顶点引入 1.优先从长边引入
        //bit6. 按照图形总长设定统一的位置(0~1) 0.不启用 1.启用
        //bit5. 不改变引线位置，只改变类型
        //引线选项
        //bit4. 1.仅作用于封闭图形 0.不启用该功能
        //bit3. 1.仅作用于外模图形 0.不启用该功能
        //bit2. 1.引线干涉检查 0.不启用该功能
        //bit1. 1.仅作用于内模图形 0.不启用该功能
        //bit0. 1.自动区分内外模

        uint8_t bitValue[16]{ 0 };
        unsigned short ref = 0;
        for (auto pDraw : drawings)
        {
            if (pDraw == nullptr) {
                continue;
            }

            CDraw* pCurGraphical = pDraw;//static_cast<Curve*>(pDraw);
            if (pCurGraphical->isSelected())
            {
                pCurGraphical->ClearLeaderLine();

                bitValue[15] = 1;
                bitValue[13] = list.at(1).toInt();
                bitValue[12] = list.at(5).toInt();

                auto tech = pCurGraphical->getFiberLaserTech();

                tech.m_fImportHoleRadius = 0.0;
                if (bitValue[12])
                {
                    tech.m_fImportHoleRadius = list.at(6).toDouble();
                }
                bitValue[10] = list.at(7).toInt();
                bitValue[9] = 0;
                tech.m_fImportLeadAngle = list.at(3).toDouble();
                tech.m_fImportLeadLen = list.at(2).toDouble();
                tech.m_fImportLeadRadius = list.at(4).toDouble();
                tech.m_fExportLeadAngle = list.at(9).toDouble();
                tech.m_fExportLeadLen = list.at(8).toDouble();
                tech.m_fExportLeadRadius = list.at(10).toDouble();
                tech.m_fLeadPosRate = list.at(13).toDouble();
                bitValue[8] = 1;

                if (list.at(11).toInt() == 0)
                {
                    bitValue[7] = 0;
                }
                else if (list.at(11).toInt() == 1)
                {
                    bitValue[7] = 1;
                }
                else if (list.at(11).toInt() == 2)
                {
                    bitValue[6] = 1;
                }
                else if (list.at(11).toInt() == 3)
                {
                    bitValue[5] = 1;
                }
                bitValue[4] = list.at(14).toInt();
                bitValue[3] = 1;
                bitValue[1] = 1;
                if (list.at(16).toInt() == 1)
                {
                    bitValue[1] = 0;
                }
                else if (list.at(16).toInt() == 2)
                {
                    bitValue[3] = 0;
                }
                if (list.at(17).toInt() == 0) {//自动区分内外模
                    bitValue[0] = 0;
                }
                else {
                    bitValue[0] = 1;
                }
                if (list.at(15).toInt() == 0) {//干涉检查
                    bitValue[2] = 0;
                }
                else {
                    bitValue[2] = 1;
                }

                tech.m_sBitLeadLineFunc = 0;
                pCurGraphical->setShortValue("m_sBitLeadLineFunc", 0, 0);
                ref = 1;
                for (size_t j = 0; j < sizeof(bitValue); ++j)
                {
                    if (j != 10 && j != 11 && j != 13 && j != 14)
                    {
                        if (bitValue[j] == 1)
                        {
                            //pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc |= ref;
                            pCurGraphical->setShortValue("m_sBitLeadLineFunc", ref, 1);
                        }
                    }
                    if (j == 10)
                    {
                        if (bitValue[j] == 1)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 1);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 0);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 10, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 11, 0);
                        }
                        else if (bitValue[j] == 2)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 0);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 10, 0);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 11, 1);
                        }
                        else if (bitValue[j] == 3)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 1);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 10, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 11, 1);
                        }
                    }
                    if (j == 13)
                    {
                        if (bitValue[j] == 1)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 1);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 0);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 13, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 14, 0);
                        }
                        else if (bitValue[j] == 2)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 0);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 13, 0);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 14, 1);
                        }
                        else if (bitValue[j] == 3)
                        {
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 1);
                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 13, 1);
                            //                                setBitValue(pCurGraphical->m_FiberLaserTech.m_sBitLeadLineFunc, 14, 1);
                        }
                    }
                    ref <<= 1;
                }

                pCurGraphical->setFiberLaserTech(tech);
            }
        }
        addLeadCmd = 1;
    }
    else if (list.at(0) == "check_leader_line") {//检查引线干涉
    }
    else if (list.at(0) == "disable_leader_line") {//清除引线
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw == nullptr) {
                continue;
            }
            pDraw->ClearLeaderLine();
        }
    }
    else if (list.at(0) == "cut_inside") {//阴切
        emit m_trans->qml_FinishDraw();
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->isSelected()) {
                //                ((Curve*)pDraw)->m_FiberLaserTech.m_cLeaderLineDir = 0b01;
                pDraw->setCharValue("m_cLeaderLineDir", 0x01, 0);
            }
        }
        addLeadCmd = 2;
    }
    else if (list.at(0) == "cut_outside") {//阳切
        emit m_trans->qml_FinishDraw();
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->isSelected()) {
                //                ((Curve*)pDraw)->m_FiberLaserTech.m_cLeaderLineDir = 0b11;
                pDraw->setCharValue("m_cLeaderLineDir", 0x03, 0);
            }
        }
        addLeadCmd = 2;
    }
    else if (list.at(0) == "set_line_color") {//设置引线颜色
        ElementBase::SetClrLeaderLine(QColor(list.at(1)));
    }

    if (addLeadCmd)
    {
        auto& drawings = _sources.value(m_strCurSelCadId)->m_DrawList;
        addLeadEdges(drawings, addLeadCmd);
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
    }

    //_sources.value(m_strCurSelCadId)->update();
    //_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_align(QString strType)
{
    int nOrigin = _sources.value(m_strCurSelCadId)->m_nOrigin;

    if (strType == "menuBtnAlignLeft") {//左对齐
        if (nOrigin == 0 || nOrigin == 3) {
            _sources.value(m_strCurSelCadId)->ArrangeXmin();
        }
        else {
            _sources.value(m_strCurSelCadId)->ArrangeXmax();
        }
    }
    else if (strType == "menuBtnAlignRight") {
        if (nOrigin == 0 || nOrigin == 3) {
            _sources.value(m_strCurSelCadId)->ArrangeXmax();
        }
        else {
            _sources.value(m_strCurSelCadId)->ArrangeXmin();
        }
    }
    else if (strType == "menuBtnAlignHCenter") {//水平居中
        _sources.value(m_strCurSelCadId)->ArrangeYCenter();//Y方向居中对齐
    }
    else if (strType == "menuBtnAlignTop") {
        if (nOrigin == 0 || nOrigin == 1) {
            _sources.value(m_strCurSelCadId)->ArrangeYmin();
        }
        else {
            _sources.value(m_strCurSelCadId)->ArrangeYmax();
        }
    }
    else if (strType == "menuBtnAlignBottom") {
        if (nOrigin == 0 || nOrigin == 1)
            _sources.value(m_strCurSelCadId)->ArrangeYmax();
        else
            _sources.value(m_strCurSelCadId)->ArrangeYmin();
    }
    else if (strType == "menuBtnAlignVCenter") {//垂直居中
        _sources.value(m_strCurSelCadId)->ArrangeXCenter();//X方向居中对齐
    }
    else if (strType == "menuBtnAlignHVCenter") {
        _sources.value(m_strCurSelCadId)->ArrangeXCenter();//X方向居中对齐
        _sources.value(m_strCurSelCadId)->ArrangeYCenter();//Y方向居中对齐
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_mirror(QString strType)
{
    if (strType == "menuXmirror") {
        _sources.value(m_strCurSelCadId)->XMirror();
    }
    else if (strType == "menuYmirror") {
        _sources.value(m_strCurSelCadId)->YMirror();
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_rotate(QString strType)
{
    if (strType == "menuCCW") {//逆时针旋转90度
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(90);
    }
    else if (strType == "menuCW") {//顺时针旋转90度
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(-90);
    }
    else if (strType == "menuRollOver") {//旋转180度
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(180);
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_moveto(QString strType)
{
    int nOrigin = _sources.value(m_strCurSelCadId)->m_nOrigin;

    if (strType == "menuMoveToRT") {//移动到右上角
        if (nOrigin == 0)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmax();
        else if (nOrigin == 1) {
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
        }
        else if (nOrigin == 2)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmin();
        else if (nOrigin == 3)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmax();
    }
    else if (strType == "menuMoveToRB") {//移动到右下角
        if (nOrigin == 0)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmax();
        else if (nOrigin == 1)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmin();
        else if (nOrigin == 2)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
        else if (nOrigin == 3)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmax();
    }
    else if (strType == "menuMoveToLT") {//移动到左上角
        if (nOrigin == 0)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
        else if (nOrigin == 1)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmax();
        else if (nOrigin == 2)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmax();
        else if (nOrigin == 3)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmin();
    }
    else if (strType == "menuMoveToLB") {//移动到左下角
        if (nOrigin == 0)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmin();
        else if (nOrigin == 1)
            _sources.value(m_strCurSelCadId)->OnMovePageYmaxXmax();
        else if (nOrigin == 2)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmax();
        else if (nOrigin == 3)
            _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
    }
    else if (strType == "menuMoveToCen") {//移动到中心
        _sources.value(m_strCurSelCadId)->OnRbnMovetocenter();
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_size_align(QString strType)
{
    if (strType == "menuSizeAlignColumn") {//纵向等间距
        _sources.value(m_strCurSelCadId)->ArrangeSameDisY();
    }
    else if (strType == "menuSizeAlignRow") {//横向等间距
        _sources.value(m_strCurSelCadId)->ArrangeSameDisX();
    }
    else if (strType == "menuSizeAlignSameWidth") {//等宽
        _sources.value(m_strCurSelCadId)->ArrangeSameWidth();
    }
    else if (strType == "menuSizeAlignSameHeight") {//等高
        _sources.value(m_strCurSelCadId)->ArrangeSameHeight();
    }
    else if (strType == "menuSizeAlignSame") {//等尺寸
        _sources.value(m_strCurSelCadId)->ArrangeSameSize();
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_make_array(QString strType)
{
    if (strType == "rectangle") {
        vlog("矩形阵列");
        _sources.value(m_strCurSelCadId)->m_nArrayRowNum = try_get_ini_para("m_nArrayRowNum", "1").toInt();
        _sources.value(m_strCurSelCadId)->m_nArrayColumnNum = try_get_ini_para("m_nArrayColumnNum", "1").toInt();
        _sources.value(m_strCurSelCadId)->m_nArraySpaceType = try_get_ini_para("m_nArraySpaceType", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_dArrayRowSpace = try_get_ini_para("m_dArrayRowSpace", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dArrayColumnSpace = try_get_ini_para("m_dArrayColumnSpace", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dArrayRowOffset = try_get_ini_para("m_dArrayRowOffset", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dArrayColumnOffset = try_get_ini_para("m_dArrayColumnOffset", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_nArrayRowDir = try_get_ini_para("m_nArrayRowDir", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_nArrayColumnDir = try_get_ini_para("m_nArrayColumnDir", "0").toInt();

        _sources.value(m_strCurSelCadId)->make_array_rectangle(_sources.value(m_strCurSelCadId)->m_SelList);
        for (auto ptr : _sources.value(m_strCurSelCadId)->m_SelList)
        {
            _sources.value(m_strCurSelCadId)->m_DrawList.append(ptr);
        }
    }
    else if (strType == "full") {
        vlog("布满阵列");
        _sources.value(m_strCurSelCadId)->m_nArrayAutoGroup = try_get_ini_para("m_nArrayAutoGroup", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_nArrayDisableRotate = try_get_ini_para("m_nArrayDisableRotate", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_nArrayDelSrcCurve = try_get_ini_para("m_nArrayDelSrcCurve", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_dPanelWidth = try_get_ini_para("m_dPanelWidth", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dPanelHeight = try_get_ini_para("m_dPanelHeight", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dPieceSpace = try_get_ini_para("m_dPieceSpace", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dPanelEdgeSize = try_get_ini_para("m_dPanelEdgeSize", "1").toDouble();

        auto results = _sources.value(m_strCurSelCadId)->make_array_full(_sources.value(m_strCurSelCadId)->m_SelList);

        if (_sources.value(m_strCurSelCadId)->m_nArrayDelSrcCurve == 1)
        {
            for (auto selected : _sources.value(m_strCurSelCadId)->m_SelList)
            {
                _sources.value(m_strCurSelCadId)->m_DrawList.removeOne(selected);
            }

            for (auto selected : _sources.value(m_strCurSelCadId)->m_SelList)
            {
                delete selected;
            }
            _sources.value(m_strCurSelCadId)->m_SelList.clear();
        }

        m_ClipList.clear();

        //数据复制到剪切板，实现图形跟随鼠标移动
        for (auto ptr : results)
        {
            m_ClipList.append(ptr);
        }
        CRectEx tRect = _sources.value(m_strCurSelCadId)->CalClipRect();
        int nLen = m_ClipList.count();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = m_ClipList[i];
            pDraw->TransMove(-tRect.CenterPoint().x(), -tRect.CenterPoint().y());
        }
        _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "CopyImport");//设置为导入图形粘贴模式
    }
    _sources.value(m_strCurSelCadId)->ClearAllSelect();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_curve_optimize(QString strType)
{
    QStringList list = strType.split("##");

    if (list.at(0) == "check_interference") {//干涉检查
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->isSelected() || true) {
                tSelList.append(pDraw);
            }
        }
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();

        CurveOptm cvoptm;
        auto pointList = cvoptm.checkCross(tSelList);
        _sources.value(m_strCurSelCadId)->m_CrossPointList.clear();
        for (int i = 0; i < pointList.size(); ++i)
        {
            MPoint pt{ pointList[i].x(), pointList[i].y() };
            _sources.value(m_strCurSelCadId)->m_CrossPointList.append(pt);
        }
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "smooth") {//曲线平滑
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        double dSmoothPrecision = list.at(1).toDouble();
        double dSmoothLmtAngle = list.at(2).toDouble();
        double nPolySmoothTimes = list.at(3).toDouble();//cat算法运行次数
        //        if (nPolySmoothTimes < 1) {
        //            nPolySmoothTimes = 1;
        //        }
        //        else if (nPolySmoothTimes > 10) {
        //            nPolySmoothTimes = 10;
        //        }
        int nSmoothType = list.at(4).toInt();//0.圆弧平滑拟合 1.多线段平滑
        //禁止长直线圆弧过度 0.不禁止，长直线夹角保持过度  1.禁止
        int nDisableLongLine = list.at(5).toInt();//0.圆弧平滑拟合 1.多线段平滑
        //长直线最小长度
        double dLongLineLength = 0.0;
        if (nDisableLongLine)
        {
            dLongLineLength = list.at(6).toDouble();
            if (dLongLineLength < 1e-6) dLongLineLength = 1e-5;
        }

        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList)
        {
            if (pDraw == nullptr) {
                continue;
            }
            if (pDraw->isSelected()) {
                tSelList.append(pDraw);
            }
            else {
                m_tDrawList.append(pDraw);
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用平滑函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //曲线平滑
        CurveOptm cvoptm;
        cvoptm.ICurveSmoothingSetting(nSmoothType, dSmoothPrecision, dSmoothLmtAngle, dLongLineLength, nPolySmoothTimes);
        cvoptm.ICurveSmoothing(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = 1;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "combine") {//合并相连
        int iCombineTypeIndex = try_get_ini_para("m_nCombineFrame", "0").toInt();
        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        if (iCombineTypeIndex == 1) {//选中图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
        }
        else {//所有图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_DrawList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (true) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用合并相连函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //合并相连线
        CurveOptm cvoptm;
        cvoptm.IMergeCurveSetting(dCombineMaxDist);
        cvoptm.IMergeCurve(tSelList);
        for (const auto& curve : tSelList) delete curve;
        m_processType = 6;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "clear_micro") {//清除微小图形
        double dMicroCurveLength = list.at(1).toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                continue;
            }
            tSelList.append(pDraw);
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();

        //去除极小图形
        CurveOptm cvoptm;
        cvoptm.IRmvTinySetting(dMicroCurveLength);
        cvoptm.IRmvTiny(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = 5;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "clear_repeat") {//清除重复线
        double dClearRepeatMaxDist = list.at(1).toDouble();
        //作用范围：0.对cad所有图形生效  1.对选中图形生效
        int nClearRepeatTypeIndex = list.at(2).toInt();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        if (nClearRepeatTypeIndex == 1) {//选中图形
            if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
        }
        else {//所有图形
            if (_sources.value(m_strCurSelCadId)->m_DrawList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (true) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用合并相连函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //去除重复线
        CurveOptm cvoptm;
        cvoptm.IRmvDupSetting(dClearRepeatMaxDist);
        cvoptm.IRmvDup(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = 4;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "close_curve") {//自动闭合
        int iCombineTypeIndex = try_get_ini_para("m_nCombineFrame", "0").toInt();
        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();
        QList<CDraw*> tDrawList;
        QList<CDraw*> tSelList;
        if (iCombineTypeIndex == 1) {//选中图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    tSelList.append(pDraw);
                }
                else {
                    tDrawList.append(pDraw);
                }
            }
        }
        else {//所有图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_DrawList.count() == 0) {
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    continue;
                }
                if (true) {
                    tSelList.append(pDraw);
                }
                else {
                    tDrawList.append(pDraw);
                }
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用合并相连函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //合并相连线
        CurveOptm cvoptm;
        cvoptm.IMergeCurveSetting(dCombineMaxDist);
        cvoptm.IMergeCurve(tSelList);
        for (const auto& curve : tSelList) delete curve;
        m_processType = 6;
        m_smoothTimer->start();
    }
}

void NestCad2D::_flycut(QString strType)
{
    QStringList list = strType.split("##");

    std::shared_ptr<FlyCutParam> pParam;
    if (list.at(0) == "rect") {
        //起刀位置
        int nFlyCutRectType = try_get_ini_para("m_nFlyCutRectType", "1").toInt();
        //允许距离偏差
        double dFlyCutRectMaxOffset = try_get_ini_para("m_dFlyCutRectMaxOffset", "10").toDouble();
        //光滑连接最大距离
        double dFlyCutRectMaxDist = try_get_ini_para("m_dFlyCutRectMaxDist", "50").toDouble();
        //保留原图微连
        int nSrcImgMicroLink = try_get_ini_para("m_nSrcImgMicroLink", "0").toInt();

        pParam = std::make_shared<FlyCutRectParam>();
        auto pFlyCutRectParam = std::dynamic_pointer_cast<FlyCutRectParam>(pParam);
        if (pFlyCutRectParam)
        {
            if (0 == nFlyCutRectType)
            {
                pFlyCutRectParam->startPosition = POS_LEFT_TOP;
            }
            else if (1 == nFlyCutRectType)
            {
                pFlyCutRectParam->startPosition = POS_RIGHT_TOP;
            }
            else if (2 == nFlyCutRectType)
            {
                pFlyCutRectParam->startPosition = POS_LEFT_BOT;
            }
            else if (3 == nFlyCutRectType)
            {
                pFlyCutRectParam->startPosition = POS_RIGHT_BOT;
            }

            pFlyCutRectParam->maxParallelDist = dFlyCutRectMaxOffset * DATA_UNIT;
            pFlyCutRectParam->maxSmoothDist = dFlyCutRectMaxDist * DATA_UNIT;
            pFlyCutRectParam->keepMicroConnection = (1 == nSrcImgMicroLink);
        }
    }
    else if (list.at(0) == "circle")
    {
        //飞行连接两圆最大距离
        double dFlycutCircleMaxDist = try_get_ini_para("m_dFlycutCircleMaxDist", "1").toDouble();
        //使能圆弧先排序再飞切
        int nSortCircleBeforeFlycut = try_get_ini_para("m_nSortCircleBeforeFlycut", "10").toInt();
        //飞切圆弧排序方式
        //0.局部最短路径 1.从内到外 2.从左到右 3.从右到左 4.从上到下 5.从下到上 6.顺时针  7.逆时针
        int nFlycutCircleSortType = try_get_ini_para("m_nFlycutCircleSortType", "50").toInt();
        //是能按零件飞切
        int nFlycutPiece = try_get_ini_para("m_nFlycutPiece", "0").toInt();
        //使能模糊识别整圆
        int nFuzzyRecogniteCircle = try_get_ini_para("m_nFuzzyRecogniteCircle", "0").toInt();
        //模糊识别偏差
        double dRecogniteOffset = try_get_ini_para("m_dRecogniteOffset", "0").toDouble();
        //使能安全飞切
        int nFlycutCircleSafe = try_get_ini_para("m_nFlycutCircleSafe", "0").toInt();
        //使能保留原图微连
        int nSrcImgMicroLink = try_get_ini_para("m_nSrcImgMicroLink", "0").toInt();

        pParam = std::make_shared<FlyCutCircleParam>();

        auto pFlyCutCircleParam = std::dynamic_pointer_cast<FlyCutCircleParam>(pParam);
        if (pFlyCutCircleParam)
        {
            pFlyCutCircleParam->circleMaxDist = dFlycutCircleMaxDist * DATA_UNIT;
            pFlyCutCircleParam->bSortBeforeCut = nSortCircleBeforeFlycut == 1;

            if (0 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_MIN_DIST;
            }
            else if (1 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_IN_TO_OUT;
            }
            else if (2 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_LEFT_TO_RIGHT;
            }
            else if (3 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_RIGHT_TO_LEFT;
            }
            else if (3 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_TOP_TO_BOT;
            }
            else if (4 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_BOT_TO_TOP;
            }
            else if (5 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_CW;
            }
            else if (6 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_CCW;
            }

            pFlyCutCircleParam->bByComponent = (nFlycutPiece == 1);
            pFlyCutCircleParam->allowBreachInCircle = (nFuzzyRecogniteCircle == 1);
            pFlyCutCircleParam->circleBreachLen = dRecogniteOffset * DATA_UNIT;
            pFlyCutCircleParam->safeCut = (nFlycutCircleSafe == 1);
            pFlyCutCircleParam->keepMicroConnection = (nSrcImgMicroLink == 1);
        }
    }
    else if (list.at(0) == "clear_flycut") {
        //删除选中图形的飞切路径，重新生成直线路径
        auto clearedList = CInterface_ClearFlyCut(_sources.value(m_strCurSelCadId)->m_SelList);

        for (auto cleared : clearedList)
        {
            _sources.value(m_strCurSelCadId)->m_SelList.removeOne(cleared);
            _sources.value(m_strCurSelCadId)->m_DrawList.removeOne(cleared);
        }

        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();

        for (auto cleared : clearedList)
        {
            bool bFlyCircle = false;
            std::vector<ElementBase*> eles;

            CGroup* pGroup = nullptr;
            if (cleared->getDrawType() == DRAWTYPE_GROUP)
            {
                pGroup = (CGroup*)cleared;
                if (pGroup)
                {
                    auto items = pGroup->getGroupList();
                    for (auto pGroupItem : items)
                    {
                        if (pGroupItem->getDrawType() == DRAWTYPE_CURVE)
                        {
                            Curve* pCurve = dynamic_cast<Curve*>(pGroupItem);
                            if (!pCurve)
                            {
                                continue;
                            }

                            int nEle = pCurve->GetEleListCount();
                            if (nEle > 0)
                            {
                                auto pEle = pCurve->GetEleListNode(0);
                                if (pEle->getElementType() == ELEMENT_ARC)
                                {
                                    bFlyCircle = true;
                                }

                                for (int i = 0; i < nEle; i++)
                                {
                                    auto pEle = pCurve->GetEleListNode(i);
                                    eles.push_back(pEle);
                                }
                            }
                        }
                    }
                }
            }
            if (!pGroup)
            {
                continue;
            }

            if (bFlyCircle)
            {
                for (auto pEle : eles)
                {
                    Curve* pNewCurve = new Curve();
                    pNewCurve->append(pEle);
                    _sources.value(m_strCurSelCadId)->m_DrawList.append(pNewCurve);
                }
            }
            else
            {
                QList<CDraw*> separatedDrawList;
                QList<CDraw*> combinedDrawList;

                for (auto pEle : eles)
                {
                    Curve* pNewCurve = new Curve();
                    pNewCurve->append(pEle);
                    separatedDrawList.append(pNewCurve);
                }

                CurveOptm cvoptm;
                cvoptm.IMergeCurveSetting(dCombineMaxDist);
                cvoptm.IMergeCurve(separatedDrawList);
                for (const auto& curve : separatedDrawList) delete curve;

                uint64_t progress = 0;
                while (true)
                {
                    progress = cvoptm.IMergeCurveProgress(combinedDrawList);
                    if (progress <= 100)
                    {
                        //显示进度条
                    }
                    else
                    {
                        break;
                    }
                    QThread::msleep(10);
                }

                foreach(auto tDraw, combinedDrawList) {
                    _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);
                }
            }

            auto items = pGroup->getGroupList();
            for (auto pGroupItem : items)
            {
                if (pGroupItem->getDrawType() == DRAWTYPE_CURVE)
                {
                    Curve* pCurve = dynamic_cast<Curve*>(pGroupItem);
                    if (!pCurve)
                    {
                        continue;
                    }
                    pCurve->ClearEleList();
                }
            }

            delete pGroup;
        }

        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_flycut_off_color") {
        ElementBase::SetClrFlycutOff(QColor(list.at(1)));
    }

    m_paths.clear();
    CInterface_FlyCut(_sources.value(m_strCurSelCadId)->m_SelList, pParam, m_paths);
    m_processType = 8;
    m_smoothTimer->start();
}

void NestCad2D::_coedge(QString strType)
{
    QStringList list = strType.split("##");

    QList<CDraw*> paths;
    bool ok = false;

    if (list.at(0) == "rect") {//手动共边
        int nComEdgeStartPos = try_get_ini_para("m_nComEdgeStartPos", "0").toInt();
        int nComEdgeType = try_get_ini_para("m_nComEdgeType", "0").toInt();
        int nCoEdgeUseCutOver = try_get_ini_para("m_nCoEdgeUseCutOver", "0").toInt();
        int dCoEdgeCutOverLen = try_get_ini_para("m_dCoEdgeCutOverLen", "0").toInt();

        CoEdgeAlgo coEdgeAlgo;

        CE_StartPostion pos = CE_LEFT_TOP;
        if (0 == nComEdgeStartPos)
        {
            pos = CE_LEFT_TOP;
        }
        else if (1 == nComEdgeStartPos)
        {
            pos = CE_RIGHT_TOP;
        }
        else if (2 == nComEdgeStartPos)
        {
            pos = CE_LEFT_BOT;
        }
        else if (3 == nComEdgeStartPos)
        {
            pos = CE_RIGHT_BOT;
        }
        coEdgeAlgo.setStartPos(pos);

        CE_PATH_TYPE type = CE_STYLE_C_SNAKE;
        if (0 == nComEdgeType)
        {
            type = CE_STYLE_ORTH;
        }
        else if (1 == nComEdgeType)
        {
            type = CE_STYLE_OUT_FIRST;
        }
        else if (2 == nComEdgeType)
        {
            type = CE_STYLE_OUT_LAST;
        }
        else if (3 == nComEdgeType)
        {
            type = CE_STYLE_INDIVIDUAL_SNAKE;
        }
        else if (4 == nComEdgeType)
        {
            type = CE_STYLE_INDIVIDUAL_LADDER;
        }

        coEdgeAlgo.setPathType(type);

        coEdgeAlgo.setOverCut(nCoEdgeUseCutOver == 1);
        coEdgeAlgo.setOverCutLen(dCoEdgeCutOverLen);

        ok = coEdgeAlgo.calcCoEdge(_sources.value(m_strCurSelCadId)->m_SelList, paths);
    }
    else if (list.at(0) == "type_c") {//C型共边
        CoEdgeAlgo coEdgeAlgo;
        CE_PATH_TYPE type = CE_STYLE_C_SNAKE;
        coEdgeAlgo.setPathType(type);
        ok = coEdgeAlgo.calcCoEdge(_sources.value(m_strCurSelCadId)->m_SelList, paths);
    }

    if (ok)
    {
        for (auto ptr : _sources.value(m_strCurSelCadId)->m_SelList)
        {
            _sources.value(m_strCurSelCadId)->m_DrawList.removeOne(ptr);
        }

        _sources.value(m_strCurSelCadId)->m_SelList = paths;
        _sources.value(m_strCurSelCadId)->m_DrawList.append(paths);
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void NestCad2D::_operator_dir(QString strType)
{
    QStringList list = strType.split("##");

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    if (list.at(0) == "tran_dir") {//反向
        for (auto pDraw : selList)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (!pCurve)
            {
                continue;
            }
            bool ok = GeoUtility::reverseCurve(pCurve);
        }
    }
    else if (list.at(0) == "tran_cw") {//顺时针
        for (auto pDraw : selList)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (!pCurve)
            {
                continue;
            }
            bool ok = GeoUtility::toCW(pCurve);
        }
    }
    else if (list.at(0) == "tran_ccw") {//逆时针
        for (auto pDraw : selList)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (!pCurve)
            {
                continue;
            }
            bool ok = GeoUtility::toCCW(pCurve);
        }
    }

    //根据CDraw本身记录的工艺参数，判断反向时候是否需要重新执行封口 欠切 过切工艺
    foreach(auto pDraw, selList) {
        if (pDraw == nullptr) {
            continue;
        }

        auto tech = pDraw->getFiberLaserTech();

        if ((tech.m_cHandleJunction & 0x01) == 0x02) {//已启用缺口
        }
        else if ((tech.m_cHandleJunction & 0x01) == 0x04) {//已启用过切
        }
        else if ((tech.m_sBitMircoConnectFunc & 0x8000) == 0x8000) {//已启用微连
        }
        else if ((tech.m_sBitLeadLineFunc & 0x8000) == 0x8000) {//已启用引线
        }

        pDraw->setFiberLaserTech(tech);
    }

    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;

    m_withLeadDrawings.clear();
    m_ids.clear();
    for (auto pDraw : selList)
    {
        if (pDraw->HasLeadEdges())
        {
            m_withLeadDrawings.append(pDraw);
            int id = drawList.indexOf(pDraw);
            m_ids.push_back(id);
        }
    }

    int leadMode = 1;
    bool onlyWhenHasLead = true;
    addLeadEdges(m_withLeadDrawings, leadMode, onlyWhenHasLead);

    /*
    for (int i = 0; i < m_withLeadDrawings.size(); i++)
    {
        int id = m_ids[i];
        delete drawList[id];
        drawList[id] = m_withLeadDrawings[i];
    }
    */
    //_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    //_sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_interface_cut(QString strType)
{
    QStringList list = strType.split("##");

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;

    auto visitor = [](QList<CDraw*>& drawList, QList<CDraw*>& selList, QList<CDraw*>& results) {
        if (results.size() == selList.size())
        {
            for (int i = 0; i < results.size(); i++)
            {
                auto pOldCurve = selList[i];
                auto pNewCurve = results[i];

                int pos = drawList.indexOf(pOldCurve);
                if (pos < 0)
                {
                    continue;
                }

                drawList[pos] = pNewCurve;
            }

            selList = results;
        }
        };

    if (list.at(0) == "over_cut") {//过切
        double dOvercutLen = try_get_ini_para("m_dOvercutLen", "0").toFloat();
        int nOverCutTypeIndex = try_get_ini_para("m_nOvercutTypeIndex", "0").toInt();

        CutHealParameter parameter;
        parameter.overCutLen = dOvercutLen;
        parameter.underCutLen = -1;
        parameter.contourType = nOverCutTypeIndex;

        QList<CDraw*> results = overCut(drawList, selList, parameter);
        visitor(drawList, selList, results);
    }
    else if (list.at(0) == "gap_cut") {//缺口
        double dGapcutLen = try_get_ini_para("m_dGapcutLen", "0").toDouble();
        double nUnderCutTypeIndex = try_get_ini_para("m_nGapcutTypeIndex", "0").toDouble();

        CutHealParameter parameter;
        parameter.overCutLen = -1;
        parameter.underCutLen = dGapcutLen;
        parameter.contourType = nUnderCutTypeIndex;

        QList<CDraw*> results = underCut(drawList, selList, parameter);
        visitor(drawList, selList, results);
    }
    else if (list.at(0) == "seal_cut") {//封口
        QList<CDraw*> results = seal(selList);
        visitor(drawList, selList, results);
    }
    else if (list.at(0) == "set_overcut_color") {
        ElementBase::SetClrOvercut(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_gapcut_color") {
        ElementBase::SetClrGapcut(QColor(list.at(1)));
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_ring_cut(QString strType)
{
    QStringList list = strType.split("##");

    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    if (list.at(0) == "creat_ring_cut") {
        //环切不开光
        int nRingCutCloseLight = try_get_ini_para("m_nRingCutCloseLight", "1").toInt();
        //环切模式
        int nRingCutTypeIndex = try_get_ini_para("m_nRingCutTypeIndex", "0").toInt();
        //环切最大夹角
        float dRingCutMaxAngle = try_get_ini_para("m_dRingCutMaxAngle", "10").toFloat();
        //环切最短边长
        float dRingCutMinSide = try_get_ini_para("m_dRingCutMinSide", "10").toFloat();
        //环切外引长度
        float dRingCutLength = try_get_ini_para("m_dRingCutLenght", "10").toFloat();

        RingCutParam parameter;
        parameter.nRingCutCloseLight = nRingCutCloseLight;
        parameter.nRingCutTypeIndex = nRingCutTypeIndex;
        parameter.dRingCutMaxAngle = dRingCutMaxAngle;
        parameter.dRingCutMinSide = dRingCutMinSide;
        parameter.dRingCutLength = dRingCutLength;

        clearRingCut(selList);//生成环切前先清空环切数据

        bool ok = ringCut(drawList, selList, parameter);
    }
    else if (list.at(0) == "clear_ring_cut") {
        clearRingCut(selList);
    }
    else if (list.at(0) == "set_line_color") {//设置引线颜色
        ElementBase::SetClrRingCut(QColor(list.at(1)));
    }

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_bridge(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "set_bridge") {
        set_ini_para("m_dBridgeWidth", list.at(1));
        _sources.value(m_strCurSelCadId)->m_dBridgeWidth = list.at(1).toDouble() * DATA_UNIT;
        _operates.value(m_strCurSelCadId)->change_style("SetBridge");
    }
}

void NestCad2D::_modify(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "line_break") {
        _operates.value(m_strCurSelCadId)->change_style("SetBreakLine");
    }
    else if (list.at(0) == "point_break") {
        _operates.value(m_strCurSelCadId)->change_style("SetBreakPoint");
    }
    else if (list.at(0) == "cut_surplus") {
        _operates.value(m_strCurSelCadId)->change_style("CutSurplus");
    }
    else if (list.at(0) == "extend_curve") {
        _operates.value(m_strCurSelCadId)->change_style("ExtendCurve");
    }
}

void NestCad2D::_cool_point(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "auto_cool") {
        //最大生效角度
        double dCoolPtMaxAngle = try_get_ini_para("m_dCoolPtMaxAngle", "90").toDouble();
        //使能起点冷却 0.不冷却  1.起点冷却
        int nCoolPtStartPos = try_get_ini_para("m_nCoolPtStartPos", "0").toInt();
        //使能尖角冷却
        int nCoolPtAnglePos = try_get_ini_para("m_nCoolPtAnglePos", "0").toInt();

        auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
        bool checkLeadIn = nCoolPtStartPos == 1;
        bool checkAngle = nCoolPtAnglePos == 1;
        bool ok = BusinessUtility::coolDownAutomatically(selList, checkLeadIn, checkAngle, dCoolPtMaxAngle / 180 * M_PI);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "manual_cool") {
        _operates.value(m_strCurSelCadId)->change_style("ManualCoolPt");
    }
    else if (list.at(0) == "clear_cool") {
        auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
        BusinessUtility::clearCoolDown(selList);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
}

void NestCad2D::_location(QString strType)
{
    LOG_INFO(strType.toStdString());

    QStringList list = strType.split("##");
    if (list.at(0) == "set_location") {
        int nCoorTypeIndex = list.at(1).toInt();
        int nLocationPosType = list.at(2).toInt();
        if (nCoorTypeIndex == 0) {
            //停靠点相对模式
            double offsetx, offsety;
            CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
            QPoint stopPos = tDrawRect.GetRectPoint(nLocationPosType, _sources.value(m_strCurSelCadId)->m_nOrigin);
            MPoint curPos = _draws.value(m_strCurSelCadId)->GetCurLaserPos();
            offsetx = curPos.x() - stopPos.x();
            offsety = curPos.y() - stopPos.y();
            _sources.value(m_strCurSelCadId)->TransMoveDraw(offsetx, offsety);
            stopPos.setX(stopPos.x() + offsetx);
            stopPos.setY(stopPos.y() + offsety);
            set_ini_para("m_dStopPosX", QString("%1").arg(stopPos.x() / DATA_UNIT)); //
            set_ini_para("m_dStopPosY", QString("%1").arg(stopPos.y() / DATA_UNIT)); //
            _draws.value(m_strCurSelCadId)->m_ptStopPos = GeoUtility::toMPoint(stopPos);

            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            emit m_trans->qml_fresh_parameter();
        }
    }
    else if (list.at(0) == "set_stop_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetStopPos");
    }
    else if (list.at(0) == "set_move_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetMovePos");
    }
}

void NestCad2D::_simulate(QString strType)
{
    QStringList list = strType.split("##");
    double dPtLen = 0.5;
    if (list.at(0) == "start_simulate") {
        if (GluePoint::GetSimulateState() == 1) {
            return;
        }
        double dMaxDist = dPtLen * 2;
        double dMinDist = dPtLen * 0.1;
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        //生成模拟节点
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint(dMaxDist, dMinDist, dPointLen, &nTotalPoint);

        //启动定时器
        _sources.value(m_strCurSelCadId)->start_timer(50, nSimulateSpeedType);
    }
    else if (list.at(0) == "stop_simulate") {
        _sources.value(m_strCurSelCadId)->stop_timer();
        _sources.value(m_strCurSelCadId)->ClearGluePoint();
    }
    else if (list.at(0) == "creat_data") {
        double dMaxDist = dPtLen * 2;
        double dMinDist = dPtLen * 0.1;
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint(dMaxDist, dMinDist, dPointLen, &nTotalPoint);
    }
    else if (list.at(0) == "clear_data") {
        _sources.value(m_strCurSelCadId)->ClearGluePoint();
    }
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_select(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "select_invert") {
        _sources.value(m_strCurSelCadId)->SelectInvert();
    }
    else if (list.at(0) == "select_all") {
        _sources.value(m_strCurSelCadId)->SelectAll();
    }
    else if (list.at(0) == "select_similar") {
        _sources.value(m_strCurSelCadId)->SelectSimilar();
    }
    else if (list.at(0) == "select_unclose") {
        _sources.value(m_strCurSelCadId)->SelectUnClose();
    }
    _sources.value(m_strCurSelCadId)->update();
}

void NestCad2D::_nesting(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "add_part") {
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            _draws.value(m_strCurSelCadId)->AddNewPart(pDraw);
        }
    }
    else if (list.at(0) == "set_part_name") {
        int nPartIndex = list.at(1).toInt();
        QString strPartName = list.at(2);
        DataSource::set_part_name(nPartIndex, strPartName);
    }
    else if (list.at(0) == "set_part_total_num") {
        int nPartIndex = list.at(1).toInt();
        int nNestTotalNum = list.at(2).toInt();
        DataSource::set_part_total_num(nPartIndex, nNestTotalNum);
    }
    else if (list.at(0) == "set_part_remain_num") {
        int nPartIndex = list.at(1).toInt();
        int nNestRemainNum = list.at(2).toInt();
        DataSource::set_part_remain_num(nPartIndex, nNestRemainNum);
    }
    else if (list.at(0) == "set_part_select_std") {
        int nPartIndex = list.at(1).toInt();
        int nValue = list.at(2).toInt();
        bool bSelect = nValue == 1 ? true : false;
        DataSource::set_part_select_std(nPartIndex, bSelect);
    }
    else if (list.at(0) == "set_part_select_all") {
        DataSource::set_part_select_all();
    }
    else if (list.at(0) == "set_part_select_null") {
        DataSource::set_part_select_null();
    }
    else if (list.at(0) == "set_part_select_reverse") {
        DataSource::set_part_select_reverse();
    }
    else if (list.at(0) == "delete_select_part") {
        DataSource::delete_select_part();
        _draws.value(m_strCurSelCadId)->updateQmlPartPage();
    }
    else if (list.at(0) == "delete_all_part") {
        DataSource::delete_all_part();
        _draws.value(m_strCurSelCadId)->updateQmlPartPage();
    }
    else if (list.at(0) == "start_part_nest") {
    }

    else if (list.at(0) == "add_board") {
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            _draws.value(m_strCurSelCadId)->AddNewBoard(pDraw);
        }
    }
    else if (list.at(0) == "set_board_name") {
        int nBoardIndex = list.at(1).toInt();
        QString strPartName = list.at(2);
        DataSource::set_board_name(nBoardIndex, strPartName);
    }
    else if (list.at(0) == "set_board_total_num") {
        int nBoardIndex = list.at(1).toInt();
        int nNestTotalNum = list.at(2).toInt();
        DataSource::set_board_total_num(nBoardIndex, nNestTotalNum);
    }
    else if (list.at(0) == "set_board_remain_num") {
        int nBoardIndex = list.at(1).toInt();
        int nNestRemainNum = list.at(2).toInt();
        DataSource::set_board_remain_num(nBoardIndex, nNestRemainNum);
    }
    else if (list.at(0) == "set_board_select_std") {
        int nBoardIndex = list.at(1).toInt();
        int nValue = list.at(2).toInt();
        bool bSelect = nValue == 1 ? true : false;
        DataSource::set_board_select_std(nBoardIndex, bSelect);
    }
    else if (list.at(0) == "set_board_select_all") {
        DataSource::set_board_select_all();
    }
    else if (list.at(0) == "set_board_select_null") {
        DataSource::set_board_select_null();
    }
    else if (list.at(0) == "set_board_select_reverse") {
        DataSource::set_board_select_reverse();
    }
    else if (list.at(0) == "delete_select_board") {
        DataSource::delete_select_board();
        _draws.value(m_strCurSelCadId)->updateQmlBoardPage();
    }
    else if (list.at(0) == "delete_all_board") {
        DataSource::delete_all_board();
        _draws.value(m_strCurSelCadId)->updateQmlBoardPage();
    }
    else if (list.at(0) == "start_board_nest") {
        vlog("start_board_nest");
    }

    else if (list.at(0) == "add_result") {
    }
    else if (list.at(0) == "set_result_name") {
        int nResultIndex = list.at(1).toInt();
        QString strPartName = list.at(2);
        DataSource::set_result_name(nResultIndex, strPartName);
    }
    else if (list.at(0) == "set_result_export_times") {
        int nResultIndex = list.at(1).toInt();
        int nNestTotalNum = list.at(2).toInt();
        DataSource::set_result_export_times(nResultIndex, nNestTotalNum);
    }
    else if (list.at(0) == "set_result_select_std") {
        int nResultIndex = list.at(1).toInt();
        int nValue = list.at(2).toInt();
        bool bSelect = nValue == 1 ? true : false;
        DataSource::set_result_select_std(nResultIndex, bSelect);
    }
    else if (list.at(0) == "set_result_select_all") {
        DataSource::set_result_select_all();
    }
    else if (list.at(0) == "set_result_select_null") {
        DataSource::set_result_select_null();
    }
    else if (list.at(0) == "set_result_select_reverse") {
        DataSource::set_result_select_reverse();
    }
    else if (list.at(0) == "delete_select_result") {
        DataSource::delete_select_result();
        _draws.value(m_strCurSelCadId)->updateQmlResultPage();
    }
    else if (list.at(0) == "delete_all_result") {
        DataSource::delete_all_result();
        _draws.value(m_strCurSelCadId)->updateQmlResultPage();
    }
    else if (list.at(0) == "creat_nest_result_draw") {//创建套料排样结果
        create_nest_result_draw();
    }

    else if (list.at(0) == "exit_edit") {
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameTital = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexTital = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue = "";
        m_nEnablePartEdit = 0;
        m_nEnableBoardEdit = 0;
        m_nEnableResultEdit = 0;
        m_nPartIndex = 0;
        m_nBoardIndex = 0;
        m_nNestResultIndex = 0;

        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "close_nest") {
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameTital = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexTital = "";
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue = "";
        m_nEnablePartEdit = 0;
        m_nEnableBoardEdit = 0;
        m_nEnableResultEdit = 0;
        m_nPartIndex = 0;
        m_nBoardIndex = 0;
        m_nNestResultIndex = 0;

        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->updateQmlPartPage();
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->updateQmlBoardPage();
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->updateQmlResultPage();
    }
    else if (list.at(0) == "save_edit") {
        if (m_nEnablePartEdit == 0 && m_nEnableBoardEdit == 0 && m_nEnableResultEdit == 0) {
            return;
        }
        if (m_nEnablePartEdit == 1) {
            //更新缩略图数据
            ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
            PartsLibrary* pPartsLibary = CPiece::get_parts_library();
            CDraw* pDraw = nullptr;
            //把cad内所有图形执行一次生成零件
            _sources.value(m_strCurSelCadId)->break_sel_group(0);//打散图形中所有群组
            _sources.value(m_strCurSelCadId)->break_sel_piece(0);//打散图形中所有零件
            _sources.value(m_strCurSelCadId)->SelectAll();
            _sources.value(m_strCurSelCadId)->set_sel_piece();//生成裁片
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
            int nLen = _sources.value(m_strCurSelCadId)->m_DrawList.count();
            for (int i = 0; i < nLen; i++) {
                CDraw* tDraw = _sources.value(m_strCurSelCadId)->m_DrawList[i];
                if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
                    if (i == 0) {
                        QImage img = ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->get_part_image(tDraw, 60, 60);
                        pImageNest->m_imgPartList[m_nPartIndex] = img;
                        pDraw = pPartsLibary->m_PartList[m_nPartIndex]->get_part_draw();
                        delete pDraw;
                        pPartsLibary->m_PartList[m_nPartIndex]->set_part_draw(tDraw->Clone());
                    }
                    else {
                        //增加新零件
                        _draws.value(m_strCurSelCadId)->AddNewPart(tDraw);
                    }
                }
            }
            _draws.value(m_strCurSelCadId)->updateQmlPartPage();
        }
        else if (m_nEnableBoardEdit == 1) {
            //更新缩略图数据
            ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
            BoardLibrary* pBoardLibary = CPiece::get_board_library();
            CDraw* pDraw = nullptr;
            //把cad内所有图形执行一次生成零件
            _sources.value(m_strCurSelCadId)->break_sel_group(0);//打散图形中所有群组
            _sources.value(m_strCurSelCadId)->break_sel_piece(0);//打散图形中所有零件
            _sources.value(m_strCurSelCadId)->SelectAll();
            _sources.value(m_strCurSelCadId)->set_sel_piece();//生成裁片
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
            int nLen = _sources.value(m_strCurSelCadId)->m_DrawList.count();
            for (int i = 0; i < nLen; i++) {
                CDraw* tDraw = _sources.value(m_strCurSelCadId)->m_DrawList[i];
                if (tDraw->getDrawType() == DRAWTYPE_PIECE) {
                    if (i == 0) {
                        QImage img = ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->get_part_image(tDraw, 60, 60);
                        pImageNest->m_imgBoardList[m_nPartIndex] = img;
                        pDraw = pBoardLibary->m_BoardList[m_nBoardIndex]->get_board_draw();
                        delete pDraw;
                        pBoardLibary->m_BoardList[m_nBoardIndex]->set_board_draw(tDraw->Clone());
                    }
                    else {
                        //增加新零件
                        _draws.value(m_strCurSelCadId)->AddNewBoard(tDraw);
                    }
                }
            }
            _draws.value(m_strCurSelCadId)->updateQmlBoardPage();
        }
        else if (m_nEnableResultEdit == 1) {
            ImageProviderNest* pImageNest = CDraw::get_nest_img_provider();
            NestResult* pNestResultLibrary = CPiece::get_nest_result();
            int nLen = _sources.value(m_strCurSelCadId)->m_DrawList.count();
            QList<CDraw*> tDrawList;
            for (int i = 0; i < nLen; i++) {
                tDrawList.append(_sources.value(m_strCurSelCadId)->m_DrawList[i]);
            }
            QImage img = ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->get_nest_image(tDrawList, 60, 60);
            pImageNest->m_imgResultList[m_nNestResultIndex] = img;
            pNestResultLibrary->m_NestResultList[m_nNestResultIndex]->delete_draw_list();
            pNestResultLibrary->m_NestResultList[m_nNestResultIndex]->copy_draw_list(tDrawList);
            _draws.value(m_strCurSelCadId)->updateQmlResultPage();
            tDrawList.clear();
        }
    }
    else if (list.at(0) == "send_data_process") {
        send_data_process();
    }
}

void NestCad2D::_nest_part(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "show") {
        int nPartIndex = list.at(1).toInt();
        PartsLibrary* pPartsLibary = CPiece::get_parts_library();
        PartNode* pNode = pPartsLibary->m_PartList[nPartIndex];
        m_nPartIndex = pNode->get_part_index();
        CDraw* pDraw = pNode->clone_part_draw();
        QString strNestNameTital = tr("零件名称:");
        QString strNestNameValue = pNode->get_part_name();
        QString strNestIndexTital = tr("零件编号:");
        QString strNestIndexValue = QString("%1").arg(m_nPartIndex);
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameTital = strNestNameTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue = strNestNameValue;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexTital = strNestIndexTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue = strNestIndexValue;
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();//清空CAD页面内容
        _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
        _sources.value(m_strCurSelCadId)->RemoveAllRedo();//清空回退缓存
        _sources.value(m_strCurSelCadId)->break_sel_group(0);//打散图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(0);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->init_drawView();
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->update();
        m_nEnablePartEdit = 1;
        m_nEnableBoardEdit = 0;
        m_nEnableResultEdit = 0;
    }
}

void NestCad2D::_nest_board(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "show") {
        int nBoardIndex = list.at(1).toInt();
        BoardLibrary* pBoardLibary = CPiece::get_board_library();
        BoardNode* pNode = pBoardLibary->m_BoardList[nBoardIndex];
        m_nBoardIndex = pNode->get_board_index();
        CDraw* pDraw = pNode->clone_board_draw();
        QString strNestNameTital = tr("板材名称:");
        QString strNestNameValue = pNode->get_board_name();
        QString strNestIndexTital = tr("板材编号:");
        QString strNestIndexValue = QString("%1").arg(m_nPartIndex);
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameTital = strNestNameTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue = strNestNameValue;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexTital = strNestIndexTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue = strNestIndexValue;
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();//清空CAD页面内容
        _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
        _sources.value(m_strCurSelCadId)->RemoveAllRedo();//清空回退缓存
        _sources.value(m_strCurSelCadId)->break_sel_group(0);//打算图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(0);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->init_drawView();
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->update();
        m_nEnablePartEdit = 0;
        m_nEnableBoardEdit = 1;
        m_nEnableResultEdit = 0;
    }
}

void NestCad2D::_nest_result(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "show") {
        int nResultIndex = list.at(1).toInt();
        NestResult* pNestResultLibary = CPiece::get_nest_result();
        NestResultNode* pNode = pNestResultLibary->m_NestResultList[nResultIndex];
        m_nNestResultIndex = pNode->get_result_index();
        QList<CDraw*> tDrawList;
        pNode->clone_draw_list(tDrawList);
        QString strNestNameTital = tr("排样名称:");
        QString strNestNameValue = pNode->get_result_name();
        QString strNestIndexTital = tr("排样编号:");
        QString strNestIndexValue = QString("%1").arg(m_nNestResultIndex);
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameTital = strNestNameTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestNameValue = strNestNameValue;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexTital = strNestIndexTital;
        ((NestDataDraw*)(_draws.value(m_strCurSelCadId)))->m_sNestIndexValue = strNestIndexValue;
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();//清空CAD页面内容
        foreach(auto pDraw, tDrawList) {
            _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
        }
        _sources.value(m_strCurSelCadId)->SelectAll();
        _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->RemoveAllRedo();//清空回退缓存
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->init_drawView();
        _sources.value(m_strCurSelCadId)->update();
        m_nEnablePartEdit = 0;
        m_nEnableBoardEdit = 0;
        m_nEnableResultEdit = 1;
    }
}

void NestCad2D::checkProcess()
{
    CurveOptm cvoptm;
    switch (m_processType)
    {
    case 1: m_entsPtr = cvoptm.ICurveSmoothProgress(m_tDrawList); break;//平滑
    case 2: m_entsPtr = cvoptm.IAddLeadProgress(m_tDrawList); break;//引线
    case 3: m_entsPtr = cvoptm.IAddMicroProgress(m_tDrawList); break;//微连
    case 4: m_entsPtr = cvoptm.IRmvDupProgress(m_tDrawList); break;//去除重复线
    case 5: m_entsPtr = cvoptm.IRmvTinyProgress(m_tDrawList); break;//去除极小
    case 6: m_entsPtr = cvoptm.IMergeCurveProgress(m_tDrawList); break;//合并相连线
    case 7: m_entsPtr = sortProgress(); break;//排序
    case 8: m_entsPtr = CInterface_FlyCutProgress(); break;//飞切
    default: break;
    }

    if (m_entsPtr <= 100)
    {
        //显示进度条
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number((double)m_entsPtr * 0.01));
    }
    else {
        if (m_processType == 1)
        {
            foreach(auto tDraw, m_tDrawList) {
                if (tDraw == nullptr) {
                    continue;
                }
                _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);//把未选中的图形重新加回m_DrawList
            }
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _sources.value(m_strCurSelCadId)->update();
            emit m_trans->update_function_progress(1.0);
        }
        if (m_processType == 2)
        {
            auto& drawings = _sources.value(m_strCurSelCadId)->m_DrawList;
            for (int i = 0; i < m_tDrawList.size(); i++)
            {
                auto tDraw = m_tDrawList[i];
                int origId = m_ids[i];
                drawings[origId] = tDraw;
            }

            if (!m_onlyWhenHasLead)
            {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
            }
            else
            {
                for (int i = 0; i < m_withLeadDrawings.size(); i++)
                {
                    int id = m_ids[i];
                    delete drawings[id];
                    drawings[id] = m_withLeadDrawings[i];
                }
            }
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _sources.value(m_strCurSelCadId)->update();
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType >= 3 && m_processType <= 6)
        {
            //FileData* ret = (FileData*)m_entsPtr;
            //convertData(ret, m_tDrawList);
            foreach(auto tDraw, m_tDrawList) {
                if (tDraw == nullptr) {
                    continue;
                }
                _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);//把未选中的图形重新加回m_DrawList
            }
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _sources.value(m_strCurSelCadId)->update();
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType == 7)
        {
            _sources.value(m_strCurSelCadId)->m_DrawList = getShapeList();
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType == 8)
        {
            auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
            auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;

            m_smoothTimer->stop();

            if (m_entsPtr == 101)//true
            {
                auto result = CInterface_getResult();
                if (result.size() > 0)
                {
                    _sources.value(m_strCurSelCadId)->ClearAllSelect();
                    for (auto pDraw : result)
                    {
                        pDraw->SetSelected(true);
                    }

                    selList = result;
                    auto origShapes = CInterface_getOrigShapes();

                    for (auto ptr : origShapes)
                    {
                        drawList.removeOne(ptr);
                    }

                    drawList.append(result);
                }
            }

            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            emit m_trans->update_function_progress(1.0);
        }
    }
}

void NestCad2D::setFinishSaveFile(QString strCurSelCadId, int nFinishSaveFile)
{
    set_ini_para("m_nFinishSaveFile", QString("%1").arg(nFinishSaveFile));
}

void NestCad2D::update_work_path_len(double dCurveLen)
{
    emit m_trans->update_work_path_len(dCurveLen);
}

void NestCad2D::update_fastmove_path_len(double dFastMoveLen)
{
    emit m_trans->update_fastmove_path_len(dFastMoveLen);
}

void NestCad2D::update_cur_filename(QString strCurFileName_bk)
{
    QString strName = try_get_ini_para("m_strCurFileName_bk", "").toString();
    int tIndex = strName.lastIndexOf(".");
    strName = strName.left(tIndex);
    set_ini_para("m_strCurFileName", strName);
    emit m_trans->qml_fresh_parameter();
}

void NestCad2D::layer_clearall()
{
    emit m_trans->layer_clearall();
}

void NestCad2D::layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex)
{
    emit m_trans->layer_add(nlayer, tcolor, strTechName, nTechIndex, nSort, bSelect, nVisible, tindex);
}

void NestCad2D::updata_progress_dxf(double dProcess)
{
    emit m_trans->updata_progress_dxf(dProcess);
}

void NestCad2D::set_text_by_cpp(QStringList textList)
{
    emit m_trans->set_text_by_cpp(textList);
}

void NestCad2D::set_image(QImage image)
{
    m_trans->set_image(image);
}

void NestCad2D::property_type(QString strPropertyType)
{
    emit m_trans->property_type(strPropertyType);
}

void NestCad2D::qml_edit_text()
{
    emit m_trans->qml_edit_text();
}

void NestCad2D::setStopPos(QString strCurSelCadId, QString strStopPosX, QString strStopPosY)
{
    set_ini_para("m_dStopPosX", strStopPosX); //
    set_ini_para("m_dStopPosY", strStopPosY); //
}

void NestCad2D::setMovePos(QString strCurSelCadId, QString strMovePosX, QString strMovePosY)
{
    set_ini_para("m_dMovePosX", strMovePosX); //
    set_ini_para("m_dMovePosY", strMovePosY); //
}

void NestCad2D::qml_FinishDraw()
{
    emit m_trans->qml_FinishDraw();
}

void NestCad2D::qml_fresh_parameter()
{
    emit m_trans->qml_fresh_parameter();
}

void NestCad2D::SetAlgorithmRunStd(int nStd)
{
    emit m_trans->update_date_lock(nStd);
    ElementBase::SetAlgorithmRunStd(nStd);
}

void NestCad2D::measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle)
{
    QString strInfo = tr("测量长度：") + strLength + tr("\n边长1：") + strSide1 + tr("\n边长2：") + strSide2 + tr("\n角度：") + strAngle;
    show_info_mesgbox(tr("直线测量"), strInfo);
    vlog(strInfo);
}

void NestCad2D::measure_curve_result(QString strLength)
{
    QString strInfo = tr("测量长度：") + strLength;
    show_info_mesgbox(tr("曲线测量"), strInfo);
    vlog(strInfo);
}

void NestCad2D::part_clearall()
{
    emit m_trans->part_clearall();
}

void NestCad2D::part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->part_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect, tindex);
}

void NestCad2D::part_delete(int tindex)
{
    emit m_trans->part_delete(tindex);
}

void NestCad2D::part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect)
{
    emit m_trans->part_setName(nPartIndex, nNestTotalNum, nNestRemainNum, strPartName, strSize, bSelect);
}

void NestCad2D::board_clearall()
{
    emit m_trans->board_clearall();
}

void NestCad2D::board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->board_add(nNestTotalNum, nNestRemainNum, nBoardIndex, strBoardName, strSize, bSelect, tindex);
}

void NestCad2D::board_delete(int tindex)
{
    emit m_trans->board_delete(tindex);
}

void NestCad2D::board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect)
{
    emit m_trans->board_setName(nBoardIndex, nNestTotalNum, nNestRemainNum, strBoardName, strSize, bSelect);
}

void NestCad2D::result_clearall()
{
    emit m_trans->result_clearall();
}

void NestCad2D::result_add(int nNestExportTimes, int nNestRemainNum, int nResultIndex, QString strResultName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->result_add(nNestExportTimes, nNestRemainNum, nResultIndex, strResultName, strSize, bSelect, tindex);
}

void NestCad2D::result_delete(int tindex)
{
    emit m_trans->result_delete(tindex);
}

void NestCad2D::result_setName(int nResultIndex, int nNestExportTimes, int nNestRemainNum, QString strResultName, QString strSize, bool bSelect)
{
    emit m_trans->result_setName(nResultIndex, nNestExportTimes, nNestRemainNum, strResultName, strSize, bSelect);
}

void NestCad2D::create_nest_result_draw()
{
    std::vector<DataUnit> data;

    QMap<int, CDraw*>dataMap;

    //临时显示容器
    QList<CDraw*> ruslt;

    BoardLibrary* pBoardLibrary = CPiece::get_board_library();
    int nLenBoard = pBoardLibrary->m_BoardList.count();
    auto BoardList = pBoardLibrary->m_BoardList;

    //添加板材进算法容器
    for (int i = 0; i < nLenBoard; i++) {
        CDraw* p = BoardList[i]->get_board_draw()->Clone();

        bool toCCW = true;
        int tol = 100;
        auto pData = BusinessUtility::toPoints(p, toCCW, tol);

        //新建基本元素
        DataUnit temp;
        auto clipperPoints = convertToClipperPoints(pData[0]);

        printPath(clipperPoints);
        //设置源数据之一（外轮廓）
        temp.setOutline(clipperPoints);
        temp.setIsSheet(true);

        //区分板材ID和零件ID，两者可以共用同一个容器，甚至板材和零件可
        //以相互转化，不比局限于,两者本身的数据类型是一致的
        auto id = BoardList[i]->get_board_index() + 10000;
        BoardList[i]->set_board_index(id);
        temp.setPartNumber(BoardList[i]->get_nest_total_num());
        temp.setId(id);
        data.push_back(temp);

        dataMap.insert(id, p);
    }

    PartsLibrary* pPartsLibrary = CPiece::get_parts_library();
    int nLenParts = pPartsLibrary->m_PartList.count();
    auto PartList = pPartsLibrary->m_PartList;

    for (int i = 0; i < nLenParts; i++) {
        CDraw* p = PartList[i]->get_part_draw()->Clone();

        bool toCCW = true;
        int tol = 100;
        auto pData = BusinessUtility::toPoints(p, toCCW, tol);

        DataUnit temp;
        auto clipperPoints = convertToClipperPoints(pData[0]);
        printPath(clipperPoints);
        temp.setOutline(clipperPoints);
        temp.setIsSheet(false);

        auto id = PartList[i]->get_part_index() + 1;
        PartList[i]->set_part_index(id);
        temp.setId(id);
        temp.setPartNumber(PartList[i]->get_nest_total_num());
        data.push_back(temp);

        dataMap.insert(id, p);
    }

    ConfigPara config;
    //设置间距参数
    config.setSpacing(0);
    //调用本地算法之一
    LocalNestAlg local_nest_alg(data, config);

    local_nest_alg.start();

    auto resultDatas = local_nest_alg.getResultData();

    for (ResultUnit resultdata : resultDatas)
    {
        //放置板材
        int sheetId = resultdata.getSheet().getId();
        CDraw* sheetP = dataMap[sheetId]->Clone();
        ruslt.push_back(sheetP);
        //放置零件
        for (DataUnit parts : resultdata.getParts())
        {
            int partId = parts.getId();
            for (std::vector<int64_t>vector : parts.getrVectors())
            {
                CDraw* p = dataMap[partId]->Clone();
                auto rect = p->CalcRect();
                auto centerPoint = rect.CenterPoint();
                auto angleData = CadMath::AngleToRadian(vector[2]);
                p->TransRotate(centerPoint.x(), centerPoint.y(), angleData, false);
                p->TransMove(vector[0], vector[1]);
                ruslt.append(p);
            }
        }
    }

    _draws.value(m_strCurSelCadId)->AddResultBaseDrawList(ruslt, 1);
}

// 将嵌套的 QPoint 向量转换为 Clipper2Lib::Point<int64_t> 向量
Clipper2Lib::Path64 NestCad2D::convertToClipperPoints(const std::vector<std::vector<MPoint>>& qtNestedPoints) {
    Clipper2Lib::Path64 result;
    for (const auto& innerVec : qtNestedPoints) {
        for (int i = 1; i < innerVec.size(); i++)
        {
            result.push_back(convertPoint(innerVec[i]));
        }
    }
    return result;
}

Clipper2Lib::Paths64 NestCad2D::convertToClipperPoints(const std::vector<std::vector<std::vector<MPoint> > >& qtNestedPoints)
{
    Clipper2Lib::Paths64 re;
    if (qtNestedPoints.size() != 1) { return re; }
    for (std::vector<std::vector<MPoint>>vector_Points : qtNestedPoints)
    {
        Clipper2Lib::Path64 temp;

        for (std::vector<MPoint> points : vector_Points)
        {
            for (MPoint point : points)
            {
                temp.push_back(convertPoint(point));
            }
        }

        re.push_back(temp);
    }

    return re;
}

void NestCad2D::printPath(Clipper2Lib::Path64 data)
{
    QString result = "{{";
    for (size_t i = 0; i < data.size(); ++i) {
        const Clipper2Lib::Point64& point = data[i];
        result += QString::number(point.x) + "," + QString::number(point.y);
        if (i < data.size() - 1) {
            result += "},{";
        }
    }
    result += "}}";

    wlog(result);
}

// 转换单个 QPoint 到 Clipper2Lib::Point<int64_t>
Clipper2Lib::Point64 NestCad2D::convertPoint(const MPoint& qtPoint) {
    return Clipper2Lib::Point64(static_cast<int64_t>(qtPoint.x()), static_cast<int64_t>(qtPoint.y()));
}
