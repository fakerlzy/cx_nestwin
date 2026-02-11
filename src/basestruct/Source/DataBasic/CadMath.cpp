#include "DataBasic/CadMath.h"

#include "DataBasic/ElementBase.h"
#include "DataBasic/CDraw.h"

#include <qmath.h>

bool CadMath::IsACross(CLineEx line1, CLineEx line2)
{
    //判断两直线的边框是否相交
    CRectEx rc1, rc2;
    rc1 = CRectEx(line1.GetQpt1(), line1.GetQpt2());
    rc2 = CRectEx(line2.GetQpt1(), line2.GetQpt2());

    if (CRectEx interRect; !rc1.IntersectRect(rc2, interRect))
    {
        return false;
    }
    //判断是否平行
    double a = line1.pt2.x - line1.pt1.x;
    double b = line2.pt2.x - line2.pt1.x;
    double c = line1.pt2.y - line1.pt1.y;
    double d = line2.pt2.y - line2.pt1.y;

    double e = a * d - b * c;
    if (e == 0.0)
        return false;

    double x;
    double y = (c * d * (line2.pt1.x - line1.pt1.x) + a * d * line1.pt1.y - b * c * line2.pt1.y) / e;
    if (fabs(c) <= 0)
        x = line2.pt1.x + b * (y - line2.pt1.y) / d;
    else
        x = line1.pt1.x + a * (y - line1.pt1.y) / c;

    bool bCross2;
    bool bCross1 = bCross2 = false;
    if (line1.pt1.x != line1.pt2.x)
    {
        if ((((line1.pt1.x < x) && (x < line1.pt2.x)) || ((line1.pt1.x > x) && (x > line1.pt2.x))))
        {
            bCross1 = true;
        }
    }
    else
    {
        if ((((line1.pt1.y < y) && (y < line1.pt2.y)) || ((line1.pt1.y > y) && (y > line1.pt2.y))))
        {
            bCross1 = true;
        }
    }

    if (line2.pt1.x != line2.pt2.x)
    {
        if ((((line2.pt1.x < x) && (x < line2.pt2.x)) || ((line2.pt1.x > x) && (x > line2.pt2.x))))
        {
            bCross2 = true;
        }
    }
    else
    {
        if ((((line2.pt1.y < y) && (y < line2.pt2.y)) || ((line2.pt1.y > y) && (y > line2.pt2.y))))
        {
            bCross2 = true;
        }
    }

    if (bCross1 & bCross2)
        return true;

    return false;
}

QPoint CadMath::GetCross(CLineEx line1, CLineEx line2)
{
    /*
两条线段的两个端点坐标(x1,y1) (x2,y2) (x3,y3) (x4,y4)

　　b1=(y2-y1)*x1+(x1-x2)*y1

　　b2=(y4-y3)*x3+(x3-x4)*y3

　　D=(x2-x1)(y4-y3)-(x4-x3)(y2-y1)

　　D1=b2*(x2-x1)-b1*(x4-x3)

　　D2=b2*(y2-y1)-b1*(y4-y3)

　　交点(x0,y0)

　　x0=D1/D   y0=D2/D
     * */
    QPoint pt;
    double x1 = line1.pt1.x;
    double y1 = line1.pt1.y;
    double x2 = line1.pt2.x;
    double y2 = line1.pt2.y;
    double x3 = line2.pt1.x;
    double y3 = line2.pt1.y;
    double x4 = line2.pt2.x;
    double y4 = line2.pt2.y;
    double b1 = (y2 - y1) * x1 + (x1 - x2) * y1;
    double b2 = (y4 - y3) * x3 + (x3 - x4) * y3;
    double D = (x2 - x1) * (y4 - y3) - (x4 - x3) * (y2 - y1);
    double D1 = b2 * (x2 - x1) - b1 * (x4 - x3);
    double D2 = b2 * (y2 - y1) - b1 * (y4 - y3);
    if (D != 0)
    {
        pt.setX(int(D1 * DATA_UNIT / D));//微米转换成毫米
        pt.setY(int(D2 * DATA_UNIT / D));
    }
    return  pt;
}

double CadMath::CalAngle(QPoint center, QPoint pt1, QPoint pt2)
{
    double strtx = (pt1.x() - center.x()) / DATA_UNIT;
    double strty = (pt1.y() - center.y()) / DATA_UNIT;
    double curx = (pt2.x() - center.x()) / DATA_UNIT;
    double cury = (pt2.y() - center.y()) / DATA_UNIT;

    short dir = -1;
    double s = (strtx - curx) * (0 - cury) - (0 - curx) * (strty - cury);
    if (s < 0)
    {
        dir = 1;
    }

    double d1 = sqrt(pow(strtx, 2) + pow(strty, 2));
    double d2 = sqrt(pow(curx, 2) + pow(cury, 2));
    double d3 = sqrt(pow(strtx - curx, 2) + pow(strty - cury, 2));
    double d4 = (pow(d1, 2) + pow(d2, 2) - pow(d3, 2)) / (2 * d1 * d2);

    double nRes = (dir * acos(d4));
    return nRes;
}

