#ifndef CADMATH_H
#define CADMATH_H

#include "DataBasic/CLineEx.h"
#include <qpoint.h>

#define PI 3.14159265

class BASESTRUCT_EXPORT CadMath {
public:

    /**********************************************************************************/

    static bool  IsACross(CLineEx line1, CLineEx line2);
    //求两线段交点
    static QPoint  GetCross(CLineEx line1, CLineEx line2);

    static double  CalAngle(QPoint center, QPoint pt1, QPoint pt2);

    //输入角度求弧度
    static double  AngleToRadian(double dAngle);
    //输入弧度求角度
    static double  RadianToAngle(double dRadian);
    //如果顺时针返回1，逆时针返回-1，共线返回0
    static int  JudgeArcDirection(QPoint ptStart, QPoint ptEnd, QPoint ptCenter);

    //根据起点坐标求出线段上距离起点dDist长度的点坐标
    static QPointF  cal_dest_pt(QPointF ptStart, QPointF ptEnd, double dDist);

    //输入夹角和半径，计算出切线长度,参数为角度
    static double  cal_tangent(double dRadius, double dAngle);

    //向量法计算夹角
    static double  get_angle(double pta1_x, double pta1_y, double pta2_x, double pta2_y, double ptb1_x, double ptb1_y, double ptb2_x, double ptb2_y);

    static QPointF  get_circle_center(QPointF ptStart, QPointF ptEnd, QPointF ptCornerStart, double dAngle, double dRadius);
    static QPointF  get_circle_center_1(QPointF ptStart, QPointF ptEnd, QPointF ptCornerStart, double dAngle, double dRadius);

    //计算夹角
    static double  GetArcAngle(SDPoint pt1, SDPoint pt2, SDPoint pt);

    //////////////////////////////////////////////////////////////////////////
    //求两直线角平分线与X轴的夹角
    static double  GetLinesYangleBisector(CLineEx line1, CLineEx line2);
    //求线段垂线与Y轴的夹角
    static double  GetLineYanglependicular(CLineEx line);
    //求线段与X轴的夹角
    static double  GetLineXangle(SDPoint pt1, SDPoint pt2);

    //点与点的距离
    //点与点的距离
    static double  fdist(QPointF pt1, QPointF pt2);
    static double  dist(SDPoint pt1, SDPoint pt2);
    static int  ndist(QPoint pt1, QPoint pt2);

    static QPoint  CalculateOtherBaseVertex(QPoint apex, QPoint base1, double apex_angle_radians);
    //点积
    static double  dotmultiply(SDPoint pt1, SDPoint pt2, SDPoint pt0);
    //叉积
    static double  mult(SDPoint pt1, SDPoint pt2, SDPoint pt0);
    //线与线的是否有交点
    static bool  intersect(CLineEx tline1, CLineEx tline2);
    //获取两线段焦点
    static bool  get_line_intersection(CLineEx tline1, CLineEx tline2, SDPoint& ptFoc);
    //点与线段的关系
    static double  relation(SDPoint pt, CLineEx line);
    //点到线段所在直线的垂足
    static SDPoint  perpendicular(SDPoint pt, CLineEx line);
    //点到线段的距离,先判断点与线段的关系，不在线段的范围内，则是计算点到端点的距离
    static double  pttolinedist(SDPoint pt, CLineEx line, SDPoint& ppt);
    //仿halcon 求两点角度  不用atan和斜  避免无穷的情况  范围-180 到 +180
    static double  AngleLx(double px1, double py1, double px2, double py2);

    //已知线段，求到端点一定距离的点，能得到两个点
    //参数3. bDir 值为FALSE 表示返回线段方向右边的点 TRUE返回线段方向左边的点
    //参数4. bStaOrEnd值为TRUE表示起点为端点，FALSE表示终点为端点
    static SDPoint  GetLineDistPt(CLineEx line, double dDist, bool bDir, bool bStaOrEnd);

    //判断两曲线是否是相连线 0：没有相连 1:起点起点 2：起点终点 3：终点起点 4：终点终点
    static short  IsCombine(void* pPoint1, void* pPoint2, double error);

    //***************************************仿halcon的角度计算函数**************************************
    static double  CalculateAngleLL(double x1, double y1, double xc, double yc, double x2, double y2);
    static double  CalculateAngleLL(QPointF ptFirst, QPointF ptSecond, QPointF ptThrid);
    static double  CalculateAngleLX(double x1, double y1, double x2, double y2);
    static double  CalculateAngleLX(QPointF pt1, QPointF pt2);
    static void  DistancePP(double x1, double y1, double x2, double y2, double& dist);
    static void  DistancePP(QPointF pt1, QPointF pt2, double& dist);
};

#endif // CADMATH_H
