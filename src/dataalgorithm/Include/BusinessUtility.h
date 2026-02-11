#ifndef BUSINESS_UTILITY_H
#define BUSINESS_UTILITY_H

#include <set>

#include "DataAlgorithm_global.h"

#include "GeoUtility.h"

#include <DataBasic/ElementBase.h>
#include <DataBasic/ElementArc.h>
#include <DataBasic/ElementPoint.h>
#include <DataBasic/ElementPolyline.h>
#include <DataBasic/CRectEx.h>
#include <DataBasic/CGroup.h>
#include "TechParams.h"

enum PartialEleDir
{
    PD_NONE,
    PD_START_TO_MID,
    PD_END_TO_MID,
    PD_MID_TO_START,
    PD_MID_TO_END,
    PD_MID_TO_MID_SAME_DIR,
    PD_MID_TO_MID_DIFF_DIR
};

class DATA_ALGORITHM_EXPORT BusinessUtility
{
public:
    // 过切/欠切
    // over cut / under cut
    static bool calcArcMidwayPointByLen(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
        double len, bool walkForward, int& polyPtIndex, MxPoint& midwayPt);
    static bool calcEdgeMidwayPointByLen(EleBasePtr pElement, double len, bool walkForward, int& polyPtIndex,
        MxPoint& midwayPt);

    // 计算曲线上从起点出发一定长度位置的信息。
    // pCurve:所考察的曲线; len:要走的长度
    // bOnCompensation:是否使用补偿线
    // usedEdgeIndices:已使用的边的序号
    // toDeleteEdgeIndices:需要忽略的边的序号（如环切）
    // polyPtIndex:边所含的子元素（一般为多段线里的点）的序号
    // midwayPt:所行走的路线的终点
    static bool calcCurveMidwayPointByLen(Curve* pCurve, double len,
        bool walkForward, bool& bOnCompensation,
        std::vector<int>& usedEdgeIndices,
        std::vector<int>& toDeleteEdgeIndices,
        int& polyPtIndex, MxPoint& midwayPt);

    // 制作环切处的泪滴
    // 三点(p1, p2, p3)所形成的角处,往外延伸长度length的弧，一共有三条弧，放置在arcs里
    static bool makeTeardrop(MxPoint p1, MxPoint p2, MxPoint p3, int length, std::vector<MxArcPtr>& arcs);
    // 顶点pt处 形成角（角的两边的方向分别为dir1, dir2), 往外延伸长度length的弧，一共有三条弧，放置在arcs里
    static bool makeTeardropInner(MxPoint pt, MxPoint dir1, MxPoint dir2, int length, std::vector<MxArcPtr>& arcs);

    // 在图形之间创建空移线
    // make empty move edges between shapes
    static void generateEmptyMoveEdges(std::vector<CDraw*>& shapes, MxPoint lastShapeLastPt, bool bUseLastPt,
        bool bAvoidObstacle = false);
    static void generateEmptyMoveEdges(std::vector<Curve*>& curves, bool bAvoidObstacle = false);
    // mode : void obstacle or not.
    static void generateEmptyMoveEdges(QList<CDraw*>& shapes, int mode = 0);

    //  firstOrLast : true : first; false : last
    static EleBasePtr getEleWithoutTech(Curve* pCurve, bool firstOrLast);

    // 取第一个点(考虑工艺）
    static std::optional<MxPoint> getFirstPointWithTech(Curve* pCurve);
    // 取最后一个点(考虑工艺）
    static std::optional<MxPoint> getLastPointWithTech(Curve* pCurve);

    // 把线段(ps,pe)往两边平移offset距离.得到两条线段(p11-p12, p21-p22)
    static bool offsetSegTwoSides(MxPoint ps, MxPoint pe, int offset, MxPoint& p11, MxPoint& p12, MxPoint& p21,
        MxPoint& p22);

    // 画线分割. 线段p1, p2分割曲线pCurve.
    // 返回值 : bool:是否分割; std::vector<Curve*>>:分割后的曲线
    static std::pair<bool, std::vector<Curve*>> cutCurve(Curve* pCurve, MxPoint p1, MxPoint p2);

    // 画线分割
    // drawings:待分割的图形; 分割线:p1, p2,
    // newCurves:分割后形成的新曲线
    // toRemoveDrawings:需要移除的曲线
    // toDeleteCurves:需要删除的曲线
    // toKeepCurves:需要保留的曲线
    static void cutDrawings(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2,
        std::vector<CDraw*>& newCurves, std::vector<CDraw*>& toRemoveDrawings,
        std::vector<Curve*>& toDeleteCurves, std::vector<Curve*>& toKeepCurves);

