#ifndef GEOUTILITY_H
#define GEOUTILITY_H

#include "DataBasic/CPiece.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementPolyline.h"
#include "DataBasic/CLineEx.h"
#include "DataBasic/ElementEllipse.h"
#include "DataBasic/ElementText.h"
#include "DataBasic/BaseGeoUtil.h"
#include "DataAlgorithm_global.h"

#include "Meta/include/is_detected_impl.hpp"

#include <vector>
#include <deque>
#include <optional>
#include <algorithm>

constexpr int g_tol = static_cast<int>((DATA_UNIT));
constexpr int g_tol_100 = static_cast<int>((DATA_UNIT * 0.1));
constexpr int g_tol_50 = static_cast<int>((DATA_UNIT * 0.05));
constexpr int g_tol_40 = static_cast<int>((DATA_UNIT * 0.04));
constexpr int g_tol_20 = static_cast<int>((DATA_UNIT * 0.02));
constexpr int g_tol_10 = static_cast<int>((DATA_UNIT * 0.01));
constexpr int g_tol_5 = static_cast<int>((DATA_UNIT * 0.005));
constexpr int g_tol_3 = static_cast<int>((DATA_UNIT * 0.003));
constexpr int g_tol_2 = static_cast<int>((DATA_UNIT * 0.002));
constexpr double g_tol_angle_zero = 1e-6;

#if 1
/************************ test whether the class has function CalcRect() *****************/
template <typename T>
using has_calc_rect_t = decltype(std::declval<T&>().CalcRect());
template <typename T>
using has_calc_rect = is_detected<has_calc_rect_t, T>;

template <typename T, typename = void>
struct ptr_has_calc_rect : std::false_type {};

template <typename T>
struct ptr_has_calc_rect<T, std::void_t<decltype(std::declval<T>()->CalcRect())>> : std::true_type {};
/************************ test whether the class has function CalcRect() *****************/
#endif

#define GEO_PI 3.14159265358979323846 // pi

using MxPoint = MPoint;
using MxPoints = std::vector<MxPoint>;
using MxPointMatrix = std::vector<MxPoints>;

using EleBasePtr = ElementBase*;
using ElePolyPtr = ElementPolyline*;
using CLinePtr = CLineEx*;
using EleCirClePtr = ElementCircle*;

using DCurves = std::vector<Curve*>;
using MxDrawPtr = CDraw*;
using DShapes = std::vector<CDraw*>;

using DrawList = QList<CDraw*>;

using MxShape = Curve;
using MxShapePtr = Curve*;
using MxCurvePtr = Curve*;
using Shapes = std::vector<MxShape>;
using ShapePtrs = std::vector<MxShapePtr>;
using MxEdgePtr = ElementBase*;
using Edges = std::vector<ElementBase>;
using EdgePtrs = std::vector<ElementBase*>;
using EdgeMatrix = std::vector<std::vector<ElementBase>>;
using MxArcPtr = ElementArc*;
using EleArcPtr = ElementArc*;
using EleCirclePtr = ElementCircle*;
using EleEllipsePtr = ElementEllipse*;
using MxSegPtr = ElePolyPtr;
using EleSegPtr = ElePolyPtr;
using MxCirclePtr = ElementCircle*;
using MxArcPtrs = std::vector<ElementArc*>;
using MxSegPtrs = std::vector<ElePolyPtr>;
using MxCirclePtrs = std::vector<MxCirclePtr>;
using MxArcPtrMatrix = std::vector<MxArcPtrs>;
using MxSegPtrMatrix = std::vector<MxSegPtrs>;

using Rects = std::vector<CRectEx>;
using MxChain = std::vector<EleBasePtr>;
using MxEdge = ElementBase;
using MxEdges = std::vector<EleBasePtr>;
using MxPolylines = std::vector<ElePolyPtr>;

using MxChains = std::vector<MxChain>;
using MxComponent = std::vector<MxChain>;
using MxComponents = std::vector<MxComponent>;

using MxPoints = std::vector<MxPoint>;
using MxPtMatrix = std::vector<MxPoints>;

using constBasePtr = const ElementBase* const;
using constArcPtr = const ElementArc* const;
using constPolyPtr = const ElementPolyline* const;

using GPointNumType = int;

struct CurvePtInfo
{
    MxPoint pt{};
    int eleId = -1;
    int ptId = -1;
};

struct CurveDistInfo
{
    Curve* pCurve1 = nullptr;
    Curve* pCurve2 = nullptr;
    double dist = std::numeric_limits<int>::max();
    int eleId1 = -1;
    int eleId2 = -1;
    int subId1 = -1;
    int subId2 = -1;
    MxPoint pt1{};
    MxPoint pt2{};
};

struct PtToDrawDistInfo
{
    MPoint pt;
    CDraw* pDraw = nullptr;
    int pieceItemId = -1;
    int groupItemId = -1;
    int eleId = -1;
    int nodeId = -1;
    double dist;
    MPoint nearestPt;
};

struct PtToCurveDistInfo
{
    MPoint pt;
    CDraw* pDraw = nullptr;
    int eleId = -1;
    int nodeId = -1;
    double dist;
    MPoint nearestPt;
};

struct PtToEleDistInfo
{
    int nodeId = -1;
    double dist;
    MPoint nearestPt;
};

struct PtToPtInfo
{
    double dist = std::numeric_limits<int>::max();
    MxPoint p1{};
    MxPoint p2{};
};

struct EleInterInfo
{
    double dist = std::numeric_limits<int>::max();
    MxPoint p1{};
    MxPoint p2{};
    int subId1 = -1;
    int subId2 = -1;
};

enum SegRel
{
    SEG_REL_SAME,
    SEG_REL_REVERSE,
    SEG_REL_DIFFERENT,
};

struct MxArc
{
    double r;
    GeoDoublePoint center;
    double theta1;
    double theta2;
    bool ccw;

    // redundant
    GeoDoublePoint ps;
    GeoDoublePoint pe;
    double degree1;
    double degree2;
};

/*
* minimal box
* 包围盒
*/
struct MBBox
{
    double minX;
    double minY;
    double maxX;
    double maxY;
};

/*
* relation of box to box
* 包围盒与包围盒的关系
*/
enum MBBoxRel
{
    BOX_REL_DISJOINT,
    BOX_REL_INTER,
    BOX_REL_COVER,
    BOX_REL_WITHIN,
    BOX_REL_SAME,
};

/*
* relation of edge to edge
* 图形与图形的关系
*/
enum ShapeRel
{
    SHAPE_REL_DISJOINT,
    SHAPE_REL_COVER,
    SHAPE_REL_WITHIN,
    SHAPE_REL_INTER,
    SHAPE_REL_DISTANCE_RELATIVE,
};

/*
* relation of point to shape
* 点和图形的关系
*/
enum PointToShapeRel
{
    POINT_SHAPE_REL_IN,
    POINT_SHAPE_REL_OUT,
    POINT_SHAPE_REL_ON,
    POINT_SHAPE_REL_UNKNOWN,
};

enum AnglePos
{
    ANG_POS_REGION,
    ANG_POS_REGION_2,
    ANG_POS_REGION_3,
    ANG_POS_REGION_4,
    ANG_POS_RIGHT,
    ANG_POS_TOP,
    ANG_POS_LEFT,
    ANG_POS_BOT,
    ANG_POS_NONE,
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

/*
* relation of edge duplication
* 边与边重复的关系
*/
enum EdgeDuplicationRel
{
    DUP_REL_DIFFERENT,

    DUP_REL_SAME_SEG,
    DUP_REL_SAME_ARC,
    DUP_REL_SAME_POLY,
    DUP_REL_SAME_CIRCLE,

    DUP_REL_SEG1_IN_SEG2,
    DUP_REL_SEG2_IN_SEG1,

    DUP_REL_ARC_IN_CIRCLE,
    DUP_REL_CIRCLE_COVER_ARC,
    DUP_REL_ARC1_IN_CIRCLE2,
    DUP_REL_ARC2_IN_CIRCLE1,
};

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

enum MxLineDirType
{
    AXIS_X,
    AXIS_Y,
    AXIS_HORIZONTAL,
    AXIS_VERTICAL,
    AXIS_OTHER,
};

enum OrthogonalDir
{
    OR_DIR_LEFT_TO_RIGHT,
    OR_DIR_RIGHT_TO_LEFT,
    OR_DIR_TOP_TO_BOT,
    OR_DIR_BOT_TOP,
};

struct LineGeneral
{
    double A;
    double B;
    double C;
    // sqrt of (A^ +B^)
    double sqrtAB;
    // root of (A^ +B^)
    double rootAB;
    MxLineDirType dirType;
    MxPoint dir;
    MxPoint pt1;
    MxPoint pt2;
};

template <typename T>
std::vector<T> qListToStdVector(const QList<T>& qList)
{
    std::vector<T> stdVector;
    stdVector.reserve(qList.size());
    std::copy(qList.begin(), qList.end(), std::back_inserter(stdVector));
    return stdVector;
}

// 向左旋转 std::vector
template <typename T>
void leftRotate(std::vector<T>& vec, size_t d)
{
    if (vec.empty() || d == 0)
    {
        return;
    }
    d = d % vec.size(); // 处理 d 大于向量长度的情况
    std::rotate(vec.begin(), vec.begin() + d, vec.end());
}

static void freezeElement(EleBasePtr pElement)
{
    pElement->m_bFinished = true;
    pElement->m_cDrawStep = -1;
    pElement->setDirty(false);
}

namespace FilterUtils
{
    /**
    * FUNCTION: filter
    * USE: Filters a sequence of values in the given range [first, last)
    *   based on a predicate and returns its results
    * @param first: The first position of the sequence
    * @param last: The last position of the sequence
    * @param predicate: A function to test each element for a condition
    * @return: A collection that contains elements from the input
    *   sequence that satisfies the condition
    */
    template <typename InputIt, typename T = typename std::iterator_traits<InputIt>::value_type, typename Pred>
    std::vector<T> filter(InputIt first, InputIt last, const Pred& predicate)
    {
        std::vector<T> result;
        std::copy_if(first, last, std::back_inserter(result), predicate);
        return result;
    }

    std::vector<Curve*> getClosedShapes(std::vector<Curve*>& curves);
    std::vector<Curve*> getGroups(std::vector<Curve*>& curves);
    std::vector<Curve*> getIndependantShapes(std::vector<Curve*>& curves);
    std::vector<Curve*> getCircles(std::vector<Curve*>& curves);
    std::vector<Curve*> getArcs(std::vector<Curve*>& curves);
    std::vector<Curve*> getCirArcs(std::vector<Curve*>& curves);
    std::vector<Curve*> getCirSegs(std::vector<Curve*>& curves);
    std::vector<Curve*> getCirPolys(std::vector<Curve*>& curves);
}

class DATA_ALGORITHM_EXPORT GeoUtility
{
public:
    // 点乘
    static double dotProduct(const GeoDoublePoint& p1, const GeoDoublePoint& p2);
    static double dotProduct(const MxPoint& p1, const MxPoint& p2);
    static double dotProduct(int vec1X, int vec1Y, int vec2X, int vec2Y);
    // 叉乘
    static double crossProduct(MxPoint& vec1, MxPoint& vec2);
    static double crossProduct(MxPoint& pt1, MxPoint& pt2, MxPoint& pt3);
    static double crossProduct(int x1, int y1, int x2, int y2);

    // 点到点的距离
    static double ptToPtDist(const MxPoint& Q1, const MxPoint& Q2);
    static double ptToPtDist(const MxPoint& Q1, const MxPoint& Q2, int unit);
    static double ptToPtDist(const GeoDoublePoint& p1, const GeoDoublePoint& p2);

    // 点到点的粗略距离（只计算x方向差值和y方向差值之和）
    static double ptToPtDistSimple(const MxPoint& p1, const MxPoint& p2);

    // 数值val是否在范围val1, val2 之间
    static bool isBetween(double val, double val1, double val2);
    static bool isBetween(int val, int val1, int val2);
    // 数值val是否在范围(minVal, int maxVal)之间
    static bool isBetween(int val1, int val2, int minVal, int maxVal);
    // 是否数值x在范围（x1, x2) 之间, 并且数值y在范围（y1, y2) 之间
    static bool isBetween(double x, double y, double x1, double y1, double x2, double y2);
    static bool isBetween(int x, int y, int x1, int y1, int x2, int y2);

    // 两个范围是否有共同区域
    static bool hasCommon(int val11, int val12, int val21, int val22);
    static std::optional<std::pair<int, int>> calcCommon(int val11, int val12, int val21, int val22);

    // 是否是重合点
    static bool samePoint(const MxPoint& p1, const MxPoint& p2, int tol = g_tol_20);

    // 点p1相对于点p2，绕原点逆时针绕的角度. use original point as center, calc the sweep angle from p1 to p2
    static double calcPtToPtAngle(const MxPoint& p1, const MxPoint& p2);
    static double calcPtToPtAngle(const GeoDoublePoint& p1, const GeoDoublePoint& p2);

    // 计算两点相对于x轴的夹角. calc angle to positive x axis
    static double calcPtToPtAngle(int x1, int y1, int x2, int y2);
    // 计算两个角度相的夹角. calc angle to positive x axis
    // startAngle:起始角, endAngle:终止角, ccw:是否逆时针旋转, samePtAsFullCircle：相同的两点是否当成整圆
    static double calcAngleSpan(double startAngle, double endAngle, bool ccw, bool samePtAsFullCircle = false);
    static double calcSweepAngle(const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw);
    static double calcSweepAngle(const MxPoint& vec1, const MxPoint& vec2, bool ccw);

    // 把向量反向
    static MxPoint reverseDir(const MxPoint& dir);
    static GeoDoublePoint reverseDir(const GeoDoublePoint& dir);

    // 得到线段的方向
    static MxPoint getSegDir(MxSegPtr edge);
    // 得到直线的方向
    static MxPoint getEdgeDir(CLineEx& edge);
    // 得到pt1到pt2所形成的直线的方向. get direction of the seg from pt1 to pt2
    static MxPoint getDir(const MxPoint& pt1, const MxPoint& pt2);

    // 计算向量的长度.  cacl length of the vector
    static double vectorLen(const MxPoint& vec);
    static GeoDoublePoint getNormalOfSeg(MxPoint ps, MxPoint pe);

    // 得到元素在端点处的方向. start:在起点处，还是在终点处
    static std::optional<MxPoint> getEdgeDir(EleBasePtr pElement, bool start = true);
    // 得到元素在起点处的方向
    static std::optional<MxPoint> getEdgeStartDir(EleBasePtr pElement);
    // 得到元素在终点处的方向
    static std::optional<MxPoint> getEdgeEndDir(EleBasePtr pElement);

    // P1, P2和Q1, Q2所形成的两条线段，是否相交. 
    static bool arePointsCrossing(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);
    // point点到线段p1, p2的距离. 
    static double distPtToLine(const MxPoint& point, const MxPoint& p1, const MxPoint& p2);

    // 点point是否在线段p1, p2左边
    static bool ptOnLineLeft(const MxPoint& point, const MxPoint& p1, const MxPoint& p2);
    static bool ptOnLineLeft(int x, int y, int x1, int y1, int x2, int y2);
    // 点(x,y)是否在线段 (x1, y1), (x2, y2)右边
    static bool ptOnLineRight(int x, int y, int x1, int y1, int x2, int y2);

    // rotate vector counter clockwise by 90 degree
    static MxPoint rotate90CCW(const MxPoint& vec);
    // rotate vector clockwise by 90 degree
    static MxPoint rotate90CW(const MxPoint& vec);
    // rotate vector counter clockwise by 90 degree
    static GeoDoublePoint rotate90CCW(const GeoDoublePoint& vec);
    // rotate vector clockwise by 90 degree
    static GeoDoublePoint rotate90CW(const GeoDoublePoint& vec);
    // rotate vector counter clockwise by angle
    static MxPoint rotateCCW(const MxPoint& vec, double angle);
    // rotate vector clockwise by angle
    static MxPoint rotateCW(const MxPoint& vec, double angle);
    // rotate vector counter clockwise by angle
    static GeoDoublePoint rotateCCW(const GeoDoublePoint& vec, double angle);
    // rotate vector clockwise by angle
    static GeoDoublePoint rotateCW(const GeoDoublePoint& vec, double angle);
    // rotate vector around center (pcx, pcy) counter clockwise by angle
    static MxPoint rotateCCW(const MxPoint& pt, int pcx, int pcy, double angle);
    // rotate vector around center (pcx, pcy) clockwise by angle
    static MxPoint rotateCW(const MxPoint& pt, int pcx, int pcy, double angle);
    // rotate vector around center counter clockwise by angle
    static MxPoint rotateCCW(const MxPoint& pt, const MxPoint& center, double angle);
    // rotate vector around center clockwise by angle
    static MxPoint rotateCW(const MxPoint& pt, const MxPoint& center, double angle);
    // rotate vector around center counter clockwise by 90 degree
    static MxPoint rotatePt90CCW(const MxPoint& pt, const MxPoint& center);
    // rotate vector around center clockwise by 90 degree
    static MxPoint rotatePt90CW(const MxPoint& pt, const MxPoint& center);

    // 检查向量是否垂直. check whether vector 1 (p2, p1) and vector2 (p2, p3) are perpendicular
    static bool isVecsPerpendicular(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3);
    // 检查向量是否垂直. check whether vector vec1 and vector vec2 are perpendicular
    static bool isVecsPerpendicular(const MxPoint& vec1, const MxPoint& vec2);

    // 求以r为半径的圆，转换成多边形，误差在tol以内，每条边相对于圆心扫过的角度
    static double tolToArcSpan(double r, double tol);

    // 计算点pt相对于点center所处的角度. 圆的最右点处为零度，逆时针为正
    static double calcPtsAngle(const MxPoint& pt, const MxPoint& center);
    // 计算向量vec1相对于向量vec2所形成的角度. 圆的最右点处为零度，逆时针为正
    static double calcVecAngle(const MxPoint& vec1, const MxPoint& vec2);
    static double calcVecAngle(const GeoDoublePoint& vec1, const GeoDoublePoint& vec2);
    // 计算向量1 (vec1X, vec1Y)相对于向量2(vec2X, vec2Y)所形成的角度. 圆的最右点处为零度，逆时针为正
    static double calcVecAngle(int vec1X, int vec1Y, int vec2X, int vec2Y);
	// calc angle between p2p1 and p2p3
	// 计算p2, p1所形成的向量，与p2, p3所形成的向量之间的夹角
    static double calcAngle(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3);
	// p2p1,p2p3的夹角，考虑时钟方向。最终得到的角度只能为正
    static double calcAngle(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, bool ccw);
	// p2p1,p2p3的夹角。 得到的角度可以为正或负
    static double calcAngleSigned(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, bool ccw);

    // checkPt, p1, p2 : on arc.
    // return the point (p1 or p2) nearer to checkPt
    static MxPoint getNearPtOnArc(const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw, int r,
        const MxPoint& checkPt, const MxPoint& p1, const MxPoint& p2, bool extendStartPt,
        bool extendByCCW);

	// 计算角度所对应的位置（象限）
	// calc which region or axis current point belongs to
    static PtToPtRel getAnglePosition(double theta);
	// 计算位置（象限）所对应的角度
    static double getAngleByTurningPosition(PtToPtRel pos);
	// 计算下一个转折点位置（象限）
    static PtToPtRel getNextTurningPosition(PtToPtRel pos, bool ccw);

	// 得到反转后的图形关系
	// get the reversed shape relation
    static ShapeRel reverseShapeRel(ShapeRel rel);
	// 得到反转后的点和图形关系
    static PointToShapeRel reversePointToShapeRel(PointToShapeRel rel);

	// 计算P1，P2两点所形成的的直线的中垂线
	// calc bi sect line of line p1 p2.
    static bool calcBiSectLine(const MxPoint& P1, const MxPoint& P2, MxPoint& Q1, MxPoint& Q2);
    static bool calcBiSectLine(const GeoDoublePoint& P1, const GeoDoublePoint& P2, GeoDoublePoint& Q1,
        GeoDoublePoint& Q2);

	// 计算二次方程的根
    static bool rootOfQuadraticFormula(double A, double B, double C, double& root1, double& root2);

	// 计算圆弧上的点
	// calc point on arc
    static GeoDoublePoint calcArcPoint(MxArc& arc, double angle);

	// 判断两条平行线在第一条的终点处的长度差距
    static double parallelSegExtrudeDiffer(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);

	// 判断两个向量是否同向
    static bool sameDir(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);

	// 判断点是否在边的端点处
	// check whether pt is at the end of the edge considering offset.
    static bool isPtAtEdgeEndPoint(MxPoint& p, CLineEx* pEdge, MxPoint& offset);

	// 判断点是否在直线上
	// check whether point in on the line.
    static bool isPtOnLine(MxPoint& p, CLineEx* pSeg);
    static bool isPtOnLine(MxPoint& p, const MxPoint& p1, const MxPoint& p2);
	// 判断点是否在线段上
	// check whether point in on the segment.
    static bool isPtOnSeg(MxPoint& p, CLineEx* pSeg, MxPoint& offset);
    static bool isPtOnSeg(const MxPoint& point, const MxPoint& p1, const MxPoint& p2);
	// 判断点是否在多段线上
    static bool isPtOnPolyline(MxPoint& pt, ElePolyPtr pPolyline);
    static bool isPtOnSegByX(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2);
    static bool isPtOnSegByY(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2);
    static bool isPtOnEdgeEnd(MxPoint& pt, MxPoint& ps, MxPoint& pe);
    // check whether pt on the arc by region
    static bool isPtOnArcSimple(MxPoint& pt, constArcPtr pArc);
    static bool isPtOnArcSimple(const MxPoint& pt, const MxPoint& arcPS, const MxPoint& arcPE,
        const MxPoint& pc, double r, bool bCCW);
    // check whether pt on the circle
    static bool isPtOnCircle(MxPoint pt, ElementCircle* pCircle, double tol = g_tol);

    // 点是否在线段所形成的的包围盒之间
    static bool isPtBetweenSeg(const MxPoint& pt, const MxPoint& p1, const MxPoint& p2, int tol = 0);

	// 判断线段P1P2, Q1Q2是否在水平或竖直方向上有重合区域
    static bool isOverlapOrthogonally(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);
	// 判断线段P1P2, Q1Q2是否在竖直方向上有重合区域
    static bool isOverlapVertically(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);
	// 判断线段P1P2, Q1Q2是否在水平方向上有重合区域
    static bool isOverlapHorizontally(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);
	// 判断线段P1P2, Q1Q2是否有重合区域
    static bool isOverlap(const MxPoint& P1, const MxPoint& P2, const MxPoint& Q1, const MxPoint& Q2);

    // 线段p1, p2是否竖直
    static bool isVertical(const MxPoint& p1, const MxPoint& p2, double tol = g_tol_2);
    // 线段p1, p2是否水平
    static bool isHorizontal(const MxPoint& p1, const MxPoint& p2, double tol = g_tol_2);
    // 线段是否竖直
    static bool isVertical(ElePolyPtr pPolyline, double tol = g_tol_2);
    // 线段是否水平
    static bool isHorizontal(ElePolyPtr pPolyline, double tol = g_tol_2);
    // 线段p1, p2是否水平或竖直
    static bool isOrthogonal(const MxPoint& p1, const MxPoint& p2, double tol = g_tol_2);

    // 线段是否竖直
    static bool isVertical(CLineEx* pEdge, int tol = g_tol_2);
    // 线段是否水平
    static bool isHorizontal(CLineEx* pEdge, int tol = g_tol_2);
    // 线段是否水平或竖直
    static bool isOrthogonal(CLineEx* pEdge, int tol = g_tol_2);

    // circle1是否完全在circle2上方(y方向无重合）
    static bool isOnTop(MxArcPtr circle1, MxArcPtr circle2);
    static bool isOnBot(MxArcPtr circle1, MxArcPtr circle2);
    static bool isOnLeft(MxArcPtr circle1, MxArcPtr circle2);
    static bool isOnRight(MxArcPtr circle1, MxArcPtr circle2);

    // 点pt是否是circle最上点
    static bool isTopPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);
	// 点pt是否是circle最低点
    static bool isBotPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);
	// 点pt是否是circle最左点
    static bool isLeftPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);
	// 点pt是否是circle最右点
    static bool isRightPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);
	// 点pt是否是circle竖直方向转向点（最上点或最下点）
    static bool isVerticalTurningPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);
	// 点pt是否是circle水平方向转向点（最左点或最右点）
    static bool isHorizontalTurningPt(MxArcPtr circle, const MxPoint& pt, double tol = g_tol_2);

    // 得到圆的拐点（最上，最下，最左，最右）
    static MxPoint getCircleTurningPt(MxArcPtr circle, CirclePos pos);
    static MxPoint getCircleTurningPt(MxPoint pc, int r, CirclePos pos);
    static void getCircleTurningPts(MxArcPtr circle, std::vector<MxPoint>& pts);
    static void getCircleTurningPts(MxPoint pc, int r, std::vector<MxPoint>& pts);

    // 求圆在pt处的切向量（pt不一定在圆上）
    static MxSegPtr calcTangent(MxArcPtr circle, const MxPoint& pt);
    // 求圆在pt处的切向量（pt在圆上）
    static MxPoint calcTangent(const MxPoint& pc, const MxPoint& ptOnArc, bool ccw);

    // 求两点的中点
    static MxPoint midPt(const MxPoint& pt1, const MxPoint& pt2);

    // 已知圆上一点，此处的切向量，圆的方向，半径圆心，求圆心
    static bool calcCenterByTangent(const MxPoint& ptOnArc, const MxPoint& tangent, bool ccw, double r,
        MxPoint& center);

    // 求两圆的两条外切线
    static bool calcTwoOuterTangent(MxArcPtr circle1, MxArcPtr circle2, MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2);
    static bool calcTwoOuterTangent(MxPoint c1, int r1, MxPoint c2, int r2,
        MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2);

    // 求两圆的外切线。其中圆1的方向已给定
    static std::optional<std::pair<MxPoint, MxPoint>> calcOuterTangentByClock(MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2);
    // 求两圆的内切线。其中圆1的方向已给定
    static std::optional<std::pair<MxPoint, MxPoint>> calcInnerTangentByClock(MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2);

    // tangent seg dir should be the same with the dir of the circle
    static bool calcValidOuterTangent(MxPoint ptOnArc1, MxPoint c1, int r1, bool ccw1, MxPoint c2, int r2,
        MxPoint tangentPt1, MxPoint tangentPt2);

    // calc outter cotanget line of two circles
    static bool calcOuterTangent(MxArcPtr circle1, MxArcPtr circle2, MxPoint& p1, MxPoint& p2);
    // calc inner cotanget line of two circles
    static bool calcInnerTangent(MxArcPtr circle1, MxArcPtr circle2, bool pt1OnPc2PcLeft, MxPoint& p1, MxPoint& p2);
    // calc outer tanget circle of circle at specific point
    static std::optional<MxArcPtr> calcOuterTangentCircle(MxArcPtr circle, const MxPoint& ptOnArc, const MxPoint& dir, double r);
    // calc inner tanget circle of circle at specific point
    static std::optional<MxArcPtr> calcInnerTangentCircle(MxArcPtr circle, const MxPoint& ptOnArc, const MxPoint& dir, double r);

    static bool locateCircle2CutPoint(MxArcPtr circle2, MxArcPtr circle3, bool bCircle3Valid,
        MxSegPtr circle1TangentSeg, MxPoint& cutPt);

    static bool getLineEnds(MxSegPtr pLine, MxPoint& ps, MxPoint& pe);
    static MxPoint getLinePs(CLineEx* pLine);
    static MxPoint getLinePe(CLineEx* pLine);

    static bool isStrictInclude(CRectEx& box1, CRectEx& box2);
    static bool isTouchOneEdge(CRectEx& box1, CRectEx& box2);

    static SegRel sameSeg(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22);

    static MBBoxRel calcBoxRel(MBBox& box1, MBBox& box2);

    static MxArcPtr calcQuarterArc(const MxPoint& ps, const MxPoint& pe, double r, bool ccw, bool atFront);
    static MxArcPtr calcQuarterArcAtFront(const MxPoint& ps, const MxPoint& pe, double r, bool ccw);

    static double sqrtDistPtToPt(const MxPoint& p1, const MxPoint& p2);

    static bool adjustCirclePsAndClock(MxArcPtr circle, const MxPoint& tp1, const MxPoint& tp2);
    static bool adjustCirclePsAndClock(MxArcPtr circle, const MxPoint& pt, bool ccw);
    static bool adjustClock(MxArcPtr circle, const MxPoint& p1, const MxPoint& p2);

    static bool calcArcByTangents(const MxPoint& pt1, const MxPoint& pt2, const GeoDoublePoint& dir1,
        const GeoDoublePoint& dir2, MxArcPtr* edge);

    // 点pt到直线pt1, pt2的距离
    static double ptToLineDist(const MxPoint& pt, const MxPoint& pt1, const MxPoint& pt2);
    static double ptToLineDist(const MxPoint& pt, const LineGeneral& line);
    // 点pt到两点的距离。 std::pair<double, MxPoint> : 距离，两点当中距离最近的点
    static std::pair<double, MxPoint> ptToSegDist(const MxPoint& pt, const MxPoint& pt1, const MxPoint& pt2);
    // 两点pt1,pt2到一组点的距离。std::tuple<double, int, int, MxPoint> : 距离，是到pt1还是pt2， 点列中距离最近的点的序号，点列中距离最近的点
    // dist, id of two points, id of pt in polyline, nearest point
    static std::tuple<double, int, int, MxPoint> twoPtsToPointsDist(const MxPoint& pt1, const MxPoint& pt2, const std::vector<MxPoint>& pts);
    static std::tuple<double, int, int, MxPoint> twoPtsToPointsDist(const MxPoint& pt1, const MxPoint& pt2, const QVector<MxPoint>& pts);
    // 点pt到弧的距离
    static std::pair<double, MxPoint> ptToArcDist(const MxPoint& pt, const MxPoint& ps, const MxPoint& pe,
        const MxPoint& pc, bool ccw, int r);
    // 点pt到圆的距离
    static std::pair<double, MxPoint> ptToCircleDist(const MxPoint& pt, const MxPoint& pc, int r);

    // 点是否在圆弧扫过的范围内
    static bool isPtInArcRange(const MxPoint& pt, const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw,
        int r);

    static LineGeneral twoPtsToLine(const MxPoint& pt1, const MxPoint& pt2);

    // 生成一条线段
    static ElementPolyline* makeSeg(const MxPoint& p1, const MxPoint& p2);
    static ElementPolyline* makeSeg(int x1, int y1, int x2, int y2);
    // 生成一条多段线
    static ElementPolyline* makePolyline(std::vector<MxPoint>& pointList);
    // 生成一条圆弧
    static MxArcPtr makeArc(MxPoint pc, MxPoint ps, MxPoint pe, double r, bool ccw);
    // 生成一条圆弧,并计算离散点
    static MxArcPtr makeArcAndCalcPts(MxPoint pc, MxPoint ps, MxPoint pe, double r, bool ccw);
    // 生成一条圆弧,并计算离散点
    static MxArcPtr makeArcAndCalcPtsBySpan(MxPoint pc, MxPoint ps, MxPoint pe, double r, bool ccw,
        double anglePerStep = GEO_PI / 50);
    // 生成一条圆弧,并计算离散点。nPiece : 分成多少个离散点
    static MxArcPtr makeArcAndCalcPtsByPiece(MxPoint pc, MxPoint ps, MxPoint pe, double r, bool ccw, int nPiece);

    // 生成一个ElementArc
    static MxArcPtr makeCircle(const MxPoint& pc, const MxPoint& ps, double r, bool ccw);

    // 取元素的终点
    static MxPoint getEdgeLastPt(EleBasePtr pElement);
    // 取元素的起点
    static MxPoint getEdgeFirstPt(EleBasePtr pElement);
    // 取元素的端点. bFirst：取起点还是终点
    static MxPoint getEdgeEndPt(EleBasePtr pElement, bool bFirst);

    // 抽取所有的Curve. extract all the curves from the list
    static DCurves explode(DrawList& drawList);

    // 抽取所有的Curve. extract all the curves from the list
    template <typename T>
    static DCurves explode(std::vector<T*>& drawList)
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

    // 抽取所有的Curve. extract all the curves from the shape
    static DCurves explode(CDraw* pDraw);
    static void explodeToMap(std::vector<CDraw*>& shapeVec, std::map<CDraw*, CDraw*>& edgeToShapeMap,
        std::map<CDraw*, std::vector<Curve*>>& shapeToEdgesMap);

    // 取得图形的第一条曲线
    static Curve* firstEdge(CDraw* pDraw);

    // startAng, endAng : in radian; angle > 0 when it is counter-clock-wise.
    static std::vector<MxPoint> arcToPointsByTol(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
        int tol = g_tol_100);
    static std::vector<MxPoint> circleToPointsByTol(int pcx, int pcy, int r, double startAng, bool ccw,
        int tol = g_tol_100);
    static std::vector<MxPoint> arcToPointsByTol(int pcx, int pcy, int r, int psx, int psy, int pex, int pey, bool ccw,
        int tol = g_tol_100);
    static std::vector<MxPoint> circleToPointsByTol(int pcx, int pcy, int r, int psx, int psy, bool ccw,
        int tol = g_tol_100);

    // 弧打散成点列.  tolPtToArc:点距离圆的最大误差
    // anglePerStep : rad per step
    static std::vector<MxPoint> arcToPointsStdByTol(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
        double tolPtToArc, bool samePtAsFullCircle = true);

    static std::vector<MxPoint> arcToPointsStdByTol(ElementArc* pArc, double tolPtToArc = g_tol_100, bool samePtAsFullCircle = true);

    static std::vector<MxPoint> arcToPointsStdByPiece(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw, int nPiece,
        bool samePtAsFullCircle = true);
    static std::vector<MxPoint> arcToPointsStdBySpan(MxPoint pc, int r, MxPoint ps, MxPoint pe, bool ccw,
        double anglePerStep = GEO_PI / 50, bool samePtAsFullCircle = true);
    static std::vector<MxPoint> arcToPointsStd(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
        double anglePerStep = GEO_PI / 50, bool samePtAsFullCircle = true);

    static std::vector<MxPoint> circleToPointsStd(int pcx, int pcy, int r, double startAng, bool ccw,
        double anglePerStep = GEO_PI / 50);
    static QVector<MxPoint> arcToPoints(int pcx, int pcy, int r, double startAng, double endAng, bool ccw,
        double anglePerStep = GEO_PI / 50, bool samePtAsFullCircle = true);
    static QVector<MxPoint> arcToPoints(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, double anglePerStep = GEO_PI / 50,
        bool samePtAsFullCircle = true);
    static QVector<MxPoint> circleToPoints(MxPoint ps, MxPoint pc, bool ccw, double anglePerStep = GEO_PI / 50);

    // 弧内部生成离散点
    static void setArcPts(MxArcPtr arc);

    // 调整角度，使其在0~2Pi之间
    static double adjustAngleInTwoPi(double angle);
	// 该角度的点相对于原点，x值是否大于零
    static int getXSign(double angle);
	// 该角度的点相对于原点，y值是否大于零
    static int getYSign(double angle);

    // 交换线段的两个端点
    static bool exchangeSegEnds(MxEdgePtr pEdge);

    static double adjustAngleByVec(double angle, int vecX, int vecY);

    // 求曲线的终点
    static bool getLastPt(CDraw* curve, MxPoint& lastPt);

    // 平移线段
    static bool offsetSeg(MxPoint ps, MxPoint pe, int offset, bool onLeft, MxPoint& p1, MxPoint& p2);

    // 点是否在圆上
    static bool isPtInCircle(const MxPoint& pt, MxCirclePtr pCircle);
    static bool isPtInCircle(const MxPoint& pt, MxArcPtr pCircle);
    static bool isPtInCircle(const MxPoint& pt, const MxPoint& pc, int r);

    // 是否是线段
    static bool isSeg(EleBasePtr pEle, MxPoint& p1, MxPoint& p2);
    static bool isSeg(EleBasePtr pEle);
    // 是否是多段线(点大于两个）
    static bool isPolyline(EleBasePtr pEle);
    // 是否是多段线（点大于等于两个）
    static bool isPolylineLoose(EleBasePtr pEle);
    // 是否是圆(圆，360度圆弧，或多条首尾相接的同心圆）
    static bool isCircle(Curve* pCurve);
    static bool isFuzzyCircle(Curve* pCurve);
    static bool isOneEdgeCircle(Curve* pCurve);
    // 是否是圆
    static bool isCircle(EleBasePtr pEle);
    // 是否是圆(圆，360度圆弧）
    static bool isCircleByShape(EleBasePtr pEle);
    // 是否是弧
    static bool isArc(EleBasePtr pEle);

    // 判断元素是线段，圆弧，还是圆
    static void getEdgeType(EleBasePtr pEle, bool& bSeg, bool& bArc, bool& bCircle);
    static void getEdgeType(EleBasePtr pEle, bool& bSeg, bool& bArc, bool& bCircle, MxPoint& start, MxPoint& end,
        MxPoint& pc, int& r, bool& ccw);

	// 计算点pt相对于点pc所处的位置（象限）
	// calc which region it is for pt, considering pc as origin.
    static PtToPtRel calcRegion(const MxPoint& pt, const MxPoint& pc);

    // 线段是否与圆弧内部有交集
    static bool isSegCutCircle(const MxPoint& pt1, const MxPoint& pt2, MxArcPtr circle);
    // 线段是否与圆内部有交集
    static bool isSegCutCircle(const MxPoint& pt1, const MxPoint& pt2, MxCirclePtr circle);

    // check whether line/circle intersects
    // 判断直线是否相交
    static bool calcLinesInter(MxSegPtr pSeg1, MxSegPtr pSeg2, MxPoint& pt);
    static bool calcLinesInter(const MxPoint& p1, const MxPoint& p2, const MxPoint& p3, const MxPoint& p4, MxPoint& pt);
    static bool calcLinesInter(const GeoDoublePoint& p1, const GeoDoublePoint& p2, const GeoDoublePoint& p3,
        const GeoDoublePoint& p4, GeoDoublePoint& pt);

    // 判断直线与圆是否相交
    static bool isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, MxArcPtr circle);
    static bool isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, const ElementCircle* circle);
    static bool isLineCircleInter(const MxPoint& pt1, const MxPoint& pt2, const MxPoint& pc, int r, bool asSeg = false);

    // 判断线段与圆是否相交
    static bool isSegCurveInter(MxPoint ps, MxPoint pe, Curve* pCurve);
    static bool isSegCircleInter(MxPoint ps, MxPoint pe, MxCirclePtr pCircle);
    static bool isSegCircleInter(MxPoint ps, MxPoint pe, const MxPoint& pc, int r);
    // 判断线段与弧是否相交
    static bool isSegArcInter(MxPoint ps, MxPoint pe, MxArcPtr pArc);
    // 判断线段与多段线是否相交
    static bool isSegPolyInter(MxPoint ps, MxPoint pe, ElePolyPtr pPolyline);
    // 判断线段与线段是否相交
    static bool isSegsInter(const MxPoint& p11, const MxPoint& p12, const MxPoint& p21, const MxPoint& p22);

    // 计算边与边的关系. calc edge relation
    [[nodiscard]] static EdgeRel calcEdgesRel(ElementBase* pEdge1, ElementBase* pEdge2, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcEdgesRel(ElementBase* pEdge1, ElementBase* pEdge2, std::vector<MxPoint>& interPts);
    [[nodiscard]] static EdgeRel calcSegEdgeRel(MxPoint p1, MxPoint p2, ElementBase* pEdge, MxPoint& interPt1,
        MxPoint& interPt2, bool& sweepFromLeft);
    [[nodiscard]] static EdgeRel calcSegEdgeRel(MxPoint p1, MxPoint p2, ElementBase* pEdge,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex,
        bool& sweepFromLeft);
    [[nodiscard]] static EdgeRel calcPolylineItSelfRel(ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
        std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcArcEdgeRel(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, ElementBase* pEdge,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcCircleEdgeRel(MxPoint pc, int r, bool ccw, ElementBase* pEdge,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcArcPolylineRel(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
        ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
        std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcCirclePolylineRel(MxPoint pc, int r, bool ccw, ElePolyPtr pPolyline,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcSegsRel(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt);
    [[nodiscard]] static EdgeRel calcSegsRel2(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt);
    [[nodiscard]] static EdgeRel calcLinesRel(MxPoint& P1, MxPoint& P2, MxPoint& Q1, MxPoint& Q2, MxPoint& interPt);
    [[nodiscard]] static EdgeRel calcSegArcRel(ElePolyPtr pSeg, EleArcPtr pArc, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegArcRel(MxPoint segPS, MxPoint segPE, MxPoint pc, MxPoint ps, MxPoint pe,
        bool ccw, int r, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcLineArcRel(MxPoint segPS, MxPoint segPE, MxPoint pc, MxPoint ps, MxPoint pe,
        bool ccw, int r, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegCircleRel(ElePolyPtr pSeg, EleCirclePtr pCircle, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegCircleRel(MxPoint segPS, MxPoint segPE, EleCirclePtr pCircle, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegEllipseRel(ElePolyPtr pSeg, EleEllipsePtr pEllipse, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegEllipseRel(ElePolyPtr pSeg, EleEllipsePtr pEllipse,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcSegEllipseRel(MxPoint segPS, MxPoint segPE, EleEllipsePtr pEllipse,
        MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegEllipseRel(MxPoint segPS, MxPoint segPE, EleEllipsePtr pEllipse,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex);
    [[nodiscard]] static EdgeRel calcLineCircleRel(MxPoint segPS, MxPoint segPE, MxPoint pc, int r, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcLineCircleRel(MxPoint segPS, MxPoint segPE, EleCirclePtr pCircle,
        MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcArcsRel(EleArcPtr pArc1, EleArcPtr pArc2, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcArcsRel(MxPoint ps1, MxPoint pe1, MxPoint pc1, int r1, bool ccw1,
        MxPoint ps2, MxPoint pe2, MxPoint pc2, int r2, bool ccw2,
        MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcArcCircleRel(MxPoint ps1, MxPoint pe1, MxPoint pc1, int r1, bool ccw1,
        MxPoint ps2, MxPoint pc2, int r2, MxPoint& interPt1,
        MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcSegPolyRel(ElePolyPtr pSeg, ElePolyPtr pPolyline, bool needOnEdgeInterPt = true);
    [[nodiscard]] static EdgeRel calcSegPolyRel(ElePolyPtr pSeg, ElePolyPtr pPolyline, std::vector<MxPoint>& interPts,
        bool needOnEdgeInterPt = true);
    [[nodiscard]] static EdgeRel calcSegPolyRel(MxPoint segPS, MxPoint segPE, ElePolyPtr pPolyline,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndex,
        bool& sweepFromLeft, bool needOnEdgeInterPt = true);
    [[nodiscard]] static EdgeRel calcCirclesRel(MxPoint& c1, MxPoint& c2, int r1, int r2, MxPoint& p1, MxPoint& p2);
    [[nodiscard]] static EdgeRel calcRayEdgeRel(MxPoint rayPt1, MxPoint rayPt2, ElementBase* pEdge,
        bool allowInterPtAtStart, MxPoint& interPt1, MxPoint& interPt2);
    [[nodiscard]] static EdgeRel calcRayEdgeRel(MxPoint rayPt1, MxPoint rayPt2, ElementBase* pEdge,
        bool allowInterPtAtStart, std::vector<MxPoint>& interPts);
    [[nodiscard]] static EdgeRel calcSegCurveRel(MxPoint p1, MxPoint p2, Curve* pCurve,
        std::vector<CurvePtInfo>& interInfos);

    // ray (from left to right) to arc
    [[nodiscard]] static EdgeRel calcXRayArcRel(MxPoint rayPt1, MxPoint rayPt2,
        EleArcPtr pArc, bool allowInterPtAtStart, MxPoint& interPt1,
        MxPoint& interPt2);

    [[nodiscard]] static EdgeRel calcXRayArcRel(MxPoint rayPt1, MxPoint rayPt2,
        MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, CRectEx rect,
        bool allowInterPtAtStart, MxPoint& interPt1, MxPoint& interPt2);

    // start point of ray is at the left of arc rect
    [[nodiscard]] static EdgeRel calcLeftXRayArcRel(MxPoint rayPt1, MxPoint rayPt2,
        MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
        MxPoint& interPt1, MxPoint& interPt2);

    [[nodiscard]] static EdgeRel calcSegCurveRel(MxPoint ps, MxPoint pe, Curve* pCurve,
        std::vector<MxPoint>& interPts, std::vector<int>& edgeIndices,
        std::vector<int>& ptIndices);

    [[nodiscard]] static PointToShapeRel calcPointShapeRel(MxPoint pt, Curve* pShape);

    static double calcPtAngleToArcCenter(MxPoint pt, MxPoint pc);

    // 射线是否与矩形相交
    static bool isXRayRectInter(MxPoint rayPt1, MxPoint rayPt2, CRectEx rect);

    // 判断Piece是否是圆
    static bool getCircle(CPiece* pPiece, MxPoint& pc, int& r);

    static bool getSplittedEdgeNextPolyEdgeIds(ElementPolyline* pPolyline, MxPoint cuttingPS, MxPoint cuttingPE,
        int startPolylinePtId, int endPolylinePtId, int nPoints, bool walkLeft,
        bool walkingSegRevered, int& nextPolyEdgePSId, int& nextPolyEdgePEId);
    static bool getNextPolyEdgeIds(bool bClosed, int curPSId, int curPEId, int nPoints, int& nextPolyEdgePSId,
        int& nextPolyEdgePEId);
    static bool getNextValuePair(bool bClosed, int start, int end, int limit, bool bIncreasing, int& newStart,
        int& newEnd);

    // calc relation of edge duplication
    static EdgeDuplicationRel calcEdgesDupRel(EleBasePtr pEdge1, EleBasePtr pEdge2, int tol = g_tol_2);
    static EdgeDuplicationRel calcSegsDupRel(ElePolyPtr pSeg1, ElePolyPtr pSeg2, int tol = g_tol_2);
    static EdgeDuplicationRel calcArcsDupRel(EleArcPtr pArc1, EleArcPtr pArc2, int tol = g_tol_2);
    static EdgeDuplicationRel calcCirclesDupRel(EleCirclePtr pCircle1, EleCirclePtr pCircle2, int tol = g_tol_2);
    static EdgeDuplicationRel calcArcCircleDupRel(EleArcPtr pArc, EleCirclePtr pCircle, int tol = g_tol_2);

    static EdgeDuplicationRel calcSegsDupRel(MxPoint seg1PS, MxPoint seg1PE, MxPoint seg2PS, MxPoint seg2PE,
        int tol = g_tol_2);
    static EdgeDuplicationRel calcArcsDupRel(MxPoint arc1PS, MxPoint arc1PE, MxPoint pc1, int r1, bool ccw1,
        MxPoint arc2PS, MxPoint arc2PE, MxPoint pc2, int r2, bool ccw2, int tol);
    static EdgeDuplicationRel calcCirclesDupRel(MxPoint pc1, int r1, MxPoint pc2, int r2, int tol);
    static EdgeDuplicationRel calcArcCircleDupRel(MxPoint arcPS, MxPoint arcPE, MxPoint arcPc, int arcR, MxPoint pc,
        int r, int tol);
    static EdgeDuplicationRel calcPolysDupRel(ElePolyPtr pPolyline1, ElePolyPtr pPolyline2, int tol);

    static CLineEx reverseSeg(const CLineEx& edge);
    static MxArcPtr reverseArc(MxArcPtr edge);
    static EleSegPtr reverseSeg(EleSegPtr pSeg);

    static bool getPieceOutContour(CPiece* pPiece, Curve** ppCurve);

    static MBBox rectToMBBox(CRectEx& rect);
    static MBBox getElementBox(ElementBase* pShape);
    static MBBox getCurveBox(Curve* pShape);
    static bool saveEdgeInterResult(std::vector<std::pair<EdgeRel, MxPoint>>& results,
        std::pair<EdgeRel, MxPoint>& result, double tol = g_tol_2);

    static bool inAnyPiece(MxPoint pt, std::vector<CPiece*>& pieces);

    static CRectEx CalcRect(ElementArc* pArc);
    static CRectEx CalcRect(MxPoint arcPS, MxPoint arcPE, MxPoint pc, double r, bool ccw);

    template <typename Container, typename T = typename Container::value_type>
    static CRectEx CalcShapesRect(Container& container)
    {
        std::deque<int> xValues;
        std::deque<int> yValues;

        if constexpr (std::is_pointer_v<T>)
        {
            if constexpr (ptr_has_calc_rect<T>::value)
            {
                for (const auto pDraw : container)
                {
                    CRectEx r = pDraw->CalcRect(0);
                    xValues.push_back(r.Xmin);
                    xValues.push_back(r.Xmax);
                    yValues.push_back(r.Ymin);
                    yValues.push_back(r.Ymax);
                }
            }
        }

        auto [XminIt, XmaxIt] = std::minmax_element(xValues.begin(), xValues.end());
        auto [YminIt, YmaxIt] = std::minmax_element(yValues.begin(), yValues.end());

        CRectEx rect(*XminIt, *YminIt, *XmaxIt, *YmaxIt);
        return rect;
    };

    // 向量归一化
    static GeoDoublePoint normalize(const MxPoint& tangent);
    static GeoDoublePoint normalize(GeoDoublePoint vector);
    // 向量缩放
    static GeoDoublePoint scale(GeoDoublePoint vector, double s);
    // 向量求叉积
    static double crossProduct(GeoDoublePoint p1, GeoDoublePoint p2);

    static CRectEx CalcRectCCWR(MxPoint arcPS, MxPoint arcMidPt, MxPoint arcPE, MxPoint pc, int& r, bool& ccw);
    static bool calcCCWAndRadius(GeoDoublePoint ps, GeoDoublePoint pe, GeoDoublePoint mid, GeoDoublePoint pc,
        double& r);
    static bool calcArcMidPtAndR(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& midPt, int& r);

    // sweepAngle: in rad. when > 0: ccw, when < 0: cw.
    // bMinorArc: is the angle of the arc wanted > PI
    static bool calcArcMidPtAndRBySweep(MxPoint ps, MxPoint pc, double sweepAngle, bool bMinorArc, MxPoint& midPt,
        int& r);

    // 以圆弧的终点为准，调整起点到圆弧上
    static bool adjustEndByStart(MxPoint ps, MxPoint pc, MxPoint& pe);
    // 把点pt调整到圆弧上
    static bool adjustPtByR(MxPoint pt, MxPoint pc, int r, MxPoint& newPt);

    // 打印圆弧信息
    static bool printArc(int drawStep, int drawArcType,
        QRectF rectangle, MxPoint ps, MxPoint mid, MxPoint pe, MxPoint pc,
        double startAngle, double endAngle, double angleSpan, int r, bool ccw);
    static bool printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc, int r);
    static bool printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc);
    static bool printArc(MxPoint ps, MxPoint pm, MxPoint pe, MxPoint pc, double angle);

    static void rotateOldStyle(double rx0, double ry0, double dcx, double dcy, double angle, double& rx1, double& ry1);
    static void getSpanOldStyle(double angle1, double angle2, double angle3, double& startAngle, double& spanAngle);
    static double getAnlge360OldStyle(const QPointF& point, const QPointF& center);

	// 当cur和pre相同时，认为first和cur很近，为劣弧
	// if ptCur is close to ptPre, we consider ptFirst is close to ptCur, and take this arc as minor arc.
    static bool isCCW(MxPoint ptCenter, MxPoint ptFirst, MxPoint ptCur, MxPoint ptPre);

    // 求值val在x方向（向左或向右）的镜像
    static int xMirror(int val, int x);
    // 求值val在y方向（向上或向下）的镜像点
    static int yMirror(int val, int y);
    // 求点pt在x方向（向左或向右）的镜像点
    static MxPoint xMirror(MxPoint pt, int x);
    // 求点pt在y方向（向上或向下）的镜像点
    static MxPoint yMirror(MxPoint pt, int y);
    // 求点pt绕点center镜像点
    static MxPoint mirror(const MxPoint& pt, const MxPoint& center);

    static MxPoint generatePtOnArc(MxPoint pc, MxPoint ptOnArc, bool ccw, bool sameDirection);

    // 弧是否从线段的左边扫过线段
    static bool isArcSweepFromLeft(MxPoint segPS, MxPoint segPE, MxPoint interPt, EleArcPtr pArc);

    // 已知角度, 求圆上一点
    static MxPoint calcPtOnArc(int pcx, int pcy, int r, double angle);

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
    static bool calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, bool ccw, MxPoint& nearestPt,
        double& dist);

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
    static bool calcNearestPtOnArc(MxPoint pt, MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, MxPoint& nearestPt,
        double& dist);

    // 求点pt到多段线最近点
    static bool calcNearestPtOnPolyline(MxPoint pt, ElePolyPtr pPolyline, int& nearestPolyPointIndex,
        MxPoint& nearestPt, double& dist);

    // 求点pt到点列的最近点
    static bool calcNearestPtOnPolyline(MxPoint pt, QVector<MPoint> listPoint, int& nearestPolyPointIndex,
        MxPoint& nearestPt, double& dist);

    // 求点pt到线段最近点
    static bool calcNearestPtOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist);

    // check whethe the foot of pt is on the seg.
    static bool calcFootOnSeg(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& nearestPt, double& dist);
    static bool calcFootOnLine(MxPoint pt, MxPoint segPS, MxPoint segPE, MxPoint& foot, double& dist);

    // 求点pt到曲线最近点
    // nearestEdgeIndex: 最近点所在元素在curve的序号; nearestPolyPointIndex: 最近点在元素里的序号; nearestPt:最近点
    // only handle polyline, arc, circle for now.
    static bool calcNearestPtOnCurve(MxPoint pt, Curve* pCurve, int& nearestEdgeIndex, int& nearestPolyPointIndex,
        MxPoint& nearestPt);
    static bool calcNearestPtOnElements(MxPoint pt, std::vector<ElementBase*>& eles, int& nearestEdgeIndex,
        int& nearestPolyPointIndex, MxPoint& nearestPt);

    template <typename T>
    static void recordRects(std::vector<T>& shapes, std::map<T, CRectEx>& rectMap)
    {
        if (std::is_pointer_v<T>)
        {
            using raw_value_type = std::remove_pointer_t<T>;

            if (!has_calc_rect<raw_value_type>::value)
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
    }

    // 求多个图形的包围盒
    static std::optional<CRectEx> calcRect(const std::map<CDraw*, CRectEx>& rectMap);

    // 是否是完美矩阵
    template <typename T>
    static bool isFullMatrix(const std::vector<T>& shapes)
    {
        if (std::is_pointer_v<T>)
        {
            using raw_value_type = std::remove_pointer_t<T>;

            if (!has_calc_rect<raw_value_type>::value)
            {
                return false;
            }

            std::set<int> widthSet;
            std::set<int> heightSet;

            std::set<int> pcxSet;
            std::set<int> pcySet;

            for (auto& shape : shapes)
            {
                auto rect = shape->CalcRect();
                int w = rect.Width();
                int h = rect.Height();

                widthSet.insert(w);
                heightSet.insert(h);

                auto c = rect.CenterPoint();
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
            if ((1 == nX && 1 == nY) || (1 == nX && 2 == nY) || (2 == nX && 1 == nY))
            {
                return false;
            }

            if (nX * nY != shapes.size())
            {
                return false;
            }

            return true;
        }

        return false;
    }

    // 是否是共边矩阵
    static bool isCoEdgeMatrix(const std::vector<CDraw*>& shapes, std::vector<ElePolyPtr>& polys);
    static bool isCoEdgeMatrix(const std::vector<ElementBase*>& eles);
    static bool isCoEdgeMatrix(const MxChains& chains);

    // 是否竖直和水平方向都是等距离的矩阵
    static bool isEveryDirEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow);
    static bool isEveryDirEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow, int& xDist,
        int& yDist);

    // 是否是等距阵列
    static bool isEqualDistMatrix(const std::vector<CRectEx>& rects, int& nCol, int& nRow);
    static bool isEqualDistMatrix(const std::vector<CDraw*>& shapes, int& nCol, int& nRow);
    static bool isEqualDistMatrix(const std::vector<ElementBase*>& edges, int& nCol, int& nRow);
    static bool isEqualDistMatrix(const MxArcPtrs& edges, int& nCol, int& nRow);

    // pcxVec, pcyVec are sorted increasingly
    static bool isMatrix(const std::vector<CRectEx>& rects, std::vector<int>& pcxVec, std::vector<int>& pcyVec);

    static std::optional<std::vector<std::vector<CDraw*>>> toMatrix(const std::vector<CDraw*>& shapes,
        bool byRow = true);

    static bool isColumnMajored(const std::vector<CDraw*>& edges);
    static bool isColumnMajored(const std::vector<MxArcPtr>& circles);
    static bool isColumnMajored(const std::vector<CRectEx>& rects);

    // 多段线是否是矩形
    static bool isPolyRect(Curve* pCurve, int& w, int& h);
    static bool isPolyRect(ElementPolyline* pPolyline, int& w, int& h);
    static bool isPolyRect(ElementPolyline* pPolyline, std::vector<MxPoint>& points);

    // 生成正多边形
    static bool generateRegularPolygon(MxPoint center, MxPoint vertex, int nEdge, std::vector<MxPoint>& points);

    // 求多段线的极值处的角（三个点形成的角）
    static bool findAnyExtremeAngle(ElementPolyline* pPolyline, MxPoint& p1, MxPoint& p2, MxPoint& p3);
    static bool findTopAngle(Curve* pCurve, MxPoint& p1, MxPoint& p2, MxPoint& p3);

    static bool findExtremePoints(ElementPolyline* pPolyline,
        MxPoint& leftPt, MxPoint& rightPt, MxPoint& topPt, MxPoint& botPt,
        int& leftId, int& rightId, int& topId, int& botId);

    // split edge by one point on it.
    static std::vector<MxArcPtr> splitArc_ont_point(MxArcPtr pArc, MxPoint ptOnArc, bool samePtAsFullCircle = true);
    static std::vector<MxArcPtr> splitCircle(MxCirclePtr pCircle, MxPoint ptOnCircle);
    static std::vector<MxArcPtr> splitCircle(MxCirclePtr pCircle, std::vector<MxPoint> pts);
    static std::vector<MxArcPtr> splitArc(MxArcPtr pArc, std::vector<MxPoint> pts);
    static std::vector<ElePolyPtr> splitPolyline(ElePolyPtr pPolyline, MxPoint ptOnPoly, int ptIndex);
    static std::vector<EleEllipsePtr> splitEllipse(EleEllipsePtr pEllipse, int subArcId, MxPoint ptOnEdge);
    static std::vector<EleEllipsePtr> splitEllipse(EleEllipsePtr pEllipse, std::vector<MxPoint>& interPts,
        std::vector<int>& edgeIndex);
    static std::vector<std::vector<MxArcPtr>> splitEllipseToArcGroups(EleEllipsePtr pEllipse, int subArcId,
        MxPoint ptOnEdge, bool cloneOldArc);
    static std::optional<std::vector<EleBasePtr>> splitElement(EleBasePtr pElement, MxPoint ptOnPoly, int ptIndex);

    static std::vector<std::pair<MxPoint, MxPoint>> splitArcByRegion(const MxPoint& ps, const MxPoint& pe,
        const MxPoint& pc, int r, bool ccw);

    // 把曲线在内部打断（改变原数据，而不是返回打断后新的曲线）
    // 在此处打断：第n条边（由eleIds的序号表示）的第n个子元素（由ptIds表示）的第n个点（由pts表示）
    static bool splitClosedCurveInternally(Curve* pCurve, std::vector<int> eleIds, std::vector<int> ptIds,
        std::vector<MxPoint> pts);

    // 单点打断
    static std::optional<std::vector<Curve*>> splitCurve(Curve* pCurve, int eleId, int ptId, MxPoint pt);

    // split edge by two points on it.
    static std::vector<MxArcPtr> splitArc(MxArcPtr pArc, MxPoint ptOnArc1, MxPoint ptOnArc2);

    // 根据圆上两点ptOnCircle1, ptOnCircle2把圆打断成多条弧
    static std::vector<MxArcPtr> splitCircle(MxCirclePtr pCircle, MxPoint ptOnCircle1, MxPoint ptOnCircle2);

    // 根据多段线上多个点，把多段线打断成多段
    // pts:点列. ptIds: 点列里的点在多段线的某个点（由id表示）之后 
    static std::vector<ElePolyPtr> splitPolyline(ElePolyPtr pPolyline, std::vector<int>& ptIds,
        std::vector<MxPoint>& pts);

    // 把元素（边）打断成多段
    // pElement:要打断的元素. 
    // subIds: 子序号（对于多段线，是点的序号；对于椭圆，是子圆弧的序号）. 
    // breakPts:用于打断的点
    static std::optional<std::vector<EleBasePtr>> splitElement(EleBasePtr pElement, std::vector<int>& subIds,
        std::vector<MxPoint>& breakPts);

    // 求图形被线段分割后的曲线
    static std::vector<CDraw*> splitDraws(std::vector<CDraw*> drawings, MxPoint p1, MxPoint p2);
    static std::optional<std::vector<Curve*>> splitDraw(CDraw* pDraw, MxPoint p1, MxPoint p2);

    // 边链是否首尾相连
    // check whether edges are connected by end points
    static bool isCurveConnected(Curve* pCurve);

    static bool getThreePoints(Curve* pCurve, ElementPolyline* pPolyline, int edgeIndex, int ptIndex,
        MxPoint& prePoint, MxPoint& midPoint, MxPoint& postPoint);

    static std::optional<bool> isPolylineCCW(ElementPolyline* pPolyline);
    // 是否顺逆时针
    // check clock of edge chain
    static bool isEdgeChainCCW(Curve* pCurve);

    // 顺逆时针
    static bool changeElementClock(ElementBase* pElement, bool toCCW);
    static bool toCW(Curve* pCurve);
    static bool toCCW(Curve* pCurve);

    // 反向
    // reverse direction
    static bool reverseDrawing(CDraw* pDrawing);
    static bool reverseCurve(Curve* pCurve);
    static bool reverseElement(EleBasePtr pElement);
    static bool reverseEleCircle(ElementCircle* pCircle);
    static bool reverseEleArc(ElementArc* pArc);
    static bool reverseElePolyline(ElePolyPtr pPolyline);
    static bool reverseEleEllipseArc(ElementEllipse* pEllipse);

    // calc length
    static double calcArcLen(MxArcPtr pArc);
    static double calcCircleLen(EleCirClePtr pCircle);
    static double calcPolylineLen(ElePolyPtr pPolyline);
    static double calcEdgeLen(EleBasePtr pElement);
    static double calcPartialEdgeLen(EleBasePtr pElement, int ptId, MxPoint pt);

    // 求弧起点到点pt之间扫过的距离
    static double calcPartialArcLen(MxArcPtr pArc, MxPoint pt);
    // 求圆起点到点pt之间扫过的距离
    static double calcPartialCircleLen(EleCirClePtr pCircle, MxPoint pt);
    // 求多段线从起点的到序号为ptId的点之后的pt的之间走过的长度
    static double calcPartialPolylineLen(ElePolyPtr pPolyline, int ptId, MxPoint pt);

    // 求元素第一段的长度。弧，圆:返回整条的长度; 多段线:返回前两个点的距离
    static double calcEdgeFirstPartLen(EleBasePtr pElement);
    // 求元素最后一段的长度。弧，圆:返回整条的长度; 多段线:返回后两个点的距离
    static double calcEdgeLastPartLen(EleBasePtr pElement);

    // 是否是闭合曲线
    static bool isClosedCurve(Curve* pCurve, bool ignoreTechEdge = true);

    // extend middle point of angle in the direction of angular bisector
    static bool isPolylineClosed(ElePolyPtr pPolyline);

    // 调整整圆起点
    // return value: succeed to adjust; to delete original element, new edges.
    // only handle closed curve
    static bool adjustFullArcStart(MxArcPtr circle, const MxPoint& pt);
    static bool adjustCircleStart(MxCirclePtr circle, const MxPoint& pt);

    // 调整曲线的起点
    // success to adjust , toDeleteOrigEdge, atTerminal
    // atTerminal: -1: no, 0: start, 1: end
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>> adjustStartPoint(
        Curve* pCurve, int eleId, int nodeId, MxPoint pt);
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>> adjustStartPoint(Curve* pCurve, CurvePtInfo& info);
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>> adjustStartPoint(
        EleBasePtr pElement, int nodeId, MxPoint pt);
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>> adjustStartPoint(
        ElePolyPtr pPolyline, int nodeId, MxPoint& pt);
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>>
        adjustStartPoint(MxCirclePtr pCircle, const MxPoint& pt);
    static std::tuple<bool, bool, int, std::vector<EleBasePtr>> adjustStartPoint(
        ElementEllipse* pEllipse, const MxPoint& pt);
    static bool adjustCurveStartPoint(Curve* pCurve, int eleId, bool toDeleteOrigEdge, bool atTerminal,
        const MxPoint& pt, std::vector<EleBasePtr>& newEdges);
    static bool adjustCurveStartPointOneShot(Curve* pCurve, int eleId, int nodeId, MxPoint pt);

    // 是否是首尾相接的同心圆
    static bool isCocentricSuccessiveArcs(std::vector<EleBasePtr>& arcs);

	// combine pEle1 & pEle2 into pEle1
    static bool combineElements(EleBasePtr pEle1, EleBasePtr pEle2);

    // which point is nearer to the terminal
    static bool isNearer(MxArcPtr pArc, const MxPoint& p1, const MxPoint& p2, bool toStart = true);
    // which point is nearer to the start
    static bool isNearer(MxPoint& start, const MxPoint& p1, const MxPoint& p2);

    static std::optional<MxPoint> extendALittle(EleBasePtr pEle, MxPoint pt);
    // 1 degree
    static MxPoint extendALittle(MxPoint pt, MxPoint pc, bool ccw, double angle = GEO_PI / 180);
    static bool extendApex(MxPoint p1, MxPoint p2, MxPoint p3, MxPoint& extPt, int extLen = 50);
    static MxPoint extendPt(const MxPoint& point, const MxPoint& dir, double len);
    static MxPoint extendPt(const MxPoint& point, OrthogonalDir dir, double len);
    // theta : angle to positive x axis by ccw
    static GeoDoublePoint extendPt(const GeoDoublePoint& point, double theta, double len);
    static MxPoint extendPt(const MxPoint& point, double theta, double len);
    static MxPoint extendPt(const MxPoint& point, const GeoDoublePoint& dir, double len);
    static GeoDoublePoint extendPt(const GeoDoublePoint& point, const GeoDoublePoint& dir, double len);
    static std::pair<MxPoint, MxPoint> extendSeg(const MxPoint& ps, const MxPoint& pe, double len);

    static std::optional<std::tuple<MxPoint, MxPoint, MxPoint>> makeAngle(constBasePtr pEle1, constBasePtr pEle2);

    // 求两条弧的公切圆
    static std::optional<MxArcPtr> calcTangentArc(constArcPtr pArc1, constArcPtr pArc2, int tangentR);
    static std::optional<MxArcPtr> calcTangentArc(constArcPtr pArc, constPolyPtr pPolyline, int tangentR);
    static std::optional<MxArcPtr> calcTangentArc(constPolyPtr pPolyline1, constPolyPtr pPolyline2, int tangentR);
    static std::optional<MxArcPtr> calcTangentArc(MxPoint p1, MxPoint p2, MxPoint p3, int tangentR);

    // -1: not at terminal; 0:at start, other: pt index
    static int isAtNode(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, int tol = g_tol_50);

    static double degreeToRad(double angle);

    static bool isOnEllipseArc(MxPoint pt, ElementEllipse* pEllipseArc, MxPoint& nearestPt, double tol = g_tol_50);

    // 求弧的中点
    static MxPoint calcMidPt(ElementArc* pArc);
    static MxPoint calcMidPt(MxPoint ps, MxPoint pe, MxPoint pc, bool ccw);

    static MxPoint toMPoint(QPoint pt);

    // 求矩形的四个角所在的点
    /*
    *    1 ____4
    *     |    |
    *   2 |____| 3
    *
    */
    static MxPoint getRectCorner(const CRectEx& rect, int pos);

    // 求点到矩形的距离
    static double calcPtToRectDist(MxPoint pt, const CRectEx& rect);

    // 是否是短劣弧 check whether it is short minor arc
    static bool isShortMinorArc(ElementArc* pArc, int tol = g_tol_50);
};

#endif // GEOUTILITY_H
