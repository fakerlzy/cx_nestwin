#include "Include/Base/PrintLog.h"
#include "./Global.h"
// 进行static变量初始化
//PrintLog* PrintLog::m_instance = new PrintLog;

PrintLog::PrintLog()
{
    qDebug() << "BaseTransmit construct";
}

PrintLog::~PrintLog()
{
    qDebug() << "BaseTransmit release";
}

PrintLog* PrintLog::get_instance()
{
    return m_instance_printlog;
}