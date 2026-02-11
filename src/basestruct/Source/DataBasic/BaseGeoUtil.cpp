#include "DataBasic/BaseGeoUtil.h"

#include <algorithm>
#include <type_traits>
#include <cmath>
#include <cstdlib>
#include <utility>
#include <vector>

#include <qpoint.h>
#include <qvector.h>

#include "DataBasic/global.h"
#include "DataBasic/CGroup.h"
#include <DataBasic/CCurve.h>
#include <DataBasic/CDraw.h>
#include <DataBasic/CLineEx.h>
#include <DataBasic/CPiece.h>
#include <DataBasic/CRectEx.h>
#include <DataBasic/ElementArc.h>
#include <DataBasic/ElementBase.h>
#include <DataBasic/ElementCircle.h>
#include <DataBasic/ElementPolyline.h>

/*
* turning point of circle
* 圆的拐点
*/
enum CirclePos
{
    CIRCLE_POS_TOP,
    CIRCLE_POS_BOT,
    CIRCLE_POS_LEFT,
    CIRCLE_POS_RIGHT
};

/*
* relation of point to point
* 点和点的关系
*/
enum PtToPtRel
{
    PT_PT_REL_REGION_1,
    PT_PT_REL_REGION_2,
    PT_PT_REL_REGION_3,
    PT_PT_REL_REGION_4,
    PT_PT_REL_RIGHT,
    PT_PT_REL_TOP,
    PT_PT_REL_LEFT,
    PT_PT_REL_BOT,
    PT_PT_REL_SAME,
};

MxPoint getCircleTurningPt(MxPoint pc, int r, CirclePos pos)
{
    MxPoint turningPt{ 0, 0 };

    double pcx = pc.x();
    double pcy = pc.y();

    switch (pos)
    {
    case CIRCLE_POS_TOP:
        turningPt.setX(pcx);
        turningPt.setY(pcy + r);

        break;

    case CIRCLE_POS_BOT:
        turningPt.setX(pcx);
        turningPt.setY(pcy - r);

        break;

    case CIRCLE_POS_LEFT:
        turningPt.setX(pcx - r);
        turningPt.setY(pcy);

        break;

    case CIRCLE_POS_RIGHT:
        turningPt.setX(pcx + r);
        turningPt.setY(pcy);

        break;
    default:
        break;
    }

    return turningPt;
}

// calc which region it is for pt, considering pc as origin.
// 计算点pt相对于点pc所处的位置（象限）
PtToPtRel calcRegion(const MxPoint& pt, const MxPoint& pc)
{
    double deltaX = pt.x() - pc.x();
    double deltaY = pt.y() - pc.y();

    if (abs(deltaX) < ZERO && abs(deltaY) < ZERO)
    {
        return PT_PT_REL_SAME;
    }

    if (deltaX >= 0 && deltaY >= 0)
    {
        return PT_PT_REL_REGION_1;
    }

    if (deltaX <= 0 && deltaY >= 0)
    {
        return PT_PT_REL_REGION_2;
    }

    if (deltaX <= 0 && deltaY <= 0)
    {
        return PT_PT_REL_REGION_3;
    }

    if (deltaX >= 0 && deltaY <= 0)
    {
        return PT_PT_REL_REGION_4;
    }

#if 0
    if (deltaX > 0 && abs(deltaY) < ZERO)
    {
        return PT_PT_REL_POSITIVE_X;
    }

    if (abs(deltaX) < ZERO && deltaY > 0)
    {
        return PT_PT_REL_POSITIVE_Y;
    }

    if (deltaX < 0 && abs(deltaY) < ZERO)
    {
        return PT_PT_REL_NEGTIVE_X;
    }

    if (abs(deltaX) < ZERO && deltaY < 0)
    {
        return PT_PT_REL_NEGTIVE_Y;
    }
#endif

    return  PT_PT_REL_SAME;
}

// calc the distance of point to point
double BaseGeoUtil::ptToPtDist(const MxPoint& Q1, const MxPoint& Q2)
{
    double x1 = Q1.x();
    double y1 = Q1.y();
    double x2 = Q2.x();
    double y2 = Q2.y();

    double dist = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));

    return dist;
}

// check whether val in between val1 and val2.
bool BaseGeoUtil::isBetween(double val, double val1, double val2)
{
    if (val <= std::max(val1, val2) && val >= std::min(val1, val2))
    {
        return true;
    }
    return false;
}

bool BaseGeoUtil::isBetween(double x, double y, double x1, double y1, double x2, double y2)
{
    double minX = std::min(x1, x2);
    double maxX = std::max(x1, x2);
    double minY = std::min(y1, y2);
    double maxY = std::max(y1, y2);

    if (x >= minX && x <= maxX && y >= minY && y <= maxY)
    {
        return true;
    }

    return false;
}
// check whether two point are the same.
bool BaseGeoUtil::samePoint(const MxPoint& p1, const MxPoint& p2, int tol)
{
    int deltaX = abs(p1.x() - p2.x());
    int deltaY = abs(p1.y() - p2.y());
    if (deltaX < tol && deltaY < tol)
    {
        return true;
    }
    return false;
}

// 计算两点相对于x轴的夹角
double BaseGeoUtil::calcPtToPtAngle(const MxPoint& p1, const MxPoint& p2)
{
    int tol = g_base_tol_2;
    int deltaX = p1.x() - p2.x();
    int deltaY = p1.y() - p2.y();

    if (abs(deltaX) < tol)
    {
        if (deltaY < 0)
        {
            return BASE_GEO_PI * 3 / 2;
        }
        else
        {
            return BASE_GEO_PI / 2;
        }
    }

    double rad = abs(atan((double)(deltaY) / deltaX));
    MxPoint vec{ (int)deltaX, (int)deltaY };

    if (deltaX >= 0 && deltaY >= 0)
    {
        return rad;
    }

    if (deltaY >= 0)
    {
        if (deltaX < 0)
        {
            return BASE_GEO_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX < 0)
        {
            return BASE_GEO_PI + rad;
        }
        else if (deltaX > 0)
        {
            return 2 * BASE_GEO_PI - rad;
        }
    }

    return rad;
}

double BaseGeoUtil::calcPtToPtAngle(int x1, int y1, int x2, int y2)
{
    int deltaX = x1 - x2;
    int deltaY = y1 - y2;
    double rad = abs(atan(deltaY / deltaX));

    if (deltaX >= 0 && deltaY >= 0)
    {
        return rad;
    }

    if (deltaY >= 0)
    {
        if (deltaX < 0)
        {
            return BASE_GEO_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX < 0)
        {
            return BASE_GEO_PI + rad;
        }
        else if (deltaX > 0)
        {
            return 2 * BASE_GEO_PI - rad;
        }
    }

    return rad;
}

// in rad
// 结果为弧度
// 结果为负数：逆时针旋转; 结果为正数：顺时针旋转
double BaseGeoUtil::calcAngleSpan(double startAngle, double endAngle, bool ccw, bool samePtAsFullCircle)
{
    double delta = 0;
    double fullCircle = BASE_GEO_PI * 2;

    if (samePtAsFullCircle && abs(startAngle - endAngle) < 1e-6)
    {
        return fullCircle;
    }

    // adjust to range 0 - 2*pi
    if (startAngle < 0)
    {
        startAngle += fullCircle;
    }
    if (endAngle < 0)
    {
        endAngle += fullCircle;
    }

    if (startAngle > fullCircle)
    {
        startAngle -= fullCircle;
    }
    if (endAngle > fullCircle)
    {
        endAngle -= fullCircle;
    }

    if (ccw)
    {
        if (endAngle > startAngle)
        {
            delta = endAngle - startAngle;
        }
        else
        {
            delta = fullCircle - (startAngle - endAngle);
        }
    }
    else
    {
        if (endAngle > startAngle)
        {
            delta = -(fullCircle - (endAngle - startAngle));
        }
        else
        {
            delta = -(startAngle - endAngle);
        }
    }

    return delta;
}

