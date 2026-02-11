#include "process_cad_2d.h"

#include "QmlShow/process_qmlcad_2d.h"

#include <QFileDialog>
#include <QStorageInfo>
#include <QDir>
#include <QFileInfo>
#include <qtimer.h>
#include <qmath.h>

#define _USE_MATH_DEFINES
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <QThread>
#include <QCoreApplication>
#include <QMetaObject>
#include <QtConcurrent>
#include <QDirIterator>

#include <DataAlgorithm/SortAlgo.h>
#include <DataAlgorithm/CoEdgeAlgo.h>
#include <DataAlgorithm/FlyCut.h>
#include <DataAlgorithm/CutAndHealAlgo.h>
#include <DataAlgorithm/RingCutAlgo.h>
#include <DataAlgorithm/BusinessUtility.h>
#include <DataAlgorithm/PolygonBridgeAlgo.h>
#include <DataAlgorithm/curveOptimization.h>
#include <DataAlgorithm/TechParams.h>
#include <DataAlgorithm/GeoUtility.h>
#include "ReadFile/readfile.h"

#include "qml_tool.h"
#include <DataDraw/process_draw_2d.h>
#include "enhanced_logging.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementText.h"

constexpr const int CMD_CODE_OPEN_FILE_WIN = 16;
constexpr const int CMD_CODE_OPEN_NC_FILE = 34;
constexpr const int CMD_CODE_SIM_START = 37;
constexpr const int CMD_CODE_SET_LASER_HEAD = 38;
constexpr const int CMD_CODE_STOP_WORK = 67;
constexpr const int CMD_CODE_OPEN_SHOW_GRAPH = 112;
constexpr const int CMD_CODE_SET_REMOVE_DREGS = 119;
constexpr const int CMD_CODE_GET_FRAME_SIZE = 125;
constexpr const int CMD_CODE_SET_SIM_SPEED = 127;
constexpr const int CMD_CODE_SIM_STOP = 128;
constexpr const int CMD_CODE_OPEN_FILE_DLG = 132;
constexpr const int CMD_CODE_SET_NC_PIC = 133;
constexpr const int CMD_CODE_GET_ACTIVE_LAYER_NUM = 134;
constexpr const int CMD_CODE_GET_CUT_INFO = 120;
constexpr const int CMD_CODE_USE_MICRO_CONNECT = 983;
constexpr const int CMD_CODE_GET_PART_FILES = 985;
constexpr const int CMD_CODE_FAST_MICRO_CONNECT = 986;
constexpr const int CMD_CODE_SAVE_AS_NC = 988;
constexpr const int CMD_CODE_START_TRACING = 992;
constexpr const int CMD_CODE_GEN_DATA = 999;
constexpr const int CMD_CODE_GEN_CUT_DATA = 1000;
constexpr const int CMD_CODE_START_FROM_BEGIN = 2000;


enum OpenFileFunc
{
    Import_part_list = 0,
    Import_board_list = 1,
    Import_template_list = 2,
    Send_data_process = 3,
    Send_data_nest = 4,
    Send_data_vision = 5,
    Cover_data_process = 6,
    Graphic_selection = 7,

    //额外添加类型
    Open_Dlg_Window = 0x10,  //模态框打开  置顶
};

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

namespace
{
    bool g_isProcessing = false;
    bool g_isRunning = false;
    bool g_isFocusTest = false; // 是否是焦点测试
    uint8_t g_saveFileThreadAlive = 0;
    QString g_backupFilePath; // 备份文件路径
    QTime g_cuttingStartTime; // 切割开始时间
    bool g_isActualCutting = false; // false=模拟加工, true=实际切割
    int g_isSelectProcessClicked = 0;
    int64_t g_curLineNum = 0;
    int64_t g_tolLineNum = 0;
    int64_t g_prvLineNum = INT64_MIN;
    int64_t g_prvX = 0;
    int64_t g_prvY = 0;
}

void saveFileThread()
{
    LOG_INFO("");
    g_saveFileThreadAlive = 1;
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        g_saveFileThreadAlive = 0;
        return;
    }
    pProcessCad2D->saveData();
    g_saveFileThreadAlive = 0;
}

void getCutInfoParams(QStringList& params)
{
    LOG_INFO("");

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");

    if (!pProcessCad2D || !pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)) {
        LOG_WARNING("ProcessCad2D module or source not available");
        return;
    }

    // 获取当前画布图元的边界信息
    auto rect = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->CalDrawRect();

    // 获取切割长度 CutLength
    QString cutLength = "CVEMPT"; // 默认值
    params.push_back(cutLength.isEmpty() ? "CVEMPT" : cutLength);

    // 获取快速移动长度 fastLength
    QString fastLength = "CVEMPT"; // 默认值
    params.push_back(fastLength.isEmpty() ? "CVEMPT" : fastLength);

    // 获取焦点 focus
    QString focus = "negative"; // 默认值
    params.push_back(focus.isEmpty() ? "CVEMPT" : focus);

    // 获取气体 gas
    QString gas = "oxygen"; // 默认值
    params.push_back(gas.isEmpty() ? "CVEMPT" : gas);

    // 获取方法 method
    QString method = "fast"; // 默认值
    params.push_back(method.isEmpty() ? "CVEMPT" : method);

    // 获取穿孔数量 pierceNum
    QString pierceNum = "CVEMPT"; // 默认值
    params.push_back(pierceNum.isEmpty() ? "CVEMPT" : pierceNum);

    // 获取项目名称 prjName
    QString prjName = "CVEMPT"; // 默认值
    params.push_back(prjName.isEmpty() ? "CVEMPT" : prjName);

    // 获取板材数量 shtCount
    QString shtCount = "CVEMPT"; // 默认值
    params.push_back(shtCount.isEmpty() ? "CVEMPT" : shtCount);

    // 获取板材材料 shtMaterial
    QString shtMaterial = "CVEMPT"; // 默认值
    params.push_back(shtMaterial.isEmpty() ? "CVEMPT" : shtMaterial);

    // 获取板材厚度 shtThick
    QString shtThick = "CVEMPT"; // 默认值
    params.push_back(shtThick.isEmpty() ? "CVEMPT" : shtThick);

    // 获取板材长度 shtlength (从MaxX-MinX计算)
    QString shtlength = QString::number((double)(rect.Xmax - rect.Xmin) / DATA_UNIT, 'f', 3);
    params.push_back(shtlength.isEmpty() ? "CVEMPT" : shtlength);

    // 获取板材宽度 shtwidth (从MaxY-MinY计算)
    QString shtwidth = QString::number((double)(rect.Ymax - rect.Ymin) / DATA_UNIT, 'f', 3);
    params.push_back(shtwidth.isEmpty() ? "CVEMPT" : shtwidth);

    // 获取工作时间 workTime
    QString workTime = "CVEMPT"; // 默认值
    params.push_back(workTime.isEmpty() ? "CVEMPT" : workTime);

    // 获取最大X坐标 MaxX
    QString maxX = QString::number((double)rect.Xmax / DATA_UNIT, 'f', 3);
    params.push_back(maxX.isEmpty() ? "CVEMPT" : maxX);

    // 获取最大Y坐标 MaxY
    QString maxY = QString::number((double)rect.Ymax / DATA_UNIT, 'f', 3);
    params.push_back(maxY.isEmpty() ? "CVEMPT" : maxY);

    // 获取最小X坐标 MinX
    QString minX = QString::number((double)rect.Xmin / DATA_UNIT, 'f', 3);
    params.push_back(minX.isEmpty() ? "CVEMPT" : minX);

    // 获取最小Y坐标 MinY
    QString minY = QString::number((double)rect.Ymin / DATA_UNIT, 'f', 3);
    params.push_back(minY.isEmpty() ? "CVEMPT" : minY);
}

void openPrjNoDlg(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (params.size() < 2)
    {
        LOG_ERROR(QString("params.size() < 2").toStdString());
        return;
    }

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    
    auto filePath = params[0];
    std::wstring type = params[1];
    QString typeStr = QString::fromStdWString(type);
    bool typeOk = false;
    int openType = typeStr.toInt(&typeOk);
    if (!typeOk || openType > 4 || openType < 0)
    {
        LOG_ERROR(QString("Invalid type parameter received: %1").arg(typeStr).toStdString());
        return;
    }

    LOG_INFO(QString("g_isFocusTest=%1 openType = %2 filePath = %3").arg(g_isFocusTest)
        .arg(openType).arg(filePath).toStdString());

    switch (openType)
    {
    case 0:
    case 1:
    {
        CurveOptm cvoptm;
        cvoptm.IOpenFile(filePath.c_str(), true, 0.001, 0, 0.0);
        QList<CDraw*> convertData;
        uint64_t ret = 0;
        while (true)
        {
            ret = cvoptm.IGetFileData(convertData);
            if (ret) break;
            QThread::msleep(100);
        }

        // 清空当前数据并加载新数据
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->RemoveAllCadData();
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->m_DrawList = convertData;
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->AddNewDo(pProcessCad2D->m_strCurSelCadId);
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->update();

        QStringList paramList;
        paramList.push_back(QString::fromStdWString(filePath));
        pProcessCad2D->sendCommand(112, paramList);//确认打开了指定文件
    }
    break;
    case 2:
    {
        CurveOptm cvoptm;
        cvoptm.IOpenFile(filePath.c_str(), true, 0.001, 0, 0.0);
        QList<CDraw*> convertData;
        uint64_t ret = 0;
        while (true)
        {
            ret = cvoptm.IGetFileData(convertData);
            if (ret) break;
            QThread::msleep(100);
        }

        // 清空当前数据并加载新数据
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->RemoveAllCadData();
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->m_DrawList = convertData;
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->AddNewDo(pProcessCad2D->m_strCurSelCadId);
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->update();

        QStringList paramList;
        QString param;
        QChar qch = 0;
        for (const auto& wch : filePath)
        {
            qch = wch;
            param.push_back(qch);
        }
        paramList.push_back(param);
        pProcessCad2D->sendCommand(112, paramList);//确认打开了指定文件

        paramList.clear();
        param = "7";//停靠方式
        paramList.push_back(param);
        pProcessCad2D->sendCommand(2, paramList);//停靠方式

        paramList.clear();
        param = "CVEMPT";
        for (int i = 0; i < 10; ++i)
        {
            paramList.push_back(param);
        }
        auto rect = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->CalDrawRect();
        double length = ((double)(rect.Xmax - rect.Xmin)) / DATA_UNIT;
        double width = ((double)(rect.Ymax - rect.Ymin)) / DATA_UNIT;
        param = QString::number(length);
        paramList.push_back(param);
        param = QString::number(width);
        paramList.push_back(param);
        param = "CVEMPT";
        paramList.push_back(param);
        pProcessCad2D->sendCommand(120, paramList);//setFastMicroConnect
    }
    break;
    case 3:
    {
        g_isFocusTest = true;
        if (filePath.find(L"FocusTest") != SIZE_MAX)
        {
            //找到正确的文件夹目录
            QString dir;

            //当前exe所在目录
            QString path = QCoreApplication::applicationDirPath();
            dir = path;
            dir.append("/FocusTest.nc");
            QFileInfo fileInfo(dir);
            if (!fileInfo.exists()) {
                dir = path;
                int index = dir.lastIndexOf('/');
                if (index != -1) {
                    dir = dir.left(index);
                }
                dir.append("/x64/Release/NestWin/FocusTest.nc");
            }
            filePath = dir.toStdWString();
        }

        QFileInfo info(QString::fromStdWString(filePath));
        if (info.suffix() != "nc")
        {
            LOG_ERROR(QString("Focus test file is not .nc: %1").
                arg(QString::fromStdWString(filePath)).toStdString());
            return;
        }

        CurveOptm cvoptm;
        cvoptm.IOpenFile(filePath.c_str(), true, 0.001, 0, 0.0);
        QList<CDraw*> convertData;
        uint64_t ret = 0;
        while (true)
        {
            ret = cvoptm.IGetFileData(convertData);
            if (ret) break;
            QThread::msleep(100);
        }

        // 先将当前画布保存为.yzt文件作为备份
        if (!pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->m_DrawList.isEmpty()) {
            QString backupDir = QCoreApplication::applicationDirPath() + "/temp";
            QDir dir(backupDir);
            if (!dir.exists()) {
                dir.mkpath(backupDir);
            }
            g_backupFilePath = backupDir + "/backup_data.yzt";

            // 使用正确的接口保存当前数据到备份文件
            pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->WriteDataFile(g_backupFilePath);
        }

        // 清空当前数据并加载新数据
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->RemoveAllCadData();
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->m_DrawList = convertData;
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->AddNewDo(pProcessCad2D->m_strCurSelCadId);
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->update();

        QStringList paramList;
        QString param;
        QChar qch = 0;
        for (const auto& wch : filePath)
        {
            qch = wch;
            param.push_back(qch);
        }
        paramList.push_back(param);
        pProcessCad2D->sendCommand(112, paramList);//确认打开了指定文件

        paramList.clear();
        param = "7";//停靠方式
        paramList.push_back(param);
        pProcessCad2D->sendCommand(2, paramList);//停靠方式

        paramList.clear();
        param = "CVEMPT";
        for (int i = 0; i < 10; ++i)
        {
            paramList.push_back(param);
        }
        auto rect = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->CalDrawRect();
        double length = ((double)(rect.Xmax - rect.Xmin)) / DATA_UNIT;
        double width = ((double)(rect.Ymax - rect.Ymin)) / DATA_UNIT;
        param = QString::number(length);
        paramList.push_back(param);
        param = QString::number(width);
        paramList.push_back(param);
        param = "CVEMPT";
        paramList.push_back(param);
        pProcessCad2D->sendCommand(120, paramList);//setFastMicroConnect
    }
    break;
    }

}

// 打开选择加工文件窗口
void openDxf()
{
    LOG_INFO("");
    if (ElementBase::GetAlgorithmRunStd() != 0)
    {
        LOG_WARNING("openDxf, ElementBase::GetAlgorithmRunStd() != 0");
        return;
    }

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    emit pProcessCad2D->m_trans->open_file_input_page(Graphic_selection);
}

// 排产管理打开文件到画布
void openNcFile(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (params.size() < 1)
    {
        LOG_ERROR("params.size() < 1");
        return;
    }

	if (g_isRunning)
	{
		LOG_WARNING(QString("g_isRunning = %1").arg(g_isRunning).toStdString());
		return;
	}

    QString filePath = QString::fromStdWString(params[0]);

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        qDebug() << "ProcessCad2D module not found!";
        return;
    }

    // 直接调用 Qml_cmd 的 openfile 命令，传递 openNcFile 参数表示需要自动定位
    QString qmlCmd = "openfile##file:///" + filePath + "##openNcFile";
    pProcessCad2D->Qml_cmd(qmlCmd);
}

// 开始模拟加工
void simulationNc()
{
    LOG_INFO("");
    if (ElementBase::GetAlgorithmRunStd() != 0)
    {
        LOG_WARNING("simulationNc, ElementBase::GetAlgorithmRunStd() != 0");
        return;
    }

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    g_isActualCutting = false; // 设置为模拟加工模式
    pProcessCad2D->Qml_cmd("simulate##start_simulate");
}

// 设置激光头位置
void setPostion(const std::vector<std::wstring>& params)
{
    //这个数据太多，暂不打印日志信息
    if (params.size() < 3) {
        LOG_WARNING("setPostion params.size() < 3");
        return;
    }
    
    try {
        MPoint curPt;
        curPt.rx() = std::stod(params[0]) * DATA_UNIT;
        curPt.ry() = std::stod(params[1]) * DATA_UNIT;
        g_curLineNum = std::stoi(params[2]);
        ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        if (!pProcessCad2D) {
            LOG_ERROR("Failed to get ProcessCad2D module");
            return;
        }
        pProcessCad2D->_draws.value(pProcessCad2D->m_strCurSelCadId)->SetCurLaserPos(curPt);
        if (g_curLineNum >= 0)
        {
            g_prvLineNum = g_curLineNum;
            g_prvX = curPt.rx();
            g_prvY = curPt.ry();
        }
        else
        {
            g_curLineNum = g_prvLineNum;
            curPt.rx() = g_prvX;
            curPt.ry() = g_prvY;
        }
        auto pSource = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId);
        if (!pSource) {
            LOG_WARNING("pSource is null in setPostion");
            return;
        }
        
        int axis[2];
        axis[0] = curPt.rx();
        axis[1] = curPt.ry();
        //轨迹跟踪
        if (g_curLineNum != INT64_MIN && pSource->GetSystemProcessStd() != 0)
        {
            pSource->SetCurrentProcessStd_Single(pProcessCad2D->m_strCurSelCadId.toUInt(), g_curLineNum, axis, 2);
        }
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in setPostion: " << e.what());
    }
}

// 停止跟踪/加工
void stopTracing()
{
    LOG_INFO("");
    g_isProcessing = false;
    
    // 隐藏透明蒙版，恢复用户操作
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }

	if (g_isRunning)
	{
		LOG_WARNING(QString("g_isRunning = %1").arg(g_isRunning).toStdString());
		return;
	}

    if (!pProcessCad2D->_sources.empty())
    {
        //停止轨迹跟踪
        pProcessCad2D->SetSystemProcessStd(0);
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->update();
        pProcessCad2D->Qml_cmd("stop_tracing");

        QStringList params;
        params.push_back("1");//status
        pProcessCad2D->sendCommand(67, params);
    }

    // 隐藏透明蒙版，恢复用户操作（只遮挡按钮区域的蒙版）
    pProcessCad2D->SetButtonLockStd(0);
}

// 设置除渣
void setDeslagging()
{
    LOG_INFO("");

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    QStringList params;
    params.push_back("1");//status
    pProcessCad2D->sendCommand(119, params);
}

// 获取边框
void getNestPartSize()
{
    LOG_INFO("");

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    QStringList params;
    auto rect = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->CalDrawRect();
    params.push_back(QString::number((double)rect.Xmax / DATA_UNIT));//maxX
    params.push_back(QString::number((double)rect.Ymax / DATA_UNIT));//maxY
    params.push_back(QString::number((double)rect.Xmin / DATA_UNIT));//minX
    params.push_back(QString::number((double)rect.Ymin / DATA_UNIT));//minY
    pProcessCad2D->sendCommand(125, params);
}

// 设置模拟加工速度
void setSimSpeed(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (params.empty()) {
        LOG_WARNING("setSimSpeed params is empty");
        return;
    }
    
    try {
        int spd = std::stoi(params[0]);
        ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        if (!pProcessCad2D) {
            LOG_ERROR("Failed to get ProcessCad2D module");
            return;
        }
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->modify_speed(spd);
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception in setSimSpeed: " << e.what());
    }
}

// 停止模拟加工
void stopNcSim()
{
    LOG_INFO("");
    if (g_isRunning)
    {
        LOG_WARNING(QString("g_isRunning = %1").arg(g_isRunning).toStdString());
        return;
    }

    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    if (g_isFocusTest)
    {
        // 清空当前画布
        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->RemoveAllCadData();

        // 如果有备份文件，恢复之前保存的数据
        if (!g_backupFilePath.isEmpty() && QFileInfo::exists(g_backupFilePath))
        {
            // 使用正确的接口读取备份的.yzt文件
            pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->ReadDataFile(g_backupFilePath);

            // 更新显示
            pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->AddNewDo(pProcessCad2D->m_strCurSelCadId);

            // 删除备份文件并清空路径
            QFile::remove(g_backupFilePath);
            g_backupFilePath.clear();
        }

        pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->update();

        QStringList paramList;
        paramList.push_back(g_backupFilePath);
        pProcessCad2D->sendCommand(112, paramList);//确认打开了指定文件
        g_isFocusTest = false;
    }
    else
    {
        pProcessCad2D->Qml_cmd("simulate##stop_simulate");
    }
}

// 排产管理打开的窗口
void openFileDlg()
{
    LOG_INFO("");
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    emit pProcessCad2D->m_trans->open_file_input_page(Import_part_list | Open_Dlg_Window);
}

// 排产管理用
void setNcPic(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (!params.empty())
    {
        try {
            // 获取参数：文件路径
            auto path = params[0];
            QString qPath;
            for (const auto& wc : path)
            {
                qPath.push_back(QChar(wc));
            }

            // 构造缩略图文件路径（图片已在file_mge_cad_2d.cpp的GenerateThumbnailForFile中生成）
            QString fullFilePath;
            QFileInfo fileInfo(qPath);
            if (fileInfo.exists())
            {
                // 获取数据目录
                QString dataDir = QCoreApplication::applicationDirPath() + "/bin/Data";
                QDir dir(dataDir);
                if (!dir.exists())
                {
                    dir.mkpath(dataDir);
                }

                // 构造缩略图文件名：原文件名（不含扩展名）+ ".jpg"
                QString baseName = fileInfo.completeBaseName();
                fullFilePath = dataDir + "/" + baseName + ".jpg";

                // 检查文件是否存在
                if (!QFileInfo::exists(fullFilePath))
                {
                    qDebug() << "Thumbnail file not found:" << fullFilePath;
                    fullFilePath.clear();
                }
            }

            // 获取ProcessCad2D实例并返回路径
            ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
            if (pProcessCad2D)
            {
                // 将路径转换为返回格式
                if (!fullFilePath.isEmpty())
                {
                    fullFilePath.replace("/", "\\\\");
                }

                QStringList qParams;
                qParams.push_back(fullFilePath.isEmpty() ? "" : fullFilePath);
                qParams.push_back("1");
                pProcessCad2D->sendCommand(133, qParams);
            }
            else
            {
                qDebug() << "ProcessCad2D module not found!";
            }
        }
        catch (const std::exception& e)
        {
            qDebug() << "Exception in CMD_CODE_SET_NC_PIC:" << e.what();
        }
        catch (...)
        {
            qDebug() << "Unknown exception in CMD_CODE_SET_NC_PIC!";
        }
    }
}

// 获取所有激活的图层号
void getAllLayer()
{
    LOG_INFO("");
    QStringList params;
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");

    // 获取当前所有激活的图层号
    QString layerStr;
    auto pSource = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId);
    if (pSource && pSource->m_pLayerInfo) {
        for (auto tNode : pSource->m_pLayerInfo->m_LayerList) {
            if (tNode->m_nVisible) { // 只添加激活（可见）的图层
                layerStr += QString::number(tNode->m_nLayer) + ";";
            }
        }
    }
    params.push_back(layerStr); // 例如"1;2;"

    pProcessCad2D->sendCommand(134, params);
}

// 得到切割信息
void getCuttingInfo()
{
    LOG_INFO("");
    QStringList params;
    getCutInfoParams(params);
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    pProcessCad2D->sendCommand(120, params);
}

// 是否启用微连
void bUseMicroConnect()
{
    LOG_INFO("");
    QStringList params;
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    params.push_back("1");
    pProcessCad2D->sendCommand(983, params);
}

// 排产管理用
void getPartFiles(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (!params.empty())
    {
        QStringList qParams;
        auto path = params[0];
        QString qPath;
        for (const auto& wc : path)
        {
            qPath.push_back(QChar(wc));
        }
        qPath.replace("/", "\\\\");

        ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        qParams.push_back(qPath);
        pProcessCad2D->sendCommand(985, qParams);
    }
}

// 快速微连
void setFastMicroConnect()
{
    LOG_INFO("");
    QStringList params;
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    params.push_back("0");
    pProcessCad2D->sendCommand(986, params);

    //临时解决没有收到125问题
    QStringList param;
    auto rect = pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->CalDrawRect();
    param.push_back(QString::number((double)rect.Xmax / DATA_UNIT));//maxX
    param.push_back(QString::number((double)rect.Ymax / DATA_UNIT));//maxY
    param.push_back(QString::number((double)rect.Xmin / DATA_UNIT));//minX
    param.push_back(QString::number((double)rect.Ymin / DATA_UNIT));//minY
    pProcessCad2D->sendCommand(125, param);
}

// 焦点测试用
void saveAsNc()
{
    LOG_INFO("");

    QStringList params;
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");

    //找到正确的文件夹目录
    QString dir;

    //当前exe所在目录
    QString path = QCoreApplication::applicationDirPath();
    dir = path;
    int index = dir.lastIndexOf('/');
    if (index != -1) {
        dir = dir.left(index);
    }
    dir.append("/temp/temp.nsln");
    QFileInfo fileInfo(dir);
    if (!fileInfo.exists()) {
        dir = path;
        int index = dir.lastIndexOf('/');
        if (index != -1) {
            dir = dir.left(index);
        }
        dir.append("/x64/Release/temp/temp.nsln");
    }

    params.push_back(dir);
    params.push_back("1");
    pProcessCad2D->sendCommand(988, params);
}

// 开始切割
void startTracing()
{
    LOG_INFO("");
	g_isProcessing = true;

    // 显示透明蒙版，阻止用户操作（只遮挡按钮区域，不遮挡画布）
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        return;
    }
    pProcessCad2D->SetButtonLockStd(1);
}

// 生成数据
void createDataStream()
{
    LOG_INFO("");

    if (ElementBase::GetAlgorithmRunStd() != 0)
    {
        LOG_WARNING("createDataStream, ElementBase::GetAlgorithmRunStd() != 0");
        return;
    }

    ElementBase::SetAlgorithmRunStd(1);
    ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
    if (!pProcessCad2D) {
        LOG_ERROR("Failed to get ProcessCad2D module");
        ElementBase::SetAlgorithmRunStd(0);
        return;
    }

    // if (params.size() > 2 && params[1] == L"1")  pProcessCad2D->update_location;//不在参考柏楚

    pProcessCad2D->update_location_default();  //是点击开始加工按钮的话才更新位置（使用默认坐标0,0）
    pProcessCad2D->Qml_cmd("zoom_type##drawdatarange");

    g_isActualCutting = true; // 设置为实际切割模式
    g_isSelectProcessClicked = pProcessCad2D->try_get_ini_para("m_nEnableSelProcess", "0").toInt();
    while (g_saveFileThreadAlive == 1) QThread::msleep(10);
    std::thread trd(saveFileThread);
    trd.detach();
    pProcessCad2D->createData();
    ElementBase::SetAlgorithmRunStd(0);
    startTracing();
}

// 选中轮廓
void setCuttingStream(const std::vector<std::wstring>& params)
{
	// 打印参数信息
	{
		QString paramsStr;
		for (size_t i = 0; i < params.size(); ++i) {
			if (i > 0) paramsStr += "; ";
			paramsStr += QString::fromStdWString(params[i]);
		}
		LOG_INFO(QString("params=[%2]").arg(paramsStr).toStdString());
	}

    if (ElementBase::GetAlgorithmRunStd() != 0 || g_isRunning)
    {
        LOG_WARNING(QString("选中轮廓, ElementBase::GetAlgorithmRunStd() = %1; g_isRunning = %2").
            arg(ElementBase::GetAlgorithmRunStd()).arg(g_isRunning).toStdString());
        return;
    }

    //进入选中加工模式
    if (params.size() > 2)
    {
        //自主选点
        if (params[0] == L"0")
        {
            ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
            //pProcessCad2D->_sources.value(pProcessCad2D->m_strCurSelCadId)->break_sel_group(0);
            pProcessCad2D->Qml_cmd("SelectProcess");
        }
        else if (params[0] == L"1")//选择加工的断点加工
        {
        }
    }
}