//输入角度求弧度
double CadMath::AngleToRadian(double dAngle)
{
    return dAngle * PI / 180;
}
//输入弧度求角度
double CadMath::RadianToAngle(double dRadian)
{
    return dRadian * 180 / PI;
}

int CadMath::JudgeArcDirection(QPoint ptStart, QPoint ptEnd, QPoint ptCenter) {
    // 计算向量OC和OD的坐标
    int oc_x = ptStart.x() - ptCenter.x();
    int oc_y = ptStart.y() - ptCenter.y();
    int od_x = ptEnd.x() - ptCenter.x();
    int od_y = ptEnd.y() - ptCenter.y();

    // 计算叉积
    int cross_product = oc_x * od_y - oc_y * od_x;

    // 根据叉积的符号判断方向
    if (cross_product > 0) {
        return 1; // 逆时针
    }
    else if (cross_product < 0) {
        return 0; // 顺时针
    }
    else {
        return 2; // 共线
    }
}
/** 根据起点坐标，求出线段上距离起点坐标dDist距离的节点
 * @brief CadMath::cal_dest_pt
 * @param ptStart
 * @param ptEnd
 * @param dDist
 * @return
 */
QPointF CadMath::cal_dest_pt(QPointF ptStart, QPointF ptEnd, double dDist) {
    QPointF ptDest;

    double y1 = ptStart.y();
    double y2 = ptEnd.y();
    double x1 = ptStart.x();
    double x2 = ptEnd.x();

    // 计算线段长度
    double L = qSqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));

    // 检查n是否在线段长度范围内
//    if (dDist < 0 || dDist > L) {
//        printf("n must be within the range of 0 to L\n");
//        return QPointF(0,0);
//    }

    // 使用线性插值计算节点坐标
    double xn = x1 + (dDist / L) * (x2 - x1);
    double yn = y1 + (dDist / L) * (y2 - y1);

    ptDest = QPointF(xn, yn);
    return ptDest;
}

/** 输入夹角和半径，计算出切线长度
 * @brief cal_tangent
 * @param dRadius 半径 单位mm
 * @param dAngle 弧度
 * @return
 */
double CadMath::cal_tangent(double dRadius, double dAngle)
{
    /*
    如果已知角A，和其对边a。
    求另一条直角边就是：
    b=a/tanA
    */
    double dResLen = dRadius / qTan(dAngle / 2);
    return dResLen;
}

/** 向量法求夹角
 * @brief CCadMath_1::get_angle
 * @param pta1_x 单位 mm
 * @param pta1_y
 * @param pta2_x
 * @param pta2_y
 * @param ptb1_x
 * @param ptb1_y
 * @param ptb2_x
 * @param ptb2_y
 * @return 夹角弧度
 */
double CadMath::get_angle(double pta1_x, double pta1_y, double pta2_x, double pta2_y, double ptb1_x, double ptb1_y, double ptb2_x, double ptb2_y)
{
    double vector1x = pta1_x - pta2_x;
    double vector1y = pta1_y - pta2_y;
    double vector2x = ptb1_x - ptb2_x;
    double vector2y = ptb1_y - ptb2_y;
    double t = ((vector1x) * (vector2x)+(vector1y) * (vector2y)) / (sqrt(pow(vector1x, 2) + pow(vector1y, 2)) * sqrt(pow(vector2x, 2) + pow(vector2y, 2)));
    double dAngle = PI - acos(t);//*(180 / PI);
    return dAngle;
}

/** 获取圆心
 * @brief get_circle_center
 * @param ptStart 圆弧起点
 * @param ptEnd 圆弧终点
 * @param ptCornerStart 进入圆弧前的线段起点坐标，用于跟圆弧曲线起点组成线段，通过斜率筛选圆心
 * @param dAngle 起点 顶点 终点组成的夹角 单位弧度
 * @param dRadius 半径 单位mm
 * @return 圆心坐标 单位mm
 */
