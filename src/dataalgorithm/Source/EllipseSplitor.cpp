#include "EllipseSplitor.h"

#include "DataBasic/BaseGeoUtil.h"
#include "GeoUtility.h"
#include "enhanced_logging.h"

#include <cmath>
#include <vector>
#define _USE_MATH_DEFINES
#include <limits>

#define USE_BISECTTOR_CALC_CO_TANGENT 1

double minAngleToSplit = 0.001 * degree2rad;

// 已经通过ccw表示旋转方向了，就不通过负角表示方向了。即theta >= 0
struct MxEllipseArc
{
    double a = 0;
    double b = 0;
    GeoDoublePoint center{};
    double theta1 = 0;
    double theta2 = 0;
    double rotateAngle = 0; // long axis to x axis in CCW;
    bool ccw = true;
};

// 调整角度，使得：顺时针是，起始角小于终止脚；逆时针时，起始角大于终止脚
static bool adjustArcAngles(MxArc& arc)
{
    if (arc.ccw && arc.theta1 > arc.theta2)
    {
        arc.theta1 -= M_PI * 2;
    }
    if (!arc.ccw && arc.theta1 < arc.theta2)
    {
        arc.theta2 -= M_PI * 2;
    }

    return true;
}

static MxArc makeMxArc(const GeoDoublePoint& ps, const GeoDoublePoint& pe, const GeoDoublePoint& pc, double r, bool ccw)
{
    MxArc arc;
    arc.r = r;
    arc.center = pc;
    arc.ccw = ccw;
    arc.theta1 = GeoUtility::calcPtToPtAngle(ps, pc);
    arc.theta2 = GeoUtility::calcPtToPtAngle(pe, pc);
    adjustArcAngles(arc);

    //arc.ps = ps;
    //arc.pe = pe;
    //arc.degree1 = arc.theta1 * rad2degree;
    //arc.degree2 = arc.theta2 * rad2degree;

    return arc;
}

// calc arc center by tangent and radius.
// 根据切点,切向量，半径计算圆心
GeoDoublePoint calcArcCenter(const GeoDoublePoint& p, const GeoDoublePoint& tangent, bool bCCW, double r)
{
    if (r <= 0)
    {
        LOG_WARNING("Invalid radius value: " << r);
    }

    auto unitTangent = GeoUtility::normalize(tangent);
    GeoDoublePoint rotatedVec;

    if (bCCW)
    {
        rotatedVec = GeoUtility::rotate90CCW(unitTangent);
    }
    else
    {
        rotatedVec = GeoUtility::rotate90CW(unitTangent);
    }

    GeoDoublePoint scaledVec{ rotatedVec.x * r, rotatedVec.y * r };
    return GeoDoublePoint{ p.x + scaledVec.x, p.y + scaledVec.y };
}

static double calcRadius1(double len, double alpha, double beta)
{
    return len / (4 * sin((3 * alpha - beta) / 4) * cos((alpha + beta) / 4));
}

static double calcRadius2(double len, double alpha, double beta)
{
    return len / (4 * sin((alpha - 3 * beta) / 4) * cos((alpha + beta) / 4));
}

//static MxPoint calcArcCenter1(const MxPoint& p1, const MxPoint& p2, double r1, double alpha)
//{
//    double x = r1 * sin(alpha);
//    double y = r1 * cos(alpha);
//    MxPoint p3{ p1.x() + (p2.x() - p1.x()), p1.y() };
//    double angle = GeoUtility::calcAngle(p3, p1, p2);
//
//    return MxPoint{ x, y };
//}