void getCmd(int32_t cmd, const std::vector<std::wstring>& params)
{
    switch (cmd)
    {
    case CMD_CODE_OPEN_FILE_WIN: // 打开选择加工文件窗口
        openDxf();
        break;

    case CMD_CODE_OPEN_NC_FILE: // 排产管理打开文件到画布
        openNcFile(params);
        break;

    case CMD_CODE_SIM_START: // 开始模拟加工
        simulationNc();
        break;

    case CMD_CODE_SET_LASER_HEAD: // 设置激光头位置
        setPostion(params);
        break;

    case CMD_CODE_STOP_WORK: // 停止跟踪/加工
        stopTracing();
        break;

    case CMD_CODE_OPEN_SHOW_GRAPH: // 直接打开图纸并显示
        if (g_isRunning) break;
        g_isRunning = true;
        openPrjNoDlg(params);
        g_isRunning = false;
        break;

    case CMD_CODE_SET_REMOVE_DREGS: // 设置除渣
        setDeslagging();
        break;

    case CMD_CODE_GET_FRAME_SIZE: // 获取边框
        getNestPartSize();
        break;

    case CMD_CODE_SET_SIM_SPEED: // 设置模拟加工速度
        setSimSpeed(params);
        break;

    case CMD_CODE_SIM_STOP: // 停止模拟加工
        stopNcSim();
        break;

    case CMD_CODE_OPEN_FILE_DLG: // 排产管理打开的窗口
        openFileDlg();
        break;

    case CMD_CODE_SET_NC_PIC: // 排产管理用
        setNcPic(params);
        break;

    case CMD_CODE_GET_ACTIVE_LAYER_NUM: // 获取所有激活的图层号
        getAllLayer();
        break;

    case CMD_CODE_GET_CUT_INFO: // 得到切割信息
        getCuttingInfo();
        break;

    case CMD_CODE_USE_MICRO_CONNECT: // 是否启用微连
        bUseMicroConnect();
        break;

    case CMD_CODE_GET_PART_FILES: // 排产管理用
        getPartFiles(params);
        break;

    case CMD_CODE_FAST_MICRO_CONNECT: // 快速微连
        setFastMicroConnect();
        break;

    case CMD_CODE_SAVE_AS_NC: // 焦点测试用
        saveAsNc();
        break;

    case CMD_CODE_START_TRACING: // 开始切割
        startTracing();
        break;

    case CMD_CODE_GEN_DATA: // 生成数据
        createDataStream();
        break;

    case CMD_CODE_GEN_CUT_DATA: // 选中轮廓
        setCuttingStream(params);
        break;

    default:
        break;
    }
}

MicroParam makeMircoParam(BaseModule* pModule)
{
    if (!pModule) {
        LOG_ERROR("pModule is null in makeMircoParam");
        return MicroParam();
    }
    
    //修改起点至微连处
    int m_bAutoMicroChangeStart = pModule->try_get_ini_para("m_bAutoMicroChangeStart", "1").toInt();
    //微连处添加引线
    int m_bAutoMicroAddLeadLine = pModule->try_get_ini_para("m_bAutoMicroAddLeadLine", "1").toInt();
    //微连长度
    double m_bAutoMicroLen = pModule->try_get_ini_para("m_bAutoMicroLen", "10").toDouble();
    //微连类型
    int m_nMicroConnectType = pModule->try_get_ini_para("m_nMicroConnectType", "1").toInt();
    //微连数量
    int m_nAutoMicroCount = pModule->try_get_ini_para("m_nAutoMicroCount", "1").toInt();
    //微连间隔
    double m_dAutoMicroSpace = pModule->try_get_ini_para("m_dAutoMicroSpace", "10").toDouble();
    //拐角不微连
    int m_nAutoMicroCorner = pModule->try_get_ini_para("m_nAutoMicroCorner", "1").toInt();
    //最大夹角
    double m_dAutoMicroCornerMaxAngle = pModule->try_get_ini_para("m_dAutoMicroCornerMaxAngle", "10").toDouble();
    //避让长度
    double m_dAutoMicroCornerAvoidLen = pModule->try_get_ini_para("m_dAutoMicroCornerAvoidLen", "10").toDouble();
    //零件内轮廓应用范围-小
    int m_nEnableInsideSmall = pModule->try_get_ini_para("m_nEnableInsideSmall", "1").toInt();
    //零件内轮廓应用范围-中
    int m_nEnableInsideMiddle = pModule->try_get_ini_para("m_nEnableInsideMiddle", "1").toInt();
    //零件内轮廓应用范围-大
    int m_nEnableInsideLarge = pModule->try_get_ini_para("m_nEnableInsideLarge", "1").toInt();
    //零件外轮廓应用范围-小
    int m_nEnableOutsideSmall = pModule->try_get_ini_para("m_nEnableOutsideSmall", "1").toInt();
    //零件外轮廓应用范围-中
    int m_nEnableOutsideMiddle = pModule->try_get_ini_para("m_nEnableOutsideMiddle", "1").toInt();
    //零件外轮廓应用范围-大
    int m_nEnableOutsideLarge = pModule->try_get_ini_para("m_nEnableOutsideLarge", "1").toInt();
    //小轮廓最大宽度
    double m_dMicroSmallMaxWidth = pModule->try_get_ini_para("m_dMicroSmallMaxWidth", "10").toDouble();
    //小轮廓最大高度
    double m_dMicroSmallMaxHeight = pModule->try_get_ini_para("m_dMicroSmallMaxHeight", "10").toDouble();
    //大轮廓最小宽度
    double m_dMicroLargeMinWidth = pModule->try_get_ini_para("m_dMicroLargeMinWidth", "10").toDouble();
    //大轮廓最小高度
    double m_dMicroLargeMinHeight = pModule->try_get_ini_para("m_dMicroLargeMinHeight", "10").toDouble();

    MicroParam microSetting;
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

    return microSetting;
}

RingCutParam makeRingCutParam(BaseModule* pModule)
{
    if (!pModule) {
        LOG_ERROR("pModule is null in makeRingCutParam");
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

std::vector<CDraw*> collectCurvesWithComp(QList<CDraw*>& selList)
{
    std::vector<CDraw*> curvesWithComp;

    foreach(auto pDraw, selList)
    {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in collectCurvesWithComp");
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_CURVE ||
            pDraw->getDrawType() == DRAWTYPE_CIRCLE ||
            pDraw->getDrawType() == DRAWTYPE_ELLIPSE)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (pCurve)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);
                if (pCurve)
                {
                    auto comps = pCurve->getCompensateList();
                    if (!comps.empty())
                    {
                        curvesWithComp.push_back(pCurve);
                    }
                }
            }
        }
    }

    return curvesWithComp;
}

std::vector<CDraw*> collectCurvesWithCompAndLead(QList<CDraw*>& selList)
{
    std::vector<CDraw*> curvesWithCompAndLead;

    foreach(auto pDraw, selList)
    {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in collectCurvesWithCompAndLead");
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_CURVE ||
            pDraw->getDrawType() == DRAWTYPE_CIRCLE ||
            pDraw->getDrawType() == DRAWTYPE_ELLIPSE)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (pCurve)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);
                if (pCurve)
                {
                    auto comps = pCurve->getCompensateList();
                    bool hasComp = !comps.empty();
                    bool hasLead = false;

                    for (auto comp : comps)
                    {
                        auto c1 = comp->getLeadInCount();
                        auto c2 = comp->getLeadOutCount();

                        hasLead = c1 > 0 || c2 > 0;
                    }

                    if (hasComp && hasLead)
                    {
                        curvesWithCompAndLead.push_back(pCurve);
                    }
                }
            }
        }
    }

    return curvesWithCompAndLead;
}

std::vector<CDraw*> collectCurvesWithLead(QList<CDraw*>& selList)
{
    std::vector<CDraw*> curvesWithLead;

    foreach(auto pDraw, selList)
    {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in collectCurvesWithLead");
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_CURVE ||
            pDraw->getDrawType() == DRAWTYPE_CIRCLE ||
            pDraw->getDrawType() == DRAWTYPE_ELLIPSE)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (pCurve)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);
                if (pCurve)
                {
                    auto eles = pCurve->GetEleList();

                    bool hasLead = false;

                    for (auto ele : eles)
                    {
                        auto c1 = ele->getLeadInCount();
                        auto c2 = ele->getLeadOutCount();

                        hasLead = c1 > 0 || c2 > 0;
                    }

                    if (hasLead)
                    {
                        curvesWithLead.push_back(pCurve);
                    }
                }
            }
        }
    }

    return curvesWithLead;
}

ProcessCad2D::ProcessCad2D(QString name)
    :BaseModule(name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());

    // 注册 QList<Curve*> 元类型，用于信号槽传递
    qRegisterMetaType<QList<Curve*>>("QList<Curve*>");

    // 注册QML的CAD对象，这样QML部分，直接就可以使用JHCad2D控件
    qmlRegisterType<ProcessQmlCad2d>("YS.ProcessCad2D", 1, 0, "YSProcessCad2D");
    LOG_INFO("QML type registered");

    // 注册一个文件操作对象
}

ProcessCad2D::~ProcessCad2D()
{
    LOG_INFO("");

    vlog(tr("软件关闭，自动保存当前数据"));
    auto_save_file();

    //清理模拟进度定时器
    if (m_simulateProgressTimer != nullptr) {
        m_simulateProgressTimer->stop();
        delete m_simulateProgressTimer;
        m_simulateProgressTimer = nullptr;
    }
}

void ProcessCad2D::init()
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

    //设置定时器
    m_smoothTimer = new QTimer(this);
    if (m_smoothTimer) {
        m_smoothTimer->setInterval(10);
        QObject::connect(m_smoothTimer, SIGNAL(timeout()),
            this, SLOT(checkProcess()));
    } else {
        LOG_ERROR("Failed to create m_smoothTimer");
    }

    CurveOptm cvoptm;
    cvoptm.IAddFuncPtr((uint64_t)getCmd);

    set_ini_para("m_nCamType", "1");//通知上位机运行的是自研CAM
    return;
}

void ProcessCad2D::handle_cmd(QString cmd)
{
    QStringList list = cmd.split("##");
    if (list.at(0) == "dxf_thumbnali") {
        LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
        send_cmd("craftexpress", "preview_cad_2d##thumbnali_end");
    }
    else if (list.at(0) == "close_win") {
        LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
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
    else if (list.at(0) == "NestCad2D") {
        NestCad2D_cmd(cmd.mid(11));
    }
    else if (list.at(0) == "VisionCad2D") {
        VisionCad2D_cmd(cmd.mid(13));
    }
    else if (list.at(0) == "showjumppath") {//显示空走路径
        LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
        CDraw::SetShowJumpPath(list.at(1).toShort());
    }
    else if (list.at(0) == "cmdpos") {//刷新CAD坐标
        LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
        int nAxisNum = list.at(list.count() - 1).toInt();
        double m_nCurPos[6];
        for (int i = 1; i < nAxisNum; i++) {
            m_nCurPos[i - 1] = list.at(i).toInt();
        }
        MPoint pt(m_nCurPos[0], m_nCurPos[1]);
        if (m_strCurSelCadId == "") {
            return;
        }
        _draws.value(m_strCurSelCadId)->SetCurLaserPos(MPoint(m_nCurPos[0], m_nCurPos[1]));
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "ParamMge") {
        ParamMge_cmd(cmd.mid(10));
    }
    else if (list.at(0) == "key") {
        LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());
        if (list.at(1) == "DEL") {
            if (ElementBase::GetEnableEditPoint() == 1) {
                _sources.value(m_strCurSelCadId)->DeleteSelDrawPoint();
            }
            else {
                if (_sources.value(m_strCurSelCadId)->m_SelList.count() != 0) {
                    _sources.value(m_strCurSelCadId)->DeleteSelDraw();
                    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
                }
            }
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
            SetAlgorithmRunStd(1);//打开遮罩
            _sources.value(m_strCurSelCadId)->MoveBake();
            SetAlgorithmRunStd(0);
            _sources.value(m_strCurSelCadId)->update();
            SetAlgorithmRunStd(0);//关闭遮罩
        }
        else if (list.at(1) == "CY") {
            SetAlgorithmRunStd(1);//打开遮罩
            _sources.value(m_strCurSelCadId)->MoveForward();
            SetAlgorithmRunStd(0);
            _sources.value(m_strCurSelCadId)->update();
            SetAlgorithmRunStd(0);//关闭遮罩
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
        else if (list.at(1) == "T") {
            _curve_optimize("straighten");
        }
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "update_function_progress") {
        emit m_trans->update_function_progress(list.at(1).toDouble());
    }
    else if (list.at(0) == "update_use_time") {
        emit m_trans->updata_cur_time(QVariantList() << list.at(1));
    }
}

void ProcessCad2D::craftexpress_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

    QStringList list = cmd.split("##");
    if (list.at(0) == "set_cur_cadname") {
        m_strCurSelCadId = list.at(1);
    }
    else if (list.at(0) == "refresh_fill") {
        refresh_fill(m_strCurSelCadId, (_sources.value(m_strCurSelCadId)->m_pLayerInfo));
    }
    else if (list.at(0) == "creat_yst_file") {
        //在Project目录下创建加工文件
        //emit m_trans->update_file_trans_progress(0.1);
        //creat_yst_file(0);//创建YST格式文件

        send_cmd("communicate_mge", "PreviewCad2D##send_process_toArm");
    }

    return;
}