QPointF CadMath::get_circle_center(QPointF ptStart, QPointF ptEnd, QPointF ptCornerStart, double dAngle, double dRadius)
{
    /*
     * 1.求直线的方程
首先，我们需要通过给定的两个点来求解直线的方程。设直线上两点坐标分别为(x1,y1)和(x2,y2)，我们可以使用直线的一般方程来表示:
(y-y1)/(y2-y1)=(x-x1)/(x2 -x1)
该方程表示了直线上的每一个点坐标与(x1,y1)和(x2,y2)之间的比例关系。将该方程变换为标准形式
Ax+ By+C=0
其中，A=y2-y1，B=x1-x2，C=x2*y1-x1*y2.
2.求垂直线的斜率
由于垂直线与直线的斜率互为相反数，我们可以通过直线的斜率来求解垂直线的斜率。直线的斜率可以通过方程的系数A和B来表示:
斜率=-B/A

水平直线一般式为: y=m(m为常数), 其斜率为0
竖起直线一般式为: x=m(m为常数), 其斜率不存在.
     */
    QPointF ptCenter;
    //double dAB = fdist(ptStart,ptEnd);
    double y1 = ptStart.y();
    double y2 = ptEnd.y();
    double x1 = ptStart.x();
    double x2 = ptEnd.x();
    double dA = y2 - y1;
    double dB = x1 - x2;
    double dK = 0;
    if (dA == 0) {//进入圆弧前线段是水平的
        //垂线则为Y方向竖线，斜率不存在
    }
    else {
        dK = -dB / dA;
    }

    // 计算向量AB
    double dx = x2 - x1;
    double dy = y2 - y1;

    // 计算向量AB的模长（底边长度）
    double ab = sqrt(dx * dx + dy * dy);

    // 计算底角的一半
    double alpha = (acos((ab / (2 * dRadius))));

    // 检查给定的对角theta是否合理
    if (fabs(dAngle - (PI - 2 * alpha)) > 0.001) {
        printf("给定的对角theta与腰长r和底边长度不兼容。\n");
        return QPointF(0, 0);
    }

    // 计算单位向量n，垂直于AB
    double nx = -dy / ab;
    double ny = dx / ab;

    // 计算单位向量u，指向顶点C
    double ux = cos(alpha) * nx - sin(alpha) * ny;
    double uy = sin(alpha) * nx + cos(alpha) * ny;
    // 计算顶点C的坐标
//    double x3 = x1 + dRadius * ux;
//    double y3 = y1 + dRadius * uy;

    QPointF ptTmpCenter[4];
    ptTmpCenter[0].setX(x1 + dRadius * ux);
    ptTmpCenter[0].setY(y1 + dRadius * uy);

    ptTmpCenter[1].setX(x1 - dRadius * ux);
    ptTmpCenter[1].setY(y1 - dRadius * uy);

    ptTmpCenter[2].setX(x1 + dRadius * ux);
    ptTmpCenter[2].setY(y1 - dRadius * uy);

    ptTmpCenter[3].setX(x1 - dRadius * ux);
    ptTmpCenter[3].setY(y1 + dRadius * uy);

    for (int i = 0; i < 4; i++) {
        double dAC = fdist(ptStart, ptTmpCenter[i]);
        double dBC = fdist(ptEnd, ptTmpCenter[i]);
        if (qAbs(dAC - dRadius) < 0.0001 && qAbs(dBC - dRadius) < 0.0001) {
            ptCenter = ptTmpCenter[i];
            break;
        }
    }
    return ptCenter;
}
QPointF CadMath::get_circle_center_1(QPointF ptStart, QPointF ptEnd, QPointF ptCornerStart, double dAngle, double dRadius)
{
    QPointF ptCenter;
    double AB;
    double angleA;
    double height;
    double centerX, centerY;

    // 计算底边AB的长度
    AB = sqrt(pow(ptEnd.x() - ptStart.x(), 2) + pow(ptEnd.y() - ptStart.y(), 2));

    // 计算底边AB的中心坐标
    centerX = (ptStart.x() + ptEnd.x()) / 2.0;
    centerY = (ptStart.y() + ptEnd.y()) / 2.0;

    height = qSqrt(dRadius * dRadius - AB * AB / 4);

    double tDO = fdist(QPointF(centerX, centerY), ptCornerStart);
    ptCenter = cal_dest_pt(ptCornerStart, QPointF(centerX, centerY), tDO + height);
    return ptCenter;
}
//计算夹角,返回角度值
double CadMath::GetArcAngle(SDPoint pt1, SDPoint pt2, SDPoint pt)
{
    if ((pt1 == pt2)) return 0;
    if ((pt1 == pt) || (pt2 == pt))return 0;

    double angle = 0;

    double a = pow(pt1.x - pt.x, 2) + pow(pt1.y - pt.y, 2);
    double b = pow(pt2.x - pt.x, 2) + pow(pt2.y - pt.y, 2);
    double c = pow(pt1.x - pt2.x, 2) + pow(pt1.y - pt2.y, 2);

    angle = (a + b - c) / (2 * sqrt(a * b));

    if (angle > 1)
    {
        return 0;
    }

    if (angle < (-1))
    {
        return 180;
    }

    angle = acos(angle);

    //顺时针为负，逆时针为正
    double s = 0;
    short dir;
    s = (pt1.x - pt2.x) * (pt.y - pt2.y) - (pt.x - pt2.x) * (pt1.y - pt2.y);
    dir = -1;
    if (s < 0)dir = 1;

    angle = dir * angle;

    angle *= (180 / PI);
    return angle;
}
//////////////////////////////////////////////////////////////////////////
//求两直线角平分线与X轴的夹角
double  CadMath::GetLinesYangleBisector(CLineEx line1, CLineEx line2)
{
    /*
    用到角公式:
    假设L1:y=k1x+b1
    L2:y=k2x+b2
    设角平分线的方程为
    y=kx+b
    那么有
    |k-k1|/(1+k1*k)=|k2-k|/(1+k*k2)
    从而解得k
    然后根据L1、L2两直线的方程 求出交点
    角平分线同样过此点
    把此点带入y=kx+b
    从而解得b

    已知两条直线斜率 求夹角
    设夹角为x 则tan(q)=|k1-k2|/(1+k1k2)

    半角公式：tan(q)=2*tan(q/2)/(1-(tan(q/2))^2)
    */
    double k, k1, k2, b1, b2, x1, x2, y1, y2, x3, x4, y3, y4, angle;
    x1 = line1.pt1.x;
    x2 = line1.pt2.x;
    y1 = line1.pt1.y;
    y2 = line1.pt2.y;

    x3 = line2.pt1.x;
    x4 = line2.pt2.x;
    y3 = line2.pt1.y;
    y4 = line2.pt2.y;

    k1 = (y1 - y2) / (x1 - x2);
    b1 = y1 - k1 * x1;
    k2 = (y3 - y4) / (x3 - x4);
    b2 = y3 - k2 * x3;

    //根据公式 |k-k1|/(1+k1*k)=|k2-k|/(1+k*k2)
    //得到一元二次方程：-(k1+k2)*x*x + (k1*k1+k2*k2-2)*x + (k1+k2) = 0
    //标准方程 ax*x + b*x +c = 0;
    //用配方法得到 (x - (k1*k1+k2*k2 -2)/(2*(k1+k2)))平方 等于  (k1*k1+k2*k2 -2)/(2*(k1+k2)) -1
    //得到 x 等于     正负 sqrt((k1*k1+k2*k2 -2)/(2*(k1+k2)) -1) + (k1*k1+k2*k2 -2)/(2*(k1+k2)
    //求得角平分线斜率
    if (k1 >= k2)
        k = sqrt((k1 * k1 + k2 * k2 - 2) / (2 * (k1 + k2)) - 1) + (k1 * k1 + k2 * k2 - 2) / (2 * (k1 + k2));
    else
        k = -sqrt((k1 * k1 + k2 * k2 - 2) / (2 * (k1 + k2)) - 1) + (k1 * k1 + k2 * k2 - 2) / (2 * (k1 + k2));

    angle = atan(k);//得到弧度，需要换算成角度   double dTempA = dA*PI/180.0;  dA是角度，返回值为弧度
    angle *= (180 / PI);//得到角度，与X轴的夹角

    // 	angle =angle -90;//得到与Z垂直轴的夹角

    return angle;
}
//求线段垂线与X轴的夹角
double  CadMath::GetLineYanglependicular(CLineEx line)
{
    double k, k1, x1, x2, y1, y2, angle;
    x1 = line.pt1.x;
    x2 = line.pt2.x;
    y1 = line.pt1.y;
    y2 = line.pt2.y;
    k1 = (y1 - y2) / (x1 - x2);

    k = -1 / k1;
    angle = atan(k);//得到弧度，需要换算成角度   double dTempA = dA*PI/180.0;  dA是角度，返回值为弧度
    angle *= (180 / PI);//得到角度，与X轴的夹角

    // 	angle = 90 - angle;//得到与Z垂直轴的夹角
    return angle;
}
double CadMath::GetLineXangle(SDPoint pt1, SDPoint pt2)
{
    double k, x1, x2, y1, y2, angle;
    x1 = pt1.x;
    x2 = pt2.x;
    y1 = pt1.y;
    y2 = pt2.y;
    k = (y1 - y2) / (x1 - x2);

    angle = atan(k);//得到弧度，需要换算成角度   double dTempA = dA*PI/180.0;  dA是角度，返回值为弧度
    angle *= (180 / PI);//得到角度，与X轴的夹角

    return angle;
}