// 点point沿着dir方向延伸长度len后的点。如果len为负数，则反向延长
MxPoint BaseGeoUtil::extendPt(const MxPoint& point, const MxPoint& dir, double len)
{
    GeoDoublePoint normalizedDir = normalize(dir);

    double deltaX = normalizedDir.x * len;
    double deltaY = normalizedDir.y * len;
    return MxPoint{ (int)(point.x() + deltaX), (int)(point.y() + deltaY) };
}

bool BaseGeoUtil::isPtBetweenSeg(const MxPoint& point, const MxPoint& p1, const MxPoint& p2, int tol)
{
    int minX = std::min(p1.x(), p2.x()) - tol;
    int maxX = std::max(p1.x(), p2.x()) + tol;
    int minY = std::min(p1.y(), p2.y()) - tol;
    int maxY = std::max(p1.y(), p2.y()) + tol;

    int x = point.x();
    int y = point.y();
    if (x < minX || x > maxX)
    {
        return false;
    }

    if (y < minY || y > maxY)
    {
        return false;
    }

    return true;
}

// 把向量单位化
GeoDoublePoint BaseGeoUtil::normalize(const MxPoint& tangent)
{
    double deltaX = tangent.x();
    double deltaY = tangent.y();
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return GeoDoublePoint{ tangent.x() / len, tangent.y() / len };
}

GeoDoublePoint BaseGeoUtil::rotate90CCW(const GeoDoublePoint& vec)
{
    return GeoDoublePoint{ -vec.y, vec.x };
}

GeoDoublePoint BaseGeoUtil::rotate90CW(const GeoDoublePoint& vec)
{
    return GeoDoublePoint{ vec.y, -vec.x };
}

//记原向量与X轴正方向夹角为α，旋转角度为θ。若向量顺时针旋转，新向量的坐标为：‌
//x' = x·cos(θ) + y·sin(θ)
//y' = -x·sin(θ) + y·cos(θ)
//其中，x和y是原向量的坐标。
//若向量逆时针旋转，新向量的坐标为：
//x' = x·cos(θ) - y·sin(θ)
//y' = x·sin(θ) + y·cos(θ)
MxPoint BaseGeoUtil::rotateCCW(const MxPoint& vec, double angle)
{
    double olx = vec.x();
    double oly = vec.y();

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV - oly * sinV;
    double newY = olx * sinV + oly * cosV;

    MxPoint newPt{ (int)(newX), (int)(newY) };
    return newPt;
}

MxPoint BaseGeoUtil::rotateCW(const MxPoint& vec, double angle)
{
    double olx = vec.x();
    double oly = vec.y();

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV + oly * sinV;
    double newY = -olx * sinV + oly * cosV;

    MxPoint newPt{ (int)(newX), (int)(newY) };
    return newPt;
}

GeoDoublePoint BaseGeoUtil::rotateCW(const GeoDoublePoint& vec, double angle)
{
    double olx = vec.x;
    double oly = vec.y;

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV + oly * sinV;
    double newY = -olx * sinV + oly * cosV;

    GeoDoublePoint newPt{ newX, newY };
    return newPt;
}

GeoDoublePoint BaseGeoUtil::rotateCCW(const GeoDoublePoint& vec, double angle)
{
    double olx = vec.x;
    double oly = vec.y;

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV - oly * sinV;
    double newY = olx * sinV + oly * cosV;

    GeoDoublePoint newPt{ newX, newY };
    return newPt;
}

MxPoint BaseGeoUtil::rotateCW(const MxPoint& pt, int pcx, int pcy, double angle)
{
    GeoDoublePoint vec{ double(pt.x() - pcx), double(pt.y() - pcy) };
    GeoDoublePoint rotatedVec = rotateCW(vec, angle);

    int x = (int)(round(pcx + rotatedVec.x));
    int y = (int)(round(pcy + rotatedVec.y));
    return { x, y };
}

MxPoint BaseGeoUtil::rotateCCW(const MxPoint& pt, int pcx, int pcy, double angle)
{
    GeoDoublePoint vec{ double(pt.x() - pcx), double(pt.y() - pcy) };
    GeoDoublePoint rotatedVec = rotateCCW(vec, angle);

    //double d1 = ptToPtDist({ (int)vec.x, (int)vec.y }, { 0, 0 });
    //double d2 = ptToPtDist({ (int)rotatedVec.x, (int)rotatedVec.y }, { 0, 0 });

    int x = (int)(round(pcx + rotatedVec.x));
    int y = (int)(round(pcy + rotatedVec.y));
    return { x, y };
}

MxPoint BaseGeoUtil::rotateCW(const MxPoint& pt, const MxPoint& center, double angle)
{
    return rotateCW(pt, center.x(), center.y(), angle);
}

MxPoint BaseGeoUtil::rotateCCW(const MxPoint& pt, const MxPoint& center, double angle)
{
    return rotateCCW(pt, center.x(), center.y(), angle);
}

bool BaseGeoUtil::calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& nearestPt, double& dist)
{
    double r = ptToPtDist(pc, ps);
    return calcNearestPtOnArc(pt, ps, pe, pc, r, ccw, nearestPt, dist);
}

bool BaseGeoUtil::calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, MxPoint& nearestPt, double& dist)
{
    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = calcLineCircleRel(pt, pc, pc, r, interPt1, interPt2);

    if (rel != EdgeRel::EDGE_REL_INTERSECT_ONE && rel != EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        return false;
    }

    MxPoint validInterPt = interPt1;
    if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        double d1 = ptToPtDist(pt, interPt1);
        double d2 = ptToPtDist(pt, interPt2);
        if (d2 < d1)
        {
            validInterPt = interPt2;
        }
    }

    // case 1 : nearest point is on arc
    bool bNearInterPtOnArc = isPtOnArcSimple(validInterPt, ps, pe, pc, r, ccw);
    if (bNearInterPtOnArc)
    {
        dist = ptToPtDist(pt, validInterPt);
        nearestPt = validInterPt;
        return true;
    }

    // case 2 : nearest point is the end point
    double distPtToPS = ptToPtDist(pt, ps);
    double distPtToPE = ptToPtDist(pt, pe);
    if (distPtToPS < distPtToPE)
    {
        nearestPt = ps;
        dist = distPtToPS;
    }
    else
    {
        nearestPt = pe;
        dist = distPtToPE;
    }

    return true;
}
bool BaseGeoUtil::calcFootOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist)
{
    MxPoint foot;
    dist = -1;

    SDPoint p;
    p.x = pt.x() / DATA_UNIT;
    p.y = pt.y() / DATA_UNIT;
    CLineEx line;
    line.pt1.x = segPS.x() / DATA_UNIT;
    line.pt1.y = segPS.y() / DATA_UNIT;
    line.pt2.x = segPE.x() / DATA_UNIT;
    line.pt2.y = segPE.y() / DATA_UNIT;

    SDPoint f = CadMath::perpendicular(p, line);
    foot.setX(f.X_um());
    foot.setY(f.Y_um());

    bool bOn = isPtOnSeg(foot, segPS, segPE);
    if (bOn)
    {
        nearestPt = foot;
        dist = ptToPtDist(foot, pt);

        return true;
    }

    return false;
}

bool BaseGeoUtil::calcFootOnLine(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& foot, double& dist)
{
    SDPoint p;
    p.x = pt.x() / DATA_UNIT;
    p.y = pt.y() / DATA_UNIT;
    CLineEx line;
    line.pt1.x = segPS.x() / DATA_UNIT;
    line.pt1.y = segPS.y() / DATA_UNIT;
    line.pt2.x = segPE.x() / DATA_UNIT;
    line.pt2.y = segPE.y() / DATA_UNIT;

    SDPoint f = CadMath::perpendicular(p, line);
    foot.setX(f.X_um());
    foot.setY(f.Y_um());

    dist = ptToPtDist(pt, foot);

    return true;
}
// 判断点是否在线段上
bool BaseGeoUtil::isPtOnSeg(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2)
{
    int tol = g_base_tol_5;
    double x1 = p1.x();
    double y1 = p1.y();
    double x2 = p2.x();
    double y2 = p2.y();
    double minX = std::min(x1, x2);
    double minY = std::min(y1, y2);
    double maxX = std::max(x1, x2);
    double maxY = std::max(y1, y2);

    auto px = pt.x();
    auto py = pt.y();

    if ((px >= minX - tol && px <= maxX + tol) && (py >= minY - tol && py <= maxY + tol))
    {
        //if (isPtOnLine(p, pSeg))
        {
            return true;
        }
    }

    return false;
}

void BaseGeoUtil::getCircleTurningPts(MxPoint pc, int r, std::vector<MxPoint>& pts)
{
    MxPoint rightPt = getCircleTurningPt(pc, r, CIRCLE_POS_RIGHT);
    MxPoint topPt = getCircleTurningPt(pc, r, CIRCLE_POS_TOP);
    MxPoint leftPt = getCircleTurningPt(pc, r, CIRCLE_POS_LEFT);
    MxPoint botPt = getCircleTurningPt(pc, r, CIRCLE_POS_BOT);

    pts.clear();
    pts.push_back(rightPt);
    pts.push_back(topPt);
    pts.push_back(leftPt);
    pts.push_back(botPt);
}

QVector<MPoint> BaseGeoUtil::arcToPoints(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, double anglePerStep, bool samePtAsFullCircle, bool lessThanStepAngAsFullCircle)
{
    auto pointStdVec = arcToPointsStd(pcx, pcy, r, startAng, endAng, ccw, anglePerStep, samePtAsFullCircle, lessThanStepAngAsFullCircle);
    return QVector<MPoint>::fromStdVector(pointStdVec);
}

// if ps == pe, consider it as full circle
QVector<MPoint> BaseGeoUtil::arcToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep, bool samePtAsFullCircle, bool lessThanStepAngAsFullCircle)
{
    QVector<MPoint> pts;

    double startAngle = 0;
    double endAngle = 0;

    // circle
    int tolCoord = g_base_tol_5;
    bool bSame = samePoint(ps, pe, tolCoord);
    if (samePtAsFullCircle && bSame)
    {
        startAngle = calcPtToPtAngle(ps, pc);
        endAngle = startAngle + PI * 2;
    }
    // normal arc
    else
    {
        if (bSame)
        {
            pts.push_back(ps);
            pts.push_back(pe);
            return pts;
        }

        startAngle = calcPtToPtAngle(ps, pc);
        endAngle = calcPtToPtAngle(pe, pc);
    }

    double r = ptToPtDist(ps, pc);
    auto pointStdVec = arcToPoints(pc.x(), pc.y(), r, startAngle, endAngle, ccw, anglePerStep, samePtAsFullCircle, lessThanStepAngAsFullCircle);

    //auto pts = QVector<QPoint>::fromStdVector(pointStdVec);
    for (auto& p : pointStdVec)
    {
        pts.append(p);
    }

    if (pts.size() >= 2)
    {
        pts[0] = ps;

        double dist = ptToPtDist(pe, pc);

        constexpr int tol_20 = (int)(DATA_UNIT * 0.02);
        if (abs(dist - r) < tol_20)
        {
            pts[pts.size() - 1] = pe;
        }
    }

    return pts;
}

std::vector<MPoint> BaseGeoUtil::circleToPoints(int pcx, int pcy, int r, double startAng, bool ccw, double anglePerStep)
{
    std::vector<MPoint> points;

    int nStep = abs(BASE_GEO_PI * 2) / anglePerStep;

    double currentAngle = 0;

    bool angleSignPositive = false;
    if (ccw)
    {
        angleSignPositive = true;
    }

    for (int i = 0; i < nStep + 1; i++)
    {
        if (angleSignPositive)
        {
            currentAngle = startAng + i * anglePerStep;
        }
        else
        {
            currentAngle = startAng - i * anglePerStep;
        }

        MxPoint pt = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, currentAngle);
        points.push_back(pt);
    }

    MxPoint pe = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, startAng);
    points.push_back(pe);

    return points;
}

QVector<MPoint> BaseGeoUtil::circleToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep)
{
    double startAngle = 0;
    startAngle = calcPtToPtAngle(ps, pc);

    double r = ptToPtDist(ps, pc);
    auto pointStdVec = circleToPoints(pc.x(), pc.y(), r, startAngle, ccw, anglePerStep);

    QVector<MPoint> qVec;
    for (auto p : pointStdVec)
    {
        qVec.push_back(p);
    }

    return qVec;
}

CRectEx BaseGeoUtil::CalcRect(const ElementArc* const pArc)
{
    CRectEx rect{};

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    return CalcRect(ps, pe, pc, r, ccw);
}

// 该角度的点相对于原点，x值是否大于零
int BaseGeoUtil::getXSign(double angle)
{
    angle = adjustAngleInTwoPi(angle);

    double tol = 1e-6;
    if (abs(angle - BASE_GEO_PI / 2) < tol || abs(angle - BASE_GEO_PI * 3 / 2) < tol)
    {
        return 0;
    }

    if (angle >= 0 && angle < BASE_GEO_PI * 2)
    {
        if (angle >= 0 && angle < BASE_GEO_PI / 2)
        {
            return 1;
        }

        if (angle > BASE_GEO_PI * 3 / 2 && angle <= 2 * BASE_GEO_PI)
        {
            return 1;
        }
    }

    if (abs(angle - BASE_GEO_PI * 2) < tol)
    {
        return 1;
    }

    return -1;
}

// 该角度的点相对于原点，y值是否大于零
int BaseGeoUtil::getYSign(double angle)
{
    angle = adjustAngleInTwoPi(angle);

    double tol = 1e-6;
    if (abs(angle - BASE_GEO_PI) < tol || abs(angle - 2 * BASE_GEO_PI) < tol)
    {
        return 0;
    }

    if (angle >= 0 && angle <= BASE_GEO_PI * 2)
    {
        if (angle >= 0 && angle < BASE_GEO_PI)
        {
            return 1;
        }
    }

    return -1;
}

double BaseGeoUtil::adjustAngleInTwoPi(double angle)
{
    if (angle < 0)
    {
        angle += BASE_GEO_PI * 2;
    }
    else if (angle > BASE_GEO_PI * 2)
    {
        angle -= BASE_GEO_PI * 2;
    }
    return angle;
}

CRectEx BaseGeoUtil::CalcRect(MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool ccw)
{
    CRectEx rect;

    if (samePoint(arcPS, arcPE) && !samePoint(arcPS, pc))
    {
        int pcx = pc.x();
        int pcy = pc.y();

        rect.Xmin = pcx - r;
        rect.Xmax = pcx + r;

        rect.Ymin = pcy - r;
        rect.Ymax = pcy + r;

        return rect;
    }

    std::vector<MxPoint> pts;
    BaseGeoUtil::getCircleTurningPts(pc, r, pts);

    std::vector<int> xValues{ arcPS.x(), arcPE.x() };
    std::vector<int> yValues{ arcPS.y(), arcPE.y() };

    for (int i = 0; i < pts.size(); i++)
    {
        auto& pt = pts[i];
        if (BaseGeoUtil::isPtOnArcSimple(pt, arcPS, arcPE, pc, r, ccw))
        {
            xValues.push_back(pt.x());
            yValues.push_back(pt.y());
        }
    }

    auto xBound = std::minmax_element(begin(xValues), end(xValues));
    rect.Xmin = *(xBound.first);
    rect.Xmax = *(xBound.second);

    auto yBound = std::minmax_element(begin(yValues), end(yValues));
    rect.Ymin = *(yBound.first);
    rect.Ymax = *(yBound.second);

    return rect;
}

CRectEx BaseGeoUtil::CalcRectCCWR(MxPoint arcPS, MxPoint arcMidPt, MxPoint arcPE, MxPoint pc, int& r, bool& ccw)
{
    CRectEx rect;

    GeoDoublePoint dPS{ double(arcPS.x()), double(arcPS.y()) };
    GeoDoublePoint dPE{ double(arcPE.x()), double(arcPE.y()) };
    GeoDoublePoint dMid{ double(arcMidPt.x()), double(arcMidPt.y()) };
    GeoDoublePoint dPC{ double(pc.x()), double(pc.y()) };

    double localR = 0;
    ccw = calcCCWAndRadius(dPS, dPE, dMid, dPC, localR);
    r = localR;

    return CalcRect(arcPS, arcPE, pc, r, ccw);
}

bool BaseGeoUtil::adjustPtByR(MxPoint pt, MxPoint pc, int r, MxPoint& newPt)
{
    MxPoint dir{ pt.x() - pc.x(), pt.y() - pc.y() };
    newPt = extendPt(pc, dir, r);

    return true;
}

bool BaseGeoUtil::calcArcMidPtAndR(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& midPt, int& r)
{
    int mxPtTol = g_base_tol_2;

    GeoDoublePoint inputCenter{ double(pc.x()), double(pc.y()) };
    GeoDoublePoint inputStart{ double(ps.x()), double(ps.y()) };
    GeoDoublePoint inputEnd{ double(pe.x()), double(pe.y()) };
    double inputR = std::sqrt(std::pow(inputStart.x - inputCenter.x, 2) + std::pow(inputStart.y - inputCenter.y, 2));
    r = (int)inputR;

    GeoDoublePoint stringMidPt{ (inputStart.x + inputEnd.x) / 2, (inputStart.y + inputEnd.y) / 2 };

    // half circle
    if (abs(stringMidPt.x - inputCenter.x) < mxPtTol && abs(stringMidPt.y - inputCenter.y) < mxPtTol)
    {
        GeoDoublePoint pcToStartVec{ inputStart.x - inputCenter.x, inputStart.y - inputCenter.y };
        auto rotatedVec = ccw ? rotate90CCW(pcToStartVec) : rotate90CW(pcToStartVec);

        midPt.setX(inputCenter.x + rotatedVec.x);
        midPt.setY(inputCenter.y + rotatedVec.y);

        return true;
    }

    GeoDoublePoint vector{ stringMidPt.x - inputCenter.x, stringMidPt.y - inputCenter.y };
    GeoDoublePoint normVec = normalize(vector);
    GeoDoublePoint scaledVec = scale(normVec, inputR);
    GeoDoublePoint inputMid{ inputCenter.x + scaledVec.x, inputCenter.y + scaledVec.y };
    GeoDoublePoint startToMidVec{ inputMid.x - inputStart.x, inputMid.y - inputStart.y };
    GeoDoublePoint midToEndVec{ inputEnd.x - inputMid.x, inputEnd.y - inputMid.y };
    double val = crossProduct(startToMidVec, midToEndVec);

    if ((ccw && val < 0) || (!ccw && val > 0))
    {
        scaledVec.x *= -1;
        scaledVec.y *= -1;
    }

    midPt.setX(inputCenter.x + scaledVec.x);
    midPt.setY(inputCenter.y + scaledVec.y);

    return true;
}

bool BaseGeoUtil::calcArcPCPM(MxPoint ps, MxPoint pe, bool ccw, int r, MxPoint& pc, MxPoint& pm)
{
    GeoDoublePoint stringMidPt{ (ps.x() * 1.0 + pe.x()) / 2, (ps.y() * 1.0 + pe.y()) / 2 };
    GeoDoublePoint vectorToPE{ pe.x() * 1.0 - stringMidPt.x , pe.y() * 1.0 - stringMidPt.y };
    GeoDoublePoint normVecToPE = normalize(vectorToPE);
    GeoDoublePoint normVecStringMidPtToPC = ccw ? rotate90CCW(normVecToPE) : rotate90CW(normVecToPE);
    GeoDoublePoint normVecStringMidPtToPM{ -normVecStringMidPtToPC.x, -normVecStringMidPtToPC.y };

    MxPoint stringMid{ (int)stringMidPt.x, (int)stringMidPt.y };
    double halfStringLen = ptToPtDist(ps, stringMid);
    double distMidToPC = sqrt(1.0 * r * r - halfStringLen * halfStringLen);

    pc.setX(stringMid.x() + normVecStringMidPtToPC.x * distMidToPC);
    pc.setY(stringMid.y() + normVecStringMidPtToPC.y * distMidToPC);

    pm.setX(pc.x() + normVecStringMidPtToPM.x * r);
    pm.setY(pc.y() + normVecStringMidPtToPM.y * r);

    return true;
}

void BaseGeoUtil::rotateOldStyle(double rx0, double ry0, double dcx, double dcy, double angle, double& rx1, double& ry1)
{
    rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
    ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
}

bool BaseGeoUtil::generateRegularPolygon(MPoint center, MPoint vertex, int nEdge, std::vector<MPoint>& points)
{
    if (nEdge <= 2)
    {
        return false;
    }

    if (BaseGeoUtil::samePoint(center, vertex))
    {
        return false;
    }

    points.clear();

    double span = BASE_GEO_PI * 2 / nEdge;
    for (int i = 0; i < nEdge; i++)
    {
        MxPoint pt = rotateCCW(vertex, center, i * span);
        points.push_back(pt);
    }
    points.push_back(points[0]);

    return true;
}

bool BaseGeoUtil::isOnEllipseArc(MxPoint pt, ElementEllipse* pEllipseArc, MxPoint& nearestPt, int& nearestSubArcId, double tol)
{
    int x = pt.x();
    int y = pt.y();
    CRectEx ptRect;
    int span = (int)tol;
    ptRect.Xmin = x - span;
    ptRect.Xmax = x + span;
    ptRect.Ymin = y - span;
    ptRect.Ymax = y + span;

    CRectEx tmpRect;
    std::vector<ElementBase*> relatedEdges;
    std::vector<int> relatedIds;

    QList<ElementBase*> arcs = pEllipseArc->getArcList();
    for (int i = 0; i < arcs.size(); i++)
    {
        auto pEdge = arcs[i];
        auto rect = pEdge->CalcRect();
        if (rect.IntersectRect(ptRect, tmpRect))
        {
            relatedEdges.push_back(pEdge);
            relatedIds.push_back(i);
        }
    }

    if (relatedEdges.size() == 0)
    {
        return false;
    }

    int nearestEdgeIndex;
    int nearestPolyPointIndex;
    bool ok = calcNearestPtOnElements(pt, relatedEdges, nearestEdgeIndex, nearestPolyPointIndex, nearestPt);
    nearestSubArcId = relatedIds[nearestEdgeIndex];

    return ok;
}

bool BaseGeoUtil::isCircle(ElementBase* pEle)
{
    return pEle && pEle->getElementType() == ELEMENT_CIRCLE;
}

bool BaseGeoUtil::isArc(ElementBase* pEle)
{
    return pEle && pEle->getElementType() == ELEMENT_ARC;
}

bool BaseGeoUtil::isPolylineLoose(ElementBase* pEle)
{
    if (pEle->getElementType() != ELEMENT_POLYLINE)
    {
        return false;
    }

    ElementPolyline* pPolyline = dynamic_cast<ElementPolyline*>(pEle);

    if (pPolyline)
    {
        return true;
    }

    return false;
}

bool BaseGeoUtil::calcNearestPtOnElements(MxPoint pt, std::vector<ElementBase*>& eles, int& nearestEdgeIndex, int& nearestPolyPointIndex, MxPoint& nearestPt)
{
    nearestEdgeIndex = -1;
    nearestPolyPointIndex = -1;

    int s = eles.size();
    if (s == 0)
    {
        return false;
    }

    if (s == 1 && isCircle(eles[0]))
    {
        auto pEle = eles[0];
        ElementCircle* pCircle = dynamic_cast<ElementCircle*>(pEle);
        auto pc = pCircle->getCenter();
        if (pCircle)
        {
            MxPoint interPt1;
            MxPoint interPt2;
            EdgeRel rel = calcLineCircleRel(pt, pc, pCircle, interPt1, interPt2);
            double dist1 = ptToPtDist(pt, interPt1);
            double dist2 = ptToPtDist(pt, interPt2);

            nearestPt = dist1 < dist2 ? interPt1 : interPt2;
            nearestEdgeIndex = 0;
        }
    }

    int nTry = -1;

    double minDist = -1;
    MxPoint localNearestPt;
    int localNearestEdgeIndex = -1;
    int localNearestPolyPointIndex = -1;

    for (int i = 0; i < s; i++)
    {
        ElementBase* pEle = eles[i];
        nTry++;

        if (isPolylineLoose(pEle))
        {
            ElementPolyline* pPolyline = dynamic_cast<ElementPolyline*>(pEle);
            if (!pPolyline)
            {
                continue;
            }

            double tmpDist = -1;
            MxPoint tmpNearestPt;
            int tmpNearestPolyPointIndex = -1;
            bool ok = calcNearestPtOnPolyline(pt, pPolyline, tmpNearestPolyPointIndex, tmpNearestPt, tmpDist);
            if (!ok)
            {
                continue;
            }

            if (nTry == 0 || tmpDist < minDist)
            {
                minDist = tmpDist;
                localNearestPt = tmpNearestPt;
                localNearestEdgeIndex = i;
                localNearestPolyPointIndex = tmpNearestPolyPointIndex;
            }

            continue;
        }

        if (isArc(pEle))
        {
            ElementArc* pArc = dynamic_cast<ElementArc*>(pEle);
            if (!pArc)
            {
                continue;
            }

            auto pm = pArc->getMiddle();
            auto pc = pArc->getCenter();
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            int r = pArc->getRadius();
            bool ccw = pArc->getCCW();

            double tmpDist = -1;
            MxPoint tmpNearestPt;
            bool ok = calcNearestPtOnArc(pt, ps, pe, pc, r, ccw, tmpNearestPt, tmpDist);
            if (!ok)
            {
                continue;
            }

            if (nTry == 0 || tmpDist < minDist)
            {
                minDist = tmpDist;
                localNearestPt = tmpNearestPt;
                localNearestEdgeIndex = i;
            }

            continue;
        }
    }

    if (minDist >= 0)
    {
        nearestPt = localNearestPt;
        nearestEdgeIndex = localNearestEdgeIndex;
        nearestPolyPointIndex = localNearestPolyPointIndex;

        return true;
    }

    return false;
}

EdgeRel BaseGeoUtil::calcLineCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1, MxPoint& interPt2)
{
    // case 1. pc to seg dist > r : no intersection
    int tol = g_base_tol_10;
    MxPoint foot;
    double perpDist = -1;
    bool ok = calcFootOnLine(pc, segPS, segPE, foot, perpDist);
    if (!ok || perpDist > r + tol)
    {
        return  EdgeRel::EDGE_REL_DISJOINT;
    }

    double halfStringLen = sqrt(1.0 * r * r - perpDist * perpDist);
    MxPoint stringVector{ segPE.x() - segPS.x(), segPE.y() - segPS.y() };
    double vectorLen = sqrt((double)stringVector.x() * stringVector.x() + (double)(stringVector.y()) * stringVector.y());
    GeoDoublePoint unitVector{ (stringVector.x() / vectorLen), (stringVector.y() / vectorLen) };
    auto pt1 = MxPoint{ (int)(foot.x() + unitVector.x * halfStringLen), (int)(foot.y() + unitVector.y * halfStringLen) };
    auto pt2 = MxPoint{ (int)(foot.x() - unitVector.x * halfStringLen), (int)(foot.y() - unitVector.y * halfStringLen) };

    interPt1 = pt1;
    interPt2 = pt2;

    if (abs(perpDist - r) < tol)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }
    else
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }
}

EdgeRel BaseGeoUtil::calcLineCircleRel(MxPoint segPS, MxPoint segPE, ElementCircle* pCircle, MxPoint& interPt1, MxPoint& interPt2)
{
    return calcLineCircleRel(segPS, segPE, pCircle->getCenter(), pCircle->getRadius(), interPt1, interPt2);
}

GeoDoublePoint BaseGeoUtil::normalize(const GeoDoublePoint vector)
{
    double deltaX = vector.x;
    double deltaY = vector.y;
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return GeoDoublePoint{ vector.x / len, vector.y / len };
}
bool BaseGeoUtil::calcCCWAndRadius(GeoDoublePoint ps, GeoDoublePoint pe, GeoDoublePoint mid, GeoDoublePoint pc, double& r)
{
    r = std::sqrt(std::pow(ps.x - pc.x, 2) + std::pow(ps.y - pc.y, 2));

    GeoDoublePoint stringMidPt{ (ps.x + pe.x) / 2, (ps.y + pe.y) / 2 };
    GeoDoublePoint vector{ stringMidPt.x - pc.x, stringMidPt.y - pc.y };
    GeoDoublePoint normVec = normalize(vector);
    GeoDoublePoint scaledVec = scale(normVec, r);
    GeoDoublePoint startToMidVec{ mid.x - ps.x, mid.y - ps.y };
    GeoDoublePoint midToEndVec{ pe.x - mid.x, pe.y - mid.y };

    double val = crossProduct(startToMidVec, midToEndVec);
    return val >= 0;
}
GeoDoublePoint BaseGeoUtil::scale(const GeoDoublePoint vector, double s)
{
    return GeoDoublePoint{ vector.x * s, vector.y * s };
}

// 计算叉积
double BaseGeoUtil::crossProduct(GeoDoublePoint p1, GeoDoublePoint p2)
{
    auto result = p1.x * p2.y - p2.x * p1.y;
    return result;
}

bool BaseGeoUtil::isPtOnArcSimple(MxPoint pt, MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool bCCW)
{
    PtToPtRel relPSToPC = calcRegion(arcPS, pc);
    PtToPtRel relPEToPC = calcRegion(arcPE, pc);
    PtToPtRel relPTToPC = calcRegion(pt, pc);

    double x = pt.x();
    double y = pt.y();
    double x1 = arcPS.x();
    double y1 = arcPS.y();
    double x2 = arcPE.x();
    double y2 = arcPE.y();
    double pcx = pc.x();
    double pcy = pc.y();
    double minX = std::min(x1, x2);
    double minY = std::min(y1, y2);
    double maxX = std::max(x1, x2);
    double maxY = std::max(y1, y2);

    constexpr int g_tol_3 = static_cast<int>((DATA_UNIT * 0.003));
    constexpr int g_tol_2 = static_cast<int>((DATA_UNIT * 0.002));

    double tolCoordinate = g_tol_2;

    int tol = g_tol_3;

    // special case : pt on arc start or end
    if (samePoint(arcPS, pt, tol) || samePoint(arcPE, pt, tol))
    {
        return true;
    }

    if (abs(x1 - x2) < tol && abs(x1 - pcx) < tol)
    {
        if ((bCCW && y1 < y2) || (!bCCW && y1 > y2))
        {
            return x >= pcx && x <= pcx + r;
        }
        return x <= pcx && x >= pcx - r;
    }
    if (abs(y1 - y2) < tol && abs(y1 - pcy) < tol)
    {
        if ((bCCW && x1 < x2) || (!bCCW && x1 > x2))
        {
            return y >= pcy - r && y <= pcy;
        }
        return y <= pcy + r && y >= pcy;
    }

    // case 1 : same region
    if ((relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_1) ||
        (relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_2) ||
        (relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_3) ||
        (relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_4))
    {
        bool bBetween = isBetween(x, y, minX, minY, maxX, maxY);
        bool bMinorArc = false;

        if (relPSToPC == PT_PT_REL_REGION_1 || relPSToPC == PT_PT_REL_REGION_2)
        {
            if (bCCW && x1 > x2)
            {
                bMinorArc = true;
            }
            else if (!bCCW && x1 < x2)
            {
                bMinorArc = true;
            }
        }
        else if (relPSToPC == PT_PT_REL_REGION_3 || relPSToPC == PT_PT_REL_REGION_4)
        {
            if (bCCW && x1 < x2)
            {
                bMinorArc = true;
            }
            else if (!bCCW && x1 > x2)
            {
                bMinorArc = true;
            }
        }

        if (bMinorArc)
        {
            return bBetween;
        }
        return !bBetween;
    }

    // case 2: 2.1.1 continuous regions. 1~2, 3~4 (minor arc)
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_2) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_4) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_1) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_3))
    {
        if ((bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_2) ||
            (!bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_1))
        {
            if (y < pcy || y < std::min(y1, y2))
            {
                return false;
            }
        }

        if ((bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_4) ||
            (!bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_3))
        {
            if (y > pcy || y > std::max(y1, y2))
            {
                return false;
            }
        }

        return isBetween(x, x1, x2);
    }

    // case 2: 2.1.2 continuous regions. 1~2, 3~4 (major arc)
    if ((!bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_2) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_4) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_1) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_3))
    {
        if ((!bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_2) ||
            (bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_1))
        {
            if (y <= pcy)
            {
                return true;
            }

            return !isBetween(x, x1, x2);
        }

        if ((!bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_4) ||
            (bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_3))
        {
            if (y >= pcy)
            {
                return true;
            }

            return !isBetween(x, x1, x2);
        }
    }

    // case 2: 2.2.1 continuous regions. 2~3, 1~4  (minor arc)
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_3) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_1) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_2) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_4))
    {
        if (y >= minY && y <= maxY)
        {
            // in case : from PT_PT_REL_POSITIVE_Y to PT_PT_REL_NEGTIVE_Y
            if ((bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_3) ||
                (!bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_2))
            {
                double leftX = pcx - r;
                if (x >= leftX && x <= std::max(x1, x2) + tolCoordinate)
                {
                    return true;
                }
            }

            if ((bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_1) ||
                (!bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_4))
            {
                // rabit #415
                double rightX = pcx + r;
                if (x >= std::min(x1, x2) - tolCoordinate && x <= rightX)
                {
                    return true;
                }
            }

            return false;
        }
        return false;
    }

    // case 2: 2.2.2 continuous regions. 2~3, 1~4  (major arc)
    if ((!bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_3) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_1) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_2) ||
        (bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_4))
    {
        if ((!bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_3) ||
            (bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_2))
        {
            if (x >= pcx)
            {
                return true;
            }

            return !isBetween(y, y1, y2);
        }

        if ((!bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_1) ||
            (bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_4))
        {
            if (x <= pcx)
            {
                return true;
            }

            return !isBetween(y, y1, y2);
        }
    }

    // case 3: 3.1 non-continous regions 2~4 via region 1
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_2) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_4))
    {
        if (relPTToPC == PT_PT_REL_REGION_1)
        {
            return true;
        }

        if (relPTToPC == PT_PT_REL_REGION_2)
        {
            if ((!bCCW && isBetween(x, x1, pcx)) || (bCCW && isBetween(x, x2, pcx)))
            {
                return true;
            }
        }

        if (relPTToPC == PT_PT_REL_REGION_4)
        {
            double rightX = pcx + r;
            if ((bCCW && isBetween(x, x1, rightX)) || (!bCCW && isBetween(x, x2, rightX)))
            {
                return true;
            }
        }

        return false;
    }

    // case 3: 3.2 non-continous regions 1~3 via region 2
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_3) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_1))
    {
        if (relPTToPC == PT_PT_REL_REGION_2)
        {
            return true;
        }

        double localMaxY = pcy + r;
        double botY = std::min(y1, y2);

        if (isBetween(y, botY, localMaxY))
        {
            if (relPTToPC == PT_PT_REL_REGION_1)
            {
                if ((!bCCW && isBetween(x, x2, pcx)) || (bCCW && isBetween(x, x1, pcx)))
                {
                    return true;
                }
            }
        }

        if (relPTToPC == PT_PT_REL_REGION_3)
        {
            double leftX = pcx - r;
            if ((bCCW && isBetween(x, x2, leftX)) || (!bCCW && isBetween(x, x1, leftX)))
            {
                return true;
            }
        }

        return false;
    }

    // case 3: 3.3 non-continous regions 2~4 via region 3
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_2 && relPEToPC == PT_PT_REL_REGION_4) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_4 && relPEToPC == PT_PT_REL_REGION_2))
    {
        if (relPTToPC == PT_PT_REL_REGION_3)
        {
            return true;
        }

        if (relPTToPC == PT_PT_REL_REGION_2)
        {
            double leftX = pcx - r;
            double localMaxY = std::max(y1, y2);
            double botY = pcy - r;

            if (isBetween(y, botY, localMaxY))
            {
                if ((bCCW && isBetween(x, x2, leftX)) ||
                    (!bCCW && isBetween(x, x1, leftX)))
                {
                    return true;
                }
            }
        }

        if (relPTToPC == PT_PT_REL_REGION_4)
        {
            if ((!bCCW && isBetween(x, x1, pcx)) || (bCCW && isBetween(x, x2, pcx)))
            {
                return true;
            }
        }

        return false;
    }

    // case 3: 3.4 non-continous regions 2~4 via region 4
    if ((bCCW && relPSToPC == PT_PT_REL_REGION_3 && relPEToPC == PT_PT_REL_REGION_1) ||
        (!bCCW && relPSToPC == PT_PT_REL_REGION_1 && relPEToPC == PT_PT_REL_REGION_3))
    {
        if (relPTToPC == PT_PT_REL_REGION_4)
        {
            return true;
        }

        if (relPTToPC == PT_PT_REL_REGION_3)
        {
            if ((!bCCW && isBetween(x, x2, pcx)) || (bCCW && isBetween(x, x1, pcx)))
            {
                return true;
            }
        }

        if (relPTToPC == PT_PT_REL_REGION_1)
        {
            double rightX = pcx + r;
            if ((bCCW && isBetween(x, x2, rightX)) || (!bCCW && isBetween(x, x1, rightX)))
            {
                return true;
            }
        }

        return false;
    }

    return false;
}

MxPoint BaseGeoUtil::calcPtOnArc(int pcx, int pcy, int r, double angle)
{
    int x_out, y_out;
    int xSign = getXSign(angle);
    int ySign = getYSign(angle);

    x_out = int(pcx + xSign * r * abs(cos(angle)));
    y_out = int(pcy + ySign * r * abs(sin(angle)));

    MxPoint pt = MxPoint(x_out, y_out);
    return pt;
}

bool BaseGeoUtil::calcNearestPtOnPolyline(MxPoint pt, ElementPolyline* pPolyline, int& nearestPolyPointIndex, MxPoint& nearestPt, double& dist)
{
    int s = pPolyline->GetPtListCount();

    int nTry = 0;
    double localMinDist = -1;
    MxPoint localNearestPt;
    int localId;

    for (int i = 0; i < s; i++)
    {
        double tmpDist = -1;
        MxPoint tmpNearestPt;
        MxPoint p1 = pPolyline->GetPtListNode(i);
        MxPoint p2 = pPolyline->GetPtListNode((i + 1) % s);

        bool ok = calcNearestPtOnSeg(pt, p1, p2, tmpNearestPt, tmpDist);
        if (!ok)
        {
            continue;
        }

        if (tmpDist < localMinDist || nTry == 0)
        {
            localId = i;
            localMinDist = tmpDist;
            localNearestPt = tmpNearestPt;
        }
        nTry++;
    }

    if (localMinDist > 0)
    {
        dist = localMinDist;
        nearestPt = localNearestPt;
        nearestPolyPointIndex = localId;

        return true;
    }

    return false;
}

bool BaseGeoUtil::NearestPtOnPolyline(MxPoint pt, QVector<MPoint> listPoint, int& nearestPolyPointIndex, MxPoint& nearestPt, double& dist)
{
    int s = listPoint.size();

    int nTry = 0;
    double localMinDist = -1;
    MxPoint localNearestPt;
    int localId;

    for (int i = 0; i < s; i++)
    {
        double tmpDist = -1;
        MxPoint tmpNearestPt;
        MxPoint p1 = listPoint[i];
        MxPoint p2 = listPoint[(i + 1) % s];

        bool ok = calcNearestPtOnSeg(pt, p1, p2, tmpNearestPt, tmpDist);
        if (!ok)
        {
            continue;
        }

        if (tmpDist < localMinDist || nTry == 0)
        {
            localId = i;
            localMinDist = tmpDist;
            localNearestPt = tmpNearestPt;
        }
        nTry++;
    }

    if (localMinDist > 0)
    {
        dist = localMinDist;
        nearestPt = localNearestPt;
        nearestPolyPointIndex = localId;

        return true;
    }

    return false;
}

bool BaseGeoUtil::calcNearestPtOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist)
{
    MxPoint foot;
    double localDist = 0;
    MxPoint localNearestPt;
    bool ok = calcFootOnSeg(pt, segPS, segPE, localNearestPt, localDist);
    if (ok)
    {
        nearestPt = localNearestPt;
        dist = localDist;
        return true;
    }

    double d1 = ptToPtDist(pt, segPS);
    double d2 = ptToPtDist(pt, segPE);

    nearestPt = d1 < d2 ? segPS : segPE;
    dist = std::min(d1, d2);

    return true;
}

std::vector<MPoint> BaseGeoUtil::toPoints(Curve* pCurve, int tol)
{
    std::vector<MPoint> results;

    int s = (int)pCurve->GetEleListCount();
    if (s == 0)
    {
        return results;
    }

    for (int i = 0; i < s; i++)
    {
        auto pEle = pCurve->GetEleListNode(i);

        if (pEle->getElementType() == ELEMENT_POLYLINE)
        {
            ElementPolyline* pPolyline = dynamic_cast<ElementPolyline*>(pEle);

            if (pPolyline)
            {
                auto ptsQVec = pPolyline->GetPts();
                auto pts = ptsQVec.toStdVector();

                results.insert(results.end(), std::make_move_iterator(pts.begin()), std::make_move_iterator(pts.end()));
            }
        }

        else if (pEle->getElementType() == ELEMENT_ARC)
        {
            ElementArc* pArc = dynamic_cast<ElementArc*>(pEle);
            if (!pArc)
            {
                return results;
            }

            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            auto pc = pArc->getCenter();
            int r = pArc->getRadius();
            bool ccw = pArc->getCCW();

            auto pts = arcToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), pe.x(), pe.y(), ccw, tol);
            results.insert(results.end(), std::make_move_iterator(pts.begin()), std::make_move_iterator(pts.end()));
        }

        else if (pEle->getElementType() == ELEMENT_CIRCLE)
        {
            ElementCircle* pCircle = dynamic_cast<ElementCircle*>(pEle);
            if (!pCircle)
            {
                return results;
            }

            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();
            bool ccw = pCircle->getCCW();
            auto ps = pCircle->getStart();

            auto pts = circleToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), ccw, tol);
            results.insert(results.end(), std::make_move_iterator(pts.begin()), std::make_move_iterator(pts.end()));
        }
    }

    return results;
}

std::vector<std::vector<MPoint>> BaseGeoUtil::toPoints(CPiece* pPiece, int tol)
{
    std::vector<std::vector<MPoint>> results;

    for (int i = 0; i < pPiece->m_CurveList.size(); i++)
    {
        auto pDraw = pPiece->m_CurveList[i];
        Curve* pCurve = dynamic_cast<Curve*>(pDraw);
        if (pCurve)
        {
            auto oneCurvePts = toPoints(pCurve, tol);
            results.push_back(std::move(oneCurvePts));
        }
    }

    return results;
}

std::vector<std::vector<std::vector<MPoint> > > BaseGeoUtil::toPoints(CDraw* pDraw, int tol)
{
    std::vector<std::vector<std::vector<MPoint>>> results;

    if (DRAWTYPE_GROUP == pDraw->getDrawType())
    {
        CGroup* pGroup = dynamic_cast<CGroup*>(pDraw);
        if (pGroup)
        {
            auto items = pGroup->getGroupList();
            for (auto pDrawing : items)
            {
                if (DRAWTYPE_GROUP == pDrawing->getDrawType())
                {
                    continue;// TODO
                }

                if (DRAWTYPE_CURVE == pDrawing->getDrawType())
                {
                    Curve* pCurve = dynamic_cast<Curve*>(pDrawing);
                    if (pCurve)
                    {
                        std::vector<MPoint> pts = BaseGeoUtil::toPoints(pCurve);
                        results.push_back({ pts });
                    }
                }
                else if (DRAWTYPE_PIECE == pDrawing->getDrawType())
                {
                    CPiece* pPiece = dynamic_cast<CPiece*>(pDrawing);
                    if (pPiece)
                    {
                        std::vector<std::vector<MPoint>> ptMatrix = BaseGeoUtil::toPoints(pPiece);
                        results.push_back(ptMatrix);
                    }
                }
            }
        }
    }
    else if (DRAWTYPE_CURVE == pDraw->getDrawType())
    {
        Curve* pCurve = dynamic_cast<Curve*>(pDraw);
        if (pCurve)
        {
            std::vector<MPoint> pts = BaseGeoUtil::toPoints(pCurve);
            results.push_back({ pts });
        }
    }
    else if (DRAWTYPE_PIECE == pDraw->getDrawType())
    {
        CPiece* pPiece = dynamic_cast<CPiece*>(pDraw);
        if (pPiece)
        {
            std::vector<std::vector<MPoint>> ptMatrix = BaseGeoUtil::toPoints(pPiece);
            results.push_back(ptMatrix);
        }
    }

    return results;
}

std::vector<MPoint> BaseGeoUtil::arcToPointsStd(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, double anglePerStep, bool samePtAsFullCircle, bool lessThanStepAngAsFullCircle)
{
    std::vector<MPoint> points;

    double delta = abs(startAng - endAng);
    double angleTolFullCircle = 0.01;
    double deltaAngle = abs(startAng - endAng);
    double localTol = 1e-6;

    bool isFullCircle = false;
    if (samePtAsFullCircle || lessThanStepAngAsFullCircle)
    {
        isFullCircle = deltaAngle < localTol || abs(deltaAngle - M_PI * 2) < localTol;
    }

    int nStep = 0;
    double spanAngle = calcAngleSpan(startAng, endAng, ccw);
    nStep = abs(spanAngle) / anglePerStep;

    if (!isFullCircle && lessThanStepAngAsFullCircle && abs(deltaAngle) < anglePerStep)
    {
        isFullCircle = true;
        nStep = 0;
    }

    if (nStep == 0)
    {
        MxPoint ps = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, startAng);
        MxPoint pe = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, endAng);

        if (samePtAsFullCircle && samePoint(ps, pe))
        {
            nStep = abs(M_PI * 2) / anglePerStep;
        }

        if (nStep == 0)
        {
            points.push_back(ps);
            points.push_back(pe);

            return points;
        }
    }
    else
    {
        bool angleSignPositive = false;
        if (ccw)
        {
            angleSignPositive = true;
        }

        //qDebug() << "angleSign: " << angleSignPositive;

        double currentAngle = 0;
        for (int i = 0; i < nStep + 1; i++)
        {
            if (angleSignPositive)
            {
                currentAngle = startAng + i * anglePerStep;
            }
            else
            {
                currentAngle = startAng - i * anglePerStep;
            }

            MxPoint pt = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, currentAngle);

            points.push_back(pt);
        }

        auto ps = points.front();
        MxPoint pe = BaseGeoUtil::calcPtOnArc(pcx, pcy, r, endAng);
        if (!isFullCircle || !samePoint(ps, pe))
        {
            points.push_back(pe);
        }
    }

    return points;
}

