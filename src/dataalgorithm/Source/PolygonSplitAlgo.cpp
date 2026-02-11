#include "PolygonSplitAlgo.h"

#include "DataBasic/BaseGeoUtil.h"
#include "ContourHierarchy.h"
#include "PolygonSegInterImpl.h"
#include "BusinessUtility.h"
#include "enhanced_logging.h"

// 名称：裁断
// 生效：临时画交互线段时生效
//
// 原则：
// 1.必须作用于封闭图形
// 2.裁切点必须成对出现，即，裁切线某一段必须把图形的某一块切开
// 3.可切外轮廓，洞
// 4.可同时切多个零件
// 5.可切未形成零件，但是有包含关系的多个轮廓
// 6.可裁群组

class PolygonSplitAlgo
{
public:
    std::vector<CDraw*> cut(std::vector<CDraw*> polygons, MxPoint p1, MxPoint p2);

private:
    std::vector<CDraw*> cutOnePiece(int pieceId, CPiece* pPiece, MxPoint& cutSegPS, MxPoint& cutSegPE);

    void walk(CPiece* pPiece, std::vector<CutPtInfo>& cutPtInfos, std::vector<std::pair<int, int>>& ciPairs, bool walkLeft, Curve* curContour);
    bool walkCircle(CPiece* pPiece, std::vector<CutPtInfo>& cutPtInfos, std::vector<std::pair<int, int>>& ciPairs, std::vector<Curve*>& resultList);

    bool isCutSegValid(CutPtInfo& ci1, CutPtInfo& ci2);

private:
    PolygonSegInterImpl m_polygonSegInterImpl;
    bool m_bToGroup = false;

    CDraw* m_polygon;
    MxPoint m_ps;
    MxPoint m_pe;

    std::vector<CPiece*> m_pieces;
};

std::vector<CDraw*> PolygonSplitAlgo::cut(std::vector<CDraw*> polygons, MxPoint p1, MxPoint p2)
{
    LOG_INFO("Called with " << polygons.size() << " polygons");

    std::vector<CDraw*> curContour;

    std::vector<CDraw*> closedPolygons;
    for (auto polygon : polygons)
    {
        if (!polygon)
        {
            LOG_WARNING("Null polygon in input list");
            continue;
        }

        if (!polygon->IsClosed())
        {
            continue;
        }

        closedPolygons.push_back(polygon);
    }

    LOG_INFO("Found " << closedPolygons.size() << " closed polygons");

    std::vector<CDraw*> residue;
    ContourHierarchy ch;
    ch.toPieces(closedPolygons, m_pieces, residue);

#if 0
    // circle
    if (curves.size() == 1)
    {
        auto curve = curves[0];

        if (curve->m_ElementList.size() == 1)
        {
            auto pEleCurve = curve->m_ElementList[0];

            if (pEleCurve->getElementType() == ELEMENT_CIRCLE)
            {
                MxCirclePtr pCircle = dynamic_cast<MxCirclePtr>(pEleCurve);
                if (GeoUtility::splitCircleBySeg(pCircle, p1, p2, curContour))
                {
                    return curContour;
                }
            }
        }
    }

    // arc && seg
    for (auto curve : curves)
    {
        for (auto pEleCurve : curve->m_ElementList)
        {
            //bool isSeg(EleBasePtr pEle, MxPoint & p1, MxPoint & p2);
            //bool isPolyline(EleBasePtr pEle);

            if (pEleCurve->getElementType() == ELEMENT_POLYLINE)
            {
                ElementPolyline* pPolyline = dynamic_cast<ElementPolyline*>(pEleCurve);
                if (pPolyline)
                {
                    for (int i = 0; i < pPolyline->m_BasePointList.size() - 1; i++)
                    {
                        MxPoint p1 = pPolyline->m_BasePointList[i];
                        MxPoint p2 = pPolyline->m_BasePointList[i + 1];
                    }
                }

                continue;
            }

            if (pEleCurve->getElementType() == ELEMENT_ARC)
            {
                MxArcPtr pArc = dynamic_cast<MxArcPtr>(pEleCurve);
                if (pArc)
                {
                    continue;
                }
            }

            //ELEMENT_SPLINE
            //ELEMENT_Ellipse
        }
    }
#endif

    // ************for debug**************
    CRectEx rect = BusinessUtility::calcRect(m_pieces);
    auto center = rect.CenterPoint();
    int w = rect.Width();
    int h = rect.Height();
    p1.setX(center.x());
    p1.setY(center.y() + h);
    p2.setX(center.x());
    p2.setY(center.y() - h);
    // ************for debug**************

    for (int i = 0; i < m_pieces.size(); i++)
    {
        auto pPiece = m_pieces[i];

        CPiece* pPieceLocal = dynamic_cast<CPiece*>(pPiece);

        std::vector<CDraw*> oneResult = cutOnePiece(i, pPieceLocal, p1, p2);
        curContour.insert(curContour.end(), oneResult.begin(), oneResult.end());
    }

    return curContour;
}