/** 已知等腰三角形顶角顶点坐标，顶角角度，其中一个底角顶点坐标，求另一个底角顶点坐标
 * @brief CadMath::CalculateOtherBaseVertex
 * @param apex 顶角顶点坐标
 * @param base1 左侧底角顶点坐标
 * @param apex_angle_radians 顶角弧度
 * @return 返回另一个底角顶点坐标
 */
QPoint CadMath::CalculateOtherBaseVertex(QPoint apex, QPoint base1, double apex_angle_radians) {
    QPoint base2;

    return  base2;
}

int CadMath::ndist(QPoint pt1, QPoint pt2)
{
    int n1 = pt1.x() - pt2.x();
    int n2 = pt1.y() - pt2.y();
    double dn1 = n1 / DATA_UNIT;
    double dn2 = n2 / DATA_UNIT;
    double dlen = dn1 * dn1 + dn2 * dn2;
    double res = sqrt(dlen);
    res *= DATA_UNIT;
    return res;
}

//点与点的距离
double CadMath::fdist(QPointF pt1, QPointF pt2)
{
    return(sqrt((pt1.x() - pt2.x()) * (pt1.x() - pt2.x()) + (pt1.y() - pt2.y()) * (pt1.y() - pt2.y())));
}

//点与点的距离
double CadMath::dist(SDPoint pt1, SDPoint pt2)
{
    return(sqrt((pt1.x - pt2.x) * (pt1.x - pt2.x) + (pt1.y - pt2.y) * (pt1.y - pt2.y)));
}

