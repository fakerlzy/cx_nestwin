#include "file_mge_cad_2d.h"
#include "enhanced_logging.h"

#include <qtimer.h>
#include <QStorageInfo>
#include <QDir>
#include <QCoreApplication>

#include "QmlShow/file_mge_qmlcad_2d.h"
#include <DataAlgorithm/SortAlgo.h>
#include <DataAlgorithm/CoEdgeAlgo.h>
#include <DataAlgorithm/FlyCut.h>
#include <DataAlgorithm/CutAndHealAlgo.h>
#include <DataAlgorithm/RingCutAlgo.h>
#include <DataAlgorithm/BusinessUtility.h>
#include <DataAlgorithm/PolygonBridgeAlgo.h>
#include <DataAlgorithm/curveOptimization.h>
#include <ReadFile/readfile.h>

#include <QFileDialog>
#include <QLibrary>
#include "BaseModule.h"
#include "process_cad_2d.h"

FileMgeImageProvider2d* FileMgeCad2D::image_provider = new FileMgeImageProvider2d();

LayerInfo* FileMgeCad2D::m_pLayerInfo = nullptr;


RingCutParam makeRingCutParam_file(BaseModule* pModule)
{
    LOG_INFO("");
    
    if (!pModule) {
        LOG_ERROR("pModule is null in makeRingCutParam_file");
        return RingCutParam();
    }
    
    //环切不开光
    int nRingCutCloseLight = pModule->try_get_ini_para("m_nRingCutCloseLight", "1").toInt();
    //环切模式
    int nRingCutTypeIndex = pModule->try_get_ini_para("m_nRingCutTypeIndex", "0").toInt();
    //环切最大夹角
    float dRingCutMaxAngle = pModule->try_get_ini_para("m_dRingCutMaxAngle", "10").toFloat();
    //环切最短边长
    float dRingCutMinSide = pModule->try_get_ini_para("m_dRingCutMinSide", "10").toFloat();
    //环切外引长度
    float dRingCutLength = pModule->try_get_ini_para("m_dRingCutLenght", "10").toFloat();

    RingCutParam parameter;
    parameter.nRingCutCloseLight = nRingCutCloseLight;
    parameter.nRingCutTypeIndex = nRingCutTypeIndex;
    parameter.dRingCutMaxAngle = dRingCutMaxAngle;
    parameter.dRingCutMinSide = dRingCutMinSide;
    parameter.dRingCutLength = dRingCutLength;

    return parameter;
}
FileMgeCad2D::FileMgeCad2D(QString name)
    :BaseModule(name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    // 注册QML的CAD对象，这样QML部分，直接就可以使用JHCad2D控件
    qmlRegisterType<FileMgeQmlCad2d>("YS.FileMgeCad2D", 1, 0, "YSFileMgeCad2D");
    // 注册一个文件操作对象

    m_pLayerInfo = new LayerInfo();
}

FileMgeCad2D::~FileMgeCad2D()
{
    LOG_INFO("");
    if (m_pLayerInfo != nullptr) {
        delete m_pLayerInfo;
        m_pLayerInfo = nullptr;
    }
}

