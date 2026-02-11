#pragma once
//#include "textProcess.h"
//
////激光功率
//struct SLaserPower {
//	BOOL	bEnable;
//	double	dLightMax;	//最大功率，值0~100以内
//	double	dLightMin;	//最小功率，值0~100以内
//	SLaserPower() {
//		bEnable = TRUE;
//		dLightMax = 0;
//		dLightMin = 0;
//	}
//};
//
//struct SLayerBase {
//	SLaserPower	laser1;		//激光1功率
//	SLaserPower	laser2;		//激光2功率
//	SLaserPower	laser3;		//激光2功率
//	SLaserPower	laser4;		//激光2功率
//	double		dSpeed;		//速度(毫米/秒)
//
//	SLayerBase() {
//		dSpeed = 100;
//	}
//};
//
////激光切割参数
//struct SLayerCut : public SLayerBase {
//	double	dJointLen;			//封口长,  单位: 毫米
//	double	dLaserOpenDelay;	//激光开延长 ,单位:mss
//	double	dLaserCloseDelay;	//激光关延时
//
//	SLayerCut() {
//		dLaserOpenDelay = 0;
//		dLaserCloseDelay = 0;
//		dJointLen = 0;
//	}
//};
//
//
////激光雕刻参数
//struct SLayerSweep : public SLayerBase {
//	BOOL          bIncline;			//是否有坡度
//	double		  dInclineLen;		//坡度长   单位:毫米
//	SWEEP_TYPE	  sweepType;		//1 - 水平双向; 0 - 水平单向  3-竖直双向 2-竖直单向
//	double		  dDPI;				//扫描间隔, 单位: 转换为毫米时用25.4除DPI
//	BOOL          bPicOutput;		//是否图元输出
//
//	SLayerSweep() {
//		bIncline = FALSE;
//		bPicOutput = FALSE;
//		dInclineLen = 0;
//		sweepType = SWEEP_DoubleHori;
//		dDPI = 300;
//	}
//
//};
//
////激光打点参数
//struct SLayerPoint : public SLayerBase {
//	double	dTime;		// 打点时间  单位:ms
//	double	dSpace;		// 打点间隔  单位:mm	
//	BOOL	bAdjust;	// 等距矫正
//	BOOL	bCenter;	// 中心打点
//	SLayerPoint() {
//		dTime = 1;
//		dSpace = 5;
//		bCenter = FALSE;
//		bAdjust = FALSE;
//	}
//};
//
////图层参数
//struct SLayerData {
//	int					nVer;			//版本号
//	SHAPE_FILE_TYPE		btFileType;		// 0 - 矢量图; 1 - 位图
//	COLORREF			color;			//图层的颜色
//	BOOL				bOut;			//是否输出
//	BOOL				bBlow;			//是否吹气
//	LASER_WORK_METHOD	btWorkMethod;	//加工方式, 0 - 激光切割; 1 - 激光扫描; 2 - 打点模式; 3- 先雕刻后切割
//
//	SLayerCut			layerCut;
//	SLayerSweep			layerSweep;
//	SLayerPoint			layerPoint;	//打点数据
//
//	SLayerData() {
//		nVer = 0;
//		color = RGB(255, 255, 255);
//		bOut = TRUE;
//		bBlow = FALSE;
//		btWorkMethod = LASER_CUT;
//		btFileType = FILE_GRAPHIC;
//	}
//};
//typedef CGKList<SLayerData>		LAYER_DATA_LIST;
//
//struct SSolidDash {
//	int		nSolidType;
//	double	dSolidLen;
//	double	dDashLen;
//	BOOL	bDashStart;
//	BOOL	bDashEnd;
//	BOOL	bAutoAdjust;
//
//	SSolidDash() {
//		nSolidType = 0;
//		dSolidLen = 5;
//		dDashLen = 5;
//		bDashStart = FALSE;
//		bDashEnd = TRUE;
//		bAutoAdjust = TRUE;
//	}
//};
//
//struct SArrayEllipse {
//	double	dWidth;
//	double	dHeight;
//	double	dYSpace;
//	int		nXCount;
//	int		nYCount;
//	BOOL	bDislocationX;	//X错位
//	SArrayEllipse() {
//		dWidth = 20;
//		dHeight = 20;
//		dYSpace = 0;
//		nXCount = 10;
//		nYCount = 5;
//		bDislocationX = FALSE;
//	}
//};
//
//class CGKOptimizateGraphic {
//public:
//	static void MergingConnectedLines(CGKShapeList& shapes, float fLinkLinePre, CGKShapeList& shapesNew, CGKShapeList& shapesOld);							//合并相连线
//	static void SmoothGraphic(CGKShapeList& shapes, float fSmoothPre);				//曲线平滑
//	static void SortByLayer(CGKShapeList& shapes, LAYER_DATA_LIST& layerData);		//按图层排序
//
//	//删除无效的图形
//	static void DeleteInvalidShape(CGKShapeList& shapesInOut, double dMinSize);
//	//去掉无效的节点(只适用于非曲线)
//	static void RemoveInvalidNode(CGKShapeList& shapes, double dError);
//
//
//	//内缩外扩
//	static void ExpandAndShink(CGKShapeList& shapes, double dDistance, CGKShapeList& shapesOut);
//	static void ExpandAndShink(PathData& pd, BOOL bClose, double dDistance, PathData& pdOut);
//	static void SameShapes(CGKShapeList& shapesSel, CGKShapeList& shapesAll, CGKShapeList& shapesSame, double dError);
//
//	//转换成虚线
//	static void ChangeToDashed(CGKShapeList& shapesIn, SSolidDash sd, CGKShapeList& shapesChanged, CGKShapeList& shapesNew);
//
//	static void ChangeToEllipse(CGKShapeList& shapesIn, CGKShapeList& shapesOut);
//
//	//优化多边形
//	static void OptimizePolygon(CGKShapeList& shapesInOut, double dRadio, BOOL bRemoveReversePoint);
//	static BOOL IsContainPolygon(CGKShapeList& shapes);
//
//	static void CreateConnectedEllipse(CGKShapeList& shapesOut, SArrayEllipse ae, COLORREF clr);
//
//	//转换Bezier属性的线段
//	static void TransferBezierLine(CGKShapeList& shapesOut);
//
//	static void CloseShapes(CGKShapeList& shapesOut, double dError);
//private:
//	static void Merging(CGKShapeList& shapes, float fLinkLinePre, CGKShapeList& shapesNew, CGKShapeList& shapesOld);	//合并相连线
//	static CGKShape* Merging(CGKShape* pShape1, CGKShape* pShape2, float fLinkLinePre, BOOL& bClosed);
//
//	static BOOL ChangeToDashed(CGKShape* pShape, SSolidDash sd, CGKShapeList& shapesNew);
//
//	static void TransferBezierLine(CGKShape* pShape);
//};