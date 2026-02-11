#ifndef POLYGON_SEG_INTER_IMPL
#define POLYGON_SEG_INTER_IMPL

#include <vector>
#include <set>
#include <map>

#include <QList>

#include "DataBasic/CDraw.h"
#include "DataBasic/CCurve.h"

#include "GeoUtility.h"

// 切割线是否保留：
// 切割线与某个零件的各个交点,按距离起始切割点的距离，从近到远排列。
// 第一对切割点之间的切割线为需要保留的，第二对之间的为要去掉的，以此类推。

enum CutStatus
{
    CS_NONE,
    CS_FIRST_LINE_BEFORE_BRIDGE,
    CS_FIRST_LINE_AFTER_BRIDGE,
    CS_SECOND_LINE_BEFORE_BRIDGE,
    CS_SECOND_LINE_AFTER_BRIDGE,
};

struct PointComparator
{
    bool operator()(MxPoint p1, MxPoint p2) const
    {
        int tol = 20;
        int deltaX = abs(p1.x() - p2.x());
        int deltaY = abs(p1.y() - p2.y());

        return (deltaX < tol && deltaY < tol);
    }
};

struct UsedDrawInfo
{
    // Group or Piece the pCurve belongs to
    CDraw* pDraw = nullptr;
    Curve* pCurve = nullptr;
    Curve* pOrigCurve = nullptr;
    ElementBase* pEdge = nullptr;
};

struct CutPtInfo
{
    // Group or Piece the pCurve belongs to
    CDraw* pDraw = nullptr;
    Curve* pCurve = nullptr;
    Curve* pOrigCurve = nullptr;
    ElementBase* pEdge = nullptr;

    int pieceId = -1;
    int curveId = -1;    // Curve*

    // the edge inter pt is on
    int elementId = -1;

    int leftEleId = -1;   // Element*
    int rightEleId = -1;  // Element*

    int leftPolylinePtId = -1;
    int rightPolylinePtId = -1;

    MxPoint interPt;
};

struct CuttingSeg
{
    CutPtInfo cutInfo1;
    CutPtInfo cutInfo2;

    int lineId = -1;
    int localSegId = -1;
    int segId = -1;

    int totalCutSegInLine = -1;

    bool walked = false;
};

using CuttingSegs = std::vector<CuttingSeg>;

class PolygonSegInterImpl
{
public:
    void setCutPtInfo(MxPoint& cutSegPS, MxPoint& cutSegPE, MxPoint& interPt,
        CutPtInfo& ci, CDraw* pDraw, Curve* pCurve, ElementBase* pEdge,
        int pieceId, int curveId, int elementId, int leftEleId, int rightEleId, int polylinePtId);

    void setCutPtInfo(CutPtInfo& ci, MxPoint& interPt,
        CDraw* pDraw, Curve* pCurve, Curve* pOrigCurve, ElementBase* pEdge,
        int leftEleId, int rightEleId);

    std::vector<CutPtInfo> calcSortedCutInfos(int pieceId, CPiece* pPiece, MxPoint& cutSegPS, MxPoint& cutSegPE);

    std::pair<std::vector<CutPtInfo>, std::vector<CutPtInfo>> calcSortedCutInfos(int pieceId, CPiece* pPiece,
        const MxPoint& leftCutSegPS, const MxPoint& leftCutSegPE,
        const MxPoint& rightCutSegPS, const MxPoint& rightCutSegPE);

    std::pair<std::vector<CutPtInfo>, std::vector<CutPtInfo>> calcSortedCutInfos(
        std::vector<Curve*>& curves, std::map<Curve*, CDraw*>& crvToWrapperMap,
        const MxPoint& leftCutSegPS, const MxPoint& leftCutSegPE,
        const MxPoint& rightCutSegPS, const MxPoint& rightCutSegPE);

    void sortCutInfos(std::vector<CutPtInfo>& cutPtInfos, MxPoint cutSegPS);

    bool walkCutEdge(CuttingSeg& cuttingSeg, MxPoint& cutSegPS, MxPoint& cutSegPE, bool reverse, Curve* pContour);
    bool walkSplittedEdge(CuttingSeg& cuttingSeg, CuttingSeg& correspondingSeg, CuttingSeg& sameLineNextCuttingSeg,
        CutStatus status, MxPoint& endPoint, Curve* pContour);

    CutStatus walkOriginalEdges(CuttingSeg& cuttingSeg, CutPtInfo& ci, MxPoint& endPoint, int& nextSegIndex, bool& atStart, Curve* pContour);

    void addEdgeToResult(Curve* result, ElementBase* pEle);

    void makeCutInfoPairs(std::vector<CutPtInfo>& cutPtInfos, std::vector<std::pair<int, int>>& ciPairs);
    void makeCutSegs(std::vector<CutPtInfo>& cutPtInfos, int lineId, CuttingSegs& cuttingSegs);

    bool isSplittedEdge(int pieceId, int curveId, int elementId, int leftPolylinePtId, int rightPolylinePtId,
        bool checkPolyPtId, CuttingSegs& oneSideCuttingSegs, int& nextSegIndex, bool& atStart);

    bool isSplitPtOnCurCutLine(ElementPolyline* pPolyline, int leftPolylinePtId, int rightPolylinePtId,
        CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs, int nextSegIndex, bool atStart);

    bool isSameCutPtInfo(int pieceId, int curveId, int elementId, int leftPolylinePtId, int rightPolylinePtId, CutPtInfo& cutPtInfo, bool checkPolyPtId = true);

    void addUsedDrawing(CDraw* pDraw);
    std::set<CDraw*> getUsedDrawings();

    void addUsedCurve(Curve* ptr);
    std::set<Curve*> getUsedCurves();

    void addUsedElement(EleBasePtr ptr);
    std::set<EleBasePtr> getUsedElements();

    void addUsedInfo(UsedDrawInfo info);
    std::vector<UsedDrawInfo> getUsedInfos();

    void setCuttingSegs(CuttingSegs& leftCuttingSegs, CuttingSegs& rightCuttingSegs);

    void setWalkDirection(bool walkLeft);

    bool isCuttingSegUsed(CuttingSeg& cuttingSeg);

    int getCutlineId();
    void setCutlineId(int id);

    CutStatus getStatus();
    void setStatus(CutStatus status);

    bool calcCCW(MxPoint interPt, MxPoint pc, bool ccw, MxPoint cutPS, MxPoint cutPE, CutStatus status);

    std::set<Curve*> getSplitCurves();
    std::map<CDraw*, CDraw*> getOrigToClonedMap();
private:
    bool m_walkLeft;

    // bridge or split
    bool m_bridge;

    MxPoint m_lastPt;
    std::set<CDraw*> m_usedDrawingSet;
    std::set<Curve*> m_usedCurveSet;
    std::set<EleBasePtr> m_usedElementSet;
    std::set<MxPoint, PointComparator> m_usedPointSet;
    std::map<CDraw*, CDraw*> m_origToClonedMap;
    std::vector<UsedDrawInfo> m_usedDrawInfos;
    std::set<Curve*> m_splitCurveSet;

    CuttingSegs m_leftCuttingSegs;
    CuttingSegs m_rightCuttingSegs;

    CuttingSeg m_nextCuttingSeg;
    bool m_bNextCuttingSegReverse;
    int m_nCutLineId = -1;

    std::set<int> m_usedCutSegIdSet;
    int m_nCutSeg = 0;
    CutStatus m_status = CS_NONE;
};

#endif // POLYGON_SEG_INTER_IMPL