//点积
double CadMath::dotmultiply(SDPoint pt1, SDPoint pt2, SDPoint pt0)
{
    return((pt1.x - pt0.x) * (pt2.x - pt0.x) + (pt1.y - pt0.y) * (pt2.y - pt0.y));
}
//叉积
double CadMath::mult(SDPoint pt1, SDPoint pt2, SDPoint pt0)
{
    return (pt1.x - pt0.x) * (pt2.y - pt0.y) - (pt2.x - pt0.x) * (pt1.y - pt0.y);
}
//线与线的是否有交点
bool CadMath::intersect(CLineEx tline1, CLineEx tline2)
{
    if (qMax(tline1.pt1.x, tline1.pt2.x) < qMin(tline2.pt1.x, tline2.pt2.x))
    {
        return false;
    }
    if (qMax(tline1.pt1.y, tline1.pt2.y) < qMin(tline2.pt1.y, tline2.pt2.y))
    {
        return false;
    }
    if (qMax(tline2.pt1.x, tline2.pt2.x) < qMin(tline1.pt1.x, tline1.pt2.x))
    {
        return false;
    }
    if (qMax(tline2.pt1.y, tline2.pt2.y) < qMin(tline1.pt1.y, tline1.pt2.y))
    {
        return false;
    }
    if (mult(tline2.pt1, tline1.pt2, tline1.pt1) * mult(tline1.pt2, tline2.pt2, tline1.pt1) < 0)
    {
        return false;
    }
    if (mult(tline1.pt1, tline2.pt2, tline2.pt1) * mult(tline2.pt2, tline1.pt2, tline2.pt1) < 0)
    {
        return false;
    }
    return true;
}

//获取两线段焦点
bool CadMath::get_line_intersection(CLineEx tline1, CLineEx tline2, SDPoint& ptFoc)
{
    double p0_x; double p0_y; double p1_x; double p1_y;
    double p2_x; double p2_y; double p3_x; double p3_y; double* i_x; double* i_y;
    p0_x = tline1.pt1.x;
    p0_y = tline1.pt1.y;
    p1_x = tline1.pt2.x;
    p1_y = tline1.pt2.y;

    p2_x = tline2.pt1.x;
    p2_y = tline2.pt1.y;
    p3_x = tline2.pt2.x;
    p3_y = tline2.pt2.y;

    i_x = &(ptFoc.x);
    i_y = &(ptFoc.y);

    double s02_x, s02_y, s10_x, s10_y, s32_x, s32_y, s_numer, t_numer, denom, t;
    s10_x = p1_x - p0_x;
    s10_y = p1_y - p0_y;
    s32_x = p3_x - p2_x;
    s32_y = p3_y - p2_y;

    denom = s10_x * s32_y - s32_x * s10_y;
    if (denom == 0)//平行或共线
        return 0; // Collinear
    bool denomPositive = denom > 0;

    s02_x = p0_x - p2_x;
    s02_y = p0_y - p2_y;
    s_numer = s10_x * s02_y - s10_y * s02_x;
    if ((s_numer < 0) == denomPositive)//参数是大于等于0且小于等于1的，分子分母必须同号且分子小于等于分母
        return 0; // No collision

    t_numer = s32_x * s02_y - s32_y * s02_x;
    if ((t_numer < 0) == denomPositive)
        return 0; // No collision

    if (fabs(s_numer) > fabs(denom) || fabs(t_numer) > fabs(denom))
        return 0; // No collision
    // Collision detected
    t = t_numer / denom;
    if (i_x != NULL)
        *i_x = p0_x + (t * s10_x);
    if (i_y != NULL)
        *i_y = p0_y + (t * s10_y);

    return 1;
}

/**
 * @brief CCadMath::relation 点与线段的关系 一条线段把平面分为三部分
 * 节点是否再线段上还需查看节点与线段距离是否小于误差值，小于误差值则节点再线段上
 * @param pt    节点数据
 * @param line  线段数据
 * @return   小于0.在线段左侧  0~1 在线段范围内  大于1.在线段右侧
 */