std::vector<CDraw*> PolygonSplitAlgo::cutOnePiece(int pieceId, CPiece* pPiece, MxPoint& cutSegPS, MxPoint& cutSegPE)
{
    if (!pPiece)
    {
        LOG_ERROR("pPiece is null");
        return {};
    }

    std::vector<CutPtInfo> cutPtInfos = m_polygonSegInterImpl.calcSortedCutInfos(pieceId, pPiece, cutSegPS, cutSegPE);

    if (cutPtInfos.empty())
    {
        LOG_WARNING("No cut points found for piece " << pieceId);
    }

    std::vector<std::pair<int, int>> ciPairs;
    m_polygonSegInterImpl.makeCutInfoPairs(cutPtInfos, ciPairs);

    std::vector<Curve*> resultList;
    if (walkCircle(pPiece, cutPtInfos, ciPairs, resultList))
    {
        std::vector<CDraw*> drawList;
        for (auto curContour : resultList)
        {
            CPiece* pNewPiece = new CPiece();
            pNewPiece->m_CurveList.push_back(curContour);
            pNewPiece->m_pTmDraw = curContour;

            drawList.push_back(pNewPiece);
        }

        return drawList;
    }

    bool walkLeft = true;
    CPiece* pNewPiece = new CPiece();
    Curve* curContour = new Curve();
    m_polygonSegInterImpl.setWalkDirection(walkLeft);
    walk(pPiece, cutPtInfos, ciPairs, walkLeft, curContour);

    pNewPiece->m_CurveList.push_back(curContour);
    pNewPiece->m_pTmDraw = curContour;

    return { pNewPiece };
}

bool PolygonSplitAlgo::isCutSegValid(CutPtInfo& ci1, CutPtInfo& ci2)
{
    if (ci1.pDraw != ci2.pDraw)
    {
        return false;
    }

    //if (ci1.pCurve == ci2.pCurve && !GeoUtility::isCircle(ci1.pCurve))
    //{
    //	return false;
    //}

    return true;
}