/*
*    a : dist of p1 to apex
*    d : dist of apex to mid of string
*    a^2 + r^2 = (r*cos(theta) + d)^2
*/
// 根据圆上两点ps， pe，ps处的切向量，以及圆的方向，求半径，圆心
static bool calcRadiusPCByArcBiSector(const GeoDoublePoint& ps, const GeoDoublePoint& pe, const GeoDoublePoint& psTangent, bool ccw, double& r, GeoDoublePoint& pc)
{
    GeoDoublePoint biSectorPt1;
    GeoDoublePoint biSectorPt2;
    GeoUtility::calcBiSectLine(ps, pe, biSectorPt1, biSectorPt2);
    //double d1 = GeoUtility::ptToPtDist(apex, ps);
    //double d2 = GeoUtility::ptToPtDist(apex, pe);

    GeoDoublePoint ptOnTangent1 = GeoUtility::extendPt(ps, psTangent, 10);
    GeoDoublePoint apex;
    GeoDoublePoint psLocal = ps;
    bool ok1 = GeoUtility::calcLinesInter(psLocal, ptOnTangent1, biSectorPt1, biSectorPt2, apex);

    double distP1ToApex = GeoUtility::ptToPtDist(ps, apex);
    GeoDoublePoint mid{ (ps.x + pe.x) / 2, (ps.y + pe.y) / 2 };
    double distMidToApex = GeoUtility::ptToPtDist(mid, apex);
    double distP1ToSplitPt = GeoUtility::ptToPtDist(ps, pe);

    double a = distP1ToApex;
    double d = distMidToApex;
    double l = distP1ToSplitPt;
    double root1;
    double root2;
    double A = d * d;
    double B = -a * l * d;
    double C = a * a * l * l / 4;
    bool ok = GeoUtility::rootOfQuadraticFormula(A, B, C, root1, root2);
    if (ok)
    {
        MxPoint dir;
        r = root1;
        pc = calcArcCenter(ps, psTangent, ccw, r);
        return true;
    }

    LOG_WARNING("Failed to find quadratic formula roots for arc bisector calculation");
    return false;
}

// 计算分割点(公切点）
// calc split point (co-tangent point)
static bool calcTangentPointByFormula(const GeoDoublePoint& p1, const GeoDoublePoint& p2, bool bCCW, double len, double alpha, double beta, GeoDoublePoint& point)
{
    double stringHigh = len / 2 * tan((abs(alpha) - abs(beta)) * 3 / 4);
    GeoDoublePoint stringMidPt{ (p1.x + p2.x) / 2, (p1.y + p2.y) / 2 };

    GeoDoublePoint midToP1{ p1.x - stringMidPt.x, p1.y - stringMidPt.y };

    GeoDoublePoint unitVec = GeoUtility::normalize(midToP1);
    GeoDoublePoint rotatedVec;
    if (bCCW)
    {
        rotatedVec = GeoUtility::rotate90CCW(unitVec);
    }
    else
    {
        rotatedVec = GeoUtility::rotate90CW(unitVec);
    }
    double a = atan(rotatedVec.y / rotatedVec.x);

    GeoDoublePoint midToApex{ rotatedVec.x * stringHigh, rotatedVec.y * stringHigh };

    point.x = stringMidPt.x + rotatedVec.x * stringHigh;
    point.y = stringMidPt.y + rotatedVec.y * stringHigh;

    return true;
}

static MxEllipseArc createMxEllipseArc(double a, double b, GeoDoublePoint center, double theta1, double theta2, double rotateAngle, bool ccw)
{
    return MxEllipseArc{ a, b, center, theta1, theta2, rotateAngle, ccw };
}

// 计算椭圆弧上的点
// calc point on ellipse
static MxPoint calcEllipsePoint(const MxEllipseArc& ellipseArc, double angle)
{
    double a = ellipseArc.a;
    double b = ellipseArc.b;
    auto& center = ellipseArc.center;
    double rotAng = ellipseArc.rotateAngle;
    double delta = angle - 2 * M_PI;
    if (delta > 0)
    {
        angle = delta;
    }
    double xOnEArc = a * cos(angle) * cos(rotAng) - b * sin(angle) * sin(rotAng) + center.x;
    double yOnEArc = a * cos(angle) * sin(rotAng) + b * sin(angle) * cos(rotAng) + center.y;

    return MxPoint{ (int)xOnEArc, (int)yOnEArc };
}

// aysint  = -bxcost + ab.
// 若向量逆时针旋转，新向量的坐标为：
// x' = x·cos(θ) - y·sin(θ)
// y' = x·sin(θ) + y·cos(θ)
static GeoDoublePoint calcEllipseTangent(const MxEllipseArc& ellipseArc, double angle)
{
    double a = ellipseArc.a;
    double b = ellipseArc.b;
    GeoDoublePoint oldTangentVec{ -a * sin(angle), b * cos(angle) };
    auto rotatedTangentVec = GeoUtility::rotateCCW(oldTangentVec, ellipseArc.rotateAngle);

    if (!ellipseArc.ccw)
    {
        rotatedTangentVec.x = -1 * rotatedTangentVec.x;
        rotatedTangentVec.y = -1 * rotatedTangentVec.y;
    }

    return rotatedTangentVec;
}

