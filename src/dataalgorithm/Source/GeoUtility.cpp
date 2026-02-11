#ifndef GEO_UTIL_H
#define GEO_UTIL_H

#include "GeoUtility.h"

#include <algorithm>
#include <type_traits>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

#include <qlogging.h>
#include <qpoint.h>
#include <qrect.h>
#include <qstring.h>
#include <qvector.h>

#include "DataBasic/BaseGeoUtil.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/CDraw.h"
#include "DataBasic/CLineEx.h"
#include "DataBasic/CPiece.h"
#include "DataBasic/CRectEx.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementPolyline.h"
#include "enhanced_logging.h"

#if __cplusplus >= 202002L
#include <ranges>
using namespace std::ranges;
#endif

#define USE_RANGE_V3 0

#if USE_RANGE_V3
#include "ThirdParty/range-v3/include/range/v3/all.hpp"

//#include "ThirdParty/range-v3/include/range/v3/all.hpp"
//#include "ThirdParty/range-v3/include/range/v3/action.hpp"
//#include "ThirdParty/range-v3/include/range/v3/algorithm.hpp"
//#include "ThirdParty/range-v3/include/range/v3/core.hpp"
//#include "ThirdParty/range-v3/include/range/v3/functional.hpp"
//#include "ThirdParty/range-v3/include/range/v3/iterator.hpp"
//#include "ThirdParty/range-v3/include/range/v3/numeric.hpp"
//#include "ThirdParty/range-v3/include/range/v3/range.hpp"
//#include "ThirdParty/range-v3/include/range/v3/utility.hpp"
//#include "ThirdParty/range-v3/include/range/v3/view.hpp"
#endif

QList<EleBasePtr> vectorToQListWithRange(const std::vector<EleBasePtr>& vec)
{
    QList<EleBasePtr> tlist;
    foreach(auto pBase, vec)
    {
        tlist.append(pBase);
    }
    return tlist;
    //    return QList<EleBasePtr>(vec.begin(), vec.end());
}

double GeoUtility::dotProduct(const GeoDoublePoint& p1, const GeoDoublePoint& p2)
{
    return (p1.x * p2.x + p1.y * p2.y);
}

// 计算点积
double GeoUtility::dotProduct(const MxPoint& p1, const MxPoint& p2)
{
    double factor = 1.0;
    return (factor * p1.x() * p2.x() + factor * p1.y() * p2.y());
}

double GeoUtility::dotProduct(int vec1X, int vec1Y, int vec2X, int vec2Y)
{
    double factor = 1.0;
    return (factor * vec1X * vec2X + factor * vec1Y * vec2Y);
}

// 计算叉积
double GeoUtility::crossProduct(MxPoint& vec1, MxPoint& vec2)
{
    auto result = 1.0 * vec1.x() * vec2.y() - 1.0 * vec2.x() * vec1.y();
    return result;
}

double GeoUtility::crossProduct(MxPoint& pt1, MxPoint& pt2, MxPoint& pt3)
{
    MxPoint vec1{ pt2.x() - pt1.x(), pt2.y() - pt1.y() };
    MxPoint vec2{ pt3.x() - pt2.x(), pt3.y() - pt2.y() };

    return crossProduct(vec1, vec2);
}

double GeoUtility::crossProduct(int x1, int y1, int x2, int y2)
{
    double factor = 1.0;
    return (factor * x1 * y2 - factor * x2 * y1);
}

// calc the distance of point to point
double GeoUtility::ptToPtDist(const MxPoint& Q1, const MxPoint& Q2)
{
    double x1 = Q1.x();
    double y1 = Q1.y();
    double x2 = Q2.x();
    double y2 = Q2.y();

    double dist = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));

    return dist;
}

double GeoUtility::ptToPtDist(const MxPoint& Q1, const MxPoint& Q2, int unit)
{
    if (abs(unit) < g_tol_angle_zero)
    {
        return 0;
    }
	double x1 = 1.0 * Q1.x() / unit;
	double y1 = 1.0 * Q1.y() / unit;
	double x2 = 1.0 * Q2.x() / unit;
	double y2 = 1.0 * Q2.y() / unit;

    double dist = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));

    return dist;
}

double GeoUtility::ptToPtDist(const GeoDoublePoint& p1, const GeoDoublePoint& p2)
{
    double x1 = p1.x;
    double y1 = p1.y;
    double x2 = p2.x;
    double y2 = p2.y;
    double dist = sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
    return dist;
}

// 计算两点x坐标距离与y坐标距离之和
double GeoUtility::ptToPtDistSimple(const MxPoint& p1, const MxPoint& p2)
{
    double deltaX = abs(p1.x() - p2.x());
    double deltaY = abs(p1.y() - p2.y());
    return deltaX + deltaY;
}

bool GeoUtility::calcLinesInter(MxSegPtr pSeg1, MxSegPtr pSeg2, MxPoint& pt)
{
    if (!pSeg1) {
        LOG_ERROR("pSeg1 is null in calcLinesInter");
        return false;
    }
    
    if (!pSeg2) {
        LOG_ERROR("pSeg2 is null in calcLinesInter");
        return false;
    }
    
    if (pSeg1->GetPtListCount() < 2 || pSeg2->GetPtListCount() < 2)
    {
        LOG_WARNING("Segment has less than 2 points in calcLinesInter");
        return false;
    }

    MxPoint p11 = pSeg1->GetPtListNode(0);
    MxPoint p12 = pSeg1->GetPtListNode(1);
    MxPoint p21 = pSeg2->GetPtListNode(0);
    MxPoint p22 = pSeg2->GetPtListNode(1);

    return calcLinesInter(p11, p12, p21, p22, pt);
}

// check whether two segments intersect.
// seg1 :p1, p2.  seg2 :p3, p4.
// 判断直线是否相交，如果相交，计算交点
bool GeoUtility::calcLinesInter(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, const MxPoint& p4, MxPoint& pt)
{
    double x1 = p1.x();
    double y1 = p1.y();
    double x2 = p2.x();
    double y2 = p2.y();
    double x3 = p3.x();
    double y3 = p3.y();
    double x4 = p4.x();
    double y4 = p4.y();

    double tol = g_tol_10;
    double deltaX1 = abs(x1 - x2);
    double deltaX2 = abs(x3 - x4);
    if (deltaX1 < tol && deltaX2 < tol)
    {
        LOG_WARNING("Both lines are vertical in calcLinesInter");
        return false;
    }

    double deltaY1 = abs(y1 - y2);
    double deltaY2 = abs(y3 - y4);
    if (deltaY1 < tol && deltaY2 < tol)
    {
        LOG_WARNING("Both lines are horizontal in calcLinesInter");
        return false;
    }

    // TODO

    double denominator = ((x2 - x1) * (y4 - y3) - (y2 - y1) * (x4 - x3));
    if (abs(denominator) < tol) {
        LOG_WARNING("Lines are parallel in calcLinesInter");
        return false;
    }
    
    double t = ((x3 - x1) * (y4 - y3) - (y3 - y1) * (x4 - x3)) / denominator;
    pt.setX(x1 + t * (x2 - x1));
    pt.setY(y1 + t * (y2 - y1));

    return true;
}

bool GeoUtility::calcLinesInter(const GeoDoublePoint& p1, const GeoDoublePoint& p2, const GeoDoublePoint& p3,
    const GeoDoublePoint& p4, GeoDoublePoint& pt)
{
    double x1 = p1.x;
    double y1 = p1.y;
    double x2 = p2.x;
    double y2 = p2.y;
    double x3 = p3.x;
    double y3 = p3.y;
    double x4 = p4.x;
    double y4 = p4.y;

    double tol = g_tol_10;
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
    pt.x = x1 + t * (x2 - x1);
    pt.y = y1 + t * (y2 - y1);

    return true;
}

// check whether val in between val1 and val2.
bool GeoUtility::isBetween(double val, double val1, double val2)
{
    if (val <= std::max(val1, val2) && val >= std::min(val1, val2))
    {
        return true;
    }

    return false;
}

bool GeoUtility::isBetween(double x, double y, double x1, double y1, double x2, double y2)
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

bool GeoUtility::isBetween(int val, int val1, int val2)
{
    if (val <= std::max(val1, val2) && val >= std::min(val1, val2))
    {
        return true;
    }

    return false;
}

bool GeoUtility::isBetween(int x, int y, int x1, int y1, int x2, int y2)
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

bool GeoUtility::isBetween(int val1, int val2, int minVal, int maxVal)
{
    if (!isBetween(val1, minVal, maxVal))
    {
        return false;
    }

    if (!isBetween(val2, minVal, maxVal))
    {
        return false;
    }

    return true;
}

bool GeoUtility::hasCommon(int val11, int val12, int val21, int val22)
{
    int min1 = std::min(val11, val12);
    int max1 = std::max(val11, val12);
    int min2 = std::min(val21, val22);
    int max2 = std::max(val21, val22);

    if (isBetween(min1, min2, max2))
    {
        return true;
    }

    if (isBetween(max1, min2, max2))
    {
        return true;
    }

    if (isBetween(min2, min1, max1))
    {
        return true;
    }

    if (isBetween(max2, min1, max1))
    {
        return true;
    }

    return false;
}

std::optional<std::pair<int, int>> GeoUtility::calcCommon(int val11, int val12, int val21, int val22)
{
    int min1 = std::min(val11, val12);
    int max1 = std::max(val11, val12);
    int min2 = std::min(val21, val22);
    int max2 = std::max(val21, val22);

    if (!isBetween(min1, min2, max2) && !isBetween(max1, min2, max2))
    {
        return std::nullopt;
    }

    int v1 = std::max(min1, min2);
    int v2 = std::min(max1, max2);

    return std::make_pair(v1, v2);
}

// check whether two point are the same.
bool GeoUtility::samePoint(const MxPoint& p1, const MxPoint& p2, int tol)
{
    int deltaX = abs(p1.x() - p2.x());
    if (deltaX > tol)
    {
        return false;
    }

    int deltaY = abs(p1.y() - p2.y());
    if (deltaY > tol)
    {
        return false;
    }

    return true;
}

// 生成一条线段
ElementPolyline* GeoUtility::makeSeg(const MxPoint& p1, const MxPoint& p2)
{
    if (samePoint(p1, p2)) {
        LOG_WARNING("makeSeg: both points are the same");
    }
    
    auto pPoly = new ElementPolyline();
    pPoly->AddPoint(p1);
    pPoly->AddPoint(p2);
    return pPoly;
}

ElementPolyline* GeoUtility::makeSeg(int x1, int y1, int x2, int y2)
{
    MxPoint p1{ x1, y1 };
    MxPoint p2{ x2, y2 };

    auto pPoly = new ElementPolyline();
    pPoly->AddPoint(p1);
    pPoly->AddPoint(p2);
    return pPoly;
}

// 计算两点相对于x轴的夹角
double GeoUtility::calcPtToPtAngle(const MxPoint& p1, const MxPoint& p2)
{
    int tol = g_tol_2;
    double deltaX = p1.x() - p2.x();
    double deltaY = p1.y() - p2.y();

    if (abs(deltaX) < tol)
    {
        if (deltaY < 0)
        {
            return GEO_PI * 3 / 2;
        }
        return GEO_PI / 2;
    }

    MxPoint vec{ static_cast<GPointNumType>(deltaX), static_cast<GPointNumType>(deltaY) };
    double rad = abs(atan(static_cast<double>(vec.y()) / vec.x()));

    if (deltaX >= 0 && deltaY >= 0)
    {
        return rad;
    }

    if (deltaY >= 0)
    {
        if (deltaX < 0)
        {
            return GEO_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX < 0)
        {
            return GEO_PI + rad;
        }
        if (deltaX > 0)
        {
            return 2 * GEO_PI - rad;
        }
    }

    return rad;
}

double GeoUtility::calcPtToPtAngle(const GeoDoublePoint& p1, const GeoDoublePoint& p2)
{
    int tol = g_tol_2;
    double deltaX = p1.x - p2.x;
    double deltaY = p1.y - p2.y;

    if (abs(deltaX) < tol)
    {
        if (deltaY < 0)
        {
            return GEO_PI * 3 / 2;
        }
        return GEO_PI / 2;
    }

    GeoDoublePoint vec{ deltaX, deltaY };
    double rad = abs(atan(vec.y / vec.x));

    if (deltaX >= 0 && deltaY >= 0)
    {
        return rad;
    }

    if (deltaY >= 0)
    {
        if (deltaX < 0)
        {
            return GEO_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX < 0)
        {
            return GEO_PI + rad;
        }
        if (deltaX > 0)
        {
            return 2 * GEO_PI - rad;
        }
    }

    return rad;
}

double GeoUtility::calcPtToPtAngle(int x1, int y1, int x2, int y2)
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
            return GEO_PI - rad;
        }
    }

    if (deltaY <= 0)
    {
        if (deltaX < 0)
        {
            return GEO_PI + rad;
        }
        if (deltaX > 0)
        {
            return 2 * GEO_PI - rad;
        }
    }

    return rad;
}

// in rad
// 结果为弧度
// 结果为负数：逆时针旋转; 结果为正数：顺时针旋转
double GeoUtility::calcAngleSpan(double startAngle, double endAngle, bool ccw, bool samePtAsFullCircle)
{
    double delta = 0;
    double fullCircle = GEO_PI * 2;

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

double GeoUtility::calcSweepAngle(const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw)
{
    double startAngle = calcPtToPtAngle(ps, pc);
    double endAngle = calcPtToPtAngle(pe, pc);

    double sweep = calcAngleSpan(startAngle, endAngle, ccw);
    return sweep;
}

double GeoUtility::calcSweepAngle(const MxPoint& vec1, const MxPoint& vec2, bool ccw)
{
    MxPoint pc{ 0, 0 };
    double startAngle = calcPtToPtAngle(vec1, pc);
    double endAngle = calcPtToPtAngle(vec2, pc);

    double sweep = calcAngleSpan(startAngle, endAngle, ccw);
    return sweep;
}

// 计算向量的反向向量
MxPoint GeoUtility::reverseDir(const MxPoint& dir)
{
    return MxPoint{ -dir.x(), -dir.y() };
}

GeoDoublePoint GeoUtility::reverseDir(const GeoDoublePoint& dir)
{
    return { -dir.x, -dir.y };
}

MxPoint GeoUtility::getSegDir(MxSegPtr edge)
{
    if (edge->GetPtListCount() < 2)
    {
        return {};
    }

    MxPoint ps = edge->GetPtListNode(0);
    MxPoint pe = edge->GetPtListNode(1);

    MxPoint dir;
    dir.setX(pe.x() - ps.x());
    dir.setY(pe.y() - ps.y());
    return dir;
}

// 计算边的方向
MxPoint GeoUtility::getEdgeDir(CLineEx& edge)
{
    auto ps = edge.GetQpt1();
    auto pe = edge.GetQpt2();

    MxPoint dir;
    dir.setX(pe.x() - ps.x());
    dir.setY(pe.y() - ps.y());
    return dir;
}

MxPoint GeoUtility::getDir(const MxPoint& pt1, const MxPoint& pt2)
{
    MxPoint dir{ pt2.x() - pt1.x(), pt2.y() - pt1.y() };

    return dir;
}

// 计算向量的长度
double GeoUtility::vectorLen(const MxPoint& vec)
{
    double x = vec.x();
    double y = vec.y();
    return sqrt(x * x + y * y);
}

GeoDoublePoint GeoUtility::getNormalOfSeg(MxPoint ps, MxPoint pe)
{
    MxPoint edgeVec{ (pe.x() - ps.x()), (pe.y() - ps.y()) };

    GeoDoublePoint normalizedVec = normalize(edgeVec);
    return normalizedVec;
}

std::optional<MxPoint> GeoUtility::getEdgeDir(EleBasePtr pElement, bool start)
{
    auto type = pElement->getElementType();

    if (type == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);
        if (!pPolyline)
        {
            return std::nullopt;
        }

        int s = pPolyline->GetPtListCount();
        if (s < 2)
        {
            return std::nullopt;
        }

        //bool bClosed = isPolylineClosed(pPolyline);

        int id1 = start ? 0 : s - 2;
        int id2 = start ? 1 : s - 1;
        auto p1 = pPolyline->GetPtListNode(id1);
        auto p2 = pPolyline->GetPtListNode(id2);

        MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };
        return dir;
    }

    if (type == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);

        if (!pCircle)
        {
            return std::nullopt;
        }

        auto pc = pCircle->getCenter();
        bool ccwOrig = pCircle->getCCW();
        bool ccw = start ? !ccwOrig : ccwOrig;
        MxPoint p1 = pCircle->getStart();
        MxPoint p0 = mirror(p1, pc);
        MxPoint p2 = ccw ? rotatePt90CCW(p0, p1) : rotatePt90CW(p0, p1);

        MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };
        return dir;
    }

    if (type == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pElement);
        if (!pArc)
        {
            return std::nullopt;
        }

        auto pc = pArc->getCenter();
        bool ccw = pArc->getCCW();
        MxPoint p1 = start ? pArc->getStart() : pArc->getEnd();
        MxPoint p0 = mirror(pc, p1);
        MxPoint p2 = ccw ? rotatePt90CCW(p0, p1) : rotatePt90CW(p0, p1);

        MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };
        return dir;
    }

    return std::nullopt;
}

std::optional<MxPoint> GeoUtility::getEdgeStartDir(EleBasePtr pElement)
{
    return getEdgeDir(pElement, true);
}

std::optional<MxPoint> GeoUtility::getEdgeEndDir(EleBasePtr pElement)
{
    return getEdgeDir(pElement, false);
}

// 点point沿着dir方向延伸长度len后的点。如果len为负数，则反向延长
MxPoint GeoUtility::extendPt(const MxPoint& point, const MxPoint& dir, double len)
{
    GeoDoublePoint normalizedDir = normalize(dir);

    double deltaX = normalizedDir.x * len;
    double deltaY = normalizedDir.y * len;
    return MxPoint{ static_cast<GPointNumType>(point.x() + deltaX), static_cast<GPointNumType>(point.y() + deltaY) };
}

MxPoint GeoUtility::extendPt(const MxPoint& point, OrthogonalDir dir, double len)
{
    int x = point.x();
    int y = point.y();
    int localLen = static_cast<int>(len);

    if (OR_DIR_LEFT_TO_RIGHT == dir)
    {
        return { x + localLen, y };
    }

    if (OR_DIR_RIGHT_TO_LEFT == dir)
    {
        return { x - localLen, y };
    }

    if (OR_DIR_TOP_TO_BOT == dir)
    {
        return { x, y - localLen };
    }

    if (OR_DIR_BOT_TOP == dir)
    {
        return { x, y + localLen };
    }

    return point;
}

GeoDoublePoint GeoUtility::extendPt(const GeoDoublePoint& point, double theta, double len)
{
    if (theta < 0)
    {
        theta += GEO_PI * 2;
    }

    int deltaX = abs(len * cos(theta));
    int deltaY = abs(len * sin(theta));
    int x = deltaX;
    int y = deltaY;

    // region 2
    if (theta > GEO_PI / 2 && theta <= GEO_PI)
    {
        x = -deltaX;
    }
    // region 3
    else if (theta > GEO_PI && theta <= GEO_PI * 3 / 2)
    {
        x = -deltaX;
        y = -deltaY;
    }
    // region 4
    else if (theta > GEO_PI * 3 / 2 && theta <= GEO_PI * 2)
    {
        y = -deltaY;
    }

    return GeoDoublePoint{ point.x + x, point.y + y };
}

MxPoint GeoUtility::extendPt(const MxPoint& point, double theta, double len)
{
    int deltaX = abs(len * cos(theta));
    int deltaY = abs(len * sin(theta));
    int x = deltaX;
    int y = deltaY;

    if (theta > GEO_PI / 2 && theta <= GEO_PI)
    {
        x = -deltaX;
    }
    else if (theta > GEO_PI && theta <= GEO_PI * 3 / 2)
    {
        x = -deltaX;
        y = -deltaY;
    }
    else if (theta > GEO_PI * 3 / 2 && theta <= GEO_PI * 2)
    {
        y = -deltaY;
    }

    return MxPoint{ point.x() + x, point.y() + y };
}

MxPoint GeoUtility::extendPt(const MxPoint& point, const GeoDoublePoint& dir, double len)
{
    double deltaX = dir.x * len;
    double deltaY = dir.y * len;
    return MxPoint{ static_cast<GPointNumType>(point.x() + deltaX), static_cast<GPointNumType>(point.y() + deltaY) };
}

GeoDoublePoint GeoUtility::extendPt(const GeoDoublePoint& point, const GeoDoublePoint& dir, double len)
{
    double deltaX = dir.x * len;
    double deltaY = dir.y * len;
    return GeoDoublePoint{ point.x + deltaX, point.y + deltaY };
}

std::pair<MxPoint, MxPoint> GeoUtility::extendSeg(const MxPoint& ps, const MxPoint& pe, double len)
{
    std::pair<MxPoint, MxPoint> pts;

    double psx = ps.x();
    double psy = ps.y();
    double pex = pe.x();
    double pey = pe.y();

    GeoDoublePoint dir1{ pex - psx, pey - psy };
    GeoDoublePoint dir2{ psx - pex, psy - pey };
    MxPoint p1 = extendPt(ps, dir1, len);
    MxPoint p2 = extendPt(pe, dir2, len);

    pts.first = p1;
    pts.second = p2;

    return pts;
}

std::optional<std::tuple<MxPoint, MxPoint, MxPoint>> GeoUtility::makeAngle(constBasePtr pEle1, constBasePtr pEle2)
{
    if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_ARC)
    {
        auto pArc1 = dynamic_cast<EleArcPtr>(const_cast<EleBasePtr>(pEle1));
        auto pArc2 = dynamic_cast<EleArcPtr>(const_cast<EleBasePtr>(pEle2));

        if (!pArc1 || !pArc2)
        {
            return std::nullopt;
        }

        auto pe1 = pArc1->getEnd();
        auto ps2 = pArc2->getStart();

        auto ps1 = pArc1->getStart();
        auto pe2 = pArc2->getEnd();
        if (!samePoint(pe1, ps2) && !samePoint(ps1, pe2))
        {
            return std::nullopt;
        }

        // calc direction 1
        std::optional<MxPoint> maybeDir1 = getEdgeEndDir(pArc1);
        if (!maybeDir1.has_value())
        {
            return std::nullopt;
        }
        auto dir1 = maybeDir1.value();

        // calc direction 2
        std::optional<MxPoint> maybeDir2 = getEdgeStartDir(pArc2);
        if (!maybeDir2.has_value())
        {
            return std::nullopt;
        }
        auto dir2 = maybeDir2.value();

        MxPoint p2 = pArc1->GetLastPoint();

        // make the angle
        MxPoint p1{ p2.x() - dir1.x(), p2.y() - dir1.y() };
        MxPoint p3{ p2.x() + dir2.x(), p2.y() + dir2.y() };

        return std::make_tuple(p1, p2, p3);
    }
    if ((pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_ARC) ||
        (pEle2->getElementType() == ELEMENT_POLYLINE && pEle1->getElementType() == ELEMENT_ARC))
    {
        EleArcPtr pArc = nullptr;
        ElePolyPtr pPolyline = nullptr;

        if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_ARC)
        {
            pArc = dynamic_cast<EleArcPtr>(const_cast<EleBasePtr>(pEle2));
            pPolyline = dynamic_cast<ElePolyPtr>(const_cast<EleBasePtr>(pEle1));
        }
        else
        {
            pArc = dynamic_cast<EleArcPtr>(const_cast<EleBasePtr>(pEle1));
            pPolyline = dynamic_cast<ElePolyPtr>(const_cast<EleBasePtr>(pEle2));
        }

        if (!pArc || !pPolyline)
        {
            return std::nullopt;
        }

        auto ps1 = pArc->getStart();
        auto pe2 = pPolyline->GetPtListLast();
        auto pe1 = pArc->getEnd();
        auto ps2 = pPolyline->GetPtListFirst();

        bool bConnectAtArcEnd = samePoint(pe1, ps2);
        bool bConnectAtPolyEnd = samePoint(ps1, pe2);
        if (!bConnectAtArcEnd && !bConnectAtPolyEnd)
        {
            return std::nullopt;
        }

        // calc direction 1, 2
        std::optional<MxPoint> maybeDir1;
        std::optional<MxPoint> maybeDir2;
        MxPoint p2;
        if (bConnectAtArcEnd)
        {
            maybeDir1 = getEdgeEndDir(pArc);
            maybeDir2 = getEdgeStartDir(pPolyline);
            p2 = pArc->GetLastPoint();
        }
        else
        {
            maybeDir1 = getEdgeEndDir(pPolyline);
            maybeDir2 = getEdgeStartDir(pArc);
            p2 = pPolyline->GetPtListLast();
        }

        if (!maybeDir1.has_value() || !maybeDir2.has_value())
        {
            return std::nullopt;
        }
        auto dir1 = maybeDir1.value();
        auto dir2 = maybeDir2.value();

        // make the angle
        MxPoint p1{ p2.x() - dir1.x(), p2.y() - dir1.y() };
        MxPoint p3{ p2.x() + dir2.x(), p2.y() + dir2.y() };

        return std::make_tuple(p1, p2, p3);
    }

    if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(const_cast<EleBasePtr>(pEle1));
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(const_cast<EleBasePtr>(pEle2));

        auto ps1 = pPolyline1->GetPtListFirst();
        auto pe1 = pPolyline1->GetPtListLast();
        auto ps2 = pPolyline2->GetPtListFirst();
        auto pe2 = pPolyline2->GetPtListLast();

        bool bConnectAtPoly1End = samePoint(pe1, ps2);
        bool bConnectAtPoly2End = samePoint(pe2, ps1);
        if (!bConnectAtPoly1End && !bConnectAtPoly2End)
        {
            return std::nullopt;
        }

        // make the angle
        MxPoint p1;
        MxPoint p2;
        MxPoint p3;
        int s1 = pPolyline1->GetPtListCount();
        int s2 = pPolyline1->GetPtListCount();
        if (bConnectAtPoly1End)
        {
            p1 = pPolyline1->GetPtListNode(s1 - 2);
            p2 = pe1;
            p3 = pPolyline2->GetPtListNode(1);
        }
        else
        {
            p1 = pPolyline2->GetPtListNode(s2 - 2);
            p2 = pe2;
            p3 = pPolyline1->GetPtListNode(1);
        }

        return std::make_tuple(p1, p2, p3);
    }

    return std::nullopt;
}

// 线段P1, P2, 和线段Q1, Q2是否相交
bool GeoUtility::arePointsCrossing(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    if (((Q1.x() - P1.x()) * (Q1.y() - Q2.y()) - (Q1.y() - P1.y()) * (Q1.x() - Q2.x())) * ((Q1.x() - P2.x()) * (Q1.y() -
        Q2.y()) - (Q1.y() - P2.y()) * (Q1.x() - Q2.x())) < 0 ||
        ((P1.x() - Q1.x()) * (P1.y() - P2.y()) - (P1.y() - Q1.y()) * (P1.x() - P2.x())) * ((P1.x() - Q2.x()) * (P1.y() -
            P2.y()) - (P1.y() - Q2.y()) * (P1.x() - P2.x())) < 0)
    {
        return true;
    }
    return false;
}

// 点到线的距离。右侧为负
double GeoUtility::distPtToLine(const MxPoint& point, const MxPoint& p1, const MxPoint& p2)
{
    double tol = g_tol_2;
    // horizontal
    if (abs(p1.y() - p2.y()) < tol)
    {
        return abs(point.y() - p1.y());
    }

    // vertical
    if (abs(p1.x() - p2.x()) < tol)
    {
        return abs(point.x() - p1.x());
    }

    MxPoint vector1{ point.x() - p1.x(), point.y() - p1.y() };
    MxPoint vector2{ p2.x() - p1.x(), p2.y() - p1.y() };

    double len1 = vectorLen(vector1);
    double len2 = vectorLen(vector2);
    double cosValue = abs(dotProduct(vector1, vector2)) / (len1 * len2);
    double sinValue = sqrt(1 - cosValue * cosValue);
    double dist1 = ptToPtDist(point, p1);
    int dist = (dist1 * sinValue);

    MxPoint vector3{ p2.x() - point.x(), p2.y() - point.y() };
    double sign = crossProduct(vector1, vector3);
    // on the right side of vector: negative distance
    if (sign > 0)
    {
        dist *= -1;
    }

    return dist;
}

// 点是否在线的左边
bool GeoUtility::ptOnLineLeft(const MxPoint& point, const MxPoint& p1, const MxPoint& p2)
{
    int x = point.x();
    int y = point.y();
    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();

    bool onLeft = ptOnLineLeft(x, y, x1, y1, x2, y2);

    return onLeft;
}

bool GeoUtility::ptOnLineLeft(int x, int y, int x1, int y1, int x2, int y2)
{
    int ratio = DATA_UNIT / 100;

    int vectorXOfP1ToPt = x - x1;
    int vectorYOfP1ToPt = y - y1;
    int vectorXOfPtToP2 = x2 - x;
    int vectorYOfPtToP2 = y2 - y;

    if (abs(vectorXOfP1ToPt) > ratio &&
        abs(vectorYOfP1ToPt) > ratio &&
        abs(vectorXOfPtToP2) > ratio &&
        abs(vectorYOfPtToP2) > ratio)
    {
        vectorXOfP1ToPt /= ratio;
        vectorYOfP1ToPt /= ratio;
        vectorXOfPtToP2 /= ratio;
        vectorYOfPtToP2 /= ratio;
    }

    double val = crossProduct(vectorXOfP1ToPt, vectorYOfP1ToPt, vectorXOfPtToP2, vectorYOfPtToP2);

#if 0
    if (0)
    {
        qDebug() << "vec1x : " << vectorXOfP1ToPt;
        qDebug() << "vec1y : " << vectorYOfP1ToPt;

        qDebug() << "vec2x : " << vectorXOfPtToP2;
        qDebug() << "vec2y : " << vectorYOfPtToP2;
        qDebug() << "cross result: " << val;
    }
#endif

    bool onLeft = val < 0;
    return onLeft;
}

bool GeoUtility::ptOnLineRight(int x, int y, int x1, int y1, int x2, int y2)
{
    return !ptOnLineLeft(x, y, x1, y1, x2, y2);
}

bool GeoUtility::isPtBetweenSeg(const MxPoint& point, const MxPoint& p1, const MxPoint& p2, int tol)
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
GeoDoublePoint GeoUtility::normalize(const MxPoint& tangent)
{
    double deltaX = tangent.x();
    double deltaY = tangent.y();
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return GeoDoublePoint{ tangent.x() / len, tangent.y() / len };
}

MxPoint GeoUtility::rotate90CCW(const MxPoint& vec)
{
    return MxPoint{ -vec.y(), vec.x() };
}

MxPoint GeoUtility::rotate90CW(const MxPoint& vec)
{
    return MxPoint{ vec.y(), -vec.x() };
}

GeoDoublePoint GeoUtility::rotate90CCW(const GeoDoublePoint& vec)
{
    return GeoDoublePoint{ -vec.y, vec.x };
}

GeoDoublePoint GeoUtility::rotate90CW(const GeoDoublePoint& vec)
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
MxPoint GeoUtility::rotateCCW(const MxPoint& vec, double angle)
{
    double olx = vec.x();
    double oly = vec.y();

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV - oly * sinV;
    double newY = olx * sinV + oly * cosV;

    MxPoint newPt{ static_cast<GPointNumType>(newX), static_cast<GPointNumType>(newY) };
    return newPt;
}

MxPoint GeoUtility::rotateCW(const MxPoint& vec, double angle)
{
    double olx = vec.x();
    double oly = vec.y();

    double sinV = sin(angle);
    double cosV = cos(angle);
    double newX = olx * cosV + oly * sinV;
    double newY = -olx * sinV + oly * cosV;

    MxPoint newPt{ static_cast<GPointNumType>(newX), static_cast<GPointNumType>(newY) };
    return newPt;
}

GeoDoublePoint GeoUtility::rotateCW(const GeoDoublePoint& vec, double angle)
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

GeoDoublePoint GeoUtility::rotateCCW(const GeoDoublePoint& vec, double angle)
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

MxPoint GeoUtility::rotateCW(const MxPoint& pt, int pcx, int pcy, double angle)
{
    GeoDoublePoint vec{ ((double)pt.x() - pcx), ((double)pt.y() - pcy) };
    GeoDoublePoint rotatedVec = rotateCW(vec, angle);

    int x = static_cast<int>(round(pcx + rotatedVec.x));
    int y = static_cast<int>(round(pcy + rotatedVec.y));
    return { x, y };
}

MxPoint GeoUtility::rotateCCW(const MxPoint& pt, int pcx, int pcy, double angle)
{
    GeoDoublePoint vec{ ((double)pt.x() - pcx), ((double)pt.y() - pcy) };
    GeoDoublePoint rotatedVec = rotateCCW(vec, angle);

    //double d1 = ptToPtDist({ (int)vec.x, (int)vec.y }, { 0, 0 });
    //double d2 = ptToPtDist({ (int)rotatedVec.x, (int)rotatedVec.y }, { 0, 0 });

    int x = static_cast<int>(round(pcx + rotatedVec.x));
    int y = static_cast<int>(round(pcy + rotatedVec.y));
    return { x, y };
}

MxPoint GeoUtility::rotateCW(const MxPoint& pt, const MxPoint& center, double angle)
{
    return rotateCW(pt, center.x(), center.y(), angle);
}

MxPoint GeoUtility::rotateCCW(const MxPoint& pt, const MxPoint& center, double angle)
{
    return rotateCCW(pt, center.x(), center.y(), angle);
}

// 点pt关于点center逆时针旋转90度后的点
MxPoint GeoUtility::rotatePt90CCW(const MxPoint& pt, const MxPoint& center)
{
    MxPoint vec = pt - center;

    MxPoint rotatedVec = rotate90CCW(vec);

    return center + rotatedVec;
}

// 点pt关于点center顺时针旋转90度后的点
MxPoint GeoUtility::rotatePt90CW(const MxPoint& pt, const MxPoint& center)
{
    MxPoint vec = pt - center;
    MxPoint rotatedVec = rotate90CW(vec);

    return center + rotatedVec;
}

// 点pt关于点center的镜像
MxPoint GeoUtility::mirror(const MxPoint& pt, const MxPoint& center)
{
    double deltaX = center.x() - pt.x();
    double deltaY = center.y() - pt.y();

    return MxPoint{ static_cast<GPointNumType>(center.x() + deltaX), static_cast<GPointNumType>(center.y() + deltaY) };
}

MxPoint GeoUtility::generatePtOnArc(MxPoint pc, MxPoint ptOnArc, bool ccw, bool sameDirection)
{
    MxPoint pcToPtVec{ ptOnArc.x() - pc.x(), ptOnArc.y() - pc.y() };

    double rotatedAngle = 1 / GEO_PI;
    MxPoint rotatedVec;

    if ((sameDirection && ccw) || (!sameDirection && !ccw))
    {
        rotatedVec = rotateCCW(pcToPtVec, rotatedAngle);
    }
    else
    {
        rotatedVec = rotateCW(pcToPtVec, rotatedAngle);
    }

    MxPoint nearPt{ pc.x() + rotatedVec.x(), pc.y() + rotatedVec.y() };

    return nearPt;
}

bool GeoUtility::isArcSweepFromLeft(MxPoint segPS, MxPoint segPE, MxPoint interPt, EleArcPtr pArc)
{
    bool sameDirection = false;
    MxPoint nearPt = generatePtOnArc(pArc->getCenter(), interPt, pArc->getCCW(), sameDirection);

    return ptOnLineLeft(segPS, segPE, nearPt);
}

bool GeoUtility::calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& nearestPt,
    double& dist)
{
    double r = ptToPtDist(pc, ps);
    return calcNearestPtOnArc(pt, ps, pe, pc, r, ccw, nearestPt, dist);
}

bool GeoUtility::calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, MxPoint& nearestPt,
    double& dist)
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

bool GeoUtility::calcNearestPtOnPolyline(MxPoint pt, ElePolyPtr pPolyline, int& nearestPolyPointIndex,
    MxPoint& nearestPt, double& dist)
{
    auto pts = pPolyline->GetPts();
	int s = pts.size();

    int nTry = 0;
    double localMinDist = -1;
    MxPoint localNearestPt;
    int localId = -1;

    for (int i = 0; i < s; i++)
    {
        double tmpDist = -1;
        MxPoint tmpNearestPt;
        MxPoint p1 = pts.at(i);
        MxPoint p2 = pts.at((i + 1) % s);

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

    if (localMinDist >= 0)
    {
        dist = localMinDist;
        nearestPt = localNearestPt;
        nearestPolyPointIndex = localId;

        return true;
    }

    return false;
}

bool GeoUtility::calcNearestPtOnPolyline(MxPoint pt, QVector<MPoint> listPoint, int& nearestPolyPointIndex,
    MxPoint& nearestPt, double& dist)
{
    int s = listPoint.size();

    int nTry = 0;
    double localMinDist = -1;
    MxPoint localNearestPt;
    int localId = -1;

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

bool GeoUtility::calcNearestPtOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist)
{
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

bool GeoUtility::calcFootOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist)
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
    nearestPt = foot;
    dist = ptToPtDist(foot, pt);

    return bOn;
}

bool GeoUtility::calcFootOnLine(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& foot, double& dist)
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

bool GeoUtility::calcNearestPtOnCurve(MxPoint pt, Curve* pCurve, int& nearestEdgeIndex, int& nearestPolyPointIndex,
    MxPoint& nearestPt)
{
    nearestEdgeIndex = -1;
    nearestPolyPointIndex = -1;

    int s = pCurve->GetEleListCount();
    if (s == 0)
    {
        return false;
    }

    if (s == 1 && isCircle(pCurve))
    {
        EleBasePtr pEle = pCurve->GetEleListNode(0);

        auto pCircle = dynamic_cast<ElementCircle*>(pEle);

        if (pCircle)
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();

            MxPoint dir{ pt.x() - pc.x(), pt.y() - pc.y() };
            MxPoint extendedPt = extendPt(pc, dir, r);

            nearestPt = extendedPt;
            nearestEdgeIndex = 0;

            return true;
        }
        return false;
    }

    int nTry = -1;

    double minDist = -1;
    MxPoint localNearestPt;
    int localNearestEdgeIndex = -1;
    int localNearestPolyPointIndex = -1;

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < s; i++)
    {
        auto pEle = eles.at(i);
        nTry++;

        if (isPolylineLoose(pEle))
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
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
            auto pArc = dynamic_cast<EleArcPtr>(pEle);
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

bool GeoUtility::calcNearestPtOnElements(MxPoint pt, std::vector<ElementBase*>& eles, int& nearestEdgeIndex,
    int& nearestPolyPointIndex, MxPoint& nearestPt)
{
    nearestEdgeIndex = -1;
    nearestPolyPointIndex = -1;

    auto s = eles.size();

    if (s == 0)
    {
        return false;
    }

    if (s == 1 && isCircle(eles[0]))
    {
        auto pEle = eles[0];
        auto pCircle = dynamic_cast<ElementCircle*>(pEle);

        if (pCircle)
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();

            MxPoint dir = pt - pc;
            MxPoint extendedPt = extendPt(pc, dir, r);

            nearestPt = extendedPt;
            nearestEdgeIndex = 0;

            return true;
        }
    }

    auto minDist = std::numeric_limits<int>::max();
    MxPoint localNearestPt;
    int localNearestEdgeIndex = -1;
    int localNearestPolyPointIndex = -1;

    for (size_t i = 0; i < s; i++)
    {
        EleBasePtr pEle = eles[i];

        if (isPolylineLoose(pEle))
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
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

            if (tmpDist < minDist)
            {
                minDist = tmpDist;
                localNearestPt = tmpNearestPt;
                localNearestEdgeIndex = (int)i;
                localNearestPolyPointIndex = tmpNearestPolyPointIndex;
            }

            continue;
        }

        if (isArc(pEle))
        {
            auto pArc = dynamic_cast<EleArcPtr>(pEle);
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

            if (tmpDist < minDist)
            {
                minDist = tmpDist;
                localNearestPt = tmpNearestPt;
                localNearestEdgeIndex = (int)i;
            }
        }
    }

    if (minDist < std::numeric_limits<int>::max())
    {
        nearestPt = localNearestPt;
        nearestEdgeIndex = localNearestEdgeIndex;
        nearestPolyPointIndex = localNearestPolyPointIndex;

        return true;
    }

    return false;
}

std::optional<CRectEx> GeoUtility::calcRect(const std::map<CDraw*, CRectEx>& rectMap)
{
    CRectEx bigRect;
    if (rectMap.empty())
    {
        return std::nullopt;
    }

    bigRect = rectMap.begin()->second;

    for (auto it = rectMap.begin(); it != rectMap.end(); ++it)
    {
        auto& item = *it;
        bigRect.AddRect(item.second);
    }

    return bigRect;
}

bool GeoUtility::isCoEdgeMatrix(const std::vector<ElementBase*>& eles)
{
    std::vector<CRectEx> rects;
    for (auto pEle : eles)
    {
        rects.push_back(pEle->CalcRect());
    }

    int nCol;
    int nRow;
    int xDist;
    int yDist;
    bool bMatrix = isEveryDirEqualDistMatrix(rects, nCol, nRow, xDist, yDist);

    // rect should touch near ones for co-edge
    if (bMatrix && !rects.empty())
    {
        int tol = g_tol_100;
        auto rect = rects[0];
        int w = rect.Width();
        int h = rect.Height();
        if (abs(w - xDist) > tol && abs(h - yDist) > tol)
        {
            bMatrix = false;
        }
    }

    return bMatrix;
}

bool GeoUtility::isCoEdgeMatrix(const MxChains& chains)
{
    std::vector<CRectEx> rects;

    for (auto& chain : chains)
    {
        size_t s = chain.size();
        if (s == 0)
        {
            return false;
        }

        CRectEx rect = chain[0]->CalcRect();

        for (size_t i = 1; i < s; i++)
        {
            CRectEx rect2 = chain[i]->CalcRect();
            rect = rect.UnionRect(rect, rect2);
        }

        rects.push_back(rect);
    }

    int nCol;
    int nRow;
    int xDist;
    int yDist;
    bool bMatrix = isEveryDirEqualDistMatrix(rects, nCol, nRow, xDist, yDist);

    // rect should touch near ones for co-edge
    if (bMatrix && !rects.empty())
    {
        int tol = g_tol_100;
        auto rect = rects[0];
        int w = rect.Width();
        int h = rect.Height();
        if (abs(w - xDist) > tol && abs(h - yDist) > tol)
        {
            bMatrix = false;
        }
    }

    return bMatrix;
}

bool GeoUtility::isEveryDirEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow)
{
    int xDist;
    int yDist;
    return isEveryDirEqualDistMatrix(rects, nCol, nRow, xDist, yDist);
}

bool GeoUtility::isEveryDirEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow, int& xDist,
    int& yDist)
{
    std::set<int> widthSet;
    std::set<int> heightSet;

    std::set<int> pcxSet;
    std::set<int> pcySet;

    for (auto rect : rects)
    {
        int w = rect.Width();
        int h = rect.Height();
        auto c = rect.CenterPoint();

        widthSet.insert(w);
        heightSet.insert(h);

        pcxSet.insert(c.x());
        pcySet.insert(c.y());
    }

    // shapes are of the same size
    auto nWidth = widthSet.size();
    auto nHeight = heightSet.size();

    if (nWidth != 1 || nHeight != 1)
    {
        return false;
    }

    auto nX = pcxSet.size();
    auto nY = pcySet.size();
    if (nX * nY != rects.size())
    {
        return false;
    }

    if (nX < 2 || nY < 2)
    {
        return false;
    }

    std::vector<int> xVec{ pcxSet.begin(), pcxSet.end() };
    std::vector<int> yVec{ pcySet.begin(), pcySet.end() };
    std::sort(xVec.begin(), xVec.end());
    std::sort(yVec.begin(), yVec.end());

    int tol = g_tol_2;
    xDist = abs(xVec[1] - xVec[0]);
    yDist = abs(yVec[1] - yVec[0]);

    for (size_t i = 1; i < xVec.size(); i++)
    {
        int dist = abs(xVec[i] - xVec[i - 1]);

        if (abs(xDist - dist) > tol)
        {
            return false;
        }
    }

    for (size_t i = 1; i < yVec.size(); i++)
    {
        int dist = abs(yVec[i] - yVec[i - 1]);

        if (abs(yDist - dist) > tol)
        {
            return false;
        }
    }

    nCol = (int)nY;
    nRow = (int)nX;

    return true;
}

bool GeoUtility::isCoEdgeMatrix(const std::vector<CDraw*>& shapes, std::vector<ElePolyPtr>& polys)
{
    for (auto& pDraw : shapes)
    {
        auto pCurve = dynamic_cast<Curve*>(pDraw);
        if (!pCurve)
        {
            return false;
        }

        if (pCurve->GetEleListCount() != 1)
        {
            return false;
        }

        auto pPoly = dynamic_cast<ElePolyPtr>(pCurve->GetEleListNode(0));
        if (!pPoly)
        {
            return false;
        }

        polys.push_back(pPoly);
    }

    if (polys.size() != shapes.size())
    {
        return false;
    }

    std::vector<ElementBase*> eles(polys.begin(), polys.end());
    return isCoEdgeMatrix(eles);
}

bool GeoUtility::isColumnMajored(const std::vector<MxArcPtr>& circles)
{
    std::vector<CRectEx> rects;

    for (auto pCircle : circles)
    {
        rects.push_back(pCircle->CalcRect());
    }

    return isColumnMajored(rects);
}

bool GeoUtility::isColumnMajored(const std::vector<CRectEx>& rects)
{
    std::set<int> widthSet;
    std::set<int> heightSet;

    std::set<int> pcxSet;
    std::set<int> pcySet;

    for (auto rect : rects)
    {
        int w = rect.Width();
        int h = rect.Height();
        auto c = rect.CenterPoint();

        widthSet.insert(w);
        heightSet.insert(h);

        pcxSet.insert(c.x());
        pcySet.insert(c.y());
    }

    // shapes are of the same size
    //int nWidth = (int)widthSet.size();
    //int nHeight = (int)heightSet.size();

    auto nX = pcxSet.size();
    auto nY = pcySet.size();

    return nX < nY;
}

bool GeoUtility::isColumnMajored(const std::vector<CDraw*>& edges)
{
    return true;
}

bool GeoUtility::isEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow)
{
    std::set<int> widthSet;
    std::set<int> heightSet;

    std::set<int> pcxSet;
    std::set<int> pcySet;

    for (auto rect : rects)
    {
        int w = rect.Width();
        int h = rect.Height();
        auto c = rect.CenterPoint();

        widthSet.insert(w);
        heightSet.insert(h);

        pcxSet.insert(c.x());
        pcySet.insert(c.y());
    }

    // shapes are of the same size
    int nWidth = static_cast<int>(widthSet.size());
    int nHeight = static_cast<int>(heightSet.size());

    if (nWidth != 1 || nHeight != 1)
    {
        return false;
    }

    auto nX = pcxSet.size();
    auto nY = pcySet.size();
    if (nX * nY != rects.size())
    {
        return false;
    }

    if (nX <= 1 && nY <= 1)
    {
        return false;
    }

    std::vector<int> xVec{ pcxSet.begin(), pcxSet.end() };
    std::vector<int> yVec{ pcySet.begin(), pcySet.end() };
    std::sort(xVec.begin(), xVec.end());
    std::sort(yVec.begin(), yVec.end());

    int tol = g_tol_2;
    int xDist = xVec.size() > 1 ? abs(xVec[1] - xVec[0]) : 0;
    int yDist = yVec.size() > 1 ? abs(yVec[1] - yVec[0]) : 0;
    if (xDist > 0 && yDist > 0 && abs(xDist - yDist) > tol)
    {
        return false;
    }

    for (size_t i = 1; i < xVec.size(); i++)
    {
        int dist = abs(xVec[i] - xVec[i - 1]);

        if (abs(xDist - dist) > tol)
        {
            return false;
        }
    }

    for (size_t i = 1; i < yVec.size(); i++)
    {
        int dist = abs(yVec[i] - yVec[i - 1]);

        if (abs(yDist - dist) > tol)
        {
            return false;
        }
    }

    nCol = (int)nX;
    nRow = (int)nY;

    return true;
}

bool GeoUtility::isEqualDistMatrix(const std::vector<CDraw*>& shapes, int& nCol, int& nRow)
{
    std::vector<CRectEx> rects;

    for (auto& shape : shapes)
    {
        auto rect = shape->CalcRect();
        rects.push_back(rect);
    }

    return isEqualDistMatrix(rects, nCol, nRow);
}

bool GeoUtility::isEqualDistMatrix(const std::vector<ElementBase*>& edges, int& nCol, int& nRow)
{
    std::vector<CRectEx> rects;

    for (auto& edge : edges)
    {
        auto rect = edge->CalcRect();
        rects.push_back(rect);
    }

    return isEqualDistMatrix(rects, nCol, nRow);
}

bool GeoUtility::isEqualDistMatrix(const MxArcPtrs& edges, int& nCol, int& nRow)
{
    std::vector<CRectEx> rects;

    for (auto& edge : edges)
    {
        auto rect = edge->CalcRect();
        rects.push_back(rect);
    }

    return isEqualDistMatrix(rects, nCol, nRow);
}

bool GeoUtility::isMatrix(const std::vector<CRectEx>& rects, std::vector<int>& pcxVec, std::vector<int>& pcyVec)
{
    std::set<int> widthSet;
    std::set<int> heightSet;

    std::set<int> pcxSet;
    std::set<int> pcySet;

    for (auto rect : rects)
    {
        int w = rect.Width();
        int h = rect.Height();
        auto c = rect.CenterPoint();

        widthSet.insert(w);
        heightSet.insert(h);

        pcxSet.insert(c.x());
        pcySet.insert(c.y());
    }

    // shapes are of the same size
    auto nWidth = widthSet.size();
    auto nHeight = heightSet.size();

    if (nWidth != 1 || nHeight != 1)
    {
        return false;
    }

    auto nX = pcxSet.size();
    auto nY = pcySet.size();
    if (nX * nY != rects.size())
    {
        return false;
    }

    if (nX <= 1 && nY <= 1)
    {
        return false;
    }

    std::vector<int> xVec{ pcxSet.begin(), pcxSet.end() };
    std::vector<int> yVec{ pcySet.begin(), pcySet.end() };
    std::sort(xVec.begin(), xVec.end());
    std::sort(yVec.begin(), yVec.end());

    pcxVec.swap(xVec);
    pcyVec.swap(yVec);

    return true;
}

std::optional<std::vector<std::vector<CDraw*>>> GeoUtility::toMatrix(const std::vector<CDraw*>& shapes, bool byRow)
{
    std::vector<CRectEx> rects;
    std::vector<int> pcxVec;
    std::vector<int> pcyVec;

    std::for_each(shapes.begin(), shapes.end(),
        [&](CDraw* pShape)
        {
            if (pShape)
            {
                auto r = pShape->CalcRect();
                rects.push_back(std::move(r));
            }
        }
    );

    if (!isMatrix(rects, pcxVec, pcyVec))
    {
        return std::nullopt;
    }

    auto nRow = pcyVec.size();
    auto nCol = pcxVec.size();

    auto putShapeToMatrix =
        [&](std::vector<std::vector<CDraw*>>& matrix, bool byRow)
        {
            std::for_each(shapes.begin(), shapes.end(),
                [&](CDraw* pShape)
                {
                    if (pShape)
                    {
                        auto rect = pShape->CalcRect();
                        auto c = rect.CenterPoint();
                        int x = c.x();
                        int y = c.y();

                        auto xIter = std::find(pcxVec.begin(), pcxVec.end(), x);
                        size_t xId = (size_t)abs(std::distance(pcxVec.begin(), xIter));

                        auto yIter = std::find(pcyVec.begin(), pcyVec.end(), y);
                        size_t yId = (size_t)abs(std::distance(pcyVec.begin(), yIter));

                        if (xId >= 0 && yId >= 0)
                        {
                            if (byRow)
                            {
                                matrix.at(xId).at(yId) = pShape;
                            }
                            else
                            {
                                matrix[yId][xId] = pShape;
                            }
                        }
                    }
                });
        };

    std::vector<std::vector<CDraw*>> matrix;
    if (byRow)
    {
        std::vector<std::vector<CDraw*>> local_matrix(nRow, std::vector<CDraw*>(nCol, nullptr));
        matrix.swap(local_matrix);
    }
    else
    {
        std::vector<std::vector<CDraw*>> local_matrix(nCol, std::vector<CDraw*>(nRow, nullptr));
        matrix.swap(local_matrix);
    }

    putShapeToMatrix(matrix, !byRow);

    return matrix;
}

// 计算点pt与点center之间的夹角
double GeoUtility::calcPtsAngle(const MxPoint& pt, const MxPoint& center)
{
    MxPoint vec1{ (pt.x() - center.x()), (pt.y() - center.y()) };

    int coordinateTol = g_tol_2;

    // orthogonal
    double angle = 0;
    // horizontal
    if (abs(vec1.y()) < coordinateTol)
    {
        if (vec1.x() < 0)
        {
            angle = GEO_PI;
        }
        else if (vec1.x() > 0)
        {
            angle = 0;
        }

        return angle;
    }
    // vertical
    if (abs(vec1.x()) < coordinateTol)
    {
        if (vec1.y() < 0)
        {
            angle = GEO_PI * 3 / 2;
        }
        else if (vec1.y() > 0)
        {
            angle = GEO_PI / 2;
        }

        return angle;
    }

    MxPoint vec2{ 1, 0 };
    angle = calcVecAngle(vec1, vec2);

    if (vec1.y() > 0)
    {
        if (vec1.x() < 0)
        {
            angle = GEO_PI - angle;
        }
    }
    else if (vec1.y() < 0)
    {
        if (vec1.x() > 0)
        {
            angle = 2 * GEO_PI - angle;
        }
        else
        {
            angle = GEO_PI + angle;
        }
    }

    return angle;
}

bool GeoUtility::isVecsPerpendicular(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3)
{
    MxPoint vec1{ p1.x() - p2.x(), p1.y() - p2.y() };
    MxPoint vec2{ p3.x() - p2.x(), p3.y() - p2.y() };

    return isVecsPerpendicular(vec1, vec2);
}

bool GeoUtility::isVecsPerpendicular(const MxPoint& vec1, const MxPoint& vec2)
{
    double cosValue = abs(dotProduct(vec1, vec2));

    return abs(cosValue) < g_tol_angle_zero;
}

double GeoUtility::tolToArcSpan(double r, double tol)
{
    return 2 * acos(1.0 * (r - tol) / r);
}

// calc angle between two vectors
// 计算向量vec1，与向量vec2之间的夹角
double GeoUtility::calcVecAngle(const MxPoint& vec1, const MxPoint& vec2)
{
    double cosValue = abs(dotProduct(vec1, vec2));

    double factor = 1.0;
    double len1 = sqrt(factor * vec1.x() * vec1.x() + factor * vec1.y() * vec1.y());
    double len2 = sqrt(factor * vec2.x() * vec2.x() + factor * vec2.y() * vec2.y());

    return acos(cosValue / (len1 * len2));
}

double GeoUtility::calcVecAngle(int vec1X, int vec1Y, int vec2X, int vec2Y)
{
    double cosValue = abs(dotProduct(vec1X, vec1Y, vec2X, vec2Y));
    double len1 = sqrt(static_cast<double>(vec1X) * vec1X + vec1Y * vec1Y);
    double len2 = sqrt(static_cast<double>(vec2X) * vec2X + vec2Y * vec2Y);

    return acos(cosValue / (len1 * len2));
}

// calc angle between p2p1 and p2p3
// 计算p2, p1所形成的向量，与p2, p3所形成的向量之间的夹角
double GeoUtility::calcAngle(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3)
{
    MxPoint vec1{ p1.x() - p2.x(), p1.y() - p2.y() };
    MxPoint vec2{ p3.x() - p2.x(), p3.y() - p2.y() };

    return calcVecAngle(vec1, vec2);
}

// p2p1,p2p3的夹角，考虑时钟方向。最终得到的角度只能为正
double GeoUtility::calcAngle(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, bool ccw)
{
    double ang1 = calcPtsAngle(p1, p2);
    double ang2 = calcPtsAngle(p3, p2);
    double fullCircle = GEO_PI * 2;

    double angle = ang2 - ang1;
    if (angle < 0)
    {
        angle += fullCircle;
    }

    if (!ccw)
    {
        angle = std::fmod(ang1 - ang2 + fullCircle, fullCircle);
    }

    return angle;
}

double GeoUtility::calcAngleSigned(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, bool ccw)
{
    double ang1 = calcPtsAngle(p1, p2);
    double ang2 = calcPtsAngle(p3, p2);
    double fullCircle = GEO_PI * 2;

    double angle = ang2 - ang1;

    if (ccw && ang1 > ang2)
    {
        return ang2 + fullCircle - ang1;
    }

    if (!ccw && ang1 < ang2)
    {
        return -(fullCircle - ang2 + ang1);
    }

    if ((ccw && angle < 0) || (!ccw && angle > 0))
    {
        angle *= -1;
    }

    return angle;
}

MxPoint GeoUtility::getNearPtOnArc(const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw, int r,
    const MxPoint& checkPt, const MxPoint& p1, const MxPoint& p2, bool extendStartPt,
    bool extendByCCW)
{
    MxPoint extendPt = extendStartPt ? ps : pe;

    double angle1 = calcAngle(extendPt, pc, p1, extendByCCW);
    double angle2 = calcAngle(extendPt, pc, p2, extendByCCW);

    return angle1 < angle2 ? p1 : p2;
}

double GeoUtility::calcVecAngle(const GeoDoublePoint& vec1, const GeoDoublePoint& vec2)
{
    double cosValue = abs(dotProduct(vec1, vec2));
    double len1 = sqrt(vec1.x * vec1.x + vec1.y * vec1.y);
    double len2 = sqrt(vec2.x * vec2.x + vec2.y * vec2.y);

    return acos(cosValue / (len1 * len2));
}

// 计算圆弧上的点
// calc point on arc
GeoDoublePoint GeoUtility::calcArcPoint(MxArc& arc, double angle)
{
    double r = arc.r;
    double deltaX = r * cos(angle);
    double deltaY = r * sin(angle);

    return { arc.center.x + deltaX, arc.center.y + deltaY };
}

// 反转线段
CLineEx GeoUtility::reverseSeg(const CLineEx& edge)
{
    CLineEx newEdge = edge;
    newEdge.pt1 = edge.pt2;
    newEdge.pt2 = edge.pt1;

    return newEdge;
}

// 反转圆弧
MxArcPtr GeoUtility::reverseArc(MxArcPtr edge)
{
    edge->setDirty(true);

    auto tmpPt = edge->getStart();
    edge->setStart(edge->getEnd());
    edge->setEnd(tmpPt);

    edge->setCCW(!edge->getCCW());

    double ang = edge->m_dAngleStart;
    edge->m_dAngleStart = edge->m_dAngleStart;
    edge->m_dAngleEnd = ang;

    auto pts = edge->getPoints();
    std::reverse(pts.begin(), pts.end());
    edge->setPoints(pts);

    edge->setDirty(false);

    return edge;
}

EleSegPtr GeoUtility::reverseSeg(EleSegPtr pSeg)
{
    if (pSeg && pSeg->GetPtListCount() == 2)
    {
        auto ps = pSeg->GetPtListNode(0);
        pSeg->SetPtListNode(0, pSeg->GetPtListNode(1));
        pSeg->SetPtListNode(1, ps);
    }

    return pSeg;
}

// calc which region or axis current point belongs to
// 计算角度所对应的位置（象限）
PtToPtRel GeoUtility::getAnglePosition(double theta)
{
    double tol = g_tol_angle_zero;

    if (abs(theta) < tol)
    {
        return PT_PT_REL_RIGHT;
    }

    if (abs(theta - GEO_PI / 2) < tol)
    {
        return PT_PT_REL_TOP;
    }

    if (abs(theta - GEO_PI) < tol)
    {
        return PT_PT_REL_LEFT;
    }

    if (abs(theta - GEO_PI * 3 / 2) < tol)
    {
        return PT_PT_REL_BOT;
    }

    /******************************************/
    if (theta > tol && theta < GEO_PI / 2)
    {
        return PT_PT_REL_REGION_1;
    }

    if (theta > GEO_PI / 2 && theta < GEO_PI)
    {
        return PT_PT_REL_REGION_2;
    }

    if (theta > GEO_PI && theta < GEO_PI * 3 / 2)
    {
        return PT_PT_REL_REGION_3;
    }

    if (theta > GEO_PI * 3 / 2 && theta < GEO_PI * 2)
    {
        return PT_PT_REL_REGION_4;
    }

    return PT_PT_REL_SAME;
}

// 计算位置（象限）所对应的角度
double GeoUtility::getAngleByTurningPosition(PtToPtRel pos)
{
    if (pos == PT_PT_REL_RIGHT)
    {
        return 0;
    }

    if (pos == PT_PT_REL_TOP)
    {
        return GEO_PI / 2;
    }

    if (pos == PT_PT_REL_LEFT)
    {
        return GEO_PI;
    }

    if (pos == PT_PT_REL_BOT)
    {
        return GEO_PI * 3 / 2;
    }

    return 0;
}

// 计算下一个转折点位置（象限）
PtToPtRel GeoUtility::getNextTurningPosition(PtToPtRel pos, bool ccw)
{
    if (pos == PT_PT_REL_RIGHT)
    {
        return ccw ? PT_PT_REL_TOP : PT_PT_REL_BOT;
    }

    if (pos == PT_PT_REL_TOP)
    {
        return ccw ? PT_PT_REL_LEFT : PT_PT_REL_RIGHT;
    }

    if (pos == PT_PT_REL_LEFT)
    {
        return ccw ? PT_PT_REL_BOT : PT_PT_REL_TOP;
    }

    if (pos == PT_PT_REL_BOT)
    {
        return ccw ? PT_PT_REL_LEFT : PT_PT_REL_RIGHT;
    }

    if (pos == PT_PT_REL_REGION_1)
    {
        return ccw ? PT_PT_REL_TOP : PT_PT_REL_RIGHT;
    }

    if (pos == PT_PT_REL_REGION_2)
    {
        return ccw ? PT_PT_REL_LEFT : PT_PT_REL_TOP;
    }

    if (pos == PT_PT_REL_REGION_3)
    {
        return ccw ? PT_PT_REL_BOT : PT_PT_REL_LEFT;
    }

    if (pos == PT_PT_REL_REGION_4)
    {
        return ccw ? PT_PT_REL_RIGHT : PT_PT_REL_BOT;
    }

    return PT_PT_REL_SAME;
}

// 得到反转后的图形关系
// get the reversed shape relation
ShapeRel GeoUtility::reverseShapeRel(ShapeRel rel)
{
    if (rel == SHAPE_REL_DISJOINT)
    {
        return SHAPE_REL_DISJOINT;
    }

    if (rel == SHAPE_REL_COVER)
    {
        return SHAPE_REL_WITHIN;
    }

    if (rel == SHAPE_REL_WITHIN)
    {
        return SHAPE_REL_COVER;
    }

    if (rel == SHAPE_REL_INTER || rel == SHAPE_REL_DISTANCE_RELATIVE)
    {
        return rel;
    }

    return SHAPE_REL_DISJOINT;
}

PointToShapeRel GeoUtility::reversePointToShapeRel(PointToShapeRel rel)
{
    if (POINT_SHAPE_REL_IN == rel)
    {
        return POINT_SHAPE_REL_OUT;
    }

    if (POINT_SHAPE_REL_OUT == rel)
    {
        return POINT_SHAPE_REL_IN;
    }

    if (POINT_SHAPE_REL_ON == rel)
    {
        return POINT_SHAPE_REL_ON;
    }

    if (POINT_SHAPE_REL_UNKNOWN == rel)
    {
        return POINT_SHAPE_REL_UNKNOWN;
    }

    return POINT_SHAPE_REL_UNKNOWN;
}

// calc bi sect line of line p1 p2.
// 计算P1，P2两点所形成的的直线的中垂线
bool GeoUtility::calcBiSectLine(const MxPoint& P1, const MxPoint& P2, MxPoint& Q1, MxPoint& Q2)
{
    MxPoint mid{ (P1.x() + P2.x()) / 2, (P1.y() + P2.y()) / 2 };
    MxPoint vec{ P2.x() - mid.x(), P2.y() - mid.y() };

    Q1 = rotate90CCW(vec) + mid;
    Q2 = rotate90CW(vec) + mid;

    return true;
}

bool GeoUtility::calcBiSectLine(const GeoDoublePoint& P1, const GeoDoublePoint& P2, GeoDoublePoint& Q1,
    GeoDoublePoint& Q2)
{
    GeoDoublePoint mid{ (P1.x + P2.x) / 2, (P1.y + P2.y) / 2 };
    GeoDoublePoint vec{ P2.x - mid.x, P2.y - mid.y };

    auto vec1 = rotate90CCW(vec);
    Q1.x = vec1.x + mid.x;
    Q1.y = vec1.y + mid.y;

    auto vec2 = rotate90CW(vec);
    Q2.x = vec2.x + mid.x;
    Q2.y = vec2.y + mid.y;

    return true;
}

// 计算二次方程的根
bool GeoUtility::rootOfQuadraticFormula(double A, double B, double C, double& root1, double& root2)
{
    double discriminatant = B * B - 4 * A * C;
    //if (abs(discriminatant) < 1e-8)
    //{
    //    discriminatant = 0;
    //}

    if (discriminatant < 0)
    {
        return false;
    }

    double rootOfDiscriminatant = sqrt(discriminatant);
    root1 = (-B + rootOfDiscriminatant) / (2 * A);
    root2 = (-B - rootOfDiscriminatant) / (2 * A);

    return true;
}

// 判断两条平行线在第一条的终点处的长度差距
double GeoUtility::parallelSegExtrudeDiffer(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    MxPoint foot;
    double perpDist;
    bool ok = calcFootOnSeg(P2, Q1, Q2, foot, perpDist);
    if (!ok)
    {
        return 0;
    }

    double tol = g_tol_angle_zero;
    double footToQ1Dist = ptToPtDist(foot, Q1);
    double footToQ2Dist = ptToPtDist(foot, Q2);
    if (abs(footToQ1Dist) < tol || abs(footToQ2Dist) < tol)
    {
        return 0;
    }

    double extrudeDist = 0;

    // foot is between Q1, Q2
    bool bOverlap = false;
    bool bOrthogonal = isOrthogonal(P1, P2);
    if (bOrthogonal)
    {
        bOverlap = isOverlapOrthogonally(P1, P2, Q1, Q2);
    }
    else
    {
        bOverlap = isOverlap(P1, P2, Q1, Q2);
    }

    if (!bOverlap)
    {
        return 0;
    }

    if (bOrthogonal)
    {
        double tol0 = g_tol_10;
        double deltaX1 = P2.x() - P1.x();

        int p1x = P1.x();
        int p1y = P1.y();
        int p2x = P2.x();
        int p2y = P2.y();

        int q1x = Q1.x();
        int q1y = Q1.y();
        int q2x = Q2.x();
        int q2y = Q2.y();

        int tol_same = 3;

        // vertical
        if (abs(deltaX1) < tol0)
        {
            int minY1 = std::min(p1y, p2y);
            int maxY1 = std::max(p1y, p2y);
            int minY2 = std::min(q1y, q2y);
            int maxY2 = std::max(q1y, q2y);

            if (abs(minY1 - minY2) < tol_same && abs(maxY1 - maxY2) < tol_same)
            {
                return 0;
            }
        }
        else
        {
            int minX1 = std::min(p1x, p2x);
            int maxX1 = std::max(p1x, p2x);
            int minX2 = std::min(q1x, q2x);
            int maxX2 = std::max(q1x, q2x);

            if (abs(minX1 - minX2) < tol_same && abs(maxX1 - maxX2) < tol_same)
            {
                return 0;
            }
        }
    }

    bool bOn = isPtOnSeg(foot, Q1, Q2);
    if (bOn)
    {
        bool bSameDir = sameDir(P1, P2, foot, Q1);
        if (bSameDir)
        {
            extrudeDist = ptToPtDist(foot, Q1);
        }
        else
        {
            extrudeDist = ptToPtDist(foot, Q2);
        }

        return extrudeDist;
    }
    double d1 = ptToPtDist(foot, Q1);
    double d2 = ptToPtDist(foot, Q2);
    extrudeDist = -abs(std::min(d1, d2));

    return extrudeDist;
}

// 判断两个向量是否同向
bool GeoUtility::sameDir(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    double tol = g_tol_10;
    double deltaX1 = P2.x() - P1.x();
    double deltaY1 = P2.y() - P1.y();
    double deltaX2 = Q2.x() - Q1.x();
    double deltaY2 = Q2.y() - Q1.y();

    // vertical
    if (abs(deltaX1) < tol)
    {
        if (abs(deltaX2) > tol)
        {
            return false;
        }

        if (deltaY1 > 0)
        {
            return deltaY2 > 0;
        }

        if (deltaY1 < 0)
        {
            return deltaY2 < 0;
        }
    }

    // horizontal
    if (abs(deltaY1) < tol)
    {
        if (abs(deltaY2) > tol)
        {
            return false;
        }

        if (deltaX1 > 0)
        {
            return deltaX2 > 0;
        }

        if (deltaX1 < 0)
        {
            return deltaX2 < 0;
        }
    }

    if (deltaX1 * deltaY1 > 0)
    {
        return deltaX2 * deltaY2 > 0;
    }

    if (deltaX1 * deltaY1 < 0)
    {
        return deltaX2 * deltaY2 < 0;
    }

    return false;
}

// 判断两点是否为竖直方向
bool GeoUtility::isVertical(const MxPoint& p1, const MxPoint& p2, double tol)
{
    double deltaX = p2.x() - p1.x();

    return abs(deltaX) < tol;
}

// 判断两点是否为水平方向
bool GeoUtility::isHorizontal(const MxPoint& p1, const MxPoint& p2, double tol)
{
    double deltaY = p2.y() - p1.y();

    return abs(deltaY) < tol;
}

bool GeoUtility::isHorizontal(const ElePolyPtr pPolyline, double tol)
{
    int s = pPolyline->GetPtListCount();
    if (s != 2)
    {
        return false;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    auto p2 = pPolyline->GetPtListNode(1);
    if (abs(p1.y() - p2.y()) < tol)
    {
        return true;
    }

    return false;
}

bool GeoUtility::isVertical(const ElePolyPtr pPolyline, double tol)
{
    int s = pPolyline->GetPtListCount();
    if (s != 2)
    {
        return false;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    auto p2 = pPolyline->GetPtListNode(1);
    if (abs(p1.x() - p2.x()) < tol)
    {
        return true;
    }

    return false;
}

// 判断两点是否为竖直或水平方向
bool GeoUtility::isOrthogonal(const MxPoint& p1, const MxPoint& p2, double tol)
{
    return isVertical(p1, p2, tol) || isHorizontal(p1, p2, tol);
}

bool GeoUtility::isVertical(CLineEx* const pEdge, int tol)
{
    auto pt1 = getLinePs(pEdge);
    auto pt2 = getLinePe(pEdge);

    double deltaX = pt1.x() - pt2.x();
    return abs(deltaX) < tol;
}

bool GeoUtility::isHorizontal(CLineEx* const pEdge, int tol)
{
    auto pt1 = getLinePs(pEdge);
    auto pt2 = getLinePe(pEdge);

    double deltaY = pt1.y() - pt2.y();
    return abs(deltaY) < tol;
}

bool GeoUtility::isOrthogonal(CLineEx* const pEdge, int tol)
{
    return isVertical(pEdge, tol) || isHorizontal(pEdge, tol);
}

// check whether pt is at the end of the edge considering offset.
// 判断点是否在边的端点处
bool GeoUtility::isPtAtEdgeEndPoint(MxPoint& p, CLineEx* pEdge, MxPoint& offset)
{
    auto pt1 = getLinePs(pEdge);
    auto pt2 = getLinePe(pEdge);

    MxPoint ps{ pt1.x() + offset.x(), pt1.y() + offset.y() };
    MxPoint pe{ pt2.x() + offset.x(), pt2.y() + offset.y() };

    if (samePoint(p, ps) || samePoint(p, pe))
    {
        return true;
    }

    return false;
}

// check whether point in on the line.
// 判断点是否在直线上
bool GeoUtility::isPtOnLine(MxPoint& p, CLineEx* pSeg)
{
    auto p1 = getLinePs(pSeg);
    auto p2 = getLinePe(pSeg);

    return isPtOnLine(p, p1, p2);
}

bool GeoUtility::isPtOnLine(MxPoint& p, const MxPoint& p1, const MxPoint& p2)
{
    double tol = 2e-4; // rabit.dxf shape1~shape18
    double d1 = static_cast<double>(p.x() - p1.x()) * (p2.y() - p1.y()) - (p.y() - p1.y()) * (p2.x() - p1.x());
    double crossValue1 = d1;
    if (abs(crossValue1) < tol)
    {
        return true;
    }

    return false;
}

// check whether point in on the segment.
// 判断点是否在线段上
bool GeoUtility::isPtOnSeg(MxPoint& p, CLineEx* pSeg, MxPoint& offset)
{
    auto pt1 = pSeg->GetQpt1();
    auto pt2 = pSeg->GetQpt2();

    double x1 = pt1.x() + offset.x();
    double y1 = pt1.y() + offset.y();
    double x2 = pt2.x() + offset.x();
    double y2 = pt2.y() + offset.y();
    double minX = std::min(x1, x2);
    double minY = std::min(y1, y2);
    double maxX = std::max(x1, x2);
    double maxY = std::max(y1, y2);

    auto px = p.x();
    auto py = p.y();

    if ((px >= minX && px <= maxX) && (py >= minY && py <= maxY))
    {
        if (isPtOnLine(p, pSeg))
        {
            return true;
        }
    }

    return false;
}

// 判断线段P1P2, Q1Q2是否在水平或竖直方向上有重合区域
bool GeoUtility::isOverlapOrthogonally(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    bool bVertical1 = isVertical(P1, P2);
    bool bVertical2 = isVertical(Q1, Q2);
    bool bHorizontal1 = isHorizontal(P1, P2);
    bool bHorizontal2 = isHorizontal(Q1, Q2);

    if (bHorizontal1 && bHorizontal2)
    {
        return isOverlapHorizontally(P1, P2, Q1, Q2);
    }
    if (bVertical1 && bVertical2)
    {
        return isOverlapVertically(P1, P2, Q1, Q2);
    }

    return false;
}

bool GeoUtility::isOverlapVertically(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    bool bP1On = isPtOnSegByY(P1, Q1, Q2);
    bool bP2On = isPtOnSegByY(P2, Q1, Q2);
    bool bQ1On = isPtOnSegByY(Q1, P1, P2);
    bool bQ2On = isPtOnSegByY(Q2, P1, P2);

    if ((bP1On || bP2On) && (bQ1On || bQ2On))
    {
        return true;
    }
    return false;
}

bool GeoUtility::isOverlapHorizontally(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    bool bP1On = isPtOnSegByX(P1, Q1, Q2);
    bool bP2On = isPtOnSegByX(P2, Q1, Q2);
    bool bQ1On = isPtOnSegByX(Q1, P1, P2);
    bool bQ2On = isPtOnSegByX(Q2, P1, P2);

    if ((bP1On || bP2On) && (bQ1On || bQ2On))
    {
        return true;
    }

    return false;
}

// 判断线段P1P2, Q1Q2是否有重合区域
bool GeoUtility::isOverlap(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2)
{
    bool bP1On = isPtOnSeg(P1, Q1, Q2);
    bool bP2On = isPtOnSeg(P2, Q1, Q2);
    bool bQ1On = isPtOnSeg(Q1, P1, P2);
    bool bQ2On = isPtOnSeg(Q2, P1, P2);

    if ((bP1On || bP2On) && (bQ1On || bQ2On))
    {
        return true;
    }

    return false;
}

// 判断点pt是否在Y方向上落在p1p2区间
bool GeoUtility::isPtOnSegByX(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2)
{
    double x1 = p1.x();
    double x2 = p2.x();

    double minX = std::min(x1, x2);
    double maxX = std::max(x1, x2);
    auto px = pt.x();

    if (px >= minX && px <= maxX)
    {
        return true;
    }

    return false;
}

// 判断点pt是否在X方向上落在p1p2区间
bool GeoUtility::isPtOnSegByY(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2)
{
    double y1 = p1.y();
    double y2 = p2.y();

    double minY = std::min(y1, y2);
    double maxY = std::max(y1, y2);
    auto py = pt.y();

    if (py >= minY && py <= maxY)
    {
        return true;
    }

    return false;
}

// 判断点是否在线段上
bool GeoUtility::isPtOnSeg(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2)
{
    int tol = g_tol_5;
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
        int tol0 = g_tol_5;
        double len = ptToPtDist(p1, p2);
        double len1 = ptToPtDist(pt, p1);
        double len2 = ptToPtDist(pt, p2);

        if (abs(len - len1 - len2) < tol0)
        {
            return true;
        }
    }

    return false;
}

bool GeoUtility::isOnTop(const MxArcPtr circle1, const MxArcPtr circle2)
{
    double r1 = circle1->getRadius();
    double r2 = circle2->getRadius();
    const auto& pc1 = circle1->getCenter();
    const auto& pc2 = circle2->getCenter();

    return pc1.y() - r1 > pc2.y() + r2;
}

bool GeoUtility::isOnBot(const MxArcPtr circle1, const MxArcPtr circle2)
{
    return !isOnTop(circle1, circle2);
}

bool GeoUtility::isOnLeft(const MxArcPtr circle1, const MxArcPtr circle2)
{
    double r1 = circle1->getRadius();
    double r2 = circle2->getRadius();
    const auto pc1 = circle1->getCenter();
    const auto pc2 = circle2->getCenter();

    double val1 = pc1.x() + r1;
    double val2 = pc2.x() - r2;

    return val1 < val2;
}

bool GeoUtility::isOnRight(const MxArcPtr circle1, const MxArcPtr circle2)
{
    return !isOnLeft(circle1, circle2);
}

bool GeoUtility::isTopPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    double r = circle->getRadius();
    const auto pc = circle->getCenter();
    MxPoint top{ (pc.x()), static_cast<GPointNumType>(pc.y() + r) };

    return samePoint(pt, top, tol);
}

bool GeoUtility::isBotPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    double r = circle->getRadius();
    const auto pc = circle->getCenter();
    MxPoint bot{ (pc.x()), static_cast<GPointNumType>(pc.y() - r) };

    return samePoint(pt, bot, tol);
}

bool GeoUtility::isLeftPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    double r = circle->getRadius();
    const auto pc = circle->getCenter();
    MxPoint left{ static_cast<GPointNumType>(pc.x() - r), (pc.y()) };

    return samePoint(pt, left, tol);
}

bool GeoUtility::isRightPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    double r = circle->getRadius();
    const auto pc = circle->getCenter();
    MxPoint right{ static_cast<GPointNumType>(pc.x() + r), (pc.y()) };

    return samePoint(pt, right, tol);
}

bool GeoUtility::isVerticalTurningPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    return isTopPt(circle, pt, tol) || isBotPt(circle, pt, tol);
}

bool GeoUtility::isHorizontalTurningPt(const MxArcPtr circle, const MxPoint& pt, double tol)
{
    return isLeftPt(circle, pt, tol) || isRightPt(circle, pt, tol);
}

MxPoint GeoUtility::getCircleTurningPt(const MxArcPtr circle, CirclePos pos)
{
    int r = circle->getRadius();
    const auto pc = circle->getCenter();

    return getCircleTurningPt(pc, r, pos);
}

MxPoint GeoUtility::getCircleTurningPt(MxPoint pc, int r, CirclePos pos)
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

void GeoUtility::getCircleTurningPts(const MxArcPtr circle, std::vector<MxPoint>& pts)
{
    int r = circle->getRadius();
    const auto pc = circle->getCenter();

    getCircleTurningPts(pc, r, pts);
}

void GeoUtility::getCircleTurningPts(MxPoint pc, int r, std::vector<MxPoint>& pts)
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

MxSegPtr GeoUtility::calcTangent(const MxArcPtr circle, const MxPoint& pt)
{
    auto pc = circle->getCenter();
    double r = circle->getRadius();
    MxPoint dir = pt - pc;
    MxPoint extendedPt = extendPt(pc, dir, r);

    MxPoint rotatedPt;

    if (circle->getCCW())
    {
        rotatedPt = rotatePt90CW(extendedPt, pt);
    }
    else
    {
        rotatedPt = rotatePt90CCW(extendedPt, pt);
    }

    auto seg = makeSeg(pt, rotatedPt);
    return seg;
}

MxPoint GeoUtility::calcTangent(const MxPoint& pc, const MxPoint& ptOnArc, bool ccw)
{
    MxPoint dir = ptOnArc - pc;
    int len = 10 * DATA_UNIT;
    MxPoint extendedPt = extendPt(ptOnArc, dir, len);

    MxPoint rotatedPt;

    if (ccw)
    {
        rotatedPt = rotatePt90CCW(extendedPt, ptOnArc);
    }
    else
    {
        rotatedPt = rotatePt90CW(extendedPt, ptOnArc);
    }

    return { rotatedPt.x() - ptOnArc.x(), rotatedPt.y() - ptOnArc.y() };
}

MxPoint GeoUtility::midPt(const MxPoint& pt1, const MxPoint& pt2)
{
    return { (pt1.x() + pt2.x()) / 2, (pt1.y() + pt2.y()) / 2 };
}

bool GeoUtility::calcCenterByTangent(const MxPoint& ptOnArc, const MxPoint& tangent, bool ccw, double r,
    MxPoint& center)
{
    GeoDoublePoint normalizedDir = normalize(tangent);
    GeoDoublePoint rotatedVec;

    if (ccw)
    {
        rotatedVec = rotate90CCW(normalizedDir);
    }
    else
    {
        rotatedVec = rotate90CW(normalizedDir);
    }

    center.setX(ptOnArc.x() + rotatedVec.x * r);
    center.setY(ptOnArc.y() + rotatedVec.y * r);

    return true;
}

bool GeoUtility::calcTwoOuterTangent(MxArcPtr circle1, MxArcPtr circle2, MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2)
{
    auto c1 = circle1->getCenter();
    auto c2 = circle2->getCenter();
    double r1 = circle1->getRadius();
    double r2 = circle2->getRadius();

    return calcTwoOuterTangent(c1, r1, c2, r2, p1, p2, q1, q2);
}

bool GeoUtility::calcTwoOuterTangent(MxPoint c1, int r1, MxPoint c2, int r2, MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2)
{
    int coordinateTol = g_tol_2;
    double rTol = g_tol_2;

    double distPc2Pc = ptToPtDist(c1, c2);

    // one circle is in another
    if (r1 > r2 && distPc2Pc < r1)
    {
        if (r1 - distPc2Pc - r2 > 0)
        {
            return false;
        }
    }
    else if (r2 > r1 && distPc2Pc < r2)
    {
        if (r2 - distPc2Pc - r1 > 0)
        {
            return false;
        }
    }

    // special case: same radius; centers are on the same horizontal / vertical line.
    if (abs(r1 - r2) < rTol)
    {
        // vertical
        if (abs(c1.x() - c2.x()) < coordinateTol)
        {
            double y1 = c1.y();
            double y2 = c2.y();

            if (y1 < y2)
            {
                p1.setX(c1.x() - r1);
                p1.setY(c1.y());

                p2.setX(c2.x() - r2);
                p2.setY(c2.y());

                q1.setX(c1.x() + r1);
                q1.setY(c1.y());

                q2.setX(c2.x() + r2);
                q2.setY(c2.y());
            }
            else
            {
                q1.setX(c1.x() - r1);
                q1.setY(c1.y());

                q2.setX(c2.x() - r2);
                q2.setY(c2.y());

                p1.setX(c1.x() + r1);
                p1.setY(c1.y());

                p2.setX(c2.x() + r2);
                p2.setY(c2.y());
            }

            return true;
        }

        // horizontal
        if (abs(c1.y() - c2.y()) < coordinateTol)
        {
            double x1 = c1.x();
            double x2 = c2.x();

            if (x1 < x2)
            {
                p1.setX(c1.x());
                p1.setY(c1.y() + r1);

                p2.setX(c2.x());
                p2.setY(c2.y() + r2);

                q1.setX(c1.x());
                q1.setY(c1.y() - r1);

                q2.setX(c2.x());
                q2.setY(c2.y() - r2);
            }
            else
            {
                q1.setX(c1.x());
                q1.setY(c1.y() + r1);

                q2.setX(c2.x());
                q2.setY(c2.y() + r2);

                p1.setX(c1.x());
                p1.setY(c1.y() - r1);

                p2.setX(c2.x());
                p2.setY(c2.y() - r2);
            }

            return true;
        }

        // normal case
        MxPoint rotatedVec;

        MxPoint pc2pcVec{ c2.x() - c1.x(), c2.y() - c1.y() };

        auto leftRotatedVec = rotate90CCW(pc2pcVec);
        auto rightRotatedVec = rotate90CW(pc2pcVec);

        {
            GeoDoublePoint normalizedVec = normalize(leftRotatedVec);

            MxPoint tangentPt1{
                static_cast<GPointNumType>(c1.x() + normalizedVec.x * r1),
                static_cast<GPointNumType>(c1.y() + normalizedVec.y * r1)
            };
            MxPoint tangentPt2{
                static_cast<GPointNumType>(c2.x() + normalizedVec.x * r2),
                static_cast<GPointNumType>(c2.y() + normalizedVec.y * r2)
            };
            p1 = tangentPt1;
            p2 = tangentPt2;
        }

        {
            GeoDoublePoint normalizedVec = normalize(rightRotatedVec);

            MxPoint tangentPt1{
                static_cast<GPointNumType>(c1.x() + normalizedVec.x * r1),
                static_cast<GPointNumType>(c1.y() + normalizedVec.y * r1)
            };
            MxPoint tangentPt2{
                static_cast<GPointNumType>(c2.x() + normalizedVec.x * r2),
                static_cast<GPointNumType>(c2.y() + normalizedVec.y * r2)
            };
            q1 = tangentPt1;
            q2 = tangentPt2;
        }

        return true;
    }

    // normal case
    double deltaRadius = abs(r1 - r2);
    double alpha = acos(deltaRadius / distPc2Pc);

    MxPoint leftRotatedVec;
    MxPoint rightRotatedVec;
    if (r1 > r2)
    {
        MxPoint c2c{ c2.x() - c1.x(), c2.y() - c1.y() };

        leftRotatedVec = rotateCCW(c2c, alpha);
        rightRotatedVec = rotateCW(c2c, alpha);
    }
    else
    {
        MxPoint c2c{ c1.x() - c2.x(), c1.y() - c2.y() };

        leftRotatedVec = rotateCW(c2c, alpha);
        rightRotatedVec = rotateCCW(c2c, alpha);
    }

    {
        GeoDoublePoint normalizedVec = normalize(leftRotatedVec);

        MxPoint tangentPt1{
            static_cast<GPointNumType>(c1.x() + normalizedVec.x * r1),
            static_cast<GPointNumType>(c1.y() + normalizedVec.y * r1)
        };

        MxPoint tangentPt2{
            static_cast<GPointNumType>(c2.x() + normalizedVec.x * r2),
            static_cast<GPointNumType>(c2.y() + normalizedVec.y * r2)
        };

        p1 = tangentPt1;
        p2 = tangentPt2;
    }

    {
        GeoDoublePoint normalizedVec = normalize(rightRotatedVec);

        MxPoint tangentPt1{
            static_cast<GPointNumType>(c1.x() + normalizedVec.x * r1),
            static_cast<GPointNumType>(c1.y() + normalizedVec.y * r1)
        };

        MxPoint tangentPt2{
            static_cast<GPointNumType>(c2.x() + normalizedVec.x * r2),
            static_cast<GPointNumType>(c2.y() + normalizedVec.y * r2)
        };

        q1 = tangentPt1;
        q2 = tangentPt2;
    }

    return true;
}

bool GeoUtility::calcValidOuterTangent(MxPoint ptOnArc1, MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2,
    MxPoint tangentPt1, MxPoint tangentPt2)
{
    MxPoint p1;
    MxPoint p2;
    MxPoint q1;
    MxPoint q2;
    [[maybe_unused]] bool ok = GeoUtility::calcTwoOuterTangent(c1, r1, c2, r2, p1, p2, q1, q2);

    [[maybe_unused]] double ang1 = GeoUtility::calcSweepAngle(ptOnArc1, p1, c1, ccw1);
    [[maybe_unused]] double ang2 = GeoUtility::calcSweepAngle(ptOnArc1, q1, c1, ccw1);

    return false;
}

// 默认两圆相离,求外公切线
// 此时已切割的circle1，可以调整起始点，但是不能调整方向。
// 选择与circle1方向一致的那一条公切线
// https://blog.csdn.net/sinat_32560085/article/details/106390974
bool GeoUtility::calcOuterTangent(const MxArcPtr circle1, const MxArcPtr circle2, MxPoint& p1, MxPoint& p2)
{
    int coordinateTol = g_tol_2;
    double rTol = g_tol_2;

    auto c1 = circle1->getCenter();
    auto c2 = circle2->getCenter();
    double r1 = circle1->getRadius();
    double r2 = circle2->getRadius();
    bool ccw1 = circle1->getCCW();

    // special case: same radius; centers are on the same horizontal / vertical line.
    if (abs(r1 - r2) < rTol)
    {
        // vertical
        if (abs(c1.x() - c2.x()) < coordinateTol)
        {
            double y1 = circle1->getCenter().y();
            double y2 = circle2->getCenter().y();

            if ((ccw1 && y1 < y2) || (!ccw1 && y1 > y2))
            {
                p1.setX(c1.x() + r1);
                p1.setY(c1.y());

                p2.setX(c2.x() + r2);
                p2.setY(c2.y());
            }
            else
            {
                p1.setX(c1.x() - r1);
                p1.setY(c1.y());

                p2.setX(c2.x() - r2);
                p2.setY(c2.y());
            }

            return true;
        }

        // horizontal
        if (abs(c1.y() - c2.y()) < coordinateTol)
        {
            double x1 = circle1->getCenter().x();
            double x2 = circle2->getCenter().x();

            if ((ccw1 && x1 < x2) || (!ccw1 && x1 > x2))
            {
                p1.setX(c1.x());
                p1.setY(c1.y() - r1);

                p2.setX(c2.x());
                p2.setY(c2.y() - r2);
            }
            else
            {
                p1.setX(c1.x());
                p1.setY(c1.y() + r1);

                p2.setX(c2.x());
                p2.setY(c2.y() + r2);
            }

            return true;
        }
        MxPoint rotatedVec;

        MxPoint pc2pcVec = c2 - c1;
        if (ccw1)
        {
            rotatedVec = rotate90CW(pc2pcVec);
        }
        else
        {
            rotatedVec = rotate90CCW(pc2pcVec);
        }

        GeoDoublePoint normalizedVec = normalize(rotatedVec);

        MxPoint tangentPt1{
            static_cast<GPointNumType>(c1.x() + normalizedVec.x * r1),
            static_cast<GPointNumType>(c1.y() + normalizedVec.y * r1)
        };
        MxPoint tangentPt2{
            static_cast<GPointNumType>(c2.x() + normalizedVec.x * r2),
            static_cast<GPointNumType>(c2.y() + normalizedVec.y * r2)
        };
        p1 = tangentPt1;
        p2 = tangentPt2;

        return true;
    }

    double distPc2Pc = ptToPtDist(c1, c2);
    double deltaRadius = abs(r1 - r2);
    double alpha = acos(deltaRadius / distPc2Pc);

    MxPoint bigPc2SmallPc;
    MxPoint bigPc;
    MxPoint smallPc;
    double bigR;
    double smallR;

    if (r1 > r2)
    {
        bigPc2SmallPc = c2 - c1;

        bigPc = c1;
        smallPc = c2;
        bigR = r1;
        smallR = r2;

        ccw1 = circle1->getCCW();
    }
    else
    {
        bigPc2SmallPc = c1 - c2;

        bigPc = c2;
        smallPc = c1;
        bigR = r2;
        smallR = r1;

        ccw1 = circle2->getCCW();
    }

    MxPoint rotatedVec;
    if (ccw1 && r1 > r2)
    {
        rotatedVec = rotateCW(bigPc2SmallPc, alpha);
    }
    else
    {
        rotatedVec = rotateCCW(bigPc2SmallPc, alpha);
    }

    GeoDoublePoint normalizedVec = normalize(rotatedVec);

    MxPoint bigCircleTangentPt{
        static_cast<GPointNumType>(bigPc.x() + normalizedVec.x * bigR),
        static_cast<GPointNumType>(bigPc.y() + normalizedVec.y * bigR)
    };
    MxPoint smallCircleTangentPt{
        static_cast<GPointNumType>(smallPc.x() + normalizedVec.x * smallR),
        static_cast<GPointNumType>(smallPc.y() + normalizedVec.y * smallR)
    };

    if (r1 > r2)
    {
        p1 = bigCircleTangentPt;
        p2 = smallCircleTangentPt;
    }
    else
    {
        p2 = bigCircleTangentPt;
        p1 = smallCircleTangentPt;
    }

    return true;
}

// 计算两个圆的内公切线
// https://blog.csdn.net/sinat_32560085/article/details/106390974
bool GeoUtility::calcInnerTangent(const MxArcPtr circle1, const MxArcPtr circle2, bool pt1OnPc2PcLeft, MxPoint& p1,
    MxPoint& p2)
{
    //double tol = g_tol_angle_zero;

    auto c1 = circle1->getCenter();
    auto c2 = circle2->getCenter();
    double r1 = circle1->getRadius();
    double r2 = circle2->getRadius();

    double distPc2Pc = ptToPtDist(c1, c2);
    if (abs(distPc2Pc) < r1 + r2)
    {
        return false;
    }

    double distPc1ToTwoInnerTangentIntersection = distPc2Pc * r1 / (r1 + r2);
    double alpha = acos(r1 / distPc1ToTwoInnerTangentIntersection);
    //alpha = acos((r1 + r2) / distPc2Pc);

    MxPoint pc1ToPc2Vec = c2 - c1;

    GeoDoublePoint normalizedVec = normalize(pc1ToPc2Vec);
    GeoDoublePoint reversedNormalizedVec = reverseDir(normalizedVec);

    GeoDoublePoint rotatedVec1;
    GeoDoublePoint rotatedVec2;
    if (pt1OnPc2PcLeft)
    {
        rotatedVec1 = rotateCCW(normalizedVec, alpha);
        rotatedVec2 = rotateCCW(reversedNormalizedVec, alpha);
    }
    else
    {
        rotatedVec1 = rotateCW(normalizedVec, alpha);
        rotatedVec2 = rotateCW(reversedNormalizedVec, alpha);
    }

    p1.setX(c1.x() + rotatedVec1.x * r1);
    p1.setY(c1.y() + rotatedVec1.y * r1);
    p2.setX(c2.x() + rotatedVec2.x * r2);
    p2.setY(c2.y() + rotatedVec2.y * r2);

    return true;
}

std::optional<MxArcPtr> GeoUtility::calcOuterTangentCircle(MxArcPtr circle, const MxPoint& ptOnArc, const MxPoint& dir, double r)
{
    auto pc1 = circle->getCenter();
    double r1 = circle->getRadius();

    MxPoint pc1ToPtVec = ptOnArc - pc1;

    GeoDoublePoint normalizedVec = normalize(pc1ToPtVec);

    double len = r1 + r;
    MxPoint pc2{
        static_cast<GPointNumType>(pc1.x() + normalizedVec.x * len),
        static_cast<GPointNumType>(pc1.y() + normalizedVec.y * len)
    };

    MxPoint ptOnTangentVec = ptOnArc + dir;
    MxPoint pc1ToPtOnTangentVec = ptOnTangentVec - pc1;

    MxPoint ptOnTangentVecToPc2 = pc2 - ptOnTangentVec;
    bool onPc2PcLeft = crossProduct(pc1ToPtOnTangentVec, ptOnTangentVecToPc2) < 0;

    auto newCircle = new ElementArc();
    newCircle->getCenter() = pc2;
    newCircle->getStart() = ptOnArc;
    newCircle->getEnd() = ptOnArc;
    newCircle->setRadius(r);
    newCircle->setCCW((onPc2PcLeft ? 0 : 1));

    return newCircle;
}

std::optional<MxArcPtr> GeoUtility::calcInnerTangentCircle(MxArcPtr circle, const MxPoint& ptOnArc, const MxPoint& dir, double r)
{
    auto pc1 = circle->getCenter();
    double r1 = circle->getRadius();

    MxPoint pc1ToPtVec = ptOnArc - pc1;

    GeoDoublePoint normalizedVec = normalize(pc1ToPtVec);
    double len = r1 - r;
    MxPoint pc2{
        static_cast<GPointNumType>(pc1.x() + normalizedVec.x * len),
        static_cast<GPointNumType>(pc1.y() + normalizedVec.y * len)
    };

    MxPoint ptOnTangentVec = ptOnArc + dir;
    MxPoint pc1ToPtOnTangentVec = ptOnTangentVec - pc1;
    MxPoint ptOnTangentVecToPc2 = pc2 - ptOnTangentVec;

    bool onPc2PcLeft = (crossProduct(pc1ToPtOnTangentVec, ptOnTangentVecToPc2) < 0);

    auto newCircle = new ElementArc();
    newCircle->getCenter() = pc2;
    newCircle->getStart() = ptOnArc;
    newCircle->getEnd() = ptOnArc;
    newCircle->setRadius(r);
    newCircle->setCCW((onPc2PcLeft ? 0 : 1));

    return newCircle;
}

bool GeoUtility::locateCircle2CutPoint(const MxArcPtr circle2, const MxArcPtr circle3, bool bCircle3Valid,
    MxSegPtr circle1TangentSeg, MxPoint& cutPt)
{
    //if (bCircle3Valid)
#if 0
    if (0)
    {
        MxPoint c2c3Tp1;
        MxPoint c2c3Tp1_2;
        bool pc2OnCoTangentLeft = true;
        bool ok = calcInnerTangent(circle2, circle3, pc2OnCoTangentLeft, c2c3Tp1, c2c3Tp1_2);

        bool onLeft1 = ptOnLineLeft(circle2->m_ptArcList[PT_CENTER], circle1TangentSeg.ptStart, circle1TangentSeg.ptEnd);
        bool onLeft2 = ptOnLineLeft(c2c3Tp1, circle1TangentSeg.ptStart, circle1TangentSeg.ptEnd);
        // 在同一边，拐弯的余地大一些
        if ((onLeft1 && onLeft2) || (!onLeft1 && !onLeft2))
        {
            cutPt = c2c3Tp1;
            return true;
        }

        {
            MxPoint c2c3Tp2;
            MxPoint c2c3Tp2_2;
            pc2OnCoTangentLeft = false;
            ok = calcInnerTangent(circle2, circle3, pc2OnCoTangentLeft, c2c3Tp2, c2c3Tp2_2);

            bool onLeft1 = ptOnLineLeft(circle2->m_ptArcList[PT_CENTER], circle1TangentSeg.ptStart, circle1TangentSeg.ptEnd);
            bool onLeft2 = ptOnLineLeft(c2c3Tp1, circle1TangentSeg.ptStart, circle1TangentSeg.ptEnd);
            if ((onLeft1 && onLeft2) || (!onLeft1 && !onLeft2))
            {
                cutPt = c2c3Tp2;
                return true;
            }
        }

        return false;
    }
#endif

    MxPoint ps;
    MxPoint pe;
    getLineEnds(circle1TangentSeg, ps, pe);
    bool onLeft = ptOnLineLeft(circle2->getCenter(), ps, pe);

    if (onLeft)
    {
        cutPt = getCircleTurningPt(circle2, CIRCLE_POS_BOT);
    }
    else
    {
        cutPt = getCircleTurningPt(circle2, CIRCLE_POS_BOT);
    }

    return true;
}

bool GeoUtility::isSegCutCircle(const MxPoint& pt1, const MxPoint& pt2, const MxArcPtr circle)
{
    if (isPtInCircle(pt1, circle) || isPtInCircle(pt2, circle))
    {
        return true;
    }

    return isLineCircleInter(pt1, pt2, circle);
}

bool GeoUtility::isSegCutCircle(const MxPoint& pt1, const MxPoint& pt2, const MxCirclePtr circle)
{
    if (isPtInCircle(pt1, circle) || isPtInCircle(pt2, circle))
    {
        return true;
    }

    return isLineCircleInter(pt1, pt2, circle);
}

bool GeoUtility::isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, const MxArcPtr circle)
{
    double r = circle->getRadius();
    auto pc = circle->getCenter();
    return isLineCircleInter(pt1, pt2, pc, r);
}

bool GeoUtility::isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, const ElementCircle* circle)
{
    double r = circle->getRadius();
    auto pc = circle->getCenter();
    return isLineCircleInter(pt1, pt2, pc, r);
}

bool GeoUtility::isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, const MxPoint& pc, int r, bool asSeg)
{
    double pcToLineDist;
    MxPoint foot;

    //double len = ptToPtDist(pt1, pt2);

    [[maybe_unused]] bool ok = calcFootOnSeg(pc, pt1, pt2, foot, pcToLineDist);

    double tol = g_tol_2;
    if (pcToLineDist >= r || abs(pcToLineDist - r) < tol)
    {
        return false;
    }

    if (asSeg && isPtOnSeg(foot, pt1, pt2))
    {
        return true;
    }

    return false;
}

bool GeoUtility::getLineEnds(MxSegPtr pLine, MxPoint& ps, MxPoint& pe)
{
    auto pSeg = pLine;
    if (pSeg && pSeg->GetPtListCount() > 0)
    {
        ps = pSeg->GetPtListNode(0);
        pe = pSeg->GetPtListNode(1);
        return true;
    }

    return false;
}

MxPoint GeoUtility::getLinePs(CLineEx* pLine)
{
#if USE_ONE_DEF_HEADER
#else
    return toMPoint(pLine->GetQpt1());
#endif
}

MxPoint GeoUtility::getLinePe(CLineEx* pLine)
{
#if USE_ONE_DEF_HEADER
#else
    return toMPoint(pLine->GetQpt2());
#endif
}

bool GeoUtility::isStrictInclude(CRectEx& box1, CRectEx& box2)
{
    int minX1 = box1.Xmin;
    int minY1 = box1.Ymin;
    int maxX1 = box1.Xmax;
    int maxY1 = box1.Ymax;
    int minX2 = box2.Xmin;
    int minY2 = box2.Ymin;
    int maxX2 = box2.Xmax;
    int maxY2 = box2.Ymax;

    if (minX2 > minX1 && minX2 < maxX1 && maxX2 > minX1 && maxX2 < maxX1 &&
        minY2 > minY1 && minY2 < maxY1 && maxY2 > minY1 && maxY2 < maxY1)
    {
        return true;
    }

    return false;
}

bool GeoUtility::isTouchOneEdge(CRectEx& box1, CRectEx& box2)
{
    int minX1 = box1.Xmin;
    int minY1 = box1.Ymin;
    int maxX1 = box1.Xmax;
    int maxY1 = box1.Ymax;
    int minX2 = box2.Xmin;
    int minY2 = box2.Ymin;
    int maxX2 = box2.Xmax;
    int maxY2 = box2.Ymax;

    if (minX1 == maxX2 || minX2 == maxX1)
    {
        if (minY1 == minY2 && maxY1 == maxY2)
        {
            return true;
        }
        return false;
    }

    if (minY1 == maxY2 || minY2 == maxY1)
    {
        if (minX1 == minX2 && maxX1 == maxX2)
        {
            return true;
        }
        return false;
    }

    return false;
}

SegRel GeoUtility::sameSeg(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22)
{
    if (samePoint(p11, p21) && samePoint(p12, p22))
    {
        return SEG_REL_SAME;
    }

    if (samePoint(p11, p22) && samePoint(p12, p21))
    {
        return SEG_REL_REVERSE;
    }

    return SEG_REL_DIFFERENT;
}

// calc box to box relation
// 计算box与box的包含关系
MBBoxRel GeoUtility::calcBoxRel(MBBox& box1, MBBox& box2)
{
    if (box1.minX > box2.maxX || box1.maxX < box2.minX || box1.minY > box2.maxY || box1.maxY < box2.minY)
    {
        return BOX_REL_DISJOINT;
    }

    if (box1.minX <= box2.minX && box1.minY <= box2.minY && box1.maxX >= box2.maxX && box1.maxY >= box2.maxY)
    {
        return BOX_REL_COVER;
    }

    if (box2.minX <= box1.minX && box2.minY <= box1.minY && box2.maxX >= box1.maxX && box2.maxY >= box1.maxY)
    {
        return BOX_REL_WITHIN;
    }

    if (fabs(box2.minX - box1.minX) < ZERO &&
        fabs(box2.minY - box1.minY) < ZERO &&
        fabs(box2.maxX - box1.maxX) < ZERO &&
        fabs(box2.maxY - box1.maxY) < ZERO)
    {
        return BOX_REL_SAME;
    }

    return BOX_REL_INTER;
}

ElementPolyline* GeoUtility::makePolyline(std::vector<MxPoint>& pointList)
{
    auto ptr = new ElementPolyline();
    for (auto& pt : pointList)
    {
        ptr->AddPoint(pt);
    }

    return ptr;
}

// 计算与线段相切的四分之一圆弧。 atFront：切点在起始点/终点处
MxArcPtr GeoUtility::calcQuarterArc(const MxPoint& ps, const MxPoint& pe, double r, bool ccw, bool atFront)
{
    MxArcPtr arc;

    if (atFront)
    {
        arc = calcQuarterArcAtFront(ps, pe, r, ccw);
    }
    else
    {
        arc = calcQuarterArcAtFront(pe, ps, r, !ccw);
        arc = reverseArc(arc);
    }

    return arc;
}

// 计算与线段相切的四分之一圆弧。 切点在起始点处
MxArcPtr GeoUtility::calcQuarterArcAtFront(const MxPoint& ps, const MxPoint& pe, double r, bool ccw)
{
    MxPoint pc1ToPc2Vec{ pe.x() - ps.x(),  pe.y() - ps.y() };
    GeoDoublePoint segNorDir = normalize(pc1ToPc2Vec);

    MxPoint segDir{ static_cast<int>(segNorDir.x * r), static_cast<int>(segNorDir.y * r) };

    MxPoint rotatedVec;
    if (ccw)
    {
        rotatedVec = rotate90CCW(segDir);
    }
    else
    {
        rotatedVec = rotate90CW(segDir);
    }

    MxPoint pc{ pe.x() + rotatedVec.x(), pe.y() + rotatedVec.y() };
    MxPoint pcToSegPe{ pe.x() - pc.x(),  pe.y() - pc.y() };

    MxPoint pcToPe;
    if (ccw)
    {
        pcToPe = rotate90CCW(pcToSegPe);
    }
    else
    {
        pcToPe = rotate90CW(pcToSegPe);
    }

    MxPoint localPe{ pc.x() + pcToPe.x(),  pc.y() + pcToPe.y() };
    MxPoint localPs = pe;

    MxArcPtr arc = makeArc(pc, localPe, localPs, r, ccw);
    return arc;
}

// 生成一条弧线，并计算起始点终点，起始角度，终止角度
MxArcPtr GeoUtility::makeArc(const MxPoint pc, const MxPoint ps, const MxPoint pe, double r, bool ccw)
{
    auto pArc = new ElementArc();

    int localR;
    MPoint midPt;
    calcArcMidPtAndR(ps, pe, pc, ccw, midPt, localR);

    pArc->setStart(ps);
    pArc->setEnd(pe);
    pArc->setCenter(pc);
    pArc->setMiddle(midPt);
    pArc->setCCW(ccw);
    pArc->setRadius(r);

    double startAngInRad = calcPtsAngle(ps, pc);
    double endAngInRad = calcPtsAngle(pe, pc);
    pArc->m_dAngleStart = startAngInRad;
    pArc->m_dAngleEnd = endAngInRad;

    freezeElement(pArc);

    return pArc;
}

MxArcPtr GeoUtility::makeArcAndCalcPts(const MxPoint pc, const MxPoint ps, const MxPoint pe, double r, bool ccw)
{
    ElementArc* pArc = makeArc(pc, ps, pe, r, ccw);

    MxPoint pm;
    int r0;
    [[maybe_unused]] bool ok = calcArcMidPtAndR(ps, pe, pc, ccw, pm, r0);
    pArc->setMiddle(pm);

    std::vector<MxPoint> stdPts;
    if (samePoint(ps, pe))
    {
        double anglePerStep = GEO_PI / 50;
        stdPts = arcToPointsStdBySpan(pc, r, ps, pe, ccw, anglePerStep);
    }
    else
    {
        int nPiece = 5;
        stdPts = arcToPointsStdByPiece(pc, r, ps, pe, ccw, nPiece);
    }

    QVector<MxPoint> tPoints;
    for (auto& pt : stdPts)
    {
        tPoints.push_back(pt);
    }

    pArc->setPoints(tPoints);
    pArc->m_cDrawStep = -2;

    return pArc;
}

MxArcPtr GeoUtility::makeArcAndCalcPtsBySpan(const MxPoint pc, const MxPoint ps, const MxPoint pe, double r, bool ccw,
    double anglePerStep)
{
    ElementArc* pArc = makeArc(pc, ps, pe, r, ccw);

    MxPoint pm;
    int r0;
    [[maybe_unused]] bool ok = calcArcMidPtAndR(ps, pe, pc, ccw, pm, r0);
    pArc->setMiddle(pm);

    auto stdPts = arcToPointsStdBySpan(pc, r, ps, pe, ccw, anglePerStep);

    QVector<MxPoint> tPoints;
    for (auto& pt : stdPts)
    {
        tPoints.push_back(pt);
    }

    pArc->setPoints(tPoints);
    pArc->m_cDrawStep = -2;

    return pArc;
}

MxArcPtr GeoUtility::makeArcAndCalcPtsByPiece(const MxPoint pc, const MxPoint ps, const MxPoint pe, double r, bool ccw,
    int nPiece)
{
    ElementArc* pArc = makeArc(pc, ps, pe, r, ccw);

    MxPoint pm;
    int r0;
    [[maybe_unused]] bool ok = calcArcMidPtAndR(ps, pe, pc, ccw, pm, r0);
    pArc->setMiddle(pm);

    auto stdPts = arcToPointsStdByPiece(pc, r, ps, pe, ccw, nPiece);

    QVector<MxPoint> tPoints;
    for (auto& pt : stdPts)
    {
        tPoints.push_back(pt);
    }

    pArc->setPoints(tPoints);
    pArc->m_cDrawStep = -2;

    return pArc;
}

// 调整圆的起始点，以及相应的起始角，终止角
bool GeoUtility::adjustFullArcStart(MxArcPtr circle, const MxPoint& pt)
{
    circle->getStart() = pt;
    circle->getEnd() = pt;

    double startAngInRad = calcPtsAngle(circle->getStart(), circle->getCenter());
    circle->m_dAngleStart = startAngInRad;
    circle->m_dAngleEnd = circle->m_dAngleStart;

    circle->setStart(pt);
    circle->setEnd(pt);

    return true;
}

bool GeoUtility::adjustCircleStart(MxCirclePtr circle, const MxPoint& pt)
{
    //circle->getStart() = pt;
    //double startAngInRad = calcPtsAngle(circle->getStart(), circle->getCenter());
    //circle->m_dAngleStart = startAngInRad;
    //circle->m_dAngleEnd = circle->m_dAngleStart;

    circle->setStart(pt);

    return true;
}

// 点到点距离的平方
double GeoUtility::sqrtDistPtToPt(const MxPoint& p1, const MxPoint& p2)
{
    double deltaX = p1.x() - p2.x();
    double deltaY = p1.y() - p2.y();

    return deltaX * deltaX + deltaY * deltaY;
}

bool GeoUtility::adjustCirclePsAndClock(MxArcPtr circle, const MxPoint& tp1, const MxPoint& tp2)
{
    adjustFullArcStart(circle, tp1);
    bool pcOnSegLeft = ptOnLineLeft(circle->getCenter(), tp1, tp2);
    circle->setCCW(pcOnSegLeft);

    return true;
}

bool GeoUtility::adjustCirclePsAndClock(MxArcPtr circle, const MxPoint& pt, bool ccw)
{
    adjustFullArcStart(circle, pt);
    circle->setCCW(ccw);

    return true;
}

// 按照p1p2所示方向，调整圆的方向
bool GeoUtility::adjustClock(MxArcPtr circle, const MxPoint& p1, const MxPoint& p2)
{
    auto pc = circle->getCenter();
    MxPoint vec1{ p1.x() - pc.x(), p1.y() - pc.y() };
    MxPoint vec2{ p2.x() - pc.x(), p2.y() - pc.y() };

    if (crossProduct(vec1, vec2) > 0)
    {
        circle->setCCW(true);
    }
    else
    {
        circle->setCCW(false);
    }

    return true;
}

// 根据圆上的两个切点，以及相应的切线，求两切点之间的圆弧
bool GeoUtility::calcArcByTangents(const MxPoint& pt1, const MxPoint& pt2, const GeoDoublePoint& dir1,
    const GeoDoublePoint& dir2, MxArcPtr* edge)
{
    MxPoint pt1ToPt2{ pt2.x() - pt1.x(), pt2.y() - pt1.y() };
    GeoDoublePoint normalizedDir = normalize(pt1ToPt2);
    GeoDoublePoint dDir1{ dir1.x, dir1.y };
    double cosValue = abs(dotProduct(dDir1, normalizedDir));
    double sinValue = sqrt(1 - cosValue * cosValue);

    double dist = ptToPtDist(pt1, pt2);
    double halfStringLen = dist / 2;
    double r = halfStringLen / sinValue;

    MxPoint ptOnDir2{ static_cast<int>(pt2.x() + dir2.x), static_cast<int>(pt2.y() + dir2.y) };
    bool pt2OnDir1Left = ptOnLineLeft(pt1, pt2, ptOnDir2);

    GeoDoublePoint rotatedVec;
    if (pt2OnDir1Left)
    {
        rotatedVec = rotate90CCW(dir2);
    }
    else
    {
        rotatedVec = rotate90CW(dir2);
    }

    GeoDoublePoint normalizedVec = normalize(rotatedVec);
    MxPoint center{ static_cast<int>(pt2.x() + normalizedVec.x * r), static_cast<int>(pt2.y() + normalizedVec.y * r) };

    bool ccw = pt2OnDir1Left;
    *edge = makeArc(center, pt1, pt2, r, ccw);

    return true;
}

double GeoUtility::ptToLineDist(const MxPoint& pt, const MxPoint& pt1, const MxPoint& pt2)
{
    LineGeneral line = twoPtsToLine(pt1, pt2);
    double dist = ptToLineDist(pt, line);
    return dist;
}

double GeoUtility::ptToLineDist(const MxPoint& pt, const LineGeneral& line)
{
    double A = line.A;
    double B = line.B;
    double C = line.C;
    double x0 = pt.x();
    double y0 = pt.y();

    double tol = g_tol_angle_zero;
    double dist = 0;

    // horizontal (下方为负）
    if (abs(A) < tol)
    {
        dist = pt.y() - line.pt1.y();
        if (line.pt1.x() > line.pt2.x())
        {
            dist *= -1;
        }

        return dist;
    }

    // vertical (左侧为负）
    if (abs(B) < tol)
    {
        dist = pt.x() - line.pt1.x();
        if (line.pt1.y() > line.pt2.y())
        {
            dist *= -1;
        }

        return dist;
    }

    bool pt2OnDir1Left = ptOnLineLeft(line.pt1, line.pt2, pt);
    dist = abs(A * x0 + B * y0 + C) / line.rootAB;
    if (pt2OnDir1Left)
    {
        dist *= -1;
    }

    return dist;
}

std::pair<double, MxPoint> GeoUtility::ptToSegDist(const MxPoint& pt, const MxPoint& pt1, const MxPoint& pt2)
{
    MxPoint vecAB(pt2.x() - pt1.x(), pt2.y() - pt1.y());
    MxPoint vecAP(pt.x() - pt1.x(), pt.y() - pt1.y());
    double len2AB = vecAB.x() * vecAB.x() + vecAB.y() * vecAB.y();

    if (len2AB < 1e-6)
    {
        auto dist = ptToPtDist(pt, pt1);
        return { dist, pt1 };
    }

    double t = (vecAP.x() * vecAB.x() + vecAP.y() * vecAB.y()) / len2AB;
    t = std::max(0.0, std::min(1.0, t));
    auto closest = MxPoint(pt1.x() + t * vecAB.x(), pt1.y() + t * vecAB.y());

    auto dist = ptToPtDist(pt, closest);
    return { dist, closest };
}

std::tuple<double, int, int, MxPoint> GeoUtility::twoPtsToPointsDist(const MxPoint& pt1, const MxPoint& pt2,
    const std::vector<MxPoint>& pts)
{
    std::tuple<double, int, int, MxPoint> tp;

    size_t s = pts.size();
    if (s < 2)
    {
        return tp;
    }

    auto minDist = std::numeric_limits<double>::max();

    for (size_t i = 0; i < s - 1; i++)
    {
        auto loopPt1 = pts[i];
        auto loopPt2 = pts[i + 1];

        std::pair<double, MxPoint> pr1 = ptToSegDist(pt1, loopPt1, loopPt2);
        std::pair<double, MxPoint> pr2 = ptToSegDist(pt2, loopPt1, loopPt2);

        double d1 = pr1.first;
        double d2 = pr2.first;

        if (d1 < d2)
        {
            if (d1 < minDist)
            {
                minDist = d1;

                std::get<0>(tp) = d1;
                std::get<1>(tp) = 0;
                std::get<2>(tp) = (int)i;
                std::get<3>(tp) = pr1.second;
            }
        }
        else
        {
            if (d2 < minDist)
            {
                minDist = d2;

                std::get<0>(tp) = d2;
                std::get<1>(tp) = 1;
                std::get<2>(tp) = (int)i;
                std::get<3>(tp) = pr1.second;
            }
        }
    }

    return tp;
}

std::tuple<double, int, int, MxPoint> GeoUtility::twoPtsToPointsDist(const MxPoint& pt1, const MxPoint& pt2,
    const QVector<MxPoint>& pts)
{
    std::vector<MxPoint> stdVec(pts.begin(), pts.end());

    return twoPtsToPointsDist(pt1, pt2, stdVec);
}

std::pair<double, MxPoint> GeoUtility::ptToArcDist(const MxPoint& pt, const MxPoint& ps, const MxPoint& pe,
    const MxPoint& pc, bool ccw, int r)
{
    if (bool bPtInArcRange = isPtInArcRange(pt, ps, pe, pc, ccw, r))
    {
        auto dist = ptToPtDist(pt, pc);
        MxPoint dir{ pt.x() - pc.x(), pt.y() - pc.y() };
        MxPoint closest = extendPt(pc, dir, r);

        return { abs(dist - r), closest };
    }

    auto dist1 = ptToPtDist(pt, ps);
    auto dist2 = ptToPtDist(pt, pe);

    if (dist1 < dist2)
    {
        return { dist1, ps };
    }

    return { dist2, pe };
}

std::pair<double, MxPoint> GeoUtility::ptToCircleDist(const MxPoint& pt, const MxPoint& pc, int r)
{
    MxPoint dir{ pt.x() - pc.x(), pt.y() - pc.y() };

    MxPoint ptOnArc = GeoUtility::extendPt(pc, dir, r);
    double d = GeoUtility::ptToPtDist(pt, pc);

    return { r - d, ptOnArc };
}

bool GeoUtility::isPtInArcRange(const MxPoint& pt, const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw,
    int r)
{
    double angle1 = calcPtToPtAngle(ps, pc);
    double angle2 = calcPtToPtAngle(pe, pc);
    double angle = calcPtToPtAngle(pt, pc);

    // not cross zero angle
    if (ccw && angle2 > angle1)
    {
        return angle >= angle1 && angle <= angle2;
    }

    if (!ccw && angle1 > angle2)
    {
        return angle >= angle2 && angle <= angle1;
    }

    // crossing zero angle
    if (ccw && angle2 < angle1)
    {
        return !(angle >= angle2 && angle <= angle1);
    }

    if (!ccw && angle2 > angle1)
    {
        return !(angle >= angle1 && angle <= angle2);
    }

    return false;
}

LineGeneral GeoUtility::twoPtsToLine(const MxPoint& pt1, const MxPoint& pt2)
{
    double tol = g_tol_angle_zero;
    double x1 = pt1.x();
    double y1 = pt1.y();
    double x2 = pt2.x();
    double y2 = pt2.y();

    double A = y2 - y1;
    double B = x1 - x2;
    double C = x2 * y1 - x1 * y2;

    LineGeneral line;
    line.A = A;
    line.B = B;
    line.C = C;
    if (abs(x1 - x2) < tol)
    {
        line.dirType = AXIS_Y;
    }
    else if (abs(y1 - y2) < tol)
    {
        line.dirType = AXIS_X;
    }
    else
    {
        line.dirType = AXIS_OTHER;
    }

    line.dir = { pt2.x() - pt1.x(), pt2.y() - pt1.y() };
    line.pt1 = pt1;
    line.pt2 = pt2;

    return line;
}

// 生成一个圆
MxArcPtr GeoUtility::makeCircle(const MxPoint& pc, const MxPoint& ps, double r, bool ccw)
{
    MxArcPtr circle = makeArc(pc, ps, ps, r, ccw);

    return circle;
}

DCurves GeoUtility::explode(CDraw* pDraw)
{
    if (!pDraw)
    {
        return {};
    }

    DCurves results;

    auto drawType = pDraw->getDrawType();

    if (drawType == DRAWTYPE_GROUP)
    {
        auto pGroup = static_cast<CGroup*>(pDraw);
        if (pGroup)
        {
            auto groupList = pGroup->getGroupList();
            for (auto pGroupItem : groupList)
            {
                DCurves localCurves = explode(pGroupItem);
                results.insert(results.end(), localCurves.begin(), localCurves.end());
            }
        }
    }
    else if (drawType == DRAWTYPE_PIECE)
    {
        auto pPiece = static_cast<CPiece*>(pDraw);
        if (pPiece)
        {
            for (auto pPieceItem : pPiece->m_CurveList)
            {
                DCurves localCurves = explode(pPieceItem);
                results.insert(results.end(), localCurves.begin(), localCurves.end());
            }
        }
    }
    else
    {
        auto pCurve = static_cast<Curve*>(pDraw);
        if (pCurve)
        {
            results.push_back(pCurve);
        }
    }

    return results;
}

Curve* GeoUtility::firstEdge(CDraw* pDraw)
{
    if (!pDraw)
    {
        return nullptr;
    }
    auto drawType = pDraw->getDrawType();

    if (drawType == DRAWTYPE_GROUP)
    {
        auto pGroup = static_cast<CGroup*>(pDraw);
        if (pGroup)
        {
            auto groupList = pGroup->getGroupList();
            if (!groupList.empty())
            {
                return firstEdge(groupList[0]);
            }
        }
    }
    else if (drawType == DRAWTYPE_PIECE)
    {
        auto pPiece = static_cast<CPiece*>(pDraw);
        if (pPiece)
        {
            if (!pPiece->m_CurveList.empty())
            {
                return firstEdge(pPiece->m_CurveList[0]);
            }
        }
    }
    // else if (drawType == DRAWTYPE_CURVE)
    else if (drawType == DRAWTYPE_CURVE ||
        drawType == DRAWTYPE_CIRCLE ||
        drawType == DRAWTYPE_ELLIPSE ||
        drawType == DRAWTYPE_POINT
        )
    {
        auto pCurve = static_cast<Curve*>(pDraw);
        if (pCurve)
        {
            return pCurve;
        }
    }

    return nullptr;
}

std::vector<MxPoint> GeoUtility::arcToPointsByTol(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
    int tol)
{
    std::vector<MxPoint> results;

    if (tol <= 0)
    {
        return results;
    }

    double anglePerStep = 2 * acos((r * 1.0 - tol) * 1.0 / r);

    results = arcToPointsStd(pcx, pcy, r, startAng, endAng, ccw, anglePerStep);

    return results;
}

std::vector<MxPoint> GeoUtility::circleToPointsByTol(int pcx, int pcy, int r, double startAng, bool ccw, int tol)
{
    std::vector<MxPoint> results;

    if (tol <= 0)
    {
        return results;
    }

    double anglePerStep = 2 * acos((r * 1.0 - tol) * 1.0 / r);

    bool samePtAsFullCircle = true;

    results = arcToPointsStd(pcx, pcy, r, startAng, startAng + GEO_PI * 2, ccw, anglePerStep, samePtAsFullCircle);

    return results;
}

std::vector<MxPoint> GeoUtility::arcToPointsByTol(int pcx, int pcy, int r, int psx, int psy, int pex, int pey, bool ccw,
    int tol)
{
    MxPoint ps{ psx, psy };
    MxPoint pe{ pex, pey };
    MxPoint pc{ pcx, pcy };

    double startAng = calcPtToPtAngle(ps, pc);
    double endAng = calcPtToPtAngle(pe, pc);
    auto pts = arcToPointsByTol(pcx, pcy, r, startAng, endAng, ccw, tol);
    if (pts.size() >= 2)
    {
        pts[0] = { psx, psy };

        double dist = ptToPtDist(pe, pc);
        if (abs(dist - r) < g_tol_20)
        {
            pts[pts.size() - 1] = { pex, pey };
        }
    }

    return pts;
}

std::vector<MxPoint> GeoUtility::circleToPointsByTol(int pcx, int pcy, int r, int psx, int psy, bool ccw, int tol)
{
    MxPoint ps{ psx, psy };
    MxPoint pc{ pcx, pcy };
    double startAng = calcPtToPtAngle(ps, pc);
    return circleToPointsByTol(pcx, pcy, r, startAng, ccw, tol);
}

DCurves GeoUtility::explode(DrawList& drawList)
{
    DCurves results;

    //qDebug() << "m_DrawList group list amount : " << drawList.size() << "--";

    if (drawList.size() <= 0)
    {
        return {};
    }

    std::set<Curve*> curveSet;
    for (auto pDraw : drawList)
    {
        DCurves localCurves = explode(pDraw);

        std::set<Curve*> tmpSet(localCurves.begin(), localCurves.end());
        curveSet.insert(tmpSet.begin(), tmpSet.end());
    }

    results.assign(curveSet.begin(), curveSet.end());
    return results;
}

//template<typename T>
//DCurves GeoUtility::explode(std::vector<T*>& drawList)
//{
//    DCurves results;
//
//    //qDebug() << "m_DrawList group list amount : " << drawList.size() << "--";
//
//    if (drawList.size() <= 0)
//    {
//        return {};
//    }
//
//    std::set<Curve*> curveSet;
//    for (auto pDraw : drawList)
//    {
//        DCurves localCurves = explode(pDraw);
//
//        std::set<Curve*> tmpSet(localCurves.begin(), localCurves.end());
//        curveSet.insert(tmpSet.begin(), tmpSet.end());
//    }
//
//    results.assign(curveSet.begin(), curveSet.end());
//    return results;
//}

void GeoUtility::explodeToMap(std::vector<CDraw*>& shapeVec, std::map<CDraw*, CDraw*>& edgeToShapeMap,
    std::map<CDraw*, std::vector<Curve*>>& shapeToEdgesMap)
{
    if (shapeVec.size() <= 0)
    {
        return;
    }

    edgeToShapeMap.clear();
    shapeToEdgesMap.clear();

    std::set<Curve*> curveSet;
    for (auto pDraw : shapeVec)
    {
        DCurves localCurves = explode(pDraw);

        for (auto c : localCurves)
        {
            edgeToShapeMap[c] = pDraw;
        }

        shapeToEdgesMap[pDraw] = std::move(localCurves);
    }
}

MxPoint GeoUtility::getEdgeEndPt(EleBasePtr pElement, bool bFirst)
{
    MxPoint pt;

    if (bFirst)
    {
        pt = pElement->GetFirstPoint();
    }
    else
    {
        pt = pElement->GetLastPoint();
    }
    return pt;
}

MxPoint GeoUtility::getEdgeFirstPt(EleBasePtr pElement)
{
    return getEdgeEndPt(pElement, true);
}

MxPoint GeoUtility::getEdgeLastPt(EleBasePtr pElement)
{
    return getEdgeEndPt(pElement, false);
}

std::vector<MxPoint> GeoUtility::arcToPointsStdByTol(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
    double tolPtToArc, bool samePtAsFullCircle)
{
    std::vector<MxPoint> points;

    double anglePerStep = tolToArcSpan(r, tolPtToArc);

    double startAng = calcPtsAngle(ps, pc);
    double endAng = calcPtsAngle(pe, pc);
    double spanAngle = calcAngleSpan(startAng, endAng, ccw);
    int nStep = abs(spanAngle) / anglePerStep;

    return arcToPointsStdByPiece(pc, r, ps, pe, ccw, nStep, samePtAsFullCircle);
}

std::vector<MxPoint> GeoUtility::arcToPointsStdByTol(ElementArc* pArc, double tolPtToArc, bool samePtAsFullCircle)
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

    auto pts = GeoUtility::arcToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), pe.x(), pe.y(), ccw, tolPtToArc);
    return pts;
}

std::vector<MxPoint> GeoUtility::arcToPointsStdBySpan(MPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
    double anglePerStep, bool samePtAsFullCircle)
{
    double startAng = calcPtsAngle(ps, pc);
    double endAng = calcPtsAngle(pe, pc);
    double spanAngle = calcAngleSpan(startAng, endAng, ccw, samePtAsFullCircle);
    int nStep = abs(spanAngle) / anglePerStep;

    return arcToPointsStdByPiece(pc, r, ps, pe, ccw, nStep, samePtAsFullCircle);
}

std::vector<MxPoint> GeoUtility::arcToPointsStdByPiece(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw, int nPiece,
    bool samePtAsFullCircle)
{
    std::vector<MxPoint> points;

    //bool bCircle = samePoint(ps, pe);

    double startAng = calcPtsAngle(ps, pc);
    double endAng = calcPtsAngle(pe, pc);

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

std::vector<MxPoint> GeoUtility::arcToPointsStd(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
    double anglePerStep, bool samePtAsFullCircle)
{
    std::vector<MxPoint> points;

    //double delta = abs(startAng - endAng);
    //double angleTolFullCircle = 0.01;
    double deltaAngle = abs(startAng - endAng);
    double localTol = 1e-6;
    bool isFullCircle = deltaAngle < localTol || abs(deltaAngle - M_PI * 2) < localTol;

    int nStep = 0;
    double spanAngle = calcAngleSpan(startAng, endAng, ccw);
    nStep = abs(spanAngle) / anglePerStep;

    if (nStep == 0)
    {
        MxPoint ps = calcPtOnArc(pcx, pcy, r, startAng);
        MxPoint pe = calcPtOnArc(pcx, pcy, r, endAng);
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

    {
        bool angleSignPositive = false;
        if (ccw)
        {
            angleSignPositive = true;
        }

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

            MxPoint pt = calcPtOnArc(pcx, pcy, r, currentAngle);

            points.push_back(pt);
        }

        if (points.size() > 0)
        {
            auto ps = points.front();
            MxPoint pe = calcPtOnArc(pcx, pcy, r, endAng);
            if (!isFullCircle || !samePoint(ps, pe))
            {
                points.push_back(pe);
            }
        }
    }

    return points;
}

std::vector<MxPoint> GeoUtility::circleToPointsStd(int pcx, int pcy, int r, double startAng, bool ccw,
    double anglePerStep)
{
    std::vector<MxPoint> points;

    int nStep = abs(GEO_PI * 2) / anglePerStep;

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

        MxPoint pt = calcPtOnArc(pcx, pcy, r, currentAngle);
        points.push_back(pt);
    }

    MxPoint pe = calcPtOnArc(pcx, pcy, r, startAng);
    points.push_back(pe);

    return points;
}

QVector<MxPoint> GeoUtility::arcToPoints(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
    double anglePerStep, bool samePtAsFullCircle)
{
    auto pointStdVec = arcToPointsStd(pcx, pcy, r, startAng, endAng, ccw, anglePerStep, samePtAsFullCircle);
    return QVector<MxPoint>::fromStdVector(pointStdVec);
}

// if ps == pe, consider it as full circle
QVector<MxPoint> GeoUtility::arcToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep,
    bool samePtAsFullCircle)
{
    QVector<MxPoint> pts;

    double startAngle = 0;
    double endAngle = 0;

    // circle
    int tolCoord = g_tol_5;
    bool bSame = samePoint(ps, pe, tolCoord);
    if (samePtAsFullCircle && bSame)
    {
        startAngle = calcPtToPtAngle(ps, pc);
        endAngle = startAngle + GEO_PI * 2;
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
    auto pointStdVec = arcToPointsStd(pc.x(), pc.y(), r, startAngle, endAngle, ccw, anglePerStep, samePtAsFullCircle);

    for (auto& p : pointStdVec)
    {
        pts.append(p);
    }

    return pts;
}

QVector<MxPoint> GeoUtility::circleToPoints(MxPoint ps, MxPoint pc, bool ccw, double anglePerStep)
{
    double startAngle = 0;
    startAngle = calcPtToPtAngle(ps, pc);

    double r = ptToPtDist(ps, pc);
    auto pointStdVec = circleToPointsStd(pc.x(), pc.y(), r, startAngle, ccw, anglePerStep);

    QVector<MxPoint> qVec;
    for (auto& p : pointStdVec)
    {
        qVec.push_back(p);
    }

    return qVec;
}

void GeoUtility::setArcPts(MxArcPtr arc)
{
    int pcx = arc->getCenter().x();
    int pcy = arc->getCenter().y();
    int r = arc->getRadius();
    double startAng = arc->m_dAngleStart;
    double endAng = arc->m_dAngleEnd;

    QVector<MxPoint> pts = arcToPoints(pcx, pcy, r, startAng, endAng, arc->getCCW());
    arc->setPoints(pts);
}

// 该角度的点相对于原点，x值是否大于零
int GeoUtility::getXSign(double angle)
{
    angle = adjustAngleInTwoPi(angle);

    double tol = g_tol_angle_zero;
    if (abs(angle - GEO_PI / 2) < tol || abs(angle - GEO_PI * 3 / 2) < tol)
    {
        return 0;
    }

    if (angle >= 0 && angle < GEO_PI * 2)
    {
        if (angle >= 0 && angle < GEO_PI / 2)
        {
            return 1;
        }

        if (angle > GEO_PI * 3 / 2 && angle <= 2 * GEO_PI)
        {
            return 1;
        }
    }

    if (abs(angle - GEO_PI * 2) < tol)
    {
        return 1;
    }

    return -1;
}

// 该角度的点相对于原点，y值是否大于零
int GeoUtility::getYSign(double angle)
{
    angle = adjustAngleInTwoPi(angle);

    double tol = g_tol_angle_zero;
    if (abs(angle - GEO_PI) < tol || abs(angle - 2 * GEO_PI) < tol)
    {
        return 0;
    }

    if (angle >= 0 && angle <= GEO_PI * 2)
    {
        if (angle >= 0 && angle < GEO_PI)
        {
            return 1;
        }
    }

    return -1;
}

double GeoUtility::adjustAngleInTwoPi(double angle)
{
    if (angle < 0)
    {
        angle += GEO_PI * 2;
    }
    else if (angle > GEO_PI * 2)
    {
        angle -= GEO_PI * 2;
    }
    return angle;
}

bool GeoUtility::exchangeSegEnds(MxEdgePtr pEdge)
{
    auto pSeg = dynamic_cast<ElePolyPtr>(pEdge);
    if (pSeg && pSeg->GetPtListCount() == 2)
    {
        auto tmp = pSeg->GetPtListNode(0);
        pSeg->SetPtListNode(0, pSeg->GetPtListNode(1));
        pSeg->SetPtListNode(1, tmp);
        return true;
    }

    return false;
}

// assume angle >=0 && angle <= GEO_PI
double GeoUtility::adjustAngleByVec(double angle, int vecX, int vecY)
{
    // um
    int zero = 2;

    if (abs(vecX) < zero && vecY > zero)
    {
        return GEO_PI / 2;
    }

    if (abs(vecX) < zero && vecY < zero)
    {
        return GEO_PI * 3 / 2;
    }

    if (abs(vecY) < zero && vecX > zero)
    {
        return 0;
    }

    if (abs(vecY) < zero && vecX < zero)
    {
        return GEO_PI;
    }

    // region 1
    if (vecX > zero && vecY > zero)
    {
        if (angle > GEO_PI / 2)
        {
            angle = GEO_PI - angle;
        }
    }

    // region 2
    if (vecX < -zero && vecY > zero)
    {
        if (angle < GEO_PI / 2)
        {
            angle = GEO_PI - angle;
        }
    }

    // region 3
    if (vecX < -zero && vecY < -zero)
    {
        if (angle < GEO_PI / 2)
        {
            angle = GEO_PI + angle;
        }
        else if (angle > GEO_PI / 2)
        {
            angle = 2 * GEO_PI - angle;
        }
    }

    // region 4
    if (vecX > zero && vecY < -zero)
    {
        if (angle < GEO_PI / 2)
        {
            angle = 2 * GEO_PI - angle;
        }
        else if (angle > GEO_PI / 2)
        {
            angle = GEO_PI + angle;
        }
    }

    return angle;
}

bool GeoUtility::getLastPt(CDraw* curve, MxPoint& lastPt)
{
    DCurves dCurves = explode(curve);
    size_t s = dCurves.size();
    if (s == 0)
    {
        return false;
    }

    auto lastCurve = dCurves[s - 1];
    if (lastCurve->GetEleListCount() == 0)
    {
        return false;
    }
    auto lastEdge = lastCurve->GetEleListNode(0);

    if (lastEdge->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPoly = dynamic_cast<ElePolyPtr>(lastEdge);
        if (pPoly && pPoly->GetPtListCount() > 0)
        {
            lastPt = pPoly->GetPtListNode(pPoly->GetPtListCount() - 1);
            return true;
        }
    }
    else if (lastEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(lastEdge);
        if (pArc)
        {
            lastPt = pArc->getEnd();
            return true;
        }
    }

    return false;
}

bool GeoUtility::offsetSeg(MxPoint ps, MxPoint pe, int offset, bool onLeft, MxPoint& p1, MxPoint& p2)
{
    GeoDoublePoint segNormal = getNormalOfSeg(ps, pe);
    GeoDoublePoint rotatedNormal = onLeft ? rotate90CCW(segNormal) : rotate90CW(segNormal);
    GeoDoublePoint scaledVec{ rotatedNormal.x * offset, rotatedNormal.y * offset };

    p1.setX(ps.x() + scaledVec.x);
    p1.setY(ps.y() + scaledVec.y);

    p2.setX(pe.x() + scaledVec.x);
    p2.setY(pe.y() + scaledVec.y);

    return true;
}

bool GeoUtility::isSegCircleInter(MxPoint ps, MxPoint pe, MxCirclePtr pCircle)
{
    bool asSeg = true;

    int r = pCircle->getRadius();
    MxPoint pc = pCircle->getCenter();

    return isLineCircleInter(ps, pe, pc, r, asSeg);
}

bool GeoUtility::isSegArcInter(MxPoint ps, MxPoint pe, MxArcPtr pArc)
{
    auto arcPS = pArc->getStart();
    auto arcPE = pArc->getEnd();
    auto arcPC = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    //bool asSeg = true;
    //bool bLineCircleInter = isLineCircleInter(arcPS, arcPE, arcPC, r, asSeg);

    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = calcSegArcRel(ps, pe, arcPS, arcPE, arcPC, r, ccw, interPt1, interPt2);

    if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE || rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        return true;
    }

    return false;
}

bool GeoUtility::isSegCircleInter(MxPoint ps, MxPoint pe, const MxPoint& pc, int r)
{
    return isLineCircleInter(ps, pe, pc, r, true);
}

bool GeoUtility::isSegCurveInter(MxPoint ps, MxPoint pe, Curve* pCurve)
{
    auto eles = pCurve->GetEleList();
    int s = eles.size();

    for (int i = 0; i < s; i++)
    {
        auto pEle = eles.at(i);

        auto eType = pEle->getElementType();

        if (eType == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

            if (!pPolyline)
            {
                return false;
            }

            return isSegPolyInter(ps, pe, pPolyline);
        }

        if (eType == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<EleArcPtr>(pEle);

            if (!pArc)
            {
                return false;
            }

            return isSegArcInter(ps, pe, pArc);
        }
    }

    return false;
}

bool GeoUtility::isSegPolyInter(MxPoint ps, MxPoint pe, ElePolyPtr pPolyline)
{
    auto pts = pPolyline->GetPts();
	int s = pts.size();

    MxPoint interPt;
    for (int i = 1; i < s; i++)
    {
        auto p1 = pts.at(i - 1);
        auto p2 = pts.at(i);

        EdgeRel rel = calcSegsRel(ps, pe, p1, p2, interPt);
        if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            return true;
        }
    }

    return false;
}

bool GeoUtility::isSegsInter(const MxPoint& p11, const MxPoint& p12, const MxPoint& p21, const MxPoint& p22)
{
    int x11 = p11.x();
    int y11 = p11.y();

    int x12 = p12.x();
    int y12 = p12.y();

    int x21 = p21.x();
    int y21 = p21.y();

    int x22 = p22.x();
    int y22 = p22.y();

    if ((static_cast<double>(x21 - x11) * (y21 - y22) - (y21 - y11) * (x21 - x22)) * ((x21 - x12) * (y21 - y22) - (y21 -
        y12) * (x21 - x22)) < 0 ||
        (static_cast<double>(x11 - x21) * (y11 - y12) - (y11 - y21) * (x11 - x12)) * ((x11 - x22) * (y11 - y12) - (y11 -
            y22) * (x11 - x21)) < 0)
    {
        return true;
    }
    return false;
}

bool GeoUtility::isPtInCircle(const MxPoint& pt, const MxCirclePtr pCircle)
{
    auto pc = pCircle->getCenter();

    double dist = ptToPtDist(pt, pc);
    return dist < pCircle->getRadius();
}

bool GeoUtility::isPtInCircle(const MxPoint& pt, const MxArcPtr pCircle)
{
    auto pc = pCircle->getCenter();

    double dist = ptToPtDist(pt, pc);
    return dist < pCircle->getRadius();
}

bool GeoUtility::isPtInCircle(const MxPoint& pt, const MxPoint& pc, int r)
{
    double dist = ptToPtDist(pt, pc);
    return dist < r;
}

EdgeDuplicationRel GeoUtility::calcEdgesDupRel(EleBasePtr pEdge1, EleBasePtr pEdge2, int tol)
{
    bool bSeg1 = false;
    bool bArc1 = false;
    bool bCircle1 = false;

    bool bSeg2 = false;
    bool bArc2 = false;
    bool bCircle2 = false;

    MxPoint start1{};
    MxPoint end1{};
    MxPoint pc1{};
    int r1{};
    bool ccw1{};

    MxPoint start2{};
    MxPoint end2{};
    MxPoint pc2{};
    int r2{};
    bool ccw2{};

    getEdgeType(pEdge1, bSeg1, bArc1, bCircle1, start1, end1, pc1, r1, ccw1);
    getEdgeType(pEdge2, bSeg2, bArc2, bCircle2, start2, end2, pc2, r2, ccw2);

    if (bSeg1 && bSeg2)
    {
        MxPoint p11;
        MxPoint p12;
        MxPoint p21;
        MxPoint p22;

        return calcSegsDupRel(start1, end1, start2, end2, tol);
    }

    if (bArc1 && bArc2)
    {
        return calcArcsDupRel(start1, end1, pc1, r1, ccw1, start2, end2, pc2, r2, ccw2, tol);
    }

    if (bCircle1 && bCircle2)
    {
        return calcCirclesDupRel(pc1, r1, pc2, r2, tol);
    }

    if (bArc1 && bCircle2)
    {
        EdgeDuplicationRel rel = calcArcCircleDupRel(start1, end1, pc1, r1, pc2, r2, tol);
        if (rel == DUP_REL_ARC_IN_CIRCLE)
        {
            return DUP_REL_ARC1_IN_CIRCLE2;
        }
        //TODO: same
    }

    if (bCircle1 && bArc2)
    {
        EdgeDuplicationRel rel = calcArcCircleDupRel(start2, end2, pc2, r2, pc1, r1, tol);
        if (rel == DUP_REL_ARC_IN_CIRCLE)
        {
            return DUP_REL_ARC2_IN_CIRCLE1;
        }
        //TODO: same
    }

    return DUP_REL_DIFFERENT;
}

EdgeDuplicationRel GeoUtility::calcSegsDupRel(ElePolyPtr pSeg1, ElePolyPtr pSeg2, int tol)
{
    return EdgeDuplicationRel();
}

EdgeDuplicationRel GeoUtility::calcArcsDupRel(EleArcPtr pArc1, EleArcPtr pArc2, int tol)
{
    return EdgeDuplicationRel();
}

EdgeDuplicationRel GeoUtility::calcCirclesDupRel(EleCirclePtr pCircle1, EleCirclePtr pCircle2, int tol)
{
    return EdgeDuplicationRel();
}

EdgeDuplicationRel GeoUtility::calcArcCircleDupRel(EleArcPtr pArc, EleCirclePtr pCircle, int tol)
{
    return EdgeDuplicationRel();
}

EdgeDuplicationRel GeoUtility::calcSegsDupRel(MxPoint seg1PS, MxPoint seg1PE, MxPoint seg2PS, MxPoint seg2PE, int tol)
{
    bool bDuplicated1 = samePoint(seg1PS, seg2PS, tol) && samePoint(seg1PE, seg2PE, tol);
    if (bDuplicated1)
    {
        return DUP_REL_SAME_SEG;
    }

    bool bDuplicated2 = samePoint(seg1PS, seg2PE, tol) && samePoint(seg1PE, seg2PS, tol);
    if (bDuplicated2)
    {
        return DUP_REL_SAME_SEG;
    }

    return DUP_REL_DIFFERENT;
}

EdgeDuplicationRel GeoUtility::calcArcsDupRel(MxPoint arc1PS, MxPoint arc1PE, MxPoint pc1, int r1, bool ccw1,
    MxPoint arc2PS, MxPoint arc2PE, MxPoint pc2, int r2, bool ccw2, int tol)
{
    if (abs(r1 - r2) > tol)
    {
        return DUP_REL_DIFFERENT;
    }

    if (!samePoint(pc1, pc2, tol))
    {
        return DUP_REL_DIFFERENT;
    }

    if (ccw1 == ccw2)
    {
        if (!samePoint(arc1PS, arc2PS, tol) || !samePoint(arc1PE, arc2PE, tol))
        {
            return DUP_REL_DIFFERENT;
        }
    }
    else
    {
        if (!samePoint(arc1PS, arc2PE, tol) || !samePoint(arc1PE, arc2PS, tol))
        {
            return DUP_REL_DIFFERENT;
        }
    }

    return DUP_REL_SAME_ARC;
}

EdgeDuplicationRel GeoUtility::calcCirclesDupRel(MxPoint pc1, int r1, MxPoint pc2, int r2, int tol)
{
    if (abs(r1 - r2) > tol)
    {
        return DUP_REL_DIFFERENT;
    }

    if (!samePoint(pc1, pc2, tol))
    {
        return DUP_REL_DIFFERENT;
    }

    return DUP_REL_SAME_CIRCLE;
}

EdgeDuplicationRel GeoUtility::calcArcCircleDupRel(MxPoint arcPS, MxPoint arcPE, MxPoint arcPc, int arcR, MxPoint pc,
    int r, int tol)
{
    return EdgeDuplicationRel();
}

EdgeDuplicationRel GeoUtility::calcPolysDupRel(ElePolyPtr pPolyline1, ElePolyPtr pPolyline2, int tol)
{
    return DUP_REL_DIFFERENT;

#if 0
    if (!pPolyline1 || !pPolyline2)
    {
        return DUP_REL_DIFFERENT;
    }

    int count1 = pPolyline1->GetPtListCount();
    int count2 = pPolyline2->GetPtListCount();
    if (count1 != count2)
    {
        return DUP_REL_DIFFERENT;
    }

    bool allPointsDuplicatedInSameDirection = true;
    for (int i = 0; i < count1; i++)
    {
        auto pt1 = pPolyline1->GetPtListNode(i);
        auto pt2 = pPolyline2->GetPtListNode(i);
        if (!samePoint(pt1, pt2, tol))
        {
            allPointsDuplicatedInSameDirection = false;
            break;
        }
    }

    if (allPointsDuplicatedInSameDirection)
    {
        return DUP_REL_SAME_POLY;
    }

    bool allPointsDuplicatedInDiffDirection = true;
    for (int i = 0; i < count1; i++)
    {
        auto pt1 = pPolyline1->GetPtListNode(i);
        auto pt2 = pPolyline2->GetPtListNode(count1 - i - 1);

        if (!samePoint(pt1, pt2, tol))
        {
            allPointsDuplicatedInDiffDirection = false;
            break;
        }
    }

    if (allPointsDuplicatedInDiffDirection)
    {
        return DUP_REL_SAME_POLY;
    }

    return DUP_REL_DIFFERENT;
#endif
}

bool GeoUtility::isSeg(EleBasePtr pEle, MxPoint& p1, MxPoint& p2)
{
    if (pEle->getElementType() != ELEMENT_POLYLINE)
    {
        return false;
    }

    auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

    if (pPolyline)
    {
        int s = pPolyline->GetPtListCount();
        if (s == 2)
        {
            p1 = pPolyline->GetPtListNode(0);
            p2 = pPolyline->GetPtListNode(1);
            return true;
        }

        return false;
    }

    return false;
}

bool GeoUtility::isSeg(EleBasePtr pEle)
{
    auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

    if (pPolyline)
    {
        int s = pPolyline->GetPtListCount();
        if (s == 2)
        {
            return true;
        }

        return false;
    }

    return false;
}

bool GeoUtility::isPolyline(EleBasePtr pEle)
{
    if (pEle->getElementType() != ELEMENT_POLYLINE)
    {
        return false;
    }

    auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

    if (pPolyline)
    {
        int s = pPolyline->GetPtListCount();
        if (s > 2)
        {
            return true;
        }

        return false;
    }

    return false;
}

bool GeoUtility::isPolylineLoose(EleBasePtr pEle)
{
    if (pEle->getElementType() != ELEMENT_POLYLINE)
    {
        return false;
    }

    auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

    if (pPolyline)
    {
        return true;
    }

    return false;
}

bool GeoUtility::isCircle(Curve* pCurve)
{
    if (pCurve->GetEleListCount() == 0)
    {
        return false;
    }

    if (pCurve->GetEleListCount() == 1)
    {
        auto pEle = pCurve->GetEleListNode(0);
        if (pEle && pEle->getElementType() == ELEMENT_CIRCLE)
        {
            return true;
        }

        if (pEle && pEle->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<EleArcPtr>(pEle);
            if (pArc)
            {
                auto ps = pArc->getStart();
                auto pe = pArc->getEnd();
                if (samePoint(ps, pe))
                {
                    return true;
                }

                return true;
            }
            return false;
        }
    }
    else
    {
        int tol = g_tol_50;

        auto eles = pCurve->GetEleList();
        int s = eles.size();

        for (int i = 0; i < s; i++)
        {
            auto pEle1 = eles.at((i - 1 + s) % s);
            auto pEle2 = eles.at(i);

            auto pArc1 = dynamic_cast<EleArcPtr>(pEle1);
            auto pArc2 = dynamic_cast<EleArcPtr>(pEle2);
            if (!pArc1 || !pArc2)
            {
                return false;
            }

            auto pc1 = pArc1->getCenter();
            auto pc2 = pArc2->getCenter();
            if (!samePoint(pc1, pc2, tol))
            {
                return false;
            }

            auto pe1 = pArc1->getEnd();
            auto ps2 = pArc2->getStart();

            if (!samePoint(pe1, ps2, tol))
            {
                return false;
            }
        }

        return true;
    }

    return false;
}

bool GeoUtility::isFuzzyCircle(Curve* pCurve)
{
    auto rect = pCurve->CalcRect();
    int w = rect.Width();
    int h = rect.Height();

    if (abs(w - h) > g_tol_20)
    {
        return false;
    }

    int fuzzyRadius = w / 2;

    auto qCenter = rect.CenterPoint();
    MxPoint center{ qCenter.x(), qCenter.y() };

    int tolC2C = DATA_UNIT;

    auto eles = pCurve->GetEleList();
    int s = eles.size();

    for (int i = 0; i < s; i++)
    {
        auto pEle = eles.at(i);

        if (pEle->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<EleArcPtr>(pEle);
            if (!pArc)
            {
                return false;
            }

            auto pc = pArc->getCenter();
            if (!samePoint(pc, center, tolC2C))
            {
                return false;
            }
        }
        else if (pEle->getElementType() == ELEMENT_POLYLINE)
        {
            ElePolyPtr pPoly = dynamic_cast<ElePolyPtr>(pEle);
            if (!pPoly)
            {
                return false;
            }

            int n = pPoly->GetPtListCount();
            if (n < 3)
            {
                return false;
            }

            auto pts = pPoly->GetPts();

            for (int j = 0; j < n; j++)
            {
                auto pt = pts.at(j);

                double d = ptToPtDist(pt, center);
                if (abs(d - fuzzyRadius) > g_tol_20)
                {
                    return false;
                }
            }
        }
        else
        {
            return false;
        }
    }

    return true;
}

bool GeoUtility::isOneEdgeCircle(Curve* pCurve)
{
    if (pCurve->GetEleListCount() == 0)
    {
        return false;
    }

    if (pCurve->GetEleListCount() != 1)
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(0);
    if (pEle && pEle->getElementType() == ELEMENT_CIRCLE)
    {
        return true;
    }

    if (pEle && pEle->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        if (pArc)
        {
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            if (samePoint(ps, pe))
            {
                return true;
            }

            return true;
        }

        return false;
    }

    return false;
}

bool GeoUtility::isCircle(EleBasePtr pEle)
{
    return pEle && pEle->getElementType() == ELEMENT_CIRCLE;
}

bool GeoUtility::isCircleByShape(EleBasePtr pEle)
{
    if (!pEle)
    {
        return false;
    }

    if (pEle->getElementType() == ELEMENT_CIRCLE)
    {
        return true;
    }

    if (pEle->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        auto start = pArc->getStart();
        auto end = pArc->getEnd();
        return samePoint(start, end);
    }

    return false;
}

bool GeoUtility::isArc(EleBasePtr pEle)
{
    return pEle && pEle->getElementType() == ELEMENT_ARC;
}

void GeoUtility::getEdgeType(EleBasePtr pEle, bool& bSeg, bool& bArc, bool& bCircle)
{
    bSeg = false;
    bArc = false;
    bCircle = false;

    bSeg = isSeg(pEle);
    if (bSeg)
    {
        return;
    }

    bArc = isArc(pEle);
    if (bArc)
    {
        return;
    }

    bCircle = isCircle(pEle);
    if (bCircle)
    {
    }
}

void GeoUtility::getEdgeType(EleBasePtr pEle, bool& bSeg, bool& bArc, bool& bCircle, MxPoint& start, MxPoint& end,
    MxPoint& pc, int& r, bool& ccw)
{
    bSeg = false;
    bArc = false;
    bCircle = false;

    bSeg = isSeg(pEle, start, end);
    if (bSeg)
    {
        return;
    }

    bArc = isArc(pEle);
    if (bArc)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        start = pArc->getStart();
        end = pArc->getEnd();
        pc = pArc->getCenter();
        r = pArc->getRadius();
        ccw = pArc->getCCW();

        return;
    }

    bCircle = isCircle(pEle);
    if (bCircle)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEle);

        r = pCircle->getRadius();
        pc = pCircle->getCenter();
    }
}

bool GeoUtility::isPtOnEdgeEnd(MxPoint& pt, MxPoint& ps, MxPoint& pe)
{
    return samePoint(pt, ps) || samePoint(pt, pe);
}

std::vector<Curve*> FilterUtils::getClosedShapes(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve) { return pCurve->IsClosed(); };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getGroups(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve) { return pCurve->getDrawType() == DRAWTYPE_GROUP; };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getIndependantShapes(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve) { return pCurve->getDrawType() != DRAWTYPE_GROUP; };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getCircles(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve) { return pCurve->getDrawType() == DRAWTYPE_CIRCLE; };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getArcs(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve) { return pCurve->getDrawType() == DRAWTYPE_CURVE; };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getCirArcs(std::vector<Curve*>& curves)
{
    auto predicate = [](Curve* pCurve)
        {
            return pCurve->getDrawType() == DRAWTYPE_CIRCLE || pCurve->getDrawType() == DRAWTYPE_CURVE;
        };
    std::vector<Curve*> results = filter(curves.begin(), curves.end(), predicate);
    return results;
}

std::vector<Curve*> FilterUtils::getCirSegs(std::vector<Curve*>& curves)
{
    //auto lastEdge = lastCurve->m_ElementList[0];
    //if (lastEdge->getElementType() == ELEMENT_POLYLINE)
    //{
    //  ElePolyPtr pPoly = dynamic_cast<ElePolyPtr>(lastEdge);
    //  if (pPoly && pPoly->m_BasePointList.!empty())
    //  {
    //      lastPt = pPoly->m_BasePointList[pPoly->m_BasePointList.size() - 1];
    //      return true;
    //  }
    //}
    //else if (lastEdge->getElementType() == ELEMENT_ARC)

    return std::vector<Curve*>();
}

std::vector<Curve*> FilterUtils::getCirPolys(std::vector<Curve*>& curves)
{
    return std::vector<Curve*>();
}

// calc which region it is for pt, considering pc as origin.
// 计算点pt相对于点pc所处的位置（象限）
PtToPtRel GeoUtility::calcRegion(const MxPoint& pt, const MxPoint& pc)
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

    return PT_PT_REL_SAME;
}

// check whether point is on the arc by region.
// 判断点是否在弧上
bool GeoUtility::isPtOnArcSimple(MxPoint& pt, constArcPtr pArc)
{
    auto arcPS = pArc->getStart();
    auto arcPE = pArc->getEnd();
    auto pc = pArc->getCenter();
    double r = pArc->getRadius();
    bool bCCW = pArc->getCCW();

    bool bOn = isPtOnArcSimple(pt, arcPS, arcPE, pc, r, bCCW);
    return bOn;
}

bool GeoUtility::isPtOnArcSimple(const MxPoint& pt, const MxPoint& arcPS, const MxPoint& arcPE,
    const  MxPoint& pc, double r, bool bCCW)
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

bool GeoUtility::isPtOnCircle(MxPoint pt, ElementCircle* pCircle, double tol)
{
    auto pc = pCircle->getCenter();
    int r = pCircle->getRadius();
    double dist = ptToPtDist(pt, pc);

    return abs(dist - r) < tol;
}

bool GeoUtility::isPtOnPolyline(MxPoint& pt, ElePolyPtr pPolyline)
{
    auto pts = pPolyline->GetPts();
    int nPt = pts.size();

    for (int i = 0; i < nPt - 1; i++)
    {
        auto p1 = pts.at(i);
        auto p2 = pts.at(i + 1);

        if (isPtOnSeg(pt, p1, p2))
        {
            return true;
        }
    }

    return false;
}

// test cases:
// MxPoint p1{ 24706076,12960024 };
// MxPoint p2{ 24706076 , 13027605 };
// MxPoint p3{ 22764698  ,12976934 };
// MxPoint p4{ 24764698  ,12976934 };
EdgeRel GeoUtility::calcSegsRel(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt)
{
    int tol = g_tol_2;
    int tol_different = g_tol_10;

    int p1x = P1.x();
    int p1y = P1.y();
    int p2x = P2.x();
    int p2y = P2.y();

    int q1x = Q1.x();
    int q1y = Q1.y();
    int q2x = Q2.x();
    int q2y = Q2.y();

    // two horizontal
    if (abs(p1y - p2y) < tol && abs(q1y - q2y) < tol && (p1y - q1y) > tol_different)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // two vertical
    if (abs(p1x - p2x) < tol && abs(q1x - q2x) < tol && (p1x - q1x) > tol_different)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // check whether x ranges intersect
    int minX1 = std::min(p1x, p2x);
    int maxX1 = std::max(p1x, p2x);
    int minX2 = std::min(q1x, q2x);
    int maxX2 = std::max(q1x, q2x);

    if (maxX1 < minX2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (maxX2 < minX1)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // check whether y ranges intersect
    int minY1 = std::min(p1y, p2y);
    int maxY1 = std::max(p1y, p2y);
    int minY2 = std::min(q1y, q2y);
    int maxY2 = std::max(q1y, q2y);

    if (maxY1 < minY2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (maxY2 < minY1)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // check by cross
    std::vector<int> xValues = { p1x, p2x, q1x, q2x };
    std::vector<int> yValues = { p1y, p2y, q1y, q2y };
    auto minMaxXVal = std::minmax_element(begin(xValues), end(xValues));
    auto minMaxYVal = std::minmax_element(begin(yValues), end(yValues));
    int minX = *minMaxXVal.first;
    int minY = *minMaxYVal.first;
    int minVal = std::min(abs(minX), abs(minY));

    p1x -= minX;
    p1y -= minY;
    p2x -= minX;
    p2y -= minY;

    q1x -= minX;
    q1y -= minY;
    q2x -= minX;
    q2y -= minY;

    calcLinesInter(P1, P2, Q1, Q2, interPt);
    bool bOnSeg1 = isPtOnSeg(interPt, P1, P2);
    bool bOnSeg2 = isPtOnSeg(interPt, Q1, Q2);
    if (bOnSeg1 && bOnSeg2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    int ratio = DATA_UNIT / 100;
    if (minVal > 4 * DATA_UNIT)
    {
        p1x /= ratio;
        p1y /= ratio;
        p2x /= ratio;
        p2y /= ratio;

        q1x /= ratio;
        q1y /= ratio;
        q2x /= ratio;
        q2y /= ratio;
    }

    double doubleFactor = 1.0;
    double d1 = (q1x * doubleFactor - p1x) * (p2y - p1y) - (q1y * doubleFactor - p1y) * (p2x - p1x);
    double d2 = (q2x * doubleFactor - p1x) * (p2y - p1y) - (q2y * doubleFactor - p1y) * (p2x - p1x);
    double crossValue1 = d1 * d2;
    if (crossValue1 > 0)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    double d3 = static_cast<double>(p1x - q1x) * (q2y - q1y) - (p1y - q1y) * (q2x - q1x);
    double d4 = static_cast<double>(p2x - q1x) * (q2y - q1y) - (p2y - q1y) * (q2x - q1x);
    double crossValue2 = d3 * d4;
    if (crossValue2 > 0)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (abs(crossValue1) < tol)
    {
        interPt = abs(d1) < tol ? Q1 : Q2;

        bool bLocalOnSeg1 = isPtOnSeg(interPt, P1, P2);
        if (!bLocalOnSeg1)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        bool bLocalOnSeg2 = isPtOnSeg(interPt, Q1, Q2);
        if (!bLocalOnSeg2)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        return EdgeRel::EDGE_REL_ON_EDGE;
    }

    if (abs(crossValue2) < tol)
    {
        interPt = abs(d3) < tol ? P1 : P2;

        bool bLocalOnSeg1 = isPtOnSeg(interPt, P1, P2);
        if (!bLocalOnSeg1)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        bool bLocalOnSeg2 = isPtOnSeg(interPt, Q1, Q2);
        if (!bLocalOnSeg2)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        return EdgeRel::EDGE_REL_ON_EDGE;
    }

    // horizontal line (mainly for ray)
    if (abs(p1y - p2y) < tol && abs(q1y - q2y) > tol)
    {
        double deltaX = 1.0*(p1y - q1y) * (q2x - q1x) / (q2y - q1y);
        interPt.setX(q1x + deltaX);
        interPt.setY(p1y);
    }

    calcLinesInter(P1, P2, Q1, Q2, interPt);

    return EdgeRel::EDGE_REL_INTERSECT_ONE;
}

EdgeRel GeoUtility::calcSegsRel2(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt)
{
    int tol = g_tol_2;
    int tol_different = g_tol_10;

    int p1x = P1.x();
    int p1y = P1.y();
    int p2x = P2.x();
    int p2y = P2.y();

    int q1x = Q1.x();
    int q1y = Q1.y();
    int q2x = Q2.x();
    int q2y = Q2.y();

    // two horizontal
    if (abs(p1y - p2y) < tol && abs(q1y - q2y) < tol && (p1y - q1y) > tol_different)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // two vertical
    if (abs(p1x - p2x) < tol && abs(q1x - q2x) < tol && (p1x - q1x) > tol_different)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    std::vector<int> xValues = { p1x, p2x, q1x, q2x };
    std::vector<int> yValues = { p1y, p2y, q1y, q2y };
    auto minMaxXVal = std::minmax_element(begin(xValues), end(xValues));
    auto minMaxYVal = std::minmax_element(begin(yValues), end(yValues));
    int minX = *minMaxXVal.first;
    int minY = *minMaxYVal.first;
    //int minVal = std::min(abs(minX), abs(minY));

    p1x -= minX;
    p1y -= minY;
    p2x -= minX;
    p2y -= minY;

    q1x -= minX;
    q1y -= minY;
    q2x -= minX;
    q2y -= minY;

    // horizontal line (mainly for ray)
    if (abs(p1y - p2y) < tol && abs(q1y - q2y) > tol)
    {
        double deltaX = 1.0*(p1y - q1y) * (q2x - q1x) / (q2y - q1y);
        interPt.setX(q1x + deltaX);
        interPt.setY(p1y);
    }

    bool ok = calcLinesInter(P1, P2, Q1, Q2, interPt);
    if (!ok)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    bool bOnSeg1 = isPtOnSeg(interPt, P1, P2);
    if (!bOnSeg1)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    bool bOnSeg2 = isPtOnSeg(interPt, Q1, Q2);
    if (!bOnSeg2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    return EdgeRel::EDGE_REL_INTERSECT_ONE;
}

EdgeRel GeoUtility::calcLinesRel(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt)
{
    bool ok = calcLinesInter(P1, P2, Q1, Q2, interPt);
    if (ok)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcSegArcRel(ElePolyPtr pSeg, EleArcPtr pArc, MxPoint& interPt1, MxPoint& interPt2)
{
    auto relation = EdgeRel::EDGE_REL_DISJOINT;

    MxPoint segPS;
    MxPoint segPE;
    //bool bSeg = isSeg(pSeg, segPS, segPE);

    MxPoint pc = pArc->getCenter();
    MxPoint arcPS = pArc->getStart();
    MxPoint arcPE = pArc->getEnd();
    int r = pArc->getRadius();

    // case 1. pc to seg dist > r : no intersection
    MxPoint foot;
    double perpDist = -1;
    [[maybe_unused]] bool ok = calcFootOnSeg(pc, segPS, segPE, foot, perpDist);
    if (perpDist > r)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // case 2. pc to seg dist == r : one intersection
    int tol = g_tol_2;
    if (abs(perpDist - r) < tol)
    {
        if (samePoint(segPS, foot) || samePoint(segPE, foot) ||
            samePoint(arcPS, foot) || samePoint(arcPE, foot))
        {
            return EdgeRel::EDGE_REL_ON_EDGE;
        }

        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // case 3: circle & line intersect by two points.
    // If one of the inter points is not end point, then this is real intersection.
    // case 3.1
    if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        if (isPtOnEdgeEnd(interPt1, segPS, segPE) && isPtOnEdgeEnd(interPt1, arcPS, arcPE))
        {
            return EdgeRel::EDGE_REL_COMMON_END_POINT;
        }
    }

    double halfStringLen = sqrt(1.0 * r * r - perpDist * perpDist);
    MxPoint stringVector{ segPE.x() - segPS.x(), segPE.y() - segPS.y() };
    double vectorLen = sqrt(
        static_cast<double>(stringVector.x()) * stringVector.x() + stringVector.y() * stringVector.y());
    MxPoint unitVector{ static_cast<int>(stringVector.x() / vectorLen), static_cast<int>(stringVector.y() / vectorLen) };
    interPt1 = MxPoint{
        static_cast<int>(foot.x() + unitVector.x() * halfStringLen),
        static_cast<int>(foot.y() + unitVector.y() * halfStringLen)
    };
    interPt2 = MxPoint{
        static_cast<int>(foot.x() - unitVector.x() * halfStringLen),
        static_cast<int>(foot.y() - unitVector.y() * halfStringLen)
    };

    // case 3.2 two inter points are end points, we need to check whether test point in polygon.
    if (isPtOnEdgeEnd(interPt1, segPS, segPE) && isPtOnEdgeEnd(interPt1, arcPS, arcPE) &&
        isPtOnEdgeEnd(interPt2, segPS, segPE) && isPtOnEdgeEnd(interPt2, arcPS, arcPE))
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO_AT_ENDPOINT;
    }

    bool bCircle = false;
    if (samePoint(arcPS, arcPE))
    {
        bCircle = true;
    }

    bool pt1OnSeg = isPtOnSeg(interPt1, segPS, segPE);
    bool pt2OnSeg = isPtOnSeg(interPt2, segPS, segPE);

    bool pt1OnArc = false;
    bool pt2OnArc = false;

    if (pt1OnSeg)
    {
        pt1OnArc = bCircle ? true : isPtOnArcSimple(interPt1, pArc);
    }
    if (pt2OnSeg)
    {
        pt2OnArc = bCircle ? true : isPtOnArcSimple(interPt2, pArc);
    }

    bool pt1Valid = false;
    bool pt2Valid = false;
    if (pt1OnSeg && pt1OnArc)
    {
        pt1Valid = true;
    }
    if (pt2OnSeg && pt2OnArc)
    {
        pt2Valid = true;
    }
    if (pt1Valid && pt2Valid)
    {
        relation = EdgeRel::EDGE_REL_INTERSECT_TWO;
    }
    else if (pt1Valid || pt2Valid)
    {
        relation = EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    // case 3.3 one or two inter point, in the middle of two edges.

    return relation;
}

EdgeRel GeoUtility::calcSegArcRel(MxPoint segPS, MxPoint segPE, MxPoint pc, MxPoint ps, MxPoint pe, bool ccw, int r,
    MxPoint& interPt1, MxPoint& interPt2)
{
    auto relation = EdgeRel::EDGE_REL_DISJOINT;

    MxPoint localInterPt1;
    MxPoint localInterPt2;
    auto segCircleRel = calcSegCircleRel(segPS, segPE, pc, r, localInterPt1, localInterPt2);
    if (segCircleRel != EdgeRel::EDGE_REL_INTERSECT_ONE && segCircleRel != EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        return relation;
    }

    auto isValidInterPt = [&segPS, &segPE, &ps, &pe, &pc, &r, &ccw](MxPoint& interPt)
        {
            if (!isPtOnSeg(interPt, segPS, segPE))
            {
                return false;
            }

            if (!isPtOnArcSimple(interPt, ps, pe, pc, r, ccw))
            {
                return false;
            }

            return true;
        };

    if (segCircleRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        if (isValidInterPt(localInterPt1))
        {
            interPt1 = localInterPt1;
            relation = EdgeRel::EDGE_REL_INTERSECT_ONE;
        }
        return relation;
    }

    if (segCircleRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        bool bValid1 = isValidInterPt(localInterPt1);
        bool bValid2 = isValidInterPt(localInterPt2);

        if (bValid1 && !bValid2)
        {
            interPt1 = localInterPt1;
            relation = EdgeRel::EDGE_REL_INTERSECT_ONE;
            return relation;
        }

        if (!bValid1 && bValid2)
        {
            interPt1 = localInterPt2;
            relation = EdgeRel::EDGE_REL_INTERSECT_ONE;
            return relation;
        }

        if (bValid1 && bValid2)
        {
            interPt1 = localInterPt1;
            interPt2 = localInterPt2;
            relation = EdgeRel::EDGE_REL_INTERSECT_TWO;
            return relation;
        }
    }

    return relation;
}

EdgeRel GeoUtility::calcLineArcRel(MxPoint segPS, MxPoint segPE, MxPoint pc, MxPoint ps, MxPoint pe, bool ccw, int r,
    MxPoint& interPt1, MxPoint& interPt2)
{
    auto relation = EdgeRel::EDGE_REL_DISJOINT;

    relation = calcLineCircleRel(segPS, segPE, pc, r, interPt1, interPt2);

    if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        if (!isPtOnArcSimple(interPt1, ps, pe, pc, r, ccw))
        {
            relation = EdgeRel::EDGE_REL_DISJOINT;
        }

        return relation;
    }
    if (relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        if (!isPtOnArcSimple(interPt1, ps, pe, pc, r, ccw) || !isPtOnArcSimple(interPt2, ps, pe, pc, r, ccw))
        {
            relation = EdgeRel::EDGE_REL_DISJOINT;
        }

        return relation;
    }

    return relation;
}

// 默认两个交点按线段方向。即，第一个交点离线段起始点更近
EdgeRel GeoUtility::calcSegCircleRel(ElePolyPtr pSeg, EleCirclePtr pCircle, MxPoint& interPt1, MxPoint& interPt2)
{
    //auto relation = EdgeRel::EDGE_REL_DISJOINT;

    auto rect1 = pSeg->CalcRect();
    auto rect2 = pCircle->CalcRect();
    CRectEx tmpRect;
    if (!rect1.IntersectRect(rect2, tmpRect))
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    MxPoint segPS;
    MxPoint segPE;
    //bool bSeg = isSeg(pSeg, segPS, segPE);

    int r = pCircle->getRadius();
    MxPoint pc = pCircle->getCenter();
    MxPoint arcPS = pCircle->getStart();
    MxPoint arcPE = arcPS;

    return calcSegCircleRel(segPS, segPE, pc, r, interPt1, interPt2);
}

// 默认两个交点按线段方向。即，第一个交点离线段起始点更近
EdgeRel GeoUtility::calcSegCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1,
    MxPoint& interPt2)
{
    // case 1. pc to seg dist > r : no intersection
    MxPoint foot;
    double perpDist = -1;
    bool ok = calcFootOnLine(pc, segPS, segPE, foot, perpDist);
    if (!ok || perpDist > r)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // case 2. pc to seg dist == r : one intersection
    int tol = g_tol_2;
    if (abs(perpDist - r) < tol)
    {
        if (samePoint(segPS, foot) || samePoint(segPE, foot))
        {
            return EdgeRel::EDGE_REL_ON_EDGE;
        }

        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // case 3. one seg end in circle, another out of it : one intersection
    double d1 = ptToPtDist(segPS, pc);
    double d2 = ptToPtDist(segPE, pc);

    MxPoint pt1;
    MxPoint pt2;

    // case 4. two intersections
    //int tolSame = 3;
    //double alpha = acos(perpDist * 1.0 / r);
    //int halfLenOfString = perpDist * tan(alpha);

    {
        double halfStringLen = sqrt(static_cast<double>(r) * r - perpDist * perpDist);
        MxPoint stringVector{ segPE.x() - segPS.x(), segPE.y() - segPS.y() };
        double vectorLen = sqrt(
            static_cast<double>(stringVector.x()) * stringVector.x() + static_cast<double>(stringVector.y()) *
            stringVector.y());
        GeoDoublePoint unitVector{ (stringVector.x() / vectorLen), (stringVector.y() / vectorLen) };
        pt1 = MxPoint{
            static_cast<int>(foot.x() + unitVector.x * halfStringLen),
            static_cast<int>(foot.y() + unitVector.y * halfStringLen)
        };
        pt2 = MxPoint{
            static_cast<int>(foot.x() - unitVector.x * halfStringLen),
            static_cast<int>(foot.y() - unitVector.y * halfStringLen)
        };
    }

    if ((d1 > r && d2 < r) || (d1 < r && d2 > r))
    {
        bool bBetween1 = isPtOnSeg(pt1, segPS, segPE);
        if (bBetween1)
        {
            interPt1 = pt1;
        }
        bool bBetween2 = isPtOnSeg(pt2, segPS, segPE);
        if (bBetween2)
        {
            interPt1 = pt2;
        }

        if (!bBetween1 && !bBetween2)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    // 默认两个交点按线段方向。即，第一个交点离线段起始点更近
    double dist1 = ptToPtDist(segPS, pt1);
    double dist2 = ptToPtDist(segPS, pt2);
    if (dist1 < dist2)
    {
        interPt1 = pt1;
        interPt2 = pt2;
    }
    else
    {
        interPt1 = pt2;
        interPt2 = pt1;
    }

    // check box
    int minX1 = std::min(segPS.x(), segPE.x());
    int minY1 = std::min(segPS.y(), segPE.y());
    int maxX1 = std::max(segPS.x(), segPE.x());
    int maxY1 = std::max(segPS.y(), segPE.y());
    CRectEx rect1{ minX1, minY1, maxX1, maxY1 };

    int rectTol = g_tol_100;
    int x1 = interPt1.x();
    int y1 = interPt1.y();
    CRectEx ptRect1{ x1 - rectTol, y1 - rectTol, x1 + rectTol, y1 + rectTol };

    bool bInterPt1Valid = true;
    bool bInterPt2Valid = true;

    CRectEx tmpRect;
    if (!rect1.IntersectRect(ptRect1, tmpRect))
    {
        bInterPt1Valid = false;
    }

    int x2 = interPt2.x();
    int y2 = interPt2.y();
    CRectEx ptRect2{ x2 - rectTol, y2 - rectTol, x2 + rectTol, y2 + rectTol };
    if (!rect1.IntersectRect(ptRect2, tmpRect))
    {
        bInterPt2Valid = false;
    }

    if (!bInterPt1Valid && !bInterPt2Valid)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (bInterPt1Valid && !bInterPt2Valid)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (!bInterPt1Valid && bInterPt2Valid)
    {
        interPt1 = interPt2;
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    return EdgeRel::EDGE_REL_INTERSECT_TWO;
}

EdgeRel GeoUtility::calcSegCircleRel(MxPoint segPS, MxPoint segPE, EleCirclePtr pCircle, MxPoint& interPt1,
    MxPoint& interPt2)
{
    MxPoint pc = pCircle->getCenter();
    int r = pCircle->getRadius();
    return calcSegCircleRel(segPS, segPE, pc, r, interPt1, interPt2);
}

EdgeRel GeoUtility::calcSegEllipseRel(ElePolyPtr pSeg, EleEllipsePtr pEllipse, MxPoint& interPt1, MxPoint& interPt2)
{
    auto rect1 = pSeg->CalcRect();
    auto rect2 = pEllipse->CalcRect();
    CRectEx tmpRect;
    if (!rect1.IntersectRect(rect2, tmpRect))
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    auto p11 = pSeg->GetPtListNode(0);
    auto p12 = pSeg->GetPtListNode(1);

    return calcSegEllipseRel(p11, p12, pEllipse, interPt1, interPt2);
}

EdgeRel GeoUtility::calcSegEllipseRel(ElePolyPtr pSeg, EleEllipsePtr pEllipse, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex)
{
    auto rect1 = pSeg->CalcRect();
    auto rect2 = pEllipse->CalcRect();
    CRectEx tmpRect;
    if (!rect1.IntersectRect(rect2, tmpRect))
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    auto p11 = pSeg->GetPtListNode(0);
    auto p12 = pSeg->GetPtListNode(1);

    return calcSegEllipseRel(p11, p12, pEllipse, interPts, edgeIndex);
}

EdgeRel GeoUtility::calcSegEllipseRel(MxPoint segPS, MxPoint segPE, EleEllipsePtr pEllipse, MxPoint& interPt1,
    MxPoint& interPt2)
{
    std::vector<MxPoint> pts;

    QList<ElementBase*> arcs = pEllipse->getArcList();
    for (auto pEdge : arcs)
    {
        if (pEdge->getElementType() == ELEMENT_ARC)
        {
            auto pArc = static_cast<ElementArc*>(pEdge);
            if (pArc)
            {
                MxPoint p1;
                MxPoint p2;

                auto ps = pArc->getStart();
                auto pe = pArc->getEnd();
                auto pc = pArc->getCenter();
                bool ccw = pArc->getCCW();
                int r = pArc->getRadius();

                EdgeRel localRel = calcSegArcRel(segPS, segPE, pc, ps, pe, ccw, r, p1, p2);

                if (localRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
                {
                    pts.push_back(p1);
                }
                else if (localRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
                {
                    pts.push_back(p1);
                    pts.push_back(p2);
                }
            }
        }
        else
        {
            if (pEdge->getElementType() == ELEMENT_POLYLINE)
            {
                auto pSeg2 = static_cast<ElementPolyline*>(pEdge);
                if (pSeg2)
                {
                    auto p21 = pSeg2->GetPtListNode(0);
                    auto p22 = pSeg2->GetPtListNode(1);

                    MxPoint interPt;
                    EdgeRel localRel = calcSegsRel(segPS, segPE, p21, p22, interPt);
                    if (localRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
                    {
                        pts.push_back(interPt);
                    }
                }
            }
        }
    }

    size_t nInter = pts.size();
    if (0 == nInter)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (1 == nInter)
    {
        interPt1 = pts[0];
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        interPt1 = pts[0];
        interPt2 = pts[1];
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    return EdgeRel::EDGE_REL_INTERSECT_MANY;
}

EdgeRel GeoUtility::calcSegEllipseRel(MxPoint segPS, MxPoint segPE, EleEllipsePtr pEllipse,
    std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex)
{
    QList<ElementBase*> arcs = pEllipse->getArcList();

    for (int i = 0; i < arcs.size(); i++)
    {
        auto pEdge = arcs[i];

        if (pEdge->getElementType() == ELEMENT_ARC)
        {
            auto pArc = static_cast<ElementArc*>(pEdge);
            if (pArc)
            {
                MxPoint p1;
                MxPoint p2;

                auto ps = pArc->getStart();
                auto pe = pArc->getEnd();
                auto pc = pArc->getCenter();
                bool ccw = pArc->getCCW();
                int r = pArc->getRadius();

                EdgeRel localRel = calcSegArcRel(segPS, segPE, pc, ps, pe, ccw, r, p1, p2);

                if (localRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
                {
                    interPts.push_back(p1);
                    edgeIndex.push_back(i);
                }
                else if (localRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
                {
                    interPts.push_back(p1);
                    interPts.push_back(p2);
                    edgeIndex.push_back(i);
                    edgeIndex.push_back(i);
                }
            }
        }
        else
        {
            if (pEdge->getElementType() == ELEMENT_POLYLINE)
            {
                auto pSeg2 = static_cast<ElementPolyline*>(pEdge);
                if (pSeg2)
                {
                    auto p21 = pSeg2->GetPtListNode(0);
                    auto p22 = pSeg2->GetPtListNode(1);

                    MxPoint interPt;
                    EdgeRel localRel = calcSegsRel(segPS, segPE, p21, p22, interPt);
                    if (localRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
                    {
                        interPts.push_back(interPt);
                        edgeIndex.push_back(i);
                    }
                }
            }
        }
    }

    int nInter = static_cast<int>(interPts.size());
    if (0 == nInter)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (1 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    return EdgeRel::EDGE_REL_INTERSECT_MANY;
}

EdgeRel GeoUtility::calcLineCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1,
    MxPoint& interPt2)
{
    // case 1. pc to seg dist > r : no intersection
    int tol = g_tol_10;
    MxPoint foot;
    double perpDist = -1;
    bool ok = calcFootOnLine(pc, segPS, segPE, foot, perpDist);
    if (!ok || perpDist > r + tol)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    double halfStringLen = sqrt(1.0 * r * r - perpDist * perpDist);
    MxPoint stringVector{ segPE.x() - segPS.x(), segPE.y() - segPS.y() };
    double vectorLen = sqrt(
        static_cast<double>(stringVector.x()) * stringVector.x() + static_cast<double>(stringVector.y()) * stringVector.
        y());
    GeoDoublePoint unitVector{ (stringVector.x() / vectorLen), (stringVector.y() / vectorLen) };
    auto pt1 = MxPoint{
        static_cast<int>(foot.x() + unitVector.x * halfStringLen),
        static_cast<int>(foot.y() + unitVector.y * halfStringLen)
    };
    auto pt2 = MxPoint{
        static_cast<int>(foot.x() - unitVector.x * halfStringLen),
        static_cast<int>(foot.y() - unitVector.y * halfStringLen)
    };

    interPt1 = pt1;
    interPt2 = pt2;

    if (abs(perpDist - r) < tol)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }
    return EdgeRel::EDGE_REL_INTERSECT_TWO;
}

EdgeRel GeoUtility::calcLineCircleRel(MxPoint segPS, MxPoint segPE, EleCirclePtr pCircle, MxPoint& interPt1,
    MxPoint& interPt2)
{
    return calcLineCircleRel(segPS, segPE, pCircle->getCenter(), pCircle->getRadius(), interPt1, interPt2);
}

EdgeRel GeoUtility::calcArcsRel(EleArcPtr pArc1, EleArcPtr pArc2, MxPoint& interPt1, MxPoint& interPt2)
{
    MxPoint pc1 = pArc1->getCenter();
    MxPoint pc2 = pArc2->getCenter();
    double r1 = pArc1->getRadius();
    double r2 = pArc2->getRadius();

    int pcx1 = pc1.x();
    int pcy1 = pc1.x();
    int pcx2 = pc2.x();
    int pcy2 = pc2.x();

    CRectEx tmpRect;
    CRectEx rect1{
        static_cast<int>(pcx1 - r1), static_cast<int>(pcy1 - r1), static_cast<int>(pcx1 + r1),
        static_cast<int>(pcy1 + r1)
    };
    CRectEx rect2{
        static_cast<int>(pcx2 - r2), static_cast<int>(pcy2 - r2), static_cast<int>(pcx2 + r2),
        static_cast<int>(pcy2 + r2)
    };

    if (!rect1.IntersectRect(rect2, tmpRect))
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    MxPoint ps1 = pArc1->getStart();
    MxPoint pe1 = pArc1->getEnd();
    bool ccw1 = pArc1->getCCW();

    MxPoint ps2 = pArc2->getStart();
    MxPoint pe2 = pArc2->getEnd();
    bool ccw2 = pArc2->getCCW();

    return calcArcsRel(ps1, pe1, pc1, r1, ccw1, ps2, pe2, pc2, r2, ccw2, interPt1, interPt2);
}

EdgeRel GeoUtility::calcArcsRel(MxPoint ps1, MxPoint pe1, MxPoint pc1, int r1, bool ccw1, MxPoint ps2, MxPoint pe2,
    MxPoint pc2, int r2, bool ccw2, MxPoint& interPt1, MxPoint& interPt2)
{
    EdgeRel relation = calcCirclesRel(pc1, pc2, r1, r2, interPt1, interPt2);

    if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE || relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        // check whether inter pt on arcs.
        if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            bool pt1OnArc1 = false;
            bool pt1OnArc2 = false;

            pt1OnArc1 = isPtOnArcSimple(interPt1, ps1, pe1, pc1, r1, ccw1);

            if (!pt1OnArc1)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }

            pt1OnArc2 = isPtOnArcSimple(interPt1, ps2, pe2, pc2, r2, ccw2);
            if (!pt1OnArc2)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }

            return EdgeRel::EDGE_REL_INTERSECT_ONE;
        }

        if (relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            bool pt1OnArc1 = false;
            bool pt1OnArc2 = false;
            bool pt2OnArc1 = false;
            bool pt2OnArc2 = false;

            pt1OnArc1 = isPtOnArcSimple(interPt1, ps1, pe1, pc1, r1, ccw1);
            pt1OnArc2 = isPtOnArcSimple(interPt1, ps2, pe2, pc2, r2, ccw2);
            pt2OnArc1 = isPtOnArcSimple(interPt2, ps1, pe1, pc1, r1, ccw1);
            pt2OnArc2 = isPtOnArcSimple(interPt2, ps2, pe2, pc2, r2, ccw2);

            if (!pt1OnArc1 && !pt1OnArc2 && !pt2OnArc1 && !pt2OnArc2)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }

            if (pt1OnArc1 && pt1OnArc2 && pt2OnArc1 && pt2OnArc2)
            {
                return EdgeRel::EDGE_REL_INTERSECT_TWO;
            }

            if (pt1OnArc1 && pt1OnArc2 && !pt2OnArc1 && !pt2OnArc2)
            {
                return EdgeRel::EDGE_REL_INTERSECT_ONE;
            }

            if (!pt1OnArc1 && !pt1OnArc2 && pt2OnArc1 && pt2OnArc2)
            {
                interPt1 = interPt2;
                return EdgeRel::EDGE_REL_INTERSECT_ONE;
            }
        }
    }
    else
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcArcCircleRel(MxPoint ps1, MxPoint pe1, MxPoint pc1, int r1, bool ccw1, MxPoint ps2, MxPoint pc2,
    int r2, MxPoint& interPt1, MxPoint& interPt2)
{
    EdgeRel relation = calcCirclesRel(pc1, pc2, r1, r2, interPt1, interPt2);

    if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE || relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        // check whether inter pt on arcs.
        bool pt1OnArc1 = false;
        bool pt2OnArc1 = false;
        if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE || relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            pt1OnArc1 = isPtOnArcSimple(interPt1, ps1, pe1, pc1, r1, ccw1);

            if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE && !pt1OnArc1)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }
        }

        if (relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            pt2OnArc1 = isPtOnArcSimple(interPt2, ps1, pe1, pc1, r1, ccw1);
            if (!pt1OnArc1 && !pt2OnArc1)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }
        }

        if (relation == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            return EdgeRel::EDGE_REL_INTERSECT_ONE;
        }
        if (relation == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            if (pt1OnArc1 && !pt2OnArc1)
            {
                return EdgeRel::EDGE_REL_INTERSECT_ONE;
            }

            if (pt2OnArc1 && !pt1OnArc1)
            {
                interPt1 = interPt2;
                return EdgeRel::EDGE_REL_INTERSECT_ONE;
            }

            return EdgeRel::EDGE_REL_INTERSECT_TWO;
        }
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcSegPolyRel(ElePolyPtr pSeg, ElePolyPtr pPolyline, bool needOnEdgeInterPt)
{
    if (pSeg->GetPtListCount() < 2 || pPolyline->GetPtListCount() < 2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    auto segPS = pSeg->GetPtListNode(0);
    auto segPE = pSeg->GetPtListNode(1);

    std::vector<MxPoint> interPts;
    std::vector<int> edgeIndex;
    bool sweepFromLeft;
    return calcSegPolyRel(segPS, segPE, pPolyline, interPts, edgeIndex, sweepFromLeft, needOnEdgeInterPt);
}

EdgeRel GeoUtility::calcSegPolyRel(ElePolyPtr pSeg, ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
    bool needOnEdgeInterPt)
{
    if (pSeg->GetPtListCount() < 2 || pPolyline->GetPtListCount() < 2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    auto segPS = pSeg->GetPtListNode(0);
    auto segPE = pSeg->GetPtListNode(1);

    std::vector<int> edgeIndex;
    bool sweepFromLeft;
    return calcSegPolyRel(segPS, segPE, pPolyline, interPts, edgeIndex, sweepFromLeft, needOnEdgeInterPt);
}

EdgeRel GeoUtility::calcSegPolyRel(MxPoint segPS, MxPoint segPE, ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex,
    bool& sweepFromLeft, bool needOnEdgeInterPt)
{
    int nInter = 0;

    auto pts = pPolyline->GetPts();
    int n = pts.size();

	for (int i = 0; i < n - 1; i++)
    {
        auto subSegPS = pts.at(i);
        auto subSegPE = pts.at(i + 1);

        MxPoint interPt;
        EdgeRel rel = calcSegsRel2(segPS, segPE, subSegPS, subSegPE, interPt);

        if ((needOnEdgeInterPt && rel == EdgeRel::EDGE_REL_ON_EDGE) || rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            bool foundSame = false;
            for (size_t j = 0; j < interPts.size(); j++)
            {
                if (samePoint(interPts[j], interPt))
                {
                    foundSame = true;
                    break;
                }
            }

            if (!foundSame)
            {
                nInter++;
                interPts.push_back(interPt);
                edgeIndex.push_back(i);

                sweepFromLeft = ptOnLineLeft(interPt, subSegPS, subSegPE);
            }
        }
    }

    if (nInter == 0)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (nInter == 1)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (nInter == 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    if (nInter > 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_MANY;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

// calc the ange (in degree) of pt to pc considering pc as origin.
double GeoUtility::calcPtAngleToArcCenter(MxPoint pt, MxPoint pc)
{
    double dy = pt.y() - pc.y();
    double dx = pt.x() - pc.x();
    double angle = 0;

    if (dx < ZERO)
    {
        if (dy > 0)
        {
            angle = GEO_PI / 2;
        }
        else if (dy < 0)
        {
            angle = GEO_PI * 3 / 2;
        }
        else
        {
            angle = 0; //error
        }

        return angle * 180;
    }

    angle = atan(abs(abs(dy / dx)));

    // first region
    if (dx > 0 && dy > 0)
    {
        return angle * 180;
    }

    // second region
    if (dx < 0 && dy > 0)
    {
        return angle * 180 + 90;
    }

    // third region
    if (dx < 0 && dy < 0)
    {
        return angle * 180 + 180;
    }

    // fourth region
    if (dx > 0 && dy < 0)
    {
        return angle * 180 + 270;
    }

    return 0.0;
}

bool GeoUtility::isXRayRectInter(MxPoint rayPt1, MxPoint rayPt2, CRectEx rect)
{
    //int minX = rect.Xmin;
    int minY = rect.Ymin;
    int maxX = rect.Xmax;
    int maxY = rect.Ymax;

    int x = rayPt1.x();
    int y = rayPt1.y();

    if (!isBetween(y, minY, maxY))
    {
        return false;
    }

    if (x <= maxX)
    {
        return true;
    }

    return false;
}

// calc edge to edge relation
EdgeRel GeoUtility::calcEdgesRel(ElementBase* pEdge1, ElementBase* pEdge2, MxPoint& interPt1, MxPoint& interPt2)
{
	if (!pEdge1 || !pEdge2)
	{
		return EdgeRel::EDGE_REL_DISJOINT;
	}

    MxPoint p11;
    MxPoint p12;
    MxPoint p21;
    MxPoint p22;
    bool bSeg1 = isSeg(pEdge1, p11, p12);
    bool bSeg2 = isSeg(pEdge2, p21, p22);

    // 1. seg to seg
    if (bSeg1 && bSeg2)
    {
        return calcSegsRel(p11, p12, p21, p22, interPt1);
    }

    // 2. seg to arc
    if (bSeg1 || bSeg2)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(bSeg1 ? pEdge1 : pEdge2);
        auto pArc = dynamic_cast<EleArcPtr>(bSeg1 ? pEdge2 : pEdge1);
        if (pPolyline && pArc)
        {
            return calcSegArcRel(pPolyline, pArc, interPt1, interPt2);
        }
    }

    // 3. arc to arc
    if (!bSeg1 && !bSeg2)
    {
        auto pArc1 = dynamic_cast<EleArcPtr>(pEdge1);
        auto pArc2 = dynamic_cast<EleArcPtr>(pEdge2);
        if (pArc1 && pArc2)
        {
            return calcArcsRel(pArc1, pArc2, interPt1, interPt2);
        }
    }

    // 4. seg to polyline
    bool bPolyline2 = isPolyline(pEdge2);
    if (bSeg1 && bPolyline2)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge1);
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge2);

        if (pSeg && pPolyline)
        {
            return calcSegPolyRel(pSeg, pPolyline);
        }
    }

    bool bPolyline1 = isPolyline(pEdge1);
    if (bSeg2 && bPolyline1)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge2);
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge1);

        if (pSeg && pPolyline)
        {
            return calcSegPolyRel(pSeg, pPolyline);
        }
    }

    // 5. polygon to polygon
    if (bPolyline1 && bPolyline2)
    {
    }

    // 6. seg to circle
    if (bSeg1 && pEdge2->getElementType() == ELEMENT_CIRCLE)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge1);
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge2);

        return calcSegCircleRel(pSeg, pCircle, interPt1, interPt2);
    }

    if (bSeg2 && pEdge1->getElementType() == ELEMENT_CIRCLE)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge2);
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge1);

        return calcSegCircleRel(pSeg, pCircle, interPt1, interPt2);
    }

    // 7. circle to circle
    if (pEdge1->getElementType() == ELEMENT_CIRCLE && pEdge2->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle1 = dynamic_cast<EleCirclePtr>(pEdge1);
        auto pCircle2 = dynamic_cast<EleCirclePtr>(pEdge2);

        if (pCircle1 && pCircle2)
        {
            auto c1 = pCircle1->getCenter();
            auto c2 = pCircle2->getCenter();
            int r1 = pCircle1->getRadius();
            int r2 = pCircle2->getRadius();
            return calcCirclesRel(c1, c2, r1, r2, interPt1, interPt2);
        }
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcEdgesRel(ElementBase* pEdge1, ElementBase* pEdge2, std::vector<MxPoint>& interPts)
{
    MxPoint interPt1;
    MxPoint interPt2;

    MxPoint p11;
    MxPoint p12;
    MxPoint p21;
    MxPoint p22;
    bool bSeg1 = isSeg(pEdge1, p11, p12);
    bool bSeg2 = isSeg(pEdge2, p21, p22);

    // 1. seg to seg
    if (bSeg1 && bSeg2)
    {
        auto rel = calcSegsRel(p11, p12, p21, p22, interPt1);
        interPts.push_back(interPt1);
        return rel;
    }

    // 2. seg to arc
    if (bSeg1 || bSeg2)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(bSeg1 ? pEdge1 : pEdge2);
        auto pArc = dynamic_cast<EleArcPtr>(bSeg1 ? pEdge2 : pEdge1);
        if (pPolyline && pArc)
        {
            auto rel = calcSegArcRel(pPolyline, pArc, interPt1, interPt2);

            if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt1);
            }

            if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt2);
            }

            return rel;
        }
    }

    // 3. arc to arc
    if (!bSeg1 && !bSeg2)
    {
        auto pArc1 = dynamic_cast<EleArcPtr>(pEdge1);
        auto pArc2 = dynamic_cast<EleArcPtr>(pEdge2);
        if (pArc1 && pArc2)
        {
            auto rel = calcArcsRel(pArc1, pArc2, interPt1, interPt2);

            if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt1);
            }

            if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt2);
            }

            return rel;
        }
    }

    // 4. seg to polyline
    bool bPolyline2 = isPolyline(pEdge2);

    if (bSeg1 && bPolyline2)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge1);
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge2);

        if (pSeg && pPolyline)
        {
            std::vector<int> edgeIndex;
            auto rel = calcSegPolyRel(pSeg, pPolyline, interPts);

            return rel;
        }
    }

    bool bPolyline1 = isPolyline(pEdge1);
    if (bSeg2 && bPolyline1)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge2);
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge1);

        if (pSeg && pPolyline)
        {
            auto rel = calcSegPolyRel(pSeg, pPolyline);

            if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt1);
            }

            if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt2);
            }

            return rel;
        }
    }

    // 5. polygon to polygon
    if (bPolyline1 && bPolyline2)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEdge1);
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEdge2);

        int n1 = pPolyline1->GetPtListCount();
        auto pts1 = pPolyline1->GetPts();

        int n2 = pPolyline2->GetPtListCount();
        auto pts2 = pPolyline2->GetPts();

        for (int i = 0; i < n1 - 1; i++)
        {
            auto pt11 = pts1.at(i);
            auto pt12 = pts1.at(i + 1);

            for (int j = 0; j < n2 - 1; j++)
            {
                auto pt21 = pts2.at(j);
                auto pt22 = pts2.at(j + 1);

                MxPoint interPt;
                EdgeRel segsRel = calcSegsRel(pt11, pt12, pt21, pt22, interPt);

                if (EdgeRel::EDGE_REL_DISJOINT != segsRel)
                {
                    bool found = false;
                    for (const auto& pt : interPts)
                    {
                        if (samePoint(pt, interPt))
                        {
                            found = true;
                        }
                    }

                    if (!found)
                    {
                        interPts.push_back(interPt);
                    }
                }
            }
        }

        auto rel = EdgeRel::EDGE_REL_DISJOINT;
        size_t n = interPts.size();
        if (n == 1)
        {
            rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
        }
        else if (n == 2)
        {
            rel = EdgeRel::EDGE_REL_INTERSECT_TWO;
        }
        else if (n > 2)
        {
            rel = EdgeRel::EDGE_REL_INTERSECT_MANY;
        }

        return rel;
    }

    // 6. seg to circle
    if (bSeg1 && pEdge2->getElementType() == ELEMENT_CIRCLE)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge1);
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge2);

        auto rel = calcSegCircleRel(pSeg, pCircle, interPt1, interPt2);

        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt1);
        }

        if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt2);
        }

        return rel;
    }

    if (bSeg2 && pEdge1->getElementType() == ELEMENT_CIRCLE)
    {
        auto pSeg = dynamic_cast<ElePolyPtr>(pEdge2);
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge1);

        auto rel = calcSegCircleRel(pSeg, pCircle, interPt1, interPt2);

        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt1);
        }

        if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt2);
        }

        return rel;
    }

    // 7. circle to circle
    if (pEdge1 && pEdge2 &&
        pEdge1->getElementType() == ELEMENT_CIRCLE && pEdge2->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle1 = dynamic_cast<EleCirclePtr>(pEdge1);
        auto pCircle2 = dynamic_cast<EleCirclePtr>(pEdge2);

        auto c1 = pCircle1->getCenter();
        auto c2 = pCircle2->getCenter();
        int r1 = pCircle1->getRadius();
        int r2 = pCircle2->getRadius();

        auto rel = calcCirclesRel(c1, c2, r1, r2, interPt1, interPt2);

        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt1);
        }

        if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt2);
        }

        return rel;
    }

    // 8. polyline to arc
    if ((bPolyline1 && pEdge2->getElementType() == ELEMENT_ARC) ||
        (bPolyline2 && pEdge1->getElementType() == ELEMENT_ARC))
    {
        ElementPolyline* pPoly = nullptr;
        ElementArc* pArc = nullptr;
        if (bPolyline1 && pEdge2->getElementType() == ELEMENT_ARC)
        {
            pPoly = dynamic_cast<ElementPolyline*>(pEdge1);
            pArc = dynamic_cast<EleArcPtr>(pEdge2);
        }
        else
        {
            pPoly = dynamic_cast<ElementPolyline*>(pEdge2);
            pArc = dynamic_cast<EleArcPtr>(pEdge1);
        }

        auto pc = pArc->getCenter();
        auto ps = pArc->getStart();
        auto pe = pArc->getEnd();
        bool ccw = pArc->getCCW();
        int r = pArc->getRadius();

		auto pts = pPoly->GetPts();
        int nPt = pts.size();

        for (int i = 0; i < nPt - 1; i++)
        {
            auto p1 = pts.at(i);
            auto p2 = pts.at(i + 1);

            auto rel = calcSegArcRel(p1, p2, pc, ps, pe, ccw, r, interPt1, interPt2);

            if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel || EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt1);
            }

            if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
            {
                interPts.push_back(interPt2);
            }
        }

        size_t s = interPts.size();

        if (0 == s)
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        if (1 == s)
        {
            return EdgeRel::EDGE_REL_INTERSECT_ONE;
        }

        if (2 == s)
        {
            return EdgeRel::EDGE_REL_INTERSECT_TWO;
        }

        if (s > 2)
        {
            return EdgeRel::EDGE_REL_INTERSECT_MANY;
        }
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcSegEdgeRel(MxPoint p1, MxPoint p2, ElementBase* pEdge, MxPoint& interPt1, MxPoint& interPt2,
    bool& sweepFromLeft)
{
    if (!pEdge)
    {
        LOG_WARNING("pEdge is null in calcSegEdgeRel");
        return EdgeRel::EDGE_REL_DISJOINT;
	}

    // 1.
    MxPoint p21;
    MxPoint p22;
    if (isSeg(pEdge, p21, p22))
    {
        return calcSegsRel(p1, p2, p21, p22, interPt1);
    }

    // 2.
    bool bPolyline = isPolyline(pEdge);
    if (bPolyline)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

        if (!pPolyline)
        {
            LOG_ERROR("Failed to cast to polyline in calcSegEdgeRel");
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        std::vector<MxPoint> interPts;
        std::vector<int> edgeIndex;
        return calcSegPolyRel(p1, p2, pPolyline, interPts, edgeIndex, sweepFromLeft);
    }

    // 3.
    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge);

        if (!pCircle)
        {
            LOG_ERROR("Failed to cast to circle in calcSegEdgeRel");
            return EdgeRel::EDGE_REL_DISJOINT;
        }

        auto pc = pCircle->getCenter();
        int r = pCircle->getRadius();

        return calcSegCircleRel(p1, p2, pc, r, interPt1, interPt2);
    }

    // 4.
    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEdge);

        if (pArc)
        {
            auto pc = pArc->getCenter();
            int r = pArc->getRadius();
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            bool ccw = pArc->getCCW();

            return calcSegArcRel(p1, p2, pc, ps, pe, ccw, r, interPt1, interPt2);
        }
    }

    return EdgeRel();
}

EdgeRel GeoUtility::calcSegEdgeRel(MxPoint p1, MxPoint p2, ElementBase* pEdge, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex, bool& sweepFromLeft)
{
    if (!pEdge)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // 1.
    MxPoint p21;
    MxPoint p22;
    if (isSeg(pEdge, p21, p22))
    {
        MxPoint interPt;
        auto rel = calcSegsRel(p1, p2, p21, p22, interPt);
        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel)
        {
            interPts.push_back(interPt);
            edgeIndex.push_back(0);

            auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);
            if (pPolyline)
            {
                auto polyPt1 = pPolyline->GetPtListNode(0);
                //auto polyPt2 = pPolyline->GetPtListNode(1);
                sweepFromLeft = ptOnLineLeft(polyPt1, p1, p2);
            }
        }

        return rel;
    }

    // 2.
    bool bPolyline = isPolyline(pEdge);
    if (bPolyline)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

        if (pPolyline)
        {
            return calcSegPolyRel(p1, p2, pPolyline, interPts, edgeIndex, sweepFromLeft);
        }
    }

    // 3.
    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge);

        int r = pCircle->getRadius();
        MxPoint pc = pCircle->getCenter();

        MxPoint interPt1;
        MxPoint interPt2;
        auto rel = calcSegCircleRel(p1, p2, pc, r, interPt1, interPt2);
        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel)
        {
            interPts.push_back(interPt1);
            edgeIndex.push_back(0);
        }
        else if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(0);
            edgeIndex.push_back(0);
        }

        return rel;
    }

    // 4.
    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEdge);

        auto pc = pArc->getCenter();
        int r = pArc->getRadius();
        auto ps = pArc->getStart();
        auto pe = pArc->getEnd();
        bool ccw = pArc->getCCW();

        MxPoint interPt1;
        MxPoint interPt2;
        auto rel = calcSegArcRel(p1, p2, pc, ps, pe, ccw, r, interPt1, interPt2);

        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel)
        {
            // in case r does not equal to dist from ps to pc
            int dist1 = ptToPtDist(ps, pc);
            int dist2 = ptToPtDist(interPt1, pc);
            if (abs(dist1 - dist2) > DATA_UNIT * 0.1)
            {
                MxPoint dir{ interPt1.x() - pc.x(), interPt1.y() - pc.y() };
                MxPoint ptOnArc = extendPt(pc, dir, dist1);
                interPt1 = ptOnArc;
            }

            interPts.push_back(interPt1);
            edgeIndex.push_back(0);
        }
        else if (EdgeRel::EDGE_REL_INTERSECT_TWO == rel)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(0);
            edgeIndex.push_back(0);
        }

        sweepFromLeft = isArcSweepFromLeft(p1, p2, interPt1, pArc);

        return rel;
    }

    if (pEdge->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pEdge);

        if (pEllipse)
        {
            auto rel = calcSegEllipseRel(p1, p2, pEllipse, interPts, edgeIndex);

            return rel;
        }
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcPolylineItSelfRel(ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    if (!pPolyline)
    {
        return rel;
    }

    // pt id ~ inter pts
    std::map<int, std::vector<MxPoint>> interMap;

    int tol = g_tol_2;

    auto pts = pPolyline->GetPts();
    int nPt = pts.size();

    for (int i = 0; i < nPt - 1; i++)
    {
        auto p11 = pts.at(i);
        auto p12 = pts.at(i + 1);

        for (int j = i + 2; j < nPt - 1; j++)
        {
            auto p21 = pts.at(j);
            auto p22 = pts.at(j + 1);

            if (samePoint(p12, p21, tol))
            {
                continue;
            }
            if (samePoint(p12, p22, tol))
            {
                continue;
            }

            if (samePoint(p11, p21, tol))
            {
                continue;
            }
            if (samePoint(p11, p22, tol))
            {
                continue;
            }

            MxPoint interPt;
            EdgeRel rel0 = calcSegsRel(p11, p12, p21, p22, interPt);
            if (rel0 == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            interMap[i].push_back(interPt);
            interMap[j].push_back(interPt);
        }
    }

    interPts.clear();
    edgeIndex.clear();

    std::vector<int> ids;

    for (auto& item : interMap)
    {
        ids.push_back(item.first);
    }

    for (auto id : ids)
    {
        auto& localPts = interMap[id];
		for (auto& pt : localPts)
        {
            edgeIndex.push_back(id);
            interPts.push_back(pt);
        }
    }

    int nInter = static_cast<int>(interPts.size());
    if (0 == nInter)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (1 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    return EdgeRel::EDGE_REL_INTERSECT_MANY;
}

EdgeRel GeoUtility::calcArcEdgeRel(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, ElementBase* pEdge,
    std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    interPts.clear();
    edgeIndex.clear();

    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc2 = dynamic_cast<EleArcPtr>(pEdge);

        if (pArc2)
        {
            MxPoint ps2 = pArc2->getStart();
            MxPoint pe2 = pArc2->getEnd();
            MxPoint pc2 = pArc2->getCenter();
            double r2 = pArc2->getRadius();
            bool ccw2 = pArc2->getCCW();

            MxPoint interPt1;
            MxPoint interPt2;

            rel = calcArcsRel(ps, pe, pc, r, ccw, ps2, pe2, pc2, r2, ccw2, interPt1, interPt2);

            if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
            {
                interPts.push_back(interPt1);
                edgeIndex.push_back(0);
            }
            else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                interPts.push_back(interPt1);
                interPts.push_back(interPt2);
                edgeIndex.push_back(0);
                edgeIndex.push_back(0);
            }
        }

        return rel;
    }

    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge);

        if (!pCircle)
        {
            return rel;
        }

        MxPoint ps2 = pCircle->getStart();
        MxPoint pc2 = pCircle->getCenter();
        double r2 = pCircle->getRadius();

        MxPoint interPt1;
        MxPoint interPt2;

        rel = calcArcCircleRel(ps, pe, pc, r, ccw, ps2, pc2, r2, interPt1, interPt2);

        if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            interPts.push_back(interPt1);
            edgeIndex.push_back(0);
        }
        else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(0);
            edgeIndex.push_back(0);
        }
    }

    if (pEdge->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

        if (!pPolyline)
        {
            return rel;
        }

        rel = calcArcPolylineRel(ps, pe, pc, r, ccw, pPolyline, interPts, edgeIndex);
    }

    return rel;
}

EdgeRel GeoUtility::calcCircleEdgeRel(MxPoint pc, int r, bool ccw, ElementBase* pEdge, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    MxPoint ps{ pc.x() + r, pc.y() };

    interPts.clear();
    edgeIndex.clear();

    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEdge);

        if (!pArc)
        {
            return rel;
        }

        MxPoint ps2 = pArc->getStart();
        MxPoint pe2 = pArc->getEnd();
        MxPoint pc2 = pArc->getCenter();
        double r2 = pArc->getRadius();
        bool ccw2 = pArc->getCCW();

        MxPoint interPt1;
        MxPoint interPt2;
        rel = calcArcCircleRel(ps2, pe2, pc2, r2, ccw2, ps, pc, r, interPt1, interPt2);

        if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            interPts.push_back(interPt1);
            edgeIndex.push_back(0);
        }
        else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(0);
            edgeIndex.push_back(0);
        }
    }

    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge);

        if (!pCircle)
        {
            return rel;
        }

        MxPoint ps2 = pCircle->getStart();
        MxPoint pc2 = pCircle->getCenter();
        double r2 = pCircle->getRadius();

        MxPoint interPt1;
        MxPoint interPt2;

        rel = calcCirclesRel(pc, pc2, r, r2, interPt1, interPt2);

        if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            interPts.push_back(interPt1);
            edgeIndex.push_back(0);
        }
        else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(0);
            edgeIndex.push_back(0);
        }
    }

    if (pEdge->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

        if (!pPolyline)
        {
            return rel;
        }

        rel = calcCirclePolylineRel(pc, r, ccw, pPolyline, interPts, edgeIndex);

        for (size_t i = 0; i < interPts.size(); i++)
        {
            edgeIndex.push_back(0);
        }
    }

    return rel;
}

EdgeRel GeoUtility::calcArcPolylineRel(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, ElePolyPtr pPolyline,
    std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex)
{
    auto pts = pPolyline->GetPts();
    int nPt = pts.size();

    for (int i = 0; i < nPt - 1; i++)
    {
        auto p1 = pts.at(i);
        auto p2 = pts.at(i + 1);

        MxPoint interPt1;
        MxPoint interPt2;

        EdgeRel localRel = calcSegArcRel(p1, p2, pc, ps, pe, ccw, r, interPt1, interPt2);

        if (localRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            interPts.push_back(interPt1);
            edgeIndex.push_back(i);
        }
        else if (localRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            interPts.push_back(interPt1);
            interPts.push_back(interPt2);
            edgeIndex.push_back(i);
            edgeIndex.push_back(i);
        }
    }

    int nInter = static_cast<int>(interPts.size());
    if (0 == nInter)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (1 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    if (nInter > 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_MANY;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcCirclePolylineRel(MxPoint pc, int r, bool ccw, ElePolyPtr pPolyline,
    std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    auto pts = pPolyline->GetPts();
    int nPt = pts.size();

    for (int j = 1; j < nPt; j++)
    {
        auto pt1 = pts.at(j - 1);
        auto pt2 = pts.at(j);

        MxPoint interPt1;
        MxPoint interPt2;
        auto tmpRel = calcSegCircleRel(pt1, pt2, pc, r, interPt1, interPt2);

        if (tmpRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            if (interPts.empty())
            {
                interPts.push_back(interPt1);
            }
            else
            {
                auto lastPt = interPts.back();
                if (!samePoint(lastPt, interPt1))
                {
                    interPts.push_back(interPt1);
                }
            }
        }
        else if (tmpRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            if (interPts.empty())
            {
                interPts.push_back(interPt1);
            }
            else
            {
                auto lastPt = interPts.back();
                if (!samePoint(lastPt, interPt1))
                {
                    interPts.push_back(interPt1);
                }
            }

            interPts.push_back(interPt2);
        }
    }

    int s = static_cast<int>(interPts.size());
    if (s == 1)
    {
        rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
    }
    else if (s == 2)
    {
        rel = EdgeRel::EDGE_REL_INTERSECT_TWO;
    }
    else if (s > 2)
    {
        rel = EdgeRel::EDGE_REL_INTERSECT_MANY;
    }

    return rel;
}

// calc circle to circle relation
EdgeRel GeoUtility::calcCirclesRel(MxPoint& c1, MxPoint& c2, int r1, int r2, MxPoint& p1, MxPoint& p2)
{
    int tol = g_tol_2;
    double d;
    double cx1, cy1, cx2, cy2;
    double tolSameRadius = 0.001;

    cx1 = c1.x();
    cy1 = c1.y();
    cx2 = c2.x();
    cy2 = c2.y();

    // 1.
    if (abs(cx1 - cx2) < tol && abs(cy1 - cy2) < tol && abs(r1 - r2) < tol)
    {
        return EdgeRel::EDGE_REL_COINCIDENCE;
    }

    // 2.
    d = ptToPtDist(c1, c2);
    if (d > r1 + r2)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    // 3.
    if (d < fabs(r1 - r2))
    {
        //return r1 > r2 ? EdgeRel::EDGE_REL_COVER : EdgeRel::EDGE_REL_WITHIN;
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (abs(d - r1 - r2) < tolSameRadius)
    {
        double vector_x = cx2 - cx1;
        double vector_y = cy2 - cy1;
        double ratio = r1 / d;
        p1.setX(cx1 + vector_x * ratio);
        p1.setY(cy1 + vector_y * ratio);

        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }
    //string:dist seg between two intersecting points
    //circle center1 to string center
    double dist1 = (1.0 * r1 * r1 - 1.0 * r2 * r2 + d * d) / (2 * d);
    //circle center2 to string center
    double dist2 = d - dist1;

    double len_half_string = sqrt(1.0 * r1 * r1 - dist1 * dist1);
    double vector_x = cx2 - cx1;
    double vector_y = cy2 - cy1;
    double ratio = dist1 / d;

    double str_center_x = cx1 + ratio * vector_x;
    double str_center_y = cy1 + ratio * vector_y;

    vector_x = cx1 - str_center_x;
    vector_y = cy1 - str_center_y;
    // rotate 90 degree counter-clockwise
    double rotated_vec_x = -vector_y;
    double rotated_vec_y = vector_x;
    ratio = dist1 / len_half_string;
    p1.setX(str_center_x + rotated_vec_x / ratio);
    p1.setY(str_center_y + rotated_vec_y / ratio);

    vector_x = cx2 - str_center_x;
    vector_y = cy2 - str_center_y;
    // rotate 90 degree counter-clockwise
    rotated_vec_x = -vector_y;
    rotated_vec_y = vector_x;
    ratio = dist2 / len_half_string;
    p2.setX(str_center_x + rotated_vec_x / ratio);
    p2.setY(str_center_y + rotated_vec_y / ratio);

    return EdgeRel::EDGE_REL_INTERSECT_TWO;
}

EdgeRel GeoUtility::calcRayEdgeRel(MxPoint rayPt1, MxPoint rayPt2, ElementBase* pEdge, bool allowInterPtAtStart,
    MxPoint& interPt1, MxPoint& interPt2)
{
    int deltaX = abs(rayPt1.x() - rayPt2.x());
    int tol = deltaX > 100 ? 20 : 1;

    if (pEdge->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

        if (pPolyline)
        {
            std::vector<MxPoint> interPts;
            std::vector<int> edgeIndex;
            bool sweepFromLeft;
            auto rel = calcSegPolyRel(rayPt1, rayPt2, pPolyline, interPts, edgeIndex, sweepFromLeft);

            if (rel == EdgeRel::EDGE_REL_ON_EDGE || rel == EdgeRel::EDGE_REL_INTERSECT_ONE || rel ==
                EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                if (rel == EdgeRel::EDGE_REL_ON_EDGE || rel == EdgeRel::EDGE_REL_INTERSECT_ONE || rel ==
                    EdgeRel::EDGE_REL_INTERSECT_TWO)
                {
                    interPt1 = interPts[0];
                }

                if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
                {
                    interPt2 = interPts[1];
                }

                if (!allowInterPtAtStart && samePoint(rayPt1, interPt1, tol))
                {
                    return EdgeRel::EDGE_REL_DISJOINT;
                }

                if (!allowInterPtAtStart && samePoint(rayPt1, interPt2, tol))
                {
                    return EdgeRel::EDGE_REL_DISJOINT;
                }

                if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
                {
                    auto pts = pPolyline->GetPts();
                    int nPt = pts.size();

                    for (int j = 0; j < nPt - 1; j++)
                    {
                        auto p1 = pts.at(j);
                        auto p2 = pts.at(j + 1);

                        if ((samePoint(p1, interPt1, tol) && samePoint(p2, interPt2, tol)) ||
                            (samePoint(p2, interPt1, tol) && samePoint(p1, interPt2, tol)))
                        {
                            return EdgeRel::EDGE_REL_INTERSECT_ONE;
                        }
                    }
                }

                return rel;
            }

            if (rel == EdgeRel::EDGE_REL_INTERSECT_MANY)
            {
                size_t n = interPts.size();
                if (n % 2 == 0)
                {
                    interPt1 = interPts[0];
                    interPt2 = interPts[n - 1];
                    return EdgeRel::EDGE_REL_INTERSECT_TWO;
                }

                interPt1 = interPts[0];
                return EdgeRel::EDGE_REL_INTERSECT_ONE;
            }
        }
        else
        {
            return EdgeRel::EDGE_REL_DISJOINT;
        }
    }

    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEdge);
        if (pArc)
        {
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            auto pc = pArc->getCenter();
            bool ccw = pArc->getCCW();
            int r = pArc->getRadius();

            //EdgeRel rel = calcSegArcRel(rayPt1, rayPt2, pc, ps, pe, ccw, r, interPt1, interPt2);

            auto rect = pArc->CalcRect();
            auto rel = EdgeRel::EDGE_REL_DISJOINT;

            int minXOfCircle = pc.x() - r;
            if (std::min(rayPt1.x(), rayPt2.x()) < minXOfCircle)
            {
                rel = calcLeftXRayArcRel(rayPt1, rayPt2,
                    ps, pe, pc, r, ccw, interPt1, interPt2);
            }
            else
            {
                rel = calcXRayArcRel(rayPt1, rayPt2, ps, pe, pc, r, ccw,
                    rect, allowInterPtAtStart, interPt1, interPt2);
            }

            if (EdgeRel::EDGE_REL_DISJOINT == rel)
            {
                return EdgeRel::EDGE_REL_DISJOINT;
            }

            if (rel == EdgeRel::EDGE_REL_ON_EDGE || rel == EdgeRel::EDGE_REL_INTERSECT_ONE || rel ==
                EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                if (!allowInterPtAtStart && samePoint(rayPt1, interPt1, tol))
                {
                    return EdgeRel::EDGE_REL_DISJOINT;
                }
            }

            if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                if (!allowInterPtAtStart && samePoint(rayPt1, interPt2, tol))
                {
                    return EdgeRel::EDGE_REL_DISJOINT;
                }
            }

            return rel;
        }
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEdge);

        if (pCircle)
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();

            auto rel = calcSegCircleRel(rayPt1, rayPt2, pc, r, interPt1, interPt2);
            return rel;
        }

        return EdgeRel::EDGE_REL_DISJOINT;
    }

    if (pEdge->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pEdge);

        if (pEllipse)
        {
            auto rel = calcSegEllipseRel(rayPt1, rayPt2, pEllipse, interPt1, interPt2);
            return rel;
        }
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcRayEdgeRel(MxPoint rayPt1, MxPoint rayPt2, ElementBase* pEdge, bool allowInterPtAtStart,
    std::vector<MxPoint>& interPts)
{
    MxPoint interPt1;
    MxPoint interPt2;

    EdgeRel rel = calcRayEdgeRel(rayPt1, rayPt2, pEdge, allowInterPtAtStart, interPt1, interPt2);

    if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        interPts.push_back(interPt1);
    }
    else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        interPts.push_back(interPt1);
        interPts.push_back(interPt2);
    }

    return rel;
}

EdgeRel GeoUtility::calcSegCurveRel(MxPoint p1, MxPoint p2, Curve* pCurve, std::vector<CurvePtInfo>& interInfos)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    auto eles = pCurve->GetEleList();
    int s = eles.size();

    for (int i = 0; i < s; i++)
    {
        auto pEdge = eles.at(i);

        std::vector<MxPoint> interPts;
        std::vector<int> edgeIndex;
        bool sweepFromLeft;
        EdgeRel localRel = calcSegEdgeRel(p1, p2, pEdge, interPts, edgeIndex, sweepFromLeft);

        if (localRel != EdgeRel::EDGE_REL_DISJOINT)
        {
            if (interPts.size() == edgeIndex.size())
            {
                for (size_t j = 0; j < interPts.size(); j++)
                {
                    CurvePtInfo interInfo;
                    interInfo.eleId = i;
                    interInfo.ptId = edgeIndex[j];
                    interInfo.pt = interPts[j];

                    interInfos.push_back(interInfo);
                }
            }
        }
    }

    auto nInter = interInfos.size();
    if (1 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    if (nInter > 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_MANY;
    }

    return rel;
}

EdgeRel GeoUtility::calcXRayArcRel(MxPoint rayPt1, MxPoint rayPt2, EleArcPtr pArc, bool allowInterPtAtStart,
    MxPoint& interPt1, MxPoint& interPt2)
{
    auto rect = pArc->CalcRect();

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    return calcXRayArcRel(rayPt1, rayPt2, ps, pe, pc, r, ccw, rect, allowInterPtAtStart, interPt1, interPt2);
}

EdgeRel GeoUtility::calcXRayArcRel(MxPoint rayPt1, MxPoint rayPt2,
    MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, CRectEx rect,
    bool allowInterPtAtStart, MxPoint& interPt1, MxPoint& interPt2)
{
    auto rel = EdgeRel::EDGE_REL_DISJOINT;

    if (!isXRayRectInter(rayPt1, rayPt2, rect))
    {
        return rel;
    }

    MxPoint tmpInterPt1;
    MxPoint tmpInterPt2;
    EdgeRel tmpRel = calcLineCircleRel(rayPt1, rayPt2, pc, r, tmpInterPt1, tmpInterPt2);
    if (tmpRel != EdgeRel::EDGE_REL_INTERSECT_ONE && tmpRel != EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        return rel;
    }

    bool bInterPt1Valid = true;
    bool bInterPt2Valid = true;
    if (tmpRel == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        bInterPt2Valid = false;
    }

    int x = rayPt1.x();
    //int y = rayPt1.y();

    if (tmpInterPt1.x() < x)
    {
        bInterPt1Valid = false;
    }

    int tolCoord = 5;
    if (tmpRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        if (tmpInterPt2.x() < x - tolCoord)
        {
            bInterPt2Valid = false;
        }

        if (tmpInterPt2.x() < x && tmpInterPt1.x() > x)
        {
            if (ps.x() > x && pe.x() > x)
            {
                interPt1 = tmpInterPt1;
                rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
                return rel;
            }
        }

        if (tmpInterPt1.x() < x && tmpInterPt2.x() > x)
        {
            if (ps.x() > x && pe.x() > x)
            {
                interPt1 = tmpInterPt2;
                rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
                return rel;
            }
        }
    }

    if (!bInterPt1Valid && !bInterPt2Valid)
    {
        return rel;
    }

    auto isInterPtValid = [ps, pe, pc, r, ccw](MxPoint interPt)
        {
            if (!samePoint(interPt, ps) && !samePoint(interPt, pe))
            {
                double dist = ptToPtDist(interPt, pc);

                if (abs(dist - r) < DATA_UNIT)
                {
                    if (!isPtOnArcSimple(interPt, ps, pe, pc, r, ccw))
                    {
                        return false;
                    }

                    return true;
                }

                return true;
            }

            return true;
        };

    if (bInterPt1Valid)
    {
        bInterPt1Valid = isInterPtValid(tmpInterPt1);
    }

    if (bInterPt2Valid)
    {
        bInterPt2Valid = isInterPtValid(tmpInterPt2);
    }

    if (bInterPt1Valid && bInterPt2Valid)
    {
        interPt1 = tmpInterPt1;
        interPt2 = tmpInterPt2;
        rel = EdgeRel::EDGE_REL_INTERSECT_TWO;
    }
    else if (bInterPt1Valid && !bInterPt2Valid)
    {
        interPt1 = tmpInterPt1;
        rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
    }
    else if (!bInterPt1Valid && bInterPt2Valid)
    {
        interPt1 = tmpInterPt2;
        rel = EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    return rel;
}

EdgeRel GeoUtility::calcLeftXRayArcRel(MxPoint rayPt1, MxPoint rayPt2,
    MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
    MxPoint& interPt1, MxPoint& interPt2)
{
    int minXOfCircle = pc.x() - r;
    if (std::min(rayPt1.x(), rayPt2.x()) > minXOfCircle)
    {
        return EdgeRel::EDGE_REL_DISJOINT;
    }

    std::vector<std::pair<MxPoint, MxPoint>> arcPtPairs = splitArcByRegion(ps, pe, pc, r, ccw);

    int y = rayPt1.y();
    int pcx = pc.x();
    int pcy = pc.y();

    std::vector<MxPoint> interPts;

    int nInter = 0;
    for (auto& arcPtPair : arcPtPairs)
    {
        auto ps0 = arcPtPair.first;
        auto pe0 = arcPtPair.second;
        int ys = ps0.y();
        int ye = pe0.y();

        int minY = std::min(ys, ye);
        int maxY = std::max(ys, ye);

        if (y >= minY && y <= maxY)
        {
            double halfLen = sqrt(1.0 * r * r - 1.0 * (pcy - y) * (pcy - y));

            int xs = ps0.x();
            int xe = pe0.x();
            int minX = std::min(xs, xe);
            int maxX = std::max(xs, xe);

            int x1 = pcx - halfLen;
            if (x1 >= minX && x1 <= maxX)
            {
                interPts.push_back({ x1, y });
            }
            else
            {
                int x2 = pcx + halfLen;
                interPts.push_back({ x2, y });
            }

            nInter++;
        }
    }

    if (1 == nInter)
    {
        interPt1 = interPts[0];
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (2 == nInter)
    {
        interPt1 = interPts[0];
        interPt2 = interPts[1];
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

EdgeRel GeoUtility::calcSegCurveRel(MxPoint ps, MxPoint pe, Curve* pCurve,
    std::vector<MxPoint>& interPts, std::vector<int>& edgeIndices,
    std::vector<int>& ptIndices)
{
    interPts.clear();
    edgeIndices.clear();
    ptIndices.clear();

    auto eles = pCurve->GetEleList();
    int s = eles.size();

    for (int i = 0; i < s; i++)
    {
        auto pEdge = eles.at(i);

        std::vector<MxPoint> tmpInterPts;
        std::vector<int> tmpEdgeIndex;
        bool sweepFromLeft;

        EdgeRel tmpRel = calcSegEdgeRel(ps, pe, pEdge, tmpInterPts, tmpEdgeIndex, sweepFromLeft);

        if (tmpRel == EdgeRel::EDGE_REL_INTERSECT_ONE ||
            tmpRel == EdgeRel::EDGE_REL_ON_EDGE ||
            tmpRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            // inter point at edge end should regard as at the next edge.
            if (!interPts.empty() && !tmpInterPts.empty())
            {
                if (samePoint(interPts.back(), tmpInterPts.front()))
                {
                    interPts.pop_back();
                    edgeIndices.pop_back();
                    ptIndices.pop_back();
                }
            }

            interPts.insert(interPts.end(), tmpInterPts.begin(), tmpInterPts.end());
            for (size_t j = 0; j < tmpInterPts.size(); j++)
            {
                edgeIndices.push_back(i);
            }
            ptIndices.insert(ptIndices.end(), tmpEdgeIndex.begin(), tmpEdgeIndex.end());
        }
    }

    if (interPts.size() == 1)
    {
        return EdgeRel::EDGE_REL_INTERSECT_ONE;
    }

    if (interPts.size() == 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_TWO;
    }

    if (interPts.size() > 2)
    {
        return EdgeRel::EDGE_REL_INTERSECT_MANY;
    }

    return EdgeRel::EDGE_REL_DISJOINT;
}

bool GeoUtility::getCircle(CPiece* pPiece, MxPoint& pc, int& r)
{
    if (pPiece->m_CurveList.size() != 1)
    {
        return false;
    }

    auto pDraw = pPiece->m_CurveList[0];
    auto pCurve = dynamic_cast<Curve*>(pDraw);
    if (!pCurve)
    {
        return false;
    }

    if (pCurve->GetEleListCount() != 1)
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(0);

    if (pEle->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pEle);
        if (pCircle)
        {
            r = pCircle->getRadius();
            pc = pCircle->getCenter();
            return true;
        }
    }

    return false;
}

bool GeoUtility::getSplittedEdgeNextPolyEdgeIds(ElementPolyline* pPolyline, MxPoint cuttingPS, MxPoint cuttingPE,
    int startPolylinePtId, int endPolylinePtId, int nPoints, bool walkLeft,
    bool walkingSegRevered, int& nextPolyEdgePSId, int& nextPolyEdgePEId)
{
    bool bClosed = isPolylineClosed(pPolyline);
    bool bIncreasing = false;

    auto p1 = pPolyline->GetPtListNode(startPolylinePtId);
    //auto p2 = pPolyline->GetPtListNode(endPolylinePtId);
    bool onLeft = ptOnLineLeft(p1, cuttingPS, cuttingPE);

    if (!walkingSegRevered)
    {
        if (walkLeft)
        {
            if ((!onLeft && startPolylinePtId < endPolylinePtId) ||
                (onLeft && startPolylinePtId > endPolylinePtId))
            {
                bIncreasing = true;
            }
        }
        else
        {
            if ((!onLeft && startPolylinePtId > endPolylinePtId) ||
                (onLeft && startPolylinePtId < endPolylinePtId))
            {
                bIncreasing = true;
            }
        }
    }
    else
    {
        if (walkLeft)
        {
            if ((!onLeft && startPolylinePtId > endPolylinePtId) ||
                (onLeft && startPolylinePtId < endPolylinePtId))
            {
                bIncreasing = true;
            }
        }
        else
        {
            if ((!onLeft && startPolylinePtId < endPolylinePtId) ||
                (onLeft && startPolylinePtId > endPolylinePtId))
            {
                bIncreasing = true;
            }
        }
    }

    getNextValuePair(bClosed, startPolylinePtId, endPolylinePtId, nPoints, bIncreasing, nextPolyEdgePSId,
        nextPolyEdgePEId);

#if 0
    if (bIncreasing)
    {
        int maxVal = std::max(rightPolylinePtId, leftPolylinePtId);
        nextPolyEdgePSId = maxVal;
        nextPolyEdgePEId = maxVal + 1;

        if (nextPolyEdgePEId == nPoints)
        {
            nextPolyEdgePSId = nPoints - 2;
            nextPolyEdgePEId = nPoints - 1;
        }
    }
    else
    {
        int minVal = std::min(rightPolylinePtId, leftPolylinePtId);
        nextPolyEdgePSId = minVal;
        nextPolyEdgePEId = minVal - 1;

        if (nextPolyEdgePEId < 0)
        {
            nextPolyEdgePSId = 1;
            nextPolyEdgePEId = 0;
        }
    }
#endif

    return true;
}

bool GeoUtility::getNextPolyEdgeIds(bool bClosed, int curPSId, int curPEId, int nPoints, int& nextPolyEdgePSId,
    int& nextPolyEdgePEId)
{
    bool bIncreasing = false;
    if (curPEId > curPSId)
    {
        bIncreasing = true;
    }

#if 0
    if (bIncreasing)
    {
        nextPolyEdgePSId = curPEId;
        nextPolyEdgePEId = curPEId - 1;

        if (nextPolyEdgePEId < 0)
        {
            nextPolyEdgePEId = nPoints - 1;
            nextPolyEdgePEId = nPoints - 2;
        }
    }
    else
    {
        nextPolyEdgePSId = curPEId;
        nextPolyEdgePEId = (curPEId + 1 + nPoints) % nPoints;

        if (nextPolyEdgePEId == nPoints - 1)
        {
            nextPolyEdgePSId = 0;
            nextPolyEdgePEId = 1;
        }
    }
#endif

    getNextValuePair(bClosed, curPSId, curPEId, nPoints, bIncreasing, nextPolyEdgePSId, nextPolyEdgePEId);

    return true;
}

bool GeoUtility::getNextValuePair(bool bClosed, int start, int end, int limit, bool bIncreasing, int& newStart,
    int& newEnd)
{
    if (bIncreasing)
    {
        int maxVal = std::max(start, end);
        newStart = maxVal;
        newEnd = maxVal + 1;

        if (bClosed)
        {
            if (newEnd == limit)
            {
                newStart = 0;
                newEnd = 1;
            }
        }
        else
        {
            if (newEnd >= limit)
            {
                newStart = -1;
                newEnd = -1;
            }
        }
    }
    else
    {
        int minVal = std::min(start, end);
        newStart = minVal;
        newEnd = minVal - 1;

        if (bClosed)
        {
            if (newEnd < 0)
            {
                newStart = limit - 1;
                newEnd = limit - 2;
            }
        }
        else
        {
            if (newEnd < 0)
            {
                newStart = -1;
                newEnd = -1;
            }
        }
    }

    return true;
}

bool GeoUtility::getPieceOutContour(CPiece* pPiece, Curve** ppCurve)
{
    if (pPiece)
    {
        for (auto pPieceItem : pPiece->m_CurveList)
        {
            DCurves localCurves = explode(pPieceItem);
            if (!localCurves.empty())
            {
                *ppCurve = localCurves[0];
                return true;
            }
        }
    }

    return false;
}

MBBox GeoUtility::rectToMBBox(CRectEx& rect)
{
    MBBox box{};

    box.minX = rect.Xmin;
    box.minY = rect.Ymin;
    box.maxX = rect.Xmax;
    box.maxY = rect.Ymax;

    return box;
}

MBBox GeoUtility::getElementBox(ElementBase* pShape)
{
    CRectEx rect = pShape->CalcRect();
    MBBox box = rectToMBBox(rect);
    return box;
}

MBBox GeoUtility::getCurveBox(Curve* pShape)
{
    CRectEx rect = pShape->CalcRect();
    MBBox box = rectToMBBox(rect);
    return box;
}

// if new intersection is close enough to one of the old ones, don't save it.
bool GeoUtility::saveEdgeInterResult(std::vector<std::pair<EdgeRel, MxPoint>>& results,
    std::pair<EdgeRel, MxPoint>& result, double tol)
{
    for (auto& oldResult : results)
    {
        if (abs(oldResult.second.x() - result.second.x()) < tol && abs(oldResult.second.y() - result.second.y()) < tol)
        {
            return false;
        }
    }

    results.push_back(result);
    return true;
}

/* calc point to shape relation
   pre-conditions:
   1. edges of the shape are on m_edgeTree
   2. shape is closed
   3. shape has no dangling edges
*/
PointToShapeRel GeoUtility::calcPointShapeRel(MxPoint pt, Curve* pShape)
{
    double tol_search = g_tol_50;
    auto rect = pShape->CalcRect();

    double minX = pt.x() - tol_search;
    double minY = pt.y() - tol_search;
    double maxX = rect.Xmax + tol_search;
    double maxY = pt.y() + tol_search;

    double min[2] = { minX, minY };
    double max[2] = { maxX, maxY };

    std::vector<ElementBase*> nearEdges;

    MBBox b1{};
    b1.minX = min[0];
    b1.minY = min[1];
    b1.maxX = max[0];
    b1.maxY = max[1];

    auto eles = pShape->GetEleList();
    int nLen = eles.size();

    for (int i = 0; i < nLen; i++)
    {
        auto pEle = eles.at(i);

        auto localRect = pEle->CalcRect();
        MBBox b2 = rectToMBBox(localRect);
        MBBoxRel boxRel = calcBoxRel(b1, b2);
        if (boxRel != BOX_REL_DISJOINT)
        {
            nearEdges.push_back(pEle);
        }
    }

    if (nearEdges.empty())
    {
        return POINT_SHAPE_REL_OUT;
    }

    //if (false)
    //{
    //    std::vector<int> edgeIds;

    //    for (auto nearEdge : nearEdges)
    //    {
    //        for (int i = 0; i < nLen; i++)
    //        {
    //            auto pEle = pShape->GetEleListNode(i);

    //            if (pEle == nearEdge)
    //            {
    //                edgeIds.push_back(i);
    //                break;
    //            }
    //        }
    //    }
    //}

    MxPoint rayPt1(pt.x(), pt.y());
    MxPoint rayPt2(maxX, pt.y());

    int nInter = 0;
    MxPoint interPt1;
    MxPoint interPt2;
    std::vector<std::pair<EdgeRel, MxPoint>> results;
    for (auto& pEdge : nearEdges)
    {
        MBBox b2 = getElementBox(pEdge);

        MBBoxRel boxRel = calcBoxRel(b1, b2);
        if (boxRel == BOX_REL_DISJOINT)
        {
            continue;
        }

        bool allowInterPtAtStart = false;
        EdgeRel edgeRel = calcRayEdgeRel(rayPt1, rayPt2, pEdge, allowInterPtAtStart, interPt1, interPt2);

        if (edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE || edgeRel == EdgeRel::EDGE_REL_ON_EDGE)
        {
            std::pair<EdgeRel, MxPoint> result{ edgeRel, interPt1 };
            saveEdgeInterResult(results, result);
        }
        else if (edgeRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            std::pair<EdgeRel, MxPoint> result1{ edgeRel, interPt1 };
            std::pair<EdgeRel, MxPoint> result2{ edgeRel, interPt2 };
            double tolBig = g_tol_100;
            saveEdgeInterResult(results, result1, tolBig);
            saveEdgeInterResult(results, result2, tolBig);
        }
    }

    nInter = static_cast<int>(results.size());

    if (nInter % 2 == 1)
    {
        return POINT_SHAPE_REL_IN;
    }

    if (results.size() == 2)
    {
        if (results[0].first == EdgeRel::EDGE_REL_ON_EDGE && results[1].first == EdgeRel::EDGE_REL_ON_EDGE)
        {
            return POINT_SHAPE_REL_UNKNOWN;
        }
    }

    return POINT_SHAPE_REL_OUT;
}

bool GeoUtility::inAnyPiece(MxPoint pt, std::vector<CPiece*>& pieces)
{
    return true;
}

CRectEx GeoUtility::CalcRect(ElementArc* pArc)
{
    CRectEx rect{};

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    return CalcRect(ps, pe, pc, r, ccw);
}

CRectEx GeoUtility::CalcRect(MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool ccw)
{
    CRectEx rect;

    std::vector<MxPoint> pts;
    getCircleTurningPts(pc, r, pts);

    std::vector<int> xValues{ arcPS.x(), arcPE.x() };
    std::vector<int> yValues{ arcPS.y(), arcPE.y() };

    for (size_t i = 0; i < pts.size(); i++)
    {
        auto& pt = pts[i];
        if (isPtOnArcSimple(pt, arcPS, arcPE, pc, r, ccw))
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

CRectEx GeoUtility::CalcRectCCWR(MxPoint arcPS, MxPoint arcMidPt, MxPoint arcPE, MxPoint pc, int& r, bool& ccw)
{
    CRectEx rect;

    GeoDoublePoint dPS{ (double)(arcPS.x()),(double)(arcPS.y()) };
    GeoDoublePoint dPE{ (double)(arcPE.x()),(double)(arcPE.y()) };
    GeoDoublePoint dMid{ (double)(arcMidPt.x()), (double)(arcMidPt.y()) };
    GeoDoublePoint dPC{ (double)(pc.x()),(double)(pc.y()) };

    double localR = 0;
    ccw = calcCCWAndRadius(dPS, dPE, dMid, dPC, localR);
    r = localR;

    return CalcRect(arcPS, arcPE, pc, r, ccw);
}

GeoDoublePoint GeoUtility::normalize(const GeoDoublePoint vector)
{
    double deltaX = vector.x;
    double deltaY = vector.y;
    double squareX = deltaX * deltaX;
    double squareY = deltaY * deltaY;
    double len = sqrt(squareX + squareY);

    return GeoDoublePoint{ vector.x / len, vector.y / len };
}

GeoDoublePoint GeoUtility::scale(const GeoDoublePoint vector, double s)
{
    return GeoDoublePoint{ vector.x * s, vector.y * s };
}

// 计算叉积
double GeoUtility::crossProduct(GeoDoublePoint p1, GeoDoublePoint p2)
{
    auto result = p1.x * p2.y - p2.x * p1.y;
    return result;
}

bool GeoUtility::calcCCWAndRadius(GeoDoublePoint ps, GeoDoublePoint pe, GeoDoublePoint mid, GeoDoublePoint pc,
    double& r)
{
    r = std::sqrt(std::pow(ps.x - pc.x, 2) + std::pow(ps.y - pc.y, 2));

    GeoDoublePoint stringMidPt{ (ps.x + pe.x) / 2, (ps.y + pe.y) / 2 };
    GeoDoublePoint vector{ stringMidPt.x - pc.x, stringMidPt.y - pc.y };
    GeoDoublePoint normVec = normalize(vector);
    GeoDoublePoint scaledVec = scale(normVec, r);
    GeoDoublePoint startToMidVec{ mid.x - ps.x, mid.y - ps.y };
    GeoDoublePoint midToEndVec{ pe.x - mid.x, pe.y - mid.y };

    double val = crossProduct(startToMidVec, midToEndVec);
    return val > 0;
}

bool GeoUtility::printArc(int drawStep, int drawArcType,
    QRectF rectangle, MxPoint ps, MxPoint mid, MxPoint pe, MxPoint pc,
    double startAngle, double endAngle, double angleSpan, int r, bool ccw)
{
    qDebug() << "-->-->-->-->-->-->-->-->-->-->-->-->-->-->-->";
    qDebug() << "drawStep:" << drawStep << ", drawArcType: " << drawArcType;
    qDebug() << "rect :" << "L:" << rectangle.left() << " R:" << rectangle.right() << " T:" << rectangle.top() << " B:"
        << rectangle.bottom();
    qDebug() << "startAng:" << startAngle << ", endAngle:" << endAngle << ", angleSpan:" << angleSpan << ", R:" << r <<
        ", CCW:" << ccw;
    qDebug() << "ps:" << ps.x() << ", " << ps.y();
    qDebug() << "mid:" << mid.x() << ", " << mid.y();
    qDebug() << "pe:" << pe.x() << ", " << pe.y();
    qDebug() << "pc:" << pc.x() << ", " << pc.y();
    qDebug() << "<--<--<--<--<--<--<--<--<--<--<--<--<--<--<--";

    return true;
}

bool GeoUtility::adjustEndByStart(MxPoint ps, MxPoint pc, MxPoint& pe)
{
    double scDist = ptToPtDist(ps, pc);
    MxPoint dir{ pe.x() - pc.x(), pe.y() - pc.y() };
    MxPoint newPE = extendPt(pc, dir, scDist);
    pe = newPE;

    return true;
}

bool GeoUtility::adjustPtByR(MxPoint pt, MxPoint pc, int r, MxPoint& newPt)
{
    MxPoint dir{ pt.x() - pc.x(), pt.y() - pc.y() };
    newPt = extendPt(pc, dir, r);

    return true;
}

bool GeoUtility::printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc)
{
#if 0
    double scDist = ptToPtDist(ps, pc, DATA_UNIT);
    double mcDist = ptToPtDist(pm, pc, DATA_UNIT);
    double ecDist = ptToPtDist(pe, pc, DATA_UNIT);

    QString scStr = QString("%1").arg(scDist, 0, 'f', 3);
    QString mcStr = QString("%1").arg(mcDist, 0, 'f', 3);
    QString ecStr = QString("%1").arg(ecDist, 0, 'f', 3);

    qDebug() << "-->-->-->-->-->-->-->-->-->-->-->-->-->-->-->";
    qDebug() << "ps:" << ps.toPoint();
    qDebug() << "pm:" << pm.toPoint();
    qDebug() << "pe:" << pe.toPoint();
    qDebug() << "pc:" << pc.toPoint();
    qDebug() << "sc dist: " << scStr << ", mc dist: " << mcStr << ", ec dist:" << ecStr;
    qDebug() << "<--<--<--<--<--<--<--<--<--<--<--<--<--<--<--";
    qDebug() << "                                             ";
#endif

    return true;
}

bool GeoUtility::printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc, int r)
{
#if 0
    //double scDist = ptToPtDist(ps, pc, DATA_UNIT);
    //double mcDist = ptToPtDist(pm, pc, DATA_UNIT);
    //double ecDist = ptToPtDist(pe, pc, DATA_UNIT);
    double scDist = ptToPtDist(ps, pc);
    double mcDist = ptToPtDist(pm, pc);
    double ecDist = ptToPtDist(pe, pc);

    QString scStr = QString("%1").arg(scDist, 0, 'f', 3);
    QString mcStr = QString("%1").arg(mcDist, 0, 'f', 3);
    QString ecStr = QString("%1").arg(ecDist, 0, 'f', 3);

    qDebug() << "-->-->-->-->-->-->-->-->-->-->-->-->-->-->-->";
    qDebug() << "ps:" << ps.toPoint();
    qDebug() << "pm:" << pm.toPoint();
    qDebug() << "pe:" << pe.toPoint();
    qDebug() << "pc:" << pc.toPoint();
    //qDebug() << "r: " << r << ", sc dist : " << scDist << ", mc dist : " << mcDist << ", ec dist : " << ecDist;
    qDebug() << "sc dist: " << scStr << ", mc dist: " << mcStr << ", ec dist:" << ecStr;
    qDebug() << "<--<--<--<--<--<--<--<--<--<--<--<--<--<--<--";
    qDebug() << "                                             ";
#endif

    return true;
}

bool GeoUtility::printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc, double angle)
{
#if 0
    //int unit = DATA_UNIT;
    int unit = 1;
    double scDist = ptToPtDist(ps, pc);
    double mcDist = ptToPtDist(pm, pc);
    double ecDist = ptToPtDist(pe, pc);

    QString scStr = QString("%1").arg(scDist, 0, 'f', 3);
    QString mcStr = QString("%1").arg(mcDist, 0, 'f', 3);
    QString ecStr = QString("%1").arg(ecDist, 0, 'f', 3);

    qDebug() << "-->-->-->-->-->-->-->-->-->-->-->-->-->-->-->";
    qDebug() << "ps: (" << ps.x() / unit << ", " << ps.y() / unit << ")";
    qDebug() << "pm: (" << pm.x() / unit << ", " << pm.y() / unit << ")";
    qDebug() << "pe: (" << pe.x() / unit << ", " << pe.y() / unit << ")";
    qDebug() << "pc: (" << pc.x() / unit << ", " << pc.y() / unit << ")";
    qDebug() << "sweep:" << angle;
    //qDebug() << "sc dist: " << scDist << ", mc dist: " << mcDist << ", ec dist:" << ecDist;
    qDebug() << "sc dist: " << scStr << ", mc dist: " << mcStr << ", ec dist:" << ecStr;
    qDebug() << "<--<--<--<--<--<--<--<--<--<--<--<--<--<--<--";
    qDebug() << "                                             ";
#endif

    return true;
}

bool GeoUtility::calcArcMidPtAndR(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& midPt, int& r)
{
    int mxPtTol = g_tol_2;

    GeoDoublePoint inputCenter{ (double)(pc.x()), (double)(pc.y()) };
    GeoDoublePoint inputStart{ (double)(ps.x()), (double)(ps.y()) };
    GeoDoublePoint inputEnd{ (double)(pe.x()), (double)(pe.y()) };
    double inputR = std::sqrt(std::pow(inputStart.x - inputCenter.x, 2) + std::pow(inputStart.y - inputCenter.y, 2));
    r = static_cast<int>(inputR);

    GeoDoublePoint stringMidPt{ (inputStart.x + inputEnd.x) / 2, (inputStart.y + inputEnd.y) / 2 };

    // full circle
    if (samePoint(ps, pe))
    {
        midPt = mirror(ps, pc);
        return true;
    }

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

bool GeoUtility::calcArcMidPtAndRBySweep(MxPoint ps, MxPoint pc, double sweepAngle, bool bMinorArc, MxPoint& midPt,
    int& r)
{
    //int mxPtTol = 2;

    MxPoint pe;
    double angle = abs(sweepAngle);
    if (sweepAngle > 0)
    {
        rotateCCW(ps, pc.x(), pc.y(), angle);
    }
    else
    {
        rotateCW(ps, pc.x(), pc.y(), angle);
    }

    bool ccw = false;
    if (sweepAngle > 0) // pe is generated by CCW
    {
        if (angle > GEO_PI)
        {
            ccw = !bMinorArc;
        }
        else
        {
            ccw = bMinorArc;
        }
    }
    else
    {
        if (angle > GEO_PI)
        {
            ccw = bMinorArc;
        }
        else
        {
            ccw = !bMinorArc;
        }
    }

    return calcArcMidPtAndR(ps, pe, pc, ccw, midPt, r);
}

void GeoUtility::rotateOldStyle(double rx0, double ry0, double dcx, double dcy, double angle, double& rx1, double& ry1)
{
    rx1 = (rx0 - dcx) * cos(angle) - (ry0 - dcy) * sin(angle) + dcx;
    ry1 = (rx0 - dcx) * sin(angle) + (ry0 - dcy) * cos(angle) + dcy;
}

double GeoUtility::getAnlge360OldStyle(const QPointF& point, const QPointF& center)
{
    // 计算向量OP的x、y分量
    double dx = point.x() - center.x();
    double dy = point.y() - center.y();

    // 计算角度theta (弧度)
    double theta = atan2(dy, dx);

    // 将弧度转换为角度，并调整到0-360度范围内
    double angle = theta * 180 / PI;
    if (angle < 0)
    {
        angle += 360;
    }

    return angle;
}

// 当cur和pre相同时，认为first和cur很近，为劣弧
// if ptCur is close to ptPre, we consider ptFirst is close to ptCur, and take this arc as minor arc.
bool GeoUtility::isCCW(MxPoint ptCenter, MxPoint ptFirst, MxPoint ptCur, MxPoint ptPre)
{
    MxPoint lastPt = ptPre;

    // must be minor arc
    if (ptCur == ptPre)
    {
        lastPt = ptFirst;
    }

    MxPoint midPt{ (lastPt.x() + ptCur.x()) / 2, (lastPt.y() + ptCur.y()) / 2 };

    MxPoint pcToMidVec{ midPt.x() - ptCenter.x(), midPt.y() - ptCenter.y() };

    double r = ptToPtDist(ptCenter, ptCur);
    MxPoint apex = extendPt(ptCenter, pcToMidVec, r);

    int ratio = DATA_UNIT / 100;
    MxPoint vector1{ (apex.x() - lastPt.x()) / ratio, (apex.y() - lastPt.y()) / ratio };
    MxPoint vector2{ (ptCur.x() - apex.x()) / ratio, (ptCur.y() - apex.y()) / ratio };

    double sign = crossProduct(vector1, vector2);
    return sign > 0;
}

int GeoUtility::xMirror(int val, int x)
{
    if (val > x)
    {
        int delta = val - x;
        return x - delta;
    }
    int delta = x - val;
    return x + delta;
}

int GeoUtility::yMirror(int val, int y)
{
    if (val > y)
    {
        int delta = val - y;
        return y - delta;
    }
    int delta = y - val;
    return y + delta;
}

MxPoint GeoUtility::xMirror(MxPoint pt, int x)
{
    int newX = xMirror(pt.x(), x);
    return { newX, pt.y() };
}

MxPoint GeoUtility::yMirror(MxPoint pt, int y)
{
    int newY = yMirror(pt.y(), y);
    return { pt.x(), newY };
}

void GeoUtility::getSpanOldStyle(double angle1, double angle2, double angle3, double& startAngle, double& spanAngle)
{
    bool ccw = true;
    startAngle = 0;
    spanAngle = 0.0;

    if (angle1 > angle2)
    {
        if (angle3 > angle2 && angle3 < angle1) //两者之间
        {
            spanAngle = abs(angle1 - angle2);
            ccw = false; //顺时针
        }
        else if (angle3 > angle2 && angle3 > angle1) //超过两者
        {
            angle3 -= 360;
            ccw = false; //顺时针
        }
        else if (angle1 > angle3 && angle2 > angle3)
        {
            ccw = false; //逆时针
        }
    }
    else
    {
        if (angle3 > angle2 && angle3 < angle1) //过0点
        {
            angle3 += 360;
            ccw = false; //顺时针
        }
        else if (angle3 < angle2 && angle3 > angle1) //两者之间
        {
            angle1 += 360;
            ccw = false; //顺时针
        }
        else if (angle3 < angle2 && angle3 < angle1)
        {
            angle3 += 360;
            ccw = true; //逆时针
        }
        else if (angle3 > angle2 && angle3 > angle1)
        {
            ccw = true; //逆时针
        }
    }
    angle1 -= 180;
    angle2 -= 180;
    angle3 -= 180;

    startAngle = (angle1 * -1) + 180;

    if (spanAngle == 0)
    {
        spanAngle = abs(angle1 - angle2) + abs(angle2 - angle3);
    }

    if (ccw)
    {
        spanAngle *= -1;
    }
}

MxPoint GeoUtility::calcPtOnArc(int pcx, int pcy, int r, double angle)
{
    int x_out, y_out;
    int xSign = getXSign(angle);
    int ySign = getYSign(angle);

    x_out = static_cast<int>(pcx + xSign * r * abs(cos(angle)));
    y_out = static_cast<int>(pcy + ySign * r * abs(sin(angle)));

    auto pt = MxPoint(x_out, y_out);
    return pt;
}

#if 0
// support CDraw, ElementBase
template<typename T>
void GeoUtility::recordRects(std::vector<T>& shapes, std::map<T, CRectEx>& rectMap)
{
    if (std::is_pointer_v<T>)
    {
        using raw_value_type = std::remove_pointer_t<T>;

        if (!has_cal_rect<raw_value_type>::value)
        {
            return;
        }

        std::for_each(shapes.begin(), shapes.end(), [&](T pShape)
            {
                if (pShape)
                {
                    auto r = pShape->CalcRect();
                    rectMap[pShape] = r;
                }
            }
        );
    }
    else
    {
    }

    return;
}
#endif

bool GeoUtility::isPolyRect(Curve* pCurve, int& w, int& h)
{
    if (!pCurve)
    {
        return false;
    }

    auto eles = pCurve->GetEleList();
    int nLen = eles.size();

    // rect made by many segments
    if (nLen != 1)
    {
        bool bAllPolyline = true;

        for (int i = 0; i < nLen; i++)
        {
            auto pElement = eles.at(i);

            if (pElement->getElementType() != ELEMENT_POLYLINE)
            {
                bAllPolyline = false;
                break;
            }
        }

        if (!bAllPolyline)
        {
            return false;
        }

        std::set<int> xSet;
        std::set<int> ySet;
        std::vector<MxPoint> ptVec;

        for (int i = 0; i < nLen; i++)
        {
            auto pElement = eles.at(i);

            if (pElement->getElementType() != ELEMENT_POLYLINE)
            {
                continue;
            }

            auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

            auto pts = pPolyline->GetPts();
            int nPt = pts.size();

            for (int j = 0; j < nPt; j++)
            {
                auto pt = pts.at(j);
                xSet.insert(pt.x());
                ySet.insert(pt.y());

                if (!ptVec.empty())
                {
                    auto lastPt = ptVec.back();
                    if (!samePoint(pt, lastPt))
                    {
                        ptVec.push_back(pt);
                    }
                }
                else
                {
                    ptVec.push_back(pt);
                }
            }
        }

        std::vector<int> xVec{ xSet.begin(), xSet.end() };
        std::vector<int> yVec{ ySet.begin(), ySet.end() };

        auto minMaxXVal = std::minmax_element(begin(xVec), end(xVec));
        auto minMaxYVal = std::minmax_element(begin(yVec), end(yVec));
        int minX = *minMaxXVal.first;
        int maxX = *minMaxXVal.second;
        int minY = *minMaxYVal.first;
        int maxY = *minMaxYVal.second;

        MxPoint leftTopPt(minX, maxY);
        MxPoint rightTopPt(maxX, maxY);
        MxPoint rightBotPt(maxX, minY);
        MxPoint leftBotPt(minX, minY);

        bool bOnOneBorderEdge = true;
        for (auto& pt : ptVec)
        {
            if (isPtOnSeg(pt, leftTopPt, rightTopPt))
            {
                continue;
            }

            if (isPtOnSeg(pt, rightTopPt, rightBotPt))
            {
                continue;
            }

            if (isPtOnSeg(pt, rightBotPt, leftBotPt))
            {
                continue;
            }

            if (isPtOnSeg(pt, leftBotPt, leftTopPt))
            {
                continue;
            }

            bOnOneBorderEdge = false;
            break;
        }

        return bOnOneBorderEdge;
    }

    auto pEle = pCurve->GetEleListNode(0);

    auto eType = pEle->getElementType();
    if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return false;
        }

        return isPolyRect(pPolyline, w, h);
    }

    return false;
}

bool GeoUtility::isPolyRect(ElementPolyline* pPolyline, int& w, int& h)
{
    std::vector<MxPoint> points;
    bool ok = isPolyRect(pPolyline, points);

    if (ok && points.size() == 5)
    {
        w = abs(points[0].x() - points[1].x());
        h = abs(points[1].x() - points[2].x());
    }

    return true;
}

bool GeoUtility::isPolyRect(ElementPolyline* pPolyline, std::vector<MxPoint>& points)
{
    if (!pPolyline)
    {
        return false;
    }

    int s = pPolyline->GetPtListCount();
    if (s < 4)
    {
        return false;
    }

    std::set<int> xSet;
    std::set<int> ySet;

    auto pts = pPolyline->GetPts();
    int nLen = pts.size();

    for (int i = 0; i < nLen; i++)
    {
        auto pt = pts.at(i);
        xSet.insert(pt.x());
        ySet.insert(pt.y());
    }

    if (xSet.size() > 4 || ySet.size() > 4)
    {
        return false;
    }

    int tol = g_tol_2;
    std::vector<int> xVec;
    for (auto x : xSet)
    {
        bool foundSame = false;
        for (auto oldX : xVec)
        {
            if (abs(oldX - x) < tol)
            {
                foundSame = true;
                break;
            }
        }

        if (!foundSame)
        {
            xVec.push_back(x);
        }
    }

    std::vector<int> yVec;
    for (auto y : ySet)
    {
        bool foundSame = false;
        for (auto oldY : yVec)
        {
            if (abs(oldY - y) < tol)
            {
                foundSame = true;
                break;
            }
        }

        if (!foundSame)
        {
            yVec.push_back(y);
        }
    }

    if (xVec.size() != 2 || yVec.size() != 2)
    {
        return false;
    }

    int x1 = xVec[0];
    int x2 = xVec[1];
    int y1 = yVec[0];
    int y2 = yVec[1];

    int minX = std::min(x1, x2);
    int maxX = std::max(x1, x2);
    int minY = std::min(y1, y2);
    int maxY = std::max(y1, y2);

    MxPoint p1{ minX, minY };
    MxPoint p2{ maxX, minY };
    MxPoint p3{ maxX, maxY };
    MxPoint p4{ minX, maxY };

    if (!isVecsPerpendicular(p4, p1, p2))
    {
        return false;
    }

    if (!isVecsPerpendicular(p1, p2, p3))
    {
        return false;
    }

    if (!isVecsPerpendicular(p2, p3, p4))
    {
        return false;
    }

    points.push_back(p1);
    points.push_back(p2);
    points.push_back(p4);
    points.push_back(p4);
    points.push_back(p1);

    return true;
}

bool GeoUtility::generateRegularPolygon(MxPoint center, MxPoint vertex, int nEdge, std::vector<MxPoint>& points)
{
    if (nEdge <= 2)
    {
        return false;
    }

    if (samePoint(center, vertex))
    {
        return false;
    }

    points.clear();

    double span = GEO_PI * 2 / nEdge;
    for (int i = 0; i < nEdge; i++)
    {
        MxPoint pt = rotateCCW(vertex, center, i * span);
        points.push_back(pt);
    }
    points.push_back(points[0]);

    return true;
}

bool GeoUtility::findAnyExtremeAngle(ElementPolyline* pPolyline, MxPoint& p1, MxPoint& p2, MxPoint& p3)
{
    int s = pPolyline->GetPtListCount();

    if (s == 2)
    {
        return false;
    }

    if (s == 3)
    {
        p1 = pPolyline->GetPtListNode(0);
        p2 = pPolyline->GetPtListNode(1);
        p3 = pPolyline->GetPtListNode(2);

        return true;
    }

    int minXPtIndex = -1;
    int maxXPtIndex = -1;
    int minYPtIndex = -1;
    int maxYPtIndex = -1;
    int minX = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int minY = std::numeric_limits<int>::max();
    int maxY = std::numeric_limits<int>::min();

    auto pts = pPolyline->GetPts();

    for (int i = 0; i < s; i++)
    {
        MxPoint pt = pts.at(i);
        int x = pt.x();
        int y = pt.y();

        if (x > maxX)
        {
            maxXPtIndex = i;
            maxX = x;
        }

        if (x < minX)
        {
            minXPtIndex = i;
            minX = x;
        }

        if (y > maxY)
        {
            maxYPtIndex = i;
            maxY = y;
        }

        if (y < minY)
        {
            minYPtIndex = i;
            minY = y;
        }
    }

    if (maxYPtIndex > 0 && maxYPtIndex < s - 1)
    {
        p1 = pts.at(maxYPtIndex - 1);
        p2 = pts.at(maxYPtIndex);
        p3 = pts.at(maxYPtIndex + 1);

        return true;
    }

    if (minYPtIndex > 0 && minYPtIndex < s - 1)
    {
        p1 = pts.at(minYPtIndex - 1);
        p2 = pts.at(minYPtIndex);
        p3 = pts.at(minYPtIndex + 1);

        return true;
    }

    if (maxXPtIndex > 0 && maxXPtIndex < s - 1)
    {
        p1 = pts.at(maxXPtIndex - 1);
        p2 = pts.at(maxXPtIndex);
        p3 = pts.at(maxXPtIndex + 1);

        return true;
    }

    if (minXPtIndex > 0 && minXPtIndex < s - 1)
    {
        p1 = pts.at(minXPtIndex - 1);
        p2 = pts.at(minXPtIndex);
        p3 = pts.at(minXPtIndex + 1);

        return true;
    }

    return false;
}

std::optional<bool> GeoUtility::isPolylineCCW(ElementPolyline* pPolyline)
{
    if (!pPolyline || pPolyline->GetPtListCount() < 3)
    {
        return std::nullopt;
    }

    MxPoint p1;
    MxPoint p2;
    MxPoint p3;
    if (!findAnyExtremeAngle(pPolyline, p1, p2, p3))
    {
        return std::nullopt;
    }

    MxPoint vec1{ p1.x() - p2.x(), p1.y() - p2.y() };
    MxPoint vec2{ p2.x() - p3.x(), p2.y() - p3.y() };
    double sign = crossProduct(vec1, vec2);

    return sign > 0;
}

bool GeoUtility::findTopAngle(Curve* pCurve, MxPoint& p1, MxPoint& p2, MxPoint& p3)
{
    MxPoint topPoint;

    auto eles = pCurve->GetEleList();
    int nLen = eles.size();

    for (int i = 0; i < nLen; i++)
    {
        auto pElement = eles.at(i);

        if (pElement->getElementType() == ELEMENT_CIRCLE)
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pElement);
            if (pCircle)
            {
            }

            return true;
        }

        if (pElement->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pElement);
            if (pArc)
            {
                pArc->setDirty(true);

                pArc->setCCW(pArc->getCCW());
                auto ps = pArc->getStart();
                pArc->setStart(pArc->getEnd());
                pArc->setEnd(ps);

                pArc->setDirty(false);
            }

            return true;
        }

        if (pElement->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

            if (pPolyline)
            {
                std::reverse(pPolyline->GetPtListBegin(), pPolyline->GetPtListEnd());

                return true;
            }
        }
    }

    return false;
}

bool GeoUtility::findExtremePoints(ElementPolyline* pPolyline, MxPoint& leftPt, MxPoint& rightPt, MxPoint& topPt,
    MxPoint& botPt, int& leftId, int& rightId, int& topId, int& botId)
{
    int minXPtIndex = -1;
    int maxXPtIndex = -1;
    int minYPtIndex = -1;
    int maxYPtIndex = -1;
    int minX = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int minY = std::numeric_limits<int>::max();
    int maxY = std::numeric_limits<int>::min();

    auto pts = pPolyline->GetPts();
	int s = pts.size();
    for (int i = 0; i < s; i++)
    {
        MxPoint pt = pts.at(i);
        int x = pt.x();
        int y = pt.y();

        if (x > maxX)
        {
            maxXPtIndex = i;
            maxX = x;
        }

        if (x < minX)
        {
            minXPtIndex = i;
            minX = x;
        }

        if (y > maxY)
        {
            maxYPtIndex = i;
            maxY = y;
        }

        if (y < minY)
        {
            minYPtIndex = i;
            minY = y;
        }
    }

    leftId = minXPtIndex;
    rightId = maxXPtIndex;
    topId = maxYPtIndex;
    botId = minYPtIndex;

	leftPt = pts.at(leftId);
	rightPt = pts.at(rightId);
	topPt = pts.at(topId);
	botPt = pts.at(botId);

    return true;
}

std::vector<MxArcPtr> GeoUtility::splitArc_ont_point(MxArcPtr pArc, MxPoint ptOnArc, bool samePtAsFullCircle)
{
    std::vector<MxArcPtr> results;

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    int tolCoord = g_tol_2;
    if (samePoint(ps, pe, tolCoord))
    {
        if (!samePtAsFullCircle)
        {
            return {};
        }
    }

    if (!isPtOnArcSimple(ptOnArc, pArc))
    {
        return {};
    }

    auto pArc1 = new ElementArc();
    auto pArc2 = new ElementArc();

    pArc1->setStart(ps);
    pArc1->setEnd(ptOnArc);
    pArc1->setCenter(pc);
    pArc1->setRadius(r);
    pArc1->setCCW(ccw);

    int localR;
    MxPoint ps1 = pArc1->getStart();
    MxPoint pe1 = ptOnArc;
    MxPoint midPt;
    calcArcMidPtAndR(ps1, pe1, pc, ccw, midPt, localR);
    pArc1->setMiddle(midPt);

    /***************************************************/
    pArc2->setStart(ptOnArc);
    pArc2->setEnd(pe);
    pArc2->setCenter(pc);
    pArc2->setRadius(r);
    pArc2->setCCW(ccw);

    MxPoint ps2 = ptOnArc;
    MxPoint pe2 = pe;
    calcArcMidPtAndR(ps2, pe2, pc, ccw, midPt, localR);
    pArc2->setMiddle(midPt);

    /***************************************************/

    auto nLayer = pArc->getLayer();
    pArc1->setLayer(nLayer);
    pArc2->setLayer(nLayer);

    freezeElement(pArc1);
    freezeElement(pArc2);

    results.push_back(pArc1);
    results.push_back(pArc2);

#if 0
    {
        bool samePtAsFullCircle = false;

        auto ps1 = pArc1->getStart();
        auto pe1 = pArc1->getEnd();
        auto pc1 = pArc1->getCenter();
        int r1 = pArc1->getRadius();
        auto basePointList1 = GeoUtility::arcToPoints(ps1, pe1, pc1, ccw, GEO_PI / 50, samePtAsFullCircle);
        if (basePointList1.size() > 50)
        {
            int a = 1;
        }

        auto ps2 = pArc2->getStart();
        auto pe2 = pArc2->getEnd();
        auto pc2 = pArc2->getCenter();
        int r2 = pArc2->getRadius();
        auto basePointList2 = GeoUtility::arcToPoints(ps2, pe2, pc2, ccw, GEO_PI / 50, samePtAsFullCircle);
        if (basePointList2.size() > 50)
        {
            int a = 1;
        }
    }
#endif

    return results;
}

std::vector<MxArcPtr> GeoUtility::splitCircle(MxCirclePtr pCircle, MxPoint ptOnCircle)
{
    std::vector<MxArcPtr> results;

    auto ps = pCircle->getStart();
    auto pe = ps;
    auto pc = pCircle->getCenter();
    int r = pCircle->getRadius();
    bool ccw = pCircle->getCCW();

    auto pArc1 = new ElementArc();
    auto pArc2 = new ElementArc();

    pArc1->setDirty(true);
    pArc1->setStart(ps);
    pArc1->setEnd(ptOnCircle);
    pArc1->setCenter(pc);
    pArc1->setRadius(r);
    pArc1->setCCW(ccw);

    int localR;
    MxPoint localPS = pArc1->getStart();
    MxPoint localPE = pArc1->getEnd();
    MxPoint midPt;
    calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
    pArc1->setMiddle(midPt);
    freezeElement(pArc1);

    /************************************************/
    pArc2->setDirty(true);
    pArc2->setStart(ptOnCircle);
    pArc2->setEnd(pe);
    pArc2->setCenter(pc);
    pArc2->setRadius(r);
    pArc2->setCCW(ccw);

    localPS = pArc2->getStart();
    localPE = pArc2->getEnd();
    calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
    pArc2->setMiddle(midPt);
    freezeElement(pArc2);
    /************************************************/

    auto nLayer = pCircle->getLayer();
    pArc1->setLayer(nLayer);
    pArc2->setLayer(nLayer);

    results.push_back(pArc1);
    results.push_back(pArc2);

    return results;
}

std::vector<MxArcPtr> GeoUtility::splitCircle(MxCirclePtr pCircle, std::vector<MxPoint> pts)
{
    std::vector<MxArcPtr> results;
    std::vector<std::pair<MxPoint, double>> ptAngPairVec;
    auto pc = pCircle->getCenter();

    for (auto& pt : pts)
    {
        double ang = calcPtsAngle(pt, pc);

        std::pair<MxPoint, double> ptAngPair{ pt, ang };
        ptAngPairVec.push_back(ptAngPair);
    }

    auto visitor = [](std::pair<MxPoint, double> pr1, std::pair<MxPoint, double> pr2)
        {
            return pr1.second < pr2.second;
        };
    std::sort(ptAngPairVec.begin(), ptAngPairVec.end(), visitor);

    std::vector<MxPoint> sortedPts;
    for (auto& pr : ptAngPairVec)
    {
        auto pt = pr.first;
        sortedPts.push_back(pt);
    }

    int r = pCircle->getRadius();
    bool ccw = true;

    size_t nPt = sortedPts.size();
    for (size_t i = 0; i < nPt; i++)
    {
        auto pArc = new ElementArc();

        pArc->setDirty(true);
        pArc->setStart(sortedPts[i]);
        pArc->setEnd(sortedPts[(i + 1) % nPt]);
        pArc->setCenter(pc);
        pArc->setRadius(r);
        pArc->setCCW(ccw);

        int localR;
        MxPoint localPS = pArc->getStart();
        MxPoint localPE = pArc->getEnd();
        MxPoint midPt;
        calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
        pArc->setMiddle(midPt);

        freezeElement(pArc);

        results.push_back(pArc);
    }

    return results;
}

std::vector<MxArcPtr> GeoUtility::splitArc(MxArcPtr pArc, std::vector<MxPoint> pts)
{
    std::vector<MxArcPtr> results;
    std::vector<std::pair<MxPoint, double>> ptAngPairVec;
    auto pc = pArc->getCenter();
    auto ps = pArc->getStart();
    bool ccw = pArc->getCCW();

    for (auto& pt : pts)
    {
        double ang = calcAngle(ps, pc, pt, ccw);

        std::pair<MxPoint, double> ptAngPair{ pt, ang };
        ptAngPairVec.push_back(ptAngPair);
    }

    auto visitor = [](std::pair<MxPoint, double> pr1, std::pair<MxPoint, double> pr2)
        {
            return pr1.second < pr2.second;
        };
    std::sort(ptAngPairVec.begin(), ptAngPairVec.end(), visitor);

    std::vector<MxPoint> sortedPts;
    for (auto& pr : ptAngPairVec)
    {
        auto pt = pr.first;
        sortedPts.push_back(pt);
    }

    int r = pArc->getRadius();

    auto nPt = sortedPts.size();
    for (size_t i = 0; i < nPt; i++)
    {
        auto pNewArc = new ElementArc();

        pNewArc->setDirty(true);
        if (i == 0)
        {
            pNewArc->setStart(ps);
        }
        else
        {
            pNewArc->setStart(sortedPts.at(i - 1));
        }

        pNewArc->setEnd(sortedPts.at(i));
        pNewArc->setCenter(pc);
        pNewArc->setRadius(r);
        pNewArc->setCCW(ccw);

        int localR;
        MxPoint localPS = pNewArc->getStart();
        MxPoint localPE = pNewArc->getEnd();
        MxPoint midPt;
        calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
        pNewArc->setMiddle(midPt);

        freezeElement(pNewArc);

        results.push_back(pNewArc);
    }

    {
        auto pe = pArc->getEnd();

        auto pLocalArc = new ElementArc();

        pLocalArc->setDirty(true);
        pLocalArc->setStart(sortedPts.back());
        pLocalArc->setEnd(pe);
        pLocalArc->setCenter(pc);
        pLocalArc->setRadius(r);
        pLocalArc->setCCW(ccw);

        int localR;
        MxPoint localPS = pLocalArc->getStart();
        MxPoint localPE = pLocalArc->getEnd();
        MxPoint midPt;
        calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
        pLocalArc->setMiddle(midPt);

        freezeElement(pLocalArc);

        results.push_back(pLocalArc);
    }

    return results;
}

std::vector<ElePolyPtr> GeoUtility::splitPolyline(ElePolyPtr pPolyline, MxPoint ptOnPoly, int ptIndex)
{
    std::vector<ElePolyPtr> results;

    int s = pPolyline->GetPtListCount();
    if (s <= 1)
    {
        return results;
    }

    auto pPoly1 = new ElementPolyline();
    auto pPoly2 = new ElementPolyline();

    auto pts = pPolyline->GetPts();

    bool bClosed = samePoint(pts.at(0), pts.at(s - 1));
    int end = bClosed ? s - 1 : s;

    if (ptIndex == s - 1)
    {
        ptIndex = s - 2;
    }

    for (int i = 0; i < end; i++)
    {
        auto curPt = pts.at(i);

        if (i < ptIndex)
        {
            pPoly1->AddPoint(curPt);
        }
        else if (i == ptIndex)
        {
            pPoly1->AddPoint(curPt);
            pPoly1->AddPoint(ptOnPoly);

            pPoly2->AddPoint(ptOnPoly);
        }
        else if (i > ptIndex)
        {
            if (i == ptIndex + 1)
            {
                if (samePoint(ptOnPoly, curPt))
                {
                    continue;
                }
            }

            pPoly2->AddPoint(curPt);
        }
    }

    if (bClosed)
    {
        auto p1 = pPoly1->GetFirstPoint();
        auto p2 = pPoly2->GetLastPoint();
        if (!samePoint(p1, p2))
        {
            pPoly2->AddPoint(p1);
        }
    }

    int s1 = pPoly1->GetPtListCount();
    int s2 = pPoly2->GetPtListCount();
    if (s1 <= 1 || s2 <= 1)
    {
        delete pPoly1;
        delete pPoly2;
    }
    else
    {
        auto nLayer = pPolyline->getLayer();
        pPoly1->setLayer(nLayer);
        pPoly2->setLayer(nLayer);

        results.push_back(pPoly1);
        results.push_back(pPoly2);
    }

    return results;
}

std::vector<EleEllipsePtr> GeoUtility::splitEllipse(EleEllipsePtr pEllipse, int subArcId, MxPoint ptOnEdge)
{
    std::vector<EleEllipsePtr> results;
    if (subArcId < 0)
    {
        return results;
    }

    int s = pEllipse->getArcCount();
    if (s == 0)
    {
        return results;
    }

    QList<ElementBase*> arcs = pEllipse->getArcList();
    ElementBase* pEdge = nullptr;

    if (subArcId >= 0 && subArcId < s)
    {
        pEdge = arcs[subArcId];
    }

    int ptIndex = -1;
    auto maybeEles = splitElement(pEdge, ptOnEdge, ptIndex);
    if (!maybeEles.has_value())
    {
        return results;
    }
    auto eles = maybeEles.value();
    if (eles.size() != 2)
    {
        return results;
    }

    QList<ElementBase*> arcList1;
    QList<ElementBase*> arcList2;

    for (int i = 0; i < subArcId; i++)
    {
        auto pLocalEdge = arcs[i];
        arcList1.push_back(pLocalEdge->Clone());
    }
    arcList1.push_back(eles[0]);

    arcList2.push_back(eles[1]);
    for (int i = subArcId + 1; i < s; i++)
    {
        auto pLocalEdge = arcs[i];
        arcList2.push_back(pLocalEdge->Clone());
    }

    auto pNewEllipse1 = new ElementEllipse();
    auto pNewEllipse2 = new ElementEllipse();

    pNewEllipse1->m_x = pEllipse->m_x;
    pNewEllipse1->m_y = pEllipse->m_y;
    pNewEllipse1->m_ndw = pEllipse->m_ndw;
    pNewEllipse1->m_ndh = pEllipse->m_ndh;

    pNewEllipse2->m_x = pEllipse->m_x;
    pNewEllipse2->m_y = pEllipse->m_y;
    pNewEllipse2->m_ndw = pEllipse->m_ndw;
    pNewEllipse2->m_ndh = pEllipse->m_ndh;

    pNewEllipse1->setArcList(arcList1);
    pNewEllipse2->setArcList(arcList2);

    auto nLayer = pEllipse->getLayer();
    pNewEllipse1->setLayer(nLayer);
    pNewEllipse2->setLayer(nLayer);

    results.push_back(pNewEllipse1);
    results.push_back(pNewEllipse2);

    return results;
}

std::vector<std::vector<MxArcPtr>> GeoUtility::splitEllipseToArcGroups(EleEllipsePtr pEllipse, int subArcId,
    MxPoint ptOnEdge, bool cloneOldArc)
{
    std::vector<std::vector<MxArcPtr>> results;

    int s = pEllipse->getArcCount();
    if (s == 0)
    {
        return results;
    }

    QList<ElementBase*> arcs = pEllipse->getArcList();
    ElementBase* pEdge = nullptr;

    if (subArcId >= 0 && subArcId < s)
    {
        pEdge = arcs[subArcId];
    }

    int ptIndex = -1;
    auto maybeEles = splitElement(pEdge, ptOnEdge, ptIndex);
    if (!maybeEles.has_value())
    {
        return results;
    }
    auto eles = maybeEles.value();
    if (eles.size() != 2)
    {
        return results;
    }

    std::vector<MxArcPtr> arcList1;
    std::vector<MxArcPtr> arcList2;

    for (int i = 0; i < subArcId; i++)
    {
        auto pLocalEdge = arcs[i];

        auto pArc = dynamic_cast<ElementArc*>(pLocalEdge);
        if (pArc)
        {
            if (cloneOldArc)
            {
                arcList1.push_back(pArc->Clone());
            }
            else
            {
                arcList1.push_back(pArc);
            }
        }
    }

    auto pArc0 = dynamic_cast<ElementArc*>(eles[0]);
    if (pArc0)
    {
        if (cloneOldArc)
        {
            arcList1.push_back(pArc0->Clone());
        }
        else
        {
            arcList1.push_back(pArc0);
        }
    }

    auto pArc1 = dynamic_cast<ElementArc*>(eles[1]);
    if (pArc1)
    {
        if (cloneOldArc)
        {
            arcList2.push_back(pArc1->Clone());
        }
        else
        {
            arcList2.push_back(pArc1);
        }
    }

    for (int i = subArcId + 1; i < s; i++)
    {
        auto pLocalEdge = arcs[i];

        auto pArc = dynamic_cast<ElementArc*>(pLocalEdge);
        if (pArc)
        {
            if (cloneOldArc)
            {
                arcList2.push_back(pArc->Clone());
            }
            else
            {
                arcList2.push_back(pArc);
            }
        }
    }

    results.push_back(arcList1);
    results.push_back(arcList2);

    return results;
}

std::vector<EleEllipsePtr> GeoUtility::splitEllipse(EleEllipsePtr pEllipse, std::vector<MxPoint>& interPts,
    std::vector<int>& edgeIndex)
{
    std::vector<EleEllipsePtr> results;

    auto s1 = interPts.size();
    auto s2 = edgeIndex.size();

    if (s1 != s2)
    {
        return results;
    }

    MxPoint fp = pEllipse->GetLastPoint();
    MxPoint lp = pEllipse->GetFirstPoint();

    bool bFullEllipse = false;
    if (samePoint(fp, lp))
    {
        bFullEllipse = true;
    }

    if (bFullEllipse && s1 <= 1)
    {
        return results;
    }

    std::vector<std::pair<MxPoint, int>> ptAndIdPairVec;

    for (size_t i = 0; i < s1; i++)
    {
        std::pair<MxPoint, int> pr;
        pr.first = interPts[i];
        pr.second = edgeIndex[i];
        ptAndIdPairVec.push_back(pr);
    }

    auto visitor = [](std::pair<MxPoint, int>& pr1, std::pair<MxPoint, int>& pr2)
        {
            return pr1.second < pr2.second;
        };
    std::sort(ptAndIdPairVec.begin(), ptAndIdPairVec.end(), visitor);

    int nArc = pEllipse->getArcCount();
    QList<ElementBase*> arcs = pEllipse->getArcList();

    std::vector<std::vector<EleBasePtr>> splitArcsVec;
    for (auto& ptAndIdPair : ptAndIdPairVec)
    {
        int id = ptAndIdPair.second;
        auto pEdge = arcs[id];
        auto pt = ptAndIdPair.first;

        int ptIndex = -1;
        auto maybeEles = splitElement(pEdge, pt, ptIndex);
        if (!maybeEles.has_value())
        {
            return results;
        }
        auto eles = maybeEles.value();
        if (eles.size() != 2)
        {
            return results;
        }

        splitArcsVec.push_back(std::move(eles));
    }

    if (splitArcsVec.size() != ptAndIdPairVec.size())
    {
        return results;
    }

    size_t nInter = s1;

    if (bFullEllipse)
    {
        for (size_t i = 0; i < nInter; i++)
        {
            auto& pr = ptAndIdPairVec[i];
            auto idx1 = i;
            int endId = pr.second;

            auto idx2 = (i - 1 + nInter) % nInter;
            auto& lastPr = ptAndIdPairVec.at(idx2);
            int startId = lastPr.second;

            auto pNewEllipse = new ElementEllipse();
            QList<ElementBase*> arcList;

            arcList.append(splitArcsVec.at(idx2).at(1));

            if (startId > endId)
            {
                for (int j = startId + 1; j < nArc; j++)
                {
                    arcList.append(arcs[j]);
                }

                for (int j = 0; j < endId; j++)
                {
                    arcList.append(arcs[j]);
                }
            }
            else
            {
                for (int j = startId + 1; j < endId; j++)
                {
                    arcList.append(arcs[j]);
                }
            }

            arcs.append(splitArcsVec.at(idx1).at(0));

            pNewEllipse->setArcList(arcList);

            results.push_back(pNewEllipse);
        }
    }

    return results;
}

std::optional<std::vector<EleBasePtr>> GeoUtility::splitElement(EleBasePtr pElement, MxPoint ptOnEdge, int ptIndex)
{
    std::vector<EleBasePtr> results;

    if (!pElement)
    {
        LOG_ERROR("pElement is null in splitElement");
        return std::nullopt;
    }

    if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (!pCircle)
        {
            LOG_ERROR("Failed to cast to circle in splitElement");
            return std::nullopt;
        }

        std::vector<MxArcPtr> arcs = splitCircle(pCircle, ptOnEdge);

        if (arcs.size() == 2)
        {
            results.insert(results.end(), arcs.begin(), arcs.end());
            return results;
        }

        // wrong arcs
        if (!arcs.empty())
        {
            LOG_WARNING("splitElement: splitCircle returned unexpected number of arcs: " << arcs.size());
            for (auto arc : arcs)
            {
                delete arc;
                arc = nullptr;
            }
        }

        return std::nullopt;
    }

    else if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (!pArc)
        {
            LOG_ERROR("Failed to cast to arc in splitElement");
            return std::nullopt;
        }

        std::vector<MxArcPtr> arcs = splitArc_ont_point(pArc, ptOnEdge);
        for (auto arc : arcs)
        {
            arc->setSamePtAsFullCircle(false);
        }

        if (arcs.size() == 2)
        {
            results.insert(results.end(), arcs.begin(), arcs.end());
            return results;
        }

        return std::nullopt;
    }

    else if (pElement->getElementType() == ELEMENT_POLYLINE && ptIndex >= 0)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            std::vector<ElePolyPtr> polys = splitPolyline(pPolyline, ptOnEdge, ptIndex);

            if (polys.size() == 2)
            {
                results.insert(results.end(), polys.begin(), polys.end());
                return results;
            }

            return std::nullopt;
        }
    }

    else if (pElement->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<EleEllipsePtr>(pElement);

        if (pEllipse)
        {
            auto ellipseVec = splitEllipse(pEllipse, ptIndex, ptOnEdge);

            if (ellipseVec.size() >= 2)
            {
                results.insert(results.end(), ellipseVec.begin(), ellipseVec.end());
                return results;
            }

            return std::nullopt;
        }
    }

    return std::nullopt;
}

std::vector<std::pair<MxPoint, MxPoint>> GeoUtility::splitArcByRegion(const MxPoint& ps, const MxPoint& pe,
    const MxPoint& pc, int r, bool ccw)
{
    int pcx = pc.x();
    int pcy = pc.y();

    MxPoint pt1{ pcx + r, pcy };
    MxPoint pt2{ pcx, pcy + r };
    MxPoint pt3{ pcx - r, pcy };
    MxPoint pt4{ pcx, pcy - r };

    bool bOn1 = isPtOnArcSimple(pt1, ps, pe, pc, r, ccw);
    bool bOn2 = isPtOnArcSimple(pt2, ps, pe, pc, r, ccw);
    bool bOn3 = isPtOnArcSimple(pt3, ps, pe, pc, r, ccw);
    bool bOn4 = isPtOnArcSimple(pt4, ps, pe, pc, r, ccw);

    std::vector<std::pair<MxPoint, double>> ptsAndAngles;

    if (bOn1)
    {
        double ang = calcSweepAngle(ps, pt1, pc, ccw);
        ptsAndAngles.push_back({ pt1, ang });
    }

    if (bOn2)
    {
        double ang = calcSweepAngle(ps, pt2, pc, ccw);
        ptsAndAngles.push_back({ pt2, ang });
    }

    if (bOn3)
    {
        double ang = calcSweepAngle(ps, pt3, pc, ccw);
        ptsAndAngles.push_back({ pt3, ang });
    }

    if (bOn4)
    {
        double ang = calcSweepAngle(ps, pt4, pc, ccw);
        ptsAndAngles.push_back({ pt4, ang });
    }

    auto cwVisitor = [](std::pair<MxPoint, double>& pr1, std::pair<MxPoint, double>& pr2)
        {
            return abs(pr1.second) < abs(pr2.second);
        };

    auto ccwVisitor = [](std::pair<MxPoint, double>& pr1, std::pair<MxPoint, double>& pr2)
        {
            return abs(pr1.second) > abs(pr2.second);
        };

    if (ccw)
    {
        std::sort(ptsAndAngles.begin(), ptsAndAngles.end(), ccwVisitor);
    }
    else
    {
        std::sort(ptsAndAngles.begin(), ptsAndAngles.end(), cwVisitor);
    }

    std::vector<std::pair<MxPoint, MxPoint>> arcs;

    MxPoint lastPt = ps;
    for (auto& pr : ptsAndAngles)
    {
        auto curPE = pr.first;
        if (samePoint(lastPt, curPE))
        {
            continue;
        }

        std::pair<MxPoint, MxPoint> ptPair{ lastPt, curPE };
        lastPt = curPE;

        arcs.push_back(ptPair);
    }

    if (ptsAndAngles.empty())
    {
        arcs.push_back({ ps, pe });
    }

    if (!ptsAndAngles.empty())
    {
        auto lastCornerPt = ptsAndAngles.back().first;
        if (!samePoint(lastCornerPt, pe))
        {
            std::pair<MxPoint, MxPoint> ptPair{ lastCornerPt, pe };
            arcs.push_back(ptPair);
        }
    }

    return arcs;
}

std::optional<std::vector<Curve*>> GeoUtility::splitCurve(Curve* pCurve, int eleId, int ptId, MxPoint pt)
{
    auto eles = pCurve->GetEleList();
    int nLen = eles.size();

    // 1. closed curve
    if (isClosedCurve(pCurve))
    {
        auto pEle = eles.at(eleId);

        if (nLen == 1)
        {
            if (pEle->getElementType() == ELEMENT_ELLIPSE)
            {
                auto pEllipse = dynamic_cast<ElementEllipse*>(pEle);
                if (pEllipse)
                {
                    std::vector<Curve*> curves;
                    int pointIndex = -1;
                    auto maybeEles = splitElement(pEllipse, pt, pointIndex);
                    if (!maybeEles.has_value())
                    {
                        return curves;
                    }

                    auto splitEles = maybeEles.value();

                    if (splitEles.size() == 2)
                    {
                        auto pCurve1 = new Curve();
                        pCurve1->append(splitEles[0]);

                        auto pCurve2 = new Curve();
                        pCurve2->append(splitEles[1]);

                        curves.push_back(pCurve1);
                        curves.push_back(pCurve2);
                    }
                    return curves;
                }
            }
        }

        auto [success, toDelete, atTerminal, newEdges] = adjustStartPoint(pEle, ptId, pt);

        // adjust to midway of one element
        if (success && toDelete && newEdges.size() == 2)
        {
            // make curve1
            auto pNewCurve1 = new Curve();
            for (int i = 0; i < eleId; i++)
            {
                auto pEleTmp = eles.at(i);
                pNewCurve1->append(pEleTmp);
            }
            pNewCurve1->append(newEdges[0]);

            // make curve2
            auto pNewCurve2 = new Curve();
            pNewCurve2->append(newEdges[1]);
            for (int i = eleId + 1; i < pCurve->GetEleListCount(); i++)
            {
                auto pEleTmp = eles.at(i);
                pNewCurve2->append(pEleTmp);
            }

            if (toDelete)
            {
                pCurve->RemoveOneEleList(pEle);
            }

            auto nLayer = pCurve->getLayer();
            pNewCurve1->setLayer(nLayer);
            pNewCurve1->setColor(QColor(CDraw::GetCadColor(nLayer)));

            pNewCurve2->setLayer(nLayer);
            pNewCurve2->setColor(QColor(CDraw::GetCadColor(nLayer)));

            std::vector<Curve*> curves{ pNewCurve1, pNewCurve2 };
            return curves;
        }

        // adjust curve start to one of the elements start
        if (success || (0 == atTerminal || 1 == atTerminal))
        {
            int splitId = 0 == atTerminal ? eleId : eleId + 1;

            // make curve1
            auto pNewCurve1 = new Curve();
            for (int i = 0; i < splitId; i++)
            {
                auto pEleTmp = eles.at(i);
                pNewCurve1->append(pEleTmp);
            }

            // make curve2
            auto pNewCurve2 = new Curve();
            for (int i = splitId; i < pCurve->GetEleListCount(); i++)
            {
                auto pEleTmp = eles.at(i);
                pNewCurve2->append(pEleTmp);
            }

            auto nLayer = pCurve->getLayer();
            pNewCurve1->setLayer(nLayer);
            pNewCurve1->setColor(QColor(CDraw::GetCadColor(nLayer)));

            pNewCurve2->setLayer(nLayer);
            pNewCurve2->setColor(QColor(CDraw::GetCadColor(nLayer)));

            std::vector<Curve*> curves{ pNewCurve1, pNewCurve2 };
            return curves;
        }

        return std::nullopt;
    }

    // 2. open curve
    auto pEle = eles.at(eleId);
    std::optional<std::vector<EleBasePtr>> maybeEles = splitElement(pEle, pt, ptId);
    if (!maybeEles.has_value())
    {
        return std::nullopt;
    }

    auto localEles = maybeEles.value();
    if (localEles.size() != 2)
    {
        for (auto ele : localEles)
        {
            delete ele;
            ele = nullptr;
        }
        return std::nullopt;
    }

    auto origEleList = pCurve->GetEleList();
    QList<EleBasePtr> qlist1;
    QList<EleBasePtr> qlist2;

    for (int i = 0; i < eleId; i++)
    {
        qlist1.append(origEleList[i]);
    }
    qlist1.append(localEles[0]);

	qlist2.append(localEles[1]);
	for (int i = eleId + 1; i < origEleList.size(); i++)
	{
		qlist2.append(origEleList[i]);
	}

    auto pNewCurve1 = new Curve();
    auto pNewCurve2 = new Curve();

    pNewCurve1->SetEleList(qlist1);
    pNewCurve2->SetEleList(qlist2);

    auto nLayer = pCurve->getLayer();
    pNewCurve1->setLayer(nLayer);
    pNewCurve1->setColor(QColor(CDraw::GetCadColor(nLayer)));

    pNewCurve2->setLayer(nLayer);
    pNewCurve2->setColor(QColor(CDraw::GetCadColor(nLayer)));

    std::vector<Curve*> curves{ pNewCurve1, pNewCurve2 };
    return curves;
}

bool GeoUtility::splitClosedCurveInternally(Curve* pCurve, std::vector<int> eleIds, std::vector<int> ptIds,
    std::vector<MxPoint> pts)
{
    if (eleIds.empty())
    {
        return false;
    }

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    QList<ElementBase*> resultElementList;
    QList<ElementBase*> toDelElementList;

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        auto pos = std::find(eleIds.begin(), eleIds.end(), i);
        if (pos == eleIds.end())
        {
            resultElementList.push_back(pEle);
            continue;
        }

        std::vector<int> localPtIds;
        std::vector<MxPoint> localPts;

        for (auto it = pos; it != eleIds.end(); ++it)
        {
            auto id = (size_t)abs(std::distance(eleIds.begin(), it));
            if ((*it) == i)
            {
                localPtIds.push_back(ptIds.at(id));
                localPts.push_back(pts.at(id));
            }
            else
            {
                break;
            }
        }

        auto maybeEles = splitElement(pEle, localPtIds, localPts);
        if (!maybeEles)
        {
            resultElementList.push_back(pEle);
            continue;
        }

        auto splitEles = maybeEles.value();
        for (auto e : splitEles)
        {
            e->CalcRect();
            resultElementList.push_back(e);
        }

        if (!splitEles.empty())
        {
            toDelElementList.push_back(pEle);
        }
    }

    pCurve->SetEleList(resultElementList);
    for (auto e : toDelElementList)
    {
        delete e;
    }

    return !toDelElementList.empty();
}

std::vector<MxArcPtr> GeoUtility::splitArc(MxArcPtr pArc, MxPoint ptOnArc1, MxPoint ptOnArc2)
{
    std::vector<MxArcPtr> results;

    auto pArc1 = new ElementArc();
    auto pArc2 = new ElementArc();
    auto pArc3 = new ElementArc();

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    /*****************************************/
    pArc1->setStart(ps);
    pArc1->setEnd(ptOnArc1);
    pArc1->setCenter(pc);
    pArc1->setRadius(r);
    pArc1->setCCW(ccw);

    int localR;
    MxPoint ps1 = pArc1->getStart();
    MxPoint pe1 = pArc1->getEnd();
    MxPoint midPt1;
    calcArcMidPtAndR(ps1, pe1, pc, ccw, midPt1, localR);
    pArc1->setMiddle(midPt1);

    freezeElement(pArc1);

    /*****************************************/
    pArc2->setStart(ptOnArc1);
    pArc2->setEnd(ptOnArc2);
    pArc2->setCenter(pc);
    pArc2->setRadius(r);
    pArc2->setCCW(ccw);

    MxPoint ps2 = pArc2->getStart();
    MxPoint pe2 = pArc2->getEnd();
    MxPoint midPt2;
    calcArcMidPtAndR(ps2, pe2, pc, ccw, midPt2, localR);
    pArc2->setMiddle(midPt2);

    freezeElement(pArc2);

    /*****************************************/
    pArc3->setStart(ptOnArc2);
    pArc3->setEnd(pe);
    pArc3->setCenter(pc);
    pArc3->setRadius(r);
    pArc3->setCCW(ccw);

    MxPoint ps3 = pArc3->getStart();
    MxPoint pe3 = pArc3->getEnd();
    MxPoint midPt3;
    calcArcMidPtAndR(ps3, pe3, pc, ccw, midPt3, localR);
    pArc3->setMiddle(midPt3);

    freezeElement(pArc3);
    /*****************************************/

    results.push_back(pArc1);
    results.push_back(pArc2);
    results.push_back(pArc3);

    return results;
}

std::vector<MxArcPtr> GeoUtility::splitCircle(MxCirclePtr pCircle, MxPoint ptOnCircle1, MxPoint ptOnCircle2)
{
    std::vector<MxArcPtr> results;

    auto ps = pCircle->getStart();
    auto pe = ps;
    auto pc = pCircle->getCenter();
    int r = pCircle->getRadius();
    bool ccw = pCircle->getCCW();

    auto pArc1 = new ElementArc();
    auto pArc2 = new ElementArc();

    pArc1->setDirty(true);
    pArc1->setStart(ptOnCircle1);
    pArc1->setEnd(ptOnCircle2);
    pArc1->setCenter(pc);
    pArc1->setRadius(r);
    pArc1->setCCW(ccw);

    int localR;
    MxPoint localPS = pArc1->getStart();
    MxPoint localPE = pArc1->getEnd();
    MxPoint midPt;
    calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
    pArc1->setMiddle(midPt);
    freezeElement(pArc1);

    /************************************************/
    pArc2->setDirty(true);
    pArc2->setStart(ptOnCircle2);
    pArc2->setEnd(ptOnCircle1);
    pArc2->setCenter(pc);
    pArc2->setRadius(r);
    pArc2->setCCW(ccw);

    localPS = pArc2->getStart();
    localPE = pArc2->getEnd();
    calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
    pArc2->setMiddle(midPt);
    freezeElement(pArc2);

    results.push_back(pArc1);
    results.push_back(pArc2);

    return results;
}

std::vector<ElePolyPtr> GeoUtility::splitPolyline(ElePolyPtr pPolyline, std::vector<int>& ptIds,
    std::vector<MxPoint>& pts)
{
    auto s = ptIds.size();
    if (!pPolyline || s == 0)
    {
        return { pPolyline };
    }

    std::vector<std::pair<int, MxPoint>> idPtVec;
    for (size_t i = 0; i < s; i++)
    {
        idPtVec.push_back({ ptIds[i], pts[i] });
    }

    auto visitor = [pPolyline](std::pair<int, MxPoint> pr1, std::pair<int, MxPoint> pr2)
        {
            if (pr1.first < pr2.first) { return true; }
            if (pr1.first > pr2.first) { return false; }

            auto pt = pPolyline->GetPtListNode(pr1.first);
            double dist1 = ptToPtDist(pt, pr1.second);
            double dist2 = ptToPtDist(pt, pr2.second);
            return dist1 < dist2;
        };

    std::sort(idPtVec.begin(), idPtVec.end(), visitor);

    std::vector<ElePolyPtr> results;

	auto localPts = pPolyline->GetPts();
	int count = localPts.size();

    for (size_t i = 0; i < s; i++)
    {
        auto id = idPtVec[i].first;

        if (i == 0)
        {
            auto pPoly = new ElementPolyline();

            for (int j = 0; j <= id; j++)
            {
				pPoly->AddPoint(localPts.at(j));
            }

            pPoly->AddPoint(idPtVec[i].second);

            results.push_back(pPoly);
        }

        if (i > 0 && i <= s - 1)
        {
            auto pPoly = new ElementPolyline();
            auto lastId = idPtVec[i - 1].first;

            pPoly->AddPoint(idPtVec[i - 1].second);
            for (int j = lastId + 1; j <= id; j++)
            {
				pPoly->AddPoint(localPts.at(j));
            }

            pPoly->AddPoint(idPtVec[i].second);

            results.push_back(pPoly);
        }

        if (i == s - 1)
        {
            auto pPoly = new ElementPolyline();

            pPoly->AddPoint(idPtVec[i].second);
            for (int j = id + 1; j < count; j++)
            {
                pPoly->AddPoint(localPts.at(j));
            }

            results.push_back(pPoly);
        }
    }

    return results;
}

std::optional<std::vector<EleBasePtr>> GeoUtility::splitElement(EleBasePtr pElement, std::vector<int>& subIds,
    std::vector<MxPoint>& breakPts)
{
    if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (!pArc)
        {
            return std::nullopt;
        }

        if (breakPts.size() == 1)
        {
            MxPoint ptOnArc = breakPts[0];
            std::vector<MxArcPtr> arcs = splitArc_ont_point(pArc, ptOnArc);

            std::vector<EleBasePtr> results{ arcs.begin(), arcs.end() };
            return results;
        }

        if (breakPts.size() == 2 || breakPts.size() == 4)
        {
            std::vector<MxArcPtr> arcs = splitArc(pArc, breakPts);

            std::vector<EleBasePtr> results{ arcs.begin(), arcs.end() };
            return results;
        }
    }
    else if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (!pCircle)
        {
            return std::nullopt;
        }

        if (breakPts.size() == 1)
        {
            MxPoint ptOnCircle = breakPts[0];

            std::vector<MxArcPtr> arcs = splitCircle(pCircle, ptOnCircle);

            std::vector<EleBasePtr> results{ arcs.begin(), arcs.end() };
            return results;
        }

        if (breakPts.size() == 2)
        {
            MxPoint ptOnCircle1 = breakPts[0];
            MxPoint ptOnCircle2 = breakPts[1];

            std::vector<MxArcPtr> arcs = splitCircle(pCircle, ptOnCircle1, ptOnCircle2);

            std::vector<EleBasePtr> results{ arcs.begin(), arcs.end() };
            return results;
        }

        if (breakPts.size() == 4)
        {
            std::vector<MxArcPtr> arcs = splitCircle(pCircle, breakPts);

            std::vector<EleBasePtr> results{ arcs.begin(), arcs.end() };
            return results;
        }
    }
    else if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (!pPolyline)
        {
            return std::nullopt;
        }

        std::vector<ElePolyPtr> polys = splitPolyline(pPolyline, subIds, breakPts);

        std::vector<EleBasePtr> results{ polys.begin(), polys.end() };
        return results;
    }
    else if (pElement->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);
        if (!pEllipse)
        {
            return std::nullopt;
        }

        auto ellipseVec = splitEllipse(pEllipse, breakPts, subIds);
        std::vector<EleBasePtr> results{ ellipseVec.begin(), ellipseVec.end() };
        return results;
    }

    return std::nullopt;
}

std::vector<CDraw*> GeoUtility::splitDraws(std::vector<CDraw*> drawings, MxPoint p1, MxPoint p2)
{
    std::vector<CDraw*> newDrawings;
    for (auto pDraw : drawings)
    {
        std::optional<std::vector<Curve*>> maybeCurve = splitDraw(pDraw, p1, p2);
    }

    return newDrawings;
}

std::optional<std::vector<Curve*>> GeoUtility::splitDraw(CDraw* pDraw, MxPoint p1, MxPoint p2)
{
    return std::optional<std::vector<Curve*>>();
}

bool GeoUtility::isCurveConnected(Curve* pCurve)
{
    int s = pCurve->GetEleListCount();
    if (s == 1)
    {
        return true;
    }

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < s - 1; i++)
    {
        auto edge1 = eles.at(i);
        auto edge2 = eles.at(i + 1);

        MxPoint p1 = edge1->GetLastPoint();
        MxPoint p2 = edge2->GetFirstPoint();

        if (!samePoint(p1, p2))
        {
            return false;
        }
    }

    return true;
}

bool GeoUtility::getThreePoints(Curve* pCurve, ElementPolyline* pPolyline, int edgeIndex, int ptIndex,
    MxPoint& prePoint, MxPoint& midPoint, MxPoint& postPoint)
{
    int nPt = pPolyline->GetPtListCount();
    if (ptIndex < 0 || ptIndex > nPt - 1)
    {
        return false;
    }

    int nEdge = pCurve->GetEleListCount();
    if (edgeIndex < 0 || edgeIndex > nEdge - 1)
    {
        return false;
    }

    midPoint = pPolyline->GetPtListNode(ptIndex);

    if (ptIndex > 0)
    {
        prePoint = pPolyline->GetPtListNode(ptIndex - 1);
    }
    else if (edgeIndex > 0)
    {
        auto pLastElement = pCurve->GetEleListNode(edgeIndex - 1);
        prePoint = pLastElement->GetFirstPoint();
    }
    else
    {
        return false;
    }

    if (ptIndex < nPt - 1)
    {
        postPoint = pPolyline->GetPtListNode(ptIndex + 1);
    }
    else if (edgeIndex >= 0 && edgeIndex < nEdge - 1)
    {
        auto pNextElement = pCurve->GetEleListNode(edgeIndex + 1);
        postPoint = pNextElement->GetLastPoint();
    }
    else
    {
        return false;
    }

    return true;
}

bool GeoUtility::isEdgeChainCCW(Curve* pCurve)
{
    if (!isCurveConnected(pCurve))
    {
        return false;
    }

    int s = pCurve->GetEleListCount();
    if (s == 1)
    {
        auto pElement = pCurve->GetEleListNode(0);

        if (pElement->getElementType() == ELEMENT_CIRCLE)
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pElement);
            if (pCircle)
            {
                return pCircle->getCCW();
            }

            return false;
        }

        if (pElement->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pElement);
            if (pArc)
            {
                return pArc->getCCW();
            }

            return false;
        }

        if (pElement->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

            if (pPolyline)
            {
                auto val = isPolylineCCW(pPolyline);
                if (!val.has_value())
                {
                    return false;
                }

                bool bCCW = val.value();
                return bCCW;
            }

            return false;
        }

        // TODO:other curve type
        return false;
    }

    int minX = std::numeric_limits<int>::max();
    int maxX = std::numeric_limits<int>::min();
    int minY = std::numeric_limits<int>::max();
    int maxY = std::numeric_limits<int>::min();

    bool foundLeftMost = false;
    bool foundRightMost = false;
    bool foundTopMost = false;
    bool foundBotMost = false;

    MxPoint leftMostPt;
    MxPoint preLeftMostPt;
    MxPoint postLeftMostPt;

    MxPoint rightMostPt;
    MxPoint preRightMostPt;
    MxPoint postRightMostPt;

    MxPoint topMostPt;
    MxPoint preTopMostPt;
    MxPoint postTopMostPt;

    MxPoint botMostPt;
    MxPoint preBotMostPt;
    MxPoint postBotMostPt;

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < s; i++)
    {
        auto pElement = eles.at(i);

        if (!pElement) { continue; }

        if (pElement->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

            if (pPolyline)
            {
                if (pPolyline->GetPtListCount() == 0)
                {
                    continue;
                }

                // ignore the first/last seg.
                int nLen = pPolyline->GetPtListCount();
                if ((i == 0 || i == s - 1) && nLen <= 2)
                {
                    auto pts = pPolyline->GetPts();

                    if (i == 0)
                    {
                        for (int j = 0; j < nLen; j++)
                        {
                            auto pt = pts.at(j);
                            int x = pt.x();
                            int y = pt.y();

                            if (x < minX)
                            {
                                minX = x;
                            }

                            if (x > maxX)
                            {
                                maxX = x;
                            }

                            if (y < minY)
                            {
                                minY = y;
                            }

                            if (y > maxY)
                            {
                                maxY = y;
                            }
                        }
                    }

                    continue;
                }

                MxPoint leftPt;
                MxPoint rightPt;
                MxPoint topPt;
                MxPoint botPt;
                int leftId;
                int rightId;
                int topId;
                int botId;
                [[maybe_unused]] bool ok = findExtremePoints(pPolyline, leftPt, rightPt, topPt, botPt, leftId, rightId, topId, botId);

                if (leftId >= 0)
                {
                    MxPoint prePoint;
                    MxPoint midPoint;
                    MxPoint postPoint;
                    bool ok2 = getThreePoints(pCurve, pPolyline, i, leftId, prePoint, midPoint, postPoint);
                    int x = midPoint.x();

                    if (ok2 && x < minX)
                    {
                        preLeftMostPt = prePoint;
                        leftMostPt = midPoint;
                        postLeftMostPt = postPoint;

                        foundLeftMost = true;
                    }

                    if (x < minX)
                    {
                        minX = x;
                    }
                }

                if (rightId >= 0)
                {
                    MxPoint prePoint;
                    MxPoint midPoint;
                    MxPoint postPoint;
                    bool ok2 = getThreePoints(pCurve, pPolyline, i, rightId, prePoint, midPoint, postPoint);
                    int x = midPoint.x();

                    if (ok2 && x > maxX)
                    {
                        preRightMostPt = prePoint;
                        rightMostPt = midPoint;
                        postRightMostPt = postPoint;

                        foundRightMost = true;
                    }

                    if (x > maxX)
                    {
                        maxX = x;
                    }
                }

                if (topId >= 0)
                {
                    MxPoint prePoint;
                    MxPoint midPoint;
                    MxPoint postPoint;
                    bool ok2 = getThreePoints(pCurve, pPolyline, i, topId, prePoint, midPoint, postPoint);
                    int y = midPoint.y();

                    if (ok2 && y > maxY)
                    {
                        preTopMostPt = prePoint;
                        topMostPt = midPoint;
                        postTopMostPt = postPoint;

                        foundTopMost = true;
                    }

                    if (y > maxY)
                    {
                        maxY = y;
                    }
                }

                if (botId >= 0)
                {
                    MxPoint prePoint;
                    MxPoint midPoint;
                    MxPoint postPoint;
                    bool ok2 = getThreePoints(pCurve, pPolyline, i, botId, prePoint, midPoint, postPoint);
                    int y = midPoint.y();

                    if (ok2 && y < minY)
                    {
                        preBotMostPt = prePoint;
                        botMostPt = midPoint;
                        postBotMostPt = postPoint;

                        foundBotMost = true;
                    }

                    if (y < minY)
                    {
                        minY = y;
                    }
                }
            }
        }

        if (pElement->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pElement);
            if (pArc)
            {
                MxPoint prePoint = pArc->getStart();
                MxPoint midPoint = pArc->getMiddle();
                MxPoint postPoint = pArc->getEnd();

                int x = midPoint.x();
                int y = midPoint.y();

                if (x < minX)
                {
                    preLeftMostPt = prePoint;
                    leftMostPt = midPoint;
                    postLeftMostPt = postPoint;

                    minX = x;
                    foundLeftMost = true;
                }

                if (x > maxX)
                {
                    preRightMostPt = prePoint;
                    rightMostPt = midPoint;
                    postRightMostPt = postPoint;

                    maxX = x;
                    foundRightMost = true;
                }

                if (y > maxY)
                {
                    preTopMostPt = prePoint;
                    topMostPt = midPoint;
                    postTopMostPt = postPoint;

                    maxY = y;
                    foundTopMost = true;
                }

                if (y < minY)
                {
                    preBotMostPt = prePoint;
                    botMostPt = midPoint;
                    postBotMostPt = postPoint;

                    minY = y;
                    foundBotMost = true;
                }
            }
        }
    }

    if (foundTopMost)
    {
        double sign = crossProduct(preTopMostPt, topMostPt, postTopMostPt);
        return sign > 0;
    }

    if (foundBotMost)
    {
        double sign = crossProduct(preBotMostPt, botMostPt, postBotMostPt);
        return sign > 0;
    }

    if (foundLeftMost)
    {
        double sign = crossProduct(preLeftMostPt, leftMostPt, postLeftMostPt);
        return sign > 0;
    }

    if (foundRightMost)
    {
        double sign = crossProduct(preRightMostPt, rightMostPt, postRightMostPt);
        return sign > 0;
    }

    return false;
}

bool GeoUtility::changeElementClock(ElementBase* pElement, bool toCCW)
{
    if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (pCircle)
        {
            bool ccw = pCircle->getCCW();
            if (ccw == toCCW)
            {
                return false;
            }

            pCircle->setCCW(toCCW);
            pCircle->m_cDrawStep = -1;
            pCircle->m_bFinished = true;

            return true;
        }
    }

    if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (pArc)
        {
            bool ccw = pArc->getCCW();
            if (ccw == toCCW)
            {
                return false;
            }

            pArc->setDirty(true);
            pArc->setCCW(toCCW);
            auto ps = pArc->getStart();
            pArc->setStart(pArc->getEnd());
            pArc->setEnd(ps);

            freezeElement(pArc);

            return true;
        }
    }

    if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            auto val = isPolylineCCW(pPolyline);
            if (!val.has_value())
            {
                return false;
            }

            bool bCCW = val.value();
            if (bCCW == toCCW)
            {
                return false;
            }

            return reverseElement(pPolyline);
        }
    }

    return false;
}

bool GeoUtility::toCW(Curve* pCurve)
{
    if (pCurve->GetEleListCount() == 1)
    {
        auto pElement = pCurve->GetEleListNode(0);
        return changeElementClock(pElement, false);
    }

    bool bCCW = isEdgeChainCCW(pCurve);
    if (!bCCW)
    {
        return true;
    }

    pCurve->ReverseEleList();

    auto eles = pCurve->GetEleList();
    int nLen = eles.size();

    for (int i = 0; i < nLen; i++)
    {
        auto pEle = eles.at(i);
        reverseElement(pEle);

        pEle->deleteLeadInElements();
        pEle->deleteLeadOutElements();
    }

    return false;
}

bool GeoUtility::toCCW(Curve* pCurve)
{
    int nLen = pCurve->GetEleListCount();
    if (nLen == 1)
    {
        auto pElement = pCurve->GetEleListNode(0);
        return changeElementClock(pElement, true);
    }

    bool bCCW = isEdgeChainCCW(pCurve);
    if (bCCW)
    {
        return true;
    }

    auto eles = pCurve->GetEleList();

    pCurve->ReverseEleList();
    for (int i = 0; i < nLen; i++)
    {
        auto pEle = eles.at(i);
        reverseElement(pEle);

        pEle->deleteLeadInElements();
        pEle->deleteLeadOutElements();
    }

    return false;
}

bool GeoUtility::reverseDrawing(CDraw* pDrawing)
{
    DCurves curves = explode(pDrawing);

    for (auto pCurve : curves)
    {
        reverseCurve(pCurve);
    }

    return true;
}

bool GeoUtility::reverseCurve(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    int nLen = pCurve->GetEleListCount();
    if (nLen == 0)
    {
        return false;
    }

    auto eles = pCurve->GetEleList();

    // record lead in
    QList<ElementBase*> leadInEles;
    if (nLen > 0)
    {
        for (int i = 0; i < nLen; i++)
        {
            auto edge = eles.at(i);
            auto n = edge->getLeadInCount();

            if (n > 0)
            {
                leadInEles = edge->getLeadInElements();
                break;
            }
        }
    }

    pCurve->ReverseEleList();
    for (int i = 0; i < nLen; i++)
    {
        auto edge = eles.at(i);
        reverseElement(edge);
    }

    // set lead in
    if (nLen > 0)
    {
        auto pNewEle0 = pCurve->GetEleListNode(0);
        pNewEle0->setLeadInElements(leadInEles);
    }

    return true;
}

bool GeoUtility::reverseElement(EleBasePtr pElement)
{
    if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (pCircle)
        {
            reverseEleCircle(pCircle);
        }

        return true;
    }

    if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (pArc)
        {
            return reverseEleArc(pArc);
        }

        return true;
    }

    if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            return reverseElePolyline(pPolyline);
        }
    }

    if (pElement->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);

        if (pEllipse)
        {
            return reverseEleEllipseArc(pEllipse);
        }
    }

    return false;
}

bool GeoUtility::reverseEleCircle(ElementCircle* pCircle)
{
    pCircle->setCCW(!pCircle->getCCW());
    pCircle->m_cDrawStep = -1;
    pCircle->m_bFinished = true;

    return true;
}

bool GeoUtility::reverseEleArc(ElementArc* pArc)
{
    pArc->setDirty(true);
    pArc->setCCW(!pArc->getCCW());
    auto ps = pArc->getStart();
    pArc->setStart(pArc->getEnd());
    pArc->setEnd(ps);

    auto pts = pArc->getPoints();
    std::reverse(pts.begin(), pts.end());
    pArc->setPoints(pts);

    freezeElement(pArc);

    return true;
}

bool GeoUtility::reverseElePolyline(ElePolyPtr pPolyline)
{
    std::reverse(pPolyline->GetPtListBegin(), pPolyline->GetPtListEnd());
    return true;
}

bool GeoUtility::reverseEleEllipseArc(ElementEllipse* pEllipse)
{
    pEllipse->m_bCCW = !pEllipse->m_bCCW;

    QList<ElementBase*> arcs = pEllipse->getArcList();

    for (auto pBase : arcs)
    {
        auto pArc = dynamic_cast<ElementArc*>(pBase);
        if (pArc)
        {
            reverseArc(pArc);
        }
    }

    std::reverse(arcs.begin(), arcs.end());
    pEllipse->setArcList(arcs);

    return true;
}

double GeoUtility::calcArcLen(MxArcPtr pArc)
{
    if (!pArc)
    {
        return 0;
    }

    int r = pArc->getRadius();
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();

    bool ccw = pArc->getCCW();
    double sweep = 0;
    if (samePoint(ps, pe))
    {
        sweep = GEO_PI * 2;
    }
    else
    {
        sweep = calcAngle(ps, pc, pe, ccw);
    }

    double len = sweep * r;
    return len;
}

double GeoUtility::calcCircleLen(EleCirClePtr pCircle)
{
    int r = pCircle->getRadius();
    return 2 * GEO_PI * r;
}

double GeoUtility::calcPolylineLen(ElePolyPtr pPolyline)
{
    double len = 0;

    auto pts = pPolyline->GetPts();
    int nLen = pts.size();

    for (int i = 0; i < nLen - 1; i++)
    {
        auto p1 = pts.at(i);
        auto p2 = pts.at(i + 1);

        double d = ptToPtDist(p1, p2);
        len += d;
    }

    return len;
}

double GeoUtility::calcEdgeLen(EleBasePtr pElement)
{
    double edgeLen = 0;

    if (!pElement)
    {
        return edgeLen;
    }

    if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (pCircle)
        {
            edgeLen = calcCircleLen(pCircle);
        }
    }
    else if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (pArc)
        {
            edgeLen = calcArcLen(pArc);
        }
    }
    else if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            edgeLen = calcPolylineLen(pPolyline);
        }
    }

    else if (pElement->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);
        if (!pEllipse)
        {
            return edgeLen;
        }

        // 计算椭圆周长的函数，使用拉马努金二级近似公式
        auto ellipsePerimeterRamanujan2 = [](double a, double b)
            {
                if (a < 0 || b < 0)
                {
                    return -1.0;
                }

                double h = std::pow(a - b, 2) / std::pow(a + b, 2);
                return M_PI * (a + b) * (1 + 3 * h / (10 + std::sqrt(4 - 3 * h)));
            };

        double a = pEllipse->m_ndh / 2;
        double b = pEllipse->m_ndw / 2;

        return ellipsePerimeterRamanujan2(a, b);
    }

    return edgeLen;
}

double GeoUtility::calcPartialEdgeLen(EleBasePtr pElement, int ptId, MxPoint pt)
{
    double edgeLen = 0;

    if (pElement->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (pCircle)
        {
            edgeLen = calcPartialCircleLen(pCircle, pt);
        }
    }
    else if (pElement->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (pArc)
        {
            edgeLen = calcPartialArcLen(pArc, pt);
        }
    }
    else if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            edgeLen = calcPartialPolylineLen(pPolyline, ptId, pt);
        }
    }

    return edgeLen;
}

double GeoUtility::calcPartialArcLen(MxArcPtr pArc, MxPoint pt)
{
    auto ps = pArc->getStart();
    auto pc = pArc->getCenter();
    bool ccw = pArc->getCCW();

    double sweep = calcSweepAngle(ps, pt, pc, ccw);

    int r = pArc->getRadius();
    return abs(sweep) * r;
}

double GeoUtility::calcPartialCircleLen(EleCirClePtr pCircle, MxPoint pt)
{
    auto ps = pCircle->getStart();
    auto pc = pCircle->getCenter();
    bool ccw = pCircle->getCCW();

    double sweep = calcSweepAngle(ps, pt, pc, ccw);

    int r = pCircle->getRadius();
    return abs(sweep) * r;
}

double GeoUtility::calcPartialPolylineLen(ElePolyPtr pPolyline, int ptId, MxPoint pt)
{
    int s = pPolyline->GetPtListCount();
    if (ptId < 0 || ptId > s)
    {
        return 0;
    }

    if (ptId == 0)
    {
        MxPoint pt1 = pPolyline->GetPtListNode(0);
        double d = ptToPtDist(pt1, pt);
        return d;
    }

    auto pts = pPolyline->GetPts();

    double totalLen = 0;
    for (int i = 1; i < ptId; i++)
    {
        MxPoint pt1 = pts.at(i - 1);
        MxPoint pt2 = pts.at(i);
        double d = ptToPtDist(pt1, pt2);
        totalLen += d;
    }

    MxPoint pt1 = pts.at(ptId);
    double d = ptToPtDist(pt1, pt);
    totalLen += d;

    return totalLen;
}

double GeoUtility::calcEdgeFirstPartLen(EleBasePtr pElement)
{
    if (pElement->getElementType() == ELEMENT_CIRCLE || pElement->getElementType() == ELEMENT_ARC)
    {
        return calcEdgeLen(pElement);
    }

    if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            MxPoint pt0 = pPolyline->GetPtListNode(0);
            MxPoint pt1 = pPolyline->GetPtListNode(1);
            int s = pPolyline->GetPtListCount();
            if (s < 2)
            {
                return 0;
            }

            double d = ptToPtDist(pt0, pt1);
            return d;
        }
    }

    return 0.0;
}

double GeoUtility::calcEdgeLastPartLen(EleBasePtr pElement)
{
    if (pElement->getElementType() == ELEMENT_CIRCLE || pElement->getElementType() == ELEMENT_ARC)
    {
        return calcEdgeLen(pElement);
    }

    if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (pPolyline)
        {
            int s = pPolyline->GetPtListCount();
            if (s < 2)
            {
                return 0;
            }

            MxPoint pt0 = pPolyline->GetPtListNode(s - 2);
            MxPoint pt1 = pPolyline->GetPtListNode(s - 1);
            double d = ptToPtDist(pt0, pt1);
            return d;
        }
    }

    return 0.0;
}

// combine pEle1 & pEle2 into pEle1
bool GeoUtility::combineElements(EleBasePtr pEle1, EleBasePtr pEle2)
{
    if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_ARC)
    {
        auto pArc1 = dynamic_cast<EleArcPtr>(pEle1);
        auto pArc2 = dynamic_cast<EleArcPtr>(pEle2);

        if (pArc1 && pArc2)
        {
            auto pc1 = pArc1->getCenter();
            auto pc2 = pArc2->getCenter();
            if (!samePoint(pc1, pc2, 1000))
            {
                return false;
            }

            bool ccw1 = pArc1->getCCW();
            bool ccw2 = pArc2->getCCW();
            if (ccw1 != ccw2)
            {
                return false;
            }

            auto pe1 = pArc1->getEnd();
            auto ps2 = pArc2->getStart();
            if (!samePoint(pe1, ps2))
            {
                return false;
            }

            // combine at common endpoint
            pArc1->setDirty(true);
            pArc1->setEnd(pArc2->getEnd());

            int localR;
            MxPoint midPt;
            auto ps = pArc1->getStart();
            auto pe = pArc1->getEnd();
            auto pc = pArc1->getCenter();
            calcArcMidPtAndR(ps, pe, pc, ccw1, midPt, localR);
            pArc1->setMiddle(midPt);

            bool ccw = pArc1->getCCW();
            QVector<MxPoint> pts = arcToPoints(ps, pe, pc, ccw);
            pArc1->setPoints(pts);

            freezeElement(pArc1);

            return true;
        }
    }
    else if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEle1);
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEle2);

        if (pPolyline1 && pPolyline2)
        {
            if (pPolyline1->GetPtListCount() > 0 && pPolyline2->GetPtListCount() > 0)
            {
                auto lastPt = pPolyline1->GetPtListLast();
                auto firstPt = pPolyline2->GetPtListFirst();

                if (!samePoint(lastPt, firstPt))
                {
                    return false;
                }

                pPolyline1->PopBackListNode();
                auto pts = pPolyline2->GetPts();
                int nLen = pts.size();

                for (int i = 1; i < nLen; i++)
                {
                    pPolyline1->PushBackListNode(pts.at(i));
                }

                return true;
            }
        }
    }

    return false;
}

bool GeoUtility::isNearer(MxArcPtr pArc, const MxPoint& p1, const MxPoint& p2, bool toStart)
{
    return false;
}

bool GeoUtility::isNearer(MxPoint& start, const MxPoint& p1, const MxPoint& p2)
{
    double d1 = ptToPtDistSimple(p1, start);
    double d2 = ptToPtDistSimple(p2, start);

    return d1 < d2;
}

std::optional<MxPoint> GeoUtility::extendALittle(EleBasePtr pEle, MxPoint pt)
{
    if (pEle->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
        if (!pPolyline)
        {
            return std::nullopt;
        }

        MxPoint dir{};
        int nPt = pPolyline->GetPtListCount();
        if (nPt < 2)
        {
            return std::nullopt;
        }

        if (nPt == 2)
        {
            auto p1 = pPolyline->GetPtListNode(0);
            auto p2 = pPolyline->GetPtListNode(1);
            dir.setX(p2.x() - p1.x());
            dir.setY(p2.y() - p1.y());
        }
        else
        {
            int x = pt.x();
            int y = pt.y();

            auto pts = pPolyline->GetPts();
            int nLen = pts.size();

            for (int i = 1; i < nLen; i++)
            {
                auto p1 = pts.at(i - 1);
                auto p2 = pts.at(i);

                int x1 = p1.x();
                int y1 = p1.y();
                int x2 = p2.x();
                int y2 = p2.y();

                if (!isBetween(x, y, x1, y1, x2, y2))
                {
                    continue;
                }

                dir.setX(p2.x() - p1.x());
                dir.setY(p2.y() - p1.y());
                break;
            }
        }

        double len = 200;
        MxPoint extendedPt = extendPt(pt, dir, len);
        return extendedPt;
    }
    if (pEle->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        if (!pArc)
        {
            return std::nullopt;
        }

        auto pc = pArc->getCenter();
        bool ccw = pArc->getCCW();

        return extendALittle(pt, pc, ccw);
    }

    return std::nullopt;
}

MxPoint GeoUtility::extendALittle(MxPoint pt, MxPoint pc, bool ccw, double angle)
{
    MxPoint newPt;

    if (ccw)
    {
        newPt = rotateCCW(pt, pc.x(), pc.y(), angle);
    }
    else
    {
        newPt = rotateCW(pt, pc.x(), pc.y(), angle);
    }

    return newPt;
}

std::optional<MxArcPtr> GeoUtility::calcTangentArc(constArcPtr pArc1, constArcPtr pArc2, int tangentR)
{
    auto maybeTuple = makeAngle(pArc1, pArc2);
    if (!maybeTuple.has_value())
    {
        return std::nullopt;
    }
    auto [p1, p2, p3] = maybeTuple.value();

    auto pe1 = pArc1->getEnd();
    auto ps2 = pArc2->getStart();

    auto ps1 = pArc1->getStart();
    auto pe2 = pArc2->getEnd();

    bool bConnectAtArc1End = samePoint(pe1, ps2);
    bool bConnectAtArc2End = samePoint(ps1, pe2);
    if (!bConnectAtArc1End && !bConnectAtArc2End)
    {
        return std::nullopt;
    }

    auto pc1 = pArc1->getCenter();
    auto pc2 = pArc2->getCenter();
    MxPoint checkPt;
    if (bConnectAtArc1End)
    {
        MxPoint retreatPt1 = extendALittle(pe1, pc1, !pArc1->getCCW());
        MxPoint retreatPt2 = extendALittle(ps2, pc2, pArc2->getCCW());
        checkPt.setX((retreatPt1.x() + retreatPt2.x()) / 2);
        checkPt.setY((retreatPt1.y() + retreatPt2.y()) / 2);
    }
    else
    {
        MxPoint retreatPt1 = extendALittle(pe2, pc2, !pArc2->getCCW());
        MxPoint retreatPt2 = extendALittle(ps1, pc1, pArc1->getCCW());
        checkPt.setX((retreatPt1.x() + retreatPt2.x()) / 2);
        checkPt.setY((retreatPt1.y() + retreatPt2.y()) / 2);
    }

    // offset circles
    double distToPC1 = ptToPtDist(checkPt, pc1);
    double distToPC2 = ptToPtDist(checkPt, pc2);
    int r1 = pArc1->getRadius();
    int r2 = pArc2->getRadius();
    bool toEnlarge1 = distToPC1 > r1;
    bool toEnlarge2 = distToPC2 > r2;
    int tmpR1 = toEnlarge1 ? r1 + tangentR : r1 - tangentR;
    int tmpR2 = toEnlarge2 ? r2 + tangentR : r2 - tangentR;

    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = calcCirclesRel(pc1, pc2, tmpR1, tmpR2, interPt1, interPt2);
    if (EdgeRel::EDGE_REL_INTERSECT_TWO != rel)
    {
        return std::nullopt;
    }

    double dist1 = ptToPtDist(interPt1, p2);
    double dist2 = ptToPtDist(interPt2, p2);
    MxPoint newPC = dist1 < dist2 ? interPt1 : interPt2;
    int newR = tangentR;

    //if (0)
    //{
    //    double d1 = ptToPtDist(newPC, pc1);
    //    double d2 = ptToPtDist(newPC, pc2);
    //    int delta1 = d1 - r1;
    //    int delta2 = d2 - r2;
    //    int a = 1;
    //}

    MxPoint pc1ToPCDir1{ newPC.x() - pc1.x(), newPC.y() - pc1.y() };
    MxPoint pc2ToPCDir2{ newPC.x() - pc2.x(), newPC.y() - pc2.y() };
    MxPoint ptOnArc1 = extendPt(pc1, pc1ToPCDir1, r1);
    MxPoint ptOnArc2 = extendPt(pc2, pc2ToPCDir2, r2);

    if (!isPtOnArcSimple(ptOnArc1, pArc1) || !isPtOnArcSimple(ptOnArc2, pArc2))
    {
        if (false)
        {
            auto pNewArc = new ElementArc();
            pNewArc->setStart({ newPC.x() + newR, newPC.y() });
            pNewArc->setEnd({ newPC.x() + newR, newPC.y() });
            pNewArc->setCenter(newPC);
            pNewArc->setMiddle({ newPC.x() - newR, newPC.y() });
            pNewArc->setCCW(true);
            pNewArc->setRadius(tangentR);
            freezeElement(pNewArc);
            return pNewArc;
        }
        return std::nullopt;
    }

    // make smooth arc
    auto pNewArc = new ElementArc();
    pNewArc->setStart(ptOnArc1);
    pNewArc->setEnd(ptOnArc2);
    pNewArc->setCenter(newPC);
    pNewArc->setRadius(newR);
    int ccw1 = pArc1->getCCW();
    int ccw2 = pArc2->getCCW();
    pNewArc->setCCW(bConnectAtArc1End ? ccw1 : ccw2);

    int localR;
    MxPoint midPt;
    calcArcMidPtAndR(ptOnArc1, ptOnArc2, newPC, ccw1, midPt, localR);
    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

std::optional<MxArcPtr> GeoUtility::calcTangentArc(constArcPtr pArc, constPolyPtr pPolyline, int tangentR)
{
    auto maybeTuple = makeAngle(pArc, pPolyline);
    if (!maybeTuple.has_value())
    {
        return std::nullopt;
    }
    auto [p1, p2, p3] = maybeTuple.value();

    auto arcPS = pArc->getStart();
    auto arcPE = pArc->getEnd();
    auto polyPS = pPolyline->GetPtListNode(0);
    auto polyPE = pPolyline->GetLastPoint();
    bool bConnectAtArcEnd = samePoint(arcPE, polyPS);
    bool bConnectAtPolyEnd = samePoint(polyPE, arcPS);
    if (!bConnectAtArcEnd && !bConnectAtPolyEnd)
    {
        return std::nullopt;
    }
    auto pc = pArc->getCenter();

    MxPoint retreatPtOnArc;
    MxPoint origSegPS;
    MxPoint origSegPE;
    if (bConnectAtArcEnd)
    {
        origSegPS = pPolyline->GetPtListNode(0);
        origSegPE = pPolyline->GetPtListNode(1);

        retreatPtOnArc = extendALittle(arcPE, pc, !pArc->getCCW());
    }
    else
    {
        int s = pPolyline->GetPtListCount();
        origSegPS = pPolyline->GetPtListNode(s - 2);
        origSegPE = pPolyline->GetLastPoint();

        retreatPtOnArc = extendALittle(arcPS, pc, pArc->getCCW());
    }

    // offset circle
    double distToPC = 0;
    if (bConnectAtPolyEnd)
    {
        distToPC = ptToPtDist(origSegPS, pc);
    }
    else
    {
        distToPC = ptToPtDist(origSegPE, pc);
    }
    int r = pArc->getRadius();
    bool bSegPSOutOfCircle = distToPC > r;
    bool toEnlarge = bSegPSOutOfCircle;
    int tmpR = toEnlarge ? r + tangentR : r - tangentR;

    // offset line
    MxPoint segPS;
    MxPoint segPE;
    int offset = tangentR;
    bool onLeft = ptOnLineLeft(retreatPtOnArc, origSegPS, origSegPE);
    bool ok = offsetSeg(origSegPS, origSegPE, offset, onLeft, segPS, segPE);
    if (!ok)
    {
        return std::nullopt;
    }

    // calc inter
    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = calcLineCircleRel(segPS, segPE, pc, tmpR, interPt1, interPt2);
    if (EdgeRel::EDGE_REL_INTERSECT_TWO != rel)
    {
        return std::nullopt;
    }

    int newR = tangentR;

    std::optional<MxPoint> maybeNewPC = std::nullopt;
    MxPoint ptOnArc;

    {
        MxPoint pcToPCDir{ interPt1.x() - pc.x(), interPt1.y() - pc.y() };
        ptOnArc = extendPt(pc, pcToPCDir, r);
        if (isPtOnArcSimple(ptOnArc, pArc))
        {
            maybeNewPC = interPt1;
        }
    }

    if (!maybeNewPC.has_value())
    {
        MxPoint pcToPCDir{ interPt2.x() - pc.x(), interPt2.y() - pc.y() };
        ptOnArc = extendPt(pc, pcToPCDir, r);
        if (isPtOnArcSimple(ptOnArc, pArc))
        {
            maybeNewPC = interPt2;
        }

        if (!maybeNewPC.has_value())
        {
            return std::nullopt;
        }
    }

    MxPoint newPC = maybeNewPC.value();

    double localDist = 0;
    MxPoint foot;
    if (!calcFootOnSeg(newPC, origSegPS, origSegPE, foot, localDist))
    {
        return std::nullopt;
    }

    // make smooth arc
    int ccw = pArc->getCCW();
    int localR;
    MxPoint midPt;

    auto pNewArc = new ElementArc();

    if (bConnectAtArcEnd)
    {
        pNewArc->setStart(ptOnArc);
        pNewArc->setEnd(foot);

        MxPoint midPt1;
        MxPoint midPt2;
        calcArcMidPtAndR(ptOnArc, foot, newPC, ccw, midPt1, localR);
        calcArcMidPtAndR(ptOnArc, foot, newPC, !ccw, midPt2, localR);

        double dist1 = ptToPtDist(midPt1, p2);
        double dist2 = ptToPtDist(midPt2, p2);

        if (dist1 < dist2)
        {
            midPt = midPt1;
            pNewArc->setCCW(ccw);
        }
        else
        {
            midPt = midPt2;
            pNewArc->setCCW(!ccw);
        }
    }
    else
    {
        pNewArc->setStart(foot);
        pNewArc->setEnd(ptOnArc);

        MxPoint midPt1;
        MxPoint midPt2;

        calcArcMidPtAndR(foot, ptOnArc, newPC, ccw, midPt1, localR);
        calcArcMidPtAndR(foot, ptOnArc, newPC, !ccw, midPt2, localR);

        double dist1 = ptToPtDist(midPt1, p2);
        double dist2 = ptToPtDist(midPt2, p2);

        if (dist1 < dist2)
        {
            midPt = midPt1;
            pNewArc->setCCW(ccw);
        }
        else
        {
            midPt = midPt2;
            pNewArc->setCCW(!ccw);
        }
    }

    pNewArc->setCenter(newPC);

    pNewArc->setRadius(newR);
    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

std::optional<MxArcPtr> GeoUtility::calcTangentArc(constPolyPtr pPolyline1, constPolyPtr pPolyline2, int tangentR)
{
    auto pe1 = pPolyline1->GetPtListLast();
    auto ps2 = pPolyline2->GetPtListFirst();
    bool bConnectAtPoly1End = samePoint(pe1, ps2);

    auto pe2 = pPolyline2->GetPtListLast();
    auto ps1 = pPolyline1->GetPtListFirst();
    bool bConnectAtPoly2End = samePoint(pe2, ps1);
    if (!bConnectAtPoly1End && !bConnectAtPoly2End)
    {
        return std::nullopt;
    }

    // offset line
    //int offset = tangentR;

    MxPoint p1;
    MxPoint p2;
    MxPoint p3;

    if (bConnectAtPoly1End)
    {
        int nPt1 = pPolyline1->GetPtListCount();
        p1 = pPolyline1->GetPtListNode(nPt1 - 2);

        p2 = pe1;

        p3 = pPolyline2->GetPtListNode(1);
    }
    else
    {
        int nPt2 = pPolyline2->GetPtListCount();
        p1 = pPolyline2->GetPtListNode(nPt2 - 2);

        p2 = pe2;

        p3 = pPolyline1->GetPtListNode(1);
    }

    return calcTangentArc(p1, p2, p3, tangentR);
}

std::optional<MxArcPtr> GeoUtility::calcTangentArc(MxPoint p1, MxPoint p2, MxPoint p3, int tangentR)
{
    int extLen = 100;
    MxPoint checkPt;
    extendApex(p1, p2, p3, checkPt, extLen);

    MxPoint seg1PS;
    MxPoint seg1PE;
    bool onLeft1 = ptOnLineLeft(checkPt, p1, p2);
    bool ok1 = offsetSeg(p1, p2, tangentR, !onLeft1, seg1PS, seg1PE);
    if (!ok1)
    {
        return std::nullopt;
    }

    MxPoint seg2PS;
    MxPoint seg2PE;
    bool onLeft2 = ptOnLineLeft(checkPt, p2, p3);
    bool ok2 = offsetSeg(p2, p3, tangentR, !onLeft2, seg2PS, seg2PE);
    if (!ok2)
    {
        return std::nullopt;
    }

    MxPoint interPt;
    EdgeRel rel = calcLinesRel(seg1PS, seg1PE, seg2PS, seg2PE, interPt);
    if (EdgeRel::EDGE_REL_INTERSECT_ONE != rel)
    {
        return std::nullopt;
    }

    MxPoint newPC = interPt;

    double d1 = 0;
    MxPoint foot1;
    if (!calcFootOnSeg(newPC, p1, p2, foot1, d1))
    {
        return std::nullopt;
    }

    double d2 = 0;
    MxPoint foot2;
    if (!calcFootOnSeg(newPC, p2, p3, foot2, d2))
    {
        return std::nullopt;
    }

    bool onLeft = ptOnLineLeft(newPC, p1, p2);
    bool ccw = onLeft;

    // make smooth arc
    auto pNewArc = new ElementArc();

    pNewArc->setStart(foot1);
    pNewArc->setEnd(foot2);
    pNewArc->setCenter(newPC);
    pNewArc->setCCW(ccw);
    pNewArc->setRadius(tangentR);

    int localR;
    MxPoint midPt;
    calcArcMidPtAndR(foot1, foot2, newPC, ccw, midPt, localR);
    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

int GeoUtility::isAtNode(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, int tol)
{
    auto pEle = pCurve->GetEleListNode(eleId);

    if (pEle->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        if (!pArc)
        {
            return -1;
        }

        auto ps = pArc->getStart();
        if (samePoint(ps, ptOnEle, tol))
        {
            return 0;
        }

        auto pe = pArc->getEnd();
        if (samePoint(pe, ptOnEle, tol))
        {
            return 1;
        }
    }
    else if (pEle->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
        if (!pPolyline)
        {
            return -1;
        }

        auto pts = pPolyline->GetPts();
        int nPt = pts.size();

        for (int i = 0; i < nPt; i++)
        {
            MxPoint pt = pts.at(i);
            if (samePoint(pt, ptOnEle, tol))
            {
                return i;
            }
        }
    }

    return -1;
}

bool GeoUtility::isClosedCurve(Curve* pCurve, bool ignoreTechEdge)
{
    MxPoint ps = pCurve->GetFirstPoint();
    MxPoint pe = pCurve->GetLastPoint();

    auto eles = pCurve->GetEleList();

    for (auto ele : eles)
    {   
        auto type = ele->getTechType();

        if (TECH_RING_CUT == type || TECH_OVERCUT == type || TECH_COLDPOINT == type)
        {
            continue;
        }

        ps = ele->GetFirstPoint();
        break;
    }

    int s = eles.size();
    for (int i = s - 1; i >= 0; i--)
    {
        auto pEle = eles.at(i);

        auto type = pEle->getTechType();

        if (TECH_RING_CUT == type || TECH_OVERCUT == type || TECH_COLDPOINT == type)
        {
            continue;
        }

        pe = pEle->GetLastPoint();
        break;
    }

    return samePoint(ps, pe);
}

bool GeoUtility::extendApex(MxPoint p1, MxPoint p2, MxPoint p3, MxPoint& extPt, int extLen)
{
    MxPoint dir1{ p2.x() - p1.x(), p2.y() - p1.y() };
    MxPoint dir2{ p2.x() - p3.x(), p2.y() - p3.y() };

    GeoDoublePoint normalizedVec1 = normalize(dir1);
    GeoDoublePoint normalizedVec2 = normalize(dir2);

    MxPoint vec1{ static_cast<int>(normalizedVec1.x * extLen), static_cast<int>(normalizedVec1.y * extLen) };
    MxPoint vec2{ static_cast<int>(normalizedVec2.x * extLen), static_cast<int>(normalizedVec2.y * extLen) };
    MxPoint midVec{ (vec1.x() + vec2.x()) / 2, (vec1.y() + vec2.y()) / 2 };

    extPt.setX(p2.x() + midVec.x());
    extPt.setY(p2.y() + midVec.y());

    return true;
}

bool GeoUtility::isPolylineClosed(ElePolyPtr pPolyline)
{
    int s = pPolyline->GetPtListCount();
    if (s < 3)
    {
        return false;
    }

    MxPoint firstPt = pPolyline->GetPtListNode(0);
    MxPoint lastPt = pPolyline->GetPtListNode(s - 1);

    bool bClosed = false;
    if (samePoint(firstPt, lastPt))
    {
        bClosed = true;
    }

    return bClosed;
}

std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(
    Curve* pCurve, int eleId, int nodeId, MxPoint pt)
{
    bool success = false;
    int atTerminal = -1;
    bool toDeleteOrigEdge = false;

    if (!pCurve)
    {
        return { success, toDeleteOrigEdge, atTerminal, {} };
    }

    auto fp = pCurve->GetFirstPoint();
    if (samePoint(pt, fp))
    {
        return { success, toDeleteOrigEdge, atTerminal, {} };
    }

    auto pEle = pCurve->GetEleListNode(eleId);

    return adjustStartPoint(pEle, nodeId, pt);
}

std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(Curve* pCurve, CurvePtInfo& info)
{
    return adjustStartPoint(pCurve, info.eleId, info.ptId, info.pt);
}

// atTerminal: -1: no, 0: start, 1: end
std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(
    EleBasePtr pElement, int nodeId, MxPoint pt)
{
    bool success = false;
    bool toDeleteOrigEdge = false;
    int atTerminal = -1;
    std::vector<EleBasePtr> newEdges;

    if (!pElement)
    {
        success = false;
        atTerminal = 0;
        return { success, toDeleteOrigEdge, atTerminal, {} };
    }

    // start point
    auto ps = pElement->GetFirstPoint();
    if (samePoint(ps, pt))
    {
        success = true;
        atTerminal = 0;
        return { success, toDeleteOrigEdge, atTerminal, {} };
    }

    // end point
    auto pe = pElement->GetLastPoint();
    if (samePoint(pe, pt))
    {
        success = true;
        atTerminal = 1;
        return { success, toDeleteOrigEdge, atTerminal, {} };
    }

    // ignore split point which is too close to end points
    //int minSplitLen = DATA_UNIT / 100;
    //double dist1 = ptToPtDistSimple(pt, ps);
    //if (dist1 < minSplitLen)
    //{
    //    return { success, toDeleteOrigEdge, {} };
    //}

    //double dist2 = ptToPtDistSimple(pt, pe);
    //if (dist2 < minSplitLen)
    //{
    //    return { success, toDeleteOrigEdge, {} };
    //}

    auto type = pElement->getElementType();

    if (type == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pElement);
        if (!pCircle)
        {
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        return adjustStartPoint(pCircle, pt);
    }

    if (type == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pElement);
        if (!pArc)
        {
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        if (samePoint(ps, pe))
        {
            if (adjustFullArcStart(pArc, pt))
            {
                success = true;
                toDeleteOrigEdge = false;
                auto p = std::make_tuple(success, toDeleteOrigEdge, atTerminal, newEdges);
                return p;
            }
        }

        if (samePoint(pt, ps))
        {
            success = true;
            atTerminal = 0;
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        if (samePoint(pt, pe))
        {
            success = true;
            atTerminal = 1;
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        std::vector<MxArcPtr> arcs = splitArc_ont_point(pArc, pt);

        success = true;
        toDeleteOrigEdge = true;
        for (auto arc : arcs)
        {
            newEdges.push_back(arc);
        }
        auto p = std::make_tuple(success, toDeleteOrigEdge, atTerminal, newEdges);
        return p;
    }

    if (type == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);
        if (!pPolyline)
        {
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        return adjustStartPoint(pPolyline, nodeId, pt);
    }

    if (type == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);
        if (!pEllipse)
        {
            return { success, toDeleteOrigEdge, atTerminal, {} };
        }

        return adjustStartPoint(pEllipse, pt);
    }

    return { success, toDeleteOrigEdge, atTerminal, newEdges };
}

std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(
    ElePolyPtr pPolyline, int nodeId, MxPoint& pt)
{
    int atTerminal = -1;
    //bool bClosed = isPolylineClosed(pPolyline);
    //int minDist = std::numeric_limits<int>::max();

    QVector<MxPoint> pts = pPolyline->GetPts();

#if 0
    int id = -1;
    for (int i = 0; i < pts.size() - 1; i++)
    {
        MxPoint p1 = pts[i];
        MxPoint p2 = pts[i + 1];

        if (!isPtBetweenSeg(pt, p1, p2))
        {
            continue;
        }

        MxPoint nearestPt; double dist;

        bool ok = calcNearestPtOnSeg(pt, p1, p2, nearestPt, dist);
        if (ok && dist < minDist)
        {
            minDist = dist;
            id = i;
        }
    }
#endif

    std::vector<ElePolyPtr> polylines = splitPolyline(pPolyline, pt, nodeId);

    bool success = false;
    bool toDeleteOrigEdge = false;
    if (!polylines.empty())
    {
        success = true;
        toDeleteOrigEdge = true;
    }

    std::vector<EleBasePtr> newEdges;
    for (auto edge : polylines)
    {
        newEdges.push_back(edge);
    }

    return { success, toDeleteOrigEdge, atTerminal, newEdges };
}

std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(
    MxCirclePtr pCircle, const MxPoint& pt)
{
    bool success = false;
    int atTerminal = -1;
    bool toDeleteOrigEdge = false;
    std::vector<EleBasePtr> newEdges;

    auto ps = pCircle->getStart();
    if (samePoint(ps, pt))
    {
        return { success, toDeleteOrigEdge, atTerminal, newEdges };
    }

    auto pc = pCircle->getCenter();
    auto pe = ps;
    auto r = pCircle->getRadius();
    bool ccw = pCircle->getCCW();

    MxArcPtr pArc1 = makeArc(pc, ps, pt, r, ccw);
    MxArcPtr pArc2 = makeArc(pc, pt, pe, r, ccw);
    newEdges.push_back(pArc1);
    newEdges.push_back(pArc2);

    pArc1->setLayer(pCircle->getLayer());
    pArc2->setLayer(pCircle->getLayer());

    freezeElement(pArc1);
    freezeElement(pArc2);

    success = true;
    toDeleteOrigEdge = true;

    return { success, toDeleteOrigEdge, atTerminal, newEdges };
}

std::tuple<bool, bool, int, std::vector<EleBasePtr>> GeoUtility::adjustStartPoint(
    ElementEllipse* pEllipse, const MxPoint& pt)
{
    bool success = false;
    int atTerminal = -1;
    bool toDeleteOrigEdge = false;
    std::vector<EleBasePtr> newEdges;

    size_t nArc = (size_t)pEllipse->getArcCount();
    if (nArc == 0)
    {
        return { success, toDeleteOrigEdge, atTerminal, newEdges };
    }

    int span = UNIT / 2;
    int x = pt.x();
    int y = pt.y();
    CRectEx ptRect;
    ptRect.Xmin = x - span;
    ptRect.Xmax = x + span;
    ptRect.Ymin = y - span;
    ptRect.Ymax = y + span;

    CRectEx tmpRect;
    std::vector<ElementBase*> relatedEdges;
    QList<ElementBase*> arcs = pEllipse->getArcList();

    for (auto pEdge : arcs)
    {
        auto rect = pEdge->CalcRect();
        if (rect.IntersectRect(ptRect, tmpRect))
        {
            relatedEdges.push_back(pEdge);
        }
    }

    int nearestEdgeIndex = -1;
    int nearestPolyPointIndex = -1;
    MxPoint nearestPt;
    bool ok = calcNearestPtOnElements(pt, relatedEdges, nearestEdgeIndex, nearestPolyPointIndex, nearestPt);
    if (!ok || nearestEdgeIndex < 0 || nearestEdgeIndex >= (int)relatedEdges.size())
    {
        return { success, toDeleteOrigEdge, atTerminal, newEdges };
    }
    auto nearestEle = relatedEdges.at((size_t)nearestEdgeIndex);

    pEllipse->m_start = nearestPt;

    int id = -1;
    for (size_t i = 0; i < nArc; i++)
    {
        auto pLocalEle = arcs.at((int)i);

        if (pLocalEle == nearestEle)
        {
            id = (int)i;
            break;
        }
    }

    std::vector<ElementBase*> vec;
    for (auto e : arcs)
    {
        vec.push_back(e);
    }

    auto maybeEles = splitElement(nearestEle, nearestPt, nearestPolyPointIndex);
    if (!maybeEles.has_value())
    {
        return { success, toDeleteOrigEdge, atTerminal, newEdges };
    }

    auto splitEles = maybeEles.value();

    if (splitEles.size() != 2)
    {
        return { success, toDeleteOrigEdge, atTerminal, newEdges };
    }

    std::rotate(vec.begin(), vec.begin() + id, vec.end());

    pEllipse->clearArcs();
    auto ele1 = vec[0];
    delete ele1;

    QList<ElementBase*> arcList;

    arcList.append(splitEles[1]);
    for (size_t i = 1; i < nArc; i++)
    {
        auto e = vec.at(i);
        arcList.append(e);
    }
    arcList.append(splitEles.at(0));

    pEllipse->setArcList(arcList);

    success = true;
    atTerminal = 0;

    return { success, toDeleteOrigEdge, atTerminal, newEdges };
}

bool GeoUtility::adjustCurveStartPoint(Curve* pCurve, int eleId, bool toDeleteOrigEdge, bool atTerminal,
    const MxPoint& pt, std::vector<EleBasePtr>& newEdges)
{
    //[[maybe_unused]] int uid = pCurve->getUid();

    auto eles = pCurve->GetEleList();
    int s = eles.size();

    if (toDeleteOrigEdge)
    {
        if (newEdges.size() != 2)
        {
            return false;
        }

        QList<EleBasePtr> newElements;

        newElements.append(newEdges[1]);

        for (int i = eleId + 1; i < s; i++)
        {
            if (auto pEle = eles.at(i))
            {
                newElements.push_back(pEle);
            }
        }

        for (int i = 0; i < eleId; i++)
        {
            if (auto pEle = eles.at(i))
            {
                newElements.push_back(pEle);
            }
        }

        pCurve->DeleteOneEle(eleId);

        newElements.append(newEdges[0]);
        pCurve->SetEleList(newElements);

        pCurve->releaseFastMoveList();

        return true;
    }

    // adjust start point to original end point for open curve
    if (atTerminal && !pCurve->IsClosed())
    {
        auto lp = pCurve->GetLastPoint();

        if (samePoint(pt, lp))
        {
            GeoUtility::reverseCurve(pCurve);
            return true;
        }
    }

    QList<EleBasePtr> newElements;

    for (int i = eleId; i < s; i++)
    {
        auto pEle = eles.at(i);
        newElements.push_back(pEle);
    }

    for (int i = 0; i < eleId; i++)
    {
        auto pEle = eles.at(i);
        newElements.push_back(pEle);
    }

    pCurve->SetEleList(newElements);

    pCurve->releaseFastMoveList();

    return true;
}

bool GeoUtility::adjustCurveStartPointOneShot(Curve* pCurve, int eleId, int nodeId, MxPoint pt)
{
    [[maybe_unused]] int uid = pCurve->getUid();

    auto status = adjustStartPoint(pCurve, eleId, nodeId, pt);
    bool success = std::get<0>(status);
    if (!success)
    {
        return false;
    }

    bool toDeleteOrigEdge1 = std::get<1>(status);
    bool atTerminal = std::get<2>(status);
    std::vector<EleBasePtr> newEdges = std::get<3>(status);

    return adjustCurveStartPoint(pCurve, eleId, toDeleteOrigEdge1, atTerminal, pt, newEdges);
}

bool GeoUtility::isCocentricSuccessiveArcs(std::vector<EleBasePtr>& arcs)
{
    size_t s = arcs.size();
    if (s == 0)
    {
        return false;
    }

    int tol = g_tol_10;
    for (size_t i = 0; i < s - 1; i++)
    {
        auto pEle1 = arcs.at(i);
        auto pEle2 = arcs.at(i + 1);

        auto pArc1 = dynamic_cast<EleArcPtr>(pEle1);
        if (!pArc1)
        {
            return false;
        }
        auto pArc2 = dynamic_cast<EleArcPtr>(pEle2);
        if (!pArc2)
        {
            return false;
        }

        auto pc1 = pArc1->getCenter();
        auto pc2 = pArc2->getCenter();
        if (!samePoint(pc1, pc2, tol))
        {
            return false;
        }

        auto pe1 = pArc1->getEnd();
        auto ps2 = pArc2->getStart();

        if (!samePoint(pe1, ps2, tol))
        {
            return false;
        }
    }

    return true;
}

double GeoUtility::degreeToRad(double angle)
{
    double angleInCCW = 360 - angle;
    double angleInMX = angleInCCW * degree2rad;
    return angleInMX;
}

bool GeoUtility::isOnEllipseArc(MxPoint pt, ElementEllipse* pEllipseArc, MxPoint& nearestPt, double tol)
{
    //double startAng = pEllipseArc->m_dAngleStart;
    //double endAng = pEllipseArc->m_dAngleEnd;

#if 0
    bool bFullEllipse = false;

    if (pEllipseArc->m_BaseArcList.!empty())
    {
        auto ps = pEllipseArc->GetFirstPoint();
        auto pe = pEllipseArc->GetLastPoint();
        if (GeoUtility::samePoint(ps, pe))
        {
            bFullEllipse = true;
        }
    }
    else
    {
        double tolAng = 1e-3;
        double deltaAng = abs(startAng - endAng);
        if (deltaAng < tolAng || abs(deltaAng - GEO_PI * 2) < tolAng)
        {
            bFullEllipse = true;
        }
    }

    if (bFullEllipse)
    {
        //auto pc = pEllipseArc->m_center;
        double w = pEllipseArc->m_ndw;
        double h = pEllipseArc->m_ndh;
        MxPoint pc{ (int)(pEllipseArc->m_x - w / 2), (int)(pEllipseArc->m_y + h / 2) };

        double a = std::max(w, h) / 2;
        double b = std::min(w, h) / 2;
        double c = sqrt(a * a - b * b);

        double rotateAng = pEllipseArc->m_dRotateAngle;
        if (h > w)
        {
            rotateAng += GEO_PI / 2;
        }
        MxPoint focus1 = extendPt(pc, rotateAng, c);
        MxPoint focus2 = mirror(focus1, pc);

        double dist1 = ptToPtDist(focus1, pt);
        double dist2 = ptToPtDist(focus2, pt);

        double dist = dist1 + dist2 - a * 2;
        if (dist < tol)
        {
            return true;
        }

        return false;
    }
#endif

    int x = pt.x();
    int y = pt.y();
    CRectEx ptRect;
    int span = static_cast<int>(tol);
    ptRect.Xmin = x - span;
    ptRect.Xmax = x + span;
    ptRect.Ymin = y - span;
    ptRect.Ymax = y + span;

    CRectEx tmpRect;
    QList<ElementBase*> arcs = pEllipseArc->getArcList();
    std::vector<ElementBase*> relatedEdges;

    for (auto pEdge : arcs)
    {
        auto rect = pEdge->CalcRect();
        if (rect.IntersectRect(ptRect, tmpRect))
        {
            relatedEdges.push_back(pEdge);
        }
    }

    if (relatedEdges.empty())
    {
        return false;
    }

    int nearestEdgeIndex;
    int nearestPolyPointIndex;
    bool ok = calcNearestPtOnElements(pt, relatedEdges, nearestEdgeIndex, nearestPolyPointIndex, nearestPt);
    return ok;
}

MxPoint GeoUtility::calcMidPt(ElementArc* pArc)
{
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    bool ccw = pArc->getCCW();

    return calcMidPt(ps, pe, pc, ccw);
}

MxPoint GeoUtility::calcMidPt(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw)
{
    MxPoint stringMidPt{ (ps.x() + pe.x()) / 2, (ps.y() + pe.y()) / 2 };

    MxPoint dir{ stringMidPt.x() - pc.x(), stringMidPt.y() - pc.y() };

    double dist = ptToPtDist(ps, pc);
    MxPoint ptOnArc1 = extendPt(pc, dir, -dist);
    MxPoint ptOnArc2 = mirror(ptOnArc1, pc);

    double dist1 = ptToPtDist(ptOnArc1, stringMidPt);
    double dist2 = ptToPtDist(ptOnArc2, stringMidPt);

    bool onLeft = ptOnLineLeft(dist1 > dist2 ? ptOnArc1 : ptOnArc2, ps, pe);

    return (ccw && onLeft) ? ptOnArc2 : ptOnArc1;
}

MxPoint GeoUtility::toMPoint(QPoint pt)
{
    return MxPoint(pt.x(), pt.y());
}

MxPoint GeoUtility::getRectCorner(const CRectEx& rect, int pos)
{
    MxPoint pt;

    if (1 == pos)
    {
        pt.setX(rect.Xmin);
        pt.setY(rect.Ymax);
    }
    else if (2 == pos)
    {
        pt.setX(rect.Xmin);
        pt.setY(rect.Ymin);
    }
    else if (3 == pos)
    {
        pt.setX(rect.Xmax);
        pt.setY(rect.Ymin);
    }
    else if (4 == pos)
    {
        pt.setX(rect.Xmax);
        pt.setY(rect.Ymax);
    }

    return pt;
}

double GeoUtility::calcPtToRectDist(MxPoint pt, const CRectEx& rect)
{
    int minX = rect.Xmin;
    int maxX = rect.Xmax;
    int minY = rect.Ymin;
    int maxY = rect.Ymax;

    int x = pt.x();
    int y = pt.y();

    if (x >= minX && x <= maxX)
    {
        double d1 = abs(y - minY);
        double d2 = abs(y - maxY);
        return std::min(d1, d2);
    }

    if (y >= minY && y <= maxY)
    {
        double d1 = abs(x - minX);
        double d2 = abs(x - maxX);
        return std::min(d1, d2);
    }

    MxPoint p1 = getRectCorner(rect, 1);
    MxPoint p2 = getRectCorner(rect, 2);
    MxPoint p3 = getRectCorner(rect, 3);
    MxPoint p4 = getRectCorner(rect, 4);

    double d1 = ptToPtDist(pt, p1);
    double d2 = ptToPtDist(pt, p2);
    double d3 = ptToPtDist(pt, p3);
    double d4 = ptToPtDist(pt, p4);

    std::vector<double> values = { d1, d2, d3, d4 };
    auto minMaxVal = std::minmax_element(begin(values), end(values));

    return *minMaxVal.first;
}
#endif

std::optional<std::pair<MxPoint, MxPoint>> GeoUtility::calcOuterTangentByClock(MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2)
{
    MxPoint p1;
    MxPoint p2;
    MxPoint q1;
    MxPoint q2;

    [[maybe_unused]] bool ok = calcTwoOuterTangent(c1, r1, c2, r2, p1, p2, q1, q2);

    bool bOnLeft = ptOnLineLeft(p1, c1, c2);

    if (bOnLeft && !ccw1)
    {
        return std::make_optional<std::pair<MxPoint, MxPoint>>(p1, p2);
    }

    if (bOnLeft && ccw1)
    {
        return std::make_optional<std::pair<MxPoint, MxPoint>>(q1, q2);
    }

    return std::nullopt;
}

// https://blog.csdn.net/sinat_32560085/article/details/106390974
std::optional<std::pair<MxPoint, MxPoint>> GeoUtility::calcInnerTangentByClock(MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2)
{
    double distPc2Pc = ptToPtDist(c1, c2);
    if (abs(distPc2Pc) < r1 + r2)
    {
        return std::nullopt;
    }

    double distPc1ToTwoInnerTangentIntersection = distPc2Pc * r1 / (r1 + r2);
    double alpha = acos(r1 / distPc1ToTwoInnerTangentIntersection);

    MxPoint pc1ToPc2Vec{ c2.x() - c1.x(),  c2.y() - c1.y() };

    GeoDoublePoint normalizedVec = normalize(pc1ToPc2Vec);
    GeoDoublePoint reversedNormalizedVec = reverseDir(normalizedVec);

    GeoDoublePoint rotatedVec1;
    GeoDoublePoint rotatedVec2;

    bool pt1OnPc2PcLeft = !ccw1;
    if (pt1OnPc2PcLeft)
    {
        rotatedVec1 = rotateCCW(normalizedVec, alpha);
        rotatedVec2 = rotateCCW(reversedNormalizedVec, alpha);
    }
    else
    {
        rotatedVec1 = rotateCW(normalizedVec, alpha);
        rotatedVec2 = rotateCW(reversedNormalizedVec, alpha);
    }

    MxPoint p1;
    MxPoint p2;

    p1.setX(c1.x() + rotatedVec1.x * r1);
    p1.setY(c1.y() + rotatedVec1.y * r1);
    p2.setX(c2.x() + rotatedVec2.x * r2);
    p2.setY(c2.y() + rotatedVec2.y * r2);

    return std::make_optional<std::pair<MxPoint, MxPoint>>(p1, p2);
}

bool GeoUtility::isShortMinorArc(ElementArc* pArc, int tol)
{
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();

    int psx = ps.x();
    int psy = ps.y();
    int pex = pe.x();
    int pey = pe.y();

    int deltaX = abs(psx - pex);
    int deltaY = abs(psy - pey);

    if (deltaX > tol || deltaY > tol)
    {
        return false;
    }

    auto pc = pArc->getCenter();

    int pcx = pc.x();
    int pcy = pc.y();

    int deltaX1 = psx - pcx;
    int deltaY1 = psy - pcy;
    int deltaX2 = pex - pcx;
    int deltaY2 = pey - pcy;

    bool ccw = pArc->getCCW();

    if (ccw)
    {
        // ps, pe in region 1
        if (deltaX1 >= 0 && deltaY1 >= 0 && deltaX2 >= 0 && deltaY2 >= 0)
        {
            return psx > pex;
        }

        // ps, pe in region 2
        if (deltaX1 <= 0 && deltaY1 >= 0 && deltaX2 <= 0 && deltaY2 >= 0)
        {
            return psx > pex;
        }

        // ps, pe in region 3
        if (deltaX1 <= 0 && deltaY1 <= 0 && deltaX2 <= 0 && deltaY2 <= 0)
        {
            return psx < pex;
        }

        // ps, pe in region 4
        if (deltaX1 >= 0 && deltaY1 <= 0 && deltaX2 >= 0 && deltaY2 <= 0)
        {
            return psx < pex;
        }

        // ps in region 1, pe in region 2
        if (deltaX1 >= 0 && deltaY1 >= 0 && deltaX2 <= 0 && deltaY2 >= 0)
        {
            return psx > pex;
        }

        // ps in region 2, pe in region 3
        if (deltaX1 <= 0 && deltaY1 >= 0 && deltaX2 <= 0 && deltaY2 <= 0)
        {
            return psy > pey;
        }

        // ps in region 3, pe in region 4
        if (deltaX1 <= 0 && deltaY1 <= 0 && deltaX2 >= 0 && deltaY2 <= 0)
        {
            return psx < pex;
        }

        // ps in region 4, pe in region 1
        if (deltaX1 >= 0 && deltaY1 <= 0 && deltaX2 >= 0 && deltaY2 >= 0)
        {
            return psy < pey;
        }
    }
    else
    {
        // ps, pe in region 1
        if (deltaX1 >= 0 && deltaY1 >= 0 && deltaX2 >= 0 && deltaY2 >= 0)
        {
            return psx < pex;
        }

        // ps, pe in region 2
        if (deltaX1 <= 0 && deltaY1 >= 0 && deltaX2 <= 0 && deltaY2 >= 0)
        {
            return psx < pex;
        }

        // ps, pe in region 3
        if (deltaX1 <= 0 && deltaY1 <= 0 && deltaX2 <= 0 && deltaY2 <= 0)
        {
            return psx > pex;
        }

        // ps, pe in region 4
        if (deltaX1 >= 0 && deltaY1 <= 0 && deltaX2 >= 0 && deltaY2 <= 0)
        {
            return psx > pex;
        }

        // ps in region 2, pe in region 1
        if (deltaX1 <= 0 && deltaY1 >= 0 && deltaX2 >= 0 && deltaY2 >= 0)
        {
            return psx < pex;
        }

        // ps in region 3, pe in region 2
        if (deltaX1 <= 0 && deltaY1 <= 0 && deltaX2 <= 0 && deltaY2 >= 0)
        {
            return psy < pey;
        }

        // ps in region 4, pe in region 3
        if (deltaX1 >= 0 && deltaY1 <= 0 && deltaX2 <= 0 && deltaY2 <= 0)
        {
            return psx > pex;
        }

        // ps in region 1, pe in region 4
        if (deltaX1 >= 0 && deltaY1 >= 0 && deltaX2 >= 0 && deltaY2 <= 0)
        {
            return psy > pey;
        }
    }

    return false;
}

