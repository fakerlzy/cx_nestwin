#ifndef GLOBAL_H
#define GLOBAL_H

#include "Include/Base/PrintLog.h"
#include "Include/Tools/global_para.h"
#include "Include/Base/Tool/BroadCast.h"
#include "BaseApplication/Middleware/QmlSignal.h"

extern QmlSignal* m_instance_qmlsignal;
extern Broadcast* m_instance_broadcast;
extern GlobalPara* m_instance_globalpara;
extern PrintLog* m_instance_printlog;

#endif // GLOBAL_H