void ProcessCad2D::Qml_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

    QStringList list = cmd.split("##");
    if (list.at(0) == "update") {
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "testing") {
    }
    else if (list.at(0) == "run") {
        _sources.value(m_strCurSelCadId)->SetSystemProcessStd(1);
        int nCurrentPos[6] = { 0 };
        QList<MPoint> ptAllList;//存放整个CAD图所有节点
        int nLen = _sources.value(m_strCurSelCadId)->m_DrawList.count();
        for (int i = 0; i < nLen; i++) {
            auto pDraw = _sources.value(m_strCurSelCadId)->m_DrawList[i];
            QList<MPoint> ptList;
            pDraw->GetAllPoint(ptList);//获取单个CDraw的节点
            ptList.removeAt(0);
            for (auto pt : ptList) {
                ptAllList.append(pt);
            }
            if ((i + 1) <= nLen - 1) {
                ptAllList.append(_sources.value(m_strCurSelCadId)->m_DrawList[i + 1]->GetFirstPoint());
            }

        }
        if (m_nCurrentPointIndex < (unsigned int)ptAllList.count()) {
            MPoint newPt = ptAllList[m_nCurrentPointIndex];//根据轨迹跟踪段号，把节点坐标传到SetCurrentProcessStd
            nCurrentPos[0] = newPt.x();
            nCurrentPos[1] = newPt.y();
        }
        m_nCurrentPointIndex++;
        _sources.value(m_strCurSelCadId)->SetCurrentProcessStd_Single(0, m_nCurrentPointIndex, nCurrentPos, 6);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "SelectProcess") {//选中加工
        _operates.value(m_strCurSelCadId)->change_style("SelectProcess");
    }
    else if (list.at(0) == "edit_point") {
        int nLen = list.count();
        QString strType;
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _edit_point(strType);
    }
    else if (list.at(0) == "stop") {
        _sources.value(m_strCurSelCadId)->SetSystemProcessStd(0);
        m_nCurrentPointIndex = 0;
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "auto_save_yzt") {
        auto_save_file();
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
        emit m_trans->update_slider_tech(nType); //切换rightbar加工参数栏
        //根据不同工艺判断是否要处理填充数据
        //craftexpress_cmd("refresh_fill");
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
        //        QPoint curPt = QPoint(list.at(1).toInt(), list.at(2).toInt());
        //        _draws.value(m_strCurSelCadId)->SetCurLaserPos(curPt);
        int pCurrentPos[4];
        pCurrentPos[0] = list.at(1).toInt();
        pCurrentPos[1] = list.at(2).toInt();
        update_current_pos(pCurrentPos, 2);
    }
    else if (list.at(0) == "open_setting") {
        QStringList params;
        sendCommand(1, params);
        emit m_trans->qml_FinishDraw();
    }
    else if (list.at(0) == "openfile") {
        QString strpath = list.at(1).mid(8);
        QStringList strNameList = strpath.split("/");
        QString strName = strNameList[strNameList.count() - 1];
        set_ini_para("m_strCurFileName_bk", strName);
        int nImportDefaultLayer = try_get_ini_para("m_nImportDefaultLayer", "0").toInt();

        // 检查是否是openNcFile调用（需要直接导入到画布）
        bool isOpenNcFile = (list.count() > 2 && list.at(2) == "openNcFile");

        // 如果是openNcFile，先清空画布
        if (isOpenNcFile) {
            _sources.value(m_strCurSelCadId)->RemoveAllCadData();
        }
        else {
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
        }

        if (list.at(1).indexOf(".yzt") != -1) {
            QList<CDraw*> tClipList;
            _sources.value(m_strCurSelCadId)->ReadDataFile(strpath, tClipList);
            int nLen = tClipList.count();
            for (int i = 0; i < nLen; i++) {
                CDraw* pDraw = tClipList[i];
                if (pDraw == nullptr) {
                    LOG_WARNING("pDraw == nullptr");
                    continue;
                }
                if (isOpenNcFile) {
                    // 直接添加到DrawList
                    _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
                }
                else {
                    _sources.value(m_strCurSelCadId)->AddSelectDraw(pDraw);
                }
            }
            tClipList.clear();
        }
        else {
            QString strFile = strpath;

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

            foreach(auto pDraw, convertData) {
                pDraw->SetDrawPen(CDraw::GetCadColor(nImportDefaultLayer).name(), nImportDefaultLayer);
                if (isOpenNcFile) {
                    // 直接添加到DrawList
                    _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
                }
                else {
                    _sources.value(m_strCurSelCadId)->AddSelectDraw(pDraw);
                }
            }
            convertData.clear();
        }

        if (isOpenNcFile) {
            // 直接导入模式：添加到撤销列表并更新显示
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId, 0);
            _sources.value(m_strCurSelCadId)->update();

            // 自动定位
            _sources.value(m_strCurSelCadId)->SelectAll();
            update_location();
            _sources.value(m_strCurSelCadId)->ClearAllSelect();

            // 初始化选择视图并刷新显示（放在最后）
            _sources.value(m_strCurSelCadId)->init_selectView();
            _sources.value(m_strCurSelCadId)->update();
        }
        else {
            // 普通导入模式：需要用户点击确认
            _sources.value(m_strCurSelCadId)->OnEditCopy_import(1);
            _sources.value(m_strCurSelCadId)->ClearAllSelect();
        }
    }
    else if (list.at(0) == "sort") {//排序功能
        auto strType = list.at(1);
        if (strType != "manual") {
            SetAlgorithmRunStd(1);//打开遮罩
        }
        _sort(strType);
    }
    else if (list.at(0) == "remove_cad") {
        QString strCurCadName = list.at(1);
        QString strAddDoDir = m_strYztPath + strCurCadName + "/AddDo";
        clearDiretory(strAddDoDir);
        release_qmlcad(_qmlcad_hash.value(list.at(1)), list.at(1));
    }
    else if (list.at(0) == "savefile") {
        QString strDisk;
        QStringList listDiskName;
        foreach(const QStorageInfo & storage, QStorageInfo::mountedVolumes())
        {
            listDiskName << storage.rootPath();
        }
        if (listDiskName.count() != 0) {
            strDisk = listDiskName[0];//存储第一个盘符
        }

        QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
        QString strProjectPath = try_get_ini_para("m_strProjectPath", "").toString();
        QDir tdir(strProjectPath);
        if (tdir.exists() == false) {
            vlog(tr("目录:") + strProjectPath + tr(" 不存在,重新创建"));
            //检查各级目录是否存在
            QString strTemp;
            bool bMake = false;
            int nMakeRes = 0;
            QStringList strlist = strProjectPath.split("/");
            //检测盘符是否存在，盘符不存在则存放在系统第一个盘符

            int nLen = strlist.count();
            for (int i = 0; i < nLen; i++) {
                strTemp += strlist[i];
                QDir tmpDir(strTemp);
                if (tmpDir.exists() == false) {
                    if (i == 0) {
                        strTemp = strDisk;
                    }
                    else {
                        bMake = tmpDir.mkdir(strTemp);
                        if (bMake == false) {
                            nMakeRes++;
                        }
                    }
                }
                if (i != nLen - 1) {
                    strTemp += "/";
                }
            }
            if (nMakeRes != 0) {
                vlog(tr("目录:") + strProjectPath + tr(" 创建失败"));
            }
            else {
                vlog(tr("目录:") + strProjectPath + tr(" 创建成功"));
            }
        }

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
            QString strfile = strProjectPath + strCurFileName + ".yzt";
            _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
            show_info_mesgbox(tr("保存文件") + strCurFileName + ".yzt", tr("文件保存完成，再次打开程序时会自动加载\n") + tr("文件保存路径为:") + strfile);
            _sources.value(m_strCurSelCadId)->m_nFinishSaveFile = 1;
            set_ini_para("m_nFinishSaveFile", "1");
        }

        auto_save_file();
    }
    else if (list.at(0) == "save_file_and_open_yzt") {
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
            send_cmd("MaxLaserCam", "ProcessCad2D##save_file_and_open_yzt");
        }
        else {
            if (_sources.value(m_strCurSelCadId)->m_DrawList.count() != 0) {
                QString strfile = strProjectPath + strCurFileName + ".yzt";
                _sources.value(m_strCurSelCadId)->WriteDataFile(strfile);
                show_info_mesgbox(tr("保存文件") + strCurFileName + ".yzt", tr("文件保存完成，再次打开程序时会自动加载\n") + tr("文件保存路径为:") + strfile);
                _sources.value(m_strCurSelCadId)->m_nFinishSaveFile = 1;
                set_ini_para("m_nFinishSaveFile", "1");
                emit m_trans->open_import_manage_yzt();
            }
            else {
                emit m_trans->open_import_manage_yzt();
            }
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
            QDir projectPath(m_strYztPath);
            if (projectPath.exists() == false) {
                projectPath.mkdir(m_strYztPath);
            }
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
            auto_read_file();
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
            vlog(tr("绘制矩形"));
        }
        else if (strType == "Square") {
            vlog(tr("绘制正方形"));
        }
        else if (strType == "ArcRectangle") {
            vlog(tr("绘制圆角矩形"));
        }
        else if (strType == "RunwayRectangle") {
            vlog(tr("绘制跑道矩形"));
        }
        else if (strType == "Circle") {
            vlog(tr("绘制圆形"));
        }
        else if (strType == "Ellipse") {
            vlog(tr("绘制椭圆"));
        }
        else if (strType == "3PtArc") {
            vlog(tr("绘制3点圆弧"));
        }
        else if (strType == "Ellipse") {
            vlog(tr("绘制椭圆"));
        }
        else if (strType == "ScanArc") {
            vlog(tr("绘制扫描圆弧"));
        }
        else if (strType == "Polyline") {
            vlog(tr("绘制连续多线段"));
        }
        else if (strType == "Singleline") {
            vlog(tr("绘制单线段"));
        }
        else if (strType == "Spline") {
            vlog(tr("绘制曲线"));
        }
        else if (strType == "Point") {
            vlog(tr("绘制点"));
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
    else if (list.at(0) == "stop_tracing")
    {
        //停止进度监控定时器
        if (m_simulateProgressTimer != nullptr) {
            m_simulateProgressTimer->stop();
            qDebug() << "手动停止进度监控定时器";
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

        SetAlgorithmRunStd(1);//打开遮罩
        _chamfer(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _make_array(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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
        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("size_modify");//lxz
        int nLen = _sources.value(m_strCurSelCadId)->m_SelList.size();
        for (int i = 0; i < nLen; i++) {
            CDraw* pDraw = _sources.value(m_strCurSelCadId)->m_SelList[i];
            //pDraw->TransMove(int(xoffset*1000),int(yoffset*1000));
            pDraw->TransDrag(xratio, yratio, nScaleCenterX, nScaleCenterY);

            //重新简化字体 - 文字类型现在使用 m_TextPath 保存
            if (pDraw->getDrawType() == DRAWTYPE_TEXT) {
                // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理
            }
        }
        //_sources.value(m_strCurSelCadId)->source_unlock("size_modify");//lxz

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
        //_sort("short_path");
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

        QStringList list = strType.split("##");
        if (list.size() > 0)
        {
            if (list.at(0) != "clear_flycut") {
                SetAlgorithmRunStd(1);//打开遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _coedge(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _operator_dir(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _interface_cut(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _ring_cut(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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

        SetAlgorithmRunStd(1);//打开遮罩
        _bridge(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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
        SetAlgorithmRunStd(1);//打开遮罩
        _cool_point(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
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
        m_nOpenWatch = list.at(1).toInt();
        //        if (list.at(1) == "1")
        //        {
        //            set_ini_para("m_nImportFileType", "0");
        //        }
        //        else
        //        {
        //            set_ini_para("m_nImportFileType", "2");
        //        }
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
    else if (list.at(0) == "template") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }
        _template(strType);
    }
    else if (list.at(0) == "compensation") {
        int nLen = list.count();
        QString strType = "";
        for (int i = 1; i < nLen; i++) {
            strType += list.at(i);
            if (i != nLen - 1) {
                strType += "##";
            }
        }

        SetAlgorithmRunStd(1);//打开遮罩
        _compensation(strType);
        SetAlgorithmRunStd(0);//关闭遮罩
    }
    return;
}

void ProcessCad2D::ParamMge_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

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

void ProcessCad2D::FileMgeCad2D_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

    QStringList list = cmd.split("##");
    if (list.at(0) == "send_data") {
        QString strfile = list.at(1);
        import_file(strfile);
    }
    else if (list.at(0) == "cover_data") {
        QString strfile = list.at(1);
        import_file_cover(strfile);
    }
    else if (list.at(0) == "inform_hmi") {
        QStringList params;
        QString filePath = list.at(1);
        filePath.replace("/", "\\\\");
        params.push_back(filePath);
        sendCommand(132, params);
    }
}

void ProcessCad2D::NestCad2D_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

    QStringList list = cmd.split("##");
    if (list.at(0) == "send_data") {
        QString strfile = list.at(1);
        import_nest_file(strfile, list.at(2));
    }
}

void ProcessCad2D::VisionCad2D_cmd(QString cmd)
{
    LOG_INFO(QString("cmd = %1").arg(cmd).toStdString());

    QStringList list = cmd.split("##");
    if (list.at(0) == "send_data") {
        QString strfile = list.at(1);
        import_vision_file(strfile, list.at(2));
    }
}

/** 初始化QML端的CAD对象，分配对应的资源
 * @brief Cad2D::init_qmlcad
 * @param qmlcad
 * @param name
 */
void ProcessCad2D::init_qmlcad(ProcessQmlCad2d* qmlcad, QString name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    if (!qmlcad) {
        LOG_ERROR("qmlcad is null");
        return;
    }

    //[1] 创建配套的资源组件
    ProcessDataOperate* operate = new ProcessDataOperate(name);
    ProcessDataDraw* draw = new ProcessDataDraw(name);
    ProcessDataSource* source = new ProcessDataSource(name);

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
    connect(source, &DataSource::modify_speed, draw, &DataDraw::modify_speed, Qt::QueuedConnection);
    connect(source, &DataSource::set_cursor, qmlcad, &ProcessQmlCad2d::set_cursor, Qt::QueuedConnection);

    connect(source, &DataSource::add_new_do, this, &ProcessCad2D::add_new_do, Qt::QueuedConnection);
    connect(source, &DataSource::setFinishSaveFile, this, &ProcessCad2D::setFinishSaveFile, Qt::QueuedConnection);
    connect(source, &DataSource::update_work_path_len, this, &ProcessCad2D::update_work_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::update_fastmove_path_len, this, &ProcessCad2D::update_fastmove_path_len, Qt::QueuedConnection);
    connect(source, &DataSource::layer_clearall, this, &ProcessCad2D::layer_clearall, Qt::QueuedConnection);
    connect(operate, &DataOperate::update_cur_filename, this, &ProcessCad2D::update_cur_filename, Qt::QueuedConnection);
    connect(source, &DataSource::layer_add, this, &ProcessCad2D::layer_add, Qt::QueuedConnection);
    bool connected = connect(source, &DataSource::set_algorithm_run_std, this, &ProcessCad2D::SetAlgorithmRunStd, Qt::QueuedConnection);
    if (!connected) {
        LOG_ERROR("CRITICAL: ProcessCad2D failed to connect set_algorithm_run_std signal!");
    }
    connect(source, &DataSource::updata_progress_dxf, this, &ProcessCad2D::updata_progress_dxf, Qt::QueuedConnection);
    connect(source, &DataSource::set_text_by_cpp, this, &ProcessCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(operate, &DataOperate::set_text_by_cpp, this, &ProcessCad2D::set_text_by_cpp, Qt::QueuedConnection);
    connect(source, &DataSource::set_image, this, &ProcessCad2D::set_image, Qt::QueuedConnection);
    connect(source, &DataSource::property_type, this, &ProcessCad2D::property_type, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_edit_text, this, &ProcessCad2D::qml_edit_text, Qt::QueuedConnection);
    connect(operate, &DataOperate::setStopPos, this, &ProcessCad2D::setStopPos, Qt::QueuedConnection);
    connect(operate, &DataOperate::setMovePos, this, &ProcessCad2D::setMovePos, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_FinishDraw, this, &ProcessCad2D::qml_FinishDraw, Qt::QueuedConnection);
    connect(operate, &DataOperate::qml_fresh_parameter, this, &ProcessCad2D::qml_fresh_parameter, Qt::QueuedConnection);
    connect(operate, &DataOperate::measure_dist_result, this, &ProcessCad2D::measure_dist_result, Qt::QueuedConnection);
    connect(operate, &DataOperate::measure_curve_result, this, &ProcessCad2D::measure_curve_result, Qt::QueuedConnection);
    connect(operate, &DataOperate::leader_line, this, &ProcessCad2D::operate_leader_line, Qt::QueuedConnection);
    connect(operate, &DataOperate::finish_draw_ellipse, this, &ProcessCad2D::finish_draw_ellipse, Qt::QueuedConnection);
    connect(source, &DataSource::finish_draw_text, this, &ProcessCad2D::finish_draw_text, Qt::QueuedConnection);
    connect(operate, &DataOperate::createCutData, this, &ProcessCad2D::createCutDataSlot, Qt::QueuedConnection);
    connect(operate, &DataOperate::createCutDataWithCurveList, this, &ProcessCad2D::createCutDataWithCurveListSlot, Qt::QueuedConnection);

    connect(draw, &DataDraw::template_clearall, this, &ProcessCad2D::template_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_add, this, &ProcessCad2D::template_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_delete, this, &ProcessCad2D::template_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::template_setName, this, &ProcessCad2D::template_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::part_clearall, this, &ProcessCad2D::part_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_add, this, &ProcessCad2D::part_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_delete, this, &ProcessCad2D::part_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::part_setName, this, &ProcessCad2D::part_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::board_clearall, this, &ProcessCad2D::board_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_add, this, &ProcessCad2D::board_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_delete, this, &ProcessCad2D::board_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::board_setName, this, &ProcessCad2D::board_setName, Qt::QueuedConnection);

    connect(draw, &DataDraw::result_clearall, this, &ProcessCad2D::result_clearall, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_add, this, &ProcessCad2D::result_add, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_delete, this, &ProcessCad2D::result_delete, Qt::QueuedConnection);
    connect(draw, &DataDraw::result_setName, this, &ProcessCad2D::result_setName, Qt::QueuedConnection);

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

    return;
}

/** 析构QML的CAD对象，回收对应的资源
 * @brief Cad2D::release_qmlcad
 * @param qmlcad
 * @param name
 */
void ProcessCad2D::release_qmlcad(ProcessQmlCad2d* qmlcad, QString name)
{
    LOG_INFO(QString("name = %1").arg(name).toStdString());
    
    if (!qmlcad) {
        LOG_WARNING("qmlcad is null");
    }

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

    return;
}

void ProcessCad2D::refresh_fill(QString strCurCadName, LayerInfo* tLayerInfo)
{
    LOG_INFO(QString("strCurCadName = %1").arg(strCurCadName).toStdString());
    
    if (!tLayerInfo) {
        LOG_ERROR("tLayerInfo is null");
        return;
    }

    int nMachType = try_get_ini_para("m_nMachType", "0").toInt();

    foreach(auto tNode, tLayerInfo->m_LayerList) {
        if (!tNode) {
            LOG_WARNING("tNode is null in tLayerInfo->m_LayerList");
            continue;
        }
        int nLayer = tNode->m_nLayer;
        int nTech = tNode->m_nTechNameType;
        if (nMachType != 3) {
            if (nTech == 1) {//如果是雕刻工艺
                //获取雕刻精度参数
                //获取当前参数库、材质、工艺名称
                QString str_dEngPrecision, str_nEnableBlank, str_BlankSize;
                QString packname = try_get_module_para("param_mge.ini", "m_strPackName", "").toString();
                QString materialname = try_get_module_para("param_mge.ini", "m_strMaterialName", "").toString();
                QString techname;// = try_get_fp_para(fpconf,"param_mge.ini","m_strTechName","").toString();
                QString path = "";

                //是否启用图层独立参数 启用-1  不启用-0
                int m_nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
                if (m_nUseLayerSelfParam == 0) {
                    path = "TechLibrary/" + packname;
                    str_dEngPrecision = try_get_path_fp_para(path, materialname, "Engraving.ini", "m_dEngPrecision", "0.1").toString(); //
                    str_nEnableBlank = try_get_path_fp_para(path, materialname, "Engraving.ini", "m_nEnableBlank", "0").toString(); //
                    str_BlankSize = try_get_path_fp_para(path, materialname, "Engraving.ini", "m_dBlankSize", "0.1").toString(); //
                    if (str_nEnableBlank == "0") {//使能留白不启用
                        str_BlankSize = "0";
                    }
                }
                else {
                    path = "TechLibrary/" + packname + "/" + materialname;
                    techname = "Engraving";//雕刻
                    str_dEngPrecision = try_get_path_fp_para(path, techname, QString("%1").arg(nLayer) + ".ini", "m_dEngPrecision", "0.1").toString(); //
                    str_nEnableBlank = try_get_path_fp_para(path, techname, QString("%1").arg(nLayer) + ".ini", "m_nEnableBlank", "0").toString(); //
                    str_BlankSize = try_get_path_fp_para(path, techname, QString("%1").arg(nLayer) + ".ini", "m_dBlankSize", "0.1").toString(); //
                    if (str_nEnableBlank == "0") {//使能留白不启用
                        str_BlankSize = "0";
                    }
                }
                _sources.value(strCurCadName)->FillLayerDraw(nLayer, str_dEngPrecision.toDouble(), str_BlankSize.toDouble());
            }
        }
    }
}

/**
 * @brief Cad2D::append_draw
 * @param strCurCadName
 */
void ProcessCad2D::append_draw(QString strCurCadName, CDraw* pDraw)
{
    LOG_INFO(QString("strCurCadName = %1").arg(strCurCadName).toStdString());
    
    if (!pDraw) {
        LOG_ERROR("pDraw is null");
        return;
    }

    _sources.value(strCurCadName)->m_DrawList.append(pDraw);
}

void ProcessCad2D::input_clip_list(QString strCurCadName) {
    LOG_INFO(QString("strCurCadName = %1").arg(strCurCadName).toStdString());

    _sources.value(strCurCadName)->InputClipList();
}

void ProcessCad2D::init_paint_para(DataSource* pSource)
{
    LOG_INFO("");
    
    if (!pSource) {
        LOG_ERROR("pSource is null");
        return;
    }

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
    ElementBase::SetClrFlycutOff(QColor(try_get_ini_para("m_strFlycutOffClr", "#000000").toString()));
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
    ElementBase::SetClrAxisLine(QColor(try_get_ini_para("m_strAxisLineClr", "#ffffff").toString()));
    ElementBase::SetClrCadInfo(QColor(try_get_ini_para("m_strCadInfoClr", "#ffffff").toString()));
    ElementBase::SetClrCadWorkFrame(QColor(try_get_ini_para("m_strCadWorkFrameClr", "#ffffff").toString()));
    return;
}

void ProcessCad2D::import_file(QString strfile)
{
    LOG_INFO(QString("strfile = %1").arg(strfile).toStdString());

    QList<CDraw*> tClipList;
    int nImportFileType = try_get_ini_para("m_nImportFileType", "0").toInt();
    if (m_nOpenWatch == 2) {
        nImportFileType = 3;
    }
    _sources.value(m_strCurSelCadId)->RemoveClipElement();
    _sources.value(m_strCurSelCadId)->ClearAllSelect();
    if (nImportFileType == 1 || nImportFileType == 2) {//清空原数据
        _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    }
    _sources.value(m_strCurSelCadId)->ReadDataFile(strfile, tClipList);
    int nLen = tClipList.count();
    for (int i = 0; i < nLen; i++) {
        CDraw* pDraw = tClipList[i];
        if (pDraw == nullptr) {
            LOG_WARNING("Found nullptr in tClipList during import operation");
            continue;
        }
        if (nImportFileType != 0) {
            _sources.value(m_strCurSelCadId)->m_DrawList.append(pDraw);
        }
        _sources.value(m_strCurSelCadId)->AddSelectDraw(pDraw);
    }
    tClipList.clear();
    if (nImportFileType != 0) {
        _sources.value(m_strCurSelCadId)->updateLayerList();
        if (nImportFileType == 3) {
            update_location();
        }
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

void ProcessCad2D::import_file_cover(QString strfile)
{
    LOG_INFO(QString("strfile = %1").arg(strfile).toStdString());

    _sources.value(m_strCurSelCadId)->ClearAllSelect();
    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    _sources.value(m_strCurSelCadId)->ReadDataFile(strfile, _sources.value(m_strCurSelCadId)->m_DrawList);
    if (true) {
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
}

/** 把套料结果复制到CAD主界面
 * @brief ProcessCad2D::import_nest_file
 * @param strfile 文件路径
 * @param strName 文件名
 */
void ProcessCad2D::import_nest_file(QString strfile, QString strName)
{
    LOG_INFO(QString("strfile = %1, strName = %2").arg(strfile).arg(strName).toStdString());

    _sources.value(m_strCurSelCadId)->RemoveAllCadData();
    _sources.value(m_strCurSelCadId)->ReadDataFile(strfile);
    set_ini_para("m_strCurFileName", strName);
    emit m_trans->qml_fresh_parameter();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void ProcessCad2D::import_vision_file(QString strfile, QString strName)
{
    LOG_INFO(QString("strfile = %1, strName = %2").arg(strfile).arg(strName).toStdString());

    import_nest_file(strfile, strName);
}

/**
 * @brief DataSource::SetDefaultColor
 * @param nType 0.设置黑色主题  1.设置白色主题
 */
void ProcessCad2D::SetDefaultColor(int nType)
{
    LOG_INFO(QString("nType = %1").arg(nType).toStdString());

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

    return;
}

/*********************** 对外数据接口 ***********************/

void ProcessCad2D::clearDiretory(QString strPath)
{
    LOG_INFO(QString("strPath = %1").arg(strPath).toStdString());

    QDir dir(strPath);
    if (!dir.exists()) {
        LOG_WARNING("Directory does not exist: " << strPath.toStdString());
        return;
    }
    
    QFileInfoList fileList = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    foreach(QFileInfo fileInfo, fileList) {
        QString fileName = strPath + "/" + fileInfo.fileName();

        //删除文件
        if (!QFile::remove(fileName)) {
            LOG_WARNING("Failed to delete file: " << fileName.toStdString());
        }
    }

    return;
}

#define CMD_OBJ_SIZE	(2008)
void ProcessCad2D::sendCommand(int32_t cmd, const QStringList& params)
{
    // 打印命令和参数信息
    {
        QString paramsStr;
        for (size_t i = 0; i < params.size(); ++i) {
            if (i > 0) paramsStr += "; ";
            paramsStr += params[i];
        }
        LOG_INFO(QString("cmd=%1, params=%2").arg(cmd).arg(paramsStr).toStdString());
    }

    unsigned char buffer[CMD_OBJ_SIZE];
    memset(buffer, 0, sizeof(buffer));
    uint64_t shift = 0;
    memcpy(buffer + shift, &cmd, sizeof(cmd));
    shift += sizeof(cmd);
    unsigned char* wstrAddr = nullptr;
    uint64_t wstrLength = 0;
    for (const auto& wstr : params)
    {
        if (shift >= CMD_OBJ_SIZE) {
            LOG_WARNING("sendCommand buffer overflow, cmd: " << cmd);
            break;
        }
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

    return;
}

void ProcessCad2D::createData()
{
    LOG_INFO("");

    //获取库地址
    auto pSource = _sources.value(m_strCurSelCadId);
    if (!pSource) {
        LOG_ERROR("pSource is null in createData");
        return;
    }
    
    QList<CDraw*> tSelList;
    foreach(auto pDraw, pSource->m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList");
            continue;
        }
        
        if (g_isSelectProcessClicked == 0)
        {
            tSelList.append(pDraw);
        }
        else if (pDraw->isSelected())
        {
            tSelList.append(pDraw);
        }
    }

    if (tSelList.empty())
    {
        LOG_WARNING("No selected items found in createData, using all DrawList");
        tSelList = pSource->m_DrawList;
        if (tSelList.isEmpty())
        {
            LOG_WARNING("m_DrawList tSelList is Empty");
            return;
        }
    }

    //初始化轨迹跟踪数据
    g_tolLineNum = pSource->CreatLocusData(m_strCurSelCadId.toUInt(), tSelList);
    pSource->SetSystemProcessStd(1);

    //生成加工数据
    CurveOptm cvoptm;
    cvoptm.ICreateData(tSelList, false);

    //显示切割进度 - 初始进度为0
    send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(0.0));
    //显示切割时间 - 初始时间为0
    send_cmd("ProcessCad2D", "update_use_time##00:00:00");

    //启动模拟进度更新 - 使用invokeMethod确保在主线程执行 ，根据全局变量区分模拟加工和实际切割
    QMetaObject::invokeMethod(this, "startSimulateProgressMonitor", Qt::QueuedConnection);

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

    return;
}

void ProcessCad2D::createCutDataSlot(int EntyId, int elemId, int NodeId, int xpos, int ypos, bool bStart)
{
    LOG_INFO(QString("createCutDataSlot called: EntyId=%1, elemId=%2, NodeId=%3, xpos=%4, ypos=%5, bStart=%6")
        .arg(EntyId).arg(elemId).arg(NodeId).arg(xpos).arg(ypos).arg(bStart).toStdString());

    if (!bStart)
    {
        LOG_WARNING(QString("no Start EntyId = %2 elemId = %3 NodeId = %4 ")
            .arg(EntyId).arg(elemId).arg(NodeId).toStdString());

        ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        pProcessCad2D->sendCommand(-3, QStringList()); //启动失败
        pProcessCad2D->sendCommand(1002, QStringList()); //启动失败
        return;
    }

    if (g_isRunning)
    {
        LOG_WARNING(QString("isRunning EntyId = %2 elemId = %3 NodeId = %4 ")
            .arg(EntyId).arg(elemId).arg(NodeId).toStdString());
        return;
    }

    SetAlgorithmRunStd(1);  //开始遮罩

    g_isRunning = true;
    QList<CDraw*> tSelList;
    QList<CDraw*> cutList;
    int entityCount = 0;
    Curve* pCurve = nullptr;
    ElementPolyline* pPolyline = nullptr;
    ElementArc* pArc = nullptr;

    auto src = _sources.value(m_strCurSelCadId);
    if (!src)
    {
        LOG_ERROR(QString("src is empty cutList.size() = %1 EntyId = %2 elemId = %3 NodeId = %4 entityCount = %5").
            arg(cutList.size()).arg(EntyId).arg(elemId).arg(NodeId).arg(entityCount).toStdString());
        g_isRunning = false;
        return;
    }

    foreach(auto pDraw, src->m_DrawList)
    {
        if (entityCount >= EntyId) {
            if (entityCount == EntyId)
            {
                //切断选中的点

                // 判断类型并处理
                Curve* pCurve2 = dynamic_cast<Curve*>(pDraw);
                CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);

                // 检查是否为文本类型
                if (pDraw->getDrawType() == DRAWTYPE_TEXT)
                {
                    // 文字类型现在使用 m_TextPath 保存，不再支持此处理
                    LOG_INFO("TEXT type now uses m_TextPath, skipping legacy processing");
                }
                else if (pGroup)
                {
                    // CGroup 类型：需要找到组内被选中的 Curve 和 Element，从那个位置开始处理
                    LOG_INFO(QString("Processing CGroup, total curves in group: %1").arg(pGroup->getGroupList().size()).toStdString());

                    int elementCount = 0;
                    bool foundStart = false;
                    int curveIndex = 0;

                    for (const auto& draw : pGroup->getGroupList())
                    {
                        Curve* pCurveInGroup = dynamic_cast<Curve*>(draw);
                        if (!pCurveInGroup)
                        {
                            LOG_INFO(QString("Curve %1: not a Curve type, skipping").arg(curveIndex).toStdString());
                            curveIndex++;
                            continue;
                        }

                        auto eles = pCurveInGroup->GetEleList();
                        int eleCountInCurve = eles.size();

                        LOG_INFO(QString("Curve %1: elementCount=%2, eleCountInCurve=%3, elemId=%4")
                            .arg(curveIndex).arg(elementCount).arg(eleCountInCurve).arg(elemId).toStdString());

                        // 如果已经找到起点，直接添加整个 Curve
                        if (foundStart)
                        {
                            LOG_INFO(QString("Curve %1: elementCount=%2, Adding entire curve")
                                .arg(curveIndex).arg(elementCount).toStdString());
                            Curve* pNewCurve = new Curve();
                            pNewCurve->SetEleList(eles);
                            cutList.append((CDraw*)pNewCurve);

                            // 更新 elementCount
                            elementCount += eleCountInCurve;
                        }
                        else
                        {
                            // 检查选中的 elemId 是否在当前 Curve 的范围内
                            if (elementCount <= elemId && elemId < elementCount + eleCountInCurve)
                            {
                                // 找到了！从这个 Curve 的指定位置开始切割
                                LOG_INFO(QString("Found target element in Curve %1! localElemId=%2")
                                    .arg(curveIndex).arg(elemId - elementCount).toStdString());

                                foundStart = true;
                                pCurve = new Curve();

                                int localElemId = elemId - elementCount; // 在当前 Curve 中的相对位置
                                int localElementCount = 0;

                                for (const auto& sec : eles)
                                {
                                    if (localElementCount == localElemId)
                                    {
                                        // 处理选中的元素（支持切割）
                                        MPoint point;
                                        if (sec->getElementType() == ELEMENT_POLYLINE)
                                        {
                                            pPolyline = new ElementPolyline();
                                            auto pPolyline2 = (ElementPolyline*)sec;
                                            if (!pPolyline2)
                                            {
                                                localElementCount++;
                                                continue;
                                            }

                                            int c = pPolyline2->GetPtListCount();
                                            for (int i = 0; i < c; ++i)
                                            {
                                                if (i >= NodeId)
                                                {
                                                    if (i == NodeId)
                                                    {
                                                        point.setX(xpos);
                                                        point.setY(ypos);
                                                    }
                                                    else
                                                    {
                                                        point = pPolyline2->GetPtListNode(i);
                                                    }
                                                    pPolyline->AddPoint(point);
                                                }
                                            }
                                            pCurve->PushBackEleListNode((ElementBase*)pPolyline);
                                        }
                                        else if (sec->getElementType() == ELEMENT_CIRCLE)
                                        {
                                            //整圆变圆弧
                                            pArc = new ElementArc();
                                            ElementCircle* pCircle = (ElementCircle*)sec;
                                            if (!pCircle)
                                            {
                                                localElementCount++;
                                                continue;
                                            }

                                            // 获取圆心和半径
                                            MPoint center = pCircle->getCenter();
                                            int radius = pCircle->getRadius();
                                            bool ccw = pCircle->getCCW();

                                            // 设置起点为用户点击的位置
                                            point.setX(xpos);
                                            point.setY(ypos);

                                            // 确保点在圆上 - 将点投影到圆上
                                            double dx = point.x() - center.x();
                                            double dy = point.y() - center.y();
                                            double dist = sqrt(dx * dx + dy * dy);
                                            if (dist > 0) {
                                                // 将点投影到圆上
                                                point.setX(center.x() + (dx * radius) / dist);
                                                point.setY(center.y() + (dy * radius) / dist);
                                            }
                                            else {
                                                // 如果点在圆心，默认从右侧开始
                                                point.setX(center.x() + radius);
                                                point.setY(center.y());
                                            }

                                            // 计算终点 - 从用户点击位置到圆的原始起点
                                            MPoint originalStart = pCircle->getStart();

                                            // 如果用户点击位置就在原始起点附近，则取一小段圆弧
                                            double dx_orig = point.x() - originalStart.x();
                                            double dy_orig = point.y() - originalStart.y();
                                            double dist_to_orig = sqrt(dx_orig * dx_orig + dy_orig * dy_orig);

                                            MPoint endPoint;
                                            if (dist_to_orig < radius * 0.1) { // 如果很接近原始起点
                                                // 取一小段圆弧（比如30度）
                                                double startAngle = atan2(point.y() - center.y(), point.x() - center.x());
                                                double arcLength = 3.1415926 / 6; // 30度
                                                double endAngle = ccw ? (startAngle + arcLength) : (startAngle - arcLength);
                                                endPoint.setX(center.x() + radius * cos(endAngle));
                                                endPoint.setY(center.y() + radius * sin(endAngle));
                                            }
                                            else {
                                                // 从点击位置到原始起点
                                                endPoint = originalStart;
                                            }

                                            // 设置圆弧参数
                                            pArc->setStart(point);
                                            pArc->setEnd(endPoint);
                                            pArc->setCenter(center);
                                            pArc->setCCW(ccw);

                                            pCurve->PushBackEleListNode((ElementBase*)pArc);
                                        }
                                        else if (sec->getElementType() == ELEMENT_ARC)
                                        {
                                            //圆弧剪切
                                            pArc = new ElementArc();
                                            ElementArc* pOriginalArc = (ElementArc*)sec;

                                            if (!pOriginalArc)
                                            {
                                                localElementCount++;
                                                continue;
                                            }

                                            // 获取圆弧的基本信息
                                            MPoint center = pOriginalArc->getCenter();
                                            int radius = pOriginalArc->getRadius();
                                            bool ccw = pOriginalArc->getCCW();
                                            MPoint originalStart = pOriginalArc->getStart();
                                            MPoint originalEnd = pOriginalArc->getEnd();

                                            // 设置用户点击位置为起点
                                            point.setX(xpos);
                                            point.setY(ypos);

                                            // 确保点在圆弧上 - 将点投影到圆上
                                            double dx = point.x() - center.x();
                                            double dy = point.y() - center.y();
                                            double dist = sqrt(dx * dx + dy * dy);
                                            if (dist > 0) {
                                                // 将点投影到圆弧所在的圆上
                                                point.setX(center.x() + (dx * radius) / dist);
                                                point.setY(center.y() + (dy * radius) / dist);
                                            }
                                            else {
                                                // 如果点在圆心，使用原始起点
                                                point = originalStart;
                                            }

                                            // 计算点击位置在圆弧上的角度
                                            double clickAngle = atan2(point.y() - center.y(), point.x() - center.x());
                                            double startAngle = atan2(originalStart.y() - center.y(), originalStart.x() - center.x());
                                            double endAngle = atan2(originalEnd.y() - center.y(), originalEnd.x() - center.x());

                                            // 检查点击位置是否在原始圆弧范围内
                                            bool pointOnArc = false;
                                            if (ccw) {
                                                // 逆时针圆弧
                                                if (startAngle <= endAngle) {
                                                    pointOnArc = (clickAngle >= startAngle && clickAngle <= endAngle);
                                                }
                                                else {
                                                    pointOnArc = (clickAngle >= startAngle || clickAngle <= endAngle);
                                                }
                                            }
                                            else {
                                                // 顺时针圆弧
                                                if (startAngle >= endAngle) {
                                                    pointOnArc = (clickAngle <= startAngle && clickAngle >= endAngle);
                                                }
                                                else {
                                                    pointOnArc = (clickAngle <= startAngle || clickAngle >= endAngle);
                                                }
                                            }

                                            MPoint endPoint;
                                            if (pointOnArc) {
                                                // 如果点击位置在圆弧上，从点击位置到圆弧原始终点
                                                endPoint = originalEnd;
                                            }
                                            else {
                                                // 如果点击位置不在圆弧上，将其投影到最近的圆弧端点
                                                double distToStart = sqrt(pow(point.x() - originalStart.x(), 2) + pow(point.y() - originalStart.y(), 2));
                                                double distToEnd = sqrt(pow(point.x() - originalEnd.x(), 2) + pow(point.y() - originalEnd.y(), 2));

                                                if (distToStart < distToEnd) {
                                                    point = originalStart;
                                                    endPoint = originalEnd;
                                                }
                                                else {
                                                    point = originalEnd;
                                                    // 生成一小段圆弧
                                                    double arcLength = 3.1415926 / 6; // 30度
                                                    double newEndAngle = ccw ? (endAngle + arcLength) : (endAngle - arcLength);
                                                    endPoint.setX(center.x() + radius * cos(newEndAngle));
                                                    endPoint.setY(center.y() + radius * sin(newEndAngle));
                                                }
                                            }

                                            // 设置新圆弧参数
                                            pArc->setStart(point);
                                            pArc->setEnd(endPoint);
                                            pArc->setCenter(center);
                                            pArc->setCCW(ccw);

                                            pCurve->PushBackEleListNode((ElementBase*)pArc);
                                        }
                                        else
                                        {
                                            pCurve->PushBackEleListNode(sec);
                                        }
                                    }
                                    else if (localElementCount > localElemId)
                                    {
                                        // 选中元素之后的元素，直接添加
                                        pCurve->PushBackEleListNode(sec);
                                    }
                                    localElementCount++;
                                }
                                cutList.append((CDraw*)pCurve);
                            }

                            elementCount += eleCountInCurve;
                        }

                        curveIndex++;
                    }

                    if (!foundStart)
                    {
                        LOG_WARNING(QString("CGroup: Did not find target element! elemId=%1, total elements=%2")
                            .arg(elemId).arg(elementCount).toStdString());
                    }
                }
                else if (pCurve2)
                {
                    // Curve 类型：处理切割逻辑
                    pCurve = new Curve();//新建图元
                    int elementCount = 0;
                    auto eles = pCurve2->GetEleList();

                    for (const auto& sec : eles)
                    {
                        if (elementCount == elemId)
                        {
                            MPoint point;
                            if (sec->getElementType() == ELEMENT_POLYLINE)
                            {
                                pPolyline = new ElementPolyline();

                                auto pPolyline2 = (ElementPolyline*)sec;
                                if (!pPolyline2)
                                {
                                    continue;
                                }

                                int c = pPolyline2->GetPtListCount();

                                for (int i = 0; i < c; ++i)
                                {
                                    if (i >= NodeId)
                                    {
                                        if (i == NodeId)
                                        {
                                            point.setX(xpos);
                                            point.setY(ypos);
                                        }
                                        else
                                        {
                                            point = pPolyline2->GetPtListNode(i);
                                        }
                                        pPolyline->AddPoint(point);
                                    }
                                }
                                pCurve->PushBackEleListNode((ElementBase*)pPolyline);
                            }
                            else if (sec->getElementType() == ELEMENT_CIRCLE)
                            {
                                //整圆变圆弧
                                pArc = new ElementArc();
                                ElementCircle* pCircle = (ElementCircle*)sec;
                                if (!pCircle)
                                {
                                    continue;
                                }

                                // 获取圆心和半径
                                MPoint center = pCircle->getCenter();
                                int radius = pCircle->getRadius();
                                bool ccw = pCircle->getCCW();

                                // 设置起点为用户点击的位置
                                point.setX(xpos);
                                point.setY(ypos);

                                // 确保点在圆上 - 将点投影到圆上
                                double dx = point.x() - center.x();
                                double dy = point.y() - center.y();
                                double dist = sqrt(dx * dx + dy * dy);
                                if (dist > 0) {
                                    // 将点投影到圆上
                                    point.setX(center.x() + (dx * radius) / dist);
                                    point.setY(center.y() + (dy * radius) / dist);
                                }
                                else {
                                    // 如果点在圆心，默认从右侧开始
                                    point.setX(center.x() + radius);
                                    point.setY(center.y());
                                }

                                // 计算终点 - 从用户点击位置到圆的原始起点
                                MPoint originalStart = pCircle->getStart();

                                // 如果用户点击位置就在原始起点附近，则取一小段圆弧
                                double dx_orig = point.x() - originalStart.x();
                                double dy_orig = point.y() - originalStart.y();
                                double dist_to_orig = sqrt(dx_orig * dx_orig + dy_orig * dy_orig);

                                MPoint endPoint;
                                if (dist_to_orig < radius * 0.1) { // 如果很接近原始起点
                                    // 取一小段圆弧（比如30度）
                                    double startAngle = atan2(point.y() - center.y(), point.x() - center.x());
                                    double arcLength = 3.1415926 / 6; // 30度
                                    double endAngle = ccw ? (startAngle + arcLength) : (startAngle - arcLength);
                                    endPoint.setX(center.x() + radius * cos(endAngle));
                                    endPoint.setY(center.y() + radius * sin(endAngle));
                                }
                                else {
                                    // 从点击位置到原始起点
                                    endPoint = originalStart;
                                }

                                // 设置圆弧参数
                                pArc->setStart(point);
                                pArc->setEnd(endPoint);
                                pArc->setCenter(center);
                                pArc->setCCW(ccw);

                                pCurve->PushBackEleListNode((ElementBase*)pArc);
                            }
                            else if (sec->getElementType() == ELEMENT_ARC)
                            {
                                //圆弧剪切
                                pArc = new ElementArc();
                                ElementArc* pOriginalArc = (ElementArc*)sec;

                                if (!pOriginalArc)
                                {
                                    continue;
                                }

                                // 获取圆弧的基本信息
                                MPoint center = pOriginalArc->getCenter();
                                int radius = pOriginalArc->getRadius();
                                bool ccw = pOriginalArc->getCCW();
                                MPoint originalStart = pOriginalArc->getStart();
                                MPoint originalEnd = pOriginalArc->getEnd();

                                // 设置用户点击位置为起点
                                point.setX(xpos);
                                point.setY(ypos);

                                // 确保点在圆弧上 - 将点投影到圆上
                                double dx = point.x() - center.x();
                                double dy = point.y() - center.y();
                                double dist = sqrt(dx * dx + dy * dy);
                                if (dist > 0) {
                                    // 将点投影到圆弧所在的圆上
                                    point.setX(center.x() + (dx * radius) / dist);
                                    point.setY(center.y() + (dy * radius) / dist);
                                }
                                else {
                                    // 如果点在圆心，使用原始起点
                                    point = originalStart;
                                }

                                // 计算点击位置在圆弧上的角度
                                double clickAngle = atan2(point.y() - center.y(), point.x() - center.x());
                                double startAngle = atan2(originalStart.y() - center.y(), originalStart.x() - center.x());
                                double endAngle = atan2(originalEnd.y() - center.y(), originalEnd.x() - center.x());

                                // 检查点击位置是否在原始圆弧范围内
                                bool pointOnArc = false;
                                if (ccw) {
                                    // 逆时针圆弧
                                    if (startAngle <= endAngle) {
                                        pointOnArc = (clickAngle >= startAngle && clickAngle <= endAngle);
                                    }
                                    else {
                                        pointOnArc = (clickAngle >= startAngle || clickAngle <= endAngle);
                                    }
                                }
                                else {
                                    // 顺时针圆弧
                                    if (startAngle >= endAngle) {
                                        pointOnArc = (clickAngle <= startAngle && clickAngle >= endAngle);
                                    }
                                    else {
                                        pointOnArc = (clickAngle <= startAngle || clickAngle >= endAngle);
                                    }
                                }

                                MPoint endPoint;
                                if (pointOnArc) {
                                    // 如果点击位置在圆弧上，从点击位置到圆弧原始终点
                                    endPoint = originalEnd;
                                }
                                else {
                                    // 如果点击位置不在圆弧上，将其投影到最近的圆弧端点
                                    double distToStart = sqrt(pow(point.x() - originalStart.x(), 2) + pow(point.y() - originalStart.y(), 2));
                                    double distToEnd = sqrt(pow(point.x() - originalEnd.x(), 2) + pow(point.y() - originalEnd.y(), 2));

                                    if (distToStart < distToEnd) {
                                        point = originalStart;
                                        endPoint = originalEnd;
                                    }
                                    else {
                                        point = originalEnd;
                                        // 生成一小段圆弧
                                        double arcLength = 3.1415926 / 6; // 30度
                                        double newEndAngle = ccw ? (endAngle + arcLength) : (endAngle - arcLength);
                                        endPoint.setX(center.x() + radius * cos(newEndAngle));
                                        endPoint.setY(center.y() + radius * sin(newEndAngle));
                                    }
                                }

                                // 设置新圆弧参数
                                pArc->setStart(point);
                                pArc->setEnd(endPoint);
                                pArc->setCenter(center);
                                pArc->setCCW(ccw);

                                pCurve->PushBackEleListNode((ElementBase*)pArc);
                            }
                        }
                        else if (elementCount > elemId)
                        {
                            pCurve->PushBackEleListNode(sec);
                        }
                        elementCount += 1;
                    }
                    cutList.append((CDraw*)pCurve);
                }
            }
            else
            {
                // entityCount > EntyId 的情况
                QList<CDraw*> drawList;
                if (pDraw->getDrawType() == DRAWTYPE_GROUP)
                {
                    for (const auto& draw : ((CGroup*)pDraw)->getGroupList())
                    {
                        cutList.append(draw);
                    }
                }
                else if (pDraw->getDrawType() == DRAWTYPE_PIECE)
                {
                    for (const auto& draw : ((CPiece*)pDraw)->m_CurveList)
                    {
                        cutList.append(draw);
                    }
                }
                else
                {
                    pCurve = new Curve();//新建图元
                    pCurve->SetEleList(((Curve*)pDraw)->GetEleList());
                    cutList.append((CDraw*)pCurve);
                }
            }
        }
        entityCount += 1;
    }

    LOG_INFO(QString("cutList.size() = %1 EntyId = %2 elemId = %3 NodeId = %4 entityCount = %5").
        arg(cutList.size()).arg(EntyId).arg(elemId).arg(NodeId).arg(entityCount).toStdString());

    g_tolLineNum = cutList.size();
    if (g_tolLineNum <= 0)
    {
        SetAlgorithmRunStd(0); //关闭遮罩
        g_isRunning = false;
        LOG_ERROR(QString("g_tolLineNum <= 0, g_tolLineNum = %1 EntyId = %2 elemId = %3 NodeId = %4 xpos = %5 ypos = %6").
            arg(g_tolLineNum).arg(EntyId).arg(elemId).arg(NodeId).arg(xpos).arg(ypos).toStdString());
        return;
    }

    //初始化轨迹跟踪数据
    g_tolLineNum = _sources.value(m_strCurSelCadId)->CreatLocusData(m_strCurSelCadId.toUInt(), cutList);

    //生成加工数据
    CurveOptm cvoptm;
    cvoptm.ICreateData(cutList, true);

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

    //for (const auto& draw : cutList) delete draw;

    SetAlgorithmRunStd(0); //关闭遮罩
    g_isRunning = false;
    return;
}

// ============================================================================
// 新增：用于选中加工的简化版本，接收 Curve 列表
// ============================================================================
void ProcessCad2D::createCutDataWithCurveListSlot(
    const QList<Curve*>& curveList,
    int startElemId,
    int startNodeId,
    int xpos,
    int ypos,
    bool bStart)
{
    LOG_INFO(QString("called: curveList.size=%1, startElemId=%2, startNodeId=%3, xpos=%4, ypos=%5, bStart=%6")
        .arg(curveList.size()).arg(startElemId).arg(startNodeId).arg(xpos).arg(ypos).arg(bStart).toStdString());

    if (!bStart)
    {
        LOG_WARNING(": not bStart, exiting");
        ProcessCad2D* pProcessCad2D = (ProcessCad2D*)BaseModule::get_module("ProcessCad2D");
        pProcessCad2D->sendCommand(-3, QStringList()); //启动失败
        pProcessCad2D->sendCommand(1002, QStringList()); //启动失败
        return;
    }

    if (g_isRunning)
    {
        LOG_WARNING("g_isRunning is true, exiting");
        return;
    }

    if (curveList.isEmpty())
    {
        LOG_WARNING("curveList is empty");
        return;
    }

    SetAlgorithmRunStd(1);  //开始遮罩
    g_isRunning = true;

    QList<CDraw*> cutList;
    Curve* pCurve = nullptr;
    ElementPolyline* pPolyline = nullptr;
    ElementArc* pArc = nullptr;

    // 1. 处理第一个 Curve（从 startElemId 和 startNodeId 开始）
    Curve* pFirstCurve = curveList[0];
    if (pFirstCurve)
    {
        Curve* pNewCurve = new Curve();
        auto elements = pFirstCurve->GetEleList();

        // 检查 Curve 是否是闭合的（第一个和最后一个元素连接）
        bool curveIsClosed = false;
        if (elements.size() > 0)
        {
            // 简单假设：如果有多个元素，可能是闭合的（如矩形的4条边）
            // 更准确的判断需要检查首尾元素的端点
            curveIsClosed = (elements.size() > 1);
        }

        LOG_INFO(QString("Processing first Curve: elements.size=%1, startElemId=%2, startNodeId=%3, curveIsClosed=%4")
            .arg(elements.size()).arg(startElemId).arg(startNodeId).arg(curveIsClosed).toStdString());

        // 1. 处理从 startElemId 开始到末尾的元素
        LOG_INFO(QString("Start processing elements from elem[%1] to elem[%2], total=%3")
            .arg(startElemId).arg(elements.size() - 1).arg(elements.size()).toStdString());

        for (int elemIdx = startElemId; elemIdx < elements.size(); elemIdx++)
        {
            ElementBase* pElem = elements[elemIdx];
            if (!pElem)
            {
                LOG_WARNING(QString("  Elem[%1]: nullptr, skipping").arg(elemIdx).toStdString());
                continue;
            }

            LOG_INFO(QString("  Processing Elem[%1], type=%2, isStartElem=%3")
                .arg(elemIdx).arg(pElem->getElementType()).arg(elemIdx == startElemId).toStdString());

            if (elemIdx == startElemId)
            {
                // 处理起始元素（参考 createCutDataSlot 的做法）
                MPoint point;
                if (pElem->getElementType() == ELEMENT_POLYLINE)
                {
                    pPolyline = new ElementPolyline();
                    auto pPolyline2 = (ElementPolyline*)pElem;
                    if (!pPolyline2)
                    {
                        continue;
                    }

                    int c = pPolyline2->GetPtListCount();

                    // 检查是否是闭合曲线
                    bool isClosed = false;
                    if (c >= 2)
                    {
                        MPoint firstPt = pPolyline2->GetPtListNode(0);
                        MPoint lastPt = pPolyline2->GetPtListNode(c - 1);
                        isClosed = (firstPt == lastPt);
                    }

                    LOG_INFO(QString("POLYLINE: totalPoints=%1, startNodeId=%2, xpos=%3, ypos=%4, isClosed=%5")
                        .arg(c).arg(startNodeId).arg(xpos).arg(ypos).arg(isClosed).toStdString());

                    // 调试：输出所有节点坐标
                    for (int dbg_i = 0; dbg_i < c; ++dbg_i)
                    {
                        MPoint dbg_pt = pPolyline2->GetPtListNode(dbg_i);
                        LOG_INFO(QString("  DEBUG node[%1] = (%2, %3)")
                            .arg(dbg_i).arg(dbg_pt.x()).arg(dbg_pt.y()).toStdString());
                    }

                    // 新策略：点击位置作为起点，从点击位置开始加工
                    // startNodeId 表示从哪个节点之后开始（点击位置可能在节点之间的线段上）

                    // 检测是否需要添加"强制离开"点（避免加工执行器跳过路径）
                    // 当点击位置在最后一段（startNodeId == c-1）且机器可能已在起始点时，
                    // 加工执行器可能检测到"已在目标位置"而跳过整个路径
                    bool needForceMove = false;
                    MPoint startNode = pPolyline2->GetPtListNode(0);

                    if (isClosed && startNodeId == c - 1)
                    {
                        // 点击在最后一段，目标是 node[0]
                        // 如果点击位置距离 node[0] 较近，可能触发"已在目标"优化
                        double distToStart = sqrt(pow(double(xpos - startNode.x()), 2.0) +
                            pow(double(ypos - startNode.y()), 2.0));

                        // 如果距离较大（说明不是紧邻起始点），添加强制移动点
                        if (distToStart > 100000.0)  // 距离大于10万单位
                        {
                            needForceMove = true;
                            LOG_INFO(QString("  Last segment: adding force-move point to ensure path execution")
                                .toStdString());
                            LOG_INFO(QString("  Distance to start node[0]: %1 units").arg(distToStart).toStdString());
                        }
                    }

                    if (needForceMove)
                    {
                        // 添加一个"强制离开"点：从点击位置反向偏移
                        // 这确保机器必须先移动，不会被判定为"已在目标"
                        // 计算从 node[c-2]（倒数第二个节点）到点击位置的方向
                        MPoint prevNode = pPolyline2->GetPtListNode(c - 2);
                        double dx = xpos - prevNode.x();
                        double dy = ypos - prevNode.y();
                        double length = sqrt(dx * dx + dy * dy);

                        if (length > 1.0)  // 避免除零
                        {
                            // 反向偏移一小段距离
                            dx /= length;
                            dy /= length;
                            double offset = -3000.0;  // 反向偏移3000单位

                            MPoint forceMovePoint;
                            forceMovePoint.setX(xpos + dx * offset);
                            forceMovePoint.setY(ypos + dy * offset);
                            pPolyline->AddPoint(forceMovePoint);
                            LOG_INFO(QString("  Point[FORCE-BACK]: (%1, %2) - step back to force movement")
                                .arg(forceMovePoint.x()).arg(forceMovePoint.y()).toStdString());
                        }
                    }

                    // 添加点击坐标作为起点（这是用户实际选择的加工起点）
                    point.setX(xpos);
                    point.setY(ypos);
                    pPolyline->AddPoint(point);
                    LOG_INFO(QString("  Point[START]: CLICK (%1, %2), will continue from nodeIdx=%3")
                        .arg(xpos).arg(ypos).arg(startNodeId).toStdString());

                    // 断点加工逻辑（部分加工）：
                    // 用户需求：从点击位置加工到图形起点（node[0]）即停止，不要继续绕圈
                    // 原问题：之前会继续绕圈加工到前一个节点

                    // 修正判断：检查这个POLYLINE是否是闭合的（首尾点重合）
                    // 而不是检查整个Curve是否闭合
                    if (isClosed)
                    {
                        // 单个POLYLINE元素自身闭合的断点加工：从点击位置到图形起始点node[0]
                        // 
                        // startNodeId 表示点击位置之后的节点（线段终点）
                        // 点击位置所在线段是 [startNodeId-1, startNodeId]
                        // 
                        // 加工路径：点击位置 → node[startNodeId] → ... → node[c-2] → node[0]（起始点） → 停止
                        // 注意：node[c-1] 是闭合点（与node[0]重复），需要跳过
                        //
                        // 示例：矩形点击在线段[2-3]上
                        //   原始节点: node[0]左上（起点）, node[1]右上, node[2]右下, node[3]左下, node[4]=node[0]闭合点
                        //   点击在线段[2-3]上，startNodeId=3
                        //   路径: 点击位置 → node[3]左下 → node[0]左上（起点） → 停止
                        //   加工到起点就停止，不要继续绕到node[1]、node[2]

                        LOG_INFO(QString("  Closed curve: breakpoint processing - from click to start point")
                            .toStdString());

                        // 检查点击位置是否恰好在 startNodeId 节点上
                        bool clickOnNode = false;
                        if (startNodeId < c)
                        {
                            MPoint nodePoint = pPolyline2->GetPtListNode(startNodeId);
                            if (nodePoint.x() == xpos && nodePoint.y() == ypos)
                            {
                                clickOnNode = true;
                                LOG_INFO(QString("  Click position matches node[%1]")
                                    .arg(startNodeId).toStdString());
                            }
                        }

                        // 检查是否需要添加强制移动点（当点击在最后一个有效节点上时）
                        // 这种情况下路径会很短（只有点击位置→起点），可能被执行器跳过
                        bool needForceMove = false;
                        if (clickOnNode && startNodeId == c - 2)
                        {
                            // 点击在倒数第二个节点上（最后一个有效节点，c-1是闭合点）
                            // 这意味着只剩下"最后一段"要加工
                            MPoint startNode = pPolyline2->GetPtListNode(0);
                            double distToStart = sqrt(pow(double(xpos - startNode.x()), 2.0) +
                                pow(double(ypos - startNode.y()), 2.0));

                            if (distToStart > 50000.0)  // 如果距离超过5万单位（5mm）
                            {
                                needForceMove = true;
                                LOG_INFO(QString("  Last node clicked, distance to start=%1, adding intermediate point")
                                    .arg(distToStart).toStdString());
                            }
                        }

                        // 特殊情况：当 startNodeId == c-1（闭合点）时
                        if (startNodeId == c - 1)
                        {
                            // 点击在闭合点上，直接到起始点
                            point = pPolyline2->GetPtListNode(0);
                            pPolyline->AddPoint(point);
                            LOG_INFO(QString("  Point[0]: END at start point (closure point case) (%1, %2)")
                                .arg(point.x()).arg(point.y()).toStdString());
                        }
                        else
                        {
                            // 添加中间节点和强制移动点
                            if (needForceMove)
                            {
                                // 在点击位置和起点之间插入一个中间点
                                // 计算中间点位置（点击位置向起点方向移动一小段）
                                MPoint startNode = pPolyline2->GetPtListNode(0);
                                double dx = startNode.x() - xpos;
                                double dy = startNode.y() - ypos;
                                double length = sqrt(dx * dx + dy * dy);

                                if (length > 1.0)
                                {
                                    // 移动10%的距离作为中间点
                                    double ratio = 0.1;
                                    MPoint midPoint;
                                    midPoint.setX(xpos + dx * ratio);
                                    midPoint.setY(ypos + dy * ratio);
                                    pPolyline->AddPoint(midPoint);
                                    LOG_INFO(QString("  Point[MID]: Force intermediate point (%1, %2)")
                                        .arg(midPoint.x()).arg(midPoint.y()).toStdString());
                                }
                            }

                            // 从 startNodeId 到倒数第二个节点
                            for (int i = startNodeId; i < c - 1; ++i)
                            {
                                // 如果点击在节点上且是第一个节点，跳过它
                                if (clickOnNode && i == startNodeId)
                                {
                                    LOG_INFO(QString("  Point[%1]: SKIPPED (duplicate with click position)")
                                        .arg(i).toStdString());
                                    continue;
                                }

                                point = pPolyline2->GetPtListNode(i);
                                pPolyline->AddPoint(point);
                                LOG_INFO(QString("  Point[%1]: FORWARD (%2, %3)")
                                    .arg(i).arg(point.x()).arg(point.y()).toStdString());
                            }

                            // 添加起始点 node[0]，作为加工终点
                            point = pPolyline2->GetPtListNode(0);
                            pPolyline->AddPoint(point);
                            LOG_INFO(QString("  Point[0]: END at start point (%1, %2)")
                                .arg(point.x()).arg(point.y()).toStdString());

                            LOG_INFO(QString("  Closed curve: path from click → node[%1] → ... → node[0](end) → STOP")
                                .arg(startNodeId).toStdString());
                        }
                    }
                    else
                    {
                        // 开放曲线：从 startNodeId 到末尾
                        for (int i = startNodeId; i < c; ++i)
                        {
                            point = pPolyline2->GetPtListNode(i);
                            pPolyline->AddPoint(point);
                            LOG_INFO(QString("  Point[%1]: FORWARD (%2, %3)")
                                .arg(i).arg(point.x()).arg(point.y()).toStdString());
                        }

                        // 特殊处理：如果这是最后一个元素且是多元素闭合Curve
                        // 在终点后添加一个小延伸点，确保机器必须到达终点
                        if (curveIsClosed && elemIdx == elements.size() - 1 && elements.size() > 1 && c >= 2)
                        {
                            // 获取最后一个节点（终点）和倒数第二个节点
                            MPoint endPt = pPolyline2->GetPtListNode(c - 1);
                            MPoint prevPt = pPolyline2->GetPtListNode(c - 2);

                            // 计算延伸方向（从倒数第二个节点指向终点）
                            double dx = endPt.x() - prevPt.x();
                            double dy = endPt.y() - prevPt.y();
                            double length = sqrt(dx * dx + dy * dy);

                            if (length > 1.0)
                            {
                                // 在终点后延伸0.5mm（5000单位）
                                double extendDistance = 5000.0;
                                double dirX = dx / length;
                                double dirY = dy / length;

                                MPoint extendPt;
                                extendPt.setX(endPt.x() + dirX * extendDistance);
                                extendPt.setY(endPt.y() + dirY * extendDistance);
                                pPolyline->AddPoint(extendPt);
                                LOG_INFO(QString("  Point[EXTEND]: Added extension point (%1, %2) after end point to ensure completion")
                                    .arg(extendPt.x()).arg(extendPt.y()).toStdString());
                            }
                        }

                        LOG_INFO(QString("  Open curve: added nodes from[%1] to[%2]")
                            .arg(startNodeId).arg(c - 1).toStdString());
                    }

                    int finalPtCount = pPolyline->GetPtListCount();
                    LOG_INFO(QString("POLYLINE: Created new polyline with %1 points")
                        .arg(finalPtCount).toStdString());

                    pNewCurve->PushBackEleListNode((ElementBase*)pPolyline);
                }
                else if (pElem->getElementType() == ELEMENT_CIRCLE)
                {
                    // 圆形剪切（将整圆变为圆弧）
                    LOG_INFO(QString("CIRCLE: Processing circle, xpos=%1, ypos=%2")
                        .arg(xpos).arg(ypos).toStdString());

                    pArc = new ElementArc();
                    ElementCircle* pCircle = (ElementCircle*)pElem;

                    if (!pCircle)
                    {
                        continue;
                    }

                    // 获取圆心和半径
                    MPoint center = pCircle->getCenter();
                    int radius = pCircle->getRadius();
                    bool ccw = pCircle->getCCW();

                    // 设置起点为用户点击的位置
                    point.setX(xpos);
                    point.setY(ypos);

                    // 确保点在圆上 - 将点投影到圆上
                    double dx = point.x() - center.x();
                    double dy = point.y() - center.y();
                    double dist = sqrt(dx * dx + dy * dy);
                    if (dist > 0) {
                        // 将点投影到圆上
                        point.setX(center.x() + (dx * radius) / dist);
                        point.setY(center.y() + (dy * radius) / dist);
                        LOG_INFO(QString("CIRCLE: Projected click to circle (%1, %2)")
                            .arg(point.x()).arg(point.y()).toStdString());
                    }
                    else {
                        // 如果点在圆心，默认从右侧开始
                        point.setX(center.x() + radius);
                        point.setY(center.y());
                        LOG_INFO(QString("CIRCLE: Click at center, using default start (%1, %2)")
                            .arg(point.x()).arg(point.y()).toStdString());
                    }

                    // 计算终点 - 从用户点击位置到圆的原始起点
                    MPoint originalStart = pCircle->getStart();

                    // 如果用户点击位置就在原始起点附近，则取一小段圆弧
                    double dx_orig = point.x() - originalStart.x();
                    double dy_orig = point.y() - originalStart.y();
                    double dist_to_orig = sqrt(dx_orig * dx_orig + dy_orig * dy_orig);

                    MPoint endPoint;
                    if (dist_to_orig < radius * 0.1) { // 如果很接近原始起点
                        // 取一小段圆弧（比如30度）
                        double arcLength = M_PI / 6; // 30 degrees
                        double startAngle = atan2(point.y() - center.y(), point.x() - center.x());
                        double endAngle = ccw ? (startAngle + arcLength) : (startAngle - arcLength);
                        endPoint.setX(center.x() + radius * cos(endAngle));
                        endPoint.setY(center.y() + radius * sin(endAngle));
                        LOG_INFO(QString("CIRCLE: Near original start, creating small arc to (%1, %2)")
                            .arg(endPoint.x()).arg(endPoint.y()).toStdString());
                    }
                    else {
                        // 否则从点击位置到原始起点
                        endPoint = originalStart;
                        LOG_INFO(QString("CIRCLE: Creating arc from click to original start (%1, %2)")
                            .arg(endPoint.x()).arg(endPoint.y()).toStdString());
                    }

                    // 设置新圆弧参数
                    pArc->setStart(point);
                    pArc->setEnd(endPoint);
                    pArc->setCenter(center);
                    pArc->setCCW(ccw);

                    pNewCurve->PushBackEleListNode((ElementBase*)pArc);
                }
                else if (pElem->getElementType() == ELEMENT_ARC)
                {
                    // 圆弧剪切（完全参考 createCutDataSlot 的实现）
                    pArc = new ElementArc();
                    ElementArc* pOriginalArc = (ElementArc*)pElem;

                    if (!pOriginalArc)
                    {
                        continue;
                    }

                    // 获取圆弧的基本信息
                    MPoint center = pOriginalArc->getCenter();
                    int radius = pOriginalArc->getRadius();
                    bool ccw = pOriginalArc->getCCW();
                    MPoint originalStart = pOriginalArc->getStart();
                    MPoint originalEnd = pOriginalArc->getEnd();

                    // 设置用户点击位置为起点
                    point.setX(xpos);
                    point.setY(ypos);

                    // 确保点在圆弧上 - 将点投影到圆上
                    double dx = point.x() - center.x();
                    double dy = point.y() - center.y();
                    double dist = sqrt(dx * dx + dy * dy);
                    if (dist > 0) {
                        // 将点投影到圆弧所在的圆上
                        point.setX(center.x() + (dx * radius) / dist);
                        point.setY(center.y() + (dy * radius) / dist);
                    }
                    else {
                        // 如果点在圆心，使用原始起点
                        point = originalStart;
                    }

                    // 计算点击位置在圆弧上的角度
                    double clickAngle = atan2(point.y() - center.y(), point.x() - center.x());
                    double startAngle = atan2(originalStart.y() - center.y(), originalStart.x() - center.x());
                    double endAngle = atan2(originalEnd.y() - center.y(), originalEnd.x() - center.x());

                    // 检查点击位置是否在原始圆弧范围内
                    bool pointOnArc = false;
                    if (ccw) {
                        // 逆时针圆弧
                        if (startAngle <= endAngle) {
                            pointOnArc = (clickAngle >= startAngle && clickAngle <= endAngle);
                        }
                        else {
                            pointOnArc = (clickAngle >= startAngle || clickAngle <= endAngle);
                        }
                    }
                    else {
                        // 顺时针圆弧
                        if (startAngle >= endAngle) {
                            pointOnArc = (clickAngle <= startAngle && clickAngle >= endAngle);
                        }
                        else {
                            pointOnArc = (clickAngle <= startAngle || clickAngle >= endAngle);
                        }
                    }

                    MPoint endPoint;
                    if (pointOnArc) {
                        // 如果点击位置在圆弧上，从点击位置到圆弧原始终点
                        endPoint = originalEnd;
                    }
                    else {
                        // 如果点击位置不在圆弧上，将其投影到最近的圆弧端点
                        double distToStart = sqrt(pow(point.x() - originalStart.x(), 2) + pow(point.y() - originalStart.y(), 2));
                        double distToEnd = sqrt(pow(point.x() - originalEnd.x(), 2) + pow(point.y() - originalEnd.y(), 2));

                        if (distToStart < distToEnd) {
                            point = originalStart;
                            endPoint = originalEnd;
                        }
                        else {
                            point = originalEnd;
                            // 生成一小段圆弧
                            double arcLength = 3.1415926 / 6; // 30度
                            double newEndAngle = ccw ? (endAngle + arcLength) : (endAngle - arcLength);
                            endPoint.setX(center.x() + radius * cos(newEndAngle));
                            endPoint.setY(center.y() + radius * sin(newEndAngle));
                        }
                    }

                    // 设置新圆弧参数
                    pArc->setStart(point);
                    pArc->setEnd(endPoint);
                    pArc->setCenter(center);
                    pArc->setCCW(ccw);

                    pNewCurve->PushBackEleListNode((ElementBase*)pArc);
                }
                else
                {
                    // 其他类型元素直接添加
                    pNewCurve->PushBackEleListNode(pElem->Clone());
                }
            }
            else
            {
                // 起始元素之后的所有元素，需要特殊处理以避免底层优化跳过
                ElementBase* pCloned = pElem->Clone();
                if (pCloned)
                {
                    // 检查是否是第一个非起始元素（紧跟在startElemId之后）
                    // 如果是，需要插入一个微小偏移点，确保机器不会因为"已在目标"而跳过
                    if (elemIdx == startElemId + 1 && pCloned->getElementType() == ELEMENT_POLYLINE)
                    {
                        ElementPolyline* pPolyNext = (ElementPolyline*)pCloned;
                        if (pPolyNext->GetPtListCount() >= 2)
                        {
                            MPoint startPt = pPolyNext->GetPtListNode(0);
                            MPoint endPt = pPolyNext->GetPtListNode(1);

                            // 在起点和第二个点之间插入一个微小偏移点（向内侧偏移）
                            // 偏移距离：沿着线段方向10%的位置
                            double dx = endPt.x() - startPt.x();
                            double dy = endPt.y() - startPt.y();
                            double ratio = 0.01; // 偏移1%距离

                            MPoint offsetPt;
                            offsetPt.setX(startPt.x() + dx * ratio);
                            offsetPt.setY(startPt.y() + dy * ratio);

                            // 创建新的POLYLINE，包含偏移点
                            ElementPolyline* pNewPolyline = new ElementPolyline();
                            pNewPolyline->AddPoint(startPt);
                            pNewPolyline->AddPoint(offsetPt); // 插入偏移点

                            // 添加剩余点
                            for (int i = 1; i < pPolyNext->GetPtListCount(); i++)
                            {
                                pNewPolyline->AddPoint(pPolyNext->GetPtListNode(i));
                            }

                            // 复制其他属性
                            pNewPolyline->setLayer(pPolyNext->getLayer());
                            pNewPolyline->setColor(pPolyNext->getColor());

                            delete pCloned;
                            pCloned = pNewPolyline;

                            LOG_INFO(QString("  Elem[%1]: Added offset point (%2, %3) to ensure execution, new pointCount=%4")
                                .arg(elemIdx).arg(offsetPt.x()).arg(offsetPt.y()).arg(pNewPolyline->GetPtListCount()).toStdString());
                        }
                    }

                    pNewCurve->PushBackEleListNode(pCloned);
                    LOG_INFO(QString("  Elem[%1]: Cloned successfully (non-start element)")
                        .arg(elemIdx).toStdString());
                }
                else
                {
                    LOG_WARNING(QString("  Elem[%1]: Clone failed!")
                        .arg(elemIdx).toStdString());
                }
            }
        }

        LOG_INFO(QString("Finished processing elements loop, pNewCurve now has %1 elements")
            .arg(pNewCurve->GetEleListCount()).toStdString());

        // 对于多元素组成的闭合Curve，判断是否需要wrap-around回到起点
        // 用户需求：选中加工的图元加工到起点就停止
        // 
        // 关键理解：
        // - 闭合Curve的最后一个元素的终点 = 第一个元素的起点 = 图形起点
        // - 如果点击最后一个元素，加工完它自然就到达起点，不需要wrap-around
        // - 只有点击非最后元素时，才需要wrap-around
        if (curveIsClosed && elements.size() > 1)
        {
            // 检查是否点击了最后一个元素（或最后几个元素）
            // 对于闭合图形，elem[last]的终点就是图形起点
            int lastElemIdx = elements.size() - 1;

            // 判断：从startElemId加工到末尾后，是否已经到达图形起点？
            // 如果startElemId是最后一个元素，加工完就到图形起点了
            if (startElemId == lastElemIdx)
            {
                // 点击最后一个元素，加工完它就到图形起点（elem[0]起点）
                LOG_INFO(QString("Multi-element Closed Curve: Clicked on last element[%1], will reach start point naturally, no wrap-around needed")
                    .arg(startElemId).toStdString());
            }
            else
            {
                // 点击的不是最后一个元素，需要wrap-around才能回到起点
                // 但是！我们只需要加工到lastElem的终点（也就是图形起点）即可
                // 不需要wrap回到startElemId的起点
                LOG_INFO(QString("Multi-element Closed Curve: Clicked on elem[%1] (not last), need to process until reaching start point")
                    .arg(startElemId).toStdString());

                // 路径：点击位置 → elem[startElemId]剩余 → elem[startElemId+1] → ... → elem[last]
                // elem[last]的终点 = elem[0]的起点 = 图形起点，到达后停止
                // 已经在上面的循环中添加了从startElemId到末尾的所有元素
                // 所以这里不需要再添加任何元素
                LOG_INFO(QString("  Path will naturally end at start point (elem[0] start = elem[%1] end)")
                    .arg(lastElemIdx).toStdString());
            }
        }
        else if (elements.size() == 1)
        {
            // 单个POLYLINE元素的闭合Curve，已经在元素内部处理了到node[0]的逻辑
            LOG_INFO(QString("Single-element Curve: already handled reaching node[0] within element, no wrap-around needed")
                .toStdString());
        }
        else
        {
            LOG_INFO(QString("断点加工逻辑：从elem[%1]加工到末尾，开放Curve，不执行wrap-around")
                .arg(startElemId).toStdString());
        }

        if (pNewCurve->GetEleListCount() > 0)
        {
            // 强制设置为开放曲线，避免ICreateData重新优化起点
            pNewCurve->m_bClosed = false;
            // 清除引线，避免引线改变起点
            pNewCurve->ClearLeaderLine();
            // 关闭引线功能
            pNewCurve->OperatorLearderLine(0);
            cutList.append((CDraw*)pNewCurve);
            LOG_INFO(QString("First Curve added to cutList, elements count: %1, m_bClosed=FALSE, LeaderLine cleared").arg(pNewCurve->GetEleListCount()).toStdString());
        }
        else
        {
            delete pNewCurve;
            LOG_WARNING("First Curve is empty, deleted");
        }
    }

    // 2. 处理剩余的 Curve（完整添加）
    // 注意：对于后续的完整图形，保持原有的闭合状态，确保完整加工
    for (int i = 1; i < curveList.size(); i++)
    {
        Curve* pCurve = curveList[i];
        if (pCurve && pCurve->GetEleListCount() > 0)
        {
            Curve* pNewCurve = new Curve();
            auto elements = pCurve->GetEleList();
            bool hasClosed = false;  // 标记是否包含闭合的Polyline

            // 对每个元素进行克隆，检测是否有闭合图形
            for (auto pElem : elements)
            {
                if (pElem && pElem->getElementType() == ELEMENT_POLYLINE)
                {
                    ElementPolyline* pPoly = (ElementPolyline*)pElem;
                    int ptCount = pPoly->GetPtListCount();
                    if (ptCount >= 2)
                    {
                        MPoint firstPt = pPoly->GetPtListNode(0);
                        MPoint lastPt = pPoly->GetPtListNode(ptCount - 1);
                        if (firstPt == lastPt)
                        {
                            hasClosed = true;  // 检测到闭合图形
                            LOG_INFO(QString("Curve[%1]: Detected closed Polyline with %2 points (will keep closed)")
                                .arg(i).arg(ptCount).toStdString());
                        }
                    }
                }
                // 完整克隆元素，包括闭合点
                pNewCurve->PushBackEleListNode(pElem->Clone());
            }

            if (pNewCurve->GetEleListCount() > 0)
            {
                // 如果检测到闭合图形，保持闭合状态，否则设为开放
                pNewCurve->m_bClosed = hasClosed;
                // 清除引线
                pNewCurve->ClearLeaderLine();
                pNewCurve->OperatorLearderLine(0);
                cutList.append((CDraw*)pNewCurve);

                //会循环打印
                //LOG_INFO(QString("Curve[%1]: Added to cutList, m_bClosed=%2, elements=%3")
                //    .arg(i).arg(pNewCurve->m_bClosed).arg(pNewCurve->GetEleListCount()).toStdString());
            }
            else
            {
                delete pNewCurve;
            }
        }
    }

    LOG_INFO(QString("cutList.size() = %1 ").arg(cutList.size()).toStdString());

    // 验证第一个Curve的所有元素和点
    if (cutList.size() > 0)
    {
        CDraw* pFirstDraw = cutList[0];
        if (pFirstDraw)
        {
            Curve* pFirstCurve = dynamic_cast<Curve*>(pFirstDraw);
            if (pFirstCurve)
            {
                LOG_INFO(QString("VERIFY Curve: totalElements=%1, m_bClosed=%2")
                    .arg(pFirstCurve->GetEleListCount()).arg(pFirstCurve->m_bClosed).toStdString());

                for (int i = 0; i < pFirstCurve->GetEleListCount(); i++)
                {
                    ElementBase* pElem = pFirstCurve->GetEleListNode(i);
                    if (pElem && pElem->getElementType() == ELEMENT_POLYLINE)
                    {
                        ElementPolyline* pPolyline = (ElementPolyline*)pElem;
                        LOG_INFO(QString("  Elem[%1] POLYLINE: pointCount=%2")
                            .arg(i).arg(pPolyline->GetPtListCount()).toStdString());
                        for (int j = 0; j < pPolyline->GetPtListCount(); j++)
                        {
                            MPoint pt = pPolyline->GetPtListNode(j);
                            LOG_INFO(QString("    Point[%1]: (%2, %3)")
                                .arg(j).arg(pt.x()).arg(pt.y()).toStdString());
                        }
                    }
                }

                if (pFirstCurve->GetEleListCount() > 0)
                {
                    ElementBase* pFirstElem = pFirstCurve->GetEleListNode(0);
                    if (pFirstElem && pFirstElem->getElementType() == ELEMENT_POLYLINE)
                    {
                        ElementPolyline* pPolyline = (ElementPolyline*)pFirstElem;
                        if (pPolyline->GetPtListCount() > 0)
                        {
                            MPoint firstPoint = pPolyline->GetPtListNode(0);
                            LOG_INFO(QString("VERIFY: First point: (%1, %2), expected click: (%3, %4)")
                                .arg(firstPoint.x()).arg(firstPoint.y())
                                .arg(xpos).arg(ypos).toStdString());
                        }
                    }
                }
            }
        }
    }

    // 3. 诊断路径信息
    // 计算并记录路径长度，帮助调试
    if (cutList.size() > 0)
    {
        double totalPathLength = 0.0;
        int totalPoints = 0;

        for (auto pDraw : cutList)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);
            if (pCurve)
            {
                for (int i = 0; i < pCurve->GetEleListCount(); i++)
                {
                    ElementBase* pElem = pCurve->GetEleListNode(i);
                    if (pElem && pElem->getElementType() == ELEMENT_POLYLINE)
                    {
                        ElementPolyline* pPolyline = (ElementPolyline*)pElem;
                        int ptCount = pPolyline->GetPtListCount();
                        totalPoints += ptCount;

                        // 计算路径长度
                        for (int j = 1; j < ptCount; j++)
                        {
                            MPoint pt1 = pPolyline->GetPtListNode(j - 1);
                            MPoint pt2 = pPolyline->GetPtListNode(j);
                            double dx = pt2.x() - pt1.x();
                            double dy = pt2.y() - pt1.y();
                            double segLen = sqrt(dx * dx + dy * dy);
                            totalPathLength += segLen;
                        }
                    }
                }
            }
        }

        LOG_INFO(QString("Path statistics: totalPoints=%1, totalLength=%2 units")
            .arg(totalPoints).arg(totalPathLength).toStdString());

        if (totalPathLength < 100.0)
        {
            LOG_WARNING(QString("Path is very short (length=%1), may be skipped by optimizer if machine is already at destination")
                .arg(totalPathLength).toStdString());
        }
    }

    // 4. 生成加工数据（与原来的 createCutDataSlot 相同）
    g_tolLineNum = cutList.size();
    if (g_tolLineNum <= 0)
    {
        SetAlgorithmRunStd(0); //关闭遮罩
        g_isRunning = false;
        LOG_ERROR(QString("g_tolLineNum <= 0, g_tolLineNum = %1").arg(g_tolLineNum).toStdString());
        return;
    }

    //生成加工数据
    CurveOptm cvoptm;
    cvoptm.ICreateData(cutList, true);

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

    //for (const auto& draw : cutList) delete draw;

    SetAlgorithmRunStd(0); //关闭遮罩
    g_isRunning = false;
    return;
}

void ProcessCad2D::deleteYztFilesWithIterator(const QString& directoryPath, bool recursive)
{
    QDirIterator::IteratorFlag flag = recursive ?
        QDirIterator::Subdirectories : QDirIterator::NoIteratorFlags;

    QDirIterator it(directoryPath, QStringList() << "*.yzt", QDir::Files, flag);

    int deletedCount = 0;
    while (it.hasNext()) {
        QString filePath = it.next();
        if (QFile::remove(filePath)) {
            qDebug() << "已删除文件:" << filePath;
            deletedCount++;
        }
        else {
            qDebug() << "删除失败:" << filePath;
        }
    }

    qDebug() << "总共删除了" << deletedCount << "个文件";
}
void ProcessCad2D::saveData()
{
    LOG_INFO("");

    QList<CDraw*> tSelList;
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
        if (g_isSelectProcessClicked == 0)
        {
            tSelList.append(pDraw);
        }
        else if (pDraw->isSelected())
        {
            tSelList.append(pDraw);
        }
    }

    if (tSelList.empty())
    {
        tSelList = _sources.value(m_strCurSelCadId)->m_DrawList;
    }

    //找到正确的System文件夹目录
    QString dir;
    QFileInfo fileInfo("LaserCutHmi.exe");
    if (fileInfo.exists())
    {
        dir = "NestWin\\System\\AutoSaveProject.nsln";
    }
    else {
        dir = "..\\x64\\Release\\NestWin\\System\\AutoSaveProject.nsln";
    }
    ReadFile rdf;
    CurveOptm cvoptm;
    rdf.saveFile(dir.toStdWString().c_str(), cvoptm.convertData(tSelList));

    return;
}

void ProcessCad2D::auto_save_file()
{
    LOG_INFO("");

    QStringList listDiskName;
    QString strDisk;

    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    QString strProjectPath = try_get_ini_para("m_strProjectAutoPath", "").toString();
    foreach(const QStorageInfo & storage, QStorageInfo::mountedVolumes())
    {
        listDiskName << storage.rootPath();
    }
    if (listDiskName.count() != 0) {
        strDisk = listDiskName[0];//存储第一个盘符
    }
    if (strProjectPath == "" || strProjectPath == "/") {//如果没有设置保存目录
        strProjectPath = strDisk + "default/";//自动以第一个盘符作为地址
        set_ini_para("m_strProjectAutoPath", strProjectPath);
    }
    //检查目录下是否有名称冲突
    QDir tdir(strProjectPath);
    if (tdir.exists() == false) {
        vlog(tr("目录:") + strProjectPath + tr(" 不存在,重新创建"));
        //检查各级目录是否存在
        QString strTemp;
        bool bMake = false;
        int nMakeRes = 0;
        QStringList strlist = strProjectPath.split("/");
        //检测盘符是否存在，盘符不存在则存放在系统第一个盘符

        int nLen = strlist.count();
        for (int i = 0; i < nLen; i++) {
            strTemp += strlist[i];
            QDir tmpDir(strTemp);
            if (tmpDir.exists() == false) {
                if (i == 0) {
                    strTemp = strDisk;
                }
                else {
                    bMake = tmpDir.mkdir(strTemp);
                    if (bMake == false) {
                        nMakeRes++;
                    }
                }
            }
            if (i != nLen - 1) {
                strTemp += "/";
            }
        }
        if (nMakeRes != 0) {
            vlog(tr("目录:") + strProjectPath + tr(" 创建失败"));
        }
        else {
            vlog(tr("目录:") + strProjectPath + tr(" 创建成功"));
        }
    }
    else {
        //目录已存在，把目录下yzt文件都删除
        deleteYztFilesWithIterator(strProjectPath);
    }
    vlog(tr("开始自动保存写到磁盘"));
    QString strFile = strProjectPath + strCurFileName + ".yzt";
    //Cad2dBase库里的AddNewDo有发送信号出来，会执行到此函数，需要做线程锁保护
    qint64 nSize = _sources.value(m_strCurSelCadId)->WriteDataFile(strFile);
    vlog(tr("完成自动保存写到磁盘,文件大小：") + QString("%1").arg(nSize * 0.001) + tr("KB，文件路径：") + strFile);
}

void ProcessCad2D::auto_read_file()
{
    LOG_INFO("");

    QStringList listDiskName;
    QString strDisk;

    QString strCurFileName = try_get_ini_para("m_strCurFileName", "").toString();
    QString strProjectPath = try_get_ini_para("m_strProjectAutoPath", "").toString();
    foreach(const QStorageInfo & storage, QStorageInfo::mountedVolumes())
    {
        listDiskName << storage.rootPath();
    }
    if (listDiskName.count() != 0) {
        //strDisk = listDiskName[0];//存储第一个盘符
    }
    //检查目录下是否有名称冲突
    if (strProjectPath == "" || strProjectPath == "/") {//如果没有设置保存目录
        strProjectPath = strDisk + "default/";//自动以第一个盘符作为地址
        set_ini_para("m_strProjectAutoPath", strProjectPath);
    }

    QString strFile = strProjectPath + strCurFileName + ".yzt";

    QStringList strlist = _sources.value(m_strCurSelCadId)->get_all_file(strProjectPath, "yzt");
    int nLen = strlist.count();
    for (int i = 0; i < nLen; i++) {
        QString strCheckFile = strlist[i];
        if ((strProjectPath + strCheckFile) != strFile) {
            //删除该文件
            QFile removeFile(strProjectPath + strCheckFile);
            removeFile.remove();
        }
    }
    int nRes = _sources.value(m_strCurSelCadId)->ReadDataFile(strFile);
    if (nRes == 0) {
        vlog(tr("自动读取：") + strFile + tr(" 成功"));
    }
    else {
        vlog(tr("自动读取：") + strFile + tr(" 失败"));
    }

    _sources.value(m_strCurSelCadId)->CreatLocusData(0, _sources.value(m_strCurSelCadId)->m_DrawList);
}

// 鼠标操作
/**
 * @brief mouse_right_btn_click
 * @param nXpos
 * @param nYpos
 * @param nType 0.未选中图形,不带重做按钮  1.未选中图形，带重做按钮
 *              2.选中图形，不带重做按钮   3.选中图形，带重做按钮
 *              4.绘制多线段
 */

void ProcessCad2D::mousePressEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    int nLen = _sources.value(m_strCurSelCadId)->m_SelList.count();
    _operates.value(m_strCurSelCadId)->mousePressEvent(event);
    QPoint ptDev = event->pos();
    if (event->button() == Qt::LeftButton) {
        emit m_trans->mouse_left_btn_click(ptDev.x(), ptDev.y(), 0);
    }
    else if (event->button() == Qt::RightButton) {
        if (_sources.value(m_strCurSelCadId)->GetViewSubType() == "Copy" ||
            _sources.value(m_strCurSelCadId)->GetViewSubType() == "CopyImport") {
            _sources.value(m_strCurSelCadId)->set_cursor("default");
            handle_cmd("key##ESC");
            vlog(tr("取消粘贴"));
        }
        else if (_sources.value(m_strCurSelCadId)->GetViewType() == VIEWTYPE_DRAW) {
            _sources.value(m_strCurSelCadId)->set_cursor("default");
            handle_cmd("key##ESC");
            vlog(tr("右键绘制结束"));
        }
        else if (_sources.value(m_strCurSelCadId)->GetViewType() == VIEWTYPE_ORDER) {
            _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
        }
        else if (_sources.value(m_strCurSelCadId)->GetViewType() == VIEWTYPE_PTEDIT) {
            //如果有节点被选中，弹框处理编辑节点内容或者删除节点两项，如果节点没选中则取消编辑模式
            int nTatol = _sources.value(m_strCurSelCadId)->CheckEditSelPoint();
            if (nTatol != 0) {
                emit m_trans->mouse_right_btn_click(ptDev.x(), ptDev.y(), 5);
            }
            else {
                _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
                _sources.value(m_strCurSelCadId)->m_KeySts.nLButtonTimes = 0;
                foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                    pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
                }
                _sources.value(m_strCurSelCadId)->m_nCurveMeasure = 0;
                _sources.value(m_strCurSelCadId)->update();
            }
        }
        else {
            int nForwardStd = _sources.value(m_strCurSelCadId)->GetForwardStd();
            int nType = 0;
            if (nLen == 0 && nForwardStd == 0) { nType = 0; }
            else if (nLen == 0 && nForwardStd == 1) { nType = 1; }
            else if (nLen != 0 && nForwardStd == 0) { nType = 2; }
            else if (nLen != 0 && nForwardStd == 1) { nType = 3; }
            if (_sources.value(m_strCurSelCadId)->GetViewType() == VIEWTYPE_SEL) {
                emit m_trans->mouse_right_btn_click(ptDev.x(), ptDev.y(), nType);
            }
        }
    }
}
void ProcessCad2D::mouseDoubleClickEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseDoubleClickEvent(event);
}
void ProcessCad2D::mouseMoveEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseMoveEvent(event);
}
void ProcessCad2D::mouseReleaseEvent(QMouseEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->mouseReleaseEvent(event);
}
void ProcessCad2D::hoverMoveEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverMoveEvent(event);
}
void ProcessCad2D::hoverEnterEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverEnterEvent(event);
}
void ProcessCad2D::hoverLeaveEvent(QHoverEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->hoverLeaveEvent(event);
}
void ProcessCad2D::wheelEvent(QWheelEvent* event) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->wheelEvent(event);
}
//键盘操作
void ProcessCad2D::keyPressEvent(QKeyEvent* event) {
    QString message, log;
    if (ElementBase::GetAlgorithmRunStd() == 1)
    {
        LOG_WARNING("ElementBase::GetAlgorithmRunStd() == 1");
        return;
    }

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
        message = "key##CZ";
        log = "撤销";
        QtConcurrent::run(this, &ProcessCad2D::_keyRespond, message, log);
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_X) {
        handle_cmd("key##CX");
        vlog(tr("剪切"));
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_Y) {
        message = "key##CY";
        log = "恢复";
        QtConcurrent::run(this, &ProcessCad2D::_keyRespond, message, log);
    }
    else if (event->modifiers() == Qt::ControlModifier && event->key() == Qt::Key_R) {
        _sources.value(m_strCurSelCadId)->ChangeSelAngle(_sources.value(m_strCurSelCadId)->m_dKey_CR_RotateStep);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->update();
        QString str = tr("旋转") + QString::number(_sources.value(m_strCurSelCadId)->m_dKey_CR_RotateStep, 'f', 3) + tr("度");
        vlog(str);
    }
    else if (event->key() == Qt::Key_T) {
        message = "key##T";
        log = "摆正";
        QtConcurrent::run(this, &ProcessCad2D::_keyRespond, message, log);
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
void ProcessCad2D::keyReleaseEvent(QKeyEvent* event) {
    if (ElementBase::GetAlgorithmRunStd() == 1)
    {
        LOG_WARNING("ElementBase::GetAlgorithmRunStd() == 1");
        return;
    }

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
void ProcessCad2D::touch_pressed(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_pressed(x, y);
}
//触摸松开
void ProcessCad2D::touch_release(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_release(x, y);
}
//单指移动
void ProcessCad2D::touch_move(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_move(x, y);
}
//双指按下
void ProcessCad2D::touch_double_pressed() {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_double_pressed();
}
//双指移动
void ProcessCad2D::touch_double_move(double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_double_move(x, y);
}
//双指缩放
void ProcessCad2D::touch_scale(double distance, double x, double y) {
    if (m_strCurSelCadId == "") {
        return;
    }
    _operates.value(m_strCurSelCadId)->touch_scale(distance, x, y);
}

ImageProviderNest* ProcessCad2D::get_nest_img_provider()
{
    LOG_INFO("");

    return DataSource::get_nest_img_provider();
}

ImageProviderTemplate* ProcessCad2D::get_vision_img_provider()
{
    LOG_INFO("");

    return DataSource::get_vision_img_provider();
}

ImageProviderThumbnali* ProcessCad2D::get_thumbnali_img_provider()
{
    LOG_INFO("");

    return DataSource::get_thumbnali_img_provider();
}
void ProcessCad2D::set_nest_img_provider(ImageProviderNest* pImageProviderNest)
{
    LOG_INFO("");

    DataSource::set_nest_img_provider(pImageProviderNest);
}

void ProcessCad2D::set_vision_img_provider(ImageProviderTemplate* pImageProviderTemplate)
{
    LOG_INFO("");

    DataSource::set_vision_img_provider(pImageProviderTemplate);
}

void ProcessCad2D::set_thumbnali_img_provider(ImageProviderThumbnali* pImageProviderThumbnali)
{
    LOG_INFO("");

    DataSource::set_thumbnali_img_provider(pImageProviderThumbnali);
}

void ProcessCad2D::creat_mid_data_double_crd(unsigned char cType, unsigned char cCreatGcode)
{
    LOG_INFO(QString("cType = %1, cCreatGcode = %2").arg(cType).arg(cCreatGcode).toStdString());

    double dWorkAcc = try_get_ini_para("m_dWorkAcc", "1000").toDouble();
    double dSafeDist = try_get_ini_para("m_dSafeDist", "250").toDouble();//安全距离
    dWorkAcc = 7000;
    int nUseLayerSelfParam = try_get_ini_para("m_nUseLayerSelfParam", "0").toInt();
    int nArcLmtSpeed = try_get_ini_para("m_nArcLmtSpeed", "1").toInt();
    QString packname = try_get_module_para("param_mge.ini", "m_strPackName", "").toString();
    QString materialname = try_get_module_para("param_mge.ini", "m_strMaterialName", "").toString();
    QString strTechlibrary = m_strConfigPath + "TechLibrary" + "\\";
    int nLineIndex = 0;
    int nPieceIndex = 0;
    int nCurveIndex = 0;
    //设置启用的电机轴
    unsigned char cCrdIndex = 0;
    MotionMidData::set_coor_enable(0, cCrdIndex, true);//X轴
    MotionMidData::set_coor_enable(1, cCrdIndex, true);//Y轴
    cCrdIndex = 1;
    MotionMidData::set_coor_enable(2, cCrdIndex, true);//X2轴
    MotionMidData::set_coor_enable(3, cCrdIndex, true);//Y2轴
    MotionBaseNode::set_work_acc(dWorkAcc, nArcLmtSpeed);

    //刷新材质库参数到内存
    _motion_data->m_PackPara.read_pack_value(strTechlibrary, packname, nUseLayerSelfParam);
    _motion_data->m_PackPara.set_pack_name(packname);
    _motion_data->m_PackPara.set_material_name(materialname);

    //最短路径排序
    _sort("short_path");
    while (m_processType == CAD_OP_SORT) {
        QCoreApplication::processEvents();
        Msleep(10);
        if (m_entsPtr >= 100) {
            break;
        }
    }

    //生成等距点
    //生成最新加工数据
    _sources.value(m_strCurSelCadId)->ClearProcessData();
    _sources.value(m_strCurSelCadId)->CreatProcessData(cType);
    //creat_compare_point();

    //分坐标系

    _motion_data->prepare_process_data();

    int nVisibleArr[LAYERNUM] = { 1 };
    QString strTechIndexArr[LAYERNUM] = { "0" };
    LayerInfo* pLayerInfo = _sources.value(m_strCurSelCadId)->m_pLayerInfo;

    foreach(auto pNode, pLayerInfo->m_LayerList) {
        nVisibleArr[pNode->m_nLayer] = pNode->m_nVisible;
        QVariant var = pNode->m_nTechNameType;
        strTechIndexArr[pNode->m_nLayer] = var.toString();
    }

    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
        if (nVisibleArr[pDraw->getLayer()] == 0) {
            continue;
        }
        //creat_mid_data_draw(nVisibleArr, strTechIndexArr, pDraw, nLineIndex, nPieceIndex, nCurveIndex, cCrdIndex);
    }

    _motion_data->reset_gcode_std_vec(nLineIndex);
    ElementBase::reset_gcode_std_vec(nLineIndex, cCrdIndex);

    QString strPath = try_get_ini_para("m_strLogFilePath", "D:\\").toString();
    strPath += "mid_data.nc";
    _motion_data->creat_gcode_file(strPath);
}

/** 这个函数的作用就是把图形的数据进行分组，按照安全距离作为一个中间隔开的区域
    首先算出所有图形的最外框尺寸，然后根据中间安全区域把它分成三个区域
 * @brief ProcessCad2D::PartListData
 * @param tRunList
 * @param rect
 * @param tLastList
 * @param tLeftList
 * @param tRightList
 */
void ProcessCad2D::PartListData(QList<CDraw*>& tRunList, CRectEx& rect, QList<CDraw*>& tLastList, QList<CDraw*>& tLeftList, QList<CDraw*>& tRightList) {
    if (tRunList.isEmpty()) {
        LOG_WARNING("tRunList is empty in PartListData");
        return;
    }
    
    bool bMotion = false;
    short sRtn = -1;
    double dSafeDist = try_get_ini_para("m_dSafeDist", "250").toDouble();//安全距离
    double dPage_Mach0_0 = try_get_ini_para("m_dPage_Mach0_0", "1000").toDouble();//安全距离
    double dPage_Mach0_1 = try_get_ini_para("m_dPage_Mach0_1", "800").toDouble();//安全距离

    //得到整个图形的最外框尺寸之后，按照安全距离对区域进行划分
    if (rect.Width() / DATA_UNIT <= 2 * dSafeDist) {//整个图形的方向尺寸小于安全距离
        //判断图形位置是在左边还是右边
        if (rect.CenterPoint().x() / DATA_UNIT <= (dPage_Mach0_0 / 2)) {//分配给第一坐标系
            foreach(auto pDraw, tRunList) {
                pDraw->m_cCrdIndex = 0;
            }
        }
        else if (rect.CenterPoint().x() / DATA_UNIT > (dPage_Mach0_0 / 2)) {//分配给第二坐标系
            foreach(auto pDraw, tRunList) {
                pDraw->m_cCrdIndex = 1;
            }
        }
    }
    else if (rect.Width() / DATA_UNIT > 2 * dSafeDist) {//图形尺寸大于安全区域
        CRectEx rcSafe(rect.CenterPoint(), dSafeDist * DATA_UNIT, dPage_Mach0_1 * DATA_UNIT);
        CRectEx rcLeft(QPoint(0, 0), QPoint(rcSafe.Xmin, rcSafe.Ymax));
        CRectEx rcRight(QPoint(rcSafe.Xmax, 0), QPoint(dPage_Mach0_0 * DATA_UNIT, dPage_Mach0_1 * DATA_UNIT));
        CRectEx rcSafeRight(rcSafe.Xmin, rcSafe.Ymin, rcRight.Xmax, rcRight.Ymax);
        CRectEx rcSafeLeft(rcLeft.Xmin, rcLeft.Ymin, rcSafe.Xmax, rcSafe.Ymax);
        CRectEx rcLeftMoreSafe(QPoint(rcSafe.Xmin - 2 * dSafeDist * DATA_UNIT, rcSafe.Ymin),
            QPoint(rcSafe.Xmin - dSafeDist * DATA_UNIT, rcSafe.Ymax));
        double dMostLeftLen = 0;//左侧双倍安全距离区域的曲线长度需要比安全区的曲线长度大才能把安全区分两半
        double dSafeLen = 0;//
        bool bIn = false;
        QList<CDraw*> tSaftList;
        foreach(auto pDraw, tRunList) {
            CRectEx rcDraw = pDraw->CalcRect();
            if (pDraw->m_bNoNeedPart == true) {
                continue;
            }
            if (rcDraw.Xmin <= dSafeDist * DATA_UNIT && rcDraw.Xmax >= (dPage_Mach0_0 - dSafeDist) * DATA_UNIT) {
            }
        }
    }
}

void ProcessCad2D::clear_all_coolPt()
{
    LOG_INFO("");

    QList<CDraw*> selList;
    foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
        if (pDraw->getDrawType() != DRAWTYPE_POINT) {
            selList.append(pDraw);
        }
    }
    BusinessUtility::clearCoolDown(selList);
    _sources.value(m_strCurSelCadId)->update();
}

