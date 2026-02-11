#ifndef GLOBAL_H
#define GLOBAL_H

#include<QList>
#include<QColor>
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

extern unsigned int m_nWriteVersion; //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增
extern unsigned int m_nReadVersion; //数据结构发生变化时，为了避免读取旧的二进制文件出现内存冲突，每变化一次数据结构此变量值递增

extern unsigned char m_sShowStart;              //显示起点
extern unsigned char m_sShowCurvePath;                //显示方向
extern unsigned char m_sShowRect;				//是否显示外框
extern unsigned char m_sShowNoClose;			//是否红色显示不闭合图形
extern unsigned char m_sShowNode;				//显示节点
extern unsigned char m_sShowNum;            //显示图形序号
extern unsigned char m_sShowCurveNum;       //按图形显示序号
extern unsigned char m_sShowPieceNum;       //显示零件、群组内部序号
extern unsigned int m_nCurveNumIndex;       //按图形显示序号
extern unsigned int m_nPieceNumIndex;       //显示零件、群组内部序号
extern unsigned int m_nCurveNumIndex_sort;       //手动排序时显示，按图形显示序号
extern unsigned int m_nPieceNumIndex_sort;       //手动排序时显示，显示零件、群组内部序号

extern unsigned char m_sShowPiece;              //显示裁片外观
extern unsigned char m_sShowEquidisPoint;          //显示喷胶点
extern unsigned char m_bEnableEditPoint;        //启用节点编辑
extern unsigned char m_bKeyboardCtrl;        //记录键盘Ctrl是否按下 0.抬起 1.按下
extern unsigned char m_bKeyboardShift;        //记录键盘Shift是否按下

extern int m_nCurRunGluePointIndex;//当前已经运行完成的节点编号
extern int m_nCalCompareIndex;//绘制节点图形时对此变量进行递增，该节点所在的值小于m_nCurRunGluePointIndex则把节点变成实心
extern QList<int> m_CurRunLayerList;
extern int m_nOrigin;//0.左上 1.右上 2.右下 3.左下
extern double m_dSmallSize;//小图尺寸,单位毫米
extern double m_dScale;//记录默认CAD显示时的标刻值

extern QColor m_clrLeaderLine;//引线颜色
extern QColor m_clrMicro;//微连线
extern QColor m_clrOvercut;//过切颜色
extern QColor m_clrGapcut;//缺口颜色
extern QColor m_clrUnCloseBorder;//未闭合加亮显示
extern QColor m_clrStartPoint;//未闭合加亮显示
extern QColor m_clrRingCut;//环切线
extern QColor m_clrFastMove;//空移线
extern QColor m_clrFlycutOff;//飞切关光线
extern QColor m_clrTemporary;//临时曲线颜色
extern QColor m_clrMeasureDist;//测量直线
extern QColor m_clrMeasureCurve;//测量曲线
extern QColor m_clrCadBk;//CAD背景色
extern QColor m_clrCadBkFram;//CAD背景色
extern QColor m_clrRulerBkFram;//CAD背景色
extern QColor m_clrCadGrid;//网格线颜色
extern QColor m_clrRulerBk;//刻度尺背景色
extern QColor m_clrRulerText;//刻度尺字体颜色
extern QColor m_clrFinishProcess;//完成加工曲线颜色
extern QColor m_clrSimulateProcess;//模拟加工过程曲线颜色
extern QColor m_clrGridCatch;//网格节点颜色
extern QColor m_clrDrawCatch;//图形节点颜色
extern QColor m_clrAxisLine;//极轴提示线颜色

extern int m_nCurPointIndex;
extern int m_nAppendPointIndex;
extern int m_nSimulateState;//0.停止模拟  1.正在模拟
extern QList<MPoint> m_ptSimulate;//存放专用于模拟刷新轨迹光标的数据

extern unsigned char m_cOrigin;//0.左上 1.右上 2.右下 3.左下
extern unsigned char m_cShowJumpPath;
extern unsigned char m_cEnableAvoidLine;
extern unsigned char m_cAvoidLayer;

#endif // GLOBAL_H