std::vector<MPoint> BaseGeoUtil::arcToPointsByTol(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, int tol)
{
    std::vector<MPoint> results;

    if (tol <= 0)
    {
        return results;
    }

    double anglePerStep = 2 * acos((r * 1.0 - tol) * 1.0 / r);

    results = arcToPointsStd(pcx, pcy, r, startAng, endAng, ccw, anglePerStep);

    return results;
}

std::vector<MPoint> BaseGeoUtil::arcToPointsByTol(int pcx, int pcy, int r, int psx, int psy, int pex, int pey, bool ccw, int tol)
{
    MPoint ps{ psx, psy };
    MPoint pe{ pex, pey };
    MPoint pc{ pcx, pcy };

    double startAng = calcPtToPtAngle(ps, pc);
    double endAng = calcPtToPtAngle(pe, pc);

    auto pts = arcToPointsByTol(pcx, pcy, r, startAng, endAng, ccw, tol);
    if (pts.size() == 2)
    {
        pts.clear();
        pts.push_back(ps);
        pts.push_back(pe);
    }

    return pts;
}

std::vector<MPoint> BaseGeoUtil::circleToPointsByTol(int pcx, int pcy, int r, int psx, int psy, bool ccw, int tol)
{
    MPoint ps{ psx, psy };
    MPoint pc{ pcx, pcy };

    double startAng = calcPtToPtAngle(ps, pc);
    return arcToPointsByTol(pcx, pcy, r, startAng, startAng, ccw, tol);
}

// 判断直线是否相交，如果相交，计算交点
bool BaseGeoUtil::calcLinesInter(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, const MxPoint& p4, MxPoint& pt)
{
    double x1 = p1.x();
    double y1 = p1.y();
    double x2 = p2.x();
    double y2 = p2.y();
    double x3 = p3.x();
    double y3 = p3.y();
    double x4 = p4.x();
    double y4 = p4.y();

    double tol = g_base_tol_10;
    double deltaX1 = abs(x1 - x2);
    double deltaX2 = abs(x3 - x4);
    if (deltaX1 < tol && deltaX2 < tol)
    {
        return false;
    }

    double deltaY1 = abs(y1 - y2);
    double deltaY2 = abs(y3 - y4);
    if (deltaY1 < tol && deltaY2 < tol)
    {
        return false;
    }

    // TODO

    double t = ((x3 - x1) * (y4 - y3) - (y3 - y1) * (x4 - x3)) / ((x2 - x1) * (y4 - y3) - (y2 - y1) * (x4 - x3));
    pt.setX(x1 + t * (x2 - x1));
    pt.setY(y1 + t * (y2 - y1));

    return true;
}

// calc bi sect line of line p1 p2.
// 计算P1，P2两点所形成的的直线的中垂线
bool BaseGeoUtil::calcBiSectLine(const MxPoint& P1, const MxPoint& P2, MxPoint& Q1, MxPoint& Q2)
{
    GeoDoublePoint mid{ (P1.x() + P2.x()) * 1.0 / 2, (P1.y() + P2.y()) * 1.0 / 2 };
    GeoDoublePoint vec{ P2.x() - mid.x, P2.y() - mid.y };

    auto rotated1 = rotate90CCW(vec);
    auto rotated2 = rotate90CW(vec);

    Q1.setX(rotated1.x + mid.x);
    Q1.setY(rotated1.y + mid.y);

    Q2.setX(rotated2.x + mid.x);
    Q2.setY(rotated2.y + mid.y);

    return true;
}

double BaseGeoUtil::tolToArcSpan(double r, double tol)
{
    return 2 * acos(1.0 * (r - tol) / r);
}

std::vector<MxPoint> BaseGeoUtil::arcToPointsStdByTol(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
    double tolPtToArc, bool samePtAsFullCircle)
{
    std::vector<MxPoint> points;

    double anglePerStep = tolToArcSpan(r, tolPtToArc);

    double startAng = calcPtToPtAngle(ps, pc);
    double endAng = calcPtToPtAngle(pe, pc);
    double spanAngle = calcAngleSpan(startAng, endAng, ccw);
    int nStep = abs(spanAngle) / anglePerStep;

    return arcToPointsStdByPiece(pc, r, ps, pe, ccw, nStep, samePtAsFullCircle);
}

std::vector<MxPoint> BaseGeoUtil::arcToPointsStdByPiece(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw, int nPiece,
    bool samePtAsFullCircle)
{
    std::vector<MxPoint> points;

    //bool bCircle = samePoint(ps, pe);

    double startAng = calcPtToPtAngle(ps, pc);
    double endAng = calcPtToPtAngle(pe, pc);

    int pcx = pc.x();
    int pcy = pc.y();

    if (nPiece == 0)
    {
        MxPoint ps0 = calcPtOnArc(pcx, pcy, r, startAng);
        MxPoint pe0 = calcPtOnArc(pcx, pcy, r, endAng);

        points.push_back(ps0);
        points.push_back(pe0);
    }
    else
    {
        //int angleSign = ccw ? 1 : -1;
        double spanAngle = calcAngleSpan(startAng, endAng, ccw, samePtAsFullCircle);
        double anglePerStep = abs(spanAngle) / nPiece;

        points.push_back(ps);

        //double currentAngle = 0;
        for (int i = 1; i < nPiece; i++)
        {
            MxPoint pt;
            if (ccw)
            {
                pt = rotateCCW(ps, pc, i * anglePerStep);
            }
            else
            {
                pt = rotateCW(ps, pc, i * anglePerStep);
            }

            bool bOn = true;
            //if (!bCircle)
            //{
            //    bOn = isPtOnArcSimple(pt, ps, pe, pc, r, ccw);
            //    if (ccw)
            //    {
            //        pt = GeoUtility::rotateCCW(ps, pc, (i - 1) * anglePerStep + anglePerStep / 10);
            //    }
            //    else
            //    {
            //        pt = GeoUtility::rotateCW(ps, pc, (i - 1) * anglePerStep + anglePerStep / 10);
            //    }

            //    bOn = isPtOnArcSimple(pt, ps, pe, pc, r, ccw);
            //}

            if (!bOn)
            {
                points.push_back(pe);
                return points;
            }

            points.push_back(pt);
        }

        bool bSame = false;
        if (!points.empty())
        {
            auto lastPt = points.back();
            bSame = samePoint(lastPt, pe);
        }

        if (!bSame)
        {
            points.push_back(pe);
        }
    }

    return points;
}

std::vector<MxPoint> BaseGeoUtil::arcToPointsStdByTol(ElementArc* pArc, double tolPtToArc, bool samePtAsFullCircle)
{
    std::vector<MPoint> results;

    if (!pArc)
    {
        return results;
    }

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    auto pts = arcToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), pe.x(), pe.y(), ccw, tolPtToArc);
    return pts;
}

void BaseGeoUtil::setColorByTech(QColor& color, unsigned char techType)
{
    switch (techType) {
    case TECH_NONE:
        break;

    case TECH_MOVE:
        break;

    case TECH_FAST_MOVE:
        color = g_clrFastMove;
        break;

    case TECH_OVERCUT:
        color = g_clrOvercut;
        break;

    case TECH_UNDERCUT:
        color = g_clrGapcut;
        break;

    case TECH_RING_CUT:
        color = g_clrRingCut;
        break;

    case TECH_MICRO:
        color = g_clrMicro;
        break;

    case TECH_FLYCUT_OFF:
        color = g_clrFlycutOff;
        break;

    case TECH_LEADIN:
    case TECH_LEADOUT:
        color = g_clrLeaderLine;
        break;

    case TECH_COMPENSATE:
        color = g_clrCompensation;
        break;

    default:
        break;
    }

    return;
}

MxPoint BaseGeoUtil::scaleByCenter(MxPoint pt, MxPoint center, double ratioX, double ratioY)
{
    int x = center.x();
    int y = center.y();
    int deltaX = pt.x() - x;
    int deltaY = pt.y() - y;

    int tx = int(deltaX * ratioX + x);
    int ty = int(deltaY * ratioY + y);

    return MxPoint{tx, ty};
}