void PolygonSplitAlgo::walk(CPiece* pPiece, std::vector<CutPtInfo>& cutPtInfos, std::vector<std::pair<int, int>>& ciPairs, bool walkLeft, Curve* curContour)
{
    if (!pPiece || !curContour)
    {
        LOG_ERROR("Null pointer parameter");
        return;
    }

    if (cutPtInfos.size() <= 1)
    {
        LOG_WARNING("Insufficient cut points: " << cutPtInfos.size());
        return;
    }

    QList<CDraw*>& curves = pPiece->m_CurveList;

    int nCut = cutPtInfos.size();
    MxPoint firstInterPt;
    MxPoint nextCutPS;
    int count = ciPairs.size();
    for (int i = 0; i < count; i++)
    {
        auto& ciPair = ciPairs[i];

        int idx1 = ciPair.first;
        int idx2 = ciPair.second;
        auto ci1 = cutPtInfos[idx1];
        auto ci2 = cutPtInfos[idx2];

        MxPoint curCutPS = ci1.interPt;
        MxPoint curCutPE = ci2.interPt;

        auto& nextCiPair = ciPairs[(i + 1) % count];
        MxPoint nextCutPS = cutPtInfos[nextCiPair.first].interPt;

        if (i == 0)
        {
            firstInterPt = curCutPS;
        }

        CuttingSeg cuttingSeg;
        bool reverse = false;
        m_polygonSegInterImpl.walkCutEdge(cuttingSeg, curCutPS, curCutPE, reverse, curContour);

        CutPtInfo curCI = ci2;
        auto nextCI = cutPtInfos[(idx2 + 1) % nCut];
        MxPoint endPoint;

        int nSplitWalked = 0;
        bool cutLineChanged = false;
        CutStatus status = CS_FIRST_LINE_BEFORE_BRIDGE;

        while (true)
        {
            CuttingSeg correspondingSeg;//TODO
            CuttingSeg sameLineNextCuttingSeg;
            m_polygonSegInterImpl.walkSplittedEdge(cuttingSeg, correspondingSeg, sameLineNextCuttingSeg, status, endPoint, curContour);
            if (GeoUtility::samePoint(firstInterPt, endPoint) || GeoUtility::samePoint(nextCutPS, endPoint))
            {
                break;
            }

            std::vector<CutPtInfo> anotherSideCutPtInfos;
            bool walkToAnotherSide = false;
            int nextCiIndex = -1;
            //m_polygonSegInterImpl.walkOriginalEdges(curCI, walkLeft, , nextCiIndex, walkToAnotherSide, curContour);

            if (nextCiIndex >= 0)
            {
                curCI = cutPtInfos[nextCiIndex];
                nextCI = cutPtInfos[(nextCiIndex + 1) % nCut];
            }
            else
            {
                break;
            }
        }

        //if (i == count - 1)
        //{
        //	walkSplittedEdge(curCI, walkLeft, endPoint, curContour);
        //}
    }
}

bool PolygonSplitAlgo::walkCircle(CPiece* pPiece, std::vector<CutPtInfo>& cutPtInfos, std::vector<std::pair<int, int>>& ciPairs, std::vector<Curve*>& resultList)
{
    if (cutPtInfos.size() != 2)
    {
        return false;
    }

    auto& ci1 = cutPtInfos[0];
    auto& ci2 = cutPtInfos[1];

    auto curCutPS = ci1.interPt;
    auto curCutPE = ci2.interPt;

    pPiece->m_CurveList;

    int r = 0;
    MxPoint pc;
    if (!GeoUtility::getCircle(pPiece, pc, r))
    {
        return false;
    }

    CuttingSeg cuttingSeg;
    bool reverse = true;

    // 1. left half circle
    Curve* result1 = new Curve();
    m_polygonSegInterImpl.walkCutEdge(cuttingSeg, curCutPS, curCutPE, reverse, result1);

    bool ccw = true;
    MxArcPtr pArc1 = GeoUtility::makeArc(pc, curCutPE, curCutPS, r, ccw);

    m_polygonSegInterImpl.addEdgeToResult(result1, pArc1);

    // 2. right half circle
    Curve* result2 = new Curve();
    m_polygonSegInterImpl.walkCutEdge(cuttingSeg, curCutPS, curCutPE, reverse, result2);

    MxArcPtr pArc2 = GeoUtility::makeArc(pc, curCutPE, curCutPS, r, !ccw);

    m_polygonSegInterImpl.addEdgeToResult(result2, pArc2);

    resultList.push_back(result1);
    resultList.push_back(result2);

    return true;
}

bool cutPieces(QList<CDraw*>& polygons, MxPoint p1, MxPoint p2, std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toRemovPolygons, std::vector<CDraw*>& toKeepPolygons)
{
    PolygonSplitAlgo psAlgo;

    auto qVec = polygons.toVector();
    auto shapes = qVec.toStdVector();

    newPolygons = psAlgo.cut(shapes, p1, p2);

    return true;
}