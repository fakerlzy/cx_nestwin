#ifndef GLOBAL_H
#define GLOBAL_H

#include<QList>
#include<QColor>
#include<QVector>

#include "ColorInit.h"
#include "PartsLibrary.h"
#include "BoardLibrary.h"
#include "NestResult.h"
#include "TemplateLibrary.h"
#include "ImageProvider.h"

#define GLUE_ANGLE  20
#define DATA_VERSION  1
#define SYSTEM_PROCESS_STD_STOP  0
#define SYSTEM_PROCESS_STD_WORK  1
#define SYSTEM_PROCESS_STD_PAUSE  2

extern CadColor g_CadColor;
extern PartsLibrary g_PartsLibrary;
extern BoardLibrary g_BoardLibrary;
extern NestResult g_NestResult;
extern TemplateLibrary g_TemplateLibrary;
extern ImageProviderNest* g_pImageNest;
extern ImageProviderTemplate* g_pImageVision;
extern ImageProviderThumbnali* g_pImageThumbnali;

extern unsigned int g_nWriteVersion;
extern unsigned int g_nReadVersion;

extern unsigned char g_sShowStart;
extern unsigned char g_sShowCurvePath;
extern unsigned char g_sShowRect;
extern unsigned char g_sShowNoClose;
extern unsigned char g_sShowNode;
extern unsigned char g_sShowNum;
extern unsigned char g_sShowCurveNum;
extern unsigned char g_sShowPieceNum;
extern unsigned int g_nCurveNumIndex;
extern unsigned int g_nPieceNumIndex;
extern unsigned int g_nCurveNumIndex_sort;
extern unsigned int g_nPieceNumIndex_sort;

extern unsigned char g_sShowPiece;
extern unsigned char g_sShowEquidisPoint;
extern unsigned char g_bEnableEditPoint;
extern unsigned char g_bKeyboardCtrl;
extern unsigned char g_bKeyboardShift;

extern int g_nCurRunGluePointIndex;
extern int g_nCalCompareIndex;
extern QList<int> g_CurRunLayerList;
extern int g_nOrigin;
extern double g_dSmallSize;
extern double g_dScale;

extern QColor g_clrCompensation;
extern QColor g_clrLeaderLine;
extern QColor g_clrMicro;
extern QColor g_clrOvercut;
extern QColor g_clrGapcut;
extern QColor g_clrUnCloseBorder;
extern QColor g_clrStartPoint;
extern QColor g_clrRingCut;
extern QColor g_clrFastMove;
extern QColor g_clrFlycutOff;
extern QColor g_clrTemporary;
extern QColor g_clrMeasureDist;
extern QColor g_clrMeasureCurve;
extern QColor g_clrCadBk;
extern QColor g_clrCadBkFram;
extern QColor g_clrRulerBkFram;
extern QColor g_clrCadGrid;
extern QColor g_clrRulerBk;
extern QColor g_clrRulerText;
extern QColor g_clrFinishProcess;
extern QColor g_clrSimulateProcess;
extern QColor g_clrGridCatch;
extern QColor g_clrDrawCatch;
extern QColor g_clrAxisLine;
extern QColor g_clrCadInfo;
extern QColor g_clrCadWorkFrame;

extern int g_nMotionLineIndex;
extern unsigned char g_cDataSourceType;

//模拟功能显示加工过程的轨迹
extern int g_nCurPointIndex;//
extern int g_nAppendPointIndex;
extern int g_nSimulateState;
extern QList<MPoint> g_ptSimulate;

//轨迹原数据，加工轨迹显示
extern unsigned int g_nPointCurrentIndex[2];//从控制器读取上来的当前段号
extern int g_nCurrentPos[2][10];//从控制器读取上来的当前实时坐标，um单位
extern int g_nSystemProcessStd;//系统加工状态 0.停止中  1.加工中  2.暂停中
extern unsigned char g_cOrigin;
extern unsigned char g_cShowJumpPath;
extern unsigned char g_cEnableAvoidLine;
extern unsigned char g_cAvoidLayer;
extern QVector<unsigned char> g_cGcodeLineRunStdList[4];//用于标记G代码行当前运行状态 0.未使用 1.已下载 2.已跑完
extern int _nGcodeLineTotalNum;

extern int g_nAlgorithmRuning;//0.算法未运行  1.算法正在运行
#endif // GLOBAL_H