    // 从图形pDraw中删除曲线pCurve
    static bool deleteCurveFromDrawing(CDraw* pDraw, Curve* pCurve);

    // extend seg/arc until another seg/arc
    static bool extSegToSeg(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22, MxPoint& newPS, MxPoint& newPE);
    static bool extSegToArc(MxPoint segPS, MxPoint segPE, MxPoint arcPS, MxPoint arcPE, MxPoint pc, int r, bool ccw,
        bool extStart, MxPoint& newPS, MxPoint& newPE);
    static bool extArcToSeg(MxPoint arcPS, MxPoint arcPE, MxPoint pc, int r, MxPoint segPS, MxPoint segPE,
        MxPoint& newPS, MxPoint& newPE);

    // 计算在曲线pCurve的第eleId个元素的第ptId个点之后的点ptOnEle处，半径为tangentR的相切圆
    static std::optional<MxArcPtr> calcTangentArc(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, int tangentR);

    // chamfer 倒角
    static bool insertSmoothArc(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, ElementArc* pSmoothArc);

    // 计算部分曲线的长度
    static double calcPartialCurveLength(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, bool fromStart = true);

    // 计算部分曲线的长度
    static double calcPartialCurveLength(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle, int ele2Id, int pt2Id,
        MxPoint pt2OnEle);

    // 计算曲线长度
    static double calcCurveLength(Curve* pCurve);

    // 计算多条边的长度
    static double calcElementsLength(std::vector<EleBasePtr>& eles);

    // for curve measure 测量
    // toThePoint : clone from start to the point, or from the point to the end
    static MxArcPtr clonePartOfArc(MxArcPtr pArc, MxPoint ptOnArc, PartialEleDir dir);
    static MxArcPtr clonePartOfArc(MxArcPtr pArc, MxPoint ptOnArc1, MxPoint ptOnArc2, bool bOrigDir = true);
    static MxArcPtr clonePartOfCircle(MxCirclePtr pCircle, MxPoint ptOnCircle, PartialEleDir dir);
    static MxArcPtr clonePartOfCircle(MxCirclePtr pCircle, MxPoint ptOnCircle1, MxPoint ptOnCircle2,
        PartialEleDir dir = PD_MID_TO_MID_SAME_DIR);
    // ptIndex : the index of point before ptOnPoly
    static ElePolyPtr clonePartOfPolyline(ElePolyPtr pPolyline, MxPoint ptOnPoly, int ptIndex, bool fromStart = true);
    static ElePolyPtr clonePartOfPolyline(ElePolyPtr pPolyline, int ptId1, int ptId2);
    static ElePolyPtr clonePartOfOpenPolyline(ElePolyPtr pPolyline, int leftPtId, int rightPtId, MxPoint ptOnPoly,
        PartialEleDir dir);
    static ElePolyPtr clonePartOfPolyline(ElePolyPtr pPolyline, int leftPtId1, int rightPtId1, MxPoint ptOnPoly1,
        int leftPtId2, int rightPtId2, MxPoint ptOnPoly2, bool walkToLeft);
    // ptOnPoly1: the pt after ptId1, ptOnPoly2: the pt after ptId2
    static ElePolyPtr clonePartOfPolyline(ElePolyPtr pPolyline, int ptId1, MxPoint ptOnPoly1, int ptId2,
        MxPoint ptOnPoly2, bool bOrigDir = true);
    static std::optional<EleBasePtr> clonePartOfElement(EleBasePtr pElement, MxPoint ptOnEdge, int subId,
        PartialEleDir dir = PD_START_TO_MID);

    // 克隆部分曲线
    // 从曲线pCurve的第ele1Id元素的第pt1Id点之后的pt1OnEle点,到第ele2Id个元素的第pt2Id点之后的点pt2OnEle
    static std::vector<EleBasePtr> clonePartOfCurve(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle, int ele2Id,
        int pt2Id, MxPoint pt2OnEle);

    // 克隆部分曲线. 从第ele1Id个元素到第ele2Id个元素（包含ele1Id和ele2Id)
    // ele1Id < ele2Id, including ele2Id
    static std::vector<EleBasePtr> clonePartOfCurve(Curve* pCurve, int ele1Id, int ele2Id);