// https://blog.csdn.net/fangmin723/article/details/118595271
// calc intersection of line and ellipse
static bool lineEllipseInter(const MxEllipseArc& ellipseArc, const GeoDoublePoint& pt, const GeoDoublePoint& vec, GeoDoublePoint& pt1, GeoDoublePoint& pt2)
{
    double a = ellipseArc.a;
    double b = ellipseArc.b;
    double rotAng = ellipseArc.rotateAngle;

    // y = kx + m;
    // (x - x`)^2 / a^2 + (y - y`)^2 / b^2 = 1
    // (A + BK + CK2)x^2 + (BM + 2CKM−2Ax′−By′−2CKy′−BKx′)x + (CM2−2CMy′−BMx′ + Ax′2 + Bx′y′ + Cy′2−1) = 0
    // TODO k==0
    double k = vec.y / vec.x;
    double x0 = pt.x;
    double y0 = pt.y;
    double m = y0 - x0 * k;

    double pcx = ellipseArc.center.x;
    double pcy = ellipseArc.center.y;

    double cosV = cos(rotAng);
    double sinV = sin(rotAng);
    double sqrtCosV = cosV * cosV;
    double sqrtSinV = sinV * sinV;
    double sqrta = a * a;
    double sqrtb = b * b;
    double A0 = sqrtCosV / sqrta + sqrtSinV / sqrtb;
    double B0 = 2 * sinV * cosV * (1 / sqrta - 1 / sqrtb);
    double C0 = sqrtSinV / sqrta + sqrtCosV / sqrtb;

    // A * x^2 + B * x + C = 0
    double A = A0 + B0 * k + C0 * k * k;
    double B = B0 * m + 2 * C0 * k * m - 2 * A0 * pcx - B0 * pcy - 2 * C0 * k * pcy - B0 * k * pcx;
    double C = C0 * m * m - 2 * C0 * m * pcy - B0 * m * pcx + A0 * pcx * pcx + B0 * pcx * pcy + C0 * pcy * pcy - 1;

    double x1;
    double x2;
    bool ok = GeoUtility::rootOfQuadraticFormula(A, B, C, x1, x2);
    if (!ok)
    {
        LOG_WARNING("Line-ellipse intersection: no quadratic formula roots found");
        return false;
    }

    double y1 = k * x1 + m;
    double y2 = k * x2 + m;

    pt1.x = x1;
    pt1.y = y1;

    pt2.x = x2;
    pt2.y = y2;

    return true;
}

// 计算点与椭圆的距离，以X/Y值的差距计算
// calc dist of point to ellipse by y coordinate
static double distPtToEllipseByCoord(const MxEllipseArc& ellipseArc, GeoDoublePoint& point, bool byY = true)
{
    double theta = ellipseArc.rotateAngle;
    double cosV = cos(theta);
    double sinV = sin(theta);
    double sqrtSin = sinV * sinV;
    double sqrtCos = cosV * cosV;
    double x1 = point.x;
    double y1 = point.y;
    double x0 = ellipseArc.center.x;
    double y0 = ellipseArc.center.y;

    double a = ellipseArc.a;
    double b = ellipseArc.b;
    double sqrta = a * a;
    double sqrtb = b * b;

    double coordDelta = byY ? x1 - x0 : y1 - y0;
    double sqrtCoordDelta = coordDelta * coordDelta;

    double A = sqrtSin * sqrtb + sqrtCos * sqrta;
    double B = 2 * sinV * cosV * coordDelta * (sqrtb - sqrta);
    double C = (sqrtb * sqrtCos + sqrta * sqrtSin) * sqrtCoordDelta - sqrta * sqrtb;

    double discriminatant = B * B - 4 * A * C;
    if (discriminatant < 0)
    {
        return std::numeric_limits<double>::max();
    }

    double rootOfDiscriminatant = sqrt(discriminatant);
    double root1 = (-B + rootOfDiscriminatant) / (2 * A);
    double root2 = (-B - rootOfDiscriminatant) / (2 * A);

    double realCoord1 = root1 + (byY ? y0 : x0);
    double realCoord2 = root2 + (byY ? y0 : x0);
    double deltaCoord1 = abs(realCoord1 - (byY ? y1 : x1));
    double deltaCoord2 = abs(realCoord2 - (byY ? y1 : x1));

    double deltaCoord = std::min(deltaCoord1, deltaCoord2);

    return deltaCoord;
}

