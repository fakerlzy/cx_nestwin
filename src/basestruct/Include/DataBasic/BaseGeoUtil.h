#ifndef BASE_GEO_UTIL_H
#define BASE_GEO_UTIL_H

#include "BaseStruct_global.h"

#include "DataBasic/CPiece.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementPolyline.h"
#include "DataBasic/CLineEx.h"
#include <DataBasic/ElementEllipse.h>
#include <DataBasic/CDraw.h>
#include <DataBasic/CRectEx.h>

#include <Meta/include/is_detected_impl.hpp>

#include <vector>
#include <optional>
#include <type_traits>
#include <utility>
#include <qlist.h>
#include <qpoint.h>
#include <qrect.h>
#include <qvector.h>
#include <iterator>
#include <map>
#include <set>

#if USE_CPP_LATEST
#include <numbers>
#define BASE_GEO_PI std::numbers::pi
#else
#define BASE_GEO_PI 3.14159265358979323846 // pi
#endif

static const double ZERO = 1e-9;
static const double SAME_COORDINATE = 2;
static double rad2degree = 1.0 / BASE_GEO_PI * 180;
static double degree2rad = 1.0 / 180 * BASE_GEO_PI;

using MxPoint = MPoint;

struct GeoDoublePoint
{
    double x;
    double y;
};

constexpr int g_base_tol = (int)(DATA_UNIT);
constexpr int g_base_tol_100 = (int)(DATA_UNIT * 0.1);
constexpr int g_base_tol_50 = (int)(DATA_UNIT * 0.05);
constexpr int g_base_tol_40 = (int)(DATA_UNIT * 0.04);
constexpr int g_base_tol_20 = (int)(DATA_UNIT * 0.02);
constexpr int g_base_tol_10 = (int)(DATA_UNIT * 0.01);
constexpr int g_base_tol_5 = (int)(DATA_UNIT * 0.005);
constexpr int g_base_tol_3 = (int)(DATA_UNIT * 0.003);
constexpr int g_base_tol_2 = (int)(DATA_UNIT * 0.002);
constexpr double g_base_tol_angle_zero = 1e-6;

/*
* relation of edge to edge
* 边与边的关系
*/
enum class EdgeRel
{
    EDGE_REL_COMMON_END_POINT,
    EDGE_REL_ON_EDGE,  // when end point is on the other edge and there is no more intersection
    EDGE_REL_INTERSECT_ONE,
    EDGE_REL_INTERSECT_TWO,
    EDGE_REL_INTERSECT_MANY,
    EDGE_REL_INTERSECT_TWO_AT_ENDPOINT,
    EDGE_REL_COINCIDENCE,
    EDGE_REL_DISJOINT
};

class BASESTRUCT_EXPORT BaseGeoUtil
{
public:
    static double crossProduct(GeoDoublePoint p1, GeoDoublePoint p2);

    static double ptToPtDist(const MxPoint& Q1, const MxPoint& Q2);

    static bool isBetween(double val, double val1, double val2);
    static bool isBetween(double x, double y, double x1, double y1, double x2, double y2);
    static bool samePoint(const MxPoint& p1, const MxPoint& p2, int tol = g_base_tol_20);
    static double calcPtToPtAngle(const MxPoint& p1, const MxPoint& p2);
    static double calcPtToPtAngle(int x1, int y1, int x2, int y2);
    static double calcAngleSpan(double startAngle, double endAngle, bool ccw, bool samePtAsFullCircle = false);
    static GeoDoublePoint rotate90CCW(const GeoDoublePoint& vec);
    static GeoDoublePoint rotate90CW(const  GeoDoublePoint& vec);
    static MxPoint rotateCCW(const MxPoint& vec, double angle);
    static MxPoint rotateCW(const MxPoint& vec, double angle);
    static GeoDoublePoint rotateCW(const GeoDoublePoint& vec, double angle);
    static GeoDoublePoint rotateCCW(const GeoDoublePoint& vec, double angle);
    static MxPoint rotateCW(const MxPoint& pt, int pcx, int pcy, double angle);
    static MxPoint rotateCCW(const MxPoint& pt, int pcx, int pcy, double angle);
    static MxPoint rotateCW(const MxPoint& pt, const MxPoint& center, double angle);
    static MxPoint rotateCCW(const MxPoint& pt, const MxPoint& center, double angle);
    static bool isPtOnSeg(const MxPoint& point, const MxPoint& p1, const MxPoint& p2);
    static bool isPtBetweenSeg(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2, int tol = 0);

    static void getCircleTurningPts(MxPoint pc, int r, std::vector<MxPoint>& pts);

    static bool calcNearestPtOnElements(MxPoint pt, std::vector<ElementBase*>& eles, int& nearestEdgeIndex, int& nearestPolyPointIndex, MxPoint& nearestPt);

    static bool isCircle(ElementBase* pEle);
    static bool isArc(ElementBase* pEle);

    static double adjustAngleInTwoPi(double angle);
    static int getXSign(double angle);
    static int getYSign(double angle);
    static std::vector<MPoint> circleToPoints(int pcx, int pcy, int r, double startAng, bool ccw, double anglePerStep = BASE_GEO_PI / 50);
    static bool isPtOnArcSimple(MxPoint pt, MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool bCCW);
    [[nodiscard]] static EdgeRel calcLineCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcLineCircleRel(MxPoint segPS, MxPoint segPE, ElementCircle* pCircle, MxPoint& interPt1, MxPoint& interPt2);
    static CRectEx CalcRect(const ElementArc* const pArc);
    static CRectEx CalcRect(MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool ccw);