double CadMath::relation(SDPoint pt, CLineEx line)
{
    CLineEx lineEx = CLineEx(pt, line.pt1);
    if (lineEx.IsPoint())
    {
        return 0;
    }

    lineEx = CLineEx(pt, line.pt2);
    if (lineEx.IsPoint())
    {
        return 1;
    }

    SDPoint pt1, pt2;
    pt1.x = line.pt1.x;
    pt1.y = line.pt1.y;
    pt2.x = line.pt2.x;
    pt2.y = line.pt2.y;

    double d1 = dotmultiply(pt, pt2, pt1);//点积
    double d2 = pow(pt1.x - pt2.x, 2) + pow(pt1.y - pt2.y, 2);
    double d3 = d1 / d2;

    if (fabs(d3) < 0.000001)
        return 0;

    if (fabs(d3 - 1.0) < 0.000001)
        return 1;

    return d3;
}

//点到线段所在直线的垂足
SDPoint CadMath::perpendicular(SDPoint pt, CLineEx line)
{
    double r = relation(pt, line);
    SDPoint ppt;
    ppt.x = line.pt1.x + r * (line.pt2.x - line.pt1.x);
    ppt.y = line.pt1.y + r * (line.pt2.y - line.pt1.y);
    return ppt;
}

//点到线段的距离,先判断点与线段的关系，不在线段的范围内，则是计算点到端点的距离
double CadMath::pttolinedist(SDPoint pt, CLineEx line, SDPoint& ppt)
{
    double r = relation(pt, line);
    if (r < 0)
    {
        ppt.x = line.pt1.x;
        ppt.y = line.pt1.y;
        return dist(pt, ppt);
    }
    if (r > 1)
    {
        ppt.x = line.pt2.x;
        ppt.y = line.pt2.y;
        return dist(pt, ppt);
    }
    ppt = perpendicular(pt, line);
    return dist(pt, ppt);
}

/** 算出两条线的夹角
 * @brief CadMgr2D::AngleLx
 * @param px1
 * @param py1
 * @param px2
 * @param py2
 * @return
 */
double CadMath::AngleLx(double px1, double py1, double px2, double py2)
{
    //两点的x、y值
    double x = px2 - px1;
    double y = py2 - py1;
    double hypotenuse = sqrt(pow(x, 2) + pow(y, 2));
    //斜边长度
    double cos = x / hypotenuse;
    double radian = acos(cos);
    //求出弧度
    double angle = 180 / (PI / radian);
    //用弧度算出角度
    if (y < 0) {
        angle = -angle;
    }
    else if ((y == 0) && (x < 0)) {
        angle = 180;
    }

    return angle;
}