void ProcessCad2D::update_location()
{
    int nCoorTypeIndex = try_get_ini_para("m_nStopPosCoorTypeIndex", "0").toInt();
    int nLocationPosType = try_get_ini_para("m_nLocationPosType", "0").toInt();
    QString strLocation = QString("set_location##%1##%2").arg(nCoorTypeIndex).arg(nLocationPosType);

    LOG_INFO(strLocation.toStdString());
    _location(strLocation);
}

void ProcessCad2D::update_location_default()
{
	int nCoorTypeIndex = try_get_ini_para("m_nStopPosCoorTypeIndex", "0").toInt();
	int nLocationPosType = try_get_ini_para("m_nLocationPosType", "0").toInt();
	QString strLocation = QString("set_default##%1##%2").arg(nCoorTypeIndex).arg(nLocationPosType);

    LOG_INFO(strLocation.toStdString());
    _location(strLocation);
}

/**
 * @brief ProcessCad2D::update_current_pos
 * @param pCurPos 各轴坐标值，单位：毫米/DATA_UNIT
 * @param nAxisNum 轴数量
 */
void ProcessCad2D::update_current_pos(int* pCurrentPos, int nAxisNum)
{
    LOG_INFO(QString("nAxisNum = %1").arg(nAxisNum).toStdString());
    
    if (!pCurrentPos) {
        LOG_ERROR("pCurrentPos is null");
        return;
    }

    if (nAxisNum >= 2) {
        MPoint curPt = MPoint(pCurrentPos[0], pCurrentPos[1]);
        _draws.value(m_strCurSelCadId)->SetCurLaserPos(curPt);
    } else {
        LOG_WARNING("nAxisNum < 2, cannot update position");
    }
}

