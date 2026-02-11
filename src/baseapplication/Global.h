#ifndef GLOBAL_H
#define GLOBAL_H

#include "Include/Base/PrintLog.h"
#include "Include/Tools/global_para.h"
#include "Include/Base/Tool/BroadCast.h"
#include "Include/Middleware/QmlSignal.h"
#include "Include/Base/MotionMidData.h"

extern QmlSignal* m_instance_qmlsignal;
extern Broadcast* m_instance_broadcast;
extern GlobalPara* m_instance_globalpara;
extern PrintLog* m_instance_printlog;
extern MotionMidData* m_instance_motion_middata;
#endif // GLOBAL_H