void FileMgeCad2D::init()
{
    LOG_INFO("");
    for (int i = 0; i < LAYERNUM; i++) { //12
        QString strcolor;
        QString strName;
        strcolor = CDraw::GetCadColor(i).name();
        set_ini_para("Color_" + strName.setNum(i), strcolor);
    }

    QString pathProject = qApp->applicationDirPath() + "/Project";
    QFileInfo infoProject(pathProject);
    if (infoProject.exists()) {
        m_strPrjPath = pathProject + "/";
    }

    QString pathLib = qApp->applicationDirPath() + "/Libs";
    QFileInfo infoLib(pathLib);
    if (infoLib.exists()) {
        m_strLibPath = pathLib + "/";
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
    double dPageX = 1200, dPageY = 800, dPageZ = 30;
    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();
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
    m_dPageX = dPageX;
    m_dPageY = dPageY;
    m_dPageZ = dPageZ;

    //设置定时器
    m_smoothTimer = new QTimer(this);
    m_smoothTimer->setInterval(10);
    QObject::connect(m_smoothTimer, SIGNAL(timeout()),
        this, SLOT(checkProcess()));



}

void FileMgeCad2D::handle_cmd(QString cmd)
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
        image_provider->thumbnali = _sources.value(m_strCurSelCadId)->m_imgThumbnali;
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
    else if (list.at(0) == "ProcessCad2D") {
        ProcessCad2D_cmd(cmd.mid(14));
    }
    else if (list.at(0) == "showjumppath") {//显示空走路径
        CDraw::SetShowJumpPath(list.at(1).toShort());
    }
    else if (list.at(0) == "ParamMge") {
        ParamMge_cmd(cmd.mid(10));
    }
    else if (list.at(0) == "key") {
        if (list.at(1) == "DEL") {
            _sources.value(m_strCurSelCadId)->DeleteSelDraw();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        }
        else if (list.at(1) == "ESC") {
            // 选择模式
            if (DataSource::GetViewType() == VIEWTYPE_SEL) {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();

                DataSource::ClearClipList();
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
                _sources.value(m_strCurSelCadId)->m_KeySts.nLButtonTimes = 0;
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
                DataSource::ClearClipList();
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

void FileMgeCad2D::craftexpress_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    QStringList list = cmd.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in craftexpress_cmd");
        return;
    }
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

void FileMgeCad2D::Qml_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    QStringList list = cmd.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in Qml_cmd");
        return;
    }
    if (list.at(0) == "update") {
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "reload_cad_size") {
        if (m_strCurSelCadId != "") {
            _draws.value(m_strCurSelCadId)->resize(list.at(1).toDouble(), list.at(2).toDouble());
        }
    }
    else if (list.at(0) == "clear_cad_data") {
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
        QString filePath = list.at(1);
        //send_cmd("ProcessCad2D", "FileMgeCad2D##inform_hmi##" + filePath);  //会导致误弹框，暂时去掉
    }
	else if (list.at(0) == "set_open_file") {
		QString filePath = list.at(1);
		send_cmd("ProcessCad2D", "FileMgeCad2D##inform_hmi##" + filePath);
		
		// 生成缩略图
		GenerateThumbnailForFile(filePath);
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
    else if (list.at(0) == "openfile") {
        QMutexLocker locker(&_draws.value(m_strCurSelCadId)->m_paint_mutex);
        //_draws.value(m_strCurSelCadId)->m_paint_mutex.lock();
        QStringList strNameList = list.at(1).split("/");
        QString strName = strNameList[strNameList.count() - 1];
        set_ini_para("m_strCurFileName_bk", strName);
        int nImportLayerType = try_get_ini_para("m_nImportLayerType", "0").toInt();
        int nImportDefaultLayer = try_get_ini_para("m_nImportDefaultLayer", "0").toInt();
        int nImportFileType = try_get_ini_para("m_nImportFileType", "0").toInt();

        if (list.at(1).indexOf(".yzt") != -1) {
            _sources.value(m_strCurSelCadId)->ReadDataFile(list.at(1));
        }
        else {
            QString strFile = list.at(1);
            m_strCurSelCadId = list.at(2);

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

            ReadFile readfile;
            CurveOptm cvoptm;
            if (readfile.openFile(strFile.toStdWString().c_str(), true, 0.001, 0, 0.0) == 1)
            {
                LOG_ERROR(QString("Failed to open file: %1").arg(strFile).toStdString());
                return;
            }
            QList<CDraw*> convertData;
            uint64_t ret = 0;
            while (true)
            {
                ret = readfile.getFileData();
                if (ret != 0 && ret != UINT64_MAX)
                {
                    cvoptm.convertData(ret, convertData);
                }
                if (ret) break;
                QThread::msleep(100);
            }
            _sources.value(m_strCurSelCadId)->RemoveAllCadData();

            QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
            //_sources.value(m_strCurSelCadId)->source_lock("openfile");

            _sources.value(m_strCurSelCadId)->m_DrawList = convertData;

            //for(auto & pDraw:_sources.value(m_strCurSelCadId)->m_DrawList){
            //    if(pDraw->getDrawType()==DRAWTYPE_TEXT){
            //        // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理
            //    }
            //}

            if (nImportLayerType == 0) {
                foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                    pDraw->SetDrawPen(CDraw::GetCadColor(nImportDefaultLayer).name(), nImportDefaultLayer);
                }
            }
            //_sources.value(m_strCurSelCadId)->source_unlock("openfile");//lxz

        }

        //打开yzt文件模式，图形显示在原位，不移动到居中也不移动到原点处
        if (list.at(3).toInt() != 6) {
            if (nImportFileType == 2) {//让导入的图形在左下角显示
                _sources.value(m_strCurSelCadId)->SelectAll();
                _sources.value(m_strCurSelCadId)->OnMovePageYminXmin();
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
                _sources.value(m_strCurSelCadId)->init_drawView();
            }
            else {
                //让导入的图形自动显示在cad中心区域
                QPoint ptLeftTop(0, 0);
                QPoint ptRightBottom(_sources.value(m_strCurSelCadId)->m_nPageX, _sources.value(m_strCurSelCadId)->m_nPageY);
                _sources.value(m_strCurSelCadId)->m_PageRect.AddRect(CRectEx(ptLeftTop, ptRightBottom));
                QPoint pageCen = _sources.value(m_strCurSelCadId)->m_PageRect.CenterPoint();
                QPoint selCen = _sources.value(m_strCurSelCadId)->CalDrawRect().CenterPoint();
                _sources.value(m_strCurSelCadId)->TransMoveDraw(pageCen.x() - selCen.x(), pageCen.y() - selCen.y());
                _sources.value(m_strCurSelCadId)->init_drawView();
                _sources.value(m_strCurSelCadId)->updateLayerList();
            }
        }
        //_draws.value(m_strCurSelCadId)->m_paint_mutex.unlock();//lxz

       // _sources.value(m_strCurSelCadId)->update();//不需要重绘两次图形
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "sort") {//排序功能
    }
    else if (list.at(0) == "showstart") {
        ElementBase::SetShowStart(list.at(1).toShort());
    }
    else if (list.at(0) == "shownode") {//显示节点
        ElementBase::SetShowNode(list.at(1).toShort());
    }
    else if (list.at(0) == "shownum") {//显示编号
        ElementBase::SetShowNum(list.at(1).toShort());
    }
    else if (list.at(0) == "curvepath") {//显示箭头
        ElementBase::SetShowCurvePath(list.at(1).toShort());
    }
    else if (list.at(0) == "showjumppath") {//显示空走路径
        CDraw::SetShowJumpPath(list.at(1).toShort());
    }
    else if (list.at(0) == "showrect") {//显示外框
        ElementBase::SetShowRect(list.at(1).toShort());
    }
    else if (list.at(0) == "showUnclosed") {//显示非闭合
        ElementBase::SetShowNoClose(list.at(1).toShort());
    }
    else if (list.at(0) == "showGroup") {//显示裁片外观
        ElementBase::SetShowPiece(list.at(1).toShort());
    }
    else if (list.at(0) == "showGluePoint") {//显示喷胶点
        ElementBase::SetShowEquidisPoint(list.at(1).toShort());
    }
    else if (list.at(0) == "remove_cad") {
        release_qmlcad(_qmlcad_hash.value(list.at(1)), list.at(1));
    }
    else if (list.at(0) == "saveas") {//另存文件
        _sources.value(m_strCurSelCadId)->WriteFileAs();
        vlog("导出文件");
    }
    else if (list.at(0) == "savefile") {
        QVariant tvar = get_ini_para("m_strCurCadName");
        QString strCurCadName = tvar.toString();
        //_sources.value(m_strCurSelCadId)->WriteDataFile(m_strYztPath + strCurCadName + ".yzt");
    }
    else if (list.at(0) == "set_current_sel_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID
        m_strMainSelCadId = list.at(1);
        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称
        if (m_strCurSelCadId != "") {
            _qmlcad_hash.value(m_strCurSelCadId)->update_size();
        }
    }
    else if (list.at(0) == "add_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID
        m_strMainSelCadId = list.at(1);
        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称
        if (m_strCurSelCadId != "") {
            _qmlcad_hash.value(m_strCurSelCadId)->update_size();
        }
    }
    else if (list.at(0) == "import_file_cad_name") {
        m_strCurSelCadId = list.at(1);//cad页面字符串ID

        QString strCurCadName = list.at(2);//cad页面选项卡上显示的名称

        if (m_strCurSelCadId != "") {
            if(_qmlcad_hash.value(m_strCurSelCadId))
                _qmlcad_hash.value(m_strCurSelCadId)->update_size();

            QString strAddDoDir = m_strPrjPath + strCurCadName + "/AddDo";
            QString strCurCad = m_strPrjPath + strCurCadName;
            QDir cad_path(strCurCad);
            if (cad_path.exists() == false) {
                cad_path.mkdir(strCurCad);
            }

            QDir adddo_path(strAddDoDir);
            if (adddo_path.exists() == false) {
                adddo_path.mkdir(strAddDoDir);
            }

            if(_sources.value(m_strCurSelCadId))
                _sources.value(m_strCurSelCadId)->m_strAddDoDir = strAddDoDir;

            clearDiretory(strAddDoDir);

        }
    }
    else if (list.at(0) == "openfile####") {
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
        _sources.value(m_strCurSelCadId)->change_style(list.at(1));
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "draw_Text_tmp") {
        _sources.value(m_strCurSelCadId)->graph_handle("new", "Text");//创建新图元
        DataSource::ClearClipList();
        CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_DrawList.takeLast();
        DataSource::AppendClip(pDraw);
        int nCurTrueTypeIndex = try_get_ini_para("m_nCurTrueTypeIndex", "0").toInt();
        int nTrueTypeFontIndex = try_get_ini_para("m_nTrueTypeFontIndex", "0").toInt();
        int nSingleFontIndex = try_get_ini_para("m_nSingleFontIndex", "0").toInt();

        int nLen = DataSource::GetClipListCount();
        for (int i = 0; i < nLen; i++) {
            CDraw* tDraw = DataSource::GetClipNode(i);
            if (tDraw->getDrawType() == DRAWTYPE_TEXT) {
                Curve* pCurve = (Curve*)tDraw;
                ElementText* pText = (ElementText*)(pCurve->GetEleListNode(0));
                pText->m_nFontPackIndex = nCurTrueTypeIndex;
                if (nCurTrueTypeIndex == 0) {
                    pText->m_nFontIndex = nTrueTypeFontIndex;
                }
                else if (nCurTrueTypeIndex == 1) {
                    pText->m_nFontIndex = nSingleFontIndex;
                }
            }
        }
        emit m_trans->qml_edit_text_tmp();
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
    else if (list.at(0) == "breadth") {
        _draws.value(m_strCurSelCadId)->init_breadth();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "drawdatarange") {
        _sources.value(m_strCurSelCadId)->init_drawView();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "seldatarange") {
        _draws.value(m_strCurSelCadId)->init_selectView();
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "rectdatarange") {
        _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "Viewrect");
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
            _draws.value(m_strCurSelCadId)->resize(list.at(1).toDouble(), list.at(2).toDouble());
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
            _sources.value(m_strCurSelCadId)->explode_sel_draw(1);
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
        int nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_nCalcRectWithoutTech = nCalcRectWithoutTech;

        _sources.value(m_strCurSelCadId)->CalSelectRect();
        double dWidth = double(_sources.value(m_strCurSelCadId)->m_SelRect.Width()) / DATA_UNIT;
        double dHeight = double(_sources.value(m_strCurSelCadId)->m_SelRect.Height()) / DATA_UNIT;
        double dCenX = double(_sources.value(m_strCurSelCadId)->m_SelRect.CenterPoint().x()) / DATA_UNIT;
        double dCenY = double(_sources.value(m_strCurSelCadId)->m_SelRect.CenterPoint().y()) / DATA_UNIT;
        emit m_trans->set_selectsize_by_cpp(dWidth, dHeight, dCenX, dCenY, 1);
    }
    else if (list.at(0) == "size_modify") {
        CRectEx oldRc = _sources.value(m_strCurSelCadId)->CalSelectRect();
        int nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();
        _sources.value(m_strCurSelCadId)->m_nCalcRectWithoutTech = nCalcRectWithoutTech;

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
        if (nOrigin == 1) {//原点在右上角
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
            else if (nScaleOrigin == 7) {//下中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 8) {//右下
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymax;
            }
        }
        else if (nOrigin == 0) {//原点在左上角
            if (nScaleOrigin == 0) {//左上
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 2) {//右上
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 3) {//左中
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 4) {//中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 5) {//右
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 6) {//左下
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 7) {//下中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 8) {//右下
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymax;
            }
        }
        else if (nOrigin == 2) {//原点在右下角
            if (nScaleOrigin == 0) {//左上
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 2) {//右上
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymax;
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
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 7) {//下中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 8) {//右下
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymin;
            }
        }
        else if (nOrigin == 3) {//原点在左下角
            if (nScaleOrigin == 0) {//左上
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 2) {//右上
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymax;
            }
            else if (nScaleOrigin == 3) {//左中
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 4) {//中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 5) {//右
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nScaleOrigin == 6) {//左下
                nScaleCenterX = oldRc.Xmin;
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 7) {//下中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin;
            }
            else if (nScaleOrigin == 8) {//右下
                nScaleCenterX = oldRc.Xmax;
                nScaleCenterY = oldRc.Ymin;
            }
        }
        int nLen = _sources.value(m_strCurSelCadId)->m_SelList.size();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_SelList[i];
            //pDraw->TransMove(int(xoffset*1000),int(yoffset*1000));
            pDraw->TransDrag(xratio, yratio, nScaleCenterX, nScaleCenterY);
        }

        _sources.value(m_strCurSelCadId)->CalSelectRect();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_qml_new_pos") {//位置修改界面，快捷移动图形，更新位置到界面
        int nIndex = list.at(1).toInt();
        CRectEx oldRc = CRectEx(0, 0, _sources.value(m_strCurSelCadId)->m_nPageX, _sources.value(m_strCurSelCadId)->m_nPageY);
        CRectEx selRc = _sources.value(m_strCurSelCadId)->CalSelectRect();
        double nScaleCenterX = 0;
        double nScaleCenterY = 0;
        if (m_nOrigin == 1) {//原点在右上角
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
        }
        else if (m_nOrigin == 0) {//原点在左上角
            if (nIndex == 0) {//左上
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 2) {//右上
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 3) {//左中
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 4) {//中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 5) {//右
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 6) {//左下
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 7) {//下
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 8) {//右下
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
        }
        else if (m_nOrigin == 2) {//原点在右下角
            if (nIndex == 0) {//左上
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 2) {//右上
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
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
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 7) {//下
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 8) {//右下
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
        }
        else if (m_nOrigin == 3) {//原点在左下角
            if (nIndex == 0) {//左上
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 1) {//上中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 2) {//右上
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymax - selRc.Height() * 0.5;
            }
            else if (nIndex == 3) {//左中
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 4) {//中
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 5) {//右
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.CenterPoint().y();
            }
            else if (nIndex == 6) {//左下
                nScaleCenterX = oldRc.Xmin + selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 7) {//下
                nScaleCenterX = oldRc.CenterPoint().x();
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
            else if (nIndex == 8) {//右下
                nScaleCenterX = oldRc.Xmax - selRc.Width() * 0.5;
                nScaleCenterY = oldRc.Ymin + selRc.Height() * 0.5;
            }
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
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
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
        _sort("short_path");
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
    else if (list.at(0) == "send_data_process") {//发送数据给加工CAD
        send_data_process();
    }
    else if (list.at(0) == "cover_data_process") {
        cover_data_process();
    }
    else if (list.at(0) == "send_data_nest") {//发送数据给加工CAD
        send_data_nest();
    }
    else if (list.at(0) == "send_data_vision") {//发送数据给加工CAD
        send_data_vision();
    }
    else if (list.at(0) == "import_part_list") {
        import_part_list();
    }
    else if (list.at(0) == "import_board_list") {
        import_board_list();
    }
    else if (list.at(0) == "import_template_list") {
        import_template_list();
    }
	else if (list.at(0) == "graphic_selection") {
        graphic_selection();
	}
}

void FileMgeCad2D::ParamMge_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    QStringList list = cmd.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in ParamMge_cmd");
        return;
    }
    if (list.at(0) == "init_CadPage") {
        if (_sources.count() == 0) {
            LOG_WARNING("_sources is empty, cannot initialize CadPage");
            return;
        }
        init_paint_para(_sources.value(m_strCurSelCadId));
        _sources.value(m_strCurSelCadId)->update();
    }
    //    else if(list.at(0)==""){
        //    }
}

void FileMgeCad2D::ProcessCad2D_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
    QStringList list = cmd.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in ProcessCad2D_cmd");
        return;
    }
    if (list.at(0) == "saveas") {
        if (list.at(1) == "dxf") {
        }
        else if (list.at(1) == "nc") {
        }
        else if (list.at(1) == "plt") {
        }
    }
    else if (list.at(0) == "import_file_cad_name") {
        emit m_trans->open_file_input_page(3);
    }
}

/** 初始化QML端的CAD对象，分配对应的资源
 * @brief Cad2D::init_qmlcad
 * @param qmlcad
 * @param name
 */
void FileMgeCad2D::init_qmlcad(FileMgeQmlCad2d* qmlcad, QString name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    //[1] 创建配套的资源组件
    DataOperate* operate = new DataOperate(name);
    DataDraw* draw = new DataDraw(name);
    DataSource* source = new DataSource(name);
    _qmlcad_hash.insert(name, qmlcad);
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
    connect(source, &DataSource::set_cursor, qmlcad, &FileMgeQmlCad2d::set_cursor, Qt::QueuedConnection);

    connect(source, &DataSource::setFinishSaveFile, this, &FileMgeCad2D::setFinishSaveFile, Qt::QueuedConnection);
    connect(source, &DataSource::update_work_path_len, this, &FileMgeCad2D::update_work_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::update_fastmove_path_len, this, &FileMgeCad2D::update_fastmove_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::layer_clearall, this, &FileMgeCad2D::layer_clearall, Qt::QueuedConnection);
    connect(operate, &DataOperate::update_cur_filename, this, &FileMgeCad2D::update_cur_filename, Qt::QueuedConnection);
    connect(source, &DataSource::layer_add, this, &FileMgeCad2D::layer_add, Qt::QueuedConnection);
    bool connected = connect(source, &DataSource::set_algorithm_run_std, this, &FileMgeCad2D::SetAlgorithmRunStd, Qt::QueuedConnection);
    if (!connected) {
        LOG_ERROR("CRITICAL: FileMgeCad2D failed to connect set_algorithm_run_std signal!");
    }
    connect(source, &DataSource::updata_progress_dxf, this, &FileMgeCad2D::updata_progress_dxf, Qt::QueuedConnection);
    connect(source, &DataSource::set_text_by_cpp, this, &FileMgeCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(operate, &DataOperate::set_text_by_cpp, this, &FileMgeCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(source, &DataSource::set_image, this, &FileMgeCad2D::set_image, Qt::QueuedConnection);
    connect(source, &DataSource::property_type, this, &FileMgeCad2D::property_type, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_edit_text, this, &FileMgeCad2D::qml_edit_text, Qt::QueuedConnection);
    connect(operate, &DataOperate::setStopPos, this, &FileMgeCad2D::setStopPos, Qt::QueuedConnection);
    connect(operate, &DataOperate::setMovePos, this, &FileMgeCad2D::setMovePos, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_FinishDraw, this, &FileMgeCad2D::qml_FinishDraw, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_fresh_parameter, this, &FileMgeCad2D::qml_fresh_parameter, Qt::QueuedConnection);

    connect(draw, &DataDraw::template_clearall, this, &FileMgeCad2D::template_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_add, this, &FileMgeCad2D::template_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_delete, this, &FileMgeCad2D::template_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_setName, this, &FileMgeCad2D::template_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::part_clearall, this, &FileMgeCad2D::part_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_add, this, &FileMgeCad2D::part_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_delete, this, &FileMgeCad2D::part_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_setName, this, &FileMgeCad2D::part_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::board_clearall, this, &FileMgeCad2D::board_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_add, this, &FileMgeCad2D::board_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_delete, this, &FileMgeCad2D::board_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_setName, this, &FileMgeCad2D::board_setName, Qt::QueuedConnection);

    connect(operate, &DataOperate::measure_dist_result, this, &FileMgeCad2D::measure_dist_result, Qt::QueuedConnection);
    connect(operate, &DataOperate::measure_curve_result, this, &FileMgeCad2D::measure_curve_result, Qt::QueuedConnection);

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
void FileMgeCad2D::release_qmlcad(FileMgeQmlCad2d* qmlcad, QString name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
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

void FileMgeCad2D::_chamfer(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    QStringList list = strType.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in _chamfer");
        return;
    }
    if (list.at(0) == "auto_chamfer") {
        if (list.size() < 3) {
            LOG_ERROR("Insufficient parameters for auto_chamfer command");
            return;
        }
        QString strValue = list.at(1);
        QString strStartChamfer = list.at(2);
        _sources.value(m_strCurSelCadId)->CamTech_Chamfer(strValue.toDouble(), strStartChamfer.toInt());
    }
    else if (list.at(0) == "manual_chamfer") {
        if (list.size() < 2) {
            LOG_ERROR("Insufficient parameters for manual_chamfer command");
            return;
        }
        set_ini_para("m_dRectArcRadius", list.at(1));
        double tangentR = try_get_ini_para("m_dRectArcRadius", "1").toDouble();
        _sources.value(m_strCurSelCadId)->m_dRectArcRadius = tangentR * DATA_UNIT;

        _operates.value(m_strCurSelCadId)->change_style("Chamfer");
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_clear_tech(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    QStringList list = strType.split("##");
    if (list.at(0) == "all") {//清除选中图形的所有工艺
        int nClearTechFrame = list.at(1).toInt();
        if (nClearTechFrame == 0) {//所有图都生效
        }
        else if (nClearTechFrame == 1) {//对选中图生效
        }
    }
}


void FileMgeCad2D::_text(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    QStringList list = strType.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in _text");
        return;
    }
    if (list.at(0) == "textToGroup") {//TextPart.qml 文字转曲线
        _sources.value(m_strCurSelCadId)->SelTextToGroup();
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_text_by_qml") {
        QStringList textList;
        int nLen = list.count();
        if (nLen > 8) { nLen = 8; }
        for (int i = 1; i < nLen; i++) {
            textList.append(list.at(i));
        }
        int nPos = strType.indexOf(' ');
        QString strText = strType.right(strType.length() - nPos - 1);
        textList.append(strText);
        _sources.value(m_strCurSelCadId)->ChangeTextInfo(textList);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    }
    else if (list.at(0) == "set_text_tmp_by_qml") {
        QStringList textList;
        int nLen = list.count();
        if (nLen > 8) { nLen = 8; }
        for (int i = 1; i < nLen; i++) {
            textList.append(list.at(i));
        }
        int nPos = strType.indexOf(' ');
        QString strText = strType.right(strType.length() - nPos - 1);
        textList.append(strText);
        _sources.value(m_strCurSelCadId)->ChangeTextTmpInfo(textList);
        //_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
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
    //    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_show(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    QStringList list = strType.split("##");
    if (list.isEmpty()) {
        LOG_ERROR("Empty command list in _show");
        return;
    }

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
    else if (list.at(0) == "set_cadinfo_color") {
        ElementBase::SetClrCadInfo(QColor(list.at(1)));
    }
    else if (list.at(0) == "set_cad_work_frame_color") {
        ElementBase::SetClrCadWorkFrame(QColor(list.at(1)));
    }
    m_trans->qml_fresh_parameter();
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_sort(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    auto& shapes = _sources.value(m_strCurSelCadId)->m_DrawList;
    if (shapes.size() == 0)
    {
        LOG_WARNING("No shapes available for sorting");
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

    int nUnprocessedDisableSort = try_get_ini_para("m_nUnprocessedDisableSort", "1").toInt();
    parameters.nUnprocessedDisableSort = nUnprocessedDisableSort;

    int nEnableSortExtract = try_get_ini_para("m_nEnableSortExtract", "1").toInt();
    parameters.m_nEnableSortExtract = nEnableSortExtract;


    //修改起点模式 0.蛙跳修改起点 1.避障修改起点
    int nChangeStartPtType = try_get_ini_para("m_nChangeStartPtType", "0").toInt();
    parameters.m_nChangeStartPtType = nChangeStartPtType;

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

    //零件排序使能图层顺序
    int nEnableLayerPieceSort = try_get_ini_para("m_nEnableLayerPieceSort", "0").toInt();
    parameters.nEnableLayerPieceSort = nEnableLayerPieceSort;
    parameters.pLayerInfo = _sources.value(m_strCurSelCadId)->m_pLayerInfo;//图层信息包括：图层排序，所有已存在的图层编号

    vlog("执行排序-"+strType);
    std::string sortMethod = strType.toStdString();
    sort(shapes, parameters, sortMethod);
    m_processType = FILE_CAD_OP_SORT;
    m_smoothTimer->start();

    //    _sources.value(m_strCurSelCadId)->update();
    //    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void setShortValue_file(unsigned short& __src, unsigned short value, int nType)
{
    LOG_INFO(QString("value = %1, nType = %2").arg(value).arg(nType).toStdString());
    if (nType == 0) {
        __src = value;
    }
    else if (nType == 1) {
        __src |= value;
    }
    else if (nType == 2) {
        __src &= value;
    }
    else if (nType == 3) {
        __src ^= value;
    }
}

void setShortBitValue_file(unsigned short& __src, char __bit, char __val)
{
    LOG_INFO(QString("__bit = %1, __val = %2").arg(__bit).arg(__val).toStdString());
    unsigned short ref = 1;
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


void FileMgeCad2D::_align(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_mirror(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
    if (strType == "menuXmirror") {
        _sources.value(m_strCurSelCadId)->XMirror();
    }
    else if (strType == "menuYmirror") {
        _sources.value(m_strCurSelCadId)->YMirror();
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_rotate(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_moveto(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_size_align(QString strType)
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_make_array(QString strType)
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
        QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock();
        auto origSelList = _sources.value(m_strCurSelCadId)->m_SelList;
        auto inOutList = origSelList;
        _sources.value(m_strCurSelCadId)->make_array_rectangle(inOutList);

        auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;

        for (auto ptr : inOutList)
        {
            drawList.append(ptr);
        }

        for (auto ptr : drawList)
        {
            ptr->SetSelected(false);
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
       // _sources.value(m_strCurSelCadId)->source_unlock();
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
        QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock();//lxz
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

        DataSource::ClearClipList();

        //数据复制到剪切板，实现图形跟随鼠标移动
        for (auto ptr : results)
        {
            DataSource::AppendClip(ptr);
        }
        CRectEx tRect = _sources.value(m_strCurSelCadId)->CalClipRect();

        int nLen = DataSource::GetClipListCount();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = DataSource::GetClipNode(i);
            pDraw->TransMove(-tRect.CenterPoint().x(), -tRect.CenterPoint().y());
        }

        _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "CopyImport");//设置为导入图形粘贴模式
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->source_unlock();//lxz
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_curve_optimize(QString strType)
{
    QStringList list = strType.split("##");

    if (list.at(0) == "check_interference") {//干涉检查
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                LOG_WARNING("Found nullptr in DrawList during interference check");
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
                LOG_WARNING("Found nullptr in DrawList during smooth operation");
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

        m_processType = FILE_CAD_OP_SMOOTH;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "combine") {//合并相连
        int iCombineTypeIndex = try_get_ini_para("m_nCombineFrame", "0").toInt();
        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        if (iCombineTypeIndex == 1) {//选中图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
                LOG_WARNING("No selected items for combine operation");
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr) {
                    LOG_WARNING("Found nullptr in DrawList during combine operation");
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
        m_processType = FILE_CAD_OP_COMBINE;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "clear_micro") {//清除微小图形
        double dMicroCurveLength = list.at(1).toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                LOG_WARNING("Found nullptr in DrawList during tiny shape removal");
                continue;
            }
            if(pDraw->isSelected()==true && pDraw->getDrawType()!=DRAWTYPE_TEXT){
                tSelList.append(pDraw);
            }
            else{
                m_tDrawList.append(pDraw);
            }
        }
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->m_DrawList.clear();

        //去除极小图形
        CurveOptm cvoptm;
        cvoptm.IRmvTinySetting(dMicroCurveLength);
        cvoptm.IRmvTiny(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = FILE_CAD_OP_REMOVE_TINY;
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
                    LOG_WARNING("Found nullptr in DrawList during clear repeat operation");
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
                    LOG_WARNING("Found nullptr in DrawList during clear repeat all shapes operation");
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

        m_processType = FILE_CAD_OP_REMOVE_DUPLICATED;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "close_curve") {//自动闭合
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
                    LOG_WARNING("Found nullptr in DrawList during close curve operation");
                    continue;
                }
                if (pDraw->isSelected()) {
                    if(pDraw->getDrawType()==DRAWTYPE_GROUP){
                        CGroup* pGroup = (CGroup*)pDraw;
                        if(pGroup->getGroupType()==GroupType::GT_NONE){
                            tSelList.append(pDraw);
                        }
                        else{
                            m_tDrawList.append(pDraw);
                        }
                    }else{
                        tSelList.append(pDraw);
                    }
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
        m_processType = FILE_CAD_OP_COMBINE;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "simplify_nodes") {//简化节点
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr) {
                LOG_WARNING("Found nullptr in DrawList during simplify nodes operation");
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

        CurveOptm cvoptm;
        cvoptm.ISimplyfyNodes(tSelList);
        for (const auto& curve : tSelList) delete curve;

        m_processType = FILE_CAD_OP_SIMPLYFY;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "trim_piece"){//修剪零件

    }
    return;
}

void FileMgeCad2D::_flycut(QString strType)
{
    QStringList list = strType.split("##");
    if (list.size() == 0)
    {
        return;
    }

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

        double sinkingHeight = try_get_ini_para("m_dFlycutCircleSinkHeight", "0").toInt();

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
            else if (4 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_TOP_TO_BOT;
            }
            else if (5 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_BOT_TO_TOP;
            }
            else if (6 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_CW;
            }
            else if (7 == nFlycutCircleSortType)
            {
                pFlyCutCircleParam->order = C_ORDER_CCW;
            }

            pFlyCutCircleParam->bByComponent = (nFlycutPiece == 1);
            pFlyCutCircleParam->allowBreachInCircle = (nFuzzyRecogniteCircle == 1);
            pFlyCutCircleParam->circleBreachLen = dRecogniteOffset * DATA_UNIT;
            pFlyCutCircleParam->safeCut = (nFlycutCircleSafe == 1);
            pFlyCutCircleParam->keepMicroConnection = (nSrcImgMicroLink == 1);
            pFlyCutCircleParam->sinkingHeight = sinkingHeight * DATA_UNIT;
        }
    }
    else if (list.at(0) == "clear_flycut") {
        //删除选中图形的飞切路径，重新生成直线路径
        auto clearedList = CInterface_ClearFlyCut(_sources.value(m_strCurSelCadId)->m_SelList);

        for (auto cleared : clearedList)
        {
            _sources.value(m_strCurSelCadId)->m_SelList.removeOne(cleared);
        }

        QList<CDraw*> dividedShapeList;
        QList<CDraw*> emptyGroupList;

        for (auto pDraw : clearedList)
        {
            if (pDraw->getDrawType() == DRAWTYPE_GROUP)
            {
                CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);
                if (pGroup)
                {
                    auto items = pGroup->getGroupList();
                    for (auto pItem : items)
                    {
                        dividedShapeList.push_back(pItem);
                    }

                    pGroup->clearGroupList();
                    emptyGroupList.push_back(pGroup);
                }
            }
        }

        auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
        for (auto pEmptyGroup : emptyGroupList)
        {
            drawList.removeOne(pEmptyGroup);
        }

        for (auto pItem : dividedShapeList)
        {
            drawList.push_back(pItem);
        }

        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_flycut_off_color") {
        ElementBase::SetClrFlycutOff(QColor(list.at(1)));
    }

    if (list.at(0) != "clear_flycut")
    {
        QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock();//lxz
        m_paths.clear();
        CInterface_FlyCut(_sources.value(m_strCurSelCadId)->m_SelList, pParam, m_paths);
        m_processType = FILE_CAD_OP_FLY_CUT;
        //_sources.value(m_strCurSelCadId)->source_unlock();//lxz
        m_smoothTimer->start();
    }

    return;
}

void FileMgeCad2D::_coedge(QString strType)
{
    QStringList list = strType.split("##");

    QList<CDraw*> paths;
    bool ok = false;

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
    if (list.at(0) == "rect") {//手动共边
        int nComEdgeStartPos = try_get_ini_para("m_nComEdgeStartPos", "0").toInt();
        int nComEdgeType = try_get_ini_para("m_nComEdgeType", "0").toInt();
        int nCoEdgeUseCutOver = try_get_ini_para("m_nCoEdgeUseCutOver", "0").toInt();
        int nCoEdgeCutOverLen = DATA_UNIT * try_get_ini_para("m_dCoEdgeCutOverLen", "0").toInt();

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
        coEdgeAlgo.setOverCutLen(nCoEdgeCutOverLen);

        ok = coEdgeAlgo.calcCoEdge(selList, paths);
        if (ok)
        {
            for (auto pDraw : selList)
            {
                drawList.removeOne(pDraw);
            }

            selList.clear();
            selList.push_back(paths.at(0));
            drawList.push_back(paths.at(0));
        }
    }
    else if (list.at(0) == "type_c") {//C型共边
        CoEdgeAlgo coEdgeAlgo;
        CE_PATH_TYPE type = CE_STYLE_C_SNAKE;
        coEdgeAlgo.setPathType(type);
        ok = coEdgeAlgo.calcCoEdge(selList, paths);
    }
    else if (list.at(0) == "clear") {//清除共边
        CoEdgeAlgo coEdgeAlgo;

        for (auto pShape : selList)
        {
            if (coEdgeAlgo.clearCoEdge(pShape))
            {
                _sources.value(m_strCurSelCadId)->ClearAllSelect();
                drawList.removeOne(pShape);
                selList.removeOne(pShape);

                CGroup* pGroup = dynamic_cast<CGroup*>(pShape);
                if (pGroup)
                {
                    auto items = pGroup->getGroupList();
                    for (auto item : items)
                    {
                        drawList.append(item);
                    }

                    pGroup->clearGroupList();
                    pGroup->clearOrigList();

                    delete pGroup;
                    pGroup = nullptr;
                }
            }
        }
    }

    if (ok)
    {
        for (auto ptr : selList)
        {
            drawList.removeOne(ptr);
        }

        selList = paths;
        drawList.append(paths);
    }

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);

    return;
}

void FileMgeCad2D::_operator_dir(QString strType)
{
    QStringList list = strType.split("##");

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    bool techReCalculated = false;

    if (list.at(0) == "tran_dir") {//反向
        auto pSource = _sources.value(m_strCurSelCadId);
        auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
        TechParameter param = pSource->m_techParam;

        for (auto pDraw : selList)
        {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);
                if (pCurve)
                {
                    bool hasTech = BusinessUtility::hasTech(pCurve);
                    param.hasTech = hasTech;

                    techReCalculated = BusinessUtility::reverseCurveWithTech(pCurve, drawList, param);
                }
            }
            else if (pDraw->getDrawType() == DRAWTYPE_GROUP)
            {
                CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);
                if (pGroup)
                {
                    auto items = pGroup->getGroupList();
                    if (pGroup->getGroupType() == GT_BRIDGE ||
                        (items.size() == 1 && items.at(0)->getDrawType() == DRAWTYPE_CURVE))
                    {
                        for (auto pItem : items)
                        {
                            if (pItem->getDrawType() == DRAWTYPE_CURVE)
                            {
                                Curve* pCrv = dynamic_cast<Curve*>(pItem);
                                if (pCrv)
                                {
                                    techReCalculated = BusinessUtility::reverseCurveWithTech(pCrv, drawList, param);
                                }
                            }
                        }
                    }
                }
            }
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
            LOG_WARNING("Found nullptr in selList during tech parameter processing");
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
    if (!techReCalculated)
    {
        //addLeadEdges(m_withLeadDrawings, leadMode, onlyWhenHasLead);
    }

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->update();
}

void FileMgeCad2D::_interface_cut(QString strType)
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

        _sources.value(m_strCurSelCadId)->m_techParam.underOverCutParam.dOvercutLen = dOvercutLen * DATA_UNIT;
        _sources.value(m_strCurSelCadId)->m_techParam.underOverCutParam.nOvercutTypeIndex = nOverCutTypeIndex;

        CutHealParameter parameter;
        parameter.overCutLen = dOvercutLen * DATA_UNIT;
        parameter.underCutLen = -1;
        parameter.contourType = nOverCutTypeIndex;

        QList<CDraw*> results = overCut(drawList, selList, parameter);
        visitor(drawList, selList, results);
    }
    else if (list.at(0) == "gap_cut") {//缺口
        double dGapcutLen = try_get_ini_para("m_dGapcutLen", "0").toDouble();
        double nUnderCutTypeIndex = try_get_ini_para("m_nGapcutTypeIndex", "0").toDouble();

        _sources.value(m_strCurSelCadId)->m_techParam.underOverCutParam.dGapcutLen = dGapcutLen * DATA_UNIT;
        _sources.value(m_strCurSelCadId)->m_techParam.underOverCutParam.nGapcutTypeIndex = nUnderCutTypeIndex;

        CutHealParameter parameter;
        parameter.overCutLen = -1;
        parameter.underCutLen = dGapcutLen * DATA_UNIT;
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_ring_cut(QString strType)
{
    QStringList list = strType.split("##");

    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    if (list.at(0) == "creat_ring_cut") {
        RingCutParam ringCutParam = makeRingCutParam_file(this);
        _sources.value(m_strCurSelCadId)->m_techParam.ringCutParam = ringCutParam;

        clearRingCut(selList);//生成环切前先清空环切数据

        bool ok = ringCut(drawList, selList, ringCutParam);
    }
    else if (list.at(0) == "clear_ring_cut") {
        clearRingCut(selList);
    }
    else if (list.at(0) == "set_line_color") {//设置引线颜色
        ElementBase::SetClrRingCut(QColor(list.at(1)));
    }

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_bridge(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "set_bridge") {
        set_ini_para("m_dBridgeWidth", list.at(1));
        _sources.value(m_strCurSelCadId)->m_dBridgeWidth = list.at(1).toDouble() * DATA_UNIT;
        _operates.value(m_strCurSelCadId)->change_style("SetBridge");
    }
    else if (list.at(0) == "clear_bridge") {//清除桥接
        auto selList = _sources.value(m_strCurSelCadId)->m_SelList;
        if (selList.count() == 0) {
            return;
        }
        for (auto pShape : selList)
        {
            clearBridge(pShape);
        }
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }
}

void FileMgeCad2D::_modify(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "line_break") {
        _operates.value(m_strCurSelCadId)->change_style("SetBreakLine");
    }
    else if (list.at(0) == "point_break") {
        _operates.value(m_strCurSelCadId)->change_style("SetBreakPoint");
    }
    else if (list.at(0) == "cut_surplus") {
        _operates.value(m_strCurSelCadId)->clearCache();
        _operates.value(m_strCurSelCadId)->change_style("CutSurplus");
    }
    else if (list.at(0) == "extend_curve") {
        _operates.value(m_strCurSelCadId)->change_style("ExtendCurve");
    }

    return;
}

void FileMgeCad2D::_cool_point(QString strType)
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
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "manual_cool") {
        _operates.value(m_strCurSelCadId)->change_style("ManualCoolPt");
    }
    else if (list.at(0) == "clear_cool") {
        auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
        BusinessUtility::clearCoolDown(selList);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
        _sources.value(m_strCurSelCadId)->update();
    }

    return;
}

void FileMgeCad2D::_location(QString strType)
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
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
            emit m_trans->qml_fresh_parameter();
        }
    }
    else if (list.at(0) == "set_stop_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetStopPos");
    }
    else if (list.at(0) == "set_move_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetMovePos");
    }

    return;
}

void FileMgeCad2D::_simulate(QString strType)
{
    QStringList list = strType.split("##");
    double dPtLen = try_get_ini_para("m_dSimulatePtDist", "0.5").toDouble();
    double dMaxDist = try_get_ini_para("m_dSimulatePtMaxDist", "0.5").toDouble();
    double dMinDist = try_get_ini_para("m_dSimulatePtMinDist", "0.5").toDouble();
    dPtLen = 1.2;
    dMaxDist = 1.3;
    dMinDist = 0.8;
    if (list.at(0) == "start_simulate") {
        if (GluePoint::GetSimulateState() == 1) {
            return;
        }
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        //生成模拟节点
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint(dMaxDist, dMinDist, dPointLen, &nTotalPoint);

        //启动定时器
        _sources.value(m_strCurSelCadId)->start_timer(50, nSimulateSpeedType);
    }
    else if(list.at(0) == "select_simulate"){
        if (GluePoint::GetSimulateState() == 1) {
            return;
        }
        if(_sources.value(m_strCurSelCadId)->m_SelList.count()==0){
            return;
        }
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        //生成模拟节点
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint_sel(dMaxDist, dMinDist, dPointLen, &nTotalPoint);

        //启动定时器
        _sources.value(m_strCurSelCadId)->start_timer(50, nSimulateSpeedType);
    }
    else if (list.at(0) == "stop_simulate") {
        _sources.value(m_strCurSelCadId)->stop_timer();
    }
    else if (list.at(0) == "creat_data") {
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint(dMaxDist, dMinDist, dPointLen, &nTotalPoint);
    }
    else if (list.at(0) == "clear_data") {
        _sources.value(m_strCurSelCadId)->ClearGluePoint();
    }
    else if (list.at(0) == "modify_speed") {
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        _sources.value(m_strCurSelCadId)->modify_speed(nSimulateSpeedType);
    }
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void FileMgeCad2D::_select(QString strType)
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
    else if (list.at(0) == "select_null") {
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
    }
    _sources.value(m_strCurSelCadId)->update();

    return;
}

/**
 * @brief Cad2D::append_draw
 * @param strCurCadName
 */
void FileMgeCad2D::append_draw(QString strCurCadName, CDraw* pDraw)
{
    _sources.value(strCurCadName)->m_DrawList.append(pDraw);
}

void FileMgeCad2D::input_clip_list(QString strCurCadName) {
    _sources.value(strCurCadName)->InputClipList();
}
void FileMgeCad2D::init_paint_para(DataSource* pSource)
{
    LOG_INFO("");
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
    pSource->m_nCalcRectWithoutTech = try_get_ini_para("m_nCalcRectWithoutTech", "0").toInt();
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
    ElementBase::SetClrRingCut(QColor(try_get_ini_para("m_strRingCutClr", "#808000").toString()));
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

void FileMgeCad2D::send_data_process()
{
    //写流数据文件到指定目录
    QString strfile = m_strPrjPath + "send_data_process.yzt";
    int nGetPiece = try_get_ini_para("m_nGetPiece", "0").toInt();
    if (nGetPiece == 1) {
        _sources.value(m_strCurSelCadId)->SelectAll();
        _sources.value(m_strCurSelCadId)->set_sel_piece();
    }

    _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    //通知加工cad读取新数据
    send_cmd("ProcessCad2D", "FileMgeCad2D##send_data##" + strfile);
}

void FileMgeCad2D::graphic_selection()
{
	//更新当前图形位置
	ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
	if (!pProcessCad2D)return;

	// 清空当前画布
	pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->RemoveAllCadData();

	//写流数据文件到指定目录
	QString strfile = m_strPrjPath + "send_data_process.yzt";
	int nGetPiece = try_get_ini_para("m_nGetPiece", "0").toInt();
	if (nGetPiece == 1) {
		_sources.value(m_strCurSelCadId)->SelectAll();
		_sources.value(m_strCurSelCadId)->set_sel_piece();
	}

	_sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
	_sources.value(m_strCurSelCadId)->RemoveAllCadData();
	//通知加工cad读取新数据
	send_cmd("ProcessCad2D", "FileMgeCad2D##send_data##" + strfile);
}

void FileMgeCad2D::cover_data_process()
{
    //写流数据文件到指定目录
    QString strfile = m_strPrjPath + "send_data_process.yzt";
    _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    //通知加工cad读取新数据
    send_cmd("ProcessCad2D", "FileMgeCad2D##cover_data##" + strfile);
}

void FileMgeCad2D::send_data_nest()
{
    //写流数据文件到指定目录
    QString strfile = m_strPrjPath + "send_data_nest.yzt";
    int nGetPiece = try_get_ini_para("m_nGetPiece", "0").toInt();
    if (nGetPiece == 1) {
        _sources.value(m_strCurSelCadId)->SelectAll();
        _sources.value(m_strCurSelCadId)->set_sel_piece();
    }
    _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    //通知加工cad读取新数据
    send_cmd("NestCad2D", "FileMgeCad2D##send_data##" + strfile);
}

void FileMgeCad2D::send_data_vision()
{
    //写流数据文件到指定目录
    QString strfile = m_strPrjPath + "send_data_vision.yzt";
    int nGetPiece = try_get_ini_para("m_nGetPiece", "0").toInt();
    if (nGetPiece == 1) {
        _sources.value(m_strCurSelCadId)->SelectAll();
        _sources.value(m_strCurSelCadId)->set_sel_piece();
    }
    _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    //通知加工cad读取新数据
    send_cmd("VisionCad2D", "FileMgeCad2D##send_data##" + strfile);
}

void FileMgeCad2D::import_part_list()
{
    _sources.value(m_strCurSelCadId)->SelectAll();
    _sources.value(m_strCurSelCadId)->set_sel_piece();
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            pDraw->SetSelected(false);
            _draws.value(m_strCurSelCadId)->AddNewPart(pDraw);
        }
    }
    //    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    _draws.value(m_strCurSelCadId)->updateQmlPartPage();
}

