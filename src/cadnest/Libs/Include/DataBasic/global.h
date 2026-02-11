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

extern CadColor m_CadColor;
extern PartsLibrary m_PartsLibrary;
extern BoardLibrary m_BoardLibrary;
extern NestResult m_NestResult;
extern TemplateLibrary m_TemplateLibrary;
extern ImageProviderNest* m_pImageNest;
extern ImageProviderTemplate* m_pImageVision;

extern unsigned int m_nWriteVersion;
extern unsigned int m_nReadVersion;

extern unsigned char m_sShowStart;
extern unsigned char m_sShowCurvePath;
extern unsigned char m_sShowRect;
extern unsigned char m_sShowNoClose;
extern unsigned char m_sShowNode;
extern unsigned char m_sShowNum;
extern unsigned char m_sShowCurveNum;
extern unsigned char m_sShowPieceNum;
extern unsigned int m_nCurveNumIndex;
extern unsigned int m_nPieceNumIndex;
extern unsigned int m_nCurveNumIndex_sort;
extern unsigned int m_nPieceNumIndex_sort;

extern unsigned char m_sShowPiece;
extern unsigned char m_sShowEquidisPoint;
extern unsigned char m_bEnableEditPoint;
extern unsigned char m_bKeyboardCtrl;
extern unsigned char m_bKeyboardShift;

extern int m_nCurRunGluePointIndex;
extern int m_nCalCompareIndex;
extern QList<int> m_CurRunLayerList;
extern int m_nOrigin;
extern double m_dSmallSize;
extern double m_dScale;

extern QColor m_clrLeaderLine;
extern QColor m_clrMicro;
extern QColor m_clrOvercut;
extern QColor m_clrGapcut;
extern QColor m_clrUnCloseBorder;
extern QColor m_clrStartPoint;
extern QColor m_clrRingCut;
extern QColor m_clrFastMove;
extern QColor m_clrFlycutOff;
extern QColor m_clrTemporary;
extern QColor m_clrMeasureDist;
extern QColor m_clrMeasureCurve;
extern QColor m_clrCadBk;
extern QColor m_clrCadBkFram;
extern QColor m_clrRulerBkFram;
extern QColor m_clrCadGrid;
extern QColor m_clrRulerBk;
extern QColor m_clrRulerText;
extern QColor m_clrFinishProcess;
extern QColor m_clrSimulateProcess;
extern QColor m_clrGridCatch;
extern QColor m_clrDrawCatch;
extern QColor m_clrAxisLine;
extern QColor m_clrCadInfo;
extern QColor m_clrCadWorkFrame;

extern int m_nMotionLineIndex;
extern unsigned char m_cDataSourceType;

extern int m_nCurPointIndex;
extern int m_nAppendPointIndex;
extern int m_nSimulateState;
extern QList<MPoint> m_ptSimulate;

extern unsigned char m_cOrigin;
extern unsigned char m_cShowJumpPath;
extern unsigned char m_cEnableAvoidLine;
extern unsigned char m_cAvoidLayer;
extern QVector<unsigned char> m_cGcodeLineRunStdList[4];//用于标记G代码行当前运行状态 0.未使用 1.已下载 2.已跑完
extern int _nGcodeLineTotalNum;

#endif // GLOBAL_H