// 计算带方向的点与椭圆的距离
// calc dist of directed point to ellipse
static double distPtToEllipse(const MxEllipseArc& ellipseArc, GeoDoublePoint& point, GeoDoublePoint& vec)
{
    GeoDoublePoint interPt1;
    GeoDoublePoint interPt2;
    bool ok = lineEllipseInter(ellipseArc, point, vec, interPt1, interPt2);
    if (!ok)
    {
        return std::numeric_limits<double>::max();
    }

    double dist1 = GeoUtility::ptToPtDist(point, interPt1);
    double dist2 = GeoUtility::ptToPtDist(point, interPt2);
    double dist = std::min(dist1, dist2);

    return dist;
}

static double calcError(const MxEllipseArc& eArc, GeoDoublePoint& point, GeoDoublePoint& vec)
{
    double distX = distPtToEllipseByCoord(eArc, point);
    double distY = distPtToEllipseByCoord(eArc, point, false);
    double dist = std::min(distX, distY);

    double dist0 = distPtToEllipse(eArc, point, vec);
    dist = std::min(dist, dist0);

    return dist;
}

// 计算椭圆弧和圆弧之间的差距，以圆弧角平分线与两曲线各自的交点之间的距离作为差距
// calc dist bwtween ellipse arc and circle arc.
static double calcError(const MxEllipseArc& eArc, MxArc& arc)
{
    GeoDoublePoint midArcPt = GeoUtility::calcArcPoint(arc, (arc.theta1 + arc.theta2) / 2);

    double deltaAngle = (arc.theta2 - arc.theta1) / 2;
    double midArcAngle = arc.theta1 + deltaAngle;
    double cosV = cos(midArcAngle);
    double sinV = sin(midArcAngle);
    GeoDoublePoint vec{ cosV,sinV };

    return calcError(eArc, midArcPt, vec);
}

// 考虑旋转角
// ellipse rotation is considered.
static GeoDoublePoint calcPtOnEArc(const MxEllipseArc& ellipseArc, double angle)
{
    double a = ellipseArc.a;
    double b = ellipseArc.b;
    double cosV = cos(angle);
    double sinV = sin(angle);
    double pcx = ellipseArc.center.x;
    double pcy = ellipseArc.center.y;

    GeoDoublePoint oldPt{ a * cosV, b * sinV };
    GeoDoublePoint rotatedPt;
    //if (ellipseArc.ccw)
    //{
    //}
    //else
    //{
    //    rotatedPt = rotateCW(oldPt, ellipseArc.rotateAngle);
    //}
    rotatedPt = GeoUtility::rotateCCW(oldPt, ellipseArc.rotateAngle);

    GeoDoublePoint movedPt{ rotatedPt.x + pcx, rotatedPt.y + pcy };

    return movedPt;
}

static bool calcRadiusPCByAlphaBeta(const GeoDoublePoint& p1, const GeoDoublePoint& p2,
    const GeoDoublePoint& tangentVec1, const GeoDoublePoint& tangentVec2, double len, bool ccw,
    GeoDoublePoint& center1, GeoDoublePoint& center2, double& r1, double& r2)
{
    double alpha = 0;
    double beta = 0;
    GeoDoublePoint p1p2Vec{ p2.x - p1.x, p2.y - p1.y };
    GeoDoublePoint p2p1Vec{ p1.x - p2.x, p1.y - p2.y };

    alpha = GeoUtility::calcVecAngle(tangentVec1, p1p2Vec);
    beta = GeoUtility::calcVecAngle(tangentVec2, p2p1Vec);

    r1 = abs(calcRadius1(len, alpha, beta));
    r2 = abs(calcRadius2(len, alpha, beta));

    center1 = calcArcCenter(p1, tangentVec1, ccw, r1);
    center2 = calcArcCenter(p2, tangentVec2, ccw, r2);

    return true;
}

static bool calcTangengPoint(const MxEllipseArc& ellipseArc, const GeoDoublePoint& p1, const GeoDoublePoint& p2, GeoDoublePoint& tangentPoint)
{
#if USE_BISECTTOR_CALC_CO_TANGENT
    GeoDoublePoint interPt1;
    GeoDoublePoint interPt2;
    GeoDoublePoint stringMidPt{ (p1.x + p2.x) / 2, (p1.y + p2.y) / 2 };
    GeoDoublePoint midToP1{ p1.x - stringMidPt.x, p1.y - stringMidPt.y };
    GeoDoublePoint rotatedVec;
    if (ellipseArc.ccw)
    {
        rotatedVec = GeoUtility::rotate90CCW(midToP1);
    }
    else
    {
        rotatedVec = GeoUtility::rotate90CW(midToP1);
    }

    GeoDoublePoint geoVecP{ rotatedVec.x, rotatedVec.y };

    bool ok = lineEllipseInter(ellipseArc, stringMidPt, geoVecP, interPt1, interPt2);
    if (!ok)
    {
        return false;
    }

    double dist1 = GeoUtility::ptToPtDist(stringMidPt, interPt1);
    double dist2 = GeoUtility::ptToPtDist(stringMidPt, interPt2);

    tangentPoint = dist1 < dist2 ? interPt1 : interPt2;
#else
    calcTangentPointByFormula(p1, p2, ccw, len, alpha, beta, tangentPoint);
#endif

    return true;
}