//已知线段，求到端点一定距离的点，能得到两个点
//参数3. bDir 值为false 表示返回线段方向右边的点 true返回线段方向左边的点
//参数4. bStaOrEnd值为true表示起点为端点，false表示终点为端点
SDPoint CadMath::GetLineDistPt(CLineEx line, double dDist, bool bDir, bool bStaOrEnd)
{
    SDPoint pt, ptResult;
    if (bStaOrEnd == true)
        pt = line.pt1;
    else
        pt = line.pt2;

    double k1, k2, t2, x1, x2, y1, y2;
    x1 = line.pt1.x;
    x2 = line.pt2.x;
    y1 = line.pt1.y;
    y2 = line.pt2.y;

    if (x1 != x2)
    {
        k1 = (y1 - y2) / (x1 - x2);
        if (k1 != 0)//不与坐标轴平行
        {
            k2 = -1 / k1;
            t2 = pt.y - k2 * pt.x;

            //y= k*x + t;
            //nDist*nDist = (x-pt.x)*(x-pt.x) + (y-pt.y)*(y-pt.y);
            //nDist*nDist = (x-pt.x)*(x-pt.x) + (k2*x +t -pt.y)*(k2*x +t -pt.y)
            //ax*x + b*x + c = 0;(a不能为0)
            //x² - 2*x*pt.x + pt.x² + (k2*x)² + 2*k2*x*(t-pt.y) + (t-pt.y)² - nDist² = 0;
            //(k2²+1)*x² + 2*(pt.x + k2*(t-pt.y))*x + (t-pt.y)² - nDist² = 0;
            double a = 0, b = 0, c = 0;
            SDPoint tmpPt1, tmpPt2;
            a = k2 * k2 + 1;
            b = 2 * (-pt.x + k2 * (t2 - pt.y));
            c = (t2 - pt.y) * (t2 - pt.y) - dDist * dDist + pt.x * pt.x;

            tmpPt1.x = (-b + sqrt(b * b - 4 * a * c)) / (2 * a);
            tmpPt1.y = k2 * tmpPt1.x + t2;
            tmpPt2.x = (-b - sqrt(b * b - 4 * a * c)) / (2 * a);
            tmpPt2.y = k2 * tmpPt2.x + t2;

            //判断点再矢量线段的左侧还是右侧
            double dS1 = 0, dS2 = 0,
                xa = line.pt1.x, ya = line.pt1.y, xb = line.pt2.x, yb = line.pt2.y,
                xc1 = tmpPt1.x, yc1 = tmpPt1.y, xc2 = tmpPt2.x, yc2 = tmpPt2.y;
            dS1 = (xb - xa) * (yc1 - ya) - (xc1 - xa) * (yb - ya);
            dS2 = (xb - xa) * (yc2 - ya) - (xc2 - xa) * (yb - ya);

            if (bDir == false)//返回矢量直线右侧的点
            {
                if (dS1 < 0)
                    ptResult = tmpPt1;
                else if (dS2 < 0)
                    ptResult = tmpPt2;
            }
            else if (bDir == true)//返回矢量直线左侧的点
            {
                if (dS1 > 0)
                    ptResult = tmpPt1;
                else if (dS2 > 0)
                    ptResult = tmpPt2;
            }
            /*
            如果是矢量，就用下面的：
            定义：平面上的三点P1(x1,y1),P2(x2,y2),P3(x3,y3)的面积量：
            S(P1,P2,P3) = |y1  y2  y3| = (x1-x3)*(y2-y3) - (y1-y3)(x2-x3)
            当P1P2P3逆时针时S为正的，当P1P2P3顺时针时S为负的。
            令矢量的起点为A，终点为B，判断的点为C，
            如果S（A，B，C）为正数，则C在矢量AB的左侧；
            如果S（A，B，C）为负数，则C在矢量AB的右侧；
            如果S（A，B，C）为0，则C在直线AB上。

            设有向线段AB，两端点A（xa,ya）,B(xb,yb)
            另一点C(xc,yc)
            float f = (xb - xa) * (yc - ya) - (xc - xa) * (yb - ya);
            if(f > 0)
            点C位于有向线段AB的左侧
            else if(f == 0)
            点C位于有向线段AB上（也有可能在延长线上）
            else
            点C位于有向线段AB的右侧
            */
        }
        else //原线段斜率为0，说明与X轴平行
        {
            //第二条线段与Y平行
            ptResult.x = pt.x;
            if (line.pt1.x > line.pt2.x)//说明原直线方向是水平向左
            {
                if (bDir)//返回沿线段方向左边的点，则所求的点Y轴坐标比端点小
                    ptResult.y = pt.y - dDist;
                else//沿线段方向右边的点
                    ptResult.y = pt.y + dDist;
            }
            else if (line.pt1.x < line.pt2.x)//说明直线方向是水平向右
            {
                if (bDir)//返回沿线段方向左边的点，则所求的点Y轴坐标比端点大
                    ptResult.y = pt.y + dDist;
                else//沿线段方向右边的点
                    ptResult.y = pt.y - dDist;
            }
        }
    }
    else //说明原线段与Y轴平行
    {
        //则与原线段垂直的线斜率为0，与X轴平行
        ptResult.y = pt.y;
        if (line.pt1.y > line.pt2.y)//说明原直线方向是垂直向下
        {
            if (bDir)//返回沿线段方向左边的点，则所求的点Y轴坐标比端点小
                ptResult.x = pt.x + dDist;
            else//沿线段方向右边的点
                ptResult.x = pt.x - dDist;
        }
        else if (line.pt1.y < line.pt2.y)//说明直线方向是垂直向上
        {
            if (bDir)//返回沿线段方向左边的点，则所求的点Y轴坐标比端点大
                ptResult.x = pt.x - dDist;
            else//沿线段方向右边的点
                ptResult.x = pt.x + dDist;
        }
    }

    return ptResult;
}

//***************************************合并相连线*************************************************
/**
 * @brief CCadMath::IsCombine 判断两曲线是否是相连线
 * @param pPoint1 1号曲线指针  使用void类型是为了能更好兼容头文件包含关系
 * @param pPoint2 2号曲线指针
 * @param error 误差值 默认0.01
 * @return 0：没有相连 1:起点起点 2：起点终点 3：终点起点 4：终点终点
 */
short CadMath::IsCombine(void* pPoint1, void* pPoint2, double error)
{
    CDraw* pDraw1 = (CDraw*)pPoint1;
    CDraw* pDraw2 = (CDraw*)pPoint2;
    //两个线链表有一个为空则判断为不是相连线
    if (1 == pDraw1->IsCurveEmpty())
    {
        return 0;
    }
    if (1 == pDraw1->IsCurveEmpty())
    {
        return 0;
    }

    MPoint  pt[4];
    SDPoint spt1, ept1, spt2, ept2;
    pt[0] = pDraw1->GetFirstPoint();
    pt[1] = pDraw1->GetLastPoint();
    pt[2] = pDraw2->GetFirstPoint();
    pt[3] = pDraw2->GetLastPoint();
    spt1 = SDPoint(double(pt[0].x()) / DATA_UNIT, double(pt[0].y()) / DATA_UNIT);	//第一条曲线的起点
    ept1 = SDPoint(double(pt[1].x()) / DATA_UNIT, double(pt[1].y()) / DATA_UNIT);	//第一条曲线的终点
    spt2 = SDPoint(double(pt[2].x()) / DATA_UNIT, double(pt[2].y()) / DATA_UNIT);	//第二条曲线的起点
    ept2 = SDPoint(double(pt[3].x()) / DATA_UNIT, double(pt[3].y()) / DATA_UNIT);	//第二条曲线的终点

    double dis = dist(spt1, spt2);
    if (error >= dis)
    {
        return 1;
    }

    dis = dist(spt1, ept2);
    if (error >= dis)
    {
        return 2;
    }

    dis = dist(ept1, spt2);
    if (error >= dis)
    {
        return 3;
    }

    dis = dist(ept1, ept2);
    if (error >= dis)
    {
        return 4;
    }

    return 0;
}