    // 克隆部分曲线. bSameDir:是否按原曲线方向
    static std::vector<EleBasePtr> clonePartOfCurveInernal(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle,
        int ele2Id, int pt2Id, MxPoint pt2OnEle,
        bool bSameDir = true);

    // 克隆部分曲线. 克隆从曲线起点到nearPt点之间的部分
    // inOriginalDirection:是否按原曲线方向
    static std::optional<Curve*> clonePartOfCurveWithStartByNearPt(Curve* pCurve, MxPoint nearPt,
        bool inOriginalDirection = true);

    template <template <typename, typename...> class Container, typename T>
    static Container<T> cloneElements(const Container<T>& elements)
    {
        Container<T> newElements;

        for (auto ele : elements)
        {
            newElements.push_back(ele->Clone());
        }

        return newElements;
    }

    // 裁剪多余
    // 曲线的第eleId条边，被周围的边打断
    static std::vector<ElementBase*> divideByNear(Curve* pCurve, int eleId, QList<CDraw*>& drawList);

    // 把元素（边）按（与周围的边eleList）的交点打断成多段
    static std::vector<ElementBase*> divideByNear(ElementBase* pEle, std::set<ElementBase*>& toIgnoreEles,
        QList<CDraw*>& drawList);

    // 把元素（边）按（与周围的边eleList）的交点打断成多段
    static std::vector<ElementBase*> divideByElement(ElementBase* pEle, std::vector<ElementBase*>& eleList);

    // 把多段线按（自交）交点打断成多段
    static std::vector<ElePolyPtr> divideBySelf(ElePolyPtr pPolyline);

    // 把曲线延伸至附近图形（取最近交点处）
    // drawList:附近的图形. extendFirstHalf ：是否延伸前半段
    static std::optional<MxPoint> extendToNear(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, CRectEx bigRect,
        QList<CDraw*>& drawList, bool extendFirstHalf = true);

    // 把元素（边）延伸至附近图形（取最近交点处）
    static std::optional<MxPoint> extendToNear(ElementBase* pEle, CRectEx bigRect, QList<CDraw*>& drawList,
        std::set<ElementBase*>& toIgnoreEles, bool extendFirstHalf = true);

    // 把曲线延伸至新的点；extendStart ：延伸起点还是终点
    static void extCurveTerminal(Curve* pCurve, MxPoint newPt, bool extendStart = true);

    // 制作一个元素(边)：从曲线端点延伸至新的点；extendStart ：延伸起点还是终点
    static ElementBase* makeExtendedPartAtTerminal(Curve* pCurve, MxPoint newPt, bool extendStart = true);

    // 判断从点pt1OnEle到点pt2OnEle，走劣弧，是否沿弧的原方向
    static bool isInOrigDir(ElementArc* pArc, MxPoint pt1OnEle, MxPoint pt2OnEle);

    // 判断点是否位于弧的前半段
    static bool isInFirstHalf(ElementArc* pArc, MxPoint pt);

    // 判断(曲线pCurve在eleId号元素，ptId号点之后的PtOnEle)点在曲线的前半段，还是后半段
    // 0: 前半段; 1：后半段; -1:无效
    static int isNearCurveTerminal(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle);

    static std::set<ElementBase*> collectRelatedElements(CRectEx rect, std::vector<CDraw*>& drawings);
    static std::set<ElementBase*> collectRelatedElements(CRectEx rect, QList<CDraw*>& drawings);
    static std::set<ElementBase*> collectRelatedElements(CRectEx rect, Curve* pCurve);

    /*  0_________1
    *    |       |
    *    |       |
    *   3|_______|2
    */
    static CRectEx moveRect(CRectEx rect, MxPoint dir, int moveDist, bool bMovedByX);

    // 把线段p1, p2按dir所示的方向(bMovedByX:只使用x或y方向), 移动moveDist
    static std::pair<MxPoint, MxPoint> movePoints(MxPoint p1, MxPoint p2, MxPoint dir, int moveDist, bool bMovedByX);

    // 按dir所示的方向(bMovedByX:只使用x或y方向), 移动moveDist, x，y方向分别需要移动的距离
    static std::pair<int, int> getMovedXY(MxPoint dir, int moveDist, bool bMovedByX);

    // 得到多段线端点处的线段. atBegining :取首端还是末端
    static std::optional<std::pair<MxPoint, MxPoint>> getPolyTerminalSeg(ElePolyPtr pPolyline, bool atBegining = true);

    // 计算包围框
    static CRectEx calcRect(std::vector<CDraw*>& shapes);
    static CRectEx calcRect(QList<CDraw*>& shapes);
    static CRectEx calcRect(std::vector<CPiece*>& pieces);
    static CRectEx calcRect(std::vector<Curve*>& shapes);
    static CRectEx calcRect(std::vector<ElementBase*>& edges);

    // 计算点ps或pe到多个点的最短距离. checkStartPt:取ps还是pe
    static MxPoint findNearestPoint(MxPoint ps, MxPoint pe, std::vector<MxPoint>& pts, bool checkStartPt = true);
    // 计算点pt到多个点的最短距离
    static MxPoint findNearestPoint(MxPoint pt, std::vector<MxPoint>& pts);

    static MxPoint findNearestPoint(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw, std::vector<MxPoint>& pts,
        bool checkStartPt = true);

    // 把多段线按点，点在原多段线上的序号，分成几段
    static std::vector<ElePolyPtr> splitPolyline(ElePolyPtr pPolyline, std::vector<MxPoint>& pts,
        std::vector<int>& ptIds);
    // 把多段线按指定的点的序号，分成几段
    static std::vector<ElePolyPtr> splitPolyline(ElePolyPtr pPolyline, std::vector<int>& ptIds);
    // 计算多段线里小于maxAngle角度的拐角位置
    static std::vector<int> checkCoolAnglesInPolyline(ElePolyPtr pPolyline, double maxAngle);

    // 检查点在哪个元素上
    static int onWhichEle(MxPoint pt, std::vector<ElementBase*>& subEles);

    // element (id:splitEleId) of pCurve can split into elements (of subEles);
    // pCurve should be split by deleting element (id:toDeleteSubEleId of subEles)
    static std::vector<Curve*> splitCurveBySubEle(Curve* pCurve, std::vector<ElementBase*>& subEles, int splitEleId,
        int toDeleteSubEleId);

    // 冷却点
    static bool coolDownManually(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle);
    // 为曲线计算冷却点
    static bool coolDownAutomatically(Curve* pCurve, bool checkLeadIn, bool checkAngle, double maxAngle);
    // 为图形计算冷却点
    static bool coolDownAutomatically(QList<CDraw*>& drawings, bool checkLeadIn, bool checkAngle, double maxAngle);
    static std::optional<double> calcAngleBetweenEdges(ElementBase* pEle1, ElementBase* pEle2);
    // 计算边和边（元素和元素）之间的冷却点
    static std::optional<double> calcCoolAngleBetweenEdges(ElementBase* pEle1, ElementBase* pEle2);
    // 清除图形的冷却点
    static bool clearCoolDown(QList<CDraw*>& drawings);
    // 清除曲线的冷却点
    static bool clearCoolDown(Curve* pCurve);

    // 制作一个冷却点
    static ElementPoint* makeCoolDownPoint(MxPoint pt);

    // 计算零件的包围框
    static CRectEx calcPieceRect(CPiece* pPiece);

    // 尝试从pPiece里移除图形pDrawing
    static bool removeDrawingFromPiece(CDraw* pDrawing, CPiece* pPiece);

    static QList<CDraw*> makeFullLayout(QList<CDraw*>& drawings, MxPoint location, int containerWidth,
        int containerHeight, int containerMargin, int pieceSpacing);

    // 判断是否是相同的图形
    static bool isSameShape(CDraw* pDrawing1, CDraw* pDrawing2);
    static bool isSameShape(EleBasePtr pEle1, EleBasePtr pEle2);

    // 把多个点平移(x,y)
    static void offsetPts(QVector<MxPoint>& pts, int x, int y);

    // 点串pts1和点串pts2是否一样
    static bool samePts(QVector<MxPoint>& pts1, QVector<MxPoint>& pts2);

    // 找出最大的矩形或圆
    // curves:输入曲线; collectRect:是否收集矩形
    // validCurves:收集到的圆或矩形; innerCurves:圆或矩形内部的曲线
    // remainingCurves:未使用的曲线
    static void filterBiggestRectOrCircle(std::vector<Curve*> curves, bool collectRect,
        std::vector<Curve*>& validCurves,
        std::vector<std::vector<Curve*>>& innerCurves,
        std::vector<Curve*>& remainingCurves);

    // 获取包含pCurve的曲线
    static Curve* getFather(Curve* pCurve, std::map<Curve*, std::vector<Curve*>>& fatherMap);

    // 获取被pCurve包含的曲线
    static std::vector<Curve*> getSons(Curve* pCurve, std::map<Curve*, std::vector<Curve*>>& sonMap);

    // 冻结曲线
    static void freezeCurve(Curve* pCurve);

    // 是否是非闭合曲线
    static bool isOpenCurve(CDraw* pDraw);

    // 计算曲线到曲线的最短距离. 仅仅考虑端点到端点
    static std::optional<double> calcCurvesMinDistByPoint(Curve* pCurve1, Curve* pCurve2, CurvePtInfo& info1,
        CurvePtInfo& info2);

    // 计算曲线到曲线的最短距离
    static std::optional<CurveDistInfo> calcCurvesMinDist(Curve* pCurve1, Curve* pCurve2,
        bool keepFlyCutStart = true, bool keepCoEdgeStart = true);

    // 计算曲线到多条曲线的最短距离
    static std::optional<CurveDistInfo> calcToCurvesMinDist(Curve* pCurve, std::vector<Curve*>& curves,
        bool keepFlyCutStart = true, bool keepCoEdgeStart = true);

    // 计算点到图形的最短距离
    static std::optional<PtToDrawDistInfo> calcPtToDrawMinDist(MxPoint pt, CDraw* pDraw);

    // 计算点到曲线的最短距离
    static std::optional<PtToCurveDistInfo> calcPtToCurveMinDist(const MxPoint& pt, Curve* pCurve);

    // 计算点到元素的最短距离
    static std::optional<PtToEleDistInfo> calcPtToElementMinDist(const MxPoint& pt, ElementBase* pEle);

    // 计算点到多段线的最短距离
    static std::optional<PtToEleDistInfo> calcPtToPolylineMinDist(const MxPoint& pt, const ElementPolyline* pPolyline);

    // 计算点到弧的最短距离
    static std::optional<PtToEleDistInfo> calcPtToArcMinDist(const MxPoint& pt, const ElementArc* pArc);

    // 计算点到圆的最短距离
    static std::optional<PtToEleDistInfo> calcPtToCircleMinDist(const MxPoint& pt, MxCirclePtr pCircle);

    // 计算点到椭圆的最短距离
    static std::optional<PtToEleDistInfo> calcPtToEllipseMinDist(MxPoint pt, EleEllipsePtr pEllipse);

    // 计算元素和元素的距离 
    // tuple : min dist, pt on ele1, pt on ele2, sub ele id of ele1, sub ele id of ele2
    static std::optional<EleInterInfo> calcElementsDist(ElementBase* pEle1, ElementBase* pEle2,
        bool checkMidPtOfOpenPolyline1 = false, bool checkMidPtOfOpenPolyline2 = false);

    // 计算点和元素的距离
    static std::optional<EleInterInfo> calcPointToElementDist(MxPoint pt, ElementBase* pEle,
        bool checkMidPtOfOpenPolyline1 = false, bool checkMidPtOfOpenPolyline2 = false);

    // 计算多段线和弧的距离
    static std::optional<EleInterInfo> calcPolylineArcDist(ElementPolyline* pPolyline, ElementArc* pArc, bool checkMidPtOfOpenPolyline = false);

    // 计算多段线和圆的距离
    static std::optional<EleInterInfo> calcPolylineCircleDist(ElementPolyline* pPolyline, MxCirclePtr pCircle, bool checkMidPtOfOpenPolyline = false);

    // 计算多段线和多段线的距离
    static std::optional<EleInterInfo> calcPolysDist(ElementPolyline* pPoly1, ElementPolyline* pPoly2,
        bool checkMidPtOfOpenPolyline1 = false, bool checkMidPtOfOpenPolyline2 = false);

    // 计算圆弧和圆的距离
    static std::optional<EleInterInfo> calcArcCircleDist(ElementArc* pArc, MxCirclePtr pCircle);

    // 计算线段和线段的距离
    static std::optional<PtToPtInfo> calcSegsDist(const MxPoint& p11, const MxPoint& p12, const MxPoint& p21,
        const MxPoint& p22);

    // 计算线段和弧的距离
    static std::optional<EleInterInfo> calcSegArcDist(const MxPoint& pt1, const MxPoint& pt2,
        const MxPoint& ps, const MxPoint& pe, const MxPoint& pc, bool ccw,
        int r);

    // 计算线段和圆的距离
    static std::optional<EleInterInfo> calcSegCircleDist(const MxPoint& pt1, const MxPoint& pt2, const MxPoint& pc,
        int r);

    // 计算线段和圆的距离
    static std::optional<EleInterInfo> calcSegCircleDist(const MxPoint& arcPS, const MxPoint& arcPE,
        const MxPoint& arcPC, int arcR, bool ccw,
        const MxPoint& pc, int r);

    // 把多段线拆成线段
    static std::vector<ElementPolyline*> explodePolyline(ElementPolyline* pPolyline);
    // 把曲线内的多段线拆成线段
    static std::vector<Curve*> explodeCurve(Curve* pCurve);

    // 取消曲线的所有工艺
    static bool cancelTech(Curve* pCurve);

    // whether there is ringcut, overcut, undercut, micro link, leadin, leadout
    static bool hasTech(Curve* pCurve);
    static bool hasTech(ElementBase* pEle);
    // 检查曲线pCurve上是否有工艺tech; checkOnCompEles :是否在补偿线上检查
    static bool hasTech(Curve* pCurve, ELEMENT_TECHTYPE tech, bool checkOnCompEles = false);

    // return value: 0: no tech; -1:on compensation; 1:on normal curve
    static int hasTechOnCompOrNormal(Curve* pCurve, ELEMENT_TECHTYPE tech);

    // 为曲线重新计算工艺
    // pCurve:待计算的曲线; allShapes:所有的图形，用于计算内外关系; param:工艺参数;
    // useTechFromCurve:从曲线上读取原始工艺，还是从param里读取工艺参数
    static bool calcTech(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param,
        bool useTechFromCurve = true);

    // 为曲线重新计算工艺
    // pCurve:待计算的曲线; param:工艺参数;
    // useTechFromCurve:从曲线上读取原始工艺，还是从param里读取工艺参数
    static bool calcTechForOffset(Curve* pCurve, const TechParameter& param, bool useTechFromCurve = true);
    // 计算过切，欠切的长度
    static std::pair<int, int> getOverUnderCutLen(Curve* pCurve);

    // 获取点在曲线的第几个元素上(以元素起点为准)
    static std::optional<std::pair<ElementBase*, int>> getNextEle(Curve* pCurve, MxPoint pt);
    // 获取点在曲线的第几个元素上; walkLeft:向左走还是向右走
    static std::optional<std::pair<ElementBase*, int>> getNextEle(MxPoint ps, MxPoint pe, Curve* pCurve, MxPoint pt,
        bool walkLeft = true);

    // 判断曲线是否具有引入引出线
    // hasLeadIns, hasLeadOuts
    static std::pair<bool, bool> hasLeadEdges(Curve* pCurve);
    // ids of edges that has lead in
    // 获取曲线带有引入线的元素的序号
    static std::vector<int> getLeadInIds(Curve* pCurve);
    // 获取曲线带有引出线的元素的序号
    static std::vector<int> getLeadOutIds(Curve* pCurve);
    // 删除引线
    static bool deleteLeads(Curve* pCurve);

    // end pt of seg is on other edge.
    static bool mirrorSegOnEdge(ElePolyPtr pSeg, ElementBase* pEdge);

    // 计算点pt相对于线段pSeg的镜像点
    static std::optional<MxPoint> mirrorPtBySeg(MxPoint pt, ElePolyPtr pSeg);
    // 计算点pt相对于线段segPS, segPE的镜像点
    static std::optional<MxPoint> mirrorPtBySeg(MxPoint pt, MxPoint segPS, MxPoint segPE);

    // 起点
    // reset start point and re-calc all the existing tech
    // pt:曲线上的点，作为新的起点
    static bool adjustCurveStartPoint(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param, int eleId,
        int nodeId, MxPoint pt, bool bReCalcTech = true);
    // 画线段p1p2到曲线上。p2在曲线上，作为新的起点
    static bool adjustCurveStartPoint(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param, int eleId,
        int nodeId, MxPoint pt1, MxPoint pt2, bool bReCalcTech = true);

    // 反转曲线的方向，取消处理相应的工艺并重新计算
    // pCurve:待反转的曲线; allShapes:所有的图形，用于计算内外关系; param:工艺参数
    // useTechFromCurve:从曲线上读取原始工艺，还是从param里读取工艺参数
    static bool reverseCurveWithTech(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param,
        bool useTechFromCurve = true);
    static bool reverseDrawWithTech(CDraw* pDrawing, QList<CDraw*>& allShapes, const TechParameter& param,
        bool useTechFromCurve = true);

    // 判断多段线是否是两个重合的点
    static bool isPt(ElePolyPtr pPolyline);

    // 制作一个rowSize行, colSize列的容器
    template <typename T>
    static std::vector<std::vector<T>> makeVecMatrix(int rowSize, int colSize)
    {
        std::vector<std::vector<T>> matrix(rowSize, std::vector<T>(colSize));
        return matrix;
    }

    // 检查指针pDraw1是否在pDraw2的容器里
    // only check pointer
    static bool isInShape(CDraw* pDraw1, CDraw* pDraw2);

    static std::vector<MPoint> curveToPoints(Curve* pCurve, bool toCCW = false, int tol = g_tol_100);
    static std::vector<std::vector<MPoint>> pieceToPoints(CDraw* pDraw, bool closedOnly = false, bool toCCW = false,
        int tol = g_tol_5);

    // 曲线转点串
    // pCurve: 待转的曲线; useOriginList: 是否使用原始数据; closedOnly:是否只处理闭合曲线; toCCW:是否转成逆时针
    // tol:转换允许的最大误差; ignoreShortArcInClosedCurve:是否忽略极短的弧线，避免当成整圆
    static std::vector<std::vector<MPoint>> toPoints(Curve* pCurve, bool useOriginList = false, bool closedOnly = false, bool toCCW = false,
        int tol = g_tol_5, bool ignoreShortArcInClosedCurve = false, bool ignoreTechEdge = true);

    // curve : one layer of vector<MPoint>
    // piece : two layers of vector<MPoint>
    // group : three layers of vector<MPoint>
    static std::vector<std::vector<std::vector<MPoint>>> toPoints(CDraw* pDraw, bool closedOnly = false,
        bool toCCW = false, int tol = g_tol_5, bool ignoreShortArcInClosedCurve = false);

    // 把曲线转成点串
    static std::vector<ElePolyPtr> toPolylines(Curve* pCurve, bool toCCW = false, int tol = g_tol_5);

    // 图形是否闭合
    static bool isClosed(CDraw* pDraw);

    // 筛选出闭合的图形
    static std::vector<CDraw*> getClosedShapes(std::vector<CDraw*>& shapes);

    // 把多个图形按是否闭合，分成两部分
    template <typename T>
    static std::pair<std::vector<T*>, std::vector<T*>> partitionShapesByClosed(std::vector<T*>& shapes)
    {
        std::vector<T*> closedShapeVec;
        std::vector<T*> openShapeVec;

        closedShapeVec.reserve(shapes.size());
        openShapeVec.reserve(shapes.size());

        std::partition_copy(shapes.begin(), shapes.end(),
            std::back_inserter(closedShapeVec),
            std::back_inserter(openShapeVec),
            isClosed);

        closedShapeVec.shrink_to_fit();
        openShapeVec.shrink_to_fit();

        return { closedShapeVec, openShapeVec };
    }

    // 曲线补偿
    // pCurve:要补偿的曲线; cornerType: 1: Miter; 2:Square; 3:Bevel; 4:Round
    // asNewCurve:是作为新的曲线,还是放在当前曲线存放补偿的容器里; dist:补偿前后运行的误差;
    // ignoreShortArcInClosedCurve:是否忽略极短的弧线，避免当成整圆
    static std::pair<bool, std::vector<Curve*>> offset(Curve* pCurve, int cornerType, bool asNewCurve = false,
        int dist = 100, bool ignoreShortArcInClosedCurve = false);

    // holes: pCurve内部的洞
    static std::pair<bool, std::vector<Curve*>> offset(Curve* pCurve, std::vector<Curve*>& holes, int cornerType,
        bool asNewCurve = false, int dist = 100, bool ignoreShortArcInClosedCurve = false);

    // pDraw:需要补偿的图形.  cornerType：拐角类型（直角，圆角，平角). asNewCurve :补偿线是否作为新的图形
    // dist : 补偿距离. ignoreShortArcInClosedCurve :是否忽略极短弧（避免补偿图形异常）
    static std::pair<bool, std::vector<Curve*>> offset(CDraw* pDraw, int cornerType, bool asNewCurve = false,
        int dist = 100, bool ignoreShortArcInClosedCurve = false);

    // curves: they are assigned with correct hierarchy index
    static bool offsetWithHierarchy(std::vector<Curve*>& curves, QList<CDraw*>& newShapes,
        const OffsetParam& offsetParam);

    // only micro-link, under-cut, lead-in are kept on compensate curve. ring-cut is removed.
    // lead in is on compensate curve
    static std::pair<bool, std::vector<Curve*>> offsetWithTech(Curve* pCurve, const TechParameter& param,
        bool useTechFromCurve = false);

    // selectedShapes:待补偿的图形. allShapes:所有图形，用于计算内外模. newShapes：如果补偿线作为新的图形，则放在这里
    // param:需要进行处理的工艺参数. useTechFromCurve :使用图形自带的参数标识，还是使用param
    static bool offsetWithTech(QList<CDraw*>& selectedShapes, QList<CDraw*>& allShapes, QList<CDraw*>& newShapes,
        const TechParameter& param, bool useTechFromCurve = false);

    // 填充
    static bool fillOnePiece(CPiece* pPiece, const FillParam& param);
    static bool fillPiece(CPiece* pPiece, const FillParam& param);

    // 调整圆的半径
    static bool adjustCircleRadius(Curve* pCurve, int expand);
    static bool adjustCircleRadius(EleBasePtr pEle, int expand);

    // 计算包围盒的四个点
    static std::vector<MPoint> rectToPts(CRectEx r);

    // 计算两个包围盒的距离
    static int calcBoxDist(CRectEx r1, CRectEx r2);

    // tuple: int nearestEdgeIndex, int nearestPolyPointIndex, MxPoint nearestPt
    static bool calcNearestPts(Curve* pCurve1, Curve* pCurve2, std::tuple<int, int, MxPoint>& info1,
        std::tuple<int, int, MxPoint>& info2);

    // 获取内部嵌套的其它零件(piece)
    static std::vector<CPiece*> getInnerPieces(CPiece* pPiece);

    // 给图形设置图层
    static void setGraphLayer(CDraw* pDrawing, int graphLayer);

    // 计算空移路径长度
    template <typename T>
    static double calcEmptyMoveLen(std::vector<T*>& shapes)
    {
        double totalEmptyMoveLen = 0;

        for (size_t i = 1; i < shapes.size(); i++)
        {
            auto pShape1 = shapes[i - 1];
            auto pShape2 = shapes[i];
            auto fp1 = pShape1->GetFirstPoint();
            auto fp2 = pShape2->GetFirstPoint();

            int dist = GeoUtility::ptToPtDist(fp1, fp2);
            totalEmptyMoveLen += dist * 1.0 / DATA_UNIT;
        }

        return totalEmptyMoveLen;
    }

    // 计算点inputPos到多个图形的最近点outputPos, 以及相应的图形号drawId, 
    // 图形上最近点在图形上的序号(pieceItemId, groupItemId, elemId, nodeId, outputPos)
    static bool getPointOnDraw(const QList<CDraw*>& drawList,
        const MPoint& inputPos, int& drawId, 
        int& pieceItemId, int& groupItemId,
        int& elemId, int& nodeId, MPoint& outputPos);

    // 是否是呈竖直排列的点串
    static bool isVerticalLine(ElementPolyline* pPolyline);
    // 是否是呈水平排列的点串
    static bool isHorizontalLine(ElementPolyline* pPolyline);

    // 把呈竖直排列的点串，转换成线段（由两点表示）
    static std::optional<std::pair<MxPoint, MxPoint>> toVerticalLine(ElementPolyline* pPolyline);
    // 把呈水平排列的点串，转换成线段（由两点表示）
    static std::optional<std::pair<MxPoint, MxPoint>> toHorizontalLine(ElementPolyline* pPolyline);

    // 是否是阳切
    static bool isPostiveLead(Curve* pCurve);
    // 是否是阴切
    static bool isNegtiveLead(Curve* pCurve);

    // 取得前一个元素
    static ElementBase* getNextEleWithoutTech(const QList<ElementBase*>& eles, int currentEleId, bool allowTurnAround = true);
    // 取得后一个元素
    static ElementBase* getPreviousEleWithoutTech(const QList<ElementBase*>& eles, int currentEleId, bool allowTurnAround = true);
};

#endif // BUSINESS_UTILITY_H