void FileMgeCad2D::import_board_list()
{
    _sources.value(m_strCurSelCadId)->SelectAll();
    _sources.value(m_strCurSelCadId)->set_sel_piece();
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            pDraw->SetSelected(false);
            _draws.value(m_strCurSelCadId)->AddNewBoard(pDraw);
        }
    }
    //    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    _draws.value(m_strCurSelCadId)->updateQmlBoardPage();
}

void FileMgeCad2D::import_template_list()
{
    _sources.value(m_strCurSelCadId)->SelectAll();
    _sources.value(m_strCurSelCadId)->set_sel_piece();
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
        if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
            pDraw->SetSelected(false);
            _draws.value(m_strCurSelCadId)->AddNewTemplate(pDraw);
        }
    }
    //_sources.value(m_strCurSelCadId)->RemoveAllCadData();
    _draws.value(m_strCurSelCadId)->updateQmlTemplatePage();
}

void FileMgeCad2D::clearDiretory(QString strPath)
{
    QDir dir(strPath);
    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    foreach(QFileInfo fileInfo, fileList) {
        QString fileName = strPath + "/" + fileInfo.fileName();

        //删除文件
        if (!QFile::remove(fileName)) {
            LOG_ERROR(QString("Failed to delete file: %1").arg(fileName).toStdString());
        }
    }

    return;
}