//***************************************仿halcon的角度计算函数**************************************
double  CadMath::CalculateAngleLL(double x1, double y1, double xc, double yc, double x2, double y2)
{
    double lineP1P2 = sqrt((double)((xc - x1) * (xc - x1) + (yc - y1) * (yc - y1)));
    double lineP1P3 = sqrt((double)((xc - x2) * (xc - x2) + (yc - y2) * (yc - y2)));
    double lineP2P3 = sqrt((double)((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2)));

    double angleP1 = acos((lineP1P2 * lineP1P2 + lineP1P3 * lineP1P3 - lineP2P3 * lineP2P3) / (2 * lineP1P2 * lineP1P3)) - PI;

    //double angleP2 = acos((lineP1P2 * lineP1P2 + lineP2P3 * lineP2P3 - lineP1P3 * lineP1P3) / (2 * lineP1P2 * lineP2P3))* 180.0 / 3.1415926;
    //double angleP3 = acos((lineP1P3 * lineP1P3 + lineP2P3 * lineP2P3 - lineP1P2 * lineP1P2) / (2 * lineP1P3 * lineP2P3))* 180.0 / 3.1415926;

    return angleP1;
}

double CadMath::CalculateAngleLL(QPointF ptFirst, QPointF ptSecond, QPointF ptThrid)
{
    double x1 = ptFirst.x();
    double y1 = ptFirst.y();
    double xc = ptSecond.x();
    double yc = ptSecond.y();
    double x2 = ptThrid.x();
    double y2 = ptThrid.y();

    double lineP1P2 = sqrt((double)((xc - x1) * (xc - x1) + (yc - y1) * (yc - y1)));
    double lineP1P3 = sqrt((double)((xc - x2) * (xc - x2) + (yc - y2) * (yc - y2)));
    double lineP2P3 = sqrt((double)((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2)));

    const double angleP1 = acos((lineP1P2 * lineP1P2 + lineP1P3 * lineP1P3 - lineP2P3 * lineP2P3) / (2 * lineP1P2 * lineP1P3)) - PI;

    return angleP1;
}

double  CadMath::CalculateAngleLX(double x1, double y1, double x2, double y2)
{
    //你以前卡在角度 也正常  因为这个没有可视化  而且 弧度制的标准角度计算  基本不可能做出来 是啊不过用halcon来仿，挺巧妙的

    //因为halcon那个计算是标准的 不会说不统一 导致180度之类的问题 而且全程用弧度制 和 余弦定理  避免出现无穷大的情况
    //都是用的cos

    //HTuple hv_theta;
    //AngleLx(x1, y1, x2, y2, &hv_theta);
    //double angle2 = hv_theta.D();

    //两点的x、y值
    double x = y2 - y1;
    double y = x2 - x1;
    double hypotenuse = sqrt(pow(x, 2) + pow(y, 2));

    //斜边长度
    double cos = x / hypotenuse;
    //double radian = acos(cos) - 90 * PI / 180.0;
    double radian = acos(cos);

    if (x1 <= x2)
    {
        radian *= -1;
    }

    return radian;
}
/** 求出线段与X轴形成的夹角弧度
 * @brief CCadMath::CalculateAngleLX
 * @param pt1 线段起点
 * @param pt2 线段终点
 * @return  弧度值
 */
double CadMath::CalculateAngleLX(QPointF pt1, QPointF pt2)
{
    double x1 = pt1.x();
    double y1 = pt1.y();
    double x2 = pt2.x();
    double y2 = pt2.y();
    //两点的x、y值
    double x = y2 - y1;
    double y = x2 - x1;
    double hypotenuse = sqrt(pow(x, 2) + pow(y, 2));

    //斜边长度
    double cos = x / hypotenuse;
    //double radian = acos(cos) - 90 * PI / 180.0;
    double radian = acos(cos);

    if (x1 <= x2)
    {
        radian *= -1;
    }

    return radian;
}

void  CadMath::DistancePP(double x1, double y1, double x2, double y2, double& dist)
{
    dist = sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2));
}
/** 计算两点间距 单位um
 * @brief CCadMath::DistancePP
 * @param pt1
 * @param pt2
 * @param dist
 */
void CadMath::DistancePP(QPointF pt1, QPointF pt2, double& dist)
{
    double x1 = pt1.x();
    double y1 = pt1.y();
    double x2 = pt2.x();
    double y2 = pt2.y();
    dist = sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2));
}