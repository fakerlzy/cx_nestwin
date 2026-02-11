#include "acppmain.h"
#include "../Interface/ParamMge.h"
#include "../../HhjProcessMge/CPP/Interface/ProcessMge.h"
#include "../../HhjMoveCtrl/CPP/Interface/MoveCtrl.h"
#include "../../HhjMachineStdMge/CPP/Interface/MachineStdMge.h"
#include "../../HhjAlarmMge/CPP/Interface/AlarmMge.h"
#include "../../HhjWorkLogMge/CPP/Interface/WorkLogMge.h"
#include "../../HhjElectricPara/CPP/Interface/ElectricPara.h"
#include "../../HhjToothModelMge/CPP/Interface/ToothModelMge.h"

ACppMain::ACppMain()
    : CppMain()
{
    qDebug()<<"ACppMain Construct --- ID"<<M_NAME;
}

ACppMain::~ACppMain()
{
    qDebug()<<"ACppMain Release";
}

void ACppMain::create_all_obj()
{
    QThread * tChildThread = nullptr;
    regist_module<ToothModelMge>(QThread::currentThread()); //齿形管理
    regist_module<MoveCtrl>(QThread::currentThread()); //运动控制卡模块
    tChildThread = new QThread();
    regist_module<MachineStdMge>(tChildThread); //机器状态模块
    regist_module<AlarmMge>(tChildThread); //报警模块
    regist_module<WorkLogMge>(tChildThread); //操作记录
    tChildThread = new QThread();
    regist_module<ElectricPara>(tChildThread);//脉冲电源管理

    regist_module<ProcessMge>(QThread::currentThread()); //注册在主线程
}

void ACppMain::init()
{

}

void ACppMain::handle_cmd(QString cmd)
{
    Q_UNUSED(cmd);
}

void ACppMain::handle_broadcast(QString cmd, QObject *obj)
{
    Q_UNUSED(cmd); Q_UNUSED(obj);
}
