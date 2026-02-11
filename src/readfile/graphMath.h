//// GKMath.h: interface for the CGKMath class.
//// 图形基本算法类
//// 徐国民
////////////////////////////////////////////////////////////////////////
//
#pragma once
//#include <vector>
//#include <gdiplus.h>
//#include <gdipluspath.h>
//#include <gdiplusenums.h>
//#include <gdiplustypes.h>
//
//struct Segment
//{
//	PointF s;
//	PointF e;
//	Segment(PointF& a, PointF& b) { s = a; e = b; }
//	Segment() { }
//};
//
//struct LineParam           // 直线的解析方程 a*x+b*y+c=0  为统一表示，约定 a >= 0 
//{
//	double a;
//	double b;
//	double c;
//	LineParam(double d1 = 1, double d2 = -1, double d3 = 0) { a = d1; b = d2; c = d3; }
//};
//
//#define PI		3.1415926535897932
//
////定义0
//#define ZERO						1e-6
////判断实数是否相等
//#define Equal_Float(a,b)				((BOOL)(fabs(((a)-(b)))<=ZERO))	
//#define Equal_Zero(a)					((BOOL)(fabs((a))<=ZERO))
//#define NotEqual_Float(a,b)				(!Equal_Float(a,b))
//#define NotEqual_Zero(a)				(!Equal_Zero(a))
//#define Equal_Point(p1, p2)				(Equal_Float((p1.X),(p2.X)) && Equal_Float((p1.Y),(p2.Y)))
//#define Equal_Point1(x1,y1,x2,y2)		(Equal_Float((x1),(x2)) && Equal_Float((y1),(y2)))
//#define Equal_Point2(p1, p2)			(Equal_Float((p1.x),(p2.x)) && Equal_Float((p1.y),(p2.y)))
//#define NotEqual_Point(p1, p2)			(!Equal_Float((p1.X),(p2.X)) || !Equal_Float((p1.Y),(p2.Y)))
//#define NotEqual_Point1(x1,y1,x2,y2)	(!Equal_Float((x1),(x2)) || !Equal_Float((y1),(y2)))
//#define NotEqual_Point2(p1, p2)			(!Equal_Float((p1.x),(p2.x)) || !Equal_Float((p1.y),(p2.y)))
//
//#define DEL_POINT(p)	{if(p){delete p;p=NULL;}}
//#define DEL_ARRAY(p)	{if(p){delete []p;p=NULL;}}
//
///*-----------------------------------------------
//	传输方式:
//		 = Mac_SerialPortMethod 用串口传输，或则USB模拟串口方式传播
//		 = Mac_EthernetMethod 用以太网方式传输
//	（备注：目前只能用Mac_SerialPortMethod方式）
//------------------------------------------------*/
//#define Mac_SerialPortMethod    0
//#define Mac_EthernetMethod      1
//
///*----------------------------------------------
//	模块处理方式:同步或异步
//	 = Mac_SynRun  同步方式
//	 = Mac_AsynRun 异步方式
//----------------------------------------------*/
//#define Mac_SynRun        0
//#define Mac_AsynRun       1
//
//
///*----------------------------------------------
////Mac_NetPointCircle		圆形网点
////Mac_NetPointRect			矩形网点
////Mac_NetPointTriAngle		三角形网点
//----------------------------------------------*/
//#define Mac_NetPointCircle       0
//#define Mac_NetPointRect         1
//#define Mac_NetPointTriAngle     2
//
///*---------------------------------------------
//	模块返回状态rtStatus取低8位值
//	注意
//	Mac_DataRunSuccess(status) = Mac_RunNothing 未处理过数据
//	Mac_DataRunSuccess(status) = Mac_RunningNow 数据处理中（未完成）
//	Mac_DataRunSuccess(status) = Mac_RunError   模块处理产生错误并退出运行
//	Mac_DataRunSuccess(status) = Mac_RunSuccess 数据处理完成
//
//----------------------------------------------*/
//#define Mac_DataRunSuccess(status)    ((status)&0X000000FF)
//#define Mac_RunNothing      0
//#define Mac_RunningNow      1
//#define Mac_RunError        2
//#define Mac_RunSuccess      3
//
////////定位点/////////
////startMethod
////目前支持 Mac_BaseFixOri,Mac_BaseCurrentPos,Mac_BaseMachineOri
//
////以定位点为坐标参考点
//#define Mac_BaseFixOri      0
////以当前点为坐标参考点
//#define Mac_BaseCurrentPos  1
////以机械原点为坐标参考点
//#define Mac_BaseMachineOri  2
//
//
//
////将当前X坐标作为定为点的X坐标
//#define Mac_BaseCurrentX    3
////将当前Y坐标作为定为点的Y坐标
//#define Mac_BaseCurrentY    4
////将当前Z坐标作为定为点的Z坐标
//#define Mac_BaseCurrentZ    5
////将当前U坐标作为定为点的U坐标
//#define Mac_BaseCurrentU    6
////将当前V坐标作为定为点的V坐标
//#define Mac_BaseCurrentV    7
////将当前w坐标作为定为点的w坐标
//#define Mac_BaseCurrentW    8
///////////////////////
//
//
////
////设置机器归位点定位点等SetPos函数Method定义//
////
////设置当前点为当前定位点
//#define Mac_SetCurAsCurAnchor    0
////设置当前定位点为第几号定位点
//#define Mac_SetCurAnchorAsNum    1
////设置第几号定位点为当前定位点
//#define Mac_SetNumAsCurAnchor    2
////以机械原点为归位点
//#define Mac_MachineposAsResetPos 3
////以定位点为归位点
//#define Mac_AnchorAsResetPos     4
////当前点作为归位点
//#define Mac_CurPosAsResetPos     5
////	将当前X坐标作为归位点的X坐标
//#define Mac_XAxisAsResetPos      6
//// 将当前Y坐标作为归位点的Y坐标
//#define Mac_YAxisAsResetPos      7
//// 将当前Z坐标作为归位点的Y坐标
//#define Mac_ZAxisAsResetPos      8
//// 将当前U坐标作为归位点的Y坐标
//#define Mac_UAxisAsResetPos      9
//// 将当前V坐标作为归位点的Y坐标
//#define Mac_VAxisAsResetPos      10
//// 将当前W坐标作为归位点的Y坐标
//#define Mac_WAxisAsResetPos      11
//// 	将当前归位点存为第N个归位点
//#define Mac_CurResetPosAsNum     12
//// 以第N个归位点坐标为当前归位点
//#define Mac_NumAsCurResetPos     13
//
//
//////读取参数坐标结构wwParamCoors中Type定义
//#define Mac_ResetCoordinate       0
//#define Mac_AnchorCoordinate      1
//
//
//enum EPos4 {
//	EPOS4_LT = 0,
//	EPOS4_TR = 1,
//	EPOS4_RB = 2,
//	EPOS4_BL = 3
//};
//
//enum EPos9 {
//	EPOS9_TL = 0,
//	EPOS9_TM,
//	EPOS9_TR,
//	EPOS9_LM,
//	EPOS9_MM,
//	EPOS9_RM,
//	EPOS9_BL,
//	EPOS9_BM,
//	EPOS9_BR
//};
//
//enum EPos11 {
//	EPOS11_None = 0,
//	EPOS11_TL,
//	EPOS11_TM,
//	EPOS11_TR,
//	EPOS11_RM,
//	EPOS11_BR,
//	EPOS11_BM,
//	EPOS11_BL,
//	EPOS11_LM,
//	EPOS11_MM,
//	EPOS11_All
//};
//
//enum LASER_WORK_METHOD {
//	LASER_CUT = 0,		//激光切割
//	LASER_SWEEP,		//激光扫描
//	LASER_POINT,		//激光打点
//};
//
//enum SHAPE_FILE_TYPE {
//	FILE_GRAPHIC = 0,
//	FILE_BITMAP
//};
//
//enum SWEEP_TYPE {
//	SWEEP_SingleHori = 0,
//	SWEEP_DoubleHori,
//	SWEEP_SingleVert,
//	SWEEP_DoubleVert
//};
//
//#define Mac_MM_TO_UM(a)  (((a)>=0)?((long)((a)*1000+0.5)):((long)((a)*1000-0.5)))
//#define Mac_UM_TO_MM(a)  ((double)(a))/1000
//#define Max_Min(a,b) (((a)<(b))?((b)-(a)):((a)-(b)))
//#define Min_Max(a,b) (((b)<(a))?((b)-(a)):((a)-(b)))
//
//class CGKMath
//{
//public:
//	static BOOL CreateRegularPolygon(RectF rcBox, int nCount, PointF pts[]);	//生成正多边形 nCount >= 3
//	static void CreateStar5(RectF rcBox, PointF pts[]);	//生成五角星，返回10个点
//	static void CreateStar6(RectF rcBox, PointF pts[]);	//生成六角星，返回12个点
//
//	static BOOL CrossPolyline(PointF* pPoints, UINT nCount, BOOL bClosed, PointF pt1, PointF pt2);
//	static PointF RotatePoint(PointF p, PointF o, double dAngle);	//p围绕o旋转dAngle度
//	static BOOL IsTriangle(PointF pA, PointF pB, PointF pC);	//判断是否为三角形
//	static BOOL InEllipse(RectF rcEllipse, RectF rect);			//判断矩形是否在椭圆内
//	static BOOL InRect(RectF rcRect, RectF rect);				//判断矩形是否在矩形内	
//	static BOOL InEllipse(RectF rcEllipse, PointF point);		//判断点是否在椭圆内
//	static BOOL IsPointAtEllipse(RectF rcEllipse, PointF point, double dError);	//判断点是否在椭圆上
//	static BOOL InRect(RectF rcRect, PointF point);				//判断点是否在矩形内
//	static BOOL InSegment(PointF p, PointF Sa, PointF Sb);		//判断点是否在线段上
//
//	static BOOL IsConterClock(PointF* pPoints, UINT nCount);//判断多边形是否为逆时针方向
//	static BOOL IsConterClock(PointF A, PointF B, PointF C);//判断多边形是否为逆时针方向
//	static BOOL IsApproximateEllipse(RectF rect, PointF* pPoints, UINT nCount, double dError);		//判断多边形是否近似圆
//	static BOOL IsRect(PointF* pPoints, UINT nCount);
//
//	static BOOL CalTriangleCircumcircleCenter(PointF pA, PointF pB, PointF pC, PointF& pCenter);	//计算三角形外接圆圆心
//	static BOOL CalTriangleInsideCircleCenter(IN PointF A, IN PointF B, IN PointF C, OUT PointF& O);//计算三角开内切圆圆心
//	static BOOL CalAngle(PointF pA, PointF pB, PointF pC, double& dAngleABC);	//计算夹角ABC
//	static BOOL CalVectorAngle(PointF pA, PointF pB, PointF pC, double& dAngleABC);	//计算向量角ABC
//
//	//计算两点间的距离
//	static double CalDistance(double dx1, double dy1, double dx2, double dy2);
//	static double CalDistance(PointF& p1, PointF& p2);
//	static double CalDistance(std::vector<PointF>& pts);
//	static double CalDistance(PointF* pts, long nCount);
//
//	//计算线段AB上的点P，使AP长度为dLenAP
//	static BOOL CalPoint(IN PointF A, IN PointF B, IN double dLenAP, OUT PointF& P);
//	static BOOL CalPoint(IN Point A, IN Point B, IN double dLenAP, OUT Point& P);
//
//
//	//求两条直线的交点,没有交点返回FALSE
//	static BOOL IntersectPoint(IN PointF line1Pt1, IN PointF line1Pt2, IN PointF line2Pt1, IN PointF line2Pt2, OUT PointF& ptIntersect);
//
//	//求两条段点的交点,交点在两条线段上返回TRUE，否则返回FALSE
//	static BOOL IntersectPoint_Segment(IN PointF line1Pt1, IN PointF line1Pt2, IN PointF line2Pt1, IN PointF line2Pt2, OUT PointF& ptIntersect);
//
//	//求与已知直线指定距离的平行线(如距离大于0向量Pt1->Pt2左侧那条,否侧求右侧那条)
//	static BOOL ParallelLine(IN PointF linePt1, IN PointF linePt2, IN double dDistance, IN BOOL bClockwise, OUT PointF& parallelLinePt1, OUT PointF& parallelLinePt2);
//
//	//求算点到线段距离,第一个点，第二个点，目标点  ax ay为答案点  返回距离
//	static double Point2Segment(double x1, double y1, double x2, double y2, double ex, double ey, OUT double& px, OUT double& py);
//
//	//计算向量叉乘
//	static double CrossMultiply(PointF l1P1, PointF l1P2, PointF l2P1, PointF l2P2);
//
//	//计算多边形重心
//	static BOOL CalCenter(PointF* pPoints, UINT nCount, PointF& pCenter);
//
//	static BOOL CalLineEquationParam(PointF pt1, PointF pt2, double& a, double& b, double& c);
//
//	//去除返向点
//	static BOOL RemoveReversePoint(PointF* pPoints, UINT nCount, PointF* pPointsOut, UINT& nCountOut);
//
//	static long ChainHull_2D(PointF* p, long nCount, PointF* pO);	//计算点集的最小外轮廓
//
//	//求Bezier控制点
//	static void CalBezierCtrlPoints(PointF* pPoints, long nCount, PointF ctrlPoints[4]);
//
//	static double Nearest45(double dAngle);
//};