static bool calcTwoTangentInter(const MxPoint& tp1, const MxPoint& tp2, const MxPoint& dir1, const MxPoint& dir2, MxPoint& interPt)
{
    MxPoint ptOnTangent1 = GeoUtility::extendPt(tp1, dir1, 10);
    MxPoint ptOnTangent2 = GeoUtility::extendPt(tp2, dir2, 10);

    MxPoint p1 = tp1;
    MxPoint p2 = tp2;

    bool ok = GeoUtility::calcLinesInter(p1, ptOnTangent1, p2, ptOnTangent2, interPt);
    return ok;
}

// 使用垂直平分线法，把椭圆圆弧拆分成双圆弧
// split ellipse curve into two arcs by bisector
static bool createBiArcByPerpendicularBisector(const MxEllipseArc& ellipseArc, MxArc& arc1, MxArc& arc2)
{
    double a = ellipseArc.a;
    double b = ellipseArc.b;
    double theta1 = ellipseArc.theta1;
    double theta2 = ellipseArc.theta2;
    double cosTheta1 = cos(theta1);
    double sinTheta1 = sin(theta1);
    double cosTheta2 = cos(theta2);
    double sinTheta2 = sin(theta2);
    double sinRotate = sin(ellipseArc.rotateAngle);
    double cosRotate = cos(ellipseArc.rotateAngle);
    double pcx = ellipseArc.center.x;
    double pcy = ellipseArc.center.y;

    // 1. 计算两个端点
    // calc two endpoints of the ellipse curve
    GeoDoublePoint p1 = calcPtOnEArc(ellipseArc, ellipseArc.theta1);
    GeoDoublePoint p2 = calcPtOnEArc(ellipseArc, ellipseArc.theta2);

    double len = GeoUtility::ptToPtDist(p1, p2);

    // 2. 计算两个端点处的切线向量
    // calc tangent direction for each end point
    bool ccw = ellipseArc.ccw;
    auto tangentVec1 = calcEllipseTangent(ellipseArc, theta1);
    auto tangentVec2 = calcEllipseTangent(ellipseArc, theta2);

    // 3. 计算分割点(公切点）
    // calc split point (co-tangent point)
    GeoDoublePoint p1p2Vec{ p2.x - p1.x, p2.y - p1.y };
    GeoDoublePoint p2p1Vec{ p1.x - p2.x, p1.y - p2.y };
    double alpha = GeoUtility::calcVecAngle(tangentVec1, p1p2Vec);
    double beta = GeoUtility::calcVecAngle(tangentVec2, p2p1Vec);

    GeoDoublePoint tangentPoint;
    //calcTangengPoint(ellipseArc, p1, p2, tangentPoint);
    calcTangentPointByFormula(p1, p2, ccw, len, alpha, beta, tangentPoint);
    //MxPoint apex;
    //bool ok0 = calcTwoTangentInter(p1, p2, tangentVec1, tangentVec2, apex);
    //GeoUtility::calcTriangleInnerCenter(apex, p1, p2, tangentPoint);

    // 5. 计算拆分后的两个圆弧的半径
    // calc radius of two arcs after split.
    double r1;
    double r2;
    GeoDoublePoint center1;
    GeoDoublePoint center2;
    if (1)
    {
        // 4. 计算弦切角（端点处的切线方向与弧的弦的夹角）
        // calc angle between tangent vector and string of the curve
        calcRadiusPCByAlphaBeta(p1, p2, tangentVec1, tangentVec2, len, ccw, center1, center2, r1, r2);
    }
    else
    {
        bool ok1 = calcRadiusPCByArcBiSector(p1, tangentPoint, tangentVec1, ccw, r1, center1);
        bool ok2 = calcRadiusPCByArcBiSector(p2, tangentPoint, tangentVec2, ccw, r2, center2);
        if (!ok1 || !ok2)
        {
            return false;
        }
    }

    arc1 = makeMxArc(p1, tangentPoint, center1, r1, ccw);
    arc2 = makeMxArc(tangentPoint, p2, center2, r2, ccw);

#if 0
    if (0)
    {
        double test = GeoUtility::calcAngle(center1, center2, tangentPoint);

        double d1_1 = GeoUtility::ptToPtDist(center1, p1);
        double d1_2 = GeoUtility::ptToPtDist(center1, tangentPoint);
        double d2_1 = GeoUtility::ptToPtDist(center2, p2);
        double d2_2 = GeoUtility::ptToPtDist(center2, tangentPoint);

        double deltaRadius1 = abs(d1_1 - d1_2);
        double deltaRadius2 = abs(d2_1 - d2_2);
        double ratio1 = deltaRadius1 / d1_1;
        double ratio2 = deltaRadius2 / d2_1;
        double deltaAngle1 = arc1.degree2 - arc1.degree1;
        double deltaAngle2 = arc2.degree2 - arc2.degree1;
    }
#endif

    return true;
}

//https://www.emathzone.com/tutorials/geometry/intersection-of-line-and-ellipse.html
// https://blog.csdn.net/fangmin723/article/details/118595271
//static bool ptToEllipseArcDist(MxEllipseArc& ellipseArc, MxPoint& pt, MxPoint& vec, double& dist)
//{
//	double zero = 1e-6;
//	return true;
//}

// 按指角度比例把椭圆弧分成两份
// split ellipse curve by angle ratio into two pieces
static void splitEllipseArcByRatio(const MxEllipseArc& ellipseArc, double splitRatio, MxEllipseArc& eArc1, MxEllipseArc& eArc2)
{
    double deltaAngle = (ellipseArc.theta2 - ellipseArc.theta1) * splitRatio;
    double midAngle = ellipseArc.theta1 + deltaAngle;

    eArc1 = ellipseArc;
    eArc1.theta2 = midAngle;

    eArc2 = ellipseArc;
    eArc2.theta1 = midAngle;
}

// 按指定角度把椭圆弧均分
// split ellipse curve by angle evenly
static void splitEllipseArcByPieceAngle(const MxEllipseArc& ellipseArc, double pieceAngle, std::vector<MxEllipseArc>& eArcs)
{
    // don't split since negative pieceAngle acts as a flag.
    if (pieceAngle <= 0)
    {
        eArcs.push_back(ellipseArc);
        return;
    }

    double currentAngle = ellipseArc.theta1;
    double endAngle = ellipseArc.theta2;

    //
    while ((ellipseArc.ccw && currentAngle < endAngle) || (!ellipseArc.ccw && currentAngle > endAngle))
    {
        MxEllipseArc eArc;
        eArc = ellipseArc;
        eArc.theta1 = currentAngle;

        bool ended = false;
        double testTheta2 = ellipseArc.ccw ? eArc.theta1 + pieceAngle : eArc.theta1 - pieceAngle;
        if ((ellipseArc.ccw && testTheta2 < endAngle) || (!ellipseArc.ccw && testTheta2 > endAngle))
        {
            eArc.theta2 = testTheta2;
        }
        else
        {
            eArc.theta2 = endAngle;
            ended = true;
        }

        currentAngle = testTheta2;
        eArcs.push_back(eArc);

        if (ended)
        {
            break;
        }
    }
}

// find the next turning angle for current angle
static double getNextTurningAngle(double theta, bool ccw)
{
    PtToPtRel pos = GeoUtility::getAnglePosition(theta);
    PtToPtRel turningPos = GeoUtility::getNextTurningPosition(pos, ccw);
    double turningAngle = GeoUtility::getAngleByTurningPosition(turningPos);

    return turningAngle;
}

// 按拐点拆分椭圆弧
// split ellipse curve by angle to long axis by pi/2, pi, pi*3/2
static void splitEllipseArcByTurningPoint(const MxEllipseArc& ellipseArc, std::vector<MxEllipseArc>& eArcs)
{
    eArcs.clear();
    std::vector<double> angles;

    double tol = 1e-6;
    bool ccw = ellipseArc.ccw;
    double theta1 = ellipseArc.theta1;
    double theta2 = ellipseArc.theta2;

    if ((abs(theta1) < tol && abs(theta2 - 2 * M_PI) < tol) || (abs(theta2) < tol && abs(theta1 - 2 * M_PI) < tol))
    {
        if (ccw)
        {
            angles.push_back(0);
            angles.push_back(M_PI / 2);
            angles.push_back(M_PI);
            angles.push_back(M_PI * 3 / 2);
            angles.push_back(2 * M_PI);
        }
        else
        {
            angles.push_back(2 * M_PI);
            angles.push_back(M_PI * 3 / 2);
            angles.push_back(M_PI);
            angles.push_back(M_PI / 2);
            angles.push_back(0);
        }
    }
    else
    {
        angles.push_back(theta1);

        double nextTurningAngle = theta1;
        while (nextTurningAngle < theta2)
        {
            nextTurningAngle = getNextTurningAngle(nextTurningAngle, ccw);
            if (nextTurningAngle > theta2)
            {
                continue;
            }
            if (abs(angles[angles.size() - 1] - nextTurningAngle) < tol)
            {
                continue;
            }

            angles.push_back(nextTurningAngle);
        }

        if (abs(angles[angles.size() - 1] - theta2) > tol)
        {
            angles.push_back(theta2);
        }
    }

    int count = angles.size();
    //double double_pi = M_PI * 2;
    for (int i = 0; i < count - 1; i++)
    {
        MxEllipseArc eArc = ellipseArc;

        eArc.theta1 = angles[i];
        eArc.theta2 = angles[i + 1];

        eArcs.push_back(eArc);
    }

    if (eArcs.size() == 0)
    {
        eArcs.push_back(ellipseArc);
    }

    return;
}

// 把短的椭圆弧转换成圆弧，两端点保持不变
// translate short ellipse curve to circle curve with same end points.
static MxArc eArcToSeg(const MxEllipseArc& eArc)
{
    MxArc arc;
    arc.r = -1;
    MxPoint ps = calcEllipsePoint(eArc, eArc.theta1);
    MxPoint pe = calcEllipsePoint(eArc, eArc.theta2);

    //???
    //arc.ps = ps;
    //arc.pe = pe;

    return arc;
}

static bool splitOnePieceEllipseArcToArcs(const MxEllipseArc& pieceEArc, double tol, std::vector<MxArc>& arcs)
{
    MxArc arc1;
    MxArc arc2;

    bool ok = createBiArcByPerpendicularBisector(pieceEArc, arc1, arc2);
    if (ok)
    {
        double error1 = calcError(pieceEArc, arc1);
        double error2 = calcError(pieceEArc, arc2);

        if (abs(error1) < tol && abs(error2) < tol)
        {
            arcs.push_back(arc1);
            arcs.push_back(arc2);
            return true;
        }
    }

    // 椭圆圆弧度数很小并且弦很短，不要再细分了
    // don't split any more since the ellipse arc is too short.
    double deltaAngle = abs((pieceEArc.theta2 - pieceEArc.theta1));
    if (deltaAngle < minAngleToSplit)
    {
        MxArc seg = eArcToSeg(pieceEArc);
        arcs.push_back(seg);
        return true;
    }

    // 上一次拆分后误差过大，所以把椭圆弧拆成两条，每条再按双圆弧法拆
    double splitRatio = 0.618;
    MxEllipseArc eArc1;
    MxEllipseArc eArc2;
    splitEllipseArcByRatio(pieceEArc, splitRatio, eArc1, eArc2);

    std::vector<MxArc> arcs1;
    std::vector<MxArc> arcs2;
    splitOnePieceEllipseArcToArcs(eArc1, tol, arcs1);
    arcs.insert(arcs.end(), arcs1.begin(), arcs1.end());
    splitOnePieceEllipseArcToArcs(eArc2, tol, arcs2);
    arcs.insert(arcs.end(), arcs2.begin(), arcs2.end());

    return true;
}

/*
*   ellipseArc    : ellipse curve to be split
*   anglePerPiece : split the ellipse into pieces by this angle
*   arcs          : circle arcs after split
*/
static bool splitEllipseArcToArcsInner(const MxEllipseArc& ellipseArc, double tol, double anglePerPiece, std::vector<MxArc>& arcs)
{
    // 先按拐点拆分椭圆弧
    std::vector<MxEllipseArc> byTurningPointEArcs;
    splitEllipseArcByTurningPoint(ellipseArc, byTurningPointEArcs);

    // 再按固定的角度拆分椭圆弧
    std::vector<MxEllipseArc> pieceEArcs;
    for (auto& byTurningPointEArc : byTurningPointEArcs)
    {
        //splitEllipseArcByPieceAngle(byTurningPointEArc, anglePerPiece, pieceEArcs);
        pieceEArcs.push_back(byTurningPointEArc);
    }

    // 把一小块椭圆弧以双圆弧法拆分
    for (auto& pieceEArc : pieceEArcs)
    {
        splitOnePieceEllipseArcToArcs(pieceEArc, tol, arcs);
    }

    return true;
}

// 对外的接口
bool splitEllipseArcToArcs(ElementEllipse* pEllipseArc, double tol, std::vector<ElementBase*>& edges)
{
    //MxPoint center = pEllipseArc->m_center;
    int x = (int)(pEllipseArc->m_x - pEllipseArc->m_ndw / 2);
    int y = (int)(pEllipseArc->m_y + pEllipseArc->m_ndh / 2);
    GeoDoublePoint center = { (double)x, (double)y };
    double theta1 = pEllipseArc->m_dAngleStart;
    double theta2 = pEllipseArc->m_dAngleEnd;
    //double rotAng = GeoUtility::degreeToRad(abs(theta1 - theta2));
    double rotAng = 0;
    bool ccw = pEllipseArc->m_bCCW;
    double dLongRadius = pEllipseArc->m_ndw / 2;
    double dShortRadius = pEllipseArc->m_ndh / 2;
    MxEllipseArc eArc{ dLongRadius, dShortRadius, center, theta1, theta2, rotAng , ccw };

    std::vector<MxArc> mxArcs;
    double anglePerPiece = M_PI / 8;
    bool ok = splitEllipseArcToArcsInner(eArc, tol, anglePerPiece, mxArcs);

    for (auto& mxArc : mxArcs)
    {
        if (mxArc.r > 0)
        {
            int r = mxArc.r;
            bool ccw = mxArc.ccw;
            auto dpc = mxArc.center;

            GeoDoublePoint dps = GeoUtility::extendPt(dpc, mxArc.theta1, r);
            GeoDoublePoint dpe = GeoUtility::extendPt(dpc, mxArc.theta2, r);

            MxPoint pc{ (int)dpc.x, (int)dpc.y };
            MxPoint ps{ (int)dps.x, (int)dps.y };
            MxPoint pe{ (int)dpe.x, (int)dpe.y };
            MxArcPtr pArc = GeoUtility::makeArc(pc, ps, pe, r, ccw);

            freezeElement(pArc);
            edges.push_back(pArc);
        }
        else
        {
            ElePolyPtr pPolyline = new ElementPolyline();
            MxPoint p1{ (int)mxArc.ps.x, (int)mxArc.ps.y };
            MxPoint p2{ (int)mxArc.pe.x, (int)mxArc.pe.y };
            pPolyline->AddPoint(p1);
            pPolyline->AddPoint(p2);

            freezeElement(pPolyline);
            edges.push_back(pPolyline);
        }
    }

    return ok;
}

static void testTotalDiff(const MxEllipseArc& ellipseArc, std::vector<MxArc>& arcs)
{
#if 0
    std::vector<MxArc> newArcs;

    double oldWidth = arcs[0].ps.x() - arcs[arcs.size() - 1].pe.x();
    double oldHeight = arcs[0].ps.y() - arcs[arcs.size() - 1].pe.y();

    MxPoint lastPt;
    for (int i = 0; i < (int)arcs.size(); i++)
    {
        auto& arc = arcs[i];
        auto newArc = arc;

        if (i == 0)
        {
            lastPt = arc.ps;
        }

        double deltaAngle = arc.theta2 - arc.theta1;
        MxPoint o1p1Vec{ lastPt.x() - arc.center.x(),  lastPt.y() - arc.center.y() };

        MxPoint rotatedVec = GeoUtility::rotateCCW(o1p1Vec, -deltaAngle);
        MxPoint p2{ arc.center.x() + rotatedVec.x(), arc.center.y() + rotatedVec.y() };
        lastPt = p2;

        double deltaX = p2.x() - arc.pe.x();
        double deltaY = p2.y() - arc.pe.y();

        newArc.pe = lastPt;
        newArcs.push_back(newArc);
    }

    double newWidth = newArcs[0].ps.x() - newArcs[newArcs.size() - 1].pe.x();
    double newHeight = newArcs[0].ps.y() - newArcs[newArcs.size() - 1].pe.y();

    double wDiff = newWidth - oldWidth;
    double hDiff = newHeight - oldHeight;
#endif
}

void EllipseSplitor::splitEllipseArc(ElementEllipse* pEllipseArc, double tol, std::vector<ElementBase*>& edges)
{
    if (!pEllipseArc)
    {
        LOG_ERROR("pEllipseArc is null");
        return;
    }

    LOG_INFO("Called with tolerance: " << tol);

    splitEllipseArcToArcs(pEllipseArc, tol, edges);

    LOG_INFO("Completed, generated " << edges.size() << " edges");
    return;
}