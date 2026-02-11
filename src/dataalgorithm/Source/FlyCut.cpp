#include "FlyCut.h"

#include <string>
#include <set>
#include <map>
#include <memory>
#include <thread>
#include <variant>

#include "DataBasic/CPiece.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/ElementBase.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementCircle.h"
#include "DataBasic/ElementPolyline.h"
#include "enhanced_logging.h"
#include <DataBasic/ElementSpline.h>
#include <DataBasic/CDraw.h>
#include "DataBasic/BaseGeoUtil.h"
#include "BusinessUtility.h"
#include "SortAlgo.h"
#include "enhanced_logging.h"

static double tol_zero = 2;
uint64_t g_flyCutProgress = 0;

QList<CDraw*> g_validList;
// group, Piece and unvalid curves
QList<CDraw*> g_iRrelativeList;
QList<CDraw*> g_origList;
QList<CDraw*> g_resultPaths;

std::shared_ptr<FlyCutParam> g_pParam = nullptr;

enum CIRCLE_GROUP_SMOOTH
{
    SMALL_TURNING,
    BIG_TURNING,
};

enum START_CUT_POSITION
{
    NONE = 0,
    RIGHT_TOP,
    LEFT_TOP,
    LEFT_BOT,
    RIGHT_BOT
};

enum CUT_DIRECTION
{
    DIR_NONE,
    DIR_LEFT_TO_RIGHT,
    DIR_RIGHT_TO_LEFT,
    DIR_TOP_TO_BOT,
    DIR_BOT_TO_TOP
};

struct EdgeAndDist
{
    double dist;
    MxEdgePtr edge;
};

struct EdgePtrsWithDist
{
    double dist;
    EdgePtrs edges;
};

struct CirclesWithDist
{
    double dist;
    ShapePtrs circles;
};

struct DoubleLessComparator
{
    bool operator()(double d1, double d2) const
    {
        return d2 - d1 > 2;
    }
};

static std::string orderToString(CIRCLE_ORDER order)
{
    std::string str;

    switch (order)
    {
    case C_ORDER_MIN_DIST:
        str = "short_path";
        break;

    case C_ORDER_IN_TO_OUT:
        str = "inside_to_outside";
        break;

    case C_ORDER_LEFT_TO_RIGHT:
        str = "left_to_right";
        break;

    case C_ORDER_RIGHT_TO_LEFT:
        str = "right_to_left";
        break;

    case C_ORDER_TOP_TO_BOT:
        str = "up_to_down";
        break;

    case C_ORDER_BOT_TO_TOP:
        str = "down_to_up";
        break;

    case C_ORDER_CW:
        str = "cw";
        break;

    case C_ORDER_CCW:
        str = "ccw";
        break;

    default:
        break;
    }

    return str;
}

static SORT_METHOD orderToSortMethod(CIRCLE_ORDER order)
{
    SORT_METHOD method = SORT_NONE;

    switch (order)
    {
    case C_ORDER_MIN_DIST:
        method = SORT_NEAREST;
        break;

    case C_ORDER_IN_TO_OUT:
        method = SORT_INNER_FIRST;
        break;

    case C_ORDER_LEFT_TO_RIGHT:
        method = SORT_LEFT_TO_RIGHT;
        break;

    case C_ORDER_RIGHT_TO_LEFT:
        method = SORT_RIGHT_TO_LEFT;
        break;

    case C_ORDER_TOP_TO_BOT:
        method = SORT_TOP_TO_BOT;
        break;

    case C_ORDER_BOT_TO_TOP:
        method = SORT_BOT_TO_TOP;
        break;

    case C_ORDER_CW:
        method = SORT_CW;
        break;

    case C_ORDER_CCW:
        method = SORT_CCW;
        break;

    default:
        break;
    }

    return method;
}

static std::vector<std::int64_t> getCurveIds(const std::vector<Curve*>& curves)
{
    std::vector<std::int64_t> ids(curves.size());

    std::transform(curves.begin(), curves.end(), ids.begin(),
        [](Curve* ptr) { return ptr->getUid(); });

    return ids;
}

template <typename T>
static std::vector<std::int64_t> getDrawIds(const std::vector<T*>& drawings)
{
    std::vector<std::int64_t> ids(drawings.size());

    std::transform(drawings.begin(), drawings.end(), ids.begin(),
        [](CDraw* ptr)
        {
            if (DRAWTYPE_CURVE == ptr->getDrawType())
            {
                auto pCurve = dynamic_cast<Curve*>(ptr);
                if (pCurve)
                {
                    return pCurve->getUid();
                }
            }

            std::int64_t id = -1;
            return id;
        }
    );

    return ids;
}

// 控制点距离系数
//alpha = 0.2; // 控制点 P1 的距离
//beta = 0.8;  // 控制点 P2 的距离
std::pair<MxPoint, MxPoint> calcMiddleControlPts(MxPoint P0, MxPoint P3, MxPoint T0, MxPoint T1, double alpha,
    double beta)
{
    GeoDoublePoint dPoint1 = GeoUtility::normalize(T0);
    GeoDoublePoint dPoint2 = GeoUtility::normalize(T1);

    //// 计算控制点
    MxPoint P1 = { static_cast<int>(P0.x() + alpha * dPoint1.x), static_cast<int>(P0.y() + alpha * dPoint1.y) };
    MxPoint P2 = { static_cast<int>(P3.x() - beta * dPoint2.x), static_cast<int>(P3.y() - beta * dPoint2.y) };

    return { P1, P2 };
}

using WithDistEdgeMatrix = std::vector<EdgePtrsWithDist>;

std::optional<std::pair<MxPoint, MxPoint>> getTangent(const std::vector<ElementBase*>& smoothEdges)
{
    size_t s = smoothEdges.size();
    if (s == 0)
    {
        return std::nullopt;
    }

    auto pEdge = smoothEdges.back();

    std::optional<MxPoint> dir = GeoUtility::getEdgeDir(pEdge);

    std::pair<MxPoint, MxPoint> pr;

    return pr;
}

static bool isSameDir(ElementArc* pCircle1, ElementArc* pCircle2)
{
    auto maybeDir1 = GeoUtility::getEdgeDir(pCircle1);
    auto maybeDir2 = GeoUtility::getEdgeDir(pCircle2);

    if (!maybeDir1 || !maybeDir2)
    {
        return false;
    }

    auto dir1 = maybeDir1.value();
    auto dir2 = maybeDir2.value();

    return GeoUtility::dotProduct(dir1, dir2);
}

class FlyCut
{
public:
    FlyCut();
    virtual ~FlyCut();

    virtual bool flyCut(std::vector<MxShapePtr>& shapes, std::shared_ptr<FlyCutParam> pParam) = 0;

    MxShapePtr getPath();
    std::vector<CDraw*> getClonedInnerDrawings();

protected:
    int m_nLightOnEdge = 0;
    MxShapePtr m_pCurve = nullptr;
    std::vector<CDraw*> m_clonedInnerDrawings;

    std::vector<MxShapePtr> m_shapes;
    std::vector<std::vector<Curve*>> m_innerCurves;
    std::map<int, std::vector<ElePolyPtr>> m_veriticalMicroConnectedEdges;
    std::map<int, std::vector<ElePolyPtr>> m_horizontcalMicroConnectedEdges;

    // rect of input shapes
    CRectEx m_rect;

    void addPathEdge(MxEdgePtr edge);

    void addPathEdgePtrs(std::vector<MxEdgePtr>& edges);
    void insertPathEdge(MxEdgePtr edge, int i);
    bool getLastPathEdge(MxEdgePtr& edge);
    bool setLastPathEdge(MxEdgePtr edge);
    MxEdgePtr getLastCutEdge();
    MxPoint getLastPathPoint();

private:
    virtual bool findValidShapePtrs(std::vector<MxShapePtr>& shapes) = 0;
};

class FlyCutRect : public FlyCut
{
public:
    bool flyCut(std::vector<MxShapePtr>& shapes, std::shared_ptr<FlyCutParam> pParam) override;

    bool findValidShapePtrs(std::vector<MxShapePtr>& shapes) override;

private:
    bool flyCutRect();

    void addOrthogonalPathEdge(int x1, int y1, int x2, int y2);

    void breakRectsToEdgeGroupsByParallel(ShapePtrs& shapes, EdgePtrs& edgeGroup1, EdgePtrs& edgeGroup2);

    bool cutByLevel(WithDistEdgeMatrix& withDistEdgeMatrix, bool bAxisChanged = false);

    void tryReverseEdgePtrsOfSameLevel(EdgePtrs& edgesOneLevel, const MxEdgePtr& lastEdge);
    void cutSameLevel(EdgePtrs& edgesOneLevel);

    void breakIntoLevelsByValue(std::vector<EdgeAndDist>& edgeAndDistVec, std::vector<int>& changingPositions);

    void addMoveEdgePtrs(const MxEdgePtr& edge1, const MxEdgePtr& edge2, bool bSameSideEdgePtrs,
        double maxDistForSmooth);

    void reverseSegs(EdgePtrs& segs);
    bool isBetween(const MxPoint& p1, const MxPoint& p2, const MxPoint& pt, bool byX = true);
    double calcParallelSegsDist(const MxEdgePtr& seg1, const MxEdgePtr& seg2);

    void sortParallelSegsByDist(EdgePtrs& edges, START_CUT_POSITION startPos, const MxPoint& startPoint,
        WithDistEdgeMatrix& edgesWithDistByLevel, bool bHorizontalSegs);

    void sortParallelSegsByDistInner2(std::vector<EdgeAndDist>& edgeAndDistVec0,
        std::vector<int>& changingPositions, int pos1, int pos2, int lastVal,
        bool bHorizontalSegs, START_CUT_POSITION startPos,
        std::vector<EdgeAndDist>& edgeAndDistVec);

    void sortParallelSegsByDir(EdgePtrs& edges, bool bHorizontalSegs, bool bIncreasing);

    void sortParallelSegsByDistInner(EdgePtrs& edges, std::vector<MxEdgePtr>::iterator startIter,
        std::vector<MxEdgePtr>::iterator endIter,
        bool bHorizontalSegs, START_CUT_POSITION startPos,
        std::vector<EdgeAndDist>& edgeAndDistVec);

    void sortParallelSegsByAxis1(EdgePtrs& edges, bool bHorizontalSegs, START_CUT_POSITION startPos,
        std::vector<EdgeAndDist>& edgeAndDistVec);
    void sortParallelSegsByAxis2(std::vector<EdgeAndDist>& edgeAndDistVec, bool bHorizontalSegs,
        START_CUT_POSITION startPos,
        std::vector<int>& changingPositions, WithDistEdgeMatrix& edgesWithDistByLevel);

    WithDistEdgeMatrix combineNearGroups(WithDistEdgeMatrix localEdgesWithDistByLevel);

    bool findShapeAtCorner(ShapePtrs& shapes, START_CUT_POSITION startPos, MxShapePtr& cornerShape);

    MxShapePtr findFirstCuttingShape(ShapePtrs& shapes, START_CUT_POSITION startPos);
    MxPoint findFirstCuttingPoint(MxShapePtr shape);
    MxEdgePtr findFirstEdgeForDir2(const MxPoint& lastPtOfDir1, EdgePtrs& edges);

    void addEdgePtrsWhenChangeGroup(MxSegPtr edge1, MxSegPtr edge2);
    void addEdgePtrsWhenChangeGroup(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22);
    void addSmoothEdgePtrsWhenChangeGroup(MxSegPtr edge1, MxSegPtr edge2, bool bBigGap, EdgePtrs& edges);
    std::vector<ElementBase*> addSmoothEdgePtrsWhenChangeGroup(MxPoint ps1, MxPoint pe1, MxPoint ps2, MxPoint pe2,
        bool bBigGap);
    void addSmoothEdgePtrsWhenChangeAxis(MxEdgePtr edge1, MxEdgePtr edge2, EdgePtrs& edges);
    EdgePtrs addSmoothEdgePtrsWhenChangeAxis(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22);

    void calcLocalCoordSystem(MxShapePtr shape);

    LineGeneral moveLine(LineGeneral& line, const MxPoint& moveToPoint);
    MxPoint findShapePtrsCenter();

    void flyCutRectMatrix(std::vector<int> xVec, std::vector<int> yVec, bool bCoEdgeMatrix,
        START_CUT_POSITION startPos);
    void flyCutRectMatrixInner();
    void flyCutRectMatrixHorizontally(std::vector<int> xVec, std::vector<int> yVec,
        bool bCoEdgeMatrix, START_CUT_POSITION startPos);
    void flyCutRectMatrixWhenChangeAxis(std::vector<int> xVec, std::vector<int> yVec, bool bCoEdgeMatrix,
        START_CUT_POSITION startPos);
    void flyCutRectMatrixVertically(std::vector<int> xVec, std::vector<int> yVec,
        bool bCoEdgeMatrix, START_CUT_POSITION startPos);
    /*
    *    4
    *   ___
    * 1|   |3
    *  |___|
    *    2
    */
    void smoothWhenChangeGroup(MxPoint p1, MxPoint p2, int smoothDir);

    void prepare(std::vector<Curve*>& rectCurves, std::vector<std::vector<Curve*>>& innerCurves);

    void collectMicroConnectedEdges(std::vector<Curve*>& rectCurves, Curve* pFirstRect);

    bool handleFullMatrixCase(std::vector<Curve*>& rectCurves,
        std::vector<std::vector<Curve*>>& innerCurves,
        Curve* pFirstRect, std::shared_ptr<FlyCutParam> pParam);

    bool handleDisalignedCase(std::vector<Curve*>& rectCurves,
        std::vector<std::vector<Curve*>>& innerCurves,
        Curve* pFirstRect, std::shared_ptr<FlyCutParam> pParam);

    void calcStartPos();
    std::shared_ptr<FlyCutRectParam> m_pRectParam;

    START_CUT_POSITION m_startPos;
    LineGeneral m_axis1;
    LineGeneral m_axis2;
    MxPoint m_origin;
    MxPoint m_startPoint;
    MxEdgePtr m_firstEdge;
    MxEdgePtr m_lastEdgeOfDir1;
};

struct SmoothArcInfo
{
    ElementArc* pPreArc;
    ElementArc* pNextArc;
    std::vector<std::variant<ElementArc*, ElementPolyline*>> smoothEdges;
};

class FlyCutCircle : public FlyCut
{
public:
    bool flyCut(std::vector<MxShapePtr>& shapes, std::shared_ptr<FlyCutParam> pParam) override;

    bool findValidShapePtrs(std::vector<MxShapePtr>& shapes) override;

private:
    bool flyCutCircle(MxArcPtrs& edges, std::shared_ptr<FlyCutParam> pParam);

    bool flyCutCirclesInMatrix(MxArcPtrMatrix& circleMatrix);
    bool flyCutRandomCircles(MxArcPtrs& edges, int maxDistForSmooth = 0);

    void addPathEdgeInVar(std::variant<ElementArc*, ElementPolyline*>& smoothEdge);

    // return : last pt, dir
    std::optional<std::pair<MxPoint, MxPoint>> getLastPtAndDir(std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges);
    std::optional<std::pair<MxPoint, MxPoint>> getFirstPtAndDir(std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges);
    std::optional<std::pair<MxPoint, MxPoint>> getLastPtAndDir(std::variant<ElementArc*, ElementPolyline*>& edgeVar);
    std::optional<std::pair<MxPoint, MxPoint>> getFirstPtAndDir(std::variant<ElementArc*, ElementPolyline*>& edgeVar);

    bool isValidCircle(const MxShapePtr& shape);

    void sortCircles(MxArcPtrs& edges, CIRCLE_ORDER order, MxArcPtrMatrix& circleMatrix);
    void groupCirclesOrthogonally(MxArcPtrs& edges, CIRCLE_ORDER order, MxArcPtrMatrix& circleMatrix);
    void adjustStartPoints(MxArcPtrMatrix& circleMatrix, CIRCLE_ORDER order);

    bool trySmoothByOuterCoTangent(MxArcPtr circle1, MxArcPtr circle2, std::vector<MxEdgePtr>& edges);
    bool trySmoothSmallTurning(MxArcPtr circle1, MxArcPtr circle2);
    bool trySmoothByInnerTangent(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr circle3, bool bCircleValid);
    bool trySmoothByInnerTangentSegArc(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr circle3,
        MxSegPtr circle1TangentSeg);
    bool trySmoothByInnerTangentSegArc(MxArcPtr circle1, MxArcPtr circle2, MxSegPtr circle1TangentSeg);
    bool trySmoothByInnerTangentArcSegArc(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr& circle3, bool bCircle3Valid);
    bool smoothByInnerTangentSegArc(MxArcPtr circle, MxSegPtr circleTangentSeg, MxSegPtr otherSeg, bool innerArcCCW,
        MxSegPtr* smoothSeg, MxArcPtr* smoothArc);
    bool calcSmoothByInnerCoTangent(MxArcPtr circle1, MxArcPtr circle2, const MxPoint& ptOnArc1,
        const MxPoint& ptOnArc2, const MxPoint& dir1, const MxPoint& dir2, EdgePtrs& edges);

    bool isOutTangentValid(MxArcPtrs& edges, int startCircleIdx, MxPoint p1, MxPoint p2);

    // smooth arc out for circle1, smooth arc in for circle2
    std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>
        calcArcOutArcIn(ElementArc* pCircle1, ElementArc* pCircle2,
            MxPoint tangentPt1, MxPoint dir1, int r1,
            MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2,
            double outRatio = 0.3, double inRatio = 0.3);

    bool calcArcOutArcInOnce(ElementArc* pCircle1, ElementArc* pCircle2,
        MxPoint tangentPt1, MxPoint dir1, int r1,
        MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2,
        double outRatio = 0.3, double inRatio = 0.3);

    std::tuple<std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>, bool, bool>
        tryOutTangentForArcOutIn(MxPoint outPC, int outR, bool outCCW, MxPoint inPC, int inR,
            MxPoint tangentPt1, MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2);

    std::tuple<std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>, bool, bool>
        tryInTangentForArcOutIn(MxPoint outPC, int outR, bool outCCW, MxPoint inPC, int inR,
            MxPoint tangentPt1, MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2);

    bool tryAddArcOutArcIn(ElementArc* pCircle1, ElementArc* pCircle2, ElementArc* pCircle3,
        MxPoint tangentPt1, MxPoint dir1, int r1);

    // sweep, ccw
    std::pair<double, bool> angleFromTangentToPtOnArc(MxPoint pc, int r, MxPoint tangentPt1, MxPoint tangentPt2, MxPoint ptOnArc);
    std::pair<double, bool> angleFromPtOnArcToTangent(MxPoint pc, int r, MxPoint tangentPt1, MxPoint tangentPt2, MxPoint ptOnArc);

    bool areTangentsSameDir(MxPoint pc, int r, bool ccw, MxPoint tangentPt1, MxPoint tangentPt2);

    bool addOutTangent(ElementArc* pCircle1, ElementArc* pCircle2, MxArcPtrs& edges,
        int startCircleIdx, bool bCheckInterHole,
        MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2);

    bool addSmoothArcIn(ElementArc* pCircle1, ElementArc* pCircle2, double maxSweepAllowed = M_PI * 1.2);

    void calcSmoothArcOut(ElementArc* pCircle1, ElementArc* pCircle2);
    // return : pc, ps, r, ccw
    std::optional<std::tuple<MxPoint, MxPoint, int, bool>> calcSmoothOutCircle(ElementArc* pCircle, MxPoint tangentPt, double ratio = 0.3);
    std::optional<std::tuple<MxPoint, MxPoint, int, bool>> calcSmoothInCircle(ElementArc* pCircle, MxPoint tangentPt, double ratio = 0.3);

    void calcSmoothArcOutThenArcIn(ElementArc* pCircle1, ElementArc* pCircle2, ElementArc* pCircle3);

    void calcSmoothEdges(MxArcPtrs& edges, int startCircleIdx, ElementArc* pCircle1, ElementArc* pCircle2);
    bool isSegInterSmoothEdge(MxPoint p1, MxPoint p2,
        std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges);
    bool isSegInterHole(MxArcPtrs& edges, int startCircleIdx, MxPoint p1, MxPoint p2);

    MxPoint nearestTurningPoint(MxArcPtr circle, const MxPoint& pt);
    MxPoint nextTurningPointRoughly(MxArcPtr circle, const MxPoint& pt);
    MxPoint nextTurningPointExactly(MxArcPtr circle, const MxPoint& pt);

    void cutFirstCirlce(MxArcPtr circle);
    void cutOneCircle(MxEdgePtr circle);

    bool replaceByOneArcCircle(MxShapePtr& shape, CIRCLE_ORDER order);

    bool getFirstLastPts(const std::vector<MxEdgePtr>& edges, MxPoint& ps, MxPoint& pe);

    void tryReverse(MxArcPtrs& circles, const MxPoint& pt);

    bool adjustLastCircleAndSmooth(const MxPoint& tp1, const MxPoint& tp2);

    bool getNextCircle(const MxArcPtrMatrix& circleMatrix, int i, int j, MxArcPtr& circle);

    bool checkSegCutNextArray(MxPoint& p1, MxPoint& p2, const MxArcPtrs& circles);
    bool checkSegCutHole(MxPoint& p1, MxPoint& p2);
    bool checkSegCutLastOfflightSeg(MxPoint& p1, MxPoint& p2);

    bool getLastPathArc(MxArcPtr* arc);

    std::vector<ElementBase*> sinkOneCirlce(MxPoint p1, MxPoint p2, MxPoint pc, int r, int sinkHeight,
        bool sinkInAndOut = true);

    void sink();

    void changeCircleDirByDir(ElementArc* pCircle, MxPoint ptOnArc, MxPoint dir);

    bool m_horizontal = true;
    std::shared_ptr<FlyCutCircleParam> m_pCircleParam;
    ShapePtrs m_shapes;
    MxArcPtrs m_circles;
    std::map<ElementArc*, SmoothArcInfo> m_smoothInfoMap;
};

bool BoxXLessThan(const MxShapePtr shape1, const MxShapePtr shape2)
{
    auto rect1 = shape1->CalcRect();
    auto rect2 = shape2->CalcRect();
    return (rect1.Xmin < rect2.Xmin);
};

bool BoxYLessThan(const MxShapePtr shape1, const MxShapePtr shape2)
{
    auto rect1 = shape1->CalcRect();
    auto rect2 = shape2->CalcRect();
    return (rect1.Ymin < rect2.Ymin);
};

bool BoxXMoreThan(const MxShapePtr shape1, const MxShapePtr shape2)
{
    auto rect1 = shape1->CalcRect();
    auto rect2 = shape2->CalcRect();
    return (rect1.Xmin > rect2.Xmin);
};

bool BoxYMoreThan(const MxShapePtr shape1, const MxShapePtr shape2)
{
    auto rect1 = shape1->CalcRect();
    auto rect2 = shape2->CalcRect();
    return (rect1.Ymin > rect2.Ymin);
};

static bool pcxLessThan(const MxArcPtr shape1, const MxArcPtr shape2)
{
    return shape1->getCenter().x() < shape2->getCenter().x();
};

static bool pcyLessThan(const MxArcPtr shape1, const MxArcPtr shape2)
{
    return shape1->getCenter().y() < shape2->getCenter().y();
};

static bool pcxMoreThan(const MxArcPtr shape1, const MxArcPtr shape2)
{
    return shape1->getCenter().x() > shape2->getCenter().x();
};

static bool pcyMoreThan(const MxArcPtr shape1, const MxArcPtr shape2)
{
    return shape1->getCenter().y() > shape2->getCenter().y();
};

std::map<CIRCLE_ORDER, std::function<bool(MxArcPtr, MxArcPtr)>> circleOrderToComparator
{
    {C_ORDER_LEFT_TO_RIGHT, pcxLessThan},
    {C_ORDER_RIGHT_TO_LEFT, pcxMoreThan},
    {C_ORDER_BOT_TO_TOP, pcyLessThan},
    {C_ORDER_TOP_TO_BOT, pcyMoreThan}
};

std::map<CIRCLE_ORDER, CIRCLE_GROUP_SMOOTH> circleOrderToTurning
{
    {C_ORDER_LEFT_TO_RIGHT, SMALL_TURNING},
    {C_ORDER_RIGHT_TO_LEFT, BIG_TURNING},
    {C_ORDER_BOT_TO_TOP, SMALL_TURNING},
    {C_ORDER_TOP_TO_BOT, BIG_TURNING},
};

std::function<bool(MxArcPtr, MxArcPtr)> circleVisitor2(CIRCLE_ORDER order, int lineIndex)
{
    if (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT)
    {
        CIRCLE_ORDER localOrder = (lineIndex % 2 == 0) ? C_ORDER_BOT_TO_TOP : C_ORDER_TOP_TO_BOT;
        return circleOrderToComparator[localOrder];
    }
    if (order == C_ORDER_TOP_TO_BOT || order == C_ORDER_BOT_TO_TOP)
    {
        CIRCLE_ORDER localOrder = (lineIndex % 2 == 0) ? C_ORDER_LEFT_TO_RIGHT : C_ORDER_RIGHT_TO_LEFT;
        return circleOrderToComparator[localOrder];
    }

    return circleOrderToComparator[C_ORDER_MIN_DIST];
}

std::string formatDoubleValue(double val, int fixed)
{
    auto str = std::to_string(val);
    return str.substr(0, str.find(".") + fixed + 1);
}

bool FlyCutRect::findShapeAtCorner(ShapePtrs& shapes, START_CUT_POSITION startPos, MxShapePtr& cornerShape)
{
    if (shapes.empty())
    {
        LOG_WARNING("findShapeAtCorner: shapes is empty");
        return false;
    }

    if (startPos == NONE) {
        LOG_ERROR("findShapeAtCorner: invalid startPos NONE");
        return false;
    }

    MxShapePtr firstShape;
    int cornerShapeIndex = -1;

    double tol = 2;

    // 左下：先找到最左, 再找到最下
    if (startPos == LEFT_BOT || startPos == LEFT_TOP)
    {
        std::sort(shapes.begin(), shapes.end(), BoxXLessThan);
        firstShape = shapes[0];
        cornerShapeIndex = 0;
        auto rect = firstShape->CalcRect();
        double currentExtremeVal = (startPos == LEFT_BOT) ? rect.Ymin : rect.Ymax;
        double alignValue = rect.Xmin;

        for (size_t i = 0; i < shapes.size(); i++)
        {
            auto& shape = shapes[i];
            if (!shape) {
                LOG_ERROR("findShapeAtCorner: null shape at index " << i);
                continue;
            }
            auto rect2 = shape->CalcRect();

            // 不是最左列了，退出
            if (abs(rect2.Xmin - alignValue) > tol)
            {
                break;
            }

            if (startPos == LEFT_BOT && rect2.Ymin < currentExtremeVal)
            {
                currentExtremeVal = rect2.Ymin;
                cornerShapeIndex = (int)i;
            }
            else if (startPos == LEFT_TOP && rect2.Ymax > currentExtremeVal)
            {
                currentExtremeVal = rect2.Ymax;
                cornerShapeIndex = (int)i;
            }
        }
    }
    else if (startPos == RIGHT_BOT || startPos == RIGHT_TOP)
    {
        std::sort(shapes.begin(), shapes.end(), BoxXMoreThan);
        firstShape = shapes[0];
        cornerShapeIndex = 0;
        auto rect = firstShape->CalcRect();
        double currentExtremeVal = startPos == RIGHT_BOT ? rect.Ymin : rect.Ymax;
        double alignValue = rect.Xmax;

        for (size_t i = 0; i < shapes.size(); i++)
        {
            auto& shape = shapes[i];
            auto rect2 = shape->CalcRect();

            // 不是最右列了，退出
            if (abs(rect2.Xmax - alignValue) > tol)
            {
                break;
            }

            if (startPos == RIGHT_BOT && rect2.Ymax < currentExtremeVal)
            {
                currentExtremeVal = rect2.Ymax;
                cornerShapeIndex = (int)i;
            }
            else if (startPos == RIGHT_TOP && rect2.Ymax > currentExtremeVal)
            {
                currentExtremeVal = rect2.Ymax;
                cornerShapeIndex = (int)i;
            }
        }
    }

    if (cornerShapeIndex < 0)
    {
        return false;
    }

    cornerShape = shapes[cornerShapeIndex];

    return cornerShapeIndex >= 0;
}

void FlyCutRect::breakIntoLevelsByValue(std::vector<EdgeAndDist>& edgeAndDistVec, std::vector<int>& changingPositions)
{
    double tol = 2;

    changingPositions.push_back(0);
    double lastDist = edgeAndDistVec[0].dist;

    for (size_t i = 0; i < edgeAndDistVec.size(); i++)
    {
        EdgeAndDist& edgeAndDist = edgeAndDistVec[i];
        double currentDist = edgeAndDist.dist;

        if (abs(currentDist - lastDist) > tol)
        {
            changingPositions.push_back(i);
            lastDist = currentDist;
        }
    }

    if (changingPositions[changingPositions.size() - 1] != edgeAndDistVec.size())
    {
        changingPositions.push_back(static_cast<int>(edgeAndDistVec.size()));
    }
}

// 排序以到startPoint距离丛近到远排
void FlyCutRect::sortParallelSegsByDist(EdgePtrs& edges,
    START_CUT_POSITION startPos, const MxPoint& startPoint,
    WithDistEdgeMatrix& edgesWithDistByLevel, bool bHorizontalSegs)
{
    if (edges.empty()) { return; }

    // 1. sort by dist to axis1 (same direction of the edges)
    std::vector<EdgeAndDist> edgeAndDistVec;

    sortParallelSegsByAxis1(edges, bHorizontalSegs, startPos, edgeAndDistVec);

    // 2. group same level edges
    std::vector<int> changingPositions;
    breakIntoLevelsByValue(edgeAndDistVec, changingPositions);

    // 3. sort same level edges by dist to axis2
    WithDistEdgeMatrix localEdgesWithDistByLevel;
    sortParallelSegsByAxis2(edgeAndDistVec, bHorizontalSegs, startPos, changingPositions, localEdgesWithDistByLevel);

    // 4. combine near groups together
    edgesWithDistByLevel = combineNearGroups(localEdgesWithDistByLevel);

    // 5. make every seg in correct direction
    for (size_t i = 0; i < edgesWithDistByLevel.size(); i++)
    {
        bool bIncreasing = false;
        if (bHorizontalSegs)
        {
            if ((LEFT_BOT == startPos || LEFT_TOP == startPos) && (i % 2 == 0))
            {
                bIncreasing = true;
            }
            else if ((RIGHT_BOT == startPos || RIGHT_TOP == startPos) && (i % 2 == 1))
            {
                bIncreasing = true;
            }
        }
        else if (!bHorizontalSegs)
        {
            if ((LEFT_BOT == startPos || RIGHT_BOT == startPos) && (i % 2 == 0))
            {
                bIncreasing = true;
            }
            else if ((LEFT_TOP == startPos || RIGHT_TOP == startPos) && (i % 2 == 1))
            {
                bIncreasing = true;
            }
        }

        EdgePtrsWithDist& ed = edgesWithDistByLevel.at(i);
        auto& edges0 = ed.edges;

        sortParallelSegsByDir(edges0, bHorizontalSegs, bIncreasing);

        for (auto e : edges0)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(e);
            if (!pPolyline)
            {
                continue;
            }

            int nLen = pPolyline->GetPtListCount();
            if (nLen != 2)
            {
                continue;
            }

            auto p1 = pPolyline->GetPtListNode(0);
            auto p2 = pPolyline->GetPtListNode(1);
            int x1 = p1.x();
            int y1 = p1.y();
            int x2 = p2.x();
            int y2 = p2.y();

            bool bNeedReverse = false;
            if (bHorizontalSegs)
            {
                if ((bIncreasing && x1 > x2) || (!bIncreasing && x1 < x2))
                {
                    bNeedReverse = true;
                }
            }
            else
            {
                if ((bIncreasing && y1 > y2) || (!bIncreasing && y1 < y2))
                {
                    bNeedReverse = true;
                }
            }

            if (bNeedReverse)
            {
                GeoUtility::reverseSeg(pPolyline);
            }
        }
    }
}

void FlyCutRect::sortParallelSegsByAxis1(EdgePtrs& edges, bool bHorizontalSegs, START_CUT_POSITION startPos,
    std::vector<EdgeAndDist>& edgeAndDistVec)
{
    sortParallelSegsByDistInner(edges, edges.begin(), edges.end(), bHorizontalSegs, startPos, edgeAndDistVec);
}

void FlyCutRect::sortParallelSegsByAxis2(std::vector<EdgeAndDist>& edgeAndDistVec, bool bHorizontalSegs,
    START_CUT_POSITION startPos,
    std::vector<int>& changingPositions, WithDistEdgeMatrix& edgesWithDistByLevel)
{
    int lastValue = std::numeric_limits<int>::min();

    int margin = 100;
    auto& edges = m_pCurve->GetEleList();
    int s = edges.size();
    if (s > 0)
    {
        MxPoint lastPt = getLastPathPoint();

        // project to y axis
        if (bHorizontalSegs)
        {
            lastValue = lastPt.x();
        }
        else
        {
            lastValue = lastPt.y();
        }
    }
    else
    {
        // project to y axis
        if (bHorizontalSegs)
        {
            if (startPos == LEFT_TOP || startPos == LEFT_BOT)
            {
                lastValue = m_rect.Xmin - margin;
            }
            else
            {
                lastValue = m_rect.Xmax + margin;
            }
        }
        else
        {
            if (startPos == LEFT_TOP || startPos == RIGHT_TOP)
            {
                lastValue = m_rect.Ymax + margin;
            }
            else
            {
                lastValue = m_rect.Ymin - margin;
            }
        }
    }

    for (size_t i = 0; i < changingPositions.size() - 1; i++)
    {
        std::vector<EdgeAndDist> edgeAndDistVec2;
        sortParallelSegsByDistInner2(edgeAndDistVec, changingPositions, (int)i, (int)(i + 1),
            lastValue, bHorizontalSegs, startPos,
            edgeAndDistVec2);

        if (edgeAndDistVec2.size() > 0)
        {
            auto pLastEdge = edgeAndDistVec2.back().edge;
            if (pLastEdge)
            {
                auto localLastPt = pLastEdge->GetLastPoint();

                if (bHorizontalSegs)
                {
                    lastValue = localLastPt.x();
                }
                else
                {
                    lastValue = localLastPt.y();
                }
            }
        }

        std::vector<MxEdgePtr> edgeOneLevel;
        for (auto& edgeAndDist : edgeAndDistVec2)
        {
            edgeOneLevel.push_back(edgeAndDist.edge);
        }

        EdgePtrsWithDist edgesWithDist;
        edgesWithDist.dist = edgeAndDistVec[changingPositions[i]].dist;
        edgesWithDist.edges = edgeOneLevel;
        edgesWithDistByLevel.push_back(edgesWithDist);
    }
}

WithDistEdgeMatrix FlyCutRect::combineNearGroups(WithDistEdgeMatrix localEdgesWithDistByLevel)
{
    WithDistEdgeMatrix edgesWithDistByLevel;

    //double maxSmoothDist = m_pRectParam->maxSmoothDist;
    double maxParallelDist = m_pRectParam->maxParallelDist;
    //double smoothRadius = m_pRectParam->smoothRadius;
    //double segLen = m_pRectParam->segLen;

    // collect edges in edges2 which are not overlapped with any edge in edges1
    auto collectNonOverlapEdges = [](EdgePtrs& edges1, EdgePtrs& edges2)
        {
            auto hasOverlap = [](EdgePtrs& edges, MxPoint q1, MxPoint q2)
                {
                    bool bOverlapped = false;

                    for (auto e : edges)
                    {
                        if (e->getElementType() != ELEMENT_POLYLINE)
                        {
                            continue;
                        }

                        auto pPoly = dynamic_cast<ElePolyPtr>(e);
                        if (!pPoly || pPoly->GetPtListCount() != 2)
                        {
                            continue;
                        }
                        MxPoint p1 = pPoly->GetPtListNode(0);
                        MxPoint p2 = pPoly->GetPtListNode(1);

                        bOverlapped = GeoUtility::isOverlapOrthogonally(p1, p2, q1, q2);
                        if (bOverlapped)
                        {
                            break;
                        }
                    }

                    return bOverlapped;
                };

            EdgePtrs nonOverlapEdges;

            for (auto e2 : edges2)
            {
                if (e2->getElementType() != ELEMENT_POLYLINE)
                {
                    continue;
                }

                auto pPoly2 = dynamic_cast<ElePolyPtr>(e2);
                if (!pPoly2 || pPoly2->GetPtListCount() != 2)
                {
                    continue;
                }
                MxPoint e2p1 = pPoly2->GetPtListNode(0);
                MxPoint e2p2 = pPoly2->GetPtListNode(1);

                bool bOverlapped = hasOverlap(edges1, e2p1, e2p2);
                if (!bOverlapped)
                {
                    bOverlapped = hasOverlap(nonOverlapEdges, e2p1, e2p2);
                }

                if (!bOverlapped)
                {
                    nonOverlapEdges.push_back(e2);
                }
            }

            return nonOverlapEdges;
        };

    size_t s = localEdgesWithDistByLevel.size();
    for (size_t i = 0; i < s; i++)
    {
        auto& epd1 = localEdgesWithDistByLevel.at(i);
        double dist1 = epd1.dist;
        EdgePtrs& edges1 = epd1.edges;

        for (size_t j = i + 1; j < s; j++)
        {
            auto& epd2 = localEdgesWithDistByLevel.at(j);
            double dist2 = epd2.dist;

            double dist = abs(dist1 - dist2);
            if (dist > maxParallelDist)
            {
                continue;
            }

            EdgePtrs& edges2 = epd2.edges;

            EdgePtrs nonOverlapEdges = collectNonOverlapEdges(edges1, edges2);

            for (auto e : nonOverlapEdges)
            {
                edges1.push_back(e);

                auto iter = std::find(edges2.begin(), edges2.end(), e);
                if (iter != edges2.end())
                {
                    edges2.erase(iter);
                }
            }
        }
    }

    for (auto ed : localEdgesWithDistByLevel)
    {
        if (ed.edges.empty())
        {
            continue;
        }

        edgesWithDistByLevel.push_back(ed);
    }

    return edgesWithDistByLevel;
}

void FlyCutRect::sortParallelSegsByDistInner(EdgePtrs& edges, std::vector<MxEdgePtr>::iterator startIter,
    std::vector<MxEdgePtr>::iterator endIter,
    bool bHorizontalSegs, START_CUT_POSITION startPos,
    std::vector<EdgeAndDist>& edgeAndDistVec)
{
    // horizontal segments projected to y axis
    //bool bProjectToX = false;

    // 1. calc limits
    auto& tmpEdges = m_pCurve->GetEleList();
    int s = tmpEdges.size();
    int lastValue = std::numeric_limits<int>::min();

    int margin = 100;
    if (s == 0)
    {
        if (bHorizontalSegs)
        {
            if (startPos == LEFT_TOP || startPos == RIGHT_TOP)
            {
                lastValue = m_rect.Ymax + margin;
            }
            else
            {
                lastValue = m_rect.Ymin - margin;
            }
        }
        else
        {
            if (startPos == LEFT_BOT || startPos == LEFT_TOP)
            {
                lastValue = m_rect.Xmin - margin;
            }
            else
            {
                lastValue = m_rect.Xmax + margin;
            }
        }
    }
    else if (s > 0)
    {
        MxPoint lastPt = getLastPathPoint();

        // project to y axis
        if (bHorizontalSegs)
        {
            lastValue = lastPt.x();
        }
        else
        {
            lastValue = lastPt.y();
        }
    }

    // 2. calc dist
    for (auto iter = startIter; iter != endIter; ++iter)
    {
        auto& edge = *iter;
        auto pt = edge->GetFirstPoint();

        int curValue = bHorizontalSegs ? pt.y() : pt.x();
        double dist = abs(lastValue - curValue);

        EdgeAndDist edgeAndDist{ dist, edge };
        edgeAndDistVec.push_back(edgeAndDist);
    }

    // 3. sort
    auto distVisitor = [](EdgeAndDist& ed1, EdgeAndDist& ed2) { return ed1.dist < ed2.dist; };
    std::sort(edgeAndDistVec.begin(), edgeAndDistVec.end(), distVisitor);
}

void FlyCutRect::sortParallelSegsByDistInner2(std::vector<EdgeAndDist>& edgeAndDistVec0,
    std::vector<int>& changingPositions, int pos1, int pos2, int lastVal,
    bool bHorizontalSegs, START_CUT_POSITION startPos,
    std::vector<EdgeAndDist>& edgeAndDistVec)
{
    auto startIter = edgeAndDistVec0.begin() + changingPositions[pos1];
    auto endIter = edgeAndDistVec0.begin() + changingPositions[pos2];

    bool useLessVisitor = false;
    bool bNeedExchangeTerminal = false;

    if (abs(changingPositions[pos1] - changingPositions[pos2]) >= 2)
    {
        auto& pEdge1 = startIter->edge;
        auto iter2 = startIter + 1;
        auto& pEdge2 = iter2->edge;

        auto p11 = pEdge1->GetFirstPoint();
        auto p12 = pEdge1->GetLastPoint();
        auto p21 = pEdge2->GetFirstPoint();
        auto p22 = pEdge2->GetLastPoint();

        // project to y axis
        if (bHorizontalSegs)
        {
            int x11 = p11.x();
            int x12 = p12.x();
            int x21 = p21.x();
            int x22 = p22.x();
            int minX1 = std::min(x11, x12);
            int minX2 = std::min(x21, x22);

            int dist1 = abs(minX1 - lastVal);
            int dist2 = abs(minX2 - lastVal);

            if (minX1 < minX2)
            {
                if (dist1 < dist2)
                {
                    useLessVisitor = true;
                }
                else
                {
                    useLessVisitor = false;
                }
            }
            else
            {
                if (dist1 < dist2)
                {
                    useLessVisitor = false;
                }
                else
                {
                    useLessVisitor = true;
                }
            }

            int psToLastDist = abs(x11 - lastVal);
            int peToLastDist = abs(x12 - lastVal);
            if (psToLastDist > peToLastDist)
            {
                bNeedExchangeTerminal = true;
            }
        }
        else
        {
            int y11 = p11.y();
            int y12 = p12.y();
            int y21 = p21.y();
            int y22 = p22.y();
            int minY1 = std::min(y11, y12);
            int minY2 = std::min(y21, y22);

            int dist1 = abs(minY1 - lastVal);
            int dist2 = abs(minY2 - lastVal);

            if (minY1 < minY2)
            {
                if (dist1 < dist2)
                {
                    useLessVisitor = true;
                }
                else
                {
                    useLessVisitor = false;
                }
            }
            else
            {
                if (dist1 < dist2)
                {
                    useLessVisitor = false;
                }
                else
                {
                    useLessVisitor = true;
                }
            }

            int psToLastDist = abs(y11 - lastVal);
            int peToLastDist = abs(y12 - lastVal);
            if (psToLastDist > peToLastDist)
            {
                bNeedExchangeTerminal = true;
            }
        }
    }

    for (auto iter = startIter; iter != endIter; ++iter)
    {
        auto& edge = iter->edge;
        auto p1 = edge->GetFirstPoint();
        auto p2 = edge->GetLastPoint();
        int dist = 0;

        if (bNeedExchangeTerminal)
        {
            GeoUtility::exchangeSegEnds(edge);
        }

        // horizontal seg projected to y axis
        if (bHorizontalSegs)
        {
            int x1 = p1.x();
            int x2 = p2.x();

            dist = std::min(x1, x2);
        }
        else
        {
            int y1 = p1.y();
            int y2 = p2.y();

            dist = std::min(y1, y2);
        }

        EdgeAndDist edgeAndDist{ (double)dist, edge };
        edgeAndDistVec.push_back(edgeAndDist);
    }

    auto lessVisitor = [](EdgeAndDist& ed1, EdgeAndDist& ed2) { return ed1.dist < ed2.dist; };
    auto moreVisitor = [](EdgeAndDist& ed1, EdgeAndDist& ed2) { return ed1.dist > ed2.dist; };

    //auto distVisitor = useLessVisitor ? lessVisitor : moreVisitor;
    if (useLessVisitor)
    {
        std::sort(edgeAndDistVec.begin(), edgeAndDistVec.end(), lessVisitor);
    }
    else
    {
        std::sort(edgeAndDistVec.begin(), edgeAndDistVec.end(), moreVisitor);
    }
}

void FlyCutRect::sortParallelSegsByDir(EdgePtrs& edges, bool bHorizontalSegs, bool bIncreasing)
{
    auto compareSegments = [bHorizontalSegs, bIncreasing]
    (ElementBase* pEdge1, ElementBase* pEdge2)
        {
            auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEdge1);
            if (!pPolyline1)
            {
                return false;
            }
            int nLen1 = pPolyline1->GetPtListCount();
            if (nLen1 != 2)
            {
                return false;
            }

            auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEdge2);
            if (!pPolyline2)
            {
                return false;
            }
            int nLen2 = pPolyline2->GetPtListCount();
            if (nLen2 != 2)
            {
                return false;
            }

            auto p11 = pPolyline1->GetPtListNode(0);
            auto p12 = pPolyline1->GetPtListNode(1);
            auto p21 = pPolyline2->GetPtListNode(0);
            auto p22 = pPolyline2->GetPtListNode(1);

            if (bHorizontalSegs)
            {
                if (bIncreasing)
                {
                    int val1 = std::min(p11.x(), p12.x());
                    int val2 = std::min(p21.x(), p22.x());
                    return val1 < val2;
                }
                int val1 = std::max(p11.x(), p12.x());
                int val2 = std::max(p21.x(), p22.x());
                return val1 > val2;
            }
            if (bIncreasing)
            {
                int val1 = std::min(p11.y(), p12.y());
                int val2 = std::min(p21.y(), p22.y());
                return val1 < val2;
            }
            int val1 = std::max(p11.y(), p12.y());
            int val2 = std::max(p21.y(), p22.y());
            return val1 > val2;
        };

    std::sort(edges.begin(), edges.end(), compareSegments);
}

double FlyCutRect::calcParallelSegsDist(const MxEdgePtr& seg1, const MxEdgePtr& seg2)
{
    double tol = 2;

    if ((seg1->GetFirstPoint().x() - seg1->GetLastPoint().x()) < tol && (seg2->GetFirstPoint().x() - seg2->
        GetLastPoint().x()) < tol)
    {
        return abs(seg1->GetFirstPoint().x() - seg2->GetLastPoint().x());
    }

    if ((seg1->GetFirstPoint().y() - seg1->GetLastPoint().y()) < tol && (seg2->GetFirstPoint().y() - seg2->
        GetLastPoint().y()) < tol)
    {
        return abs(seg1->GetFirstPoint().y() - seg2->GetLastPoint().y());
    }

    return -1;
}

void FlyCutRect::addMoveEdgePtrs(const MxEdgePtr& edge1, const MxEdgePtr& edge2, bool bSameSideEdgePtrs,
    double maxDistForSmooth)
{
    MxEdgePtr seg = GeoUtility::makeSeg(edge1->GetLastPoint(), edge2->GetFirstPoint());
    addPathEdge(seg);
}

MxShapePtr FlyCutRect::findFirstCuttingShape(ShapePtrs& shapes, START_CUT_POSITION startPos)
{
    MxShapePtr firstShape = nullptr;
    findShapeAtCorner(shapes, startPos, firstShape);

    return firstShape;
}

MxPoint FlyCutRect::findFirstCuttingPoint(MxShapePtr shape)
{
    int s = shape->GetEleListCount();
    if (s == 0)
    {
        return {};
    }

    double minDist = GeoUtility::ptToPtDist(m_origin, shape->GetEleListNode(0)->GetFirstPoint());
    int index = 0;

    auto pPolyline = dynamic_cast<ElePolyPtr>(shape->GetEleListNode(0));
    if (!pPolyline)
    {
        return {};
    }

    int nLen = pPolyline->GetPtListCount();
    for (int i = 1; i < nLen; i++)
    {
        MxPoint pt = pPolyline->GetPtListNode(i);
        double dist = GeoUtility::ptToPtDist(m_origin, pt);
        if (dist < minDist)
        {
            minDist = dist;
            index = i;
        }
    }
    MxPoint ptRes = pPolyline->GetPtListNode(index);
    return ptRes;
}

MxEdgePtr FlyCutRect::findFirstEdgeForDir2(const MxPoint& lastPtOfDir1, EdgePtrs& edges)
{
    for (auto& edge : edges)
    {
        if (GeoUtility::samePoint(edge->GetFirstPoint(), lastPtOfDir1) || GeoUtility::samePoint(
            edge->GetLastPoint(), lastPtOfDir1))
        {
            return edge;
        }
    }

    return {};
}

void FlyCutRect::addEdgePtrsWhenChangeGroup(const MxSegPtr edge1, const MxSegPtr edge2)
{
    double parallelDist = abs(
        GeoUtility::distPtToLine(edge2->GetFirstPoint(), edge1->GetFirstPoint(), edge1->GetLastPoint()));
    double smoothRadius = m_pRectParam->smoothRadius;

    if (parallelDist < m_pRectParam->maxSmoothDist)
    {
        bool bBigGap = parallelDist > 2 * smoothRadius;
        bool bOverlap = false;
        bool isOrthogonal = GeoUtility::isOrthogonal(edge1->GetFirstPoint(), edge1->GetLastPoint());
        if (isOrthogonal)
        {
            bOverlap = GeoUtility::isOverlapOrthogonally(edge1->GetFirstPoint(), edge1->GetLastPoint(),
                edge2->GetFirstPoint(), edge2->GetLastPoint());
        }
        else
        {
            bOverlap = GeoUtility::isOverlap(edge1->GetFirstPoint(), edge1->GetLastPoint(), edge2->GetFirstPoint(),
                edge2->GetLastPoint());
        }

        if (bOverlap)
        {
            EdgePtrs smoothEdgePtrs;
            addSmoothEdgePtrsWhenChangeGroup(edge1, edge2, bBigGap, smoothEdgePtrs);
            addPathEdgePtrs(smoothEdgePtrs);
        }
    }

    //MxEdgePtr seg = GeoUtility::makeSeg(edge1->GetLastPoint(), edge2->GetFirstPoint());
    //addPathEdge(seg);
}

void FlyCutRect::addEdgePtrsWhenChangeGroup(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22)
{
    double parallelDist = abs(GeoUtility::distPtToLine(p21, p11, p12));
    double smoothRadius = m_pRectParam->smoothRadius;

    if (parallelDist < m_pRectParam->maxSmoothDist)
    {
        bool bBigGap = parallelDist > 2 * smoothRadius;
        bool bOverlap = false;
        bool isOrthogonal = GeoUtility::isOrthogonal(p11, p12);
        if (isOrthogonal)
        {
            bOverlap = GeoUtility::isOverlapOrthogonally(p11, p12, p21, p22);
        }
        else
        {
            bOverlap = GeoUtility::isOverlap(p11, p12, p21, p22);
        }

        if (bOverlap)
        {
            EdgePtrs smoothEdgePtrs = addSmoothEdgePtrsWhenChangeGroup(p11, p12, p21, p22, bBigGap);
            addPathEdgePtrs(smoothEdgePtrs);
        }
    }
}

// 5 edges: seg - small arc - big arc - small arc, seg
// for rect
void FlyCutRect::addSmoothEdgePtrsWhenChangeGroup(const MxSegPtr edge1, const MxSegPtr edge2, bool bBigGap,
    EdgePtrs& edges)
{
    auto ps1 = edge1->GetFirstPoint();
    auto pe1 = edge1->GetLastPoint();
    auto ps2 = edge2->GetFirstPoint();
    auto pe2 = edge2->GetLastPoint();

    edges = addSmoothEdgePtrsWhenChangeGroup(ps1, pe1, ps2, pe2, bBigGap);
}

std::vector<ElementBase*> FlyCutRect::addSmoothEdgePtrsWhenChangeGroup(MxPoint ps1, MxPoint pe1, MxPoint ps2,
    MxPoint pe2, bool bBigGap)
{
    std::vector<ElementBase*> results;

    double segLen = m_pRectParam->segLen;
    double smoothRadius = m_pRectParam->smoothRadius;

    GeoDoublePoint seg1Dir = GeoUtility::getNormalOfSeg(ps1, pe1);
    GeoDoublePoint seg2Dir = GeoUtility::getNormalOfSeg(ps2, pe2);

    MxPoint foot1;

    // when two edges don't align, calc the differ.
    MxPoint seg1StartPt = pe1;
    double extrudeDiffer = GeoUtility::parallelSegExtrudeDiffer(ps1, pe1, ps2, pe2);
    double extendLength1 = 0;
    double extendLength2 = 0;
    if (extrudeDiffer)
    {
        extendLength1 = segLen;
        extendLength2 = segLen - extrudeDiffer;
    }
    else
    {
        extendLength2 = segLen;
        extendLength1 = segLen - extrudeDiffer;
    }

    // 1 : seg1
    double tol = 10;
    MxSegPtr seg1 = nullptr;
    MxSegPtr seg2 = nullptr;
    MxPoint seg1EndPt = GeoUtility::extendPt(seg1StartPt, seg1Dir, extendLength1);
    if (extendLength1 > tol)
    {
        seg1 = GeoUtility::makeSeg(seg1StartPt, seg1EndPt);
    }

    // 5: seg2
    MxPoint seg2EndPt = ps2;
    MxPoint seg2StartPt = GeoUtility::extendPt(seg2EndPt, seg2Dir, -extendLength2);
    if (extendLength1 > tol)
    {
        seg2 = GeoUtility::makeSeg(seg2StartPt, seg2EndPt);
    }

    bool edge2OnEdge1Left = GeoUtility::ptOnLineLeft(seg2StartPt, ps1, pe1);

    // add 5 edges
    if (seg1)
    {
        seg1->m_cLaserOpen = 0;
        seg1->setTechType(TECH_FLYCUT_OFF);
        results.push_back(seg1);
    }

    if (bBigGap && smoothRadius > 0 && !GeoUtility::samePoint(seg1StartPt, seg1EndPt))
    {
        // 2: arc1
        ElementArc* arc1 = nullptr;
        if (smoothRadius && !GeoUtility::samePoint(seg1StartPt, seg1EndPt))
        {
            arc1 = GeoUtility::calcQuarterArc(seg1StartPt, seg1EndPt, smoothRadius, edge2OnEdge1Left, true);
        }

        // 4: arc2
        ElementArc* arc2 = nullptr;
        if (smoothRadius && !GeoUtility::samePoint(seg2StartPt, seg2EndPt))
        {
            arc2 = GeoUtility::calcQuarterArc(seg2StartPt, seg2EndPt, smoothRadius, edge2OnEdge1Left, false);
        }

        // 3: big arc or seg
        //MxEdgePtr bigArc;
        //GeoUtility::calcArcByTangents(arc1End, arc2Start, rotatedVec, rotatedVec2, bigArc);
        MxEdgePtr bigArc = nullptr;
        if (arc1 && arc2)
        {
            bigArc = GeoUtility::makeSeg(arc1->GetLastPoint(), arc2->GetFirstPoint());
        }

        if (arc1)
        {
            arc1->m_cLaserOpen = 0;
            arc1->setTechType(TECH_FLYCUT_OFF);
        }
        bigArc->m_cLaserOpen = 0;
        if (arc2)
        {
            arc2->m_cLaserOpen = 0;
            arc2->setTechType(TECH_FLYCUT_OFF);
        }

        if (arc1)
        {
            results.push_back(arc1);
        }
        results.push_back(bigArc);
        if (arc2)
        {
            results.push_back(arc2);
        }
    }
    else
    {
        // 3: one middle arc
        MxPoint center{ (seg1EndPt.x() + seg2StartPt.x()) / 2, (seg1EndPt.y() + seg2StartPt.y()) / 2 };
        double r = GeoUtility::ptToPtDist(seg1EndPt, seg2StartPt) / 2;
        bool ccw = edge2OnEdge1Left;
        ElementArc* arc = GeoUtility::makeArc(center, seg1EndPt, seg2StartPt, r, ccw);

        arc->m_cLaserOpen = 0;
        arc->setTechType(TECH_FLYCUT_OFF);
        results.push_back(arc);
    }

    if (seg2)
    {
        seg2->m_cLaserOpen = 0;
        seg2->setTechType(TECH_FLYCUT_OFF);
        results.push_back(seg2);
    }

    return results;
}

// edge1 : last edge of axis1
// edge2 : first edge of axis2
void FlyCutRect::addSmoothEdgePtrsWhenChangeAxis(const MxEdgePtr edge1, const MxEdgePtr edge2, EdgePtrs& edges)
{
    auto pSeg1 = dynamic_cast<MxSegPtr>(edge1);
    auto pSeg2 = dynamic_cast<MxSegPtr>(edge2);

    if (pSeg1 && pSeg2)
    {
        auto p11 = pSeg1->GetPtListNode(0);
        auto p12 = pSeg1->GetPtListNode(1);
        auto p21 = pSeg2->GetPtListNode(0);
        auto p22 = pSeg2->GetPtListNode(1);

        edges = addSmoothEdgePtrsWhenChangeAxis(p11, p12, p21, p22);
    }
}

std::vector<ElementBase*> FlyCutRect::addSmoothEdgePtrsWhenChangeAxis(MxPoint p11, MxPoint p12, MxPoint p21,
    MxPoint p22)
{
    MxPoint dir1 = GeoUtility::getDir(p11, p12);
    MxPoint dir2 = GeoUtility::getDir(p21, p22);

    MxPoint farPtOnEdge2 = p21;

    if (GeoUtility::samePoint(p12, p21))
    {
        dir2 = GeoUtility::reverseDir(dir2);
        farPtOnEdge2 = p22;
    }
    else
    {
        //TODO
        // reverse dir1?
    }

    GeoDoublePoint normalizedDir1 = GeoUtility::normalize(dir1);
    GeoDoublePoint normalizedDir2 = GeoUtility::normalize(dir2);

    //double segLen = 0.5 * DATA_UNIT;
    double segLen = 1 * DATA_UNIT;

    auto seg1End = GeoUtility::extendPt(p12, normalizedDir1, segLen);
    MxEdgePtr seg1 = GeoUtility::makeSeg(p12, seg1End);

    auto seg2Start = GeoUtility::extendPt(p12, normalizedDir2, segLen);
    MxEdgePtr seg2 = GeoUtility::makeSeg(seg2Start, p12);

    double pe1ToPCDeltaX = normalizedDir1.x * segLen + normalizedDir2.x * segLen;
    double pe1ToPCDeltaY = normalizedDir1.y * segLen + normalizedDir2.y * segLen;
    MxPoint arcCenter{ static_cast<int>(p12.x() + pe1ToPCDeltaX), static_cast<int>(p12.y() + pe1ToPCDeltaY) };
    auto arcStart = seg1->GetLastPoint();
    auto arcEnd = seg2->GetFirstPoint();
    bool onLeft = GeoUtility::ptOnLineLeft(p11, p12, farPtOnEdge2);
    MxEdgePtr arc = GeoUtility::makeArc(arcCenter, arcStart, arcEnd, segLen, !onLeft);

    seg1->setTechType(TECH_FLYCUT_OFF);
    arc->setTechType(TECH_FLYCUT_OFF);
    seg2->setTechType(TECH_FLYCUT_OFF);

    std::vector<ElementBase*> edges;
    edges.push_back(seg1);
    edges.push_back(arc);
    edges.push_back(seg2);

    return edges;
}

void FlyCutRect::calcLocalCoordSystem(MxShapePtr shape)
{
    if (!shape) {
        LOG_ERROR("calcLocalCoordSystem: shape is null");
        return;
    }
    
    if (shape->GetEleListCount() != 1)
    {
        LOG_WARNING("calcLocalCoordSystem: shape element count is not 1, got " << shape->GetEleListCount());
        return;
    }
    auto pPolyline = dynamic_cast<ElementPolyline*>(shape->GetEleListNode(0));
    if (!pPolyline) {
        LOG_ERROR("calcLocalCoordSystem: failed to cast to polyline");
        return;
    }
    
    if (pPolyline->GetPtListCount() != 5)
    {
        LOG_WARNING("calcLocalCoordSystem: polyline point count is not 5, got " << pPolyline->GetPtListCount());
        return;
    }

    MxPoint pt1 = pPolyline->GetPtListNode(0);
    MxPoint pt2 = pPolyline->GetPtListNode(1);

    double tol = 2;
    double deltaX1 = abs(pt1.x() - pt2.x());
    double deltaY1 = abs(pt1.y() - pt2.y());

    if (deltaX1 < tol || deltaY1 < tol)
    {
        // x axis
        m_axis1.A = 0;
        m_axis1.B = 1;
        m_axis1.B = 0;
        m_axis1.dir = { 1, 0 };
        m_axis1.pt1 = { 0, 0 };
        m_axis1.pt2 = { 1, 0 };
        m_axis1.dirType = AXIS_X;
        m_axis1.rootAB = 1;

        // y axis
        m_axis2.A = 1;
        m_axis2.B = 0;
        m_axis2.B = 0;
        m_axis2.dir = { 0, 1 };
        m_axis2.pt1 = { 0, 0 };
        m_axis2.pt2 = { 0, 1 };
        m_axis2.dirType = AXIS_Y;
        m_axis2.rootAB = 1;
    }
    else
    {
#if 0
        auto& lastEdge = m_shapes[0]->m_ElementList[1];
        auto ps2 = lastEdge->GetFirstPoint();
        auto pe2 = lastEdge->GetLastPoint();
        double deltaX2 = abs(ps2.x() - pe2.x());
        double deltaY2 = abs(ps2.y() - pe2.y());

        MxPoint center = findShapePtrsCenter();
        MxPoint dir1{ pe1.x() - ps1.x(), pe1.y() - ps1.y() };
        MxPoint dir2{ ps2.x() - pe2.x(), ps2.y() - pe2.y() };
        MxPoint dirToCenter{ center.x() - ps1.x(), center.y() - ps1.y() };

        double crossVal = GeoUtility::crossProduct(dir1, dirToCenter);
        if (crossVal > 0)
        {
            dir1 = GeoUtility::reverseDir(dir1);
        }

        // 目的：局部坐标系的两个轴的正向所围的区域，涵盖所有的图形。局部坐标系的原点在起始切割点位置附近。两轴与矩形分别平行
        MxPoint oldOrigin = ps1;
        double extendDist = -1000;
        MxPoint newOrigin = GeoUtility::extendPt(oldOrigin, dirToCenter, extendDist);
        MxPoint newPtOnDir1 = newOrigin + dir1;
        MxPoint newPtOnDir2 = newOrigin + dir2;

        m_origin = newOrigin;
        m_axis1 = GeoUtility::twoPtsToLine(newOrigin, newPtOnDir1);
        m_axis2 = GeoUtility::twoPtsToLine(newOrigin, newPtOnDir2);
#endif
    }
}

LineGeneral FlyCutRect::moveLine(LineGeneral& line, const MxPoint& moveToPoint)
{
    MxPoint newPt1 = moveToPoint;
    MxPoint newPt2 = { moveToPoint.x() + line.dir.x(), moveToPoint.y() + line.dir.y() };

    LineGeneral movedLine = GeoUtility::twoPtsToLine(newPt1, newPt2);

    return movedLine;
}

MxPoint FlyCutRect::findShapePtrsCenter()
{
    if (m_shapes.empty())
    {
        return {};
    }

    auto rect1 = m_shapes[0]->CalcRect();
    int minX = rect1.Xmin;
    int minY = rect1.Ymin;
    int maxX = rect1.Xmax;
    int maxY = rect1.Ymax;

    for (size_t i = 0; i < m_shapes.size(); i++)
    {
        auto& shape = m_shapes[i];
        auto rect2 = shape->CalcRect();

        int x1 = rect2.Xmin;
        int x2 = rect2.Xmax;
        int y1 = rect2.Ymin;
        int y2 = rect2.Ymax;

        if (x1 < minX)
        {
            minX = x1;
        }
        if (x2 < minX)
        {
            minX = x2;
        }

        if (y1 < minY)
        {
            minY = y1;
        }
        if (y2 < minY)
        {
            minY = y2;
        }
    }

    return MxPoint{ (minX + maxX) / 2, (minY + maxY) / 2 };
}

void FlyCutRect::flyCutRectMatrix(std::vector<int> xVec, std::vector<int> yVec, bool bCoEdgeMatrix,
    START_CUT_POSITION startPos)
{
    sort(xVec.begin(), xVec.end());
    sort(yVec.begin(), yVec.end());

    flyCutRectMatrixInner();

    flyCutRectMatrixHorizontally(xVec, yVec, bCoEdgeMatrix, startPos);
    flyCutRectMatrixWhenChangeAxis(xVec, yVec, bCoEdgeMatrix, startPos);
    flyCutRectMatrixVertically(xVec, yVec, bCoEdgeMatrix, startPos);
}

void FlyCutRect::flyCutRectMatrixInner()
{
    std::set<int> pcxSet;
    std::set<int> pcySet;

    int tol = 100;
    for (auto pCurve : m_shapes)
    {
        auto r = pCurve->CalcRect();
        auto pc = r.CenterPoint();

        pcxSet.insert((pc.x() / tol) * tol);
        pcySet.insert((pc.y() / tol) * tol);
    }

    std::vector<int> pcxVec{ pcxSet.begin(), pcxSet.end() };
    std::vector<int> pcyVec{ pcySet.begin(), pcySet.end() };
    sort(pcxVec.begin(), pcxVec.end());
    sort(pcyVec.begin(), pcyVec.end());

    size_t xSize = pcxVec.size();
    size_t ySize = pcyVec.size();

    std::vector<MxPoint> sortedPCList;
    if (m_startPos == LEFT_BOT)
    {
        for (size_t i = 0; i < ySize; i++)
        {
            if (i % 2 == 0)
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
            else
            {
                for (int j = (int)(xSize - 1); j >= 0; j--)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
        }
    }
    else if (m_startPos == RIGHT_BOT)
    {
        for (size_t i = 0; i < ySize; i++)
        {
            if (i % 2 == 0)
            {
                for (int j = xSize - 1; j >= 0; j--)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
            else
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
        }
    }
    else if (m_startPos == LEFT_TOP)
    {
        for (int i = ySize - 1; i >= 0; i--)
        {
            // top line
            if ((ySize % 2 == 0 && i % 2 == 1) || (ySize % 2 == 1 && i % 2 == 0))
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
            else
            {
                for (int j = xSize - 1; j >= 0; j--)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
        }
    }
    else if (m_startPos == RIGHT_TOP)
    {
        for (int i = ySize - 1; i >= 0; i--)
        {
            // top line
            if ((ySize % 2 == 0 && i % 2 == 1) || (ySize % 2 == 1 && i % 2 == 0))
            {
                for (int j = xSize - 1; j >= 0; j--)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
            else
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    sortedPCList.push_back({ pcxVec[j], pcyVec[i] });
                }
            }
        }
    }

    std::vector<MxShapePtr> sortedShapes;
    std::vector<std::vector<Curve*>> sortedInnerCurves;

    for (const auto& pc : sortedPCList)
    {
        int x = pc.x();
        int y = pc.y();

        for (size_t i = 0; i < m_shapes.size(); i++)
        {
            auto s = m_shapes[i];
            auto r = s->CalcRect();
            auto tmpPC = r.CenterPoint();

            int x2 = tmpPC.x();
            int y2 = tmpPC.y();

            if (abs(x - x2) < tol && abs(y - y2) < tol)
            {
                sortedShapes.push_back(m_shapes[i]);
                sortedInnerCurves.push_back(m_innerCurves[i]);
                break;
            }
        }
    }

    m_shapes = sortedShapes;
    m_innerCurves = sortedInnerCurves;

    for (auto& curveList : m_innerCurves)
    {
        for (auto& c : curveList)
        {
            auto pClone = c->Clone();
            m_clonedInnerDrawings.push_back(pClone);
        }
    }
}

void FlyCutRect::flyCutRectMatrixHorizontally(std::vector<int> xVec, std::vector<int> yVec,
    bool bCoEdgeMatrix, START_CUT_POSITION startPos)
{
    size_t xSize = xVec.size();
    size_t ySize = yVec.size();
    if (xSize == 0 || ySize == 0)
    {
        return;
    }

    //double maxSmoothDist = m_pRectParam->maxSmoothDist;
    //double smoothRadius = m_pRectParam->smoothRadius;
    //double segLen = m_pRectParam->segLen;
    int smoothDir = -1;

    int minX = xVec.front();
    int maxX = xVec.back();

    if (startPos == LEFT_BOT)
    {
        for (size_t i = 0; i < ySize; i++)
        {
            bool bOddLevel = (i % 2 == 1);
            int y = yVec[i];

            // smooth
            if (i > 0)
            {
                int lastY = yVec[i - 1];
                //int dist = abs(lastY - y);

                int curX = bOddLevel ? maxX : minX;
                smoothDir = bOddLevel ? 3 : 1;

                MxPoint p1{ curX, lastY };
                MxPoint p2{ curX, y };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // left to right
            if (!bOddLevel)
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int x1 = xVec[j];
                    if (j + 1 >= xVec.size())
                    {
                        break;
                    }

                    int x2 = xVec[j + 1];

                    if (true)
                    {
                        addOrthogonalPathEdge(x1, y, x2, y);
                    }
                    //else
                    //{
                    //    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    //    pLightOnSeg->m_cLaserOpen = 1;
                    //    pLightOnSeg->setTechType( TECH_MOVE;

                    //    addPathEdge(pLightOnSeg);
                    //}
                }
            }
            // right to left
            else
            {
                for (int j = xSize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int x2 = xVec[j - 1];

                    addOrthogonalPathEdge(x1, y, x2, y);
                }
            }
        }

        return;
    }

    if (startPos == RIGHT_BOT)
    {
        for (size_t i = 0; i < ySize; i++)
        {
            bool bOddLevel = (i % 2 == 1);
            int y = yVec[i];

            // smooth
            if (i > 0)
            {
                int lastY = yVec[i - 1];
                //int dist = abs(lastY - y);

                int curX = bOddLevel ? minX : maxX;
                smoothDir = bOddLevel ? 1 : 3;

                MxPoint p1{ curX, lastY };
                MxPoint p2{ curX, y };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // right to left
            if (!bOddLevel)
            {
                for (int j = xSize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int x2 = xVec[j - 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
            // left to right
            else
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j + 1 >= xVec.size())
                    {
                        break;
                    }
                    int x2 = xVec[j + 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
        }

        return;
    }

    if (startPos == LEFT_TOP)
    {
        for (int i = ySize - 1; i >= 0; i--)
        {
            bool bOddLevel = (abs((int)(i - ySize - 1)) % 2 == 1);

            int y = yVec[i];

            // smooth
            if (i < ySize - 1)
            {
                int lastY = yVec[i + 1];
                //int dist = abs(lastY - y);

                int curX = bOddLevel ? maxX : minX;
                smoothDir = bOddLevel ? 3 : 1;

                MxPoint p1{ curX, lastY };
                MxPoint p2{ curX, y };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // right to left
            if (bOddLevel)
            {
                for (int j = xSize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int x2 = xVec[j - 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
            // left to right
            else
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j + 1 >= xVec.size())
                    {
                        break;
                    }
                    int x2 = xVec[j + 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
        }

        return;
    }

    if (startPos == RIGHT_TOP)
    {
        for (int i = ySize - 1; i >= 0; i--)
        {
            bool bOddLevel = (abs(int(i - ySize - 1)) % 2 == 1);
            int y = yVec[i];

            // smooth
            if (i < ySize - 1)
            {
                int lastY = yVec[i + 1];
                //int dist = abs(lastY - y);

                int curX = bOddLevel ? minX : maxX;
                smoothDir = bOddLevel ? 1 : 3;

                MxPoint p1{ curX, lastY };
                MxPoint p2{ curX, y };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // left to right
            if (bOddLevel)
            {
                for (size_t j = 0; j < xSize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j + 1 >= xVec.size())
                    {
                        break;
                    }
                    int x2 = xVec[j + 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
            // right to left
            else
            {
                for (int j = xSize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int x1 = xVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int x2 = xVec[j - 1];

                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y, x2, y);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);

                    addPathEdge(pLightOnSeg);
                }
            }
        }
    }
}

void FlyCutRect::flyCutRectMatrixWhenChangeAxis(std::vector<int> xVec, std::vector<int> yVec, bool bCoEdgeMatrix,
    START_CUT_POSITION startPos)
{
    MxPoint p11;
    MxPoint p12;
    MxPoint p21;
    MxPoint p22;

    int minX = xVec.front();
    int maxX = xVec.back();
    int minY = yVec.front();
    int maxY = yVec.back();

    size_t xSize = xVec.size();
    size_t ySize = yVec.size();

    int secondMinX = xVec[1];
    int secondMaxX = xVec[xSize - 2];

    int secondMinY = yVec[1];
    int secondMaxY = yVec[ySize - 2];

    bool oddHorizontalSeg = (ySize % 2 == 1);

    if ((!bCoEdgeMatrix && startPos == LEFT_BOT) ||
        (bCoEdgeMatrix && startPos == LEFT_BOT && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == RIGHT_BOT && oddHorizontalSeg))
    {
        // left top corner
        p11.setX(secondMinX);
        p11.setY(maxY);
        p12.setX(minX);
        p12.setY(maxY);

        p21 = p12;
        p22.setX(minX);
        p22.setY(secondMaxY);
    }
    else if ((!bCoEdgeMatrix && startPos == RIGHT_BOT) ||
        (bCoEdgeMatrix && startPos == RIGHT_BOT && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == LEFT_BOT && oddHorizontalSeg))
    {
        // right top corner
        p11.setX(secondMaxX);
        p11.setY(maxY);
        p12.setX(maxX);
        p12.setY(maxY);

        p21 = p12;
        p22.setX(maxX);
        p22.setY(secondMaxY);
    }
    else if ((!bCoEdgeMatrix && startPos == LEFT_TOP) ||
        (bCoEdgeMatrix && startPos == LEFT_TOP && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == RIGHT_TOP && oddHorizontalSeg))
    {
        // left bot corner
        p11.setX(secondMinX);
        p11.setY(minY);
        p12.setX(minX);
        p12.setY(minY);

        p21 = p12;
        p22.setX(minX);
        p22.setY(secondMinY);
    }
    else if ((!bCoEdgeMatrix && startPos == RIGHT_TOP) ||
        (bCoEdgeMatrix && startPos == RIGHT_TOP && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == LEFT_TOP && oddHorizontalSeg))
    {
        // right bot corner
        p11.setX(secondMaxX);
        p11.setY(minY);
        p12.setX(maxX);
        p12.setY(minY);

        p21 = p12;
        p22.setX(maxX);
        p22.setY(secondMinY);
    }

    auto edges = addSmoothEdgePtrsWhenChangeAxis(p11, p12, p21, p22);
    addPathEdgePtrs(edges);
}

void FlyCutRect::flyCutRectMatrixVertically(std::vector<int> xVec, std::vector<int> yVec,
    bool bCoEdgeMatrix, START_CUT_POSITION startPos)
{
    size_t xSize = xVec.size();
    size_t ySize = yVec.size();

    int smoothDir = -1;

    int minY = yVec.front();
    int maxY = yVec.back();

    bool oddHorizontalSeg = (ySize % 2 == 1);

    // current pos : left top
    if ((!bCoEdgeMatrix && startPos == LEFT_BOT) ||
        (bCoEdgeMatrix && startPos == LEFT_BOT && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == RIGHT_BOT && oddHorizontalSeg))
    {
        for (size_t i = 0; i < xSize; i++)
        {
            bool bOddLevel = (i % 2 == 1);
            int x = xVec[i];

            // smooth
            if (i > 0)
            {
                int lastX = xVec[i - 1];
                //int dist = abs(lastX - x);

                int curY = bOddLevel ? minY : maxY;
                smoothDir = bOddLevel ? 2 : 4;

                MxPoint p1{ lastX, curY };
                MxPoint p2{ x, curY };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // top to bot
            if (!bOddLevel)
            {
                for (int j = ySize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int y2 = yVec[j - 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
            // bot to top
            else
            {
                for (size_t j = 0; j < ySize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j + 1 >= yVec.size())
                    {
                        break;
                    }
                    int y2 = yVec[j + 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
        }

        return;
    }

    // current pos : right top
    if ((!bCoEdgeMatrix && startPos == RIGHT_BOT) ||
        (bCoEdgeMatrix && startPos == RIGHT_BOT && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == LEFT_BOT && oddHorizontalSeg))
    {
        for (int i = xSize - 1; i >= 0; i--)
        {
            bool bOddLevel = (abs((int)(i - (xSize - 1))) % 2 == 1);

            int x = xVec[i];

            if (i < xSize - 1 && i >= 0)
            {
                int lastX = xVec[i + 1];
                //int dist = abs(lastX - x);

                int curY = bOddLevel ? minY : maxY;
                smoothDir = bOddLevel ? 2 : 4;

                MxPoint p1{ lastX, curY };
                MxPoint p2{ x, curY };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // top to bot
            if (!bOddLevel)
            {
                for (size_t j = ySize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int y2 = yVec[j - 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
            // bot to top
            else
            {
                for (size_t j = 0; j < ySize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j + 1 >= yVec.size())
                    {
                        break;
                    }
                    int y2 = yVec[j + 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
        }

        return;
    }

    // current pos : left bot
    if ((!bCoEdgeMatrix && startPos == LEFT_TOP) ||
        (bCoEdgeMatrix && startPos == LEFT_TOP && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == RIGHT_TOP && oddHorizontalSeg))
    {
        for (size_t i = 0; i < xSize; i++)
        {
            bool bOddLevel = (i % 2 == 1);
            int x = xVec[i];

            // smooth
            if (i > 0)
            {
                int lastX = xVec[i - 1];
                //int dist = abs(lastX - x);

                int curY = bOddLevel ? maxY : minY;
                smoothDir = bOddLevel ? 4 : 2;

                MxPoint p1{ lastX, curY };
                MxPoint p2{ x, curY };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // bot to top
            if (!bOddLevel)
            {
                for (size_t j = 0; j < ySize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j + 1 >= yVec.size())
                    {
                        break;
                    }
                    int y2 = yVec[j + 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
            // top to bot
            else
            {
                for (int j = ySize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int y2 = yVec[j - 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
        }

        return;
    }

    // current pos : right bot
    if ((!bCoEdgeMatrix && startPos == RIGHT_TOP) ||
        (bCoEdgeMatrix && startPos == RIGHT_TOP && !oddHorizontalSeg) ||
        (bCoEdgeMatrix && startPos == LEFT_TOP && oddHorizontalSeg))
    {
        for (int i = xSize - 1; i >= 0; i--)
        {
            int x = xVec[i];
            bool bOddLevel = (abs((int)(i - (xSize - 1))) % 2 == 1);

            // smooth
            if (i < xSize - 1)
            {
                int lastX = xVec[i + 1];
                //int dist = abs(lastX - x);

                int curY = bOddLevel ? maxY : minY;
                smoothDir = bOddLevel ? 4 : 2;

                MxPoint p1{ lastX, curY };
                MxPoint p2{ x, curY };
                smoothWhenChangeGroup(p1, p2, smoothDir);
            }

            // bot to top
            if (!bOddLevel)
            {
                for (size_t j = 0; j < ySize; j++)
                {
                    if (!bCoEdgeMatrix && j % 2 == 1)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j + 1 >= yVec.size())
                    {
                        break;
                    }
                    int y2 = yVec[j + 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
            // top to bot
            else
            {
                for (int j = ySize - 1; j > 0; j--)
                {
                    if (!bCoEdgeMatrix && j % 2 == 0)
                    {
                        continue;
                    }

                    int y1 = yVec[j];

                    if (j - 1 < 0)
                    {
                        break;
                    }
                    int y2 = yVec[j - 1];

                    addOrthogonalPathEdge(x, y1, x, y2);
                }
            }
        }
    }
}

void FlyCutRect::smoothWhenChangeGroup(MxPoint p1, MxPoint p2, int smoothDir)
{
    MxPoint p11;
    MxPoint p12;
    MxPoint p21;
    MxPoint p22;

    int ext = 10 * DATA_UNIT;

    if (1 == smoothDir)
    {
        p11.setX(p1.x() + ext);
        p11.setY(p1.y());
        p12 = p1;

        p21 = p2;
        p22.setX(p2.x() + ext);
        p22.setY(p2.y());
    }
    else if (3 == smoothDir)
    {
        p11.setX(p1.x() - ext);
        p11.setY(p1.y());
        p12 = p1;

        p21 = p2;
        p22.setX(p2.x() - ext);
        p22.setY(p2.y());
    }
    else if (2 == smoothDir)
    {
        p11.setX(p1.x());
        p11.setY(p1.y() + ext);
        p12 = p1;

        p21 = p2;
        p22.setX(p2.x());
        p22.setY(p2.y() + ext);
    }
    else if (4 == smoothDir)
    {
        p11.setX(p1.x());
        p11.setY(p1.y() - ext);
        p12 = p1;

        p21 = p2;
        p22.setX(p2.x());
        p22.setY(p2.y() - ext);
    }

    addEdgePtrsWhenChangeGroup(p11, p12, p21, p22);
}

void FlyCutRect::prepare(std::vector<Curve*>& rectCurves, std::vector<std::vector<Curve*>>& innerCurves)
{
    LOG_INFO("FlyCutRect::prepare called with " << rectCurves.size() << " rect curves");
    
    if (rectCurves.empty()) {
        LOG_WARNING("prepare: rectCurves is empty");
        return;
    }
    
    m_shapes = rectCurves;
    m_innerCurves = innerCurves;

    m_rect = BusinessUtility::calcRect(m_shapes);

    if (m_pCurve == nullptr)
    {
        m_pCurve = new Curve();
    }
    else
    {
        m_pCurve->ClearEleList();
    }

    calcStartPos();
    
    LOG_INFO("FlyCutRect::prepare completed");
}

void FlyCutRect::collectMicroConnectedEdges(std::vector<Curve*>& rectCurves, Curve* pFirstRect)
{
    int c = 0;
    int c1 = 0;
    int c2 = 0;

    int nEle = pFirstRect->GetEleListCount();
    if (nEle > 0)
    {
        for (auto rectCurve : rectCurves)
        {
            int n = rectCurve->GetEleListCount();
            for (size_t i = 0; i < n; i++)
            {
                auto pElement = rectCurve->GetEleListNode(i);

                if (pElement->getTechType() != TECH_MICRO)
                {
                    continue;
                }

                if (pElement->getElementType() != ELEMENT_POLYLINE)
                {
                    continue;
                }

                auto pPoly = dynamic_cast<ElePolyPtr>(pElement);
                if (!pPoly || pPoly->GetPtListCount() < 2)
                {
                    continue;
                }

                c++;
                MxPoint firstPt = pPoly->GetPtListNode(0);
                if (GeoUtility::isHorizontal(pPoly))
                {
                    c1++;
                    m_horizontcalMicroConnectedEdges[firstPt.y()].push_back(pPoly);
                }
                else if (GeoUtility::isVertical(pPoly))
                {
                    c2++;
                    m_veriticalMicroConnectedEdges[firstPt.x()].push_back(pPoly);
                }
            }
        }
    }
}

bool FlyCutRect::handleFullMatrixCase(std::vector<Curve*>& rectCurves,
    std::vector<std::vector<Curve*>>& innerCurves,
    Curve* pFirstRect, std::shared_ptr<FlyCutParam> pParam)
{
    collectMicroConnectedEdges(rectCurves, pFirstRect);

    return flyCutRect();
}

bool FlyCutRect::handleDisalignedCase(std::vector<Curve*>& rectCurves,
    std::vector<std::vector<Curve*>>& innerCurves,
    Curve* pFirstRect, std::shared_ptr<FlyCutParam> pParam)
{
    MxShapePtr firstShape = findFirstCuttingShape(m_shapes, m_startPos);
    if (!firstShape)
    {
        return false;
    }
    calcLocalCoordSystem(firstShape);
    MxPoint startPoint1 = findFirstCuttingPoint(firstShape);

    // 2. break edges to groups
    EdgePtrs horizontalEdgeGroup;
    EdgePtrs verticalEdgeGroup;
    breakRectsToEdgeGroupsByParallel(m_shapes, horizontalEdgeGroup, verticalEdgeGroup);

    // 3. sort and cut for horizontal group
    bool bHorizontalSegs = true;
    WithDistEdgeMatrix horizontalEdgePtrsWithDistByLevel;
    sortParallelSegsByDist(horizontalEdgeGroup, m_startPos, startPoint1,
        horizontalEdgePtrsWithDistByLevel, bHorizontalSegs);

    // horizontal
    if (!cutByLevel(horizontalEdgePtrsWithDistByLevel))
    {
        return false;
    }

    // 4. add smooth edges when change direction
    MxEdgePtr lastEdgeOfDir1;
    if (!getLastPathEdge(lastEdgeOfDir1))
    {
        return false;
    }
    m_lastEdgeOfDir1 = lastEdgeOfDir1;
    MxPoint startPoint2 = lastEdgeOfDir1->GetLastPoint();
    EdgePtrs smoothEdgePtrsWhenChangeAxis;

    MxPoint lastPtOfDir1 = lastEdgeOfDir1->GetLastPoint();
    MxEdgePtr firstEdgeOfDir2 = findFirstEdgeForDir2(lastPtOfDir1, verticalEdgeGroup);
    // 换轴处可能不在整个图形的起始切割点附近，需要重新计算轴2
    m_axis2 = GeoUtility::twoPtsToLine(firstEdgeOfDir2->GetFirstPoint(), firstEdgeOfDir2->GetLastPoint());

    // 5. sort for vertical group
    bHorizontalSegs = false;
    WithDistEdgeMatrix verticalEdgePtrsWithDistByLevel;
    START_CUT_POSITION veticalStartPos = LEFT_TOP;
    auto p1 = GeoUtility::getRectCorner(m_rect, 1);
    auto p2 = GeoUtility::getRectCorner(m_rect, 2);
    auto p3 = GeoUtility::getRectCorner(m_rect, 3);
    auto p4 = GeoUtility::getRectCorner(m_rect, 4);
    double dist1 = GeoUtility::ptToPtDist(lastPtOfDir1, p1);
    double dist2 = GeoUtility::ptToPtDist(lastPtOfDir1, p2);
    double dist3 = GeoUtility::ptToPtDist(lastPtOfDir1, p3);
    double dist4 = GeoUtility::ptToPtDist(lastPtOfDir1, p4);
    std::vector<double> distVec = { dist1, dist2, dist3, dist4 };
    auto result = std::minmax_element(distVec.begin(), distVec.end());
    auto min_index = std::distance(distVec.begin(), result.first);

    if (min_index == 1)
    {
        veticalStartPos = LEFT_TOP;
    }
    else if (min_index == 2)
    {
        veticalStartPos = LEFT_BOT;
    }
    else if (min_index == 3)
    {
        veticalStartPos = RIGHT_BOT;
    }
    else if (min_index == 4)
    {
        veticalStartPos = RIGHT_TOP;
    }

    sortParallelSegsByDist(verticalEdgeGroup, veticalStartPos, startPoint2, verticalEdgePtrsWithDistByLevel,
        bHorizontalSegs);

    addSmoothEdgePtrsWhenChangeAxis(lastEdgeOfDir1, firstEdgeOfDir2, smoothEdgePtrsWhenChangeAxis);
    addPathEdgePtrs(smoothEdgePtrsWhenChangeAxis);

    // 6. cut for vertical group
    if (!cutByLevel(verticalEdgePtrsWithDistByLevel, true))
    {
        return false;
    }

    return true;
}

void FlyCutRect::calcStartPos()
{
    // 1. prepare
    START_CUT_POSITION startPos = NONE;
    auto pos = m_pRectParam->startPosition;
    if (POS_LEFT_TOP == pos)
    {
        startPos = LEFT_TOP;
    }
    else if (POS_RIGHT_TOP == pos)
    {
        startPos = RIGHT_TOP;
    }
    else if (POS_LEFT_BOT == pos)
    {
        startPos = LEFT_BOT;
    }
    else if (POS_RIGHT_BOT == pos)
    {
        startPos = RIGHT_BOT;
    }

    m_startPos = startPos;
}

bool FlyCutRect::isBetween(const MxPoint& p1, const MxPoint& p2, const MxPoint& pt, bool byX)
{
    if (byX)
    {
        double minX = std::fmin(p1.x(), p2.x());
        double maxX = std::fmax(p1.x(), p2.x());
        return (pt.x() > minX && pt.x() < maxX);
    }
    double minY = std::fmin(p1.y(), p2.y());
    double maxY = std::fmax(p1.y(), p2.y());

    return (pt.y() > minY && pt.y() < maxY);
}

void FlyCutRect::reverseSegs(EdgePtrs& segs)
{
    std::reverse(segs.begin(), segs.end());

    for (auto& seg : segs)
    {
        MxPoint temp = seg->GetFirstPoint();
        seg->GetFirstPoint() = seg->GetLastPoint();
        seg->GetLastPoint() = temp;
    }
}

bool FlyCutRect::flyCutRect()
{
    std::set<int> xSet;
    std::set<int> ySet;
    for (auto pCurve : m_shapes)
    {
        auto r = pCurve->CalcRect();
        xSet.insert(r.Xmax);
        xSet.insert(r.Xmin);
        ySet.insert(r.Ymax);
        ySet.insert(r.Ymin);
    }

    std::vector<CDraw*> shapes{ m_shapes.begin(), m_shapes.end() };
    std::vector<ElePolyPtr> polys;
    bool bCoEdgeMatrix = GeoUtility::isCoEdgeMatrix(shapes, polys);

    std::vector<int> xVec{ xSet.begin(), xSet.end() };
    std::vector<int> yVec{ ySet.begin(), ySet.end() };

    flyCutRectMatrix(xVec, yVec, bCoEdgeMatrix, m_startPos);

    return true;
}

void FlyCutRect::addOrthogonalPathEdge(int x1, int y1, int x2, int y2)
{
    int tol = 5;

    // vertical
    if (abs(x1 - x2) < tol)
    {
        bool found = m_veriticalMicroConnectedEdges.find(x1) != m_veriticalMicroConnectedEdges.end();

        if ((m_pRectParam->keepMicroConnection && found) || !found)
        {
            ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, x2, y2);
            pLightOnSeg->m_cLaserOpen = 1;
            pLightOnSeg->setTechType(TECH_MOVE);

            addPathEdge(pLightOnSeg);
            return;
        }

        int minY = std::min(y1, y2);
        int maxY = std::max(y1, y2);

        auto& microEdges = m_veriticalMicroConnectedEdges[x1];

        std::vector<std::pair<int, int>> embededYPairs;

        for (auto pSeg : microEdges)
        {
            auto p1 = pSeg->GetPtListNode(0);
            auto p2 = pSeg->GetPtListNode(1);

            int tmpY1 = p1.y();
            int tmpY2 = p2.y();

            int tmpMinY = std::min(tmpY1, tmpY2);
            int tmpMaxY = std::max(tmpY1, tmpY2);

            if (GeoUtility::isBetween(tmpMinY, tmpMaxY, minY, maxY))
            {
                if (y1 < y2)
                {
                    embededYPairs.push_back({ tmpMinY, tmpMaxY });
                }
                else
                {
                    embededYPairs.push_back({ tmpMaxY, tmpMinY });
                }
            }
        }

        if (embededYPairs.empty())
        {
            return;
        }

        if (y1 < y2)
        {
            auto visitor = [](const std::pair<int, int>& pair1, const std::pair<int, int>& pair2)
                {
                    return pair1.first < pair2.first;
                };
            std::sort(embededYPairs.begin(), embededYPairs.end(), visitor);

            size_t s = embededYPairs.size();
            for (size_t i = 0; i < s; i++)
            {
                auto curYPair = embededYPairs[i];
                int curMinY = curYPair.first;
                int curMaxY = curYPair.second;

                // pre light on seg
                if (i == 0)
                {
                    if (abs(y1 - curMinY) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, x1, curMinY);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
                else
                {
                    auto lastMaxY = embededYPairs[i - 1].second;
                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, lastMaxY, x1, curMinY);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);
                    addPathEdge(pLightOnSeg);
                }

                // micro connected seg
                {
                    ElementPolyline* pMicroConnectedSeg = GeoUtility::makeSeg(x1, curMinY, x1, curMaxY);
                    pMicroConnectedSeg->m_cLaserOpen = 0;
                    pMicroConnectedSeg->setTechType(TECH_MICRO);
                    addPathEdge(pMicroConnectedSeg);
                }

                // post light on seg
                if (i == s - 1)
                {
                    if (abs(y2 - curMaxY) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, curMaxY, x1, y2);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
            }
        }
        else
        {
            auto visitor = [](const std::pair<int, int>& pair1, const std::pair<int, int>& pair2)
                {
                    return pair1.first > pair2.first;
                };
            std::sort(embededYPairs.begin(), embededYPairs.end(), visitor);

            size_t s = embededYPairs.size();
            for (size_t i = 0; i < s; i++)
            {
                auto curYPair = embededYPairs[i];
                int curMinY = curYPair.second;
                int curMaxY = curYPair.first;

                // pre light on seg
                if (i == 0)
                {
                    if (abs(y1 - curMaxY) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, x1, curMaxY);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
                else
                {
                    auto lastMinY = embededYPairs[i - 1].second;
                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, lastMinY, x1, curMaxY);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);
                    addPathEdge(pLightOnSeg);
                }

                // micro connected seg
                {
                    ElementPolyline* pMicroConnectedSeg = GeoUtility::makeSeg(x1, curMaxY, x1, curMinY);
                    pMicroConnectedSeg->m_cLaserOpen = 0;
                    pMicroConnectedSeg->setTechType(TECH_MICRO);
                    addPathEdge(pMicroConnectedSeg);
                }

                // post light on seg
                if (i == s - 1)
                {
                    if (abs(y2 - curMinY) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, curMinY, x1, y2);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
            }
        }
    }
    // horizontal
    else if (abs(y1 - y2) < tol)
    {
        bool found = m_horizontcalMicroConnectedEdges.find(y1) != m_horizontcalMicroConnectedEdges.end();

        if ((m_pRectParam->keepMicroConnection && found) || !found)
        {
            ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, x2, y2);
            pLightOnSeg->m_cLaserOpen = 1;
            pLightOnSeg->setTechType(TECH_MOVE);

            addPathEdge(pLightOnSeg);
            return;
        }

        int minX = std::min(x1, x2);
        int maxX = std::max(x1, x2);

        auto& microEdges = m_horizontcalMicroConnectedEdges[y1];

        std::vector<std::pair<int, int>> embededXPairs;

        for (auto pSeg : microEdges)
        {
            auto p1 = pSeg->GetPtListNode(0);
            auto p2 = pSeg->GetPtListNode(1);

            int tmpX1 = p1.x();
            int tmpX2 = p2.x();

            int tmpMinX = std::min(tmpX1, tmpX2);
            int tmpMaxX = std::max(tmpX1, tmpX2);

            if (GeoUtility::isBetween(tmpMinX, tmpMaxX, minX, maxX))
            {
                if (x1 < x2)
                {
                    embededXPairs.push_back({ tmpMinX, tmpMaxX });
                }
                else
                {
                    embededXPairs.push_back({ tmpMaxX, tmpMinX });
                }
            }
        }

        if (embededXPairs.empty())
        {
            return;
        }

        // left to right
        if (x1 < x2)
        {
            auto visitor = [](const std::pair<int, int>& pair1, const std::pair<int, int>& pair2)
                {
                    return pair1.second < pair2.second;
                };
            std::sort(embededXPairs.begin(), embededXPairs.end(), visitor);

            size_t s = embededXPairs.size();
            for (size_t i = 0; i < s; i++)
            {
                auto curXPair = embededXPairs[i];
                int curMinX = curXPair.first;
                int curMaxX = curXPair.second;

                // pre light on seg
                if (i == 0)
                {
                    if (abs(x1 - curMinX) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, curMinX, y1);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
                else
                {
                    auto lastMaxX = embededXPairs[i - 1].second;
                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(lastMaxX, y1, curMinX, y1);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);
                    addPathEdge(pLightOnSeg);
                }

                // micro connected seg
                {
                    ElementPolyline* pMicroConnectedSeg = GeoUtility::makeSeg(curMinX, y1, curMaxX, y1);
                    pMicroConnectedSeg->m_cLaserOpen = 0;
                    pMicroConnectedSeg->setTechType(TECH_MICRO);
                    addPathEdge(pMicroConnectedSeg);
                }

                // post light on seg
                if (i == s - 1)
                {
                    if (abs(x2 - curMaxX) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(curMaxX, y1, x2, y1);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
            }
        }
        // right to left
        else
        {
            auto visitor = [](const std::pair<int, int>& pair1, const std::pair<int, int>& pair2)
                {
                    return pair1.first > pair2.first;
                };
            std::sort(embededXPairs.begin(), embededXPairs.end(), visitor);

            size_t   s = embededXPairs.size();
            for (size_t i = 0; i < s; i++)
            {
                auto curXPair = embededXPairs[i];
                int curMinX = curXPair.second;
                int curMaxX = curXPair.first;

                // pre light on seg
                if (i == 0)
                {
                    if (abs(x2 - curMaxX) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(x1, y1, curMaxX, y1);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
                else
                {
                    auto lastMinX = embededXPairs[i - 1].second;
                    ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(lastMinX, y1, curMaxX, y1);
                    pLightOnSeg->m_cLaserOpen = 1;
                    pLightOnSeg->setTechType(TECH_MOVE);
                    addPathEdge(pLightOnSeg);
                }

                // micro connected seg
                {
                    ElementPolyline* pMicroConnectedSeg = GeoUtility::makeSeg(curMaxX, y1, curMinX, y1);
                    pMicroConnectedSeg->m_cLaserOpen = 0;
                    pMicroConnectedSeg->setTechType(TECH_MICRO);
                    addPathEdge(pMicroConnectedSeg);
                }

                // post light on seg
                if (i == s - 1)
                {
                    if (abs(x2 - curMinX) > tol)
                    {
                        ElementPolyline* pLightOnSeg = GeoUtility::makeSeg(curMinX, y1, x2, y1);
                        pLightOnSeg->m_cLaserOpen = 1;
                        pLightOnSeg->setTechType(TECH_MOVE);

                        addPathEdge(pLightOnSeg);
                    }
                }
            }
        }
    }
}

//
void FlyCutRect::breakRectsToEdgeGroupsByParallel(ShapePtrs& shapes, EdgePtrs& edgeGroup1, EdgePtrs& edgeGroup2)
{
    if (shapes.empty() || shapes[0]->GetEleListCount() != 1)
    {
        return;
    }

    auto pPolyline = dynamic_cast<ElePolyPtr>(shapes[0]->GetEleListNode(0));
    std::vector<MxPoint> points;
    if (!GeoUtility::isPolyRect(pPolyline, points))
    {
        return;
    }

    double len_tol = 2;

    MxPoint pt1 = points[0];
    MxPoint pt2 = points[1];
    MxPoint pt3 = points[2];
    MxPoint pt4 = points[3];

#if 0
    auto& shape0 = shapes[0];

    ElementPolyline* pSeg1 = GeoUtility::makeSeg(pt1, pt2);
    ElementPolyline* pSeg2 = GeoUtility::makeSeg(pt2, pt3);
    ElementPolyline* pSeg3 = GeoUtility::makeSeg(pt3, pt4);
    ElementPolyline* pSeg4 = GeoUtility::makeSeg(pt4, pt1);

    // 如果是横平竖直的，则以水平方向为轴1
    ElementPolyline* firstEdge = pSeg1;
    ElementPolyline* secondEdge = pSeg2;

    double tol = 2;
    double deltaX1 = abs(firstEdge->GetFirstPoint().x() - firstEdge->GetLastPoint().x());
    if (deltaX1 < tol)
    {
        firstEdge = pSeg2;
        secondEdge = pSeg1;
    }
#endif

    auto p1 = pt1;
    auto p2 = pt2;
    auto p3 = pt3;

    auto edgeVector = [](MxEdgePtr& edge)
        {
            return MxPoint{
                edge->GetFirstPoint().x() - edge->GetLastPoint().x(), edge->GetFirstPoint().y() - edge->GetLastPoint().y()
            };
        };

    MxPoint vector1{ p1.x() - p2.x(), p1.y() - p2.y() };
    MxPoint vector2{ p3.x() - p2.x(), p3.y() - p2.y() };
    double lenX1 = abs(vector1.x());
    double lenY1 = abs(vector1.y());
    double lenX2 = abs(vector2.x());
    double lenY2 = abs(vector2.y());

    for (auto& shape : shapes)
    {
        int nEleCount = shape->GetEleListCount();
        for (size_t i = 0; i < nEleCount; i++)
        {
            auto edge = shape->GetEleListNode(i);
            auto pLocalPolyline = dynamic_cast<ElePolyPtr>(edge);
            if (!pPolyline || pPolyline->GetPtListCount() != 5)
            {
                continue;
            }
            MxPoint localPt1 = pLocalPolyline->GetPtListNode(0);
            MxPoint localPt2 = pLocalPolyline->GetPtListNode(1);
            MxPoint localPt3 = pLocalPolyline->GetPtListNode(2);
            MxPoint localPt4 = pLocalPolyline->GetPtListNode(3);

            ElementPolyline* pSeg1 = GeoUtility::makeSeg(localPt1, localPt2);
            ElementPolyline* pSeg2 = GeoUtility::makeSeg(localPt2, localPt3);
            ElementPolyline* pSeg3 = GeoUtility::makeSeg(localPt3, localPt4);
            ElementPolyline* pSeg4 = GeoUtility::makeSeg(localPt4, localPt1);

            //MxPoint vector = edgeVector(edge);
            MxPoint vector{ localPt1.x() - localPt2.x(), localPt1.y() - localPt2.y() };
            double lenX = abs(vector.x());
            double lenY = abs(vector.y());

            if ((lenX1 > len_tol && abs(lenX - lenX1) < len_tol) || (lenY1 > len_tol && abs(lenY - lenY1) < len_tol))
            {
                edgeGroup1.push_back(pSeg1);
                edgeGroup1.push_back(pSeg3);

                edgeGroup2.push_back(pSeg2);
                edgeGroup2.push_back(pSeg4);
            }
            else if ((lenX2 > len_tol && abs(lenX - lenX2) < len_tol) || (lenY2 > len_tol && abs(lenY - lenY2) <
                len_tol))
            {
                edgeGroup2.push_back(pSeg1);
                edgeGroup2.push_back(pSeg3);

                edgeGroup1.push_back(pSeg2);
                edgeGroup1.push_back(pSeg4);
            }
        }
    }
}

bool FlyCutRect::cutByLevel(WithDistEdgeMatrix& withDistEdgeMatrix, bool bAxisChanged)
{
    for (size_t i = 0; i < withDistEdgeMatrix.size(); i++)
    {
        auto& edgesOneLevelWithDist = withDistEdgeMatrix[i];
        auto& edgesOneLevel = edgesOneLevelWithDist.edges;

        MxEdgePtr lastEdge = nullptr;
        if (m_pCurve->GetEleListCount() > 0 && !getLastPathEdge(lastEdge))
        {
            return false;
        }

        //if (i > 0 || (i == 0 && bAxisChanged))
        //{
        //    tryReverseEdgePtrsOfSameLevel(edgesOneLevel, lastEdge);
        //}

        // add smooth edges (different levels)
        if (i > 0)
        {
            auto pSeg1 = dynamic_cast<ElePolyPtr>(lastEdge);
            auto pSeg2 = dynamic_cast<ElePolyPtr>(edgesOneLevel[0]);

            if (pSeg1 && pSeg2)
            {
                addEdgePtrsWhenChangeGroup(pSeg1, pSeg2);
            }
        }

        cutSameLevel(edgesOneLevel);
    }

    return true;
}

void FlyCutRect::tryReverseEdgePtrsOfSameLevel(EdgePtrs& edgesOneLevel, const MxEdgePtr& lastEdge)
{
    if (edgesOneLevel.size() <= 0)
    {
        return;
    }

    const MxPoint& lastPointLastLevel = lastEdge->GetLastPoint();

    MxPoint firstPoint = edgesOneLevel[0]->GetFirstPoint();
    MxPoint lastPoint = edgesOneLevel[edgesOneLevel.size() - 1]->GetLastPoint();

    double d1 = GeoUtility::sqrtDistPtToPt(lastPointLastLevel, firstPoint);
    double d2 = GeoUtility::sqrtDistPtToPt(lastPointLastLevel, lastPoint);

    if (d1 > d2)
    {
        reverseSegs(edgesOneLevel);
        for (auto pEdge : edgesOneLevel)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(pEdge);
            if (!pPolyline || pPolyline->GetPtListCount() != 2)
            {
                continue;
            }

            auto p1 = pPolyline->GetPtListNode(0);
            auto p2 = pPolyline->GetPtListNode(1);

            double local_d1 = GeoUtility::sqrtDistPtToPt(p1, lastPoint);
            double local_d2 = GeoUtility::sqrtDistPtToPt(p2, lastPoint);
            if (local_d1 > local_d2)
            {
                GeoUtility::exchangeSegEnds(pEdge);
            }
        }
    }
}

void FlyCutRect::cutSameLevel(EdgePtrs& edgesOneLevel)
{
    double maxParallelDist = m_pRectParam->maxParallelDist;
    double maxDistForSmooth = m_pRectParam->maxSmoothDist;
    //double tol = 2;

    for (size_t j = 0; j < edgesOneLevel.size(); j++)
    {
        // cut
        auto& lightOnEdge = edgesOneLevel[j];
        MxEdgePtr lightOnSeg = GeoUtility::makeSeg(lightOnEdge->GetFirstPoint(), lightOnEdge->GetLastPoint());
        lightOnSeg->m_cLaserOpen = 1;
        lightOnSeg->setTechType(TECH_MOVE);

        addPathEdge(lightOnSeg);

        // add empty move line (same level)
        bool bSameSideEdgePtrs = true;

        if (j < edgesOneLevel.size() - 1)
        {
            MxEdgePtr nextEdge = edgesOneLevel[j + 1];
            auto ps2 = nextEdge->GetFirstPoint();
            double currentParallelDist = GeoUtility::distPtToLine(ps2, lightOnEdge->GetFirstPoint(),
                lightOnEdge->GetLastPoint());

            if (abs(currentParallelDist) < maxParallelDist)
            {
                MxEdgePtr lightOfSeg = GeoUtility::makeSeg(lightOnEdge->GetLastPoint(), nextEdge->GetFirstPoint());
                lightOfSeg->m_cLaserOpen = 0;
                lightOnSeg->setTechType(TECH_MOVE);

                addPathEdge(lightOfSeg);
            }
            else
            {
                addMoveEdgePtrs(lightOnEdge, nextEdge, bSameSideEdgePtrs, maxDistForSmooth);
            }
        }
    }
}

bool FlyCutCircle::flyCut(std::vector<MxShapePtr>& shapes, std::shared_ptr<FlyCutParam> pParam)
{
    if (!pParam)
    {
        return false;
    }

    std::shared_ptr<FlyCutCircleParam> pCircleParam = std::dynamic_pointer_cast<FlyCutCircleParam>(pParam);
    if (!pCircleParam) { return false; }

    std::vector<Curve*> circleCurves;
    std::vector<std::vector<Curve*>> innerCurves;
    std::vector<Curve*> remainingCurves;
    bool collectRect = false;
    BusinessUtility::filterBiggestRectOrCircle(shapes, collectRect, circleCurves, innerCurves, remainingCurves);

    if (pCircleParam->bSortBeforeCut && !circleCurves.empty())
    {
        auto order = pCircleParam->order;

        ParametersOfSort parameters;
        std::vector<CDraw*> drawVec(circleCurves.size());
        std::transform(circleCurves.begin(), circleCurves.end(), drawVec.begin(),
            [](Curve* ptr) { return dynamic_cast<CDraw*>(ptr); });

        std::vector<std::int64_t> ids1 = getDrawIds(drawVec);

        SORT_METHOD sortMethod = orderToSortMethod(order);

        SortAlgo sortAlgo(drawVec);
        sortAlgo.setParameters(parameters);
        auto sorted = sortAlgo.sort(sortMethod);

        std::vector<std::int64_t> ids2 = getDrawIds(sorted);

        std::transform(sorted.begin(), sorted.end(), circleCurves.begin(),
            [](CDraw* ptr) { return dynamic_cast<Curve*>(ptr); });
    }

    for (auto pDraw : remainingCurves)
    {
        g_iRrelativeList.push_back(pDraw);
        g_validList.removeOne(pDraw);
    }
    auto order = pCircleParam->order;
    m_innerCurves = innerCurves;

    bool bAllCircle = true;
    for (auto& shape : circleCurves)
    {
        if (!replaceByOneArcCircle(shape, order))
        {
            bAllCircle = false;
            break;
        }
    }

    if (!bAllCircle || circleCurves.size() == 1)
    {
        return false;
    }

    if (m_pCurve == nullptr)
    {
        m_pCurve = new Curve();
    }
    else
    {
        //确认一下是否会内存泄露
        m_pCurve->ClearEleList();
    }

    return flyCutCircle(m_circles, pParam);
}

bool FlyCutCircle::findValidShapePtrs(std::vector<MxShapePtr>& shapes)
{
    for (auto& shape : shapes)
    {
        if (isValidCircle(shape))
        {
            m_shapes.push_back(shape);
        }
    }

    return true;
}

bool FlyCutCircle::flyCutCircle(MxArcPtrs& edges, std::shared_ptr<FlyCutParam> pParam)
{
    std::shared_ptr<FlyCutCircleParam> pCircleParam = std::dynamic_pointer_cast<FlyCutCircleParam>(pParam);
    if (!pCircleParam) { return false; }

    if (edges.size() <= 0)
    {
        return false;
    }

    for (auto curveList : m_innerCurves)
    {
        for (auto c : curveList)
        {
            auto pClone = c->Clone();
            m_clonedInnerDrawings.push_back(pClone);
        }
    }

    m_pCircleParam = pCircleParam;
    int maxDist = m_pCircleParam->circleMaxDist;
    auto order = m_pCircleParam->order;

    bool bValidMatrix = GeoUtility::isFullMatrix(m_circles);

    if (bValidMatrix)
    {
        MxArcPtrMatrix circleMatrix;
        sortCircles(m_circles, order, circleMatrix);

        if (circleMatrix.empty())
        {
            return false;
        }

        flyCutCirclesInMatrix(circleMatrix);
    }
    else
    {
        flyCutRandomCircles(edges, m_pCircleParam->circleMaxDist);
    }

    if (bValidMatrix && m_pCircleParam->sinkingHeight > 0)
    {
        sink();
    }

    return true;
}

bool FlyCutCircle::flyCutCirclesInMatrix(MxArcPtrMatrix& circleMatrix)
{
    for (size_t i = 0; i < circleMatrix.size(); i++)
    {
        auto& circleArr = circleMatrix[i];
        if (i > 0)
        {
            MxArcPtr lastCircle;
            if (!getLastPathArc(&lastCircle))
            {
                return false;
            }

            auto pArc = lastCircle;
            if (pArc)
            {
                auto lastPC = pArc->getCenter();
                tryReverse(circleArr, lastPC);
            }
        }

        for (size_t j = 0; j < circleArr.size(); j++)
        {
            auto& circle2 = circleArr[j];
            auto pCir2 = circle2;
            if (!pCir2)
            {
                return false;
            }
            pCir2->m_cLaserOpen = 1;
            pCir2->setTechType(TECH_MOVE);

            if (m_pCurve->GetEleListCount() == 0)
            {
                cutFirstCirlce(pCir2);
                continue;
            }

            MxArcPtr circle1;
            if (!getLastPathArc(&circle1))
            {
                return false;
            }
            auto pCir1 = circle1;
            if (!pCir1)
            {
                return false;
            }

            std::vector<MxEdgePtr> edges0;
            if (trySmoothByOuterCoTangent(circle1, pCir2, edges0))
            {
                bool tangentCutNextArray = false;
                if (edges0.size() == 1 && i > 0 && j == 0)
                {
                    auto tp1 = edges0[0]->GetFirstPoint();
                    auto tp2 = edges0[0]->GetLastPoint();
                    if (checkSegCutNextArray(tp1, tp2, circleArr))
                    {
                        tangentCutNextArray = true;
                    }
                }

                if (!tangentCutNextArray)
                {
                    MxPoint ps;
                    MxPoint pe;
                    if (getFirstLastPts(edges0, ps, pe))
                    {
                        pCir1->m_cLaserOpen = 1;
                        pCir2->m_cLaserOpen = 1;
                        pCir1->setTechType(TECH_MOVE);
                        pCir2->setTechType(TECH_MOVE);

                        GeoUtility::adjustFullArcStart(pCir1, ps);
                        GeoUtility::adjustFullArcStart(pCir2, pe);

                        GeoUtility::adjustClock(pCir1, ps, pe);
                        setLastPathEdge(pCir1);

                        addPathEdgePtrs(edges0);
                        GeoUtility::adjustClock(pCir2, ps, pe);
                        cutOneCircle(pCir2);

                        continue;
                    }
                }
            }

            if (trySmoothSmallTurning(pCir1, pCir2))
            {
                MxArcPtr lastArc;
                if (getLastPathArc(&lastArc))
                {
                    GeoUtility::adjustCirclePsAndClock(pCir2, lastArc->GetLastPoint(), !lastArc->getCCW());
                    cutOneCircle(circle2);

                    continue;
                }
            }

            MxArcPtr circle3;
            bool bCircle3Valid = getNextCircle(circleMatrix, (int)i, (int)j, circle3);
            auto pCir3 = circle3;
            if (trySmoothByInnerTangent(pCir1, pCir2, pCir3, bCircle3Valid))
            {
                continue;
            }

            MxArcPtr lastArc;
            if (!getLastPathArc(&lastArc))
            {
                return false;
            }

            MxEdgePtr tangentSeg = GeoUtility::calcTangent(lastArc, lastArc->GetFirstPoint());
            //MxPoint ptOnArc2;
            MxPoint dir1{ tangentSeg->GetLastPoint() - tangentSeg->GetFirstPoint() };
            //MxPoint dir2;
            if (trySmoothByInnerTangentArcSegArc(pCir1, pCir2, pCir3, bCircle3Valid))
            {
                continue;
            }

            MxEdgePtr lightOffSeg = GeoUtility::makeSeg(lastArc->GetFirstPoint(), circle2->GetFirstPoint());
            lightOffSeg->m_cEmptyMove = 1;
            lightOffSeg->setTechType(TECH_FLYCUT_OFF);
            addPathEdge(lightOffSeg);

            circle2->m_cLaserOpen = 1;
            circle2->setTechType(TECH_MOVE);

            cutOneCircle(circle2);
        }
    }

    return true;
}

bool FlyCutCircle::flyCutRandomCircles(MxArcPtrs& edges, int maxDistForSmooth)
{
    auto s = edges.size();
    if (s < 2)
    {
        return false;
    }

    for (size_t i = 1; i < s; i++)
    {
        auto pCircle1 = edges.at(i - 1);
        auto pCircle2 = edges.at(i);

        auto r1 = pCircle1->CalcRect();
        auto r2 = pCircle2->CalcRect();

        int d = BusinessUtility::calcBoxDist(r1, r2);
        if (d > maxDistForSmooth)
        {
            continue;
        }

        calcSmoothEdges(edges, i - 1, pCircle1, pCircle2);
    }

    //auto addPathEdgeInVar = [](MxEdgePtr pEdge)
    //    {
    //        pEdge->m_cEmptyMove = 1;
    //        pEdge->setTechType(TECH_FLYCUT_OFF);

    //        //addPathEdge(pEdge);
    //    };

    for (size_t i = 0; i < s; i++)
    {
        auto pCircle = edges.at(i);

        std::optional<MxPoint> startPt;
        std::optional<MxPoint> lastEndPt;
        std::optional<MxPoint> lastDir;
        std::optional<MxPoint> curDir;

        if (m_smoothInfoMap.find(pCircle) != m_smoothInfoMap.end())
        {
            auto& info = m_smoothInfoMap.at(pCircle);
            auto& smoothEdges = info.smoothEdges;

            auto s2 = smoothEdges.size();
            for (auto j = 0; j < s2; j++)
            {
                auto pEle = smoothEdges[j];
                //std::visit(addPathEdgeInVar, pEle);

                if (std::holds_alternative<ElementArc*>(pEle)) {
                    ElementArc* pArc = std::get<ElementArc*>(pEle);

                    pArc->m_cEmptyMove = 1;
                    pArc->setTechType(TECH_FLYCUT_OFF);

                    addPathEdge(pArc);
                }
                else if (std::holds_alternative<ElementPolyline*>(pEle)) {
                    ElementPolyline* pPoly = std::get<ElementPolyline*>(pEle);

                    pPoly->m_cEmptyMove = 1;
                    pPoly->setTechType(TECH_FLYCUT_OFF);
                    addPathEdge(pPoly);
                }
            }

            if (auto maybeLastPtAndDir = getLastPtAndDir(smoothEdges))
            {
                auto lastPtAndDir = maybeLastPtAndDir.value();

                startPt = lastPtAndDir.first;
                curDir = lastPtAndDir.second;
            }
        }

        if (startPt)
        {
            auto pt = startPt.value();
            pCircle->setStart(pt);
            pCircle->setEnd(pt);

            if (curDir)
            {
                auto localDir = curDir.value();
                //changeCircleDirByDir(pCircle, localDir);
            }
        }
        // first circle
        else
        {
            auto pCircle1 = edges.at(0);
            auto pCircle2 = edges.at(1);

            if (m_smoothInfoMap.find(pCircle2) != m_smoothInfoMap.end())
            {
                auto& info = m_smoothInfoMap.at(pCircle2);
                auto& localSmoothEdges = info.smoothEdges;

                MxPoint firstPt;
                if (auto maybeFirstPtAndDir = getFirstPtAndDir(localSmoothEdges))
                {
                    auto firstPtAndDir = maybeFirstPtAndDir.value();

                    firstPt = firstPtAndDir.first;
                    //curDir = firstPtAndDir.second;
                }

                pCircle1->setStart(firstPt);
                pCircle1->setEnd(firstPt);
            }
        }

        //if (lastEndPt)
        //{
        //    auto pt = lastEndPt.value();

        //    if (lastDir)
        //    {
        //        auto localDir = lastDir.value();
        //        changeCircleDirByDir(pLastCircle, localDir);
        //    }
        //}

        cutOneCircle(pCircle);
    }

    return true;
}

void FlyCutCircle::addPathEdgeInVar(std::variant<ElementArc*, ElementPolyline*>& smoothEdge)
{
    //pEdge->m_cEmptyMove = 1;
    //pEdge->setTechType(TECH_FLYCUT_OFF);

    //addPathEdge(pEdge);
}

std::optional<std::pair<MxPoint, MxPoint>> FlyCutCircle::getLastPtAndDir(std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges)
{
    if (smoothEdges.size() == 0)
    {
        return std::nullopt;
    }

    auto edgeVar = smoothEdges.back();

    return getLastPtAndDir(edgeVar);
}

std::optional<std::pair<MxPoint, MxPoint>> FlyCutCircle::getFirstPtAndDir(std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges)
{
    if (smoothEdges.size() == 0)
    {
        return std::nullopt;
    }

    auto edgeVar = smoothEdges.front();

    return getFirstPtAndDir(edgeVar);
}

std::optional<std::pair<MxPoint, MxPoint>> FlyCutCircle::getLastPtAndDir(std::variant<ElementArc*, ElementPolyline*>& edgeVar)
{
    if (std::holds_alternative<ElementArc*>(edgeVar))
    {
        ElementArc* pArc = std::get<ElementArc*>(edgeVar);

        auto pt = pArc->getEnd();
        MxPoint endPt{ pt.x(), pt.y() };
        bool bStart = false;
        auto maybeCurDir = GeoUtility::getEdgeDir(pArc, bStart);

        if (maybeCurDir)
        {
            auto curDir = maybeCurDir.value();

            return std::make_pair(endPt, curDir);
        }
        else
        {
            return std::nullopt;
        }
    }
    else if (std::holds_alternative<ElementPolyline*>(edgeVar))
    {
        ElementPolyline* pPoly = std::get<ElementPolyline*>(edgeVar);

        auto pt = pPoly->GetPtListLast();
        bool bStart = false;
        auto maybeCurDir = GeoUtility::getEdgeDir(pPoly, bStart);

        MxPoint endPt{ pt.x(), pt.y() };

        if (maybeCurDir)
        {
            auto curDir = maybeCurDir.value();

            return std::make_pair(endPt, curDir);
        }
        else
        {
            return std::nullopt;
        }
    }

    return std::nullopt;
}

std::optional<std::pair<MxPoint, MxPoint>> FlyCutCircle::getFirstPtAndDir(std::variant<ElementArc*, ElementPolyline*>& edgeVar)
{
    if (std::holds_alternative<ElementArc*>(edgeVar))
    {
        ElementArc* pArc = std::get<ElementArc*>(edgeVar);

        auto pt = pArc->getStart();
        MxPoint startPt{ pt.x(), pt.y() };
        auto maybeCurDir = GeoUtility::getEdgeDir(pArc);

        if (maybeCurDir)
        {
            auto curDir = maybeCurDir.value();

            return std::make_pair(startPt, curDir);
        }
        else
        {
            return std::nullopt;
        }
    }
    else if (std::holds_alternative<ElementPolyline*>(edgeVar))
    {
        ElementPolyline* pPoly = std::get<ElementPolyline*>(edgeVar);

        auto pt = pPoly->GetFirstPoint();
        auto maybeCurDir = GeoUtility::getEdgeDir(pPoly);

        MxPoint startPt{ pt.x(), pt.y() };

        if (maybeCurDir)
        {
            auto curDir = maybeCurDir.value();

            return std::make_pair(startPt, curDir);
        }
        else
        {
            return std::nullopt;
        }
    }

    return std::nullopt;
}

bool FlyCutCircle::isValidCircle(const MxShapePtr& shape)
{
    double tolAngle = 1e-6;
    double tol = 2;

    if (shape->GetEleListCount() == 0)
    {
        return false;
    }

    auto circle1 = dynamic_cast<ElementCircle*>(shape->GetEleListNode(0));
    if (circle1)
    {
        return true;
    }
    auto arc1 = dynamic_cast<ElementArc*>(shape->GetEleListNode(0));

    if (!arc1 && !circle1)
    {
        return false;
    }

    // special case 1: one edge, full circle
    if (shape->GetEleListCount() == 1)
    {
        if (abs(abs(arc1->m_dAngleStart - arc1->m_dAngleEnd) - 360) < tolAngle)
        {
            return true;
        }
    }

    // special case 2: two edge, two half circle
    if (shape->GetEleListCount() == 2)
    {
        int halfCircleAngle = 180;
        auto arc2 = dynamic_cast<ElementArc*>(shape->GetEleListNode(1));
        if (arc2)
        {
            auto pc1 = arc1->getCenter();
            auto pc2 = arc2->getCenter();
            if (!GeoUtility::samePoint(pc1, pc2))
            {
                return false;
            }

            double r1 = arc1->getRadius();
            double r2 = arc2->getRadius();
            if (abs(r1 - r2) > tol)
            {
                return false;
            }

            double startAng1 = arc1->m_dAngleStart;
            double endAng1 = arc1->m_dAngleEnd;
            double startAng2 = arc2->m_dAngleStart;
            double endAng2 = arc2->m_dAngleEnd;

            if (abs(abs(startAng1 - endAng1) - halfCircleAngle) > tolAngle ||
                abs(abs(startAng2 - endAng2) - halfCircleAngle) > tolAngle ||
                abs(endAng1 - startAng2) > tolAngle)
            {
                return false;
            }

            return true;
        }
    }

    // 1. check edge amount
    if (shape->GetEleListCount() == 0)
    {
        return false;
    }

    bool findNotArc = false;
    int edgeCount = shape->GetEleListCount();
    for (size_t i = 0; i < edgeCount; i++)
    {
        //auto edge = shape->GetEleListNode(i);
        //if (edge.iLineType != SECTION_ARCFORWARD && edge.iLineType != SECTION_ARCREVERSE)
        {
            findNotArc = true;
            break;
        }
    }

    // 2. check whether all edges are arcs
    if (findNotArc)
    {
        return false;
    }

    // 3. check radius, center
    auto pc = arc1->getCenter();
    double r = arc1->getRadius();
    int edgeLen = shape->GetEleListCount();

    for (size_t i = 0; i < edgeLen; i++)
    {
        auto edge = shape->GetEleListNode(i);
        auto pLocaArc = dynamic_cast<ElementArc*>(edge);
        if (pLocaArc)
        {
            return false;
        }

        if (!GeoUtility::samePoint(pLocaArc->getCenter(), pc))
        {
            return false;
        }

        if (abs(r - pLocaArc->getRadius()) > tol)
        {
            return false;
        }
    }

    // 4. check whether is full circle

    return false;
}

// 已知：两圆，各自的点以及点所在处的切线方向
// 求：内公切线，且与第一个圆的方向一致
bool FlyCutCircle::calcSmoothByInnerCoTangent(const MxArcPtr circle1, const MxArcPtr circle2, const MxPoint& ptOnArc1,
    const MxPoint& ptOnArc2,
    const MxPoint& dir1, const MxPoint& dir2, EdgePtrs& edges)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    if (!pCir1 || pCir2)
    {
        return false;
    }

    bool ccw1 = circle1->getCCW();
    bool pc1OnCoTangentLeft = ccw1; // to keep tangent in the same dir as the clock
    MxPoint tp1_1;
    MxPoint tp1_2;
    if (!GeoUtility::calcInnerTangent(pCir1, pCir2, pc1OnCoTangentLeft, tp1_1, tp1_2))
    {
        return false;
    }
    MxEdgePtr lightOffSeg = GeoUtility::makeSeg(tp1_1, tp1_2);
    lightOffSeg->m_cLaserOpen = 0;
    lightOffSeg->setTechType(TECH_FLYCUT_OFF);

    MxEdgePtr arc1 = GeoUtility::makeArc(pCir1->getCenter(), ptOnArc1, lightOffSeg->GetFirstPoint(), pCir1->getRadius(),
        ccw1);
    arc1->m_cLaserOpen = 0;
    arc1->setTechType(TECH_FLYCUT_OFF);

    bool ccw2 = !ccw1;
    MxEdgePtr arc2 = GeoUtility::makeArc(pCir2->getCenter(), lightOffSeg->GetLastPoint(), ptOnArc2, pCir2->getRadius(),
        ccw2);
    arc2->m_cLaserOpen = 0;
    arc2->setTechType(TECH_FLYCUT_OFF);

    if (checkSegCutHole(tp1_1, tp1_2))
    {
        return false;
    }

    edges.push_back(arc1);
    edges.push_back(lightOffSeg);
    edges.push_back(arc2);

    return true;
}

bool FlyCutCircle::isOutTangentValid(MxArcPtrs& edges, int startCircleIdx, MxPoint p1, MxPoint p2)
{
    auto s = edges.size();
    if (startCircleIdx < 0 || startCircleIdx >= s)
    {
        return false;
    }

    //ElementArc* pPreCircle =edges[startCircleIdx-1] ;
    ElementArc* pCircle = edges[startCircleIdx];
    auto pc = pCircle->getCenter();
    auto ccw = pCircle->getCCW();
    int r = pCircle->getRadius();

    // check sweep angle
    if (m_smoothInfoMap.find(pCircle) != m_smoothInfoMap.end())
    {
        auto& info = m_smoothInfoMap.at(pCircle);
        auto& localSmoothEdges = info.smoothEdges;

        if (auto maybeLastPtAndDir = getLastPtAndDir(localSmoothEdges))
        {
            double maxSweepAllowed = M_PI;
            double sweep = std::numeric_limits<double>::max();

            auto lastPtAndDir = maybeLastPtAndDir.value();

            auto smoothInLastPt = lastPtAndDir.first;
            //auto dir1 = lastPtAndDir.second;

            double ang1 = GeoUtility::calcSweepAngle(smoothInLastPt, p1, pc, ccw);
            //double ang2 = GeoUtility::calcSweepAngle(pt1, pt2, pc, !ccw);
            //double sweep = std::min(abs(ang1), abs(ang2));
            sweep = abs(ang1);

            if (sweep > maxSweepAllowed)
            {
                return false;
            }
        }
    }

    // check whether cutting holes
    for (int i = 0; i < startCircleIdx; i++)
    {
        auto pLocalCircle = edges[i];
        auto localPc = pLocalCircle->getCenter();
        int localR = pLocalCircle->getRadius();

        if (GeoUtility::isSegCircleInter(p1, p2, localPc, localR))
        {
            return false;
        }
    }

    return false;
}

bool FlyCutCircle::addSmoothArcIn(ElementArc* pCircle1, ElementArc* pCircle2, double maxSweepAllowed)
{
    std::optional<std::pair<MxPoint, MxPoint>> maybeFirstPtAndDir;
    std::optional<std::pair<MxPoint, MxPoint>> maybeLastPtAndDir;

    if (m_smoothInfoMap.find(pCircle1) != m_smoothInfoMap.end())
    {
        auto& info = m_smoothInfoMap.at(pCircle1);
        auto& localSmoothEdges = info.smoothEdges;

        maybeLastPtAndDir = getLastPtAndDir(localSmoothEdges);
    }

    if (m_smoothInfoMap.find(pCircle2) != m_smoothInfoMap.end())
    {
        auto& info = m_smoothInfoMap.at(pCircle2);
        auto& localSmoothEdges = info.smoothEdges;

        maybeFirstPtAndDir = getFirstPtAndDir(localSmoothEdges);
    }

    double sweep = std::numeric_limits<double>::max();
    MxPoint pt1;
    MxPoint pt2;

    if (maybeFirstPtAndDir && maybeLastPtAndDir)
    {
        auto firstPtAndDir = maybeFirstPtAndDir.value();
        auto lastPtAndDir = maybeLastPtAndDir.value();

        pt2 = firstPtAndDir.first;
        auto dir2 = firstPtAndDir.second;

        pt1 = lastPtAndDir.first;
        auto dir1 = lastPtAndDir.second;

        auto pc = pCircle1->getCenter();
        auto ccw = pCircle1->getCCW();
        double ang1 = GeoUtility::calcSweepAngle(pt1, pt2, pc, ccw);
        //double ang2 = GeoUtility::calcSweepAngle(pt1, pt2, pc, !ccw);
        //double sweep = std::min(abs(ang1), abs(ang2));
        sweep = abs(ang1);

        if (abs(sweep - 2 * M_PI) < 1e-6)
        {
            sweep = -1;
        }
    }

    if (sweep > 0 && sweep < maxSweepAllowed)
    {
        MxArcPtr pNewArc = BusinessUtility::clonePartOfArc(pCircle1, pt1, pt2);

        auto& info = m_smoothInfoMap.at(pCircle1);
        auto& localSmoothEdges = info.smoothEdges;
        localSmoothEdges.push_back(pNewArc);

        return true;
    }

    return false;
}

void FlyCutCircle::calcSmoothArcOut(ElementArc* pCircle1, ElementArc* pCircle2)
{
    std::vector<std::variant<ElementArc*, ElementPolyline*>> smoothEdges;

    if (m_smoothInfoMap.find(pCircle2) != m_smoothInfoMap.end())
    {
        auto& info = m_smoothInfoMap.at(pCircle2);
        smoothEdges = info.smoothEdges;
    }

    if (m_smoothInfoMap.find(pCircle1) != m_smoothInfoMap.end())
    {
        auto& info = m_smoothInfoMap.at(pCircle1);
        auto& localSmoothEdges = info.smoothEdges;

        auto maybeLastPtAndDir = getLastPtAndDir(localSmoothEdges);
        if (maybeLastPtAndDir)
        {
            auto tangentPt = maybeLastPtAndDir.value().first;
            auto maybeNewCircleTuple = calcSmoothOutCircle(pCircle1, tangentPt);

            if (!maybeNewCircleTuple)
            {
                return;
            }
            auto newCircleTuple = maybeNewCircleTuple.value();
            auto newPC = std::get<0>(newCircleTuple);
            int newR = std::get<2>(newCircleTuple);

            auto pc1 = pCircle1->getCenter();
            auto r1 = pCircle1->getRadius();
            auto ccw1 = pCircle1->getCCW();
            auto pc2 = pCircle2->getCenter();
            auto r2 = pCircle2->getRadius();

            MxPoint p1;
            MxPoint p2;
            MxPoint q1;
            MxPoint q2;
            bool ok = GeoUtility::calcTwoOuterTangent(newPC, newR, pc2, r2, p1, p2, q1, q2);
            if (ok)
            {
                double dist1 = GeoUtility::ptToPtDist(tangentPt, p1);
                double dist2 = GeoUtility::ptToPtDist(tangentPt, q1);

                auto pNewArc = new ElementArc();

                pNewArc->setStart(tangentPt);
                if (dist1 > dist2)
                {
                    pNewArc->setEnd(p1);
                }
                else
                {
                    pNewArc->setEnd(q1);
                }

                pNewArc->setCenter(newPC);
                pNewArc->setRadius(newR);
                pNewArc->setCCW(!ccw1);

                smoothEdges.push_back(pNewArc);

                auto pPoly = new ElementPolyline();

                if (dist1 > dist2)
                {
                    pPoly->AddPoint(p1);
                    pPoly->AddPoint(p2);
                }
                else
                {
                    pPoly->AddPoint(q1);
                    pPoly->AddPoint(q2);
                }

                smoothEdges.push_back(pPoly);
            }
        }
    }

    SmoothArcInfo info;
    if (m_smoothInfoMap.find(pCircle2) != m_smoothInfoMap.end())
    {
        info = m_smoothInfoMap.at(pCircle2);
    }

    info.pPreArc = pCircle1;
    info.smoothEdges = smoothEdges;

    m_smoothInfoMap[pCircle2] = info;
}

std::optional<std::tuple<MxPoint, MxPoint, int, bool>> FlyCutCircle::calcSmoothOutCircle(ElementArc* pCircle, MxPoint tangentPt, double ratio)
{
    auto pc = pCircle->getCenter();
    auto r = pCircle->getRadius();
    MxPoint dir{ tangentPt.x() - pc.x(),  tangentPt.y() - pc.y() };
    int newR = r * ratio;
    MxPoint newPC = GeoUtility::extendPt(pc, dir, r + newR);
    bool newCCW = !pCircle->getCCW();

    return std::make_tuple(newPC, tangentPt, newR, newCCW);
}

std::optional<std::tuple<MxPoint, MxPoint, int, bool>> FlyCutCircle::calcSmoothInCircle(ElementArc* pCircle, MxPoint tangentPt, double ratio)
{
    auto pc = pCircle->getCenter();
    auto r = pCircle->getRadius();
    MxPoint dir{ pc.x() - tangentPt.x(),  pc.y() - tangentPt.y() };
    int newR = r * ratio;
    MxPoint newPC = GeoUtility::extendPt(tangentPt, dir, newR);
    bool newCCW = pCircle->getCCW();

    return std::make_tuple(newPC, tangentPt, newR, newCCW);
}

void FlyCutCircle::calcSmoothArcOutThenArcIn(ElementArc* pCircle1, ElementArc* pCircle2, ElementArc* pCircle3)
{
    if (m_smoothInfoMap.find(pCircle1) == m_smoothInfoMap.end())
    {
        return;
    }

    auto& info = m_smoothInfoMap.at(pCircle1);
    auto& localSmoothEdges = info.smoothEdges;

    auto maybeLastPtAndDir1 = getLastPtAndDir(localSmoothEdges);
    if (!maybeLastPtAndDir1)
    {
        return;
    }

    auto lastPtAndDir1 = maybeLastPtAndDir1.value();
    auto lastPt1 = lastPtAndDir1.first;
    auto dir1 = lastPtAndDir1.second;

    int r1 = pCircle1->getRadius();
    auto pc1 = pCircle1->getCenter();
    bool ccw1 = pCircle1->getCCW();

    auto maybeOutCircle = GeoUtility::calcOuterTangentCircle(pCircle1, lastPt1, dir1, r1);
    if (!maybeOutCircle)
    {
        return;
    }
    ElementArc* pOutCircle = maybeOutCircle.value();

    auto pc2 = pCircle2->getCenter();
    auto r2 = pCircle2->getRadius();
    auto pc3 = pCircle3->getCenter();
    auto r3 = pCircle3->getRadius();

    MxPoint p1;
    MxPoint p2;
    MxPoint q1;
    MxPoint q2;
    bool ok = GeoUtility::calcTwoOuterTangent(pc2, r2, pc3, r3, p1, p2, q1, q2);

    {
        MxPoint tangentDir{ p2.x() - p1.x(), p2.y() - p1.y() };
        auto maybeInCircle = GeoUtility::calcInnerTangentCircle(pCircle2, p1, tangentDir, r2);
        if (!maybeInCircle)
        {
            return;
        }

        ElementArc* pInCircle = maybeInCircle.value();

        auto maybeOutTangentPoints = GeoUtility::calcOuterTangentByClock(pc1, r1, ccw1, pc2, r2);

        if (maybeOutTangentPoints)
        {
        }

        auto maybeInTangentPoints = GeoUtility::calcInnerTangentByClock(pc1, r1, ccw1, pc2, r2);
    }

    {
        MxPoint tangentDir{ q2.x() - q1.x(), q2.y() - q1.y() };
    }

}

std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>
FlyCutCircle::calcArcOutArcIn(ElementArc* pCircle1, ElementArc* pCircle2,
    MxPoint tangentPt1, MxPoint dir1, int r1,
    MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2,
    double outRatio, double inRatio)
{
    std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>> maybeVarVec1;
    std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>> maybeVarVec2;

    //for (int i = 0; i < 3; i++)
    {
        auto maybeOutCircleTuple = calcSmoothOutCircle(pCircle1, tangentPt1, outRatio);
        if (!maybeOutCircleTuple)
        {
            return std::nullopt;
        }

        auto maybeInCircleTuple = calcSmoothInCircle(pCircle2, cir2ToCir3TangentPt1, inRatio);
        if (!maybeInCircleTuple)
        {
            return std::nullopt;
        }

        auto outCircleTuple = maybeOutCircleTuple.value();
        auto inCircleTuple = maybeInCircleTuple.value();

        // return : pc, ps, r, ccw
        auto outPC = std::get<0>(outCircleTuple);
        auto outPS = std::get<1>(outCircleTuple);
        auto outR = std::get<2>(outCircleTuple);
        bool outCCW = std::get<3>(outCircleTuple);

        auto inPC = std::get<0>(inCircleTuple);
        auto inPS = std::get<1>(inCircleTuple);
        auto inR = std::get<2>(inCircleTuple);
        bool inCCW = std::get<3>(inCircleTuple);

        auto tp1 = tryOutTangentForArcOutIn(outPC, outR, outCCW, inPC, inR,
            tangentPt1, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2);

        auto maybeVarVec1 = std::get<0>(tp1);
        if (maybeVarVec1)
        {
            return maybeVarVec1;
        }
        //else
        //{ 
        //    inRatio -= stepRatio;
        //}

        auto tp2 = tryInTangentForArcOutIn(outPC, outR, outCCW, inPC, inR,
            tangentPt1, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2);

        auto maybeVarVec2 = std::get<0>(tp2);
        if (maybeVarVec2)
        {
            return maybeVarVec2;
        }
    }

    return std::nullopt;
}

bool FlyCutCircle::calcArcOutArcInOnce(ElementArc* pCircle1, ElementArc* pCircle2,
    MxPoint tangentPt1, MxPoint dir1, int r1,
    MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2,
    double outRatio, double inRatio)
{
    auto maybeEdgeVec = calcArcOutArcIn(pCircle1, pCircle2, tangentPt1, dir1, r1,
        cir2ToCir3TangentPt1, cir2ToCir3TangentPt2, outRatio, inRatio);
    if (!maybeEdgeVec)
    {
        return false;
    }

    SmoothArcInfo info;
    if (m_smoothInfoMap.find(pCircle2) != m_smoothInfoMap.end())
    {
        info = m_smoothInfoMap.at(pCircle2);
    }

    info.pPreArc = pCircle1;
    info.smoothEdges = maybeEdgeVec.value();

    m_smoothInfoMap[pCircle2] = info;

    auto pc2 = pCircle2->getCenter();
    bool onLeft = GeoUtility::ptOnLineLeft(pc2, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2);
    pCircle2->setCCW(onLeft);

    return true;
}

std::tuple<std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>, bool, bool>
FlyCutCircle::tryOutTangentForArcOutIn(MxPoint outPC, int outR, bool outCCW, MxPoint inPC, int inR,
    MxPoint tangentPt1, MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2)
{
    auto maybeTangentPoints = GeoUtility::calcOuterTangentByClock(outPC, outR, outCCW, inPC, inR);

    if (!maybeTangentPoints)
    {
        return std::make_tuple(std::nullopt, 0, 0);
    }

    auto tangentPoints = maybeTangentPoints.value();
    auto outInSegPt1 = tangentPoints.first;
    auto outInSegPt2 = tangentPoints.second;

    auto [sweep1, ccw1] = angleFromPtOnArcToTangent(outPC, outR, outInSegPt1, outInSegPt2, tangentPt1);

    //if (GeoUtility::isSegsInter(outInSegPt1, outInSegPt2, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2))
    //{
    //    return std::nullopt;
    //}

    auto [sweep2, ccw2] = angleFromTangentToPtOnArc(inPC, inR, outInSegPt1, outInSegPt2, cir2ToCir3TangentPt1);
    bool bSameDir = areTangentsSameDir(inPC, inR, ccw2, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2);

    double sweepAllowd = M_PI * 1.0;
    if (abs(sweep1) < sweepAllowd && abs(sweep2) < sweepAllowd && bSameDir)
    {
        auto pArc1 = new ElementArc();
        auto pPoly = new ElementPolyline();
        auto pArc2 = new ElementArc();

        pArc1->setStart(tangentPt1);
        pArc1->setEnd(outInSegPt1);
        pArc1->setCenter(outPC);
        pArc1->setRadius(outR);
        pArc1->setCCW(outCCW);

        pPoly->AddPoint(outInSegPt1);
        pPoly->AddPoint(outInSegPt2);

        pArc2->setStart(outInSegPt2);
        pArc2->setEnd(cir2ToCir3TangentPt1);
        pArc2->setCenter(inPC);
        pArc2->setRadius(inR);
        pArc2->setCCW(ccw2);

        std::vector<std::variant<ElementArc*, ElementPolyline*>> varVec;
        varVec.push_back(pArc1);
        varVec.push_back(pPoly);
        varVec.push_back(pArc2);

        return std::make_tuple(varVec, sweep1, sweep2);
    }

    return std::make_tuple(std::nullopt, 0, 0);
}

std::tuple<std::optional<std::vector<std::variant<ElementArc*, ElementPolyline*>>>, bool, bool>
FlyCutCircle::tryInTangentForArcOutIn(MxPoint outPC, int outR, bool outCCW, MxPoint inPC, int inR,
    MxPoint tangentPt1, MxPoint cir2ToCir3TangentPt1, MxPoint cir2ToCir3TangentPt2)
{
    auto maybeTangentPoints = GeoUtility::calcInnerTangentByClock(outPC, outR, outCCW, inPC, inR);

    if (!maybeTangentPoints)
    {
        return std::make_tuple(std::nullopt, 0, 0);
    }

    auto tangentPoints = maybeTangentPoints.value();
    auto outInSegPt1 = tangentPoints.first;
    auto outInSegPt2 = tangentPoints.second;

    //if (GeoUtility::isSegsInter(outInSegPt1, outInSegPt2, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2))
    //{
    //    return std::nullopt;
    //}

    auto [sweep1, ccw1] = angleFromPtOnArcToTangent(outPC, outR, outInSegPt1, outInSegPt2, tangentPt1);

    auto [sweep2, ccw2] = angleFromTangentToPtOnArc(inPC, inR, outInSegPt1, outInSegPt2, cir2ToCir3TangentPt1);
    bool bSameDir = areTangentsSameDir(inPC, inR, ccw2, cir2ToCir3TangentPt1, cir2ToCir3TangentPt2);
    double sweepAllowd = M_PI * 1.0;

    //if (abs(sweep2) < M_PI && bSameDir)
    if (abs(sweep1) < sweepAllowd && abs(sweep2) < sweepAllowd && bSameDir)
    {
        auto pArc1 = new ElementArc();
        auto pPoly = new ElementPolyline();
        auto pArc2 = new ElementArc();

        pArc1->setStart(tangentPt1);
        pArc1->setEnd(outInSegPt1);
        pArc1->setCenter(outPC);
        pArc1->setRadius(outR);
        pArc1->setCCW(outCCW);

        pPoly->AddPoint(outInSegPt1);
        pPoly->AddPoint(outInSegPt2);

        pArc2->setStart(outInSegPt2);
        pArc2->setEnd(cir2ToCir3TangentPt1);
        pArc2->setCenter(inPC);
        pArc2->setRadius(inR);
        pArc2->setCCW(ccw2);

        std::vector<std::variant<ElementArc*, ElementPolyline*>> varVec;
        varVec.push_back(pArc1);
        varVec.push_back(pPoly);
        varVec.push_back(pArc2);

        return std::make_tuple(varVec, sweep1, sweep2);
    }

    return std::make_tuple(std::nullopt, 0, 0);
}

bool FlyCutCircle::tryAddArcOutArcIn(ElementArc* pCircle1, ElementArc* pCircle2, ElementArc* pCircle3,
    MxPoint tangentPt1, MxPoint dir1, int r1)
{
    MxPoint cir2ToCir3LeftTangentPt1;
    MxPoint cir2ToCir3LeftTangentPt2;
    MxPoint cir2ToCir3RightTangentPt1;
    MxPoint cir2ToCir3RightTangentPt2;

    if (!GeoUtility::calcTwoOuterTangent(pCircle2, pCircle3,
        cir2ToCir3LeftTangentPt1, cir2ToCir3LeftTangentPt2,
        cir2ToCir3RightTangentPt1, cir2ToCir3RightTangentPt2))
    {
        return false;
    }

    double origOutRatio = 0.3;
    double origInRatio = 0.3;
    double outRatio = origOutRatio;
    double inRatio = origInRatio;
    double stepRatio = 0.1;

    for (int i = 0; i < 3; i++)
    {
        outRatio = origOutRatio + i * stepRatio;

        for (int j = 0; j < 3; j++)
        {
            inRatio = origInRatio + j * stepRatio;

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3LeftTangentPt1, cir2ToCir3LeftTangentPt2, outRatio, inRatio))
            {
                return ok;
            }

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3RightTangentPt1, cir2ToCir3RightTangentPt2, outRatio, inRatio))
            {
                return ok;
            }
        }

        for (int j = 0; j < 3; j++)
        {
            inRatio = origInRatio - j * stepRatio;

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3LeftTangentPt1, cir2ToCir3LeftTangentPt2, outRatio, inRatio))
            {
                return ok;
            }

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3RightTangentPt1, cir2ToCir3RightTangentPt2, outRatio, inRatio))
            {
                return ok;
            }
        }
    }

    for (int i = 0; i < 3; i++)
    {
        outRatio = origOutRatio - i * stepRatio;

        for (int j = 0; j < 3; j++)
        {
            inRatio = origInRatio + j * stepRatio;

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3LeftTangentPt1, cir2ToCir3LeftTangentPt2, outRatio, inRatio))
            {
                return ok;
            }

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3RightTangentPt1, cir2ToCir3RightTangentPt2, outRatio, inRatio))
            {
                return ok;
            }
        }

        for (int j = 0; j < 3; j++)
        {
            inRatio = origInRatio - j * stepRatio;

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3LeftTangentPt1, cir2ToCir3LeftTangentPt2, outRatio, inRatio))
            {
                return ok;
            }

            if (bool ok = calcArcOutArcInOnce(pCircle1, pCircle2, tangentPt1, dir1, r1,
                cir2ToCir3RightTangentPt1, cir2ToCir3RightTangentPt2, outRatio, inRatio))
            {
                return ok;
            }
        }
    }

    return false;
}

std::pair<double, bool> FlyCutCircle::angleFromTangentToPtOnArc(MxPoint pc, int r, MxPoint tangentPt1, MxPoint tangentPt2, MxPoint ptOnArc)
{
    bool onLeft = GeoUtility::ptOnLineLeft(pc, tangentPt1, tangentPt2);
    bool ccw = onLeft;

    double dist = GeoUtility::ptToPtDist(tangentPt1, pc);
    double tol = 100;
    bool tangentPt1OnArc = abs(dist - r) < tol;

    MxPoint startPt = tangentPt1OnArc ? tangentPt1 : tangentPt2;

    double sweep = GeoUtility::calcSweepAngle(startPt, ptOnArc, pc, ccw);
    //if (sweep < 0)
    //{
    //    sweep += M_PI * 2;
    //}

    return std::make_pair(sweep, ccw);
}

std::pair<double, bool> FlyCutCircle::angleFromPtOnArcToTangent(MxPoint pc, int r, MxPoint tangentPt1, MxPoint tangentPt2, MxPoint ptOnArc)
{
    bool onLeft = GeoUtility::ptOnLineLeft(pc, tangentPt1, tangentPt2);
    bool ccw = onLeft;

    double dist = GeoUtility::ptToPtDist(tangentPt1, pc);
    double tol = 100;
    bool tangentPt1OnArc = abs(dist - r) < tol;

    MxPoint endPt = tangentPt1OnArc ? tangentPt1 : tangentPt2;

    double sweep = GeoUtility::calcSweepAngle(ptOnArc, endPt, pc, ccw);
    //if (sweep < 0)
    //{
    //    sweep += M_PI * 2;
    //}

    return std::make_pair(sweep, ccw);
}

bool FlyCutCircle::areTangentsSameDir(MxPoint pc, int r, bool ccw, MxPoint tangentPt1, MxPoint tangentPt2)
{
    bool tangent1OnLeft = ccw;
    bool tangent2OnLeft = GeoUtility::ptOnLineLeft(tangentPt2, pc, tangentPt1);

    if ((tangent1OnLeft && tangent2OnLeft) || (!tangent1OnLeft && !tangent2OnLeft))
    {
        return true;
    }

    return false;
}

bool FlyCutCircle::addOutTangent(ElementArc* pCircle1, ElementArc* pCircle2, MxArcPtrs& edges,
    int startCircleIdx, bool bCheckInterHole,
    MxPoint& p1, MxPoint& p2, MxPoint& q1, MxPoint& q2)
{
    bool bLeftTangentInterPreSmoothEdge = false;
    bool bRightTangentInterPreSmoothEdge = false;
    std::optional<std::pair<MxPoint, MxPoint>> maybeLastPtAndDir;

    if (m_smoothInfoMap.find(pCircle1) != m_smoothInfoMap.end())
    {
        bool ok1 = false;
        bool ok2 = false;

        auto& info = m_smoothInfoMap.at(pCircle1);
        auto& smoothEdges = info.smoothEdges;
        maybeLastPtAndDir = getLastPtAndDir(smoothEdges);

        ok1 = isSegInterSmoothEdge(p1, p2, smoothEdges);
        if (ok1)
        {
            ok2 = isSegInterSmoothEdge(q1, q2, smoothEdges);
        }

        if (ok1)
        {
            bLeftTangentInterPreSmoothEdge = true;
        }

        if (ok2)
        {
            bRightTangentInterPreSmoothEdge = true;
        }
    }

    if (!bLeftTangentInterPreSmoothEdge || !bRightTangentInterPreSmoothEdge)
    {
        SmoothArcInfo info2;
        info2.pPreArc = pCircle1;
        auto pPoly = new ElementPolyline();

        MxPoint localDir;

        MxPoint ptOnArc;
        bool bInter1 = true;
        bool bInter2 = true;

        bool useLeftTangent = false;
        bool useRightTangent = false;

        auto pc = pCircle1->getCenter();
        int r = pCircle1->getRadius();
        bool ccw = pCircle1->getCCW();

        if (!bLeftTangentInterPreSmoothEdge && bRightTangentInterPreSmoothEdge)
        {
            useLeftTangent = true;
        }

        if (bLeftTangentInterPreSmoothEdge && !bRightTangentInterPreSmoothEdge)
        {
            useRightTangent = true;
        }

        if (!bLeftTangentInterPreSmoothEdge && !bRightTangentInterPreSmoothEdge)
        {
            if (maybeLastPtAndDir)
            {
                auto lastPtAndDir = maybeLastPtAndDir.value();
                auto lp = lastPtAndDir.first;
                auto dir = lastPtAndDir.second;

                MxPoint localP1 = lp;
                MxPoint localP2{ lp.x() + dir.x(), lp.y() + dir.y() };

                bool onLeft0 = GeoUtility::ptOnLineLeft(pc, localP1, localP2);
                bool ccw0 = onLeft0;
                bool bSameDir1 = areTangentsSameDir(pc, r, ccw0, p1, p2);
                bool bSameDir2 = areTangentsSameDir(pc, r, ccw0, q1, q2);

                if (bSameDir1)
                {
                    useLeftTangent = true;
                }
                else
                {
                    useRightTangent = true;
                }
            }
            else
            {
                useRightTangent = true;
            }
        }

        if (useLeftTangent)
        {
            bool bSameDir = areTangentsSameDir(pc, r, ccw, p1, p2);
            if (!bSameDir)
            {
                return false;
            }

            bInter1 = bCheckInterHole && isSegInterHole(edges, startCircleIdx, p1, p2);

            if (!bInter1)
            {
                pPoly->AddPoint(p1);
                pPoly->AddPoint(p2);

                localDir.setX(p2.x() - p1.x());
                localDir.setY(p2.y() - p1.y());
                ptOnArc = p2;
            }
        }
        else if (useRightTangent)
        {
            bool bSameDir = areTangentsSameDir(pc, r, ccw, q1, q2);
            if (!bSameDir)
            {
                return false;
            }

            bInter2 = bCheckInterHole && isSegInterHole(edges, startCircleIdx, q1, q2);

            if (!bInter2)
            {
                pPoly->AddPoint(q1);
                pPoly->AddPoint(q2);

                localDir.setX(q2.x() - q1.x());
                localDir.setY(q2.y() - q1.y());
                ptOnArc = q2;
            }
        }

        if (!bInter1 || !bInter2)
        {
            changeCircleDirByDir(pCircle2, ptOnArc, localDir);

            info2.smoothEdges.push_back(pPoly);
            m_smoothInfoMap[pCircle2] = info2;

            return true;
        }
    }

    return false;
}

void FlyCutCircle::calcSmoothEdges(MxArcPtrs& edges, int startCircleIdx, ElementArc* pCircle1, ElementArc* pCircle2)
{
    MxPoint p1;
    MxPoint p2;
    MxPoint q1;
    MxPoint q2;
    bool ok0 = GeoUtility::calcTwoOuterTangent(pCircle1, pCircle2, p1, p2, q1, q2);

    bool foundOutTangent = false;
    bool bCheckInterHole = true;
    if (foundOutTangent = addOutTangent(pCircle1, pCircle2, edges, startCircleIdx, bCheckInterHole, p1, p2, q1, q2))
    {
        double maxSweepAllowed = M_PI * 1.2;
        if (addSmoothArcIn(pCircle1, pCircle2, maxSweepAllowed))
        {
            return;
        }
    }

    if (0)
    {
        calcSmoothArcOut(pCircle1, pCircle2);
    }

    bool foundArcOutArcIn = false;
    if (startCircleIdx + 2 < edges.size())
    {
        if (m_smoothInfoMap.find(pCircle1) == m_smoothInfoMap.end())
        {
            return;
        }

        MxPoint tangentPt1;
        MxPoint dir1;
        auto& info = m_smoothInfoMap.at(pCircle1);
        auto& smoothEdges = info.smoothEdges;
        if (auto maybeLastPtAndDir = getLastPtAndDir(smoothEdges))
        {
            auto lastPtAndDir = maybeLastPtAndDir.value();

            tangentPt1 = lastPtAndDir.first;
            dir1 = lastPtAndDir.second;
        }

        ElementArc* pCircle3 = edges[startCircleIdx + 2];
        int r1 = pCircle1->getRadius();

        foundArcOutArcIn = tryAddArcOutArcIn(pCircle1, pCircle2, pCircle3, tangentPt1, dir1, r1);
    }

    if (!foundOutTangent && !foundArcOutArcIn)
    {
        bool bCheckInterHole = false;
        if (foundOutTangent = addOutTangent(pCircle1, pCircle2, edges, startCircleIdx, bCheckInterHole, p1, p2, q1, q2))
        {
            double maxSweepAllowed = M_PI * 1.2;
            if (addSmoothArcIn(pCircle1, pCircle2, maxSweepAllowed))
            {
                return;
            }
        }
    }

    return;
}

bool FlyCutCircle::isSegInterSmoothEdge(MxPoint p1, MxPoint p2,
    std::vector<std::variant<ElementArc*, ElementPolyline*>>& smoothEdges)
{
    for (auto pEle : smoothEdges)
    {
        bool sweepFromLeft;
        MxPoint interPt1;
        MxPoint interPt2;

        auto rel = EdgeRel::EDGE_REL_DISJOINT;

        if (std::holds_alternative<ElementArc*>(pEle)) {
            ElementArc* pArc = std::get<ElementArc*>(pEle);

            rel = GeoUtility::calcSegEdgeRel(p1, p2, pArc, interPt1, interPt2, sweepFromLeft);
        }
        else if (std::holds_alternative<ElementPolyline*>(pEle)) {
            ElementPolyline* pPoly = std::get<ElementPolyline*>(pEle);

            rel = GeoUtility::calcSegEdgeRel(p1, p2, pPoly, interPt1, interPt2, sweepFromLeft);
        }

        if (rel != EdgeRel::EDGE_REL_DISJOINT)
        {
            return true;
        }
    }

    return false;
}

bool FlyCutCircle::isSegInterHole(MxArcPtrs& edges, int startCircleIdx, MxPoint p1, MxPoint p2)
{
    auto s = edges.size();
    for (int i = startCircleIdx; i >= 0; i--)
    {
        auto pCircle = edges.at(i);

        if (m_smoothInfoMap.find(pCircle) != m_smoothInfoMap.end())
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();

            if (GeoUtility::isSegCircleInter(p1, p2, pc, r))
            {
                return true;
            }
        }
    }

    return false;
}

void FlyCutCircle::sortCircles(MxArcPtrs& edges, CIRCLE_ORDER order, MxArcPtrMatrix& circleMatrix)
{
    std::set<double, DoubleLessComparator> xSet;
    std::set<double, DoubleLessComparator> ySet;

    // set default order.
    if (order == C_ORDER_NONE || order == C_ORDER_IN_TO_OUT ||
        order == C_ORDER_CW || order == C_ORDER_CCW)
    {
        for (auto& circle : edges)
        {
            auto pCir = circle;
            if (!pCir)
            {
                continue;
            }
            auto center = pCir->getCenter();
            xSet.insert(center.x());
            ySet.insert(center.y());
        }

        int xSize = static_cast<int>(xSet.size());
        int ySize = static_cast<int>(ySet.size());
        if (xSize > 0 && ySize > 0)
        {
            if (xSize < ySize)
            {
                order = C_ORDER_LEFT_TO_RIGHT;
            }
            else
            {
                order = C_ORDER_BOT_TO_TOP;
            }
        }
    }
    else if (order == C_ORDER_MIN_DIST)
    {
        //int nCol;
        //int nRow;
        bool bColMajor = GeoUtility::isColumnMajored(edges);

        order = bColMajor ? C_ORDER_LEFT_TO_RIGHT : C_ORDER_TOP_TO_BOT;

        m_pCircleParam->order = order;
    }

    if (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT || order == C_ORDER_TOP_TO_BOT || order ==
        C_ORDER_BOT_TO_TOP)
    {
        groupCirclesOrthogonally(edges, order, circleMatrix);

        adjustStartPoints(circleMatrix, order);
    }
}

void FlyCutCircle::groupCirclesOrthogonally(MxArcPtrs& edges, CIRCLE_ORDER order, MxArcPtrMatrix& circleMatrix)
{
    auto pCir0 = edges[0];
    if (!pCir0)
    {
        return;
    }

    double tol_pc = pCir0->getRadius() / 10;
    auto visitor1 = circleOrderToComparator[order];

    bool bVertical = (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT);

    // sort vertically / horizontall
    std::sort(edges.begin(), edges.end(), visitor1);

    // group by pc
    double currentX = edges[0]->getCenter().x();
    double currentY = edges[0]->getCenter().y();
    MxArcPtrs oneLineCircles;

    for (auto& circle : edges)
    {
        auto pCir = circle;
        if (!pCir)
        {
            continue;
        }

        double x = pCir->getCenter().x();
        double y = pCir->getCenter().y();

        double delta = bVertical ? abs(currentX - x) : abs(currentY - y);

        if (delta < tol_pc)
        {
            oneLineCircles.push_back(pCir);
        }
        else
        {
            int lineIndex = static_cast<int>(circleMatrix.size());
            auto visitor2 = circleVisitor2(order, lineIndex);

            std::sort(oneLineCircles.begin(), oneLineCircles.end(), visitor2);
            circleMatrix.push_back(oneLineCircles);
            oneLineCircles.clear();

            currentX = x;
            currentY = y;
            oneLineCircles.push_back(pCir);
        }
    }

    int lineIndex = static_cast<int>(circleMatrix.size());
    auto visitor2 = circleVisitor2(order, lineIndex);
    std::sort(oneLineCircles.begin(), oneLineCircles.end(), visitor2);
    circleMatrix.push_back(oneLineCircles);
}

void FlyCutCircle::adjustStartPoints(MxArcPtrMatrix& circleMatrix, CIRCLE_ORDER order)
{
    int lineIndex = -1;

    auto visitor = [order, lineIndex](EleArcPtr pArc)
        {
            auto pc = pArc->getCenter();
            int pcx = pc.x();
            int pcy = pc.y();
            int psx = 0;
            int psy = 0;
            int r = pArc->getRadius();
            //bool ccw = false;
            //bool bEvenLine = lineIndex % 2 == 0;

            if (order == C_ORDER_LEFT_TO_RIGHT)
            {
                psx = pcx - r;
                psy = pcy;
            }
            else if (order == C_ORDER_RIGHT_TO_LEFT)
            {
                psx = pcx + r;
                psy = pcy;
            }
            else if (order == C_ORDER_TOP_TO_BOT)
            {
                psx = pcx;
                psy = pcy - r;
                //ccw = bEvenLine ?
            }
            else if (order == C_ORDER_BOT_TO_TOP)
            {
                psx = pcx;
                psy = pcy + r;
            }
            else
            {
                psx = pcx + r;
                psy = pcy;
            }

            pArc->setStart({ psx, psy });
            pArc->setEnd({ psx, psy });
            //pArc->setCCW(ccw);
        };

    for (size_t i = 0; i < circleMatrix.size(); i++)
    {
        lineIndex = (int)i;
        MxArcPtrs& oneLineCircles = circleMatrix[i];
        std::for_each(oneLineCircles.begin(), oneLineCircles.end(), visitor);
    }
}

bool FlyCutCircle::trySmoothByOuterCoTangent(MxArcPtr circle1, MxArcPtr circle2, std::vector<MxEdgePtr>& edges)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    if (!pCir1 || !pCir2)
    {
        return false;
    }

    //const MxPoint& ps1 = pCir1->GetFirstPoint();
    //const auto& pc1 = pCir1->getCenter();
    //const auto& pc2 = pCir2->getCenter();

    // 1. seg1
    MxPoint tp1;
    MxPoint tp2;
    if (!GeoUtility::calcOuterTangent(pCir1, pCir2, tp1, tp2))
    {
        return false;
    }

    if (checkSegCutHole(tp1, tp2))
    {
        return false;
    }

    if (GeoUtility::samePoint(circle1->GetFirstPoint(), tp1))
    {
        MxEdgePtr lightOffSeg = GeoUtility::makeSeg(tp1, tp2);
        lightOffSeg->m_cLaserOpen = 0;
        lightOffSeg->setTechType(TECH_FLYCUT_OFF);

        edges.push_back(lightOffSeg);

        return true;
    }

    if (checkSegCutLastOfflightSeg(tp1, tp2))
    {
        return false;
    }

    bool ok = adjustLastCircleAndSmooth(tp1, tp2);
    if (!ok)
    {
        return false;
    }

    MxEdgePtr lightOffSeg = GeoUtility::makeSeg(tp1, tp2);
    lightOffSeg->m_cLaserOpen = 0;
    lightOffSeg->setTechType(TECH_FLYCUT_OFF);

    edges.push_back(lightOffSeg);

    return true;
}

// circle1的起始点在拐点处，不允许更改。circle2的起始点可以更改
bool FlyCutCircle::trySmoothSmallTurning(MxArcPtr circle1, MxArcPtr circle2)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    if (!pCir1 || !pCir2)
    {
        return false;
    }

    bool bCircle1OnCircle2Top = GeoUtility::isOnTop(pCir1, pCir2);
    //bool bCircle2OnCircle1Top = GeoUtility::isOnTop(pCir2, pCir1);
    bool bCircle1OnCircle2Left = GeoUtility::isOnLeft(pCir1, pCir2);
    //bool bCircle2OnCircle1Left = GeoUtility::isOnLeft(pCir2, pCir1);
    //bool bVerticalLayout = bCircle1OnCircle2Top || bCircle2OnCircle1Top;
    //bool bHorizontalLayout = bCircle1OnCircle2Left || bCircle2OnCircle1Left;
    bool bVerticalLayout = false;
    bool bHorizontalLayout = false;

    auto order = m_pCircleParam->order;
    if (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT)
    {
        bHorizontalLayout = true;
    }
    else if (order == C_ORDER_TOP_TO_BOT || order == C_ORDER_BOT_TO_TOP)
    {
        bVerticalLayout = true;
    }

    // check circles placement
    if (!bVerticalLayout && !bHorizontalLayout)
    {
        return false;
    }

    // check whether circles are near enough
    //double pc2pcDist = bVerticalLayout ? abs(pcx1 - pcx2) : abs(pcy1 - pcy2);
    //double minCircleToCircleDist = pc2pcDist - r1 - r2;
    //if (abs(minCircleToCircleDist) > std::min(r1, r2))
    //{
    //	return false;
    //}

    std::vector<MxEdgePtr> edges;

    // check whether circle1 start point is valid
    if (bHorizontalLayout && !bVerticalLayout)
    {
        if (!GeoUtility::isLeftPt(pCir1, pCir1->GetFirstPoint()) && !GeoUtility::isRightPt(
            pCir1, circle1->GetFirstPoint()))
        {
            return false;
        }
    }

    if (bVerticalLayout && !bHorizontalLayout)
    {
        if (!GeoUtility::isTopPt(pCir1, pCir1->GetFirstPoint()) && !GeoUtility::isBotPt(pCir1, pCir1->GetFirstPoint()))
        {
            return false;
        }
    }

    bool ccw = pCir1->getCCW();

    bool bSegFirst = false;
    //double tolLen = 2;
    if (bVerticalLayout)
    {
        MxPoint arcStart;
        MxPoint arcEnd;
        MxPoint segStart;
        MxPoint segEnd;
        bool bCenter1OnCenter2Left = pCir1->getCenter().x() < pCir2->getCenter().x();

        if (bCircle1OnCircle2Top)
        {
            if ((bCenter1OnCenter2Left && ccw) || (!bCenter1OnCenter2Left && !ccw))
            {
                bSegFirst = true;
                segStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_BOT);
                arcEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_TOP);

                segEnd.setX(pCir2->getCenter().x());
                segEnd.setY(segStart.y());

                arcStart = segEnd;
            }
            else
            {
                segEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_TOP);
                arcStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_BOT);

                arcEnd.setX(pCir1->getCenter().x());
                arcEnd.setY(segEnd.y());

                segStart = arcEnd;
            }
        }
        else
        {
            if ((bCenter1OnCenter2Left && !ccw) || (!bCenter1OnCenter2Left && ccw))
            {
                bSegFirst = true;
                segStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_TOP);
                arcEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_BOT);

                segEnd.setX(pCir2->getCenter().x());
                segEnd.setY(segStart.y());

                arcStart = segEnd;
            }
            else
            {
                segEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_BOT);
                arcStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_TOP);

                arcEnd.setX(pCir1->getCenter().x());
                arcEnd.setY(segEnd.y());

                segStart = arcEnd;
            }
        }

        MxEdgePtr lightOffSeg = nullptr;
        if (!GeoUtility::samePoint(segStart, segEnd))
        {
            lightOffSeg = GeoUtility::makeSeg(segStart, segEnd);
            lightOffSeg->m_cLaserOpen = 0;
            lightOffSeg->setTechType(TECH_FLYCUT_OFF);
        }

        MxPoint center = GeoUtility::midPt(arcStart, arcEnd);
        double r = abs(arcStart.y() - arcEnd.y()) / 2;
        ElementArc* arc = GeoUtility::makeArc(center, arcStart, arcEnd, r, !pCir1->getCCW());
        arc->m_cLaserOpen = 0;
        arc->setTechType(TECH_FLYCUT_OFF);
        //QList<MxPoint> BasePointList;
        //GeoUtility::div_circle_pri(BasePointList, pcx, pcy, r, startAng, endAng);
        //arc->m_BasePointList = BasePointList;

        //if (lightOffSeg.dLength > tolLen)
        if (lightOffSeg)
        {
            if (bSegFirst)
            {
                edges.push_back(lightOffSeg);
                edges.push_back(arc);
            }
            else
            {
                edges.push_back(arc);
                edges.push_back(lightOffSeg);
            }
        }
        else
        {
            edges.push_back(arc);
        }

        if (checkSegCutHole(segStart, segEnd))
        {
            return false;
        }

        addPathEdgePtrs(edges);
        return true;
    }

    if (bHorizontalLayout)
    {
        MxPoint arcStart;
        MxPoint arcEnd;
        MxPoint segStart;
        MxPoint segEnd;
        bool bCenter1OnCenter2Top = pCir1->getCenter().y() >= pCir2->getCenter().y();

        if (bCircle1OnCircle2Left)
        {
            if ((!bCenter1OnCenter2Top && ccw) || (!bCenter1OnCenter2Top && !ccw))
            {
                bSegFirst = true;
                arcEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_LEFT);
                segStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_RIGHT);

                segEnd.setX(segStart.x());
                segEnd.setY(arcEnd.y());
                arcStart = segEnd;
            }
            else
            {
                arcStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_RIGHT);
                segEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_LEFT);

                arcEnd.setX(segEnd.x());
                arcEnd.setY(arcStart.y());
                segStart = arcEnd;
            }
        }
        else
        {
            if ((!bCenter1OnCenter2Top && !ccw) || (!bCenter1OnCenter2Top && ccw))
            {
                bSegFirst = true;
                arcEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_RIGHT);
                segStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_LEFT);

                segEnd.setX(segStart.x());
                segEnd.setY(arcEnd.y());
                arcStart = segEnd;
            }
            else
            {
                arcStart = GeoUtility::getCircleTurningPt(pCir1, CIRCLE_POS_LEFT);
                segEnd = GeoUtility::getCircleTurningPt(pCir2, CIRCLE_POS_RIGHT);

                arcEnd.setX(segEnd.x());
                arcEnd.setY(arcStart.y());
                segStart = arcEnd;
            }
        }

        MxEdgePtr lightOffSeg = nullptr;
        if (!GeoUtility::samePoint(segStart, segEnd))
        {
            lightOffSeg = GeoUtility::makeSeg(segStart, segEnd);
            lightOffSeg->m_cLaserOpen = 0;
            lightOffSeg->setTechType(TECH_FLYCUT_OFF);
        }

        MxPoint center = GeoUtility::midPt(arcStart, arcEnd);
        double r = abs(arcStart.x() - arcEnd.x()) / 2;
        MxEdgePtr arc = GeoUtility::makeArc(center, arcStart, arcEnd, r, !pCir1->getCCW());
        arc->m_cLaserOpen = 0;
        arc->setTechType(TECH_FLYCUT_OFF);

        //if (lightOffSeg.dLength > tolLen)
        if (true)
        {
            if (bSegFirst)
            {
                edges.push_back(lightOffSeg);
                edges.push_back(arc);
            }
            else
            {
                edges.push_back(arc);
                edges.push_back(lightOffSeg);
            }
        }
        else
        {
            edges.push_back(arc);
        }

        if (checkSegCutHole(segStart, segEnd))
        {
            return false;
        }

        addPathEdgePtrs(edges);
        return true;
    }

    return false;
}

// circle1的起始点在拐点处，不允许更改。circle2的起始点，方向，都可以更改
// 从circle1的起始点，与circle1相切，与circle1方向一致的方向切出去。然后走线段，再与circle2内切。
// circle2的出点，尽量在和circle3的公切线上。公切线选择与circle方向一致的那条
// 如果circle1的切线与circle2相交，则走线弧，否则，走弧线弧
bool FlyCutCircle::trySmoothByInnerTangent(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr circle3, bool bCircleValid)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    auto pCir3 = circle3;
    if (!pCir1 || !pCir2 || !pCir3)
    {
        return false;
    }

    MxSegPtr tangentSeg = GeoUtility::calcTangent(pCir1, pCir1->GetFirstPoint());
    //double dist = GeoUtility::ptToLineDist(pCir1->getCenter(), tangentSeg->GetFirstPoint(), tangentSeg->GetLastPoint());

    MxPoint foot;
    double perpDist = -1;
    [[maybe_unused]] bool ok0 = GeoUtility::calcFootOnSeg(pCir2->getCenter(), tangentSeg->GetFirstPoint(), tangentSeg->GetLastPoint(),
        foot, perpDist);

    bool ok = false;
    if (perpDist < pCir2->getRadius())
    {
        if (bCircleValid)
        {
            ok = trySmoothByInnerTangentSegArc(pCir1, pCir2, pCir3, tangentSeg);
        }
        else
        {
            MxSegPtr circle1TangentSeg = GeoUtility::calcTangent(pCir1, pCir1->GetFirstPoint());
            ok = trySmoothByInnerTangentSegArc(pCir1, pCir2, circle1TangentSeg);
        }
    }
    else
    {
        ok = trySmoothByInnerTangentArcSegArc(circle1, circle2, circle3, bCircleValid);
        if (ok)
        {
            return ok;
        }
    }

    return ok;
}

bool FlyCutCircle::trySmoothByInnerTangentSegArc(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr circle3,
    MxSegPtr circle1TangentSeg)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    auto pCir3 = circle3;
    if (!pCir1 || pCir2 || pCir3)
    {
        return false;
    }

    auto pc2 = pCir2->getCenter();

    MxPoint tp1_1;
    MxPoint tp1_2;
    bool ok = GeoUtility::calcOuterTangent(pCir2, pCir3, tp1_1, tp1_2);
    if (!ok)
    {
        return false;
    }
    bool onLeft1 = GeoUtility::ptOnLineLeft(tp1_1, circle1TangentSeg->GetFirstPoint(),
        circle1TangentSeg->GetLastPoint());
    bool innerArcCCW1 = onLeft1;

    MxSegPtr smoothSeg1;
    MxArcPtr smoothArc1;
    MxSegPtr circle2TangentSeg1 = GeoUtility::makeSeg(tp1_1, tp1_2);
    bool ok1 = smoothByInnerTangentSegArc(circle2, circle2TangentSeg1, circle1TangentSeg, innerArcCCW1, &smoothSeg1,
        &smoothArc1);
    if (!ok1)
    {
        return false;
    }
    addPathEdge(smoothSeg1);
    addPathEdge(smoothArc1);

    /******************************************************************/
    GeoUtility::reverseArc(pCir2);
    MxPoint tp2_1;
    MxPoint tp2_2;
    bool ok2 = GeoUtility::calcOuterTangent(pCir2, pCir3, tp2_1, tp2_2);
    if (!ok2)
    {
        return false;
    }
    bool onLeft2 = GeoUtility::ptOnLineLeft(tp2_1, circle1TangentSeg->GetFirstPoint(),
        circle1TangentSeg->GetLastPoint());
    bool innerArcCCW2 = onLeft2;
    GeoUtility::reverseArc(pCir2);

    MxSegPtr smoothSeg2;
    MxArcPtr smoothArc2;
    MxSegPtr circle2TangentSeg2 = GeoUtility::makeSeg(tp2_1, tp2_2);
    bool ok3 = smoothByInnerTangentSegArc(circle2, circle2TangentSeg2, circle1TangentSeg, innerArcCCW2, &smoothSeg2,
        &smoothArc2);
    if (ok3)
    {
        addPathEdge(smoothSeg2);
        addPathEdge(smoothArc2);
        return true;
    }

    return false;
}

bool FlyCutCircle::trySmoothByInnerTangentSegArc(MxArcPtr circle1, MxArcPtr circle2, MxSegPtr circle1TangentSeg)
{
    auto pCir1 = circle1;
    auto pCir2 = circle2;
    if (!pCir1 || pCir2)
    {
        return false;
    }

    bool bCircle1OnCircle2Top = GeoUtility::isOnTop(pCir1, pCir2);
    bool bCircle2OnCircle1Top = GeoUtility::isOnTop(pCir2, pCir1);
    bool bCircle1OnCircle2Left = GeoUtility::isOnLeft(pCir1, pCir2);
    bool bCircle2OnCircle1Left = GeoUtility::isOnLeft(pCir2, pCir1);

    if (!bCircle1OnCircle2Top && !bCircle2OnCircle1Top && !bCircle1OnCircle2Left && !bCircle2OnCircle1Left)
    {
        return false;
    }

    MxSegPtr smoothSeg;
    MxArcPtr smoothArc;
    bool onLeft = GeoUtility::ptOnLineLeft(pCir2->getCenter(), circle1TangentSeg->GetFirstPoint(),
        circle1TangentSeg->GetLastPoint());
    bool innerArcCCW = onLeft;
    MxSegPtr circle2TangentSeg = GeoUtility::calcTangent(pCir2, pCir2->GetFirstPoint());
    bool ok = smoothByInnerTangentSegArc(pCir2, circle2TangentSeg, circle1TangentSeg, innerArcCCW, &smoothSeg,
        &smoothArc);

    if (ok)
    {
        addPathEdge(smoothSeg);
        addPathEdge(smoothArc);
        return true;
    }

    pCir2 = GeoUtility::reverseArc(pCir2);
    circle2TangentSeg = GeoUtility::calcTangent(pCir2, pCir2->GetFirstPoint());
    onLeft = GeoUtility::ptOnLineLeft(circle2TangentSeg->GetFirstPoint(), circle1TangentSeg->GetFirstPoint(),
        circle1TangentSeg->GetLastPoint());
    innerArcCCW = onLeft;
    ok = smoothByInnerTangentSegArc(circle2, circle2TangentSeg, circle1TangentSeg, innerArcCCW, &smoothSeg, &smoothArc);
    if (ok)
    {
        addPathEdge(smoothSeg);
        addPathEdge(smoothArc);
        return true;
    }

    return false;
}

bool FlyCutCircle::trySmoothByInnerTangentArcSegArc(MxArcPtr circle1, MxArcPtr circle2, MxArcPtr& circle3,
    bool bCircle3Valid)
{
    MxEdgePtr lastArc;
    if (!getLastPathEdge(lastArc))
    {
        return false;
    }

    auto pArc = dynamic_cast<ElementArc*>(lastArc);
    if (!pArc)
    {
        return false;
    }

    MxSegPtr tangentSeg = GeoUtility::calcTangent(pArc, lastArc->GetFirstPoint());
    MxPoint dir1{ tangentSeg->GetLastPoint() - tangentSeg->GetFirstPoint() };

    // 连接的圆弧的半径，不应大于：第二个圆的入点和第一个圆的切线的垂直距离
    MxPoint cutPoint;
    if (!GeoUtility::locateCircle2CutPoint(circle2, circle3, bCircle3Valid, tangentSeg, cutPoint))
    {
        return false;
    }

    MxPoint ptOnArc2 = cutPoint;
    double dist = GeoUtility::distPtToLine(ptOnArc2, tangentSeg->GetFirstPoint(), tangentSeg->GetLastPoint());
    double r = abs(dist * 0.3);

    {
        MxPoint center1;
        auto ptOnArc1 = circle1->GetFirstPoint();
        bool ccw1 = circle1->getCCW();
        GeoUtility::calcCenterByTangent(ptOnArc1, dir1, !ccw1, r, center1);

        bool ccw2 = !ccw1;
        circle2->setCCW(ccw2);
        MxEdgePtr tangentSeg2 = GeoUtility::calcTangent(circle2, cutPoint);
        MxPoint dir2{ tangentSeg2->GetLastPoint() - tangentSeg2->GetFirstPoint() };
        MxPoint center2;
        GeoUtility::calcCenterByTangent(cutPoint, dir2, ccw2, r, center2);

        MxArcPtr circle1OuterTangentCircle = GeoUtility::makeCircle(center1, ptOnArc1, r, ccw1);
        MxArcPtr circle2InnerTangentCircle = GeoUtility::makeCircle(center2, ptOnArc2, r, ccw2);

        EdgePtrs edges;
        if (calcSmoothByInnerCoTangent(circle1OuterTangentCircle, circle2InnerTangentCircle,
            tangentSeg->GetFirstPoint(), ptOnArc2, dir1, dir2, edges))
        {
            addPathEdgePtrs(edges);

            auto smoothArc = edges[edges.size() - 1];
            auto pArc0 = dynamic_cast<ElementArc*>(smoothArc);
            if (!pArc0)
            {
                MxEdgePtr tangentSeg0 = GeoUtility::calcTangent(pArc0, smoothArc->GetFirstPoint());
                MxPoint dir{ tangentSeg0->GetLastPoint() - tangentSeg0->GetFirstPoint() };
                GeoUtility::adjustCirclePsAndClock(circle2, pArc0->GetLastPoint(), pArc0->getCCW());

                cutOneCircle(circle2);

                return true;
            }
        }
    }

    return false;
}

// 输入：圆circle和它的切线段circleTangentSeg，与另一条直线otherSeg
// 输出：与直线otherSeg相切，且与circle相切于circleTangentSeg的起始点的弧。以及直线otherSeg远端，到它与上述弧的切点所构成的线段
bool FlyCutCircle::smoothByInnerTangentSegArc(const MxArcPtr circle, const MxSegPtr circleTangentSeg,
    const MxSegPtr otherSeg, bool innerArcCCW, MxSegPtr* smoothSeg,
    MxArcPtr* smoothArc)
{
    auto tp1 = circleTangentSeg->GetFirstPoint();
    auto tp2 = circleTangentSeg->GetLastPoint();
    auto pc = circle->getCenter();

    MxPoint pc2ToTp1Vec{ tp1.x() - pc.x(), tp1.y() - pc.y() };
    MxPoint rotatedVec = innerArcCCW ? GeoUtility::rotate90CCW(pc2ToTp1Vec) : GeoUtility::rotate90CCW(pc2ToTp1Vec);

    bool bSameDir = GeoUtility::sameDir(tp1, tp2, { 0, 0 }, rotatedVec);
    if (!bSameDir)
    {
        return false;
    }

    MxPoint apex;
    if (!GeoUtility::calcLinesInter(circleTangentSeg, otherSeg, apex))
    {
        return false;
    }

    double apexToTpDist = GeoUtility::ptToPtDist(apex, circleTangentSeg->GetFirstPoint());
    MxPoint otherSegDir = GeoUtility::getSegDir(otherSeg);
    MxPoint innerCircleTangent2Start = GeoUtility::extendPt(apex, otherSegDir, -apexToTpDist);

    MxPoint innerCircleTangent1Dir = GeoUtility::getSegDir(circleTangentSeg);
    MxPoint innerCircleTangent2Dir = GeoUtility::reverseDir(otherSegDir);
    GeoDoublePoint normalizedDir1 = GeoUtility::normalize(innerCircleTangent1Dir);
    GeoDoublePoint normalizedDir2 = GeoUtility::normalize(innerCircleTangent2Dir);

    GeoUtility::calcArcByTangents(circleTangentSeg->GetFirstPoint(), innerCircleTangent2Start, normalizedDir1,
        normalizedDir2, smoothArc);

    *smoothSeg = GeoUtility::makeSeg(otherSeg->GetFirstPoint(), (*smoothArc)->GetFirstPoint());

    return true;
}

MxPoint FlyCutCircle::nearestTurningPoint(MxArcPtr circle, const MxPoint& pt)
{
    double r = circle->getRadius();
    MxPoint p1{ static_cast<int>(circle->getCenter().x() + r), (circle->getCenter().y()) };
    MxPoint p2{ (circle->getCenter().x()), static_cast<int>(circle->getCenter().y() + r) };
    MxPoint p3{ static_cast<int>(circle->getCenter().x() - r), (circle->getCenter().y()) };
    MxPoint p4{ (circle->getCenter().x()), static_cast<int>(circle->getCenter().y() - r) };

    double d1 = GeoUtility::ptToPtDistSimple(pt, p1);
    double d2 = GeoUtility::ptToPtDistSimple(pt, p2);
    double d3 = GeoUtility::ptToPtDistSimple(pt, p3);
    double d4 = GeoUtility::ptToPtDistSimple(pt, p4);

    double minDist = std::min(std::min(d1, d2), std::min(d3, d4));

    if (abs(minDist - d1) < tol_zero)
    {
        return p1;
    }

    if (abs(minDist - d2) < tol_zero)
    {
        return p2;
    }

    if (abs(minDist - d3) < tol_zero)
    {
        return p3;
    }

    if (abs(minDist - d4) < tol_zero)
    {
        return p4;
    }

    return {};
}

// 按旋转方向寻找下一个90度倍数的点，但是距离pt点必须大于1/8圆弧,或半径的一半。即，pt附近非常近的转折点要去掉
MxPoint FlyCutCircle::nextTurningPointRoughly(MxArcPtr circle, const MxPoint& pt)
{
    MxPoint nearestTurningPt = nearestTurningPoint(circle, pt);
    MxPoint nextTurningPt = nextTurningPointExactly(circle, pt);

    return nextTurningPt;
}

MxPoint FlyCutCircle::nextTurningPointExactly(MxArcPtr circle, const MxPoint& pt)
{
    MxPoint nextTurningPt;

    double r = circle->getRadius();
    MxPoint p1{ static_cast<int>(circle->getCenter().x() + r), (circle->getCenter().y()) };
    MxPoint p2{ (circle->getCenter().x()), static_cast<int>(circle->getCenter().y() + r) };
    MxPoint p3{ static_cast<int>(circle->getCenter().x() - r), (circle->getCenter().y()) };
    MxPoint p4{ (circle->getCenter().x()), static_cast<int>(circle->getCenter().y() - r) };
    bool ccw = circle->getCCW();

    if (GeoUtility::samePoint(pt, p1))
    {
        return ccw ? p2 : p4;
    }

    if (GeoUtility::samePoint(pt, p2))
    {
        return ccw ? p3 : p1;
    }

    if (GeoUtility::samePoint(pt, p3))
    {
        return ccw ? p4 : p2;
    }

    if (GeoUtility::samePoint(pt, p4))
    {
        return ccw ? p1 : p3;
    }

    return nextTurningPt;
}

void FlyCutCircle::cutFirstCirlce(MxArcPtr circle)
{
    auto order = m_pCircleParam->order;
    MxPoint startPt;

    // adjust
    if (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT)
    {
        // the right pt
        startPt.setX(circle->getCenter().x() + circle->getRadius());
        startPt.setY(circle->getCenter().y());
    }
    else if (order == C_ORDER_TOP_TO_BOT || order == C_ORDER_BOT_TO_TOP)
    {
        // the botttom pt
        startPt.setX(circle->getCenter().x());
        startPt.setY(circle->getCenter().y() - circle->getRadius());
    }
    circle->setCCW(true);

    GeoUtility::adjustFullArcStart(circle, startPt);

    circle->m_cLaserOpen = 1;
    circle->setTechType(TECH_MOVE);

    addPathEdge(circle);
}

void FlyCutCircle::cutOneCircle(MxEdgePtr circle)
{
    circle->m_cLaserOpen = 1;
    circle->setTechType(TECH_MOVE);

    addPathEdge(circle);
}

bool FlyCutCircle::replaceByOneArcCircle(MxShapePtr& shape, CIRCLE_ORDER order)
{
    int s = shape->GetEleListCount();
    if (s == 0)
    {
        return false;
    }

    int tol = 10;
    auto firstEdge = shape->GetEleListNode(0);

    MxPoint pc;
    int r;
    bool bCircle = false;
    auto circle = dynamic_cast<ElementCircle*>(firstEdge);
    if (circle)
    {
        bCircle = true;

        r = circle->getRadius();
        pc = circle->getCenter();
    }
    else
    {
        auto pFirstArc = dynamic_cast<ElementArc*>(firstEdge);
        if (!pFirstArc)
        {
            return false;
        }

        auto firstPc = pFirstArc->getCenter();
        if (s == 1)
        {
            auto ps1 = pFirstArc->getStart();
            auto pe1 = pFirstArc->getEnd();
            if (!GeoUtility::samePoint(pe1, ps1))
            {
                return false;
            }

            pc = firstPc;
            r = pFirstArc->getRadius();

            bCircle = true;
        }
        else
        {
            int nLen = shape->GetEleListCount();
            for (size_t i = 0; i < nLen; i++)
            {
                auto pArc1 = dynamic_cast<ElementArc*>(shape->GetEleListNode(i));
                auto pArc2 = dynamic_cast<ElementArc*>(shape->GetEleListNode((i + 1) % s));

                auto pc1 = pArc1->getCenter();
                auto pc2 = pArc2->getCenter();
                if (!GeoUtility::samePoint(pc1, pc2, tol))
                {
                    return false;
                }

                auto pe1 = pArc1->getEnd();
                auto ps2 = pArc2->getStart();
                if (!GeoUtility::samePoint(pe1, ps2, tol))
                {
                    return false;
                }
            }

            pc = firstPc;
            r = pFirstArc->getRadius();
            bCircle = true;
        }
    }

    if (!bCircle)
    {
        return false;
    }

    //bool bVertical = (order == C_ORDER_LEFT_TO_RIGHT || order == C_ORDER_RIGHT_TO_LEFT);
    int pcx = pc.x();
    int pcy = pc.y();
    int psx = 0;
    int psy = 0;

    if (order == C_ORDER_LEFT_TO_RIGHT)
    {
        psx = pcx - r;
        psy = pcy;
    }
    else if (order == C_ORDER_RIGHT_TO_LEFT)
    {
        psx = pcx + r;
        psy = pcy;
    }
    else if (order == C_ORDER_TOP_TO_BOT)
    {
        psx = pcx;
        psy = pcy + r;
    }
    else if (order == C_ORDER_BOT_TO_TOP)
    {
        psx = pcx;
        psy = pcy - r;
    }
    else
    {
        psx = pcx + r;
        psy = pcy;
    }

    MxPoint ps{ psx, psy };

    auto pNewCir = new ElementArc();
    pNewCir->setStart(ps);
    pNewCir->setEnd(ps);
    pNewCir->setCenter(pc);
    pNewCir->setRadius(r);

    pNewCir->m_dAngleStart = 0;
    pNewCir->m_dAngleEnd = M_PI * 2;

    m_circles.push_back(pNewCir);

    return true;
}

bool FlyCutCircle::getFirstLastPts(const std::vector<MxEdgePtr>& edges, MxPoint& ps, MxPoint& pe)
{
    if (edges.empty())
    {
        return false;
    }

    const auto& firstEdge = edges[0];
    const auto& lastEdge = edges[edges.size() - 1];

    ps = firstEdge->GetFirstPoint();
    pe = lastEdge->GetLastPoint();

    return true;
}

void FlyCutCircle::tryReverse(MxArcPtrs& circles, const MxPoint& pt)
{
    if (circles.size() < 2)
    {
        return;
    }

    auto pCir0 = circles[0];
    auto pCir1 = circles[circles.size() - 1];
    if (!pCir0 || !pCir1)
    {
        return;
    }

    auto pc1 = pCir0->getCenter();
    auto pc2 = pCir1->getCenter();
    double d1 = GeoUtility::ptToPtDist(pt, pc1);
    double d2 = GeoUtility::ptToPtDist(pt, pc2);
    if (d2 < d1)
    {
        std::reverse(circles.begin(), circles.end());
    }
}

bool FlyCutCircle::adjustLastCircleAndSmooth(const MxPoint& tp1, const MxPoint& tp2)
{
    int nLen = m_pCurve->GetEleListCount();
    for (int i = nLen - 1; i >= 0; i--)
    {
        auto edge = m_pCurve->GetEleListNode(i);
        auto oldStartPt = edge->GetFirstPoint();

        auto pCir = dynamic_cast<ElementArc*>(edge);
        if (!pCir || pCir->m_cLaserOpen != 1)
        {
            continue;
        }

        if (m_pCurve->GetEleListCount() == 1)
        {
            GeoUtility::adjustCirclePsAndClock(pCir, tp1, tp2);
            return true;
        }
        bool ccw = pCir->getCCW();
        auto pc = pCir->getCenter();
        MxEdgePtr arc = GeoUtility::makeArc(pc, oldStartPt, tp1, pCir->getRadius(), ccw);

        //double ang = GeoUtility::calcAngleSigned(oldStartPt, pc, tp1, ccw);
        double ang = GeoUtility::calcAngle(oldStartPt, pc, tp1, ccw);

        if (abs(ang) > M_PI * 1.2)
        {
            return false;
        }

        GeoUtility::adjustFullArcStart(pCir, tp1);
        insertPathEdge(arc, i);

        break;
    }

    return true;
}

bool FlyCutCircle::getNextCircle(const MxArcPtrMatrix& circleMatrix, int i, int j, MxArcPtr& circle)
{
    auto& circleArr = circleMatrix[i];
    if (j + 1 <= circleArr.size() - 1)
    {
        circle = circleArr[j + 1];
        return true;
    }

    if (i + 1 >= circleMatrix.size())
    {
        return false;
    }

    auto& nextCircleArr = circleMatrix[i + 1];
    if (nextCircleArr.empty())
    {
        return false;
    }

    circle = nextCircleArr[0];

    return true;
}

bool FlyCutCircle::checkSegCutNextArray(MxPoint& p1, MxPoint& p2, const MxArcPtrs& circles)
{
    for (size_t i = 1; i < circles.size(); i++)
    {
        auto& circle = circles[i];
        auto pCir = circle;
        if (!pCir)
        {
            return false;
        }
        //double r = pCir->getRadius();

        if (GeoUtility::isSegCutCircle(p1, p2, pCir))
        {
            return true;
        }
    }

    return false;
}

bool FlyCutCircle::checkSegCutHole(MxPoint& p1, MxPoint& p2)
{
    int n = 0;
    int nLen = m_pCurve->GetEleListCount();
    for (size_t i = 0; i < nLen; i++)
    {
        auto edge = m_pCurve->GetEleListNode(i);
        if (edge->getElementType() != ELEMENT_ARC)
        {
            continue;
        }
        n++;

        auto pArc = dynamic_cast<ElementArc*>(edge);
        if (!pArc)
        {
            continue;
        }

        if (GeoUtility::isSegCutCircle(p1, p2, pArc))
        {
            return true;
        }
    }

    return false;
}

bool FlyCutCircle::checkSegCutLastOfflightSeg(MxPoint& p1, MxPoint& p2)
{
    for (auto iter = m_pCurve->GetEleList().rbegin(); iter != m_pCurve->GetEleList().rend(); ++iter)
    {
        auto& edge = *iter;
        if (edge->getElementType() == ELEMENT_ARC || edge->m_cLaserOpen)
        {
            continue;
        }

        auto pPolyline = dynamic_cast<ElePolyPtr>(edge);
        if (!pPolyline)
        {
            continue;
        }

        if (pPolyline->GetPtListCount() != 2)
        {
            continue;
        }
        MxPoint q1 = pPolyline->GetPtListNode(0);
        MxPoint q2 = pPolyline->GetPtListNode(1);

        MxPoint interPt;
        EdgeRel rel = GeoUtility::calcSegsRel(p1, p2, q1, q2, interPt);

        if (EdgeRel::EDGE_REL_INTERSECT_ONE == rel)
        {
            return true;
        }
        break;
    }

    return false;
}

bool FlyCutCircle::getLastPathArc(MxArcPtr* arc)
{
    auto& edges = m_pCurve->GetEleList();
    int s = edges.size();

    for (int i = s - 1; i >= 0; i--)
    {
        auto& edge = edges[i];

        if (edge->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(edge);
            if (pArc)
            {
                *arc = pArc;
                return true;
            }
        }
    }

    return false;
}

std::vector<ElementBase*> FlyCutCircle::sinkOneCirlce(MxPoint p1, MxPoint p2, MxPoint pc, int r, int sinkHeight,
    bool sinkInAndOut)
{
    std::vector<ElementBase*> results;

    if (sinkHeight == 0 || sinkHeight > r)
    {
        return results;
    }

    int tol = g_tol_10;
    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();
    int pcx = pc.x();
    int pcy = pc.y();

    bool ccw = false;

    MxPoint smoothInChangingPt;
    MxPoint smoothOutChangingPt;
    MxPoint cutInPt;
    MxPoint cutOutPt;

    int sinkStringToPcLen = r - sinkHeight;
    double ang = acos(sinkStringToPcLen * 1.0 / r);
    int halfLenOfString = sinkStringToPcLen * tan(ang);

    // vertical
    int smoothLen = r / 2;
    if (abs(x1 - x2) < tol)
    {
        int changingPtSign = y1 < y2 ? -1 : 1;
        int cutInSign = y1 < y2 ? 1 : -1;
        int cutOutSign = y1 < y2 ? -1 : 1;

        smoothInChangingPt.setX(x1);
        smoothInChangingPt.setY(pcy + changingPtSign * smoothLen);

        smoothOutChangingPt.setX(x1);
        smoothOutChangingPt.setY(pcy - changingPtSign * smoothLen);

        int cutX = x1 < pcx ? pcx - r + sinkHeight : pcx + r - sinkHeight;
        cutInPt.setX(cutX);
        cutInPt.setY(pcy + cutInSign * halfLenOfString);

        cutOutPt.setX(cutX);
        cutOutPt.setY(pcy + cutOutSign * halfLenOfString);

        ccw = (x1 > pcx && y1 < y2) || (x1 < pcx && y1 > y2);
    }
    // horizontal
    else if (abs(y1 - y2) < tol)
    {
        int changingPtSign = x1 < x2 ? -1 : 1;
        int cutInSign = x1 < x2 ? 1 : -1;
        int cutOutSign = x1 < x2 ? -1 : 1;

        smoothInChangingPt.setX(pcx + changingPtSign * smoothLen);
        smoothInChangingPt.setY(y1);

        smoothOutChangingPt.setX(pcx - changingPtSign * smoothLen);
        smoothOutChangingPt.setY(y1);

        int cutY = y1 < pcy ? pcy - r + sinkHeight : pcy + r - sinkHeight;
        cutInPt.setX(pcx + cutInSign * halfLenOfString);
        cutInPt.setY(cutY);

        cutOutPt.setX(pcx + cutOutSign * halfLenOfString);
        cutOutPt.setY(cutY);

        ccw = (y1 > pcy && x1 > x2) || (y1 < pcy && x1 < x2);
    }

    double alpha = 0.2;
    double beta = 0.8;

    {
        auto pSpline = new ElementSpline();

        MxPoint dir1 = { p2.x() - p1.x(),  p2.y() - p1.y() };
        MxPoint dir2 = GeoUtility::calcTangent(pc, cutInPt, ccw);
        auto points = calcMiddleControlPts(smoothInChangingPt, cutInPt, dir1, dir2, alpha, beta);
        auto midPt1 = points.first;
        auto midPt2 = points.second;

        pSpline->m_TempMouseClkList.push_back(smoothInChangingPt);
        pSpline->m_TempMouseClkList.push_back(midPt1);
        pSpline->m_TempMouseClkList.push_back(midPt2);
        pSpline->m_TempMouseClkList.push_back(cutInPt);

        pSpline->CreateSegmentNodes();

        pSpline->m_cLaserOpen = 1;
        pSpline->setTechType(TECH_MOVE);

        results.push_back(pSpline);
    }

    ElementArc* pArcMain = GeoUtility::makeArc(pc, cutInPt, cutOutPt, r, ccw);
    pArcMain->m_cLaserOpen = 1;
    pArcMain->setTechType(TECH_MOVE);
    results.push_back(pArcMain);

    {
        auto pSpline = new ElementSpline();

        MxPoint dir1 = GeoUtility::calcTangent(pc, cutOutPt, ccw);
        MxPoint dir2 = { p2.x() - p1.x(),  p2.y() - p1.y() };
        auto points = calcMiddleControlPts(cutOutPt, smoothOutChangingPt, dir1, dir2, beta, alpha);
        auto midPt1 = points.first;
        auto midPt2 = points.second;

        pSpline->m_TempMouseClkList.push_back(cutOutPt);
        pSpline->m_TempMouseClkList.push_back(midPt1);
        pSpline->m_TempMouseClkList.push_back(midPt2);
        pSpline->m_TempMouseClkList.push_back(smoothOutChangingPt);

        pSpline->CreateSegmentNodes();

        pSpline->m_cLaserOpen = 1;
        pSpline->setTechType(TECH_MOVE);

        results.push_back(pSpline);
    }

    return results;
}

void FlyCutCircle::sink()
{
    if (!m_pCurve)
    {
        return;
    }

    int s = m_pCurve->GetEleListCount();
    if (s == 0 || m_pCircleParam->sinkingHeight == 0)
    {
        return;
    }
    int sinkHeight = m_pCircleParam->sinkingHeight;

    QList<ElementBase*> elementList;
    for (int i = 0; i < s; i++)
    {
        auto pEle = m_pCurve->GetEleListNode(i);

        if (!pEle || pEle->getElementType() != ELEMENT_ARC)
        {
            elementList.push_back(pEle);
            continue;
        }

        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        auto start = pArc->getStart();
        auto end = pArc->getEnd();
        if (!GeoUtility::samePoint(start, end))
        {
            elementList.push_back(pEle);
            continue;
        }

        auto pc = pArc->getCenter();
        int r = pArc->getRadius();

        ElementBase* pLastEle = nullptr;
        ElementBase* pNextEle = nullptr;
        if (i > 0)
        {
            pLastEle = m_pCurve->GetEleListNode(i - 1);
        }
        if (i < s - 1)
        {
            pNextEle = m_pCurve->GetEleListNode(i + 1);
        }

        bool success = false;
        if (pLastEle && pLastEle->getElementType() == ELEMENT_POLYLINE &&
            pNextEle && pNextEle->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPrePoly = dynamic_cast<ElePolyPtr>(pLastEle);
            auto pNextPoly = dynamic_cast<ElePolyPtr>(pNextEle);
            //if ((!pPrePoly && !pNextPoly) || (pPrePoly && pPrePoly->GetPtListCount() < 2 && pNextPoly && pNextPoly->GetPtListCount() < 2))
            if (!pPrePoly || pPrePoly->GetPtListCount() < 2)
            {
                elementList.push_back(pEle);
                continue;
            }

            MxPoint p1 = pPrePoly->GetPtListNode(0);
            MxPoint p2 = pPrePoly->GetPtListNode(1);
            //bool sinkInAndOut = false;
            bool sinkInAndOut = true;
            std::vector<ElementBase*> eles = sinkOneCirlce(p1, p2, pc, r, sinkHeight, sinkInAndOut);

            if (eles.size() > 0)
            {
                // adjust
                auto fp = eles[0]->GetFirstPoint();
                int c = pPrePoly->GetPtListCount();
                pPrePoly->SetPtListNode(c - 1, fp);

                if (pNextPoly)
                {
                    auto lp = eles.back()->GetLastPoint();
                    pNextPoly->SetPtListNode(0, lp);
                }

                // add
                for (auto e : eles)
                {
                    elementList.push_back(e);
                }

                // delete
                delete pEle;

                success = true;
            }
        }

        if (!success)
        {
            elementList.push_back(pEle);
        }
    }

    m_pCurve->SetEleList(elementList);
}

void FlyCutCircle::changeCircleDirByDir(ElementArc* pCircle, MxPoint ptOnArc, MxPoint dir)
{
    auto pc = pCircle->getCenter();
    //auto ps = pCircle->getStart();
    auto ccw = pCircle->getCCW();

    MxPoint circleDir = GeoUtility::calcTangent(pc, ptOnArc, ccw);
    double dotResult = GeoUtility::dotProduct(dir, circleDir);

    if (dotResult < 0)
    {
        pCircle->setCCW(!ccw);
    }
}

MxShapePtr FlyCut::getPath()
{
    return m_pCurve;
}

std::vector<CDraw*> FlyCut::getClonedInnerDrawings()
{
    return m_clonedInnerDrawings;
}

void FlyCut::addPathEdge(MxEdgePtr edge)
{
    if (!edge)
    {
        return;
    }

    if (m_pCurve->GetEleListCount() > 0)
    {
        auto lastPt = m_pCurve->GetLastPoint();
        auto firstPt = edge->GetFirstPoint();
        if (!GeoUtility::samePoint(lastPt, firstPt))
        {
            ElementPolyline* pLightOffSeg = GeoUtility::makeSeg(lastPt, firstPt);
            pLightOffSeg->m_cLaserOpen = 0;
            pLightOffSeg->setTechType(TECH_FLYCUT_OFF);

            m_pCurve->PushBackEleListNode(pLightOffSeg);
        }
    }

    if (edge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(edge);
        if (pArc)
        {
            pArc->m_bFinished = true;
            pArc->m_cDrawStep = -1;
            pArc->setSamePtAsFullCircle(true);
        }
    }

    m_pCurve->PushBackEleListNode(edge);
}

void FlyCut::addPathEdgePtrs(std::vector<MxEdgePtr>& edges)
{
    for (auto& edge : edges)
    {
        addPathEdge(edge);
    }
}

void FlyCut::insertPathEdge(MxEdgePtr edge, int i)
{
    m_pCurve->InsertEleList(i, edge);
}

bool FlyCut::getLastPathEdge(MxEdgePtr& edge)
{
    auto& edges = m_pCurve->GetEleList();
    int s = edges.size();
    if (s > 0)
    {
        edge = edges[s - 1];
        return true;
    }

    return false;
}

MxEdgePtr FlyCut::getLastCutEdge()
{
    int s = m_pCurve->GetEleListCount();
    if (s > 0)
    {
        for (size_t i = 0; i < s; i++)
        {
            auto edge = m_pCurve->GetEleListNode(i);
            if (edge->m_cLaserOpen == 1)
            {
                return edge;
            }
        }
    }

    return nullptr;
}

MxPoint FlyCut::getLastPathPoint()
{
    auto& edges = m_pCurve->GetEleList();
    int s = edges.size();
    if (s > 0)
    {
        auto edge = edges[s - 1];
        return edge->GetLastPoint();
    }

    return MxPoint();
}

bool FlyCut::setLastPathEdge(MxEdgePtr edge)
{
    int s = m_pCurve->GetEleListCount();
    if (s > 0)
    {
        m_pCurve->SetEleListNode(s - 1, edge);
    }
    else
    {
        m_pCurve->PushBackEleListNode(edge);
    }

    return true;
}

FlyCut::FlyCut()
{
}

FlyCut::~FlyCut()
{
}

bool FlyCutRect::flyCut(std::vector<MxShapePtr>& shapes, std::shared_ptr<FlyCutParam> pParam)
{
    if (!pParam)
    {
        return false;
    }

    std::shared_ptr<FlyCutRectParam> pRectParam = std::dynamic_pointer_cast<FlyCutRectParam>(pParam);
    if (!pRectParam) { return false; }
    m_pRectParam = pRectParam;

    std::vector<Curve*> rectCurves;
    std::vector<std::vector<Curve*>> innerCurves;
    std::vector<Curve*> remainingCurves;
    bool collectRect = true;
    BusinessUtility::filterBiggestRectOrCircle(shapes, collectRect, rectCurves, innerCurves, remainingCurves);

    for (auto pDraw : remainingCurves)
    {
        g_iRrelativeList.push_back(pDraw);
        g_validList.removeOne(pDraw);
    }

    size_t s = rectCurves.size();
    if (s <= 1)
    {
        return false;
    }

    auto pCurve0 = rectCurves[0];
    for (size_t i = 1; i < s; i++)
    {
        bool ok = BusinessUtility::isSameShape(pCurve0, rectCurves[i]);
        if (!ok)
        {
            return false;
        }
    }

    prepare(rectCurves, innerCurves);

    if (GeoUtility::isFullMatrix(rectCurves))
    {
        handleFullMatrixCase(rectCurves, innerCurves, pCurve0, pParam);
    }
    else
    {
        handleDisalignedCase(rectCurves, innerCurves, pCurve0, pParam);
    }

    return true;
}

bool FlyCutRect::findValidShapePtrs(std::vector<MxShapePtr>& shapes)
{
    for (auto& shape : shapes)
    {
        if (shape->GetEleListCount() != 1)
        {
            continue;
        }

        auto pPolyline = dynamic_cast<ElementPolyline*>(shape->GetEleListNode(0));
        if (!pPolyline)
        {
            continue;
        }

        m_shapes.push_back(shape);
    }

    return m_shapes.size() > 0;
}

FlyCutParam::FlyCutParam()
{
}

FlyCutParam::~FlyCutParam()
{
}

FlyCutCircleParam::FlyCutCircleParam()
{
}

FlyCutCircleParam::~FlyCutCircleParam()
{
}

CUT_TYPE FlyCutCircleParam::getType()
{
    return FLY_CIRCLE;
}

FlyCutRectParam::FlyCutRectParam()
{
}

FlyCutRectParam::~FlyCutRectParam()
{
}

CUT_TYPE FlyCutRectParam::getType()
{
    return FLY_RECT;
}

void flyCutThread()
{
    if (g_validList.empty())
    {
		g_flyCutProgress = 101;
        return;
    }

    DCurves drawCurves = GeoUtility::explode(g_validList);
    ShapePtrs shapes = drawCurves;
    short nLayer = 6;
    if (shapes.size() > 0)
    {
        nLayer = shapes[0]->getLayer();
    }

    MxShapePtr path = nullptr;

    std::shared_ptr<FlyCutRectParam> pRectParam = std::dynamic_pointer_cast<FlyCutRectParam>(g_pParam);
    bool ok = false;

    std::vector<CDraw*> clonedInnerDrawings;
    if (pRectParam)
    {
        FlyCutRect fcRect;
        ok = fcRect.flyCut(shapes, g_pParam);
        path = fcRect.getPath();
        clonedInnerDrawings = fcRect.getClonedInnerDrawings();
    }
    else
    {
        //MEASURE_FUNCTION();

        FlyCutCircle fcCircle;
        ok = fcCircle.flyCut(shapes, g_pParam);
        path = fcCircle.getPath();
        clonedInnerDrawings = fcCircle.getClonedInnerDrawings();
    }

    g_flyCutProgress = 50;
    /**************** clean up *****************/
    if (ok && path)
    {
        auto pGroup = new CGroup();

        QString movePenClr = CDraw::GetCadColor(2).name();
        QString lightOnPenClr = CDraw::GetCadColor(6).name();
        QString groupPenClr = CDraw::GetCadColor(2).name();

        auto strColor = CDraw::GetCadColor(nLayer).name();

        QList<ElementBase*> offLightMoveList;

        auto pCurve = new Curve();
        //QString strPenClr = lightOnPenClr;
        //pCurve->SetDrawPen(strPenClr, nLayer);
        pCurve->setLayer((unsigned char)nLayer);
        pCurve->SetDrawPen(strColor, nLayer);

        for (auto d : clonedInnerDrawings)
        {
            pGroup->appendGroupItem(d);
        }

        int nEle = path->GetEleListCount();
        int nCircle = 0;
        for (size_t i = 0; i < nEle; i++)
        {
            auto pElement = path->GetEleListNode(i);

            if (pElement->getElementType() == ELEMENT_ARC)
            {
                auto pArc = dynamic_cast<ElementArc*>(pElement);
                if (pArc && pArc->getPointsCount() == 0)
                {
                    MxPoint ps = pArc->getStart();
                    MxPoint pe = pArc->getEnd();
                    MxPoint pc = pArc->getCenter();
                    bool ccw = pArc->getCCW();

                    if (GeoUtility::samePoint(ps, pe))
                    {
                        nCircle++;
                    }

                    MxPoint pm;
                    int r0;
                    bool ok0 = GeoUtility::calcArcMidPtAndR(ps, pe, pc, ccw, pm, r0);
                    if (ok0)
                    {
                        pArc->setMiddle(pm);

                        int r = pArc->getRadius();
                        std::vector<MxPoint> stdPts;

                        double anglePerStep = M_PI / 50;
                        stdPts = GeoUtility::arcToPointsStdBySpan(pc, r, ps, pe, ccw, anglePerStep);

                        QVector<MxPoint> tPoints;
                        for (auto& pt : stdPts)
                        {
                            tPoints.push_back(pt);
                        }

                        pArc->setPoints(tPoints);
                        pArc->m_cDrawStep = -2;
                    }
                }
            }

            pCurve->m_cFastMoveHeadStd = 0;
            pCurve->append(pElement);

            if (pElement->m_cLaserOpen == 1)
            {
                pElement->setLayer((unsigned char)nLayer);
                pElement->SetDrawPen(strColor, nLayer);
            }
        }

        pCurve->CalcRect();
        pGroup->appendGroupItem(pCurve);

        pGroup->setLayer((unsigned char)nLayer);

        pGroup->setGroupType(GT_FLYCUT);
        pGroup->setOrigList(g_validList);
        pGroup->setGroupName("flycut");

        g_origList = g_validList;

        g_validList.clear();
        g_resultPaths.append(pGroup);
    }

    if (g_resultPaths.empty())
    {
        g_resultPaths = g_validList + g_iRrelativeList;
        g_iRrelativeList.clear();
    }

    if (ok)
    {
        g_flyCutProgress = 101;
        g_iRrelativeList.clear();
    }
    else
    {
        g_flyCutProgress = 102;
    }
}

bool CInterface_FlyCut(QList<CDraw*>& selList, std::shared_ptr<FlyCutParam> pParam, QList<CDraw*>& paths)
{
    if (selList.isEmpty()) {
        LOG_WARNING("selList is empty in CInterface_FlyCut");
        return false;
    }
    
    if (!pParam) {
        LOG_ERROR("pParam is null in CInterface_FlyCut");
        return false;
    }
    
    g_flyCutProgress = 0;

    g_iRrelativeList.clear();
    g_validList.clear();

    std::set<CDraw*> shapeSet(selList.begin(), selList.end());
    for (auto pDraw : shapeSet)
    {
        if (!pDraw) {
            LOG_WARNING("pDraw is null in selList");
            continue;
        }
        if (pDraw->getDrawType() == DRAWTYPE_GROUP ||
            pDraw->getDrawType() == DRAWTYPE_PIECE)
        {
            g_iRrelativeList.push_back(pDraw);
        }
        else
        {
            g_validList.push_back(pDraw);
        }
    }

    g_pParam = pParam;
    g_resultPaths = paths;

    std::thread trd(flyCutThread);
    trd.detach();

    return true;
}

bool clearFlyCut(CGroup* pGroup)
{
    if (!pGroup)
    {
        LOG_WARNING("pGroup is null in clearFlyCut");
        return false;
    }

    if (pGroup->getGroupType() != GT_FLYCUT)
    {
        LOG_WARNING("pGroup is not GT_FLYCUT type");
        return false;
    }

    auto origList = pGroup->getOrigList();
    if (origList.empty())
    {
        LOG_WARNING("origList is empty in clearFlyCut");
        return false;
    }

    for (auto item : pGroup->getGroupList())
    {
        delete item;
        item = nullptr;
    }

    pGroup->setGroupList(pGroup->getOrigList());
    pGroup->clearOrigList();
    pGroup->setGroupType(GT_NONE);
    pGroup->setGroupName("");

    return true;

#if 0
    for (auto pDraw : pGroup->getGroupList()
    {
        Curve* pCurve = dynamic_cast<Curve*>(pDraw);
        if (!pCurve)
        {
            continue;
        }

        QList<ElementBase*> onlightElementList;
            QList<ElementBase*> offlightElementList;
            int nEleCount = pCurve->GetEleListCount();
            for (size_t i = 0; i < nEleCount; i++)
            {
                auto pEle = pCurve->GetEleListNode(i);
                if (TECH_FLYCUT_OFF == pEle->m_cTechType)
                {
                    offlightElementList.push_back(pEle);
                    continue;
                }

                if (pEle->getElementType() == ELEMENT_ARC)
                {
                    ElementArc* pArc = (ElementArc*)(pEle);
                    if (pArc)
                    {
                        auto ps = pArc->getStart();
                        auto pe = pArc->getEnd();

                        if (!GeoUtility::samePoint(ps, pe))
                        {
                            offlightElementList.push_back(pEle);
                            continue;
                        }
                    }
                }

                onlightElementList.push_back(pEle);
            }

        if (offlightElementList.size() > 0)
        {
            for (auto e : offlightElementList)
            {
                delete e;
            }

            pCurve->SetEleList(onlightElementList);

            return true;
        }
    }

    return false;
#endif
}

QList<CDraw*> CInterface_ClearFlyCut(QList<CDraw*>& selList)
{
    QList<CDraw*> clearedLists;
    if (selList.size() <= 0)
    {
        return clearedLists;
    }

    for (auto pDraw : selList)
    {
        if (pDraw->getDrawType() == DRAWTYPE_GROUP)
        {
            auto pGroup = dynamic_cast<CGroup*>(pDraw);
            if (pGroup)
            {
                if (pGroup->getGroupType() != GT_FLYCUT)
                {
                    continue;
                }

                if (clearFlyCut(pGroup))
                {
                    clearedLists.append(pGroup);
                }
            }
        }
    }

    return clearedLists;
}

uint64_t CInterface_FlyCutProgress()
{
    return g_flyCutProgress;
}

QList<CDraw*> CInterface_getResult()
{
    return g_resultPaths;
}

QList<CDraw*> CInterface_getOrigShapes()
{
    return g_origList;
}