    static GeoDoublePoint normalize(const MxPoint& tangent);
    static GeoDoublePoint normalize(const GeoDoublePoint vector);
    static GeoDoublePoint scale(const GeoDoublePoint vector, double s);

    static CRectEx CalcRectCCWR(MxPoint arcPS, MxPoint arcMidPt, MxPoint arcPE, MxPoint pc, int& r, bool& ccw);
    static bool calcCCWAndRadius(GeoDoublePoint ps, GeoDoublePoint pe, GeoDoublePoint mid, GeoDoublePoint pc, double& r);
    static bool calcArcMidPtAndR(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& midPt, int& r);
	static bool calcArcPCPM(MxPoint ps, MxPoint pe, bool ccw, int r, MxPoint& pc, MxPoint& pm);
    // sweepAngle: in rad. when > 0: ccw, when < 0: cw.
    static bool adjustPtByR(MxPoint pt, MxPoint pc, int r, MxPoint& newPt);

    static void rotateOldStyle(double rx0, double ry0, double dcx, double dcy, double angle, double& rx1, double& ry1);

    static MxPoint calcPtOnArc(int pcx, int pcy, int r, double angle);

    static bool calcNearestPtOnPolyline(MxPoint pt, ElementPolyline* pPolyline, int& nearestPolyPointIndex, MxPoint& nearestPt, double& dist);
    static bool NearestPtOnPolyline(MxPoint pt, QVector<MPoint> listPoint, int& nearestPolyPointIndex, MxPoint& nearestPt, double& dist);

    static bool calcNearestPtOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist);

    static bool isPolylineLoose(ElementBase* pEle);

    // input    :
    // pt: any point
    // ps, pe, pc, ccw: to represent the arc
    // (ps: point of start; pe: point of end; pc: point of center; ccw : counter clockwise; r: radius of arc)
    //
    // output   :
    // nearestPt: nearest point on arc from pt to arc.
    // dist     : dist from pt to nearest point.
    //
    // return   : whether nearest point is found.
    static bool calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& nearestPt, double& dist);

    // input    :
    // pt: any point
    // ps, pe, pc, r, ccw: to represent the arc
    // (ps: point of start; pe: point of end; pc: point of center; ccw : counter clockwise; r: radius of arc)
    //
    // output   :
    // nearestPt: nearest point on arc from pt to arc.
    // dist     : dist from pt to nearest point.
    //
    // return   : whether nearest point is found.
    static bool calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, MxPoint& nearestPt, double& dist);
    // check whethe the foot of pt is on the seg.
    static bool calcFootOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist);
    static bool calcFootOnLine(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& foot, double& dist);

    static bool generateRegularPolygon(MPoint center, MPoint vertex, int nEdge, std::vector<MPoint>& points);
    static bool extendApex(MxPoint p1, MxPoint p2, MxPoint p3, MxPoint& extPt, int extLen = 50);
    static MxPoint extendPt(const MxPoint& point, const MxPoint& dir, double len);
    static bool isOnEllipseArc(MxPoint pt, ElementEllipse* pEllipseArc, MxPoint& nearestPt, int& nearestSubArcId, double tol = g_base_tol_50);

    static std::vector<MPoint> toPoints(Curve* pCurve, int tol = g_base_tol_100);
    static std::vector<std::vector<MPoint> > toPoints(CPiece* pPiece, int tol = g_base_tol_100);
    static std::vector<std::vector<std::vector<MPoint>>> toPoints(CDraw* pDraw, int tol = g_base_tol_100);

    static double tolToArcSpan(double r, double tol);

    static std::vector<MPoint> arcToPointsByTol(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, int tol = g_base_tol_100);
    static std::vector<MPoint> arcToPointsByTol(int pcx, int pcy, int r, int psx, int psy, int pex, int pey, bool ccw, int tol = g_base_tol_100);
    static std::vector<MxPoint> arcToPointsStdByPiece(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw, int nPiece, bool samePtAsFullCircle);

	static std::vector<MxPoint> arcToPointsStdByTol(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
		double tolPtToArc = g_base_tol_100, bool samePtAsFullCircle = true);
	static std::vector<MxPoint> arcToPointsStdByTol(ElementArc* pArc, double tolPtToArc = g_base_tol_100, bool samePtAsFullCircle = true);

    static std::vector<MPoint> circleToPointsByTol(int pcx, int pcy, int r, int psx, int psy, bool ccw, int tol = g_base_tol_100);

    static bool calcLinesInter(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, const MxPoint& p4, MxPoint& pt);
    static bool calcBiSectLine(const MxPoint& P1, const MxPoint& P2, MxPoint& Q1, MxPoint& Q2);

    // anglePerStep : rad per step
    static QVector<MPoint> arcToPoints(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, double anglePerStep = BASE_GEO_PI / 50, bool samePtAsFullCircle = true, bool lessThanStepAngAsFullCircle = false);
    static QVector<MPoint> arcToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep = BASE_GEO_PI / 50, bool samePtAsFullCircle = true, bool lessThanStepAngAsFullCircle = false);
    static std::vector<MPoint> arcToPointsStd(int pcx, int pcy, int r, double startAng, double endAng, bool ccw, double anglePerStep = BASE_GEO_PI / 50, bool samePtAsFullCircle = true, bool lessThanStepAngAsFullCircle = false);
    static QVector<MPoint> circleToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep = BASE_GEO_PI / 50);

    static void setColorByTech(QColor& color, unsigned char techType);
    static MxPoint scaleByCenter(MxPoint pt, MxPoint center, double ratioX, double ratioY);
};

#endif // BASE_GEO_UTIL_H