/** 外部调用接口，加工数据是原数据时，从运控读当前段号，更新状态到数据源
 * @brief ProcessCad2D::SetCurrentProcessStd_Single
 * @param cCrdIndex 坐标系号
 * @param nCurrentPointIndex 当前段号
 * @param pCurrentPos 各轴坐标，单位um
 * @param nAxisNum 轴数量
 * @return 0.表示功能执行正常  非0.异常
 */
int ProcessCad2D::SetCurrentProcessStd(unsigned char cCrdIndex, unsigned int nCurrentPointIndex, int* pCurrentPos, int nAxisNum)
{
    LOG_INFO(QString("cCrdIndex = %1, nCurrentPointIndex = %2, nAxisNum = %3").arg(cCrdIndex).arg(nCurrentPointIndex).arg(nAxisNum).toStdString());
    
    if (!pCurrentPos) {
        LOG_ERROR("pCurrentPos is null");
        return -1;
    }
    
    auto pSource = _sources.value(m_strCurSelCadId);
    if (!pSource) {
        LOG_ERROR("pSource is null in SetCurrentProcessStd");
        return -1;
    }

    int nRes = pSource->SetCurrentProcessStd_Single(cCrdIndex, nCurrentPointIndex, pCurrentPos, nAxisNum);
    update_current_pos(pCurrentPos, nAxisNum);
    return nRes;
}
/** 外部调用接口 标记当前系统的加工状态
 * @brief ProcessCad2D::SetSystemProcessStd
 * @param nSystemProcessStd  0.停止中  1.加工中  2.暂停中
 */
void ProcessCad2D::SetSystemProcessStd(int nSystemProcessStd)
{
    LOG_INFO(QString("nSystemProcessStd = %1").arg(nSystemProcessStd).toStdString());

    //参数宏定义，取值范围0~2
// SYSTEM_PROCESS_STD_STOP  0
// SYSTEM_PROCESS_STD_WORK  1
// SYSTEM_PROCESS_STD_PAUSE  2
    if (nSystemProcessStd < 0 || nSystemProcessStd>2) {
        LOG_WARNING("Invalid nSystemProcessStd: " << nSystemProcessStd);
        return;
    }
    
    auto pSource = _sources.value(m_strCurSelCadId);
    if (!pSource) {
        LOG_ERROR("pSource is null in SetSystemProcessStd");
        return;
    }
    
    pSource->SetSystemProcessStd(nSystemProcessStd);
}

int ProcessCad2D::GetSystemProcessStd()
{
    auto pSource = _sources.value(m_strCurSelCadId);
    if (!pSource) {
        LOG_ERROR("pSource is null in GetSystemProcessStd");
        return -1;
    }
    return pSource->GetSystemProcessStd();
}

/** 设置算法运行状态，设置遮罩状态
 * @brief ProcessCad2D::SetAlgorithmRunStd
 * @param nStd 0.遮罩关闭 算法运行状态设置为未运行   1.遮罩打开  算法运行状态为 正在运行
 */
void ProcessCad2D::SetAlgorithmRunStd(int nStd)
{
    emit m_trans->update_date_lock(nStd);
    ElementBase::SetAlgorithmRunStd(nStd);
}

/**
 * @brief 设置按钮锁定状态（只锁定按钮区域，不锁定画布）
 * @param nStd 1-锁定按钮区域  0-解锁
 */
void ProcessCad2D::SetButtonLockStd(int nStd)
{
    LOG_INFO(QString("nStd = %1").arg(nStd).toStdString());

    if(m_trans) {
        emit m_trans->update_button_lock(nStd);
    } else {
        LOG_WARNING("m_trans is null");
    }
}

void ProcessCad2D::addLeadEdges(QList<CDraw*>& drawings, int leadMode, bool onlyWhenHasLead)
{
    LOG_INFO(QString("drawings size = %1, leadMode = %2, onlyWhenHasLead = %3").arg(drawings.size()).arg(leadMode).arg(onlyWhenHasLead).toStdString());

    if (drawings.size() == 0)
    {
        LOG_WARNING("drawings is empty");
        return;
    }
    
    auto pSource = _sources.value(m_strCurSelCadId);
    if (!pSource) {
        LOG_ERROR("pSource is null in addLeadEdges");
        return;
    }

    foreach(auto tDraw, pSource->m_DrawList) {
        if (!tDraw) {
            LOG_WARNING("tDraw is null in m_DrawList");
            continue;
        }
        if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
            tDraw->SetSelected(false);
        }
    }

    //正常选择
    QList<CDraw*> tSelList;
    foreach(auto pDraw, pSource->m_DrawList) {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in m_DrawList during selection");
            continue;
        }
        if (pDraw->isSelected()) {
            tSelList.append(pDraw);
        }
    }

    //    if (tSelList.empty())
    //    {
    //        tSelList = _sources.value(m_strCurSelCadId)->m_DrawList;
    //    }

    CurveOptm cvoptm;
    cvoptm.IAddLead(tSelList);

    m_processType = CAD_OP_ADD_LEAD;
    m_smoothTimer->start();
    SetAlgorithmRunStd(1);//打开遮罩

    return;
}

void ProcessCad2D::_edit_point(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    QStringList list = strType.split("##");
    if (list.at(0) == "finish_edit_mode") {
        _operates.value(m_strCurSelCadId)->CurrentDrawEnd();
        _sources.value(m_strCurSelCadId)->SetViewType(VIEWTYPE_SEL, "SelNull");
        _sources.value(m_strCurSelCadId)->m_KeySts.nLButtonTimes = 0;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            pDraw->HighLightElement(-1, -1, QPoint(0, 0));//重置绘制状态
        }
        _sources.value(m_strCurSelCadId)->m_nCurveMeasure = 0;
        emit m_trans->qml_FinishDraw();
    }
    else if (list.at(0) == "set_ldc_type") {
        QList<MPoint> tPointList;
        int nTatol = _sources.value(m_strCurSelCadId)->GetEditPointTechInfo(tPointList);
        if (nTatol > 0) {
            MPoint pt = tPointList[0];
            int nLaserLdcType = pt.GetTechEnableStd();
            QString str = QString("%1").arg(nLaserLdcType);
            set_ini_para("m_nLaserLdcType", str);
            emit m_trans->edit_point_tech(nLaserLdcType, 0);
        }
    }
    else if (list.at(0) == "reset_ldc_type_all") {
        _sources.value(m_strCurSelCadId)->ResetAllPointTechInfo(-1, 0);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "update_layer_ldc_value") {
        QList<MPoint> tPointList;
        int nLaserLdcType = list.at(1).toInt();
        _sources.value(m_strCurSelCadId)->SetEditPointTechInfo(nLaserLdcType, 0);
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "delete_edit_point") {
        if (ElementBase::GetEnableEditPoint() == 1) {
            _sources.value(m_strCurSelCadId)->DeleteSelDrawPoint();
        }
    }
}

void ProcessCad2D::_chamfer(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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

    return;
}

void ProcessCad2D::_clear_tech(QString strType)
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

void ProcessCad2D::_micro_connect(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    QStringList list = strType.split("##");

    if (list.at(0) == "auto_micro") {
        auto microParam = makeMircoParam(this);

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
                tDraw->SetSelected(false);
            }
        }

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

        QList<Curve*> curves;
        Curve* pCurve = nullptr;
        foreach(auto pDraw, tSelList) {
            if (pDraw->getDrawType() == DRAWTYPE_GROUP)
            {
                for (const auto& draw : ((CGroup*)pDraw)->getGroupList())
                {
                    pCurve = (Curve*)draw;
                    curves.append(pCurve);
                }
            }
            else if (pDraw->getDrawType() == DRAWTYPE_PIECE)
            {
                for (const auto& draw : ((CPiece*)pDraw)->m_CurveList)
                {
                    pCurve = (Curve*)draw;
                    curves.append(pCurve);
                }
            }
            else
            {
                pCurve = (Curve*)pDraw;
                curves.append(pCurve);
            }

            for (const auto& curve : curves) {

                for (auto& sec : curve->GetEleList())
                {
                    if (sec->getTechType() == TECH_MICRO)
                    {
                        sec->setTechType(TECH_NONE);
                    }
                }
            }
        }

        //_sources.value(m_strCurSelCadId)->update();

        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();

        //判断内外膜
        //ContourHierarchy contourHierarchy;
        //contourHierarchy.sort(tSelList);

        //添加微连
        CurveOptm cvoptm;
        cvoptm.IAddMicroSetting(&microParam);
        cvoptm.IAddMicro(tSelList);
        //        for (const auto& curve : tSelList)
        //        {
        //            delete curve;
        //        }


        m_processType = CAD_OP_MICRO_CONNECT;
        m_smoothTimer->start();
        SetAlgorithmRunStd(1);//打开遮罩
    }
    else if (list.at(0) == "manual_micro") {
    }
    else if (list.at(0) == "close_micro") {//清除微连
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

        foreach(auto pDraw, tSelList) {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE ||
                pDraw->getDrawType() == DRAWTYPE_CIRCLE ||
                pDraw->getDrawType() == DRAWTYPE_ELLIPSE)
            {
                Curve* pCurve = dynamic_cast<Curve*>(pDraw);
                if (pCurve)
                {
                    if (pCurve->getCompensateList().isEmpty())
                    {
                        for (auto& sec : pCurve->GetEleList())
                        {
                            if (sec->getTechType() == TECH_MICRO)
                            {
                                sec->setTechType(TECH_NONE);
                            }
                        }
                    }
                    else
                    {
                        for (auto& sec : pCurve->getCompensateList())
                        {
                            if (sec->getTechType() == TECH_MICRO)
                            {
                                sec->setTechType(TECH_COMPENSATE);
                            }
                        }
                    }
                }
            }
        }

        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    }
    else if (list.at(0) == "set_line_color") {//设置引线颜色
        ElementBase::SetClrMicro(QColor(list.at(1)));
    }
    /*
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    */
}

void ProcessCad2D::_text(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    QStringList list = strType.split("##");
    if (list.at(0) == "textToGroup") {//TextPart.qml 文字转曲线
        _sources.value(m_strCurSelCadId)->SelTextToGroup();
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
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
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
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
        _sources.value(m_strCurSelCadId)->update();
        //_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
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

void ProcessCad2D::_show(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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

void ProcessCad2D::_sort(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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

    vlog("执行排序-" + strType);
    std::string sortMethod = strType.toStdString();
    sort(shapes, parameters, sortMethod);
    m_processType = CAD_OP_SORT;
    m_smoothTimer->start();

    //    _sources.value(m_strCurSelCadId)->update();
    //    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void setShortValue(unsigned short& __src, unsigned short value, int nType)
{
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

void setShortBitValue(unsigned short& __src, char __bit, char __val)
{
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

void ProcessCad2D::_leader_line(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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
                tech.m_cLeaderLineDir = 0;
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
                            setShortValue(tech.m_sBitLeadLineFunc, ref, 1);
                            //pCurGraphical->setShortValue("m_sBitLeadLineFunc", ref, 1);
                        }
                    }
                    if (j == 10)
                    {
                        if (bitValue[j] == 1)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 10, 1);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 11, 0);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 0);
                        }
                        else if (bitValue[j] == 2)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 10, 0);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 11, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 0);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 1);
                        }
                        else if (bitValue[j] == 3)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 10, 1);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 11, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 10, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 11, 1);
                        }
                    }
                    if (j == 13)
                    {
                        if (bitValue[j] == 1)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 13, 1);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 14, 0);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 0);
                        }
                        else if (bitValue[j] == 2)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 13, 0);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 14, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 0);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 1);
                        }
                        else if (bitValue[j] == 3)
                        {
                            setShortBitValue(tech.m_sBitLeadLineFunc, 13, 1);
                            setShortBitValue(tech.m_sBitLeadLineFunc, 14, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 13, 1);
                            //                            pCurGraphical->setShortBitValue("m_sBitLeadLineFunc", 14, 1);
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
        if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
            return;
        }
        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("_leader_line");//lxz
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw == nullptr) {
                continue;
            }
            pDraw->ClearLeaderLine();

            auto tech = pDraw->getFiberLaserTech();
            tech.m_sBitLeadLineFunc = 0;
            pDraw->setFiberLaserTech(tech);
        }
        //_sources.value(m_strCurSelCadId)->source_unlock("_leader_line");//lxz
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->CalDrawRect();
        _sources.value(m_strCurSelCadId)->update();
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
        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("_leader_line");//lxz

        QList<CDraw*> validDrawList;
        auto drawings = _sources.value(m_strCurSelCadId)->m_DrawList;
        for (auto pDraw : drawings)
        {
            auto tech = pDraw->getFiberLaserTech();
            if (0 != tech.m_sBitLeadLineFunc)
            {
                validDrawList.push_back(pDraw);
            }
        }

        addLeadEdges(validDrawList, addLeadCmd);

        //_sources.value(m_strCurSelCadId)->source_unlock("_leader_line");//lxz
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
    }

    //_sources.value(m_strCurSelCadId)->update();
    //_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void ProcessCad2D::_align(QString strType)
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);

    return;
}

void ProcessCad2D::_mirror(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    if (strType == "menuXmirror") {
        _sources.value(m_strCurSelCadId)->XMirror();
    }
    else if (strType == "menuYmirror") {
        _sources.value(m_strCurSelCadId)->YMirror();
    }
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);

    return;
}

void ProcessCad2D::_rotate(QString strType)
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);

    return;
}

void ProcessCad2D::_moveto(QString strType)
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void ProcessCad2D::_size_align(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());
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

    return;
}

void ProcessCad2D::_make_array(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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

        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("_make_array");//lxz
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

        //_sources.value(m_strCurSelCadId)->source_unlock("_make_array");//lxz
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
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

        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("_make_array");//lxz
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

        //_sources.value(m_strCurSelCadId)->source_unlock("_make_array");//lxz
        _sources.value(m_strCurSelCadId)->ClearAllSelect();
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void ProcessCad2D::_curve_optimize(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    QStringList list = strType.split("##");

    if (list.at(0) == "check_interference") {//干涉检查
        SetAlgorithmRunStd(1);//打开遮罩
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
        SetAlgorithmRunStd(0);//关闭遮罩
    }
    else if (list.at(0) == "smooth") {//曲线平滑
        m_tDrawList.clear();
        QList<CDraw*> tSelList;

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
                tDraw->SetSelected(false);
            }
        }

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
        int nDisableLongLine = list.at(5).toInt();
        if (nSmoothType == 0) {
            SetAlgorithmRunStd(1);//打开遮罩
            //长直线最小长度
            double dLongLineLength = 0.0;
            if (nDisableLongLine)
            {
                dLongLineLength = list.at(6).toDouble();
                if (dLongLineLength < 1e-6) dLongLineLength = 1e-5;
            }

            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList)
            {
                if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
            //_sources.value(m_strCurSelCadId)->ClearAllSelect();
            //_sources.value(m_strCurSelCadId)->m_DrawList.clear();
            //此处调用平滑函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

            //曲线平滑
            CurveOptm cvoptm;
            cvoptm.ICurveSmoothingSetting(nSmoothType, dSmoothPrecision, dSmoothLmtAngle, dLongLineLength, nPolySmoothTimes);
            cvoptm.ICurveSmoothing(tSelList);
            //for (const auto& curve : tSelList) delete curve;
            m_processType = CAD_OP_SMOOTH;
            m_smoothTimer->start();
        }
        else if (nSmoothType == 1) {//多线段平滑
        }
        else if (nSmoothType == 2) {//样条平滑
        }
    }
    else if (list.at(0) == "combine") {//合并相连
        SetAlgorithmRunStd(1);//打开遮罩
        int iCombineTypeIndex = try_get_ini_para("m_nCombineFrame", "0").toInt();
        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;

        if (_sources.value(m_strCurSelCadId)->GetDrawListCount() == 0) {
            SetAlgorithmRunStd(0);//关闭遮罩
            return;
        }

        if (iCombineTypeIndex != 1)
        {
            _sources.value(m_strCurSelCadId)->SelectAll();
        }

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
                tDraw->SetSelected(false);
            }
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
        //合并相连线
        CurveOptm cvoptm;
        cvoptm.IMergeCurveSetting(dCombineMaxDist);
        cvoptm.IMergeCurve(tSelList);
        //for (const auto& curve : tSelList) delete curve;

        m_processType = CAD_OP_COMBINE;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "clear_micro") {//清除微小图形
        SetAlgorithmRunStd(1);//打开遮罩
        double dMicroCurveLength = list.at(1).toDouble();
        m_tDrawList.clear();

        QList<CDraw*> tSelList;

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
                tDraw->SetSelected(false);
            }
        }

        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
                continue;
            }
            if (pDraw->isSelected() == true && pDraw->getDrawType() != DRAWTYPE_TEXT) {
                tSelList.append(pDraw);
            }
            else {
                m_tDrawList.append(pDraw);
            }
        }
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();

        //去除极小图形
        CurveOptm cvoptm;
        cvoptm.IRmvTinySetting(dMicroCurveLength);
        cvoptm.IRmvTiny(tSelList);
        //for (const auto& curve : tSelList) delete curve;

        m_processType = CAD_OP_REMOVE_TINY;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "clear_repeat") {//清除重复线
        SetAlgorithmRunStd(1);//打开遮罩
        double dClearRepeatMaxDist = list.at(1).toDouble();
        //作用范围：0.对cad所有图形生效  1.对选中图形生效
        int nClearRepeatTypeIndex = list.at(2).toInt();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;

        if (_sources.value(m_strCurSelCadId)->GetDrawListCount() == 0) {
            SetAlgorithmRunStd(0);//关闭遮罩
            return;
        }

        if (nClearRepeatTypeIndex != 1)
        {
            _sources.value(m_strCurSelCadId)->SelectAll();
        }

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT || tDraw->getDrawType() == DRAWTYPE_POINT) {
                tDraw->SetSelected(false);
            }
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

        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用合并相连函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //去除重复线
        CurveOptm cvoptm;
        cvoptm.IRmvDupSetting(dClearRepeatMaxDist);
        cvoptm.IRmvDup(tSelList);
        //for (const auto& curve : tSelList) delete curve;

        m_processType = CAD_OP_REMOVE_DUPLICATED;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "close_curve") {//自动闭合
        SetAlgorithmRunStd(1);//打开遮罩
        int iCombineTypeIndex = try_get_ini_para("m_nCombineFrame", "0").toInt();
        double dCombineMaxDist = try_get_ini_para("m_dCombineMaxDist", "1").toDouble();
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        if (iCombineTypeIndex == 1) {//选中图形进行合并相连线
            if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
                SetAlgorithmRunStd(0);//关闭遮罩
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    if (pDraw->getDrawType() == DRAWTYPE_GROUP) {
                        CGroup* pGroup = (CGroup*)pDraw;
                        if (pGroup->getGroupType() == GroupType::GT_NONE) {
                            tSelList.append(pDraw);
                        }
                        else {
                            m_tDrawList.append(pDraw);
                        }
                    }
                    else {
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
                SetAlgorithmRunStd(0);//关闭遮罩
                return;
            }
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
                if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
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
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();
        //此处调用合并相连函数，tSelList作为数据源，使用完把tSelList内存释放掉，新生成的图形重新加入到m_DrawList

        //合并相连线
        CurveOptm cvoptm;
        cvoptm.IMergeCurveSetting(dCombineMaxDist);
        cvoptm.IMergeCurve(tSelList);
        //for (const auto& curve : tSelList) delete curve;

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT) {
                tDraw->SetSelected(false);
            }
        }
        m_processType = CAD_OP_COMBINE;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "simplify_nodes") {//简化节点
        SetAlgorithmRunStd(1);//打开遮罩
        m_tDrawList.clear();
        QList<CDraw*> tSelList;
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
                continue;
            }
            if (pDraw->isSelected()) {
                tSelList.append(pDraw);
            }
            else {
                m_tDrawList.append(pDraw);
            }
        }
        //_sources.value(m_strCurSelCadId)->ClearAllSelect();
        //_sources.value(m_strCurSelCadId)->m_DrawList.clear();

        CurveOptm cvoptm;
        cvoptm.ISimplyfyNodes(tSelList);
        //for (const auto& curve : tSelList) delete curve;

        foreach(auto tDraw, _sources.value(m_strCurSelCadId)->m_DrawList) {
            if (tDraw->getDrawType() == DRAWTYPE_TEXT) {
                tDraw->SetSelected(false);
            }
        }
        m_processType = CAD_OP_SIMPLYFY;
        m_smoothTimer->start();
    }
    else if (list.at(0) == "trim_piece") {//修剪零件
    }
    else if (list.at(0) == "straighten") {//摆正
        //摆正开始
        if (!_sources.isEmpty() && m_straightenProcessAlive == 0)
        {
            SetAlgorithmRunStd(1);//打开遮罩
            QList<CDraw*> tSelList;
            foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_DrawList)
            {
                if (pDraw == nullptr || pDraw->getDrawType() == DRAWTYPE_TEXT) {
                    continue;
                }
                if (pDraw->isSelected()) {
                    tSelList.append(pDraw);
                }
                else {
                    m_tDrawList.append(pDraw);
                }
            }
            CurveOptm cvoptm;
            cvoptm.Straighten(tSelList, 20);
            m_processType = CAD_OP_STRAGHTEN;
			m_straightenProcessAlive = 1;
            QtConcurrent::run(this, &ProcessCad2D::straightenProcess);
        }
    }
    return;
}

void ProcessCad2D::_flycut(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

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

            pFlyCutRectParam->maxFlyDist = 0;
            pFlyCutRectParam->segLen = 0;
            pFlyCutRectParam->smoothRadius = 0;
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

        double sinkingHeight = try_get_ini_para("m_dFlycutCircleSinkHeight", "0").toDouble();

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

        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
    else if (list.at(0) == "set_flycut_off_color") {
        ElementBase::SetClrFlycutOff(QColor(list.at(1)));
    }

    if (list.at(0) != "clear_flycut")
    {
        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("clear_flycut");//lxz
        m_paths.clear();
        CInterface_FlyCut(_sources.value(m_strCurSelCadId)->m_SelList, pParam, m_paths);
        m_processType = CAD_OP_FLY_CUT;
        //_sources.value(m_strCurSelCadId)->source_unlock("clear_flycut");//lxz
        m_smoothTimer->start();
    }

    return;
}

void ProcessCad2D::_coedge(QString strType)
{
    LOG_INFO(QString("strType = %1").arg(strType).toStdString());

    QStringList list = strType.split("##");

    QList<CDraw*> paths;
    bool ok = false;

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
    if (list.at(0) == "rect") {//手动共边
		ok = _coedge_type_c(selList, paths); //先用C型共边代替手动共边功能

        //int nComEdgeStartPos = try_get_ini_para("m_nComEdgeStartPos", "0").toInt();
        //int nComEdgeType = try_get_ini_para("m_nComEdgeType", "0").toInt();
        //int nCoEdgeUseCutOver = try_get_ini_para("m_nCoEdgeUseCutOver", "0").toInt();
        //int nCoEdgeCutOverLen = DATA_UNIT * try_get_ini_para("m_dCoEdgeCutOverLen", "0").toInt();

        //CoEdgeAlgo coEdgeAlgo;

        //CE_StartPostion pos = CE_LEFT_TOP;
        //if (0 == nComEdgeStartPos)
        //{
        //    pos = CE_LEFT_TOP;
        //}
        //else if (1 == nComEdgeStartPos)
        //{
        //    pos = CE_RIGHT_TOP;
        //}
        //else if (2 == nComEdgeStartPos)
        //{
        //    pos = CE_LEFT_BOT;
        //}
        //else if (3 == nComEdgeStartPos)
        //{
        //    pos = CE_RIGHT_BOT;
        //}
        //coEdgeAlgo.setStartPos(pos);

        //CE_PATH_TYPE type = CE_STYLE_C_SNAKE;
        //if (0 == nComEdgeType)
        //{
        //    type = CE_STYLE_ORTH;
        //}
        //else if (1 == nComEdgeType)
        //{
        //    type = CE_STYLE_OUT_FIRST;
        //}
        //else if (2 == nComEdgeType)
        //{
        //    type = CE_STYLE_OUT_LAST;
        //}
        //else if (3 == nComEdgeType)
        //{
        //    type = CE_STYLE_INDIVIDUAL_SNAKE;
        //}
        //else if (4 == nComEdgeType)
        //{
        //    type = CE_STYLE_INDIVIDUAL_LADDER;
        //}

        //coEdgeAlgo.setPathType(type);

        //coEdgeAlgo.setOverCut(nCoEdgeUseCutOver == 1);
        //coEdgeAlgo.setOverCutLen(nCoEdgeCutOverLen);

        //ok = coEdgeAlgo.calcCoEdge(selList, paths);
        //if (ok)
        //{
        //    for (auto pDraw : selList)
        //    {
        //        drawList.removeOne(pDraw);
        //    }

        //    selList.clear();
        //    selList.push_back(paths.at(0));
        //    drawList.push_back(paths.at(0));
        //}
    }
    else if (list.at(0) == "type_c") {//C型共边
        ok = _coedge_type_c(selList, paths);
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

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);

    return;
}

bool ProcessCad2D::_coedge_type_c(QList<CDraw*>& selList, QList<CDraw*>& paths)
{
    LOG_INFO(QString("selList.size = %1, paths.size = %2").
        arg(selList.size()).arg(paths.size()).toStdString());

    CoEdgeAlgo coEdgeAlgo;
    
    // 使用新的通用共边算法，支持任意形状
    UniversalCoEdgeParam param;
    param.tolerance = 100;            // 共边检测容差（微米）
    param.enableForNonRect = true;    // 允许非矩形共边
    param.useOptimizedPath = true;    // 使用优化路径（C型蛇形）
    param.arcSegmentCount = 32;       // 圆弧离散化段数
    
    return coEdgeAlgo.calcUniversalCoEdge(selList, paths, param);
}

void ProcessCad2D::_operator_dir(QString strType)
{
    QStringList list = strType.split("##");

    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    m_withLeadDrawings.clear();
    for (auto d : selList)
    {
        DCurves curves = GeoUtility::explode({ d });

        bool hasLeadIn = false;
        for (auto c : curves)
        {
            auto type = c->getDrawType();
            if (type == DRAWTYPE_CURVE || type == DRAWTYPE_CIRCLE || type == DRAWTYPE_ELLIPSE)
            {
                auto eles = c->GetEleList();
                for (auto e : eles)
                {
                    if (e->getLeadInCount() > 0)
                    {
                        hasLeadIn = true;
                    }
                }
            }
        }

        if (hasLeadIn)
        {
            m_withLeadDrawings.push_back(d);
        }
    }

    bool techReCalculated = false;

    if (list.at(0) == "tran_dir") {//反向
        auto pSource = _sources.value(m_strCurSelCadId);
        auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
        TechParameter param = pSource->m_techParam;

        for (auto pDraw : selList)
        {
            if (pDraw->getDrawType() == DRAWTYPE_CURVE || pDraw->getDrawType() == DRAWTYPE_CIRCLE || pDraw->getDrawType() == DRAWTYPE_ELLIPSE)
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
                    auto groupType = pGroup->getGroupType();

                    // don't reverse coedge / flycut
                    if (groupType != GT_COEDGE && groupType != GT_FLYCUT)
                    {
                        if (groupType == GT_BRIDGE || (items.size() == 1 && items.at(0)->getDrawType() == DRAWTYPE_CURVE))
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
            else if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                CPiece* pPiece = dynamic_cast<CPiece*>(pDraw);
                if (pPiece) {
                    foreach(auto pItem, pPiece->m_CurveList) {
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

    m_ids.clear();
    for (auto pDraw : selList)
    {
        if (pDraw->HasLeadEdges())
        {
            auto it = std::find(m_withLeadDrawings.begin(), m_withLeadDrawings.end(), pDraw);
            if (it == _sources.value(m_strCurSelCadId)->m_DrawList.end())
            {
                m_withLeadDrawings.append(pDraw);
                int id = drawList.indexOf(pDraw);
                m_ids.push_back(id);
            }
        }
    }

    std::vector<CDraw*> vec{ m_withLeadDrawings.begin(), m_withLeadDrawings.end() };
    operate_leader_line(vec);

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
    _sources.value(m_strCurSelCadId)->update();
}

void ProcessCad2D::_interface_cut(QString strType)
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
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void ProcessCad2D::_ring_cut(QString strType)
{
    QStringList list = strType.split("##");

    auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
    auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;

    if (list.at(0) == "creat_ring_cut") {
        RingCutParam ringCutParam = makeRingCutParam(this);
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

    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();

    return;
}

void ProcessCad2D::_bridge(QString strType)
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
            if (pShape->getDrawType() != DRAWTYPE_GROUP)
            {
                continue;
            }

            CGroup* pGroup = dynamic_cast<CGroup*>(pShape);
            if (!pGroup)
            {
                continue;
            }

            if (!clearBridge(pShape))
            {
                continue;
            }

            auto it = std::find(_sources.value(m_strCurSelCadId)->m_DrawList.begin(), _sources.value(m_strCurSelCadId)->m_DrawList.end(), pGroup);
            if (it != _sources.value(m_strCurSelCadId)->m_DrawList.end())
            {
                auto pos = std::distance(_sources.value(m_strCurSelCadId)->m_DrawList.begin(), it);

                // remove the group shell and insert inner items in draw list
                auto items = pGroup->getGroupList();
                if (items.size() > 1)
                {
                    for (auto pItem : items)
                    {
                        _sources.value(m_strCurSelCadId)->m_DrawList.insert(pos, pItem);
                    }

                    _sources.value(m_strCurSelCadId)->RemoveDrawListNode(pGroup);
                    _sources.value(m_strCurSelCadId)->RemoveSelListNode(pGroup);

                    pGroup->clearGroupList();
                    delete pGroup;
                    pGroup = nullptr;
                }
            }
        }

        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        _sources.value(m_strCurSelCadId)->update();
    }
}

void ProcessCad2D::_modify(QString strType)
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

void ProcessCad2D::_cool_point(QString strType)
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

        QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
        //_sources.value(m_strCurSelCadId)->source_lock("coolDownAutomatically");//lxz
        bool ok = BusinessUtility::coolDownAutomatically(selList, checkLeadIn, checkAngle, dCoolPtMaxAngle / 180 * M_PI);
       // _sources.value(m_strCurSelCadId)->source_unlock("coolDownAutomatically");//lxz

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

    return;
}

void ProcessCad2D::_location(QString strType)
{
    LOG_INFO(strType.toStdString());
    QStringList list = strType.split("##");
    if (list.size() <= 0) return;
    if (list.at(0) == "set_location") 
    {
        //柏楚的方式
        //if (list.size() < 3) return;
        //int nCoorTypeIndex = list.at(1).toInt();
        //int nLocationPosType = list.at(2).toInt();
        //if (nCoorTypeIndex == 0) {
        //    //停靠点相对模式
        //    double offsetx, offsety;
        //    CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
        //    QPoint stopPos = tDrawRect.GetRectPoint(nLocationPosType, _sources.value(m_strCurSelCadId)->m_nOrigin);
        //    MPoint curPos = _draws.value(m_strCurSelCadId)->GetCurLaserPos();
        //    offsetx = curPos.x() - stopPos.x();
        //    offsety = curPos.y() - stopPos.y();
        //    _sources.value(m_strCurSelCadId)->TransMoveDraw(offsetx, offsety);
        //    stopPos.setX(stopPos.x() + offsetx);
        //    stopPos.setY(stopPos.y() + offsety);
        //    set_ini_para("m_dStopPosX", QString("%1").arg(stopPos.x() / DATA_UNIT)); //
        //    set_ini_para("m_dStopPosY", QString("%1").arg(stopPos.y() / DATA_UNIT)); //
        //    _draws.value(m_strCurSelCadId)->m_ptStopPos = GeoUtility::toMPoint(stopPos);

        //    _sources.value(m_strCurSelCadId)->update();
        //    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        //    emit m_trans->qml_fresh_parameter();
        //}
        

        //艾特的方式
		if (list.size() < 3) return;
		int nCoorTypeIndex = list.at(1).toInt();
		int nLocationPosType = list.at(2).toInt();
		if (nCoorTypeIndex == 0)			//停靠点相对模式 
		{
			// 根据nLocationPosType选择停靠位置，将图形的指定位置移动到坐标轴零点 (0,0)
			CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
			// 获取图形边界矩形上根据nLocationPosType指定的点
			QPoint stopPos = tDrawRect.GetRectPoint(nLocationPosType, _sources.value(m_strCurSelCadId)->m_nOrigin);

			// 计算偏移量：将指定位置的点移动到坐标轴零点 (0,0)
			double offsetx = 0 - stopPos.x();
			double offsety = 0 - stopPos.y();
			_sources.value(m_strCurSelCadId)->TransMoveDraw(offsetx, offsety);

			// 设置停靠点为坐标轴零点 (0,0)
			set_ini_para("m_dStopPosX", "0");
			set_ini_para("m_dStopPosY", "0");
			_draws.value(m_strCurSelCadId)->m_ptStopPos = MPoint(0, 0);

			_sources.value(m_strCurSelCadId)->update();
			_sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
			emit m_trans->qml_fresh_parameter();
		}
    }
    else if (list.at(0) == "set_default") //艾特的方式
    {
        if(list.size() < 3) return;
		int nCoorTypeIndex = list.at(1).toInt();
		int nLocationPosType = list.at(2).toInt();
        if (nCoorTypeIndex == 0)			//停靠点相对模式 
        {
            // 根据nLocationPosType选择停靠位置，将图形的指定位置移动到坐标轴零点 (0,0)
            CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
            // 获取图形边界矩形上根据nLocationPosType指定的点
            QPoint stopPos = tDrawRect.GetRectPoint(nLocationPosType, _sources.value(m_strCurSelCadId)->m_nOrigin);

            // 计算偏移量：将指定位置的点移动到坐标轴零点 (0,0)
            double offsetx = 0 - stopPos.x();
            double offsety = 0 - stopPos.y();
            _sources.value(m_strCurSelCadId)->TransMoveDraw(offsetx, offsety);

            // 设置停靠点为坐标轴零点 (0,0)
            set_ini_para("m_dStopPosX", "0");
            set_ini_para("m_dStopPosY", "0");
            _draws.value(m_strCurSelCadId)->m_ptStopPos = MPoint(0, 0);

            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            emit m_trans->qml_fresh_parameter();
        }
    }
    else if (list.at(0) == "set_default") {
        // 设置停靠点到坐标轴零点 (0,0)，将整个图形移动到零点上方
        CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
        // 获取图形边界矩形的左下角点（最小点）
        QPoint minPoint = tDrawRect.MinPoint();
        // 计算图形高度
        int drawHeight = tDrawRect.Height();

        // 计算偏移量：
        // X方向：将图形左边移到X=0
        // Y方向：将图形底边移到Y=图形高度的位置（这样图形完全在零点上方）
        double offsetx = 0 - minPoint.x();
        double offsety = drawHeight - minPoint.y();
        _sources.value(m_strCurSelCadId)->TransMoveDraw(offsetx, offsety);

        // 设置停靠点为坐标轴零点 (0,0)
        set_ini_para("m_dStopPosX", "0");
        set_ini_para("m_dStopPosY", "0");
        _draws.value(m_strCurSelCadId)->m_ptStopPos = MPoint(0, 0);

        _sources.value(m_strCurSelCadId)->update();
        _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
        emit m_trans->qml_fresh_parameter();

        LOG_INFO(QString("set_default: move drawing above origin, height=%1, offset=(%2,%3)").arg(drawHeight).arg(offsetx).arg(offsety).toStdString());
    }
    else if (list.at(0) == "set_stop_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetStopPos");
    }
    else if (list.at(0) == "set_move_pos") {
        _operates.value(m_strCurSelCadId)->change_style("SetMovePos");
    }

    return;
}

void ProcessCad2D::_simulate(QString strType)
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
        if (_sources.value(m_strCurSelCadId)->m_DrawList.count() == 0) {
            return;
        }

        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        //生成模拟节点
        SetAlgorithmRunStd(1);
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint(dMaxDist, dMinDist, dPointLen, &nTotalPoint);
        SetAlgorithmRunStd(0);
        //显示模拟加工进度 - 初始进度为0
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(0.0));
        //显示模拟加工时间 - 初始时间为0
        send_cmd("ProcessCad2D", "update_use_time##00:00:00");

        //启动定时器
        _sources.value(m_strCurSelCadId)->start_timer(50, nSimulateSpeedType);

        //启动模拟进度更新 - 使用invokeMethod确保在主线程执行
        QMetaObject::invokeMethod(this, "startSimulateProgressMonitor", Qt::QueuedConnection);
    }
    else if (list.at(0) == "select_simulate") {
        if (GluePoint::GetSimulateState() == 1) {
            return;
        }
        if (_sources.value(m_strCurSelCadId)->m_SelList.count() == 0) {
            return;
        }
        double dPointLen = dPtLen;
        int nTotalPoint = 0;
        int nSimulateSpeedType = try_get_ini_para("m_nSimulateSpeedType", "0").toInt();
        //生成模拟节点
        _sources.value(m_strCurSelCadId)->CreatSimulatePoint_sel(dMaxDist, dMinDist, dPointLen, &nTotalPoint);

        //显示模拟加工进度 - 初始进度为0
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(0.0));
        //显示模拟加工时间 - 初始时间为0
        send_cmd("ProcessCad2D", "update_use_time##00:00:00");

        //启动定时器
        _sources.value(m_strCurSelCadId)->start_timer(50, nSimulateSpeedType);

        //启动模拟进度更新 - 使用invokeMethod确保在主线程执行
        QMetaObject::invokeMethod(this, "startSimulateProgressMonitor", Qt::QueuedConnection);
    }
    else if (list.at(0) == "stop_simulate") {
        _sources.value(m_strCurSelCadId)->stop_timer();

        //停止进度监控定时器
        if (m_simulateProgressTimer != nullptr) {
            m_simulateProgressTimer->stop();
            qDebug() << "手动停止进度监控定时器";
        }

        //模拟结束，进度设为100%
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(1.0));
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

void ProcessCad2D::_select(QString strType)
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

void ProcessCad2D::_nesting(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "add_part") {
        _sources.value(m_strCurSelCadId)->break_sel_group(1);//打算图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(1);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->set_sel_piece();//

        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                pDraw->SetSelected(false);
                _draws.value(m_strCurSelCadId)->AddNewPart(pDraw);
            }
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

    else if (list.at(0) == "add_board") {
        _sources.value(m_strCurSelCadId)->break_sel_group(1);//打算图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(1);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->set_sel_piece();//
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            pDraw->SetSelected(false);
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
    else if (list.at(0) == "creat_nest_base_draw") {//创建套料底图
        _draws.value(m_strCurSelCadId)->AddResultBaseDrawList(_sources.value(m_strCurSelCadId)->m_DrawList, 1);
    }
}

void ProcessCad2D::_template(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "add_template") {
        _sources.value(m_strCurSelCadId)->break_sel_group(1);//打散图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(1);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->set_sel_piece();//

        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                pDraw->SetSelected(false);
                _draws.value(m_strCurSelCadId)->AddNewTemplate(pDraw);
            }
        }
    }
    else if (list.at(0) == "set_template_name") {
        int nTemplateIndex = list.at(1).toInt();
        QString strPartName = list.at(2);
        DataSource::set_template_name(nTemplateIndex, strPartName);
    }
    else if (list.at(0) == "set_template_process") {
        int nTemplateIndex = list.at(1).toInt();
        int nEnableProcess = list.at(2).toInt();
        DataSource::set_template_process(nTemplateIndex, nEnableProcess);
    }
    else if (list.at(0) == "set_template_all_mirror") {
        int nTemplateIndex = list.at(1).toInt();
        int nEnableAllMirror = list.at(2).toInt();
        DataSource::set_template_all_mirror(nTemplateIndex, nEnableAllMirror);
    }
    else if (list.at(0) == "set_template_shape") {
        int nTemplateIndex = list.at(1).toInt();
        int nChangeShape = list.at(2).toInt();
        DataSource::set_template_shape(nTemplateIndex, nChangeShape);
    }
    else if (list.at(0) == "set_template_mirror") {
        int nTemplateIndex = list.at(1).toInt();
        int nMustMirror = list.at(2).toInt();
        DataSource::set_template_mirror(nTemplateIndex, nMustMirror);
    }
    else if (list.at(0) == "set_template_lmt_angle") {
        int nTemplateIndex = list.at(1).toInt();
        int nLimitAngle = list.at(2).toInt();
        DataSource::set_template_lmt_angle(nTemplateIndex, nLimitAngle);
    }
    else if (list.at(0) == "set_template_select_std") {
        int nTemplateIndex = list.at(1).toInt();
        int nValue = list.at(2).toInt();
        bool bSelect = nValue == 1 ? true : false;
        DataSource::set_template_select_std(nTemplateIndex, bSelect);
    }
    else if (list.at(0) == "set_template_select_all") {
        DataSource::set_template_select_all();
    }
    else if (list.at(0) == "set_template_select_null") {
        DataSource::set_template_select_null();
    }
    else if (list.at(0) == "set_template_select_reverse") {
        DataSource::set_template_select_reverse();
    }
    else if (list.at(0) == "delete_select_template") {
        DataSource::delete_select_template();
        _draws.value(m_strCurSelCadId)->updateQmlTemplatePage();
    }
    else if (list.at(0) == "delete_all_template") {
        DataSource::delete_all_template();
        _draws.value(m_strCurSelCadId)->updateQmlTemplatePage();
    }
    else if (list.at(0) == "show_scale_picture") {
        int nIndex = list.at(1).toInt();
        _draws.value(m_strCurSelCadId)->showTemplateScalePicture(nIndex);
        //通知qml弹窗并显示缩略图
        emit m_trans->template_show_scale(_sources.value(m_strCurSelCadId)->m_nScalePictureSize);
    }
}

void ProcessCad2D::_compensation(QString strType)
{
    QStringList list = strType.split("##");
    if (list.at(0) == "ok") {
        //内补宽度
        double dInternalCompensationWidth = try_get_ini_para("m_dInternalCompensationWidth", "0.5").toDouble();
        //外补宽度
        double dExternalCompensationWidth = try_get_ini_para("m_dExternalCompensationWidth", "0.5").toDouble();
        //拐角类型  0.直角  1.圆角  2.平角
        int nCompensationCornerType = try_get_ini_para("m_nCompensationCornerType", "0.5").toInt();
        //选项 0.内膜内缩。外模外扩  1.全部内缩  2.全部外扩  3.外模内缩，内模外扩
        int nCompensationRange = try_get_ini_para("m_nCompensationRange", "0.5").toInt();
        //对不封闭图形进行补偿
        int nCompensationUnclose = try_get_ini_para("m_nCompensationUnclose", "0.5").toInt();
        //同时保留原曲线和补偿
        int nCompensationReserveAll = try_get_ini_para("m_nCompensationReserveAll", "0.5").toInt();

        auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
        auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;
        TechParameter param;
        param.offsetParam.outerOffset = dExternalCompensationWidth * DATA_UNIT;
        param.offsetParam.innerOffset = dInternalCompensationWidth * DATA_UNIT;

        // 1: Miter; 2:Square; 3:Bevel; 4:Round
        if (0 == nCompensationCornerType)
        {
            param.offsetParam.cornerType = 1;
        }
        else if (1 == nCompensationCornerType)
        {
            param.offsetParam.cornerType = 4;
        }
        else if (2 == nCompensationCornerType)
        {
            param.offsetParam.cornerType = 2;
        }

        param.offsetParam.enlargeOutterContour = (nCompensationRange == 0 || nCompensationRange == 2);
        param.offsetParam.shrinkInnerContour = (nCompensationRange == 0 || nCompensationRange == 1);
        param.offsetParam.offsetOpenCurve = nCompensationUnclose == 1 ? true : false;
        param.offsetParam.keepOriginalCurve = nCompensationReserveAll == 1 ? true : false;

        std::vector<CDraw*> curvesWithLead = collectCurvesWithLead(selList);

        for (auto pDraw : curvesWithLead)
        {
            Curve* pCurve = dynamic_cast<Curve*>(pDraw);

            if (pCurve)
            {
                BusinessUtility::deleteLeads(pCurve);
            }
        }

        SetAlgorithmRunStd(1);
        QList<CDraw*> newShapes;
        bool ok = BusinessUtility::offsetWithTech(selList, drawList, newShapes, param);
        drawList += newShapes;
        SetAlgorithmRunStd(0);

        // regenerate lead edges after make compensation
        operate_leader_line(curvesWithLead);
    }
    else if (list.at(0) == "cancle_compensation") {
        std::vector<CDraw*> curvesWithCompAndLead = collectCurvesWithCompAndLead(_sources.value(m_strCurSelCadId)->m_SelList);
        std::vector<CDraw*> curvesWithComp = collectCurvesWithComp(_sources.value(m_strCurSelCadId)->m_SelList);

        for (auto pDraw : curvesWithComp)
        {
            pDraw->SetFill(0);
        }

        // regenerate lead edges after clear compensation
        operate_leader_line(curvesWithCompAndLead);
    }
    else if (list.at(0) == "fill") {
        //填充间隙
        double dFillSpacing = try_get_ini_para("m_dFillSpacing", "0.5").toDouble();
        //内填圈数
        int nInternalFillCirclesNum = try_get_ini_para("m_nInternalFillCirclesNum", "5").toInt();
        //使能填满，此变量值为1的时候，m_nInternalFillCirclesNum内填圈数不启用
        int nEnableFillup = try_get_ini_para("m_nEnableFillup", "1").toInt();
        if (nEnableFillup == 1)
        {
            nInternalFillCirclesNum = -1;
        }
        //拐角类型  0.直角  1.圆角  2.平角
        int nCompensationCornerType = try_get_ini_para("m_nCompensationCornerType", "0.5").toInt();
        //填充类型  0.直线填充  1.回型填充
        int nFillupType = try_get_ini_para("m_nFillupType", "1").toInt();
        //同时保留原曲线和补偿
        int nCompensationReserveAll = try_get_ini_para("m_nCompensationReserveAll", "0.5").toInt();

        // tol for split arc to points. unit : mm
        double m_dTolArcSplitToPoints = try_get_ini_para("m_dTolArcSplitToPoints", "0.01").toDouble();

        FillParam fillParam;
        fillParam.dFillSpacing = dFillSpacing * DATA_UNIT;
        fillParam.bEnableFillup = (nEnableFillup == 1);
        fillParam.nTolArcSplitToPoints = m_dTolArcSplitToPoints * DATA_UNIT;

        // 1: Miter; 2:Square; 3:Bevel; 4:Round
        if (0 == nCompensationCornerType)
        {
            fillParam.cornerType = 1;
        }
        else if (1 == nCompensationCornerType)
        {
            fillParam.cornerType = 4;
        }
        else if (2 == nCompensationCornerType)
        {
            fillParam.cornerType = 2;
        }

        fillParam.nFillupType = nFillupType;
        fillParam.nInternalFillCirclesNum = nInternalFillCirclesNum;

        _sources.value(m_strCurSelCadId)->break_sel_group(1);//打散图形中所有群组
        _sources.value(m_strCurSelCadId)->break_sel_piece(1);//打散图形中所有零件
        _sources.value(m_strCurSelCadId)->set_sel_piece();//

        SetAlgorithmRunStd(1);
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                pDraw->SetSelected(false);

                CPiece* pPiece = (CPiece*)pDraw;
                bool ok = BusinessUtility::fillPiece(pPiece, fillParam);
            }
        }
        SetAlgorithmRunStd(0);
    }
    else if (list.at(0) == "cancle_fill") {
        foreach(auto pDraw, _sources.value(m_strCurSelCadId)->m_SelList) {
            if (pDraw->getDrawType() == DRAWTYPE_PIECE) {
                pDraw->SetSelected(false);
                CPiece* pPiece = (CPiece*)pDraw;
                pPiece->CancleFill();
            }
        }
    }
    else if (list.at(0) == "get_default_para") {
        try_get_ini_para("m_dInternalCompensationWidth", "2");
        try_get_ini_para("m_dExternalCompensationWidth", "2");
        try_get_ini_para("m_nCompensationCornerType", "0");
        try_get_ini_para("m_nCompensationRange", "0");
        try_get_ini_para("m_nCompensationReserveAll", "1");
        emit m_trans->qml_fresh_parameter();
    }
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
    _sources.value(m_strCurSelCadId)->update();
    emit m_trans->qml_FinishDraw();
}

void ProcessCad2D::_keyRespond(const QString& __message, const QString& __log)
{
    handle_cmd(__message);
    vlog(__log);
}

void ProcessCad2D::add_new_do()
{
    LOG_INFO("");

    //更新图层数据
    _sources.value(m_strCurSelCadId)->update_draw_layer_list();
    auto_save_file();
    set_ini_para("m_nFinishSaveFile", "0");
}

void ProcessCad2D::checkProcess()
{
    //    QThread::msleep(100);
    //    _sources.value(m_strCurSelCadId)->DeleteSelDraw();
    //    m_smoothTimer->stop();
    //    return;

    CurveOptm cvoptm;
    QList<CDraw*> outputDraw;
    switch (m_processType)
    {
    case CAD_OP_SMOOTH: m_entsPtr = cvoptm.ICurveSmoothProgress(outputDraw); break;//平滑
    case CAD_OP_ADD_LEAD: m_entsPtr = cvoptm.IAddLeadProgress(outputDraw); break;//引线
    case CAD_OP_MICRO_CONNECT: m_entsPtr = cvoptm.IAddMicroProgress(outputDraw); break;//微连
    case CAD_OP_REMOVE_DUPLICATED: m_entsPtr = cvoptm.IRmvDupProgress(outputDraw); break;//去除重复线
    case CAD_OP_REMOVE_TINY: m_entsPtr = cvoptm.IRmvTinyProgress(outputDraw); break;//去除极小
    case CAD_OP_COMBINE: m_entsPtr = cvoptm.IMergeCurveProgress(outputDraw); break;//合并相连线
    case CAD_OP_SIMPLYFY: m_entsPtr = cvoptm.ISimplyfyNodesProgress(outputDraw); break;//节点简化
    case CAD_OP_STRAGHTEN: m_entsPtr = cvoptm.IStraightenProgress(outputDraw); break;//摆正
    case CAD_OP_SORT: m_entsPtr = sortProgress(); break;//排序
    case CAD_OP_FLY_CUT: m_entsPtr = CInterface_FlyCutProgress(); break;//飞切
    default: break;
    }

    if (m_entsPtr <= 100)
    {
        //显示进度条
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number((double)m_entsPtr * 0.01));
    }
    else {
        if (m_processType <= CAD_OP_STRAGHTEN)
        {
            if (!outputDraw.isEmpty())
            {
                int selSize = _sources.value(m_strCurSelCadId)->GetSelListCount();
                int allSize = _sources.value(m_strCurSelCadId)->GetDrawListCount();
                int outSize = outputDraw.size();
                if (selSize == outSize || (selSize == 0 && allSize == outSize))
                {
                    QList<CDraw*>::const_iterator selDraw;
                    if (selSize != 0)
                    {
                        selDraw = _sources.value(m_strCurSelCadId)->GetSelList().begin();
                    }
                    else
                    {
                        selDraw = _sources.value(m_strCurSelCadId)->GetDrawList().begin();
                    }
                    auto outDraw = outputDraw.begin();

                    QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
                    //_sources.value(m_strCurSelCadId)->source_lock("checkProcess");//lxz

                    for (int i = 0; i < selSize; ++i)
                    {
                        if (*outDraw == nullptr) {
                            continue;
                        }

                        bool bCurve1 = false;
                        bool bCurve2 = false;

                        auto type1 = (*selDraw)->getDrawType();
                        bool bGroup1 = (type1 == DRAWTYPE_GROUP);

                        if (DRAWTYPE_CURVE == type1 || DRAWTYPE_ELLIPSE == type1 || DRAWTYPE_CIRCLE == type1)
                        {
                            bCurve1 = true;
                        }

                        auto type2 = (*outDraw)->getDrawType();
                        if (DRAWTYPE_CURVE == type2 || DRAWTYPE_ELLIPSE == type2 || DRAWTYPE_CIRCLE == type2)
                        {
                            bCurve2 = true;
                        }

                        if (bCurve1 && bCurve2)
                        {
                            Curve* pSelDraw = nullptr;
                            Curve* pOutDraw = nullptr;

                            pSelDraw = (Curve*)(*selDraw);
                            pOutDraw = (Curve*)(*outDraw);
                            if (pSelDraw->getOrigList().isEmpty())
                            {
                                pSelDraw->RemoveAllEleList();
                                pSelDraw->SetEleList(pOutDraw->GetEleList());
                            }
                            else
                            {
                                pSelDraw->setCompensateList(pOutDraw->GetEleList());
                            }
                            pSelDraw->setFiberLaserTech(pOutDraw->getFiberLaserTech());
                            ++selDraw;
                            ++outDraw;
                        }
                        else if (bGroup1 && bCurve2)
                        {
                            if (CGroup* pGroup = (CGroup*)(*selDraw))
                            {
                                auto groupList = pGroup->getGroupList();
                                if (groupList.size() == 1)
                                {
                                    auto pItem = groupList[0];
                                    auto type = pItem->getDrawType();

                                    if (DRAWTYPE_CURVE == type || DRAWTYPE_ELLIPSE == type || DRAWTYPE_CIRCLE == type)
                                    {
                                        auto pSelDraw = (Curve*)(pItem);
                                        auto pOutDraw = (Curve*)(*outDraw);
                                        if (pSelDraw && pOutDraw)
                                        {
                                            if (pSelDraw->getOrigList().isEmpty())
                                            {
                                                pSelDraw->RemoveAllEleList();
                                                pSelDraw->SetEleList(pOutDraw->GetEleList());
                                            }
                                            else
                                            {
                                                pSelDraw->setCompensateList(pOutDraw->GetEleList());
                                            }
                                            pSelDraw->setFiberLaserTech(pOutDraw->getFiberLaserTech());
                                            ++selDraw;
                                            ++outDraw;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    //_sources.value(m_strCurSelCadId)->source_unlock("checkProcess");//lxz
                }
                else
                {
                    if (selSize == 0)
                    {
                        _sources.value(m_strCurSelCadId)->SelectAll();
                    }
                    _sources.value(m_strCurSelCadId)->DeleteSelDraw();

                    QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
                    //_sources.value(m_strCurSelCadId)->source_lock("checkProcess");//lxz
                    foreach(auto tDraw, outputDraw) {
                        if (tDraw == nullptr) {
                            continue;
                        }
                        _sources.value(m_strCurSelCadId)->m_DrawList.append(tDraw);
                    }
                    //_sources.value(m_strCurSelCadId)->source_unlock("checkProcess");//lxz
                }
            }

            m_smoothTimer->stop();
            if (m_straightenProcessAlive == 1) m_straightenProcessAlive = 2;

            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            _sources.value(m_strCurSelCadId)->CalDrawRect();
            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->update();//调两次以下所有图形不显示，要调四次
            _sources.value(m_strCurSelCadId)->update();//调三次会导致圆弧不显示，要调四次
            _sources.value(m_strCurSelCadId)->update();//需要调用四次
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType == CAD_OP_SORT)
        {
            _sources.value(m_strCurSelCadId)->m_DrawList = getShapeList();
            m_smoothTimer->stop();
            _sources.value(m_strCurSelCadId)->update();
            vlog("排序完成");
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
            emit m_trans->update_function_progress(1.0);
        }
        else if (m_processType == CAD_OP_FLY_CUT)
        {
            QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
            //_sources.value(m_strCurSelCadId)->source_lock("checkProcess");//lxz
            auto& selList = _sources.value(m_strCurSelCadId)->m_SelList;
            auto& drawList = _sources.value(m_strCurSelCadId)->m_DrawList;

            m_smoothTimer->stop();

            if (m_entsPtr == 101)//////////////////////////////////////true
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

            //_sources.value(m_strCurSelCadId)->source_unlock("checkProcess");//lxz

            _sources.value(m_strCurSelCadId)->update();
            _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);

            emit m_trans->update_function_progress(1.0);
        }

        SetAlgorithmRunStd(0);//关闭遮罩
    }

    return;
}

void ProcessCad2D::straightenProcess()
{
    while (true)
    {
        QThread::msleep(10);
        checkProcess();
        if (m_straightenProcessAlive == 2)
        {
            break;
        }
    }
    m_straightenProcessAlive = 0;
}

void ProcessCad2D::startSimulateProgressMonitor()
{
    qDebug() << "startSimulateProgressMonitor 被调用，当前线程:" << QThread::currentThread();
    qDebug() << "主线程:" << QCoreApplication::instance()->thread();

    //记录开始时间
    m_simulateStartTime = QTime::currentTime();

    // 确保在主线程中创建定时器
    if (m_simulateProgressTimer == nullptr) {
        m_simulateProgressTimer = new QTimer(this);
        connect(m_simulateProgressTimer, &QTimer::timeout, this, &ProcessCad2D::updateSimulateProgress);
    }

    if (!m_simulateProgressTimer->isActive()) {
        m_simulateProgressTimer->start(100); // 每100ms更新一次
        qDebug() << "进度监控定时器已启动";
    }
}

void ProcessCad2D::updateSimulateProgress()
{
    qDebug() << "updateSimulateProgress 被调用，当前线程:" << QThread::currentThread();

    //获取当前模拟进度
    int currentIndex = 0;
    int totalPoints = 100;
    if (g_isActualCutting)
    {
        //实际加工进度的
        currentIndex = g_curLineNum;
        totalPoints = g_tolLineNum;
    }
    else
    {
        //模拟进度的
        currentIndex = GluePoint::GetCurPointIndex();
        totalPoints = GluePoint::GetAppendPointIndex();
    }

    //刷新加工时间
    {
        //计算已经过的时间
        int elapsedMs = m_simulateStartTime.msecsTo(QTime::currentTime());
        int elapsedSeconds = elapsedMs / 1000;
        int hours = elapsedSeconds / 3600;
        int minutes = (elapsedSeconds % 3600) / 60;
        int seconds = elapsedSeconds % 60;
        QString timeStr = QString("%1:%2:%3").arg(hours, 2, 10, QChar('0')).arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));

        //发送时间更新
        send_cmd("ProcessCad2D", "update_use_time##" + timeStr);
    }

    //检查模拟状态
    int simulateState = GluePoint::GetSimulateState();
    if (simulateState != 1 && !g_isActualCutting)
    {
        //模拟已停止
        qDebug() << "模拟已停止，状态:" << simulateState;
        if (m_simulateProgressTimer != nullptr) {
            m_simulateProgressTimer->stop();
            qDebug() << "停止进度监控定时器";
        }

        return;
    }

    if (currentIndex > 0 && totalPoints > 0)
    {
        double progress = (double)currentIndex / (double)totalPoints;
        progress = qMax(0.0, qMin(1.0, progress)); // 确保进度在0-1之间

        //发送进度更新
        send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(progress));

        //如果模拟完成，停止定时器
        if (progress >= 1.0) {
            qDebug() << "模拟完成，停止定时器";
            if (m_simulateProgressTimer != nullptr) {
                m_simulateProgressTimer->stop();
            }
        }
    }
    else
    {
        qDebug() << "总点数为0，继续等待";
    }
}

void ProcessCad2D::setFinishSaveFile(QString strCurSelCadId, int nFinishSaveFile)
{
    LOG_INFO(QString("strCurSelCadId = %1, nFinishSaveFile = %2").arg(strCurSelCadId).arg(nFinishSaveFile).toStdString());

    set_ini_para("m_nFinishSaveFile", QString("%1").arg(nFinishSaveFile));
    _sources.value(strCurSelCadId)->m_nFinishSaveFile = nFinishSaveFile;
}

void ProcessCad2D::update_work_path_len(double dCurveLen)
{
    LOG_INFO(QString("dCurveLen = %1").arg(dCurveLen).toStdString());

    emit m_trans->update_work_path_len(dCurveLen);
}

void ProcessCad2D::update_fastmove_path_len(double dFastMoveLen)
{
    LOG_INFO(QString("dFastMoveLen = %1").arg(dFastMoveLen).toStdString());

    emit m_trans->update_fastmove_path_len(dFastMoveLen);
}

void ProcessCad2D::update_cur_filename(QString strCurFileName_bk)
{
    LOG_INFO(QString("strCurFileName_bk = %1").arg(strCurFileName_bk).toStdString());

    QString strName = try_get_ini_para("m_strCurFileName_bk", "").toString();
    int tIndex = strName.lastIndexOf(".");
    strName = strName.left(tIndex);
    set_ini_para("m_strCurFileName", strName);
    emit m_trans->qml_fresh_parameter();
}

void ProcessCad2D::layer_clearall()
{
    LOG_INFO("");

    emit m_trans->layer_clearall();
}

void ProcessCad2D::layer_add(int nlayer, QString tcolor, QString strTechName, int nTechIndex, int nSort, bool bSelect, int nVisible, int tindex)
{
    LOG_INFO(QString("nlayer = %1, tcolor = %2, strTechName = %3, nTechIndex = %4").arg(nlayer).arg(tcolor).arg(strTechName).arg(nTechIndex).toStdString());

    emit m_trans->layer_add(nlayer, tcolor, strTechName, nTechIndex, nSort, bSelect, nVisible, tindex);
}

void ProcessCad2D::updata_progress_dxf(double dProcess)
{
    LOG_INFO(QString("dProcess = %1").arg(dProcess).toStdString());

    // 通过 send_cmd 转发到 update_function_progress 以显示进度
    send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(dProcess));
    // 通过 send_cmd 转发到 update_function_progress 以显示进度
    send_cmd("ProcessCad2D", "update_function_progress##" + QString::number(dProcess));
    emit m_trans->updata_progress_dxf(dProcess);
}

void ProcessCad2D::set_text_by_cpp(QStringList textList)
{
    LOG_INFO(QString("textList count = %1").arg(textList.count()).toStdString());

    emit m_trans->set_text_by_cpp(textList);
}

void ProcessCad2D::set_image(QImage image)
{
    LOG_INFO(QString("image size = %1x%2").arg(image.width()).arg(image.height()).toStdString());

    m_trans->set_image(image);
}

void ProcessCad2D::property_type(QString strPropertyType)
{
    LOG_INFO(QString("strPropertyType = %1").arg(strPropertyType).toStdString());

    emit m_trans->property_type(strPropertyType);
}

void ProcessCad2D::qml_edit_text()
{
    LOG_INFO("");

    emit m_trans->qml_edit_text();
}

void ProcessCad2D::setStopPos(QString strCurSelCadId, QString strStopPosX, QString strStopPosY)
{
    LOG_INFO(QString("strCurSelCadId = %1, strStopPosX = %2, strStopPosY = %3").arg(strCurSelCadId).arg(strStopPosX).arg(strStopPosY).toStdString());
    //    set_ini_para("m_dStopPosX", strStopPosX); //
    //    set_ini_para("m_dStopPosY", strStopPosY); //
    double dStopPosx = strStopPosX.toDouble();
    double dStopPosy = strStopPosY.toDouble();
    int nStopPosx = dStopPosx * DATA_UNIT;
    int nStopPosy = dStopPosy * DATA_UNIT;
    QPoint stopPos = QPoint(nStopPosx, nStopPosy);
    //停靠点相对模式
    double offsetx, offsety;
    CRectEx tDrawRect = _sources.value(m_strCurSelCadId)->CalDrawRect();
    //参数值 4 表示以图形正中心作为基准
    //QPoint stopPos = tDrawRect.GetRectPoint(4, _sources.value(m_strCurSelCadId)->m_nOrigin);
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

void ProcessCad2D::setMovePos(QString strCurSelCadId, QString strMovePosX, QString strMovePosY)
{
    set_ini_para("m_dMovePosX", strMovePosX); //
    set_ini_para("m_dMovePosY", strMovePosY); //
}

void ProcessCad2D::finish_draw_ellipse()
{
    QMutexLocker(&_sources.value(m_strCurSelCadId)->_sourct_mutex);
    //_sources.value(m_strCurSelCadId)->source_lock("finish_draw_ellipse");//lxz
    _curve_optimize("simplify_nodes");
    //_sources.value(m_strCurSelCadId)->source_unlock("finish_draw_ellipse");//lxz
}

void ProcessCad2D::finish_draw_text()
{
    //_curve_optimize("simplify_nodes");
    // 文字类型现在使用 m_TextPath 保存，不再需要 SimplifyNode 处理
    _sources.value(m_strCurSelCadId)->AddNewDo(m_strCurSelCadId);
}

void ProcessCad2D::qml_FinishDraw()
{
    emit m_trans->qml_FinishDraw();
}

void ProcessCad2D::qml_fresh_parameter()
{
    emit m_trans->qml_fresh_parameter();
}

void ProcessCad2D::measure_dist_result(QString strLength, QString strSide1, QString strSide2, QString strAngle)
{
    QString strInfo = tr("测量长度：") + strLength + tr("\n边长1：") + strSide1 + tr("\n边长2：") + strSide2 + tr("\n角度：") + strAngle;
    show_info_mesgbox(tr("直线测量"), strInfo);
    vlog(strInfo);
}

void ProcessCad2D::measure_curve_result(QString strLength)
{
    QString strInfo = tr("测量长度：") + strLength;
    show_info_mesgbox(tr("曲线测量"), strInfo);
    vlog(strInfo);
}

/** 由DataOperate类启动执行引线
 * @brief ProcessCad2D::operate_leader_line
 */
void ProcessCad2D::operate_leader_line(std::vector<CDraw*> drawings)
{
    if (drawings.empty()) {
        LOG_WARNING("drawings is empty in operate_leader_line");
        return;
    }
    
    std::optional<unsigned char> maybeDir;
    if (drawings.size() == 1)
    {
        auto type = drawings[0]->getDrawType();
        if (DRAWTYPE_CURVE == type || DRAWTYPE_ELLIPSE == type || DRAWTYPE_CIRCLE == type)
        {
            Curve* pCurve = dynamic_cast<Curve*>(drawings[0]);

            if (pCurve)
            {
                FiberLaserTech tech = pCurve->getFiberLaserTech();
                auto dir = tech.m_cLeaderLineDir;
                maybeDir = dir;
            }
        }
    }

    CurveOptm cvoptm;
    QList<CDraw*> tSelList;
    for (const auto& pDraw : drawings)
    {
        tSelList.push_back(pDraw);
    }
    cvoptm.IAddLead(tSelList, true);

    QList<CDraw*> outputDraw;
    uint64_t m_entsPtr = 0;
    while (true)
    {
        QThread::msleep(10);
        m_entsPtr = cvoptm.IAddLeadProgress(outputDraw);
        if (m_entsPtr > 100)break;
    }

    for (size_t i = 0; i < drawings.size(); ++i)
    {
        auto& pDraw = drawings[i];
        if (!pDraw) {
            LOG_WARNING("drawings[" << i << "] is null");
            continue;
        }
        
        if (i >= outputDraw.size()) {
            LOG_ERROR("outputDraw index out of range: " << i);
            break;
        }
        
        Curve* pCurve1 = dynamic_cast<Curve*>(pDraw);
        Curve* pCurve2 = dynamic_cast<Curve*>(outputDraw.at(i));
        
        if (!pCurve1 || !pCurve2) {
            LOG_WARNING("Failed to cast to Curve at index " << i);
            continue;
        }
        auto leadIn = pCurve2->GetEleListFirst()->getLeadInElements();
        auto leadOut = pCurve2->GetEleListLast()->getLeadOutElements();
        pCurve1->GetEleListFirst()->setLeadInElements(leadIn);
        pCurve1->GetEleListLast()->setLeadOutElements(leadOut);
    }

    // for modify start
    if (maybeDir && drawings.size() == 1)
    {
        Curve* pCurve = dynamic_cast<Curve*>(drawings[0]);

        if (pCurve)
        {
            pCurve->setCharValue("m_cLeaderLineDir", maybeDir.value(), 0);
        }
    }
}

void ProcessCad2D::template_clearall() {
    emit m_trans->template_clearall();
}
void ProcessCad2D::template_add(int nEnableProcess, int nEnableAllMirror, int nMustMirror, int nChangeShape, QString strTemplateName, int nTemplateIndex, int nLimitAngle, bool bSelect, int tindex) {
    emit m_trans->template_add(nEnableProcess, nEnableAllMirror, nMustMirror, nChangeShape, strTemplateName, nTemplateIndex, nLimitAngle, bSelect, tindex);
}
void ProcessCad2D::template_delete(int tindex) {
    emit m_trans->template_delete(tindex);
}
void ProcessCad2D::template_setName(int nEnableProcess, int nTemplateIndex, int nEnableAllMirror, int nMustMirror, int nChangeShape, int nLimitAngle, QString strTemplateName, QString strSize, bool bSelect) {
    emit m_trans->template_setName(nEnableProcess, nTemplateIndex, nEnableAllMirror, nMustMirror, nChangeShape, nLimitAngle, strTemplateName, strSize, bSelect);
}

void ProcessCad2D::part_clearall()
{
    emit m_trans->part_clearall();
}

void ProcessCad2D::part_add(int nNestTotalNum, int nNestRemainNum, int nPartIndex, QString strPartName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->part_add(nNestTotalNum, nNestRemainNum, nPartIndex, strPartName, strSize, bSelect, tindex);
}

void ProcessCad2D::part_delete(int tindex)
{
    emit m_trans->part_delete(tindex);
}

void ProcessCad2D::part_setName(int nPartIndex, int nNestTotalNum, int nNestRemainNum, QString strPartName, QString strSize, bool bSelect)
{
    emit m_trans->part_setName(nPartIndex, nNestTotalNum, nNestRemainNum, strPartName, strSize, bSelect);
}

void ProcessCad2D::board_clearall()
{
    emit m_trans->board_clearall();
}

void ProcessCad2D::board_add(int nNestTotalNum, int nNestRemainNum, int nBoardIndex, QString strBoardName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->board_add(nNestTotalNum, nNestRemainNum, nBoardIndex, strBoardName, strSize, bSelect, tindex);
}

void ProcessCad2D::board_delete(int tindex)
{
    emit m_trans->board_delete(tindex);
}

void ProcessCad2D::board_setName(int nBoardIndex, int nNestTotalNum, int nNestRemainNum, QString strBoardName, QString strSize, bool bSelect)
{
    emit m_trans->board_setName(nBoardIndex, nNestTotalNum, nNestRemainNum, strBoardName, strSize, bSelect);
}

void ProcessCad2D::result_clearall()
{
    emit m_trans->result_clearall();
}

void ProcessCad2D::result_add(int nNestExportTimes, int nNestRemainNum, int nResultIndex, QString strResultName, QString strSize, bool bSelect, int tindex)
{
    emit m_trans->result_add(nNestExportTimes, nNestRemainNum, nResultIndex, strResultName, strSize, bSelect, tindex);
}

void ProcessCad2D::result_delete(int tindex)
{
    emit m_trans->result_delete(tindex);
}

void ProcessCad2D::result_setName(int nResultIndex, int nNestExportTimes, int nNestRemainNum, QString strResultName, QString strSize, bool bSelect)
{
    emit m_trans->result_setName(nResultIndex, nNestExportTimes, nNestRemainNum, strResultName, strSize, bSelect);
}