void FileMgeCad2D::checkProcess()
{
    //    QThread::msleep(100);
    //    _sources.value(m_strCurSelCadId)->DeleteSelDraw();
    //    m_smoothTimer->stop();
    //    return;

    CurveOptm cvoptm;
    QList<CDraw*> outputDraw;
    switch (m_processType)
    {
    case FILE_CAD_OP_SMOOTH: m_entsPtr = cvoptm.ICurveSmoothProgress(outputDraw); break;//平滑
    case FILE_CAD_OP_ADD_LEAD: m_entsPtr = cvoptm.IAddLeadProgress(outputDraw); break;//引线
    case FILE_CAD_OP_MICRO_CONNECT: m_entsPtr = cvoptm.IAddMicroProgress(outputDraw); break;//微连
    case FILE_CAD_OP_REMOVE_DUPLICATED: m_entsPtr = cvoptm.IRmvDupProgress(outputDraw); break;//去除重复线
    case FILE_CAD_OP_REMOVE_TINY: m_entsPtr = cvoptm.IRmvTinyProgress(outputDraw); break;//去除极小
    case FILE_CAD_OP_COMBINE: m_entsPtr = cvoptm.IMergeCurveProgress(outputDraw); break;//合并相连线
    case FILE_CAD_OP_SIMPLYFY: m_entsPtr = cvoptm.ISimplyfyNodesProgress(outputDraw); break;//节点简化
    case FILE_CAD_OP_SORT: m_entsPtr = sortProgress(); break;//排序
    case FILE_CAD_OP_FLY_CUT: m_entsPtr = CInterface_FlyCutProgress(); break;//飞切
    default: break;
    }

    if (m_entsPtr <= 100)
    {
        //显示进度条
        send_cmd("FileMgeCad2D", "update_function_progress##" + QString::number((double)m_entsPtr * 0.01));
    }
    else {
        if (m_processType == FILE_CAD_OP_ADD_LEAD)
        {
            if (!outputDraw.isEmpty())
            {
                _sources.value(m_strCurSelCadId)->DeleteSelDraw();
                foreach(auto tDraw, outputDraw) {
                    if (tDraw == nullptr) {
                        LOG_WARNING("Found nullptr in outputDraw during add lead operation");
                        continue;
                    }
                    _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);
                }
                //            auto& drawings = _sources.value(m_strCurSelCadId)->m_DrawList;
                //            m_tDrawList = outputDraw;

                //            int n = drawings.size();
                //            for (int i = 0; i < m_tDrawList.size(); i++)
                //            {
                //                auto tDraw = m_tDrawList[i];

                //                if (i < m_ids.size())
                //                {
                //                    int origId = m_ids[i];
                //                    if (origId < n)
                //                    {
                //                        drawings[origId] = tDraw;
                //                    }
                //                }
                //            }
                _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
                _sources.value(m_strCurSelCadId)->update();
            }

            m_smoothTimer->stop();
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType >= FILE_CAD_OP_SMOOTH && m_processType <= FILE_CAD_OP_SIMPLYFY)
        {
            QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
            //_sources.value(m_strCurSelCadId)->source_lock();//lxz
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
            foreach(auto tDraw, m_tDrawList) {
                if (tDraw == nullptr) {
                    LOG_WARNING("Found nullptr in m_tDrawList during smooth/simplify operation");
                    continue;
                }
                _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);//把未选中的图形重新加回m_DrawList
            }
            foreach(auto tDraw, outputDraw) {
                if (tDraw == nullptr) {
                    LOG_WARNING("Found nullptr in outputDraw during smooth/simplify operation");
                    continue;
                }
                _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);
                _sources.value(m_strCurSelCadId)->AddSelectDraw(tDraw);
            }
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
            _sources.value(m_strCurSelCadId)->update();
            emit m_trans->update_function_progress(1.0);
            //_sources.value(m_strCurSelCadId)->source_unlock();//lxz
        }
        else if (m_processType == FILE_CAD_OP_SORT)
        {
            _sources.value(m_strCurSelCadId)->m_DrawList = getShapeList();
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->update();
            vlog("排序完成");
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType == FILE_CAD_OP_FLY_CUT)
        {
            QMutexLocker locker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
            //_sources.value(m_strCurSelCadId)->source_lock();//lxz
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
            //_sources.value(m_strCurSelCadId)->source_unlock();//lxz

            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId,0);
            emit m_trans->update_function_progress(1.0);
        }
    }

    return;
}
// 鼠标操作
void FileMgeCad2D::mousePressEvent(QMouseEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->mousePressEvent(event);
}
void FileMgeCad2D::mouseDoubleClickEvent(QMouseEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->mouseDoubleClickEvent(event);
}
void FileMgeCad2D::mouseMoveEvent(QMouseEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->mouseMoveEvent(event);
}
void FileMgeCad2D::mouseReleaseEvent(QMouseEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->mouseReleaseEvent(event);
}
void FileMgeCad2D::hoverMoveEvent(QHoverEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->hoverMoveEvent(event);
}
void FileMgeCad2D::hoverEnterEvent(QHoverEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->hoverEnterEvent(event);
}
void FileMgeCad2D::hoverLeaveEvent(QHoverEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->hoverLeaveEvent(event);
}
void FileMgeCad2D::wheelEvent(QWheelEvent* event) {
    auto op = _operates.value(m_strCurSelCadId);
    if (op) op->wheelEvent(event);
}
//键盘操作
void FileMgeCad2D::keyPressEvent(QKeyEvent* event) {
    if (event->modifiers() == Qt::ControlModifier) {
        ElementBase::SetKeyboardCtrl(1);
    }

    if (event->key() == Qt::Key_Escape) {
        _sources.value(m_strCurSelCadId)->set_cursor("default");
        handle_cmd("key##ESC");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_A) {
        handle_cmd("key##CA");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_C) {
        handle_cmd("key##CC");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_V) {
        handle_cmd("key##CV");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Z) {
        handle_cmd("key##CZ");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_X) {
        handle_cmd("key##CX");
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y) {
        handle_cmd("key##CY");
    }
    else if (event->key() == Qt::Key_Delete) {
        handle_cmd("key##DEL");
    }
    else if (event->key() == Qt::Key_Space) {
        handle_cmd("key##SPACE");
    }
    else if (event->key() == Qt::Key_Left) {
        handle_cmd("key##LEFT");
    }
    else if (event->key() == Qt::Key_Right) {
        handle_cmd("key##RIGHT");
    }
    else if (event->key() == Qt::Key_Up) {
        handle_cmd("key##UP");
    }
    else if (event->key() == Qt::Key_Down) {
        handle_cmd("key##DOWN");
    }
}
void FileMgeCad2D::keyReleaseEvent(QKeyEvent* event) {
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
void FileMgeCad2D::touch_pressed(double x, double y) {
    _operates.value(m_strCurSelCadId)->touch_pressed(x, y);
}
//触摸松开
void FileMgeCad2D::touch_release(double x, double y) {
    _operates.value(m_strCurSelCadId)->touch_release(x, y);
}
//单指移动
void FileMgeCad2D::touch_move(double x, double y) {
    _operates.value(m_strCurSelCadId)->touch_move(x, y);
}
//双指按下
void FileMgeCad2D::touch_double_pressed() {
    _operates.value(m_strCurSelCadId)->touch_double_pressed();
}
//双指移动
void FileMgeCad2D::touch_double_move(double x, double y) {
    _operates.value(m_strCurSelCadId)->touch_double_move(x, y);
}
//双指缩放
void FileMgeCad2D::touch_scale(double distance, double x, double y) {
    _operates.value(m_strCurSelCadId)->touch_scale(distance, x, y);
}

void FileMgeCad2D::setFinishSaveFile(QString strCurSelCadId, int nFinishSaveFile)
{
    LOG_INFO(QString("strCurSelCadId = %1, nFinishSaveFile = %2").arg(strCurSelCadId).arg(nFinishSaveFile).toStdString());
    set_ini_para("m_nFinishSaveFile", QString("%1").arg(nFinishSaveFile));
}

void FileMgeCad2D::update_work_path_len(double dCurveLen)
{
    LOG_INFO(QString("dCurveLen = %1").arg(dCurveLen).toStdString());
    emit m_trans->update_work_path_len(dCurveLen);
}

void FileMgeCad2D::update_fastmove_path_len(double dFastMoveLen)
{
    LOG_INFO(QString("dFastMoveLen = %1").arg(dFastMoveLen).toStdString());
    emit m_trans->update_fastmove_path_len(dFastMoveLen);
}

void FileMgeCad2D::update_cur_filename(QString strCurFileName_bk)
{
    QString strName = try_get_ini_para("m_strCurFileName_bk", "").toString();
    int tIndex = strName.lastIndexOf(".");
    strName = strName.left(tIndex);
    set_ini_para("m_strCurFileName", strName);
    emit m_trans->qml_fresh_parameter();
}

void FileMgeCad2D::layer_clearall()
{
    emit m_trans->layer_clearall();
}

void FileMgeCad2D::layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex)
{
    emit m_trans->layer_add(nlayer, tcolor, strTechName, nTechIndex, nSort, bSelect, nVisible, tindex);
}

void FileMgeCad2D::updata_progress_dxf(double dProcess)
{
    LOG_INFO(QString("dProcess = %1").arg(dProcess).toStdString());
    
    // 通过 send_cmd 转发到 update_function_progress 以显示进度
    send_cmd("FileMgeCad2D", "update_function_progress##" + QString::number(dProcess));
    emit m_trans->updata_progress_dxf(dProcess);
}

void FileMgeCad2D::set_text_by_cpp(QStringList textList)
{
    emit m_trans->set_text_by_cpp(textList);
}

void FileMgeCad2D::set_image(QImage image)
{
    m_trans->set_image(image);
}

void FileMgeCad2D::property_type(QString strPropertyType)
{
    emit m_trans->property_type(strPropertyType);
}

void FileMgeCad2D::qml_edit_text()
{
    emit m_trans->qml_edit_text();
}

void FileMgeCad2D::setStopPos(QString strCurSelCadId, QString strStopPosX, QString strStopPosY)
{
    set_ini_para("m_dStopPosX", strStopPosX); //
    set_ini_para("m_dStopPosY", strStopPosY); //
}

void FileMgeCad2D::setMovePos(QString strCurSelCadId, QString strMovePosX, QString strMovePosY)
{
    set_ini_para("m_dMovePosX", strMovePosX); //
    set_ini_para("m_dMovePosY", strMovePosY); //
}

void FileMgeCad2D::qml_FinishDraw()
{
    emit m_trans->qml_FinishDraw();
}

void FileMgeCad2D::qml_fresh_parameter()
{
    emit m_trans->qml_fresh_parameter();
}

void FileMgeCad2D::SetAlgorithmRunStd(int nStd)
{
    emit m_trans->update_date_lock(nStd);
    ElementBase::SetAlgorithmRunStd(nStd);
}

void FileMgeCad2D::measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle)
{
}

void FileMgeCad2D::measure_curve_result(QString strLength)
{
}

void FileMgeCad2D::template_clearall() {
    emit m_trans->template_clearall();
}
void FileMgeCad2D::template_add(int nEnableProcess, int nEnableAllMirror, int nMustMirror, int nChangeShape, QString strTemplateName, int nTemplateIndex, int nLimitAngle, bool bSelect, int tindex) {
    emit m_trans->template_add(nEnableProcess, nEnableAllMirror, nMustMirror, nChangeShape, strTemplateName, nTemplateIndex, nLimitAngle, bSelect, tindex);
}
void FileMgeCad2D::template_delete(int tindex) {
    emit m_trans->template_delete(tindex);
}
void FileMgeCad2D::template_setName(int nEnableProcess, int nTemplateIndex, int nEnableAllMirror, int nMustMirror, int nChangeShape, int nLimitAngle, QString strTemplateName, QString strSize, bool bSelect) {
    emit m_trans->template_setName(nEnableProcess, nTemplateIndex, nEnableAllMirror, nMustMirror, nChangeShape, nLimitAngle, strTemplateName, strSize, bSelect);
}

void FileMgeCad2D::part_clearall()
{
    emit m_trans->part_clearall();
}

void FileMgeCad2D::part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->part_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect, tindex);
}

void FileMgeCad2D::part_delete(int tindex)
{
    emit m_trans->part_delete(tindex);
}

void FileMgeCad2D::part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect)
{
    emit m_trans->part_setName(nPartIndex, nNestTotalNum, nNestRemainNum, strPartName, strSize, bSelect);
}

void FileMgeCad2D::board_clearall()
{
    emit m_trans->board_clearall();
}

void FileMgeCad2D::board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->board_add(nNestTotalNum, nNestRemainNum, nBoardIndex, strBoardName, strSize, bSelect, tindex);
}

void FileMgeCad2D::board_delete(int tindex)
{
    emit m_trans->board_delete(tindex);
}

void FileMgeCad2D::board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect)
{
    emit m_trans->board_setName(nBoardIndex, nNestTotalNum, nNestRemainNum, strBoardName, strSize, bSelect);
}

// 生成文件缩略图
void FileMgeCad2D::GenerateThumbnailForFile(const QString& filePath)
{
    try {
        qDebug() << "[GenerateThumbnailForFile] Starting to generate thumbnail for:" << filePath;
        
        // 获取文件名
        QString fileName = filePath.section('/', -1);
        QFileInfo fi(fileName);
        QString newJpgName = fi.completeBaseName() + ".jpg";
        
        // 默认缩略图尺寸
        int width = 77;
        int height = 77;
        
        // 确定保存目录
        QString dataDir;
        QString exePath = QCoreApplication::applicationDirPath();
        QFileInfo fileInfo(exePath + "/DataAlgorithm.dll");
        
        if (!fileInfo.exists()) {
            // Release模式路径
            int index = exePath.lastIndexOf('/');
            if (index != -1) {
                dataDir = exePath.left(index);
            }
            else {
                dataDir = exePath;
            }
            dataDir.append("/x64/Release/NestWin/data");
        }
        else {
            // Debug模式路径
            dataDir = exePath + "/data";
        }
        
        // 确保data目录存在
        QDir dir;
        if (!dir.exists(dataDir)) {
            bool created = dir.mkpath(dataDir);
            qDebug() << "[GenerateThumbnailForFile] Creating data directory:" << dataDir << ", result:" << created;
        }
        
        // 构建完整文件路径
        QString fullFilePath = dataDir + "/" + newJpgName;
        qDebug() << "[GenerateThumbnailForFile] Target file path:" << fullFilePath;
        
        // 检查当前CAD ID是否有效
        if (m_strCurSelCadId.isEmpty()) {
            qDebug() << "[GenerateThumbnailForFile] No active CAD ID!";
            return;
        }
        
        // 获取DataDraw对象
        DataDraw* pDataDraw = _draws.value(m_strCurSelCadId);
        if (!pDataDraw) {
            qDebug() << "[GenerateThumbnailForFile] DataDraw not found for CAD ID:" << m_strCurSelCadId;
            return;
        }
        
        // 检查数据源
        if (!pDataDraw->m_source) {
            qDebug() << "[GenerateThumbnailForFile] Data source is null!";
            return;
        }
        
        int drawCount = pDataDraw->m_source->GetDrawListCount();
        qDebug() << "[GenerateThumbnailForFile] Draw list count:" << drawCount;
        
        if (drawCount <= 0) {
            qDebug() << "[GenerateThumbnailForFile] No data in draw list!";
            return;
        }
        
        // 生成缩略图
        qDebug() << "[GenerateThumbnailForFile] Generating thumbnail...";
        
        // 先计算图形的范围
        CRectEx drawRect = pDataDraw->m_source->CalDrawRect();
        if (drawRect.Width() <= 0 || drawRect.Height() <= 0) {
            qDebug() << "[GenerateThumbnailForFile] Draw rect is invalid!";
            return;
        }
        
        qDebug() << "[GenerateThumbnailForFile] Draw rect:" 
                 << drawRect.Width() << "x" << drawRect.Height()
                 << "at (" << drawRect.Xmin << "," << drawRect.Ymin << ")";
        
        // 获取中心点和尺寸（单位：微米）
        QPoint ptCen = drawRect.CenterPoint();
        double nPageX = double(drawRect.Width()) / DATA_UNIT;  // 转换为毫米
        double nPageY = double(drawRect.Height()) / DATA_UNIT; // 转换为毫米
        
        qDebug() << "[GenerateThumbnailForFile] Page size (mm):" << nPageX << "x" << nPageY;
        qDebug() << "[GenerateThumbnailForFile] Center point (um):" << ptCen.x() << "," << ptCen.y();
        
        // 自己实现缩略图生成
        CadPaintPara* paint_para = pDataDraw->m_source->paint_para;
        
        // 缓存原始参数
        QTransform ttransform = paint_para->m_transform;
        double tscale = paint_para->m_scale;
        QPen tpen = paint_para->m_pen;
        
        // 计算比例
        double x_ratio = width / nPageX;
        double y_ratio = height / nPageY;
        double ratio = x_ratio < y_ratio ? x_ratio : y_ratio;
        
        // 设置绘制参数
        QMutexLocker locker2(&pDataDraw->m_draw_mutex);
        //pDataDraw->m_draw_mutex.lock();//lxz
        paint_para->m_scale = ratio / DATA_UNIT;
        paint_para->m_transform.reset();
        paint_para->m_transform.scale(paint_para->m_scale, paint_para->m_scale);
        paint_para->m_pen.setWidthF(1 / paint_para->m_scale);
        paint_para->m_pen.setColor(Qt::black); // 黑色线条
        
        // 计算偏移
        double x_offset = 0.5 * DATA_UNIT * width / ratio - ptCen.x();
        double y_offset = 0.5 * DATA_UNIT * height / ratio - ptCen.y();
        
        // 根据镜像模式调整变换
        if (paint_para->m_mirror == 0) {
            paint_para->m_transform.translate(x_offset, y_offset);
        }
        else if (paint_para->m_mirror == 1) {
            paint_para->m_transform.translate(-x_offset, y_offset);
            paint_para->m_transform.rotate(180, Qt::YAxis);
            paint_para->m_transform.translate(-width / paint_para->m_scale, 0);
        }
        else if (paint_para->m_mirror == 2) {
            paint_para->m_transform.translate(-x_offset, -y_offset);
            paint_para->m_transform.rotate(180, Qt::XAxis);
            paint_para->m_transform.rotate(180, Qt::YAxis);
            paint_para->m_transform.translate(-width / paint_para->m_scale, -height / paint_para->m_scale);
        }
        else if (paint_para->m_mirror == 3) {
            paint_para->m_transform.translate(x_offset, -y_offset);
            paint_para->m_transform.rotate(180, Qt::XAxis);
            paint_para->m_transform.translate(0, -height / paint_para->m_scale);
        }
        
        // 创建图像并绘制
        QImage cadImage(width, height, QImage::Format_RGB32);
        cadImage.fill(Qt::black); // 黑色背景
        
        QPainter painter(&cadImage);
        painter.setPen(paint_para->m_pen);
        painter.setTransform(paint_para->m_transform);
        
        // 绘制所有图形
        paint_para->m_nCreatBmp = 1;
        QMutexLocker locker(&pDataDraw->m_source->_sourct_mutex);
        //pDataDraw->m_source->source_lock("thumbnail");//lxz
        for(const auto & pDraw : pDataDraw->m_source->GetDrawList_unlock()) {
            if (pDraw) {
                pDraw->Draw(&painter, paint_para);
            }
        }
        //pDataDraw->m_source->source_unlock("thumbnail");//lxz
        paint_para->m_nCreatBmp = 0;
        
        painter.end();
        
        // 恢复原始参数
        paint_para->m_transform = ttransform;
        paint_para->m_scale = tscale;
        paint_para->m_pen = tpen;
        //pDataDraw->m_draw_mutex.unlock();//lxz
        
        if (cadImage.isNull()) {
            qDebug() << "[GenerateThumbnailForFile] Generated image is null!";
            return;
        }
        
        qDebug() << "[GenerateThumbnailForFile] Image generated, size:" << cadImage.width() << "x" << cadImage.height();
        
        // 保存为JPG
        bool saved = cadImage.save(fullFilePath, "JPG", 90);
        qDebug() << "[GenerateThumbnailForFile] Save result:" << saved << ", path:" << fullFilePath;
        
        if (!saved) {
            qDebug() << "[GenerateThumbnailForFile] Failed to save image!";
        }
        else {
            qDebug() << "[GenerateThumbnailForFile] Thumbnail saved successfully!";
        }
    }
    catch (const std::exception& e) {
        qDebug() << "[GenerateThumbnailForFile] Exception:" << e.what();
    }
    catch (...) {
        qDebug() << "[GenerateThumbnailForFile] Unknown exception!";
    }
}
