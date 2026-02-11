#include "PolygonBridgeAlgo.h"

#include "ContourHierarchy.h"
#include "PolygonSegInterImpl.h"
#include "BusinessUtility.h"
#include "enhanced_logging.h"

// 名称：桥接
// 生效：临时画交互线段时生效
//
// 原则：
// 1.必须作用于封闭图形
// 2.桥接线起始点在封闭图形内，则为合并图形，在封闭图形外，则为布尔减法

class PolygonBridgeAlgo
{
public:
    void bridge(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2, int width,
        std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toKeepCurves,
        std::vector<CDraw*>& toRemovePieceOrGroups);

private:
    void makeTwoSideCuttingSegs(MxPoint p1, MxPoint p2, int width, CuttingSegs& leftCuttingSegs,
        CuttingSegs& rightCuttingSegs);
    bool walkClosedPath(CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs, bool walkLeft,
        bool& walkToAnotherSide, std::vector<Curve*>& contours);

    bool walkOneSide(CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs, bool walkLeft,
        bool& walkToAnotherSide);

    void calcRemovedAndKeptShapes(std::vector<CDraw*>& polygons);

    void calcCutInfos(MxPoint p1, MxPoint p2, int width, std::vector<CutPtInfo>& leftCutPtInfos,
        std::vector<CutPtInfo>& rightCutPtInfos);

    CuttingSeg getCorrespondingSeg(CuttingSeg& cutSeg, CuttingSegs& oneSideCuttingSegs,
        CuttingSegs& anotherSideCuttingSegs);

    void collectRelevantCurves(std::vector<CDraw*>& drawings);

    // recover split but not used curves
    void recoverSplitCurves(std::vector<CDraw*>& drawings);

    void setColors(CuttingSegs& leftCuttingSegs, CGroup* pGroup, int nDrawings);

    bool isUsedCurve(Curve* pCurve, std::set<Curve*>& usedCurveSet);
    CGroup* makeResultGroup(std::vector<CDraw*>& drawings);

    bool isRemovable(Curve* pCurve, std::set<Curve*>& usedCurveSet, std::set<EleBasePtr>& usedEleSet);

    void addUsedCurveAndDrawing(CuttingSeg& seg);
    void addUsedCurveAndDrawingForOneCutPoint(CutPtInfo& cutInfo);

    void clearUselessTechEdges(CGroup* pGroup);

    PolygonSegInterImpl m_impl;

    MxPoint m_ps;
    MxPoint m_pe;

    std::vector<CPiece*> m_pieces;
    std::vector<Curve*> m_relevantCurves;
    // curve to group/piece map
    std::map<Curve*, CDraw*> m_crvToWrapperMap;

    std::vector<CDraw*> m_newPolygons;
    std::vector<CDraw*> m_toRemoveCurves;
    std::vector<CDraw*> m_toRemovePieceOrGroups;
    std::vector<CDraw*> m_toKeepDrawings;
};

void PolygonBridgeAlgo::bridge(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2, int width,
    std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toKeepCurves,
    std::vector<CDraw*>& toRemovePieceOrGroups)
{
    if (width < DATA_UNIT / 100)
    {
        LOG_WARNING("width too small in bridge: " << width);
        return;
    }

    int nShapes = static_cast<int>(drawings.size());
    if (nShapes == 0)
    {
        LOG_WARNING("drawings is empty in bridge");
        return;
    }

    collectRelevantCurves(drawings);

    CuttingSegs leftCuttingSegs;
    CuttingSegs rightCuttingSegs;
    makeTwoSideCuttingSegs(p1, p2, width, leftCuttingSegs, rightCuttingSegs);

    m_impl.setCuttingSegs(leftCuttingSegs, rightCuttingSegs);

    bool walkLeft = true;
    bool walkToAnotherSide = false;
    m_impl.setWalkDirection(walkLeft);

    bool ok1 = walkOneSide(leftCuttingSegs, rightCuttingSegs, walkLeft, walkToAnotherSide);
    bool ok2 = walkOneSide(rightCuttingSegs, leftCuttingSegs, !walkLeft, walkToAnotherSide);

    // recover split but not used curves
    //recoverSplitCurves(drawings);

    if (!ok1 && !ok2)
    {
        return;
    }

    int nDrawings = static_cast<int>(drawings.size());

    auto pGroup = makeResultGroup(drawings);

    setColors(leftCuttingSegs, pGroup, nDrawings);

    calcRemovedAndKeptShapes(drawings);

    newPolygons.push_back(pGroup);

    toKeepCurves = std::move(m_toKeepDrawings);
    toRemovePieceOrGroups = std::move(m_toRemovePieceOrGroups);
    toRemovePieceOrGroups.insert(toRemovePieceOrGroups.end(), m_toRemoveCurves.begin(), m_toRemoveCurves.end());
}

void PolygonBridgeAlgo::recoverSplitCurves(std::vector<CDraw*>& drawings)
{
    auto usedCurves = m_impl.getUsedCurves();
    auto origToClonedMap = m_impl.getOrigToClonedMap();
    auto splitCurves = m_impl.getSplitCurves();

    for (auto splitCurve : splitCurves)
    {
        if (usedCurves.find(splitCurve) != usedCurves.end())
        {
            continue;
        }

        auto pCloned = origToClonedMap[splitCurve];
        if (pCloned->getDrawType() == DRAWTYPE_CURVE)
        {
            auto pCurve = dynamic_cast<Curve*>(pCloned);
            if (pCurve)
            {
                splitCurve->clear();
                splitCurve->MoveEleList(pCurve->GetEleList());
            }
        }
    }
}

void PolygonBridgeAlgo::setColors(CuttingSegs& leftCuttingSegs, CGroup* pGroup, int nDrawings)
{
    int nPolygon = m_newPolygons.size();

    if (nPolygon == 1)
    {
        int nLayer = leftCuttingSegs.at(0).cutInfo1.pCurve->getLayer();
        auto strColor = CDraw::GetCadColor(nLayer).name();

        for (auto pPoly : m_newPolygons)
        {
            BusinessUtility::setGraphLayer(pPoly, nLayer);
            pPoly->SetDrawPen(strColor, nLayer);
        }
    }
    else if (nPolygon > 1)
    {
        std::vector<int> nLayerVecTmp;
        std::vector<int> nLayerVec;

        for (auto& seg : leftCuttingSegs)
        {
            int nLayer = seg.cutInfo1.pCurve->getLayer();

            nLayerVecTmp.push_back(nLayer);
        }

        nLayerVec.reserve(nLayerVecTmp.size() * 2);

        // 第一次复制
        std::copy(nLayerVecTmp.begin(), nLayerVecTmp.end(), std::back_inserter(nLayerVec));
        // 第二次复制
        std::copy(nLayerVecTmp.begin(), nLayerVecTmp.end(), std::back_inserter(nLayerVec));

        for (int i = 0; i < nPolygon; i++)
        {
            int nLayer = nLayerVec.at(i);
            auto pPoly = m_newPolygons.at(i);

            BusinessUtility::setGraphLayer(pPoly, nLayer);
            auto strColor = CDraw::GetCadColor(nLayer).name();
            pPoly->SetDrawPen(strColor, nLayer);
        }
    }

    if (pGroup)
    {
        int nLayer = leftCuttingSegs.at(0).cutInfo1.pCurve->getLayer();
        auto strColor = CDraw::GetCadColor(nLayer).name();

        BusinessUtility::setGraphLayer(pGroup, nLayer);
        pGroup->SetDrawPen(strColor, nLayer);
    }
}

bool PolygonBridgeAlgo::isUsedCurve(Curve* pCurve, std::set<Curve*>& usedCurveSet)
{
    return usedCurveSet.find(pCurve) != usedCurveSet.end();
}

CGroup* PolygonBridgeAlgo::makeResultGroup(std::vector<CDraw*>& drawings)
{
    if (m_newPolygons.size() == 0)
    {
        return nullptr;
    }

    auto pGroup = new CGroup();
    for (auto poly : m_newPolygons)
    {
        pGroup->appendGroupItem(poly);
    }

    pGroup->setGroupType(GT_BRIDGE);

    auto usedDrawings = m_impl.getUsedDrawings();
    auto usedCurves = m_impl.getUsedCurves();
    auto usedInfos = m_impl.getUsedInfos();

    QList<CDraw*> oList;
    std::set<CDraw*> collectedDrawSet;
    for (auto& info : usedInfos)
    {
        auto testDraw = info.pDraw;
        if (testDraw)
        {
            if (DRAWTYPE_GROUP == testDraw->getDrawType())
            {
                auto pGrp = dynamic_cast<CGroup*>(testDraw);
                if (pGrp)
                {
                    auto items = pGrp->getGroupList();
                    for (auto item : items)
                    {
                        if (DRAWTYPE_CURVE == item->getDrawType())
                        {
                            auto pCrv = dynamic_cast<Curve*>(item);
                            if (pCrv)
                            {
                                if (!isUsedCurve(pCrv, usedCurves))
                                {
                                    pGroup->appendGroupItem(pCrv->Clone());
                                }
                            }
                        }
                    }
                }
            }

            if (collectedDrawSet.find(testDraw) == collectedDrawSet.end())
            {
                collectedDrawSet.insert(testDraw);
                oList.push_back(testDraw);
            }

            continue;
        }

        testDraw = info.pOrigCurve;
        if (collectedDrawSet.find(testDraw) == collectedDrawSet.end())
        {
            collectedDrawSet.insert(testDraw);
            oList.push_back(testDraw);
        }
    }

    pGroup->setOrigList(oList);
    pGroup->setGroupName("bridge");

    clearUselessTechEdges(pGroup);

    return pGroup;
}

void PolygonBridgeAlgo::makeTwoSideCuttingSegs(MxPoint p1, MxPoint p2, int width, CuttingSegs& leftCuttingSegs,
    CuttingSegs& rightCuttingSegs)
{
    std::vector<CutPtInfo> leftCutPtInfos;
    std::vector<CutPtInfo> rightCutPtInfos;

    calcCutInfos(p1, p2, width, leftCutPtInfos, rightCutPtInfos);

    if (leftCutPtInfos.size() != rightCutPtInfos.size())
    {
        return;
    }

    int lineId = 0;
    m_impl.makeCutSegs(leftCutPtInfos, lineId, leftCuttingSegs);
    lineId = 1;
    m_impl.makeCutSegs(rightCutPtInfos, lineId, rightCuttingSegs);
}

bool PolygonBridgeAlgo::walkClosedPath(CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs,
    bool walkLeft, bool& walkToAnotherSide, std::vector<Curve*>& contours)
{
    int nCutSegs = static_cast<int>(oneSideCuttingSegs.size());

    auto pContour = new Curve();

    bool bContourClosed = false;
    bool bFirstPtSaved = false;

    for (int i = 0; i < nCutSegs; i++)
    {
        auto cuttingSeg = oneSideCuttingSegs[i];

        if (m_impl.isCuttingSegUsed(cuttingSeg))
        {
            continue;
        }

        auto ci1 = cuttingSeg.cutInfo1;
        auto ci2 = cuttingSeg.cutInfo2;

        MxPoint curCutPS = ci1.interPt;
        MxPoint curCutPE = ci2.interPt;
        auto firstInterPt = curCutPS;
        MxPoint endPoint;

        if (bContourClosed)
        {
            pContour = new Curve();
            bContourClosed = false;
        }

        m_impl.walkCutEdge(cuttingSeg, curCutPS, curCutPE, false, pContour);

        addUsedCurveAndDrawing(cuttingSeg);

        if (m_crvToWrapperMap.find(ci1.pOrigCurve) != m_crvToWrapperMap.end())
        {
            auto pWrapper = m_crvToWrapperMap[ci1.pOrigCurve];
            m_impl.addUsedDrawing(pWrapper);
        }

        if (m_crvToWrapperMap.find(ci2.pOrigCurve) != m_crvToWrapperMap.end())
        {
            auto pWrapper = m_crvToWrapperMap[ci2.pOrigCurve];
            m_impl.addUsedDrawing(pWrapper);
        }

        UsedDrawInfo info1;
        info1.pCurve = ci1.pCurve;
        info1.pOrigCurve = ci1.pOrigCurve;
        info1.pDraw = ci1.pDraw;
        m_impl.addUsedInfo(info1);

        UsedDrawInfo info2;
        info2.pCurve = ci2.pCurve;
        info2.pOrigCurve = ci2.pOrigCurve;
        info2.pDraw = ci2.pDraw;
        m_impl.addUsedInfo(info2);

        Curve* pCurCurve = ci2.pCurve;
        int curEleId = walkLeft ? ci2.leftEleId : ci2.rightEleId;
        MxPoint curPt = ci2.interPt;

        if (info1.pCurve)
        {
            auto eles = info1.pCurve->GetEleList();
            int nLen = eles.size();

            for (auto ele : eles)
            {
                auto tech = ele->getTechType();
                if (TECH_RING_CUT == tech || TECH_OVERCUT == tech || TECH_COLDPOINT == tech)
                {
                    info1.pCurve->RemoveOneEleList(ele);
                }
                // cool point 
                else if (nLen > 1 && ele->getElementType() == ELEMENT_POINT)
                {
                    info1.pCurve->RemoveOneEleList(ele);
                }
            }
        }

        if (info2.pCurve)
        {
            auto eles = info2.pCurve->GetEleList();
            int nLen = eles.size();

            for (auto ele : eles)
            {
                auto tech = ele->getTechType();
                if (TECH_RING_CUT == tech || TECH_OVERCUT == tech || TECH_COLDPOINT == tech)
                {
                    info2.pCurve->RemoveOneEleList(ele);
                }
                // cool point 
                else if (nLen > 1 && ele->getElementType() == ELEMENT_POINT)
                {
                    info2.pCurve->RemoveOneEleList(ele);
                }
            }
        }

        int nEle = pCurCurve->GetEleListCount();
        while (true)
        {
            auto pEle = pCurCurve->GetEleListNode(curEleId);
            if (!pEle)
            {
                continue;
            }
            auto fp = pEle->GetFirstPoint();
            auto lp = pEle->GetLastPoint();
            bool sameWithLast = GeoUtility::samePoint(curPt, lp);
            bool sameWithFirst = GeoUtility::samePoint(curPt, fp);
            if (!sameWithFirst && !sameWithLast)
            {
                continue;
            }

            ElementBase* pClone = nullptr;
            if (sameWithFirst)
            {
                pClone = pEle->Clone();
                m_impl.addEdgeToResult(pContour, pClone);

                curEleId = (curEleId + 1 + nEle) % nEle;
                curPt = lp;
            }
            else if (sameWithLast)
            {
                pClone = pEle->Clone();
                GeoUtility::reverseElement(pClone);
                m_impl.addEdgeToResult(pContour, pClone);

                curEleId = (curEleId - 1 + nEle) % nEle;
                curPt = fp;
            }

            if (pClone)
            {
                bContourClosed = GeoUtility::samePoint(firstInterPt, pClone->GetLastPoint());
                if (bContourClosed)
                {
                    contours.push_back(pContour);
                    break;
                }
            }

            MxPoint p1;
            MxPoint p2;

            bool foundNextEle1 = false;
            for (auto& oneSideCuttingSeg : oneSideCuttingSegs)
            {
                auto info1 = oneSideCuttingSeg.cutInfo1;
                auto info2 = oneSideCuttingSeg.cutInfo2;
                p1 = info1.interPt;
                p2 = info2.interPt;

                bool bSame1 = GeoUtility::samePoint(p1, curPt);
                //bool bSame2 = GeoUtility::samePoint(p2, curPt);

                if (bSame1)
                {
                    if (GeoUtility::samePoint(p1, firstInterPt))
                    {
                        bContourClosed = true;
                        break;
                    }

                    m_impl.walkCutEdge(oneSideCuttingSeg, p1, p2, false, pContour);

                    addUsedCurveAndDrawing(oneSideCuttingSeg);

					UsedDrawInfo info;
					info.pCurve = oneSideCuttingSeg.cutInfo2.pCurve;
					info.pOrigCurve = oneSideCuttingSeg.cutInfo2.pOrigCurve;
					info.pDraw = oneSideCuttingSeg.cutInfo2.pDraw;
					m_impl.addUsedInfo(info);

                    pCurCurve = info2.pCurve;
                    curEleId = walkLeft ? info2.leftEleId : info2.rightEleId;
                    curPt = info2.interPt;
                    nEle = pCurCurve->GetEleListCount();

                    foundNextEle1 = true;
                    break;
                }
            }

            if (bContourClosed)
            {
                contours.push_back(pContour);
                break;
            }

            bool foundNextEle2 = false;
            for (auto& anotherSideCuttingSeg : anotherSideCuttingSegs)
            {
                auto info1 = anotherSideCuttingSeg.cutInfo1;
                auto info2 = anotherSideCuttingSeg.cutInfo2;
                p1 = info1.interPt;
                p2 = info2.interPt;

                //bool bSame1 = GeoUtility::samePoint(p1, curPt);
                bool bSame2 = GeoUtility::samePoint(p2, curPt);

                if (bSame2)
                {
                    m_impl.walkCutEdge(anotherSideCuttingSeg, p2, p1, false, pContour);
                    addUsedCurveAndDrawing(anotherSideCuttingSeg);

					UsedDrawInfo info;
					info.pCurve = anotherSideCuttingSeg.cutInfo1.pCurve;
					info.pOrigCurve = anotherSideCuttingSeg.cutInfo1.pOrigCurve;
					info.pDraw = anotherSideCuttingSeg.cutInfo1.pDraw;
					m_impl.addUsedInfo(info);

                    pCurCurve = info1.pCurve;
                    curEleId = walkLeft ? info1.rightEleId : info1.leftEleId;
                    curPt = info1.interPt;
                    nEle = pCurCurve->GetEleListCount();

                    foundNextEle2 = true;
                    break;
                }
            }
        }
    }

    if (contours.size() == 0)
    {
        return false;
    }

    auto pLastContour = contours.back();
    auto fp = pLastContour->GetFirstPoint();
    auto lp = pLastContour->GetLastPoint();

    return GeoUtility::samePoint(fp, lp);
}

bool PolygonBridgeAlgo::walkOneSide(CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs, bool walkLeft,
    bool& walkToAnotherSide)
{
    int s1 = static_cast<int>(oneSideCuttingSegs.size());
    int s2 = static_cast<int>(anotherSideCuttingSegs.size());

    if (s1 == 0 || s1 != s2)
    {
        return false;
    }

    auto pCurve = oneSideCuttingSegs[0].cutInfo1.pCurve;
    //int eleId = oneSideCuttingSegs[0].cutInfo1.elementId;
    int leftEleId = oneSideCuttingSegs[0].cutInfo1.leftEleId;
    int rightEleId = oneSideCuttingSegs[0].cutInfo1.rightEleId;
    auto pEle = pCurve->GetEleListNode(walkLeft ? leftEleId : rightEleId);
    int nLayer = pEle->getLayer();

    std::vector<Curve*> contours;
    bool ok = walkClosedPath(oneSideCuttingSegs, anotherSideCuttingSegs, walkLeft, walkToAnotherSide, contours);

    // set color and make piece
    auto strColor = CDraw::GetCadColor(nLayer).name();

    for (auto pContour : contours)
    {
        BusinessUtility::freezeCurve(pContour);
        m_newPolygons.push_back(pContour);
    }

    return ok;
}

void PolygonBridgeAlgo::calcRemovedAndKeptShapes(std::vector<CDraw*>& polygons)
{
    auto curveSet = m_impl.getUsedCurves();
    auto eleSet = m_impl.getUsedElements();
    auto origToClonedMap = m_impl.getOrigToClonedMap();

    for (auto& pShape : polygons)
    {
        if (!pShape)
        {
            continue;
        }

        auto type = pShape->getDrawType();
        if (DRAWTYPE_CURVE == type ||
            DRAWTYPE_ELLIPSE == type ||
            DRAWTYPE_CIRCLE == type)
        {
            // curves should be in orig list, it is not necessary to delete them.

            //auto pCurve = dynamic_cast<Curve*>(pShape);
            //if (pCurve)
            //{
            //    if (isRemovable(pCurve, curveSet, eleSet))
            //    {
            //        m_toRemoveCurves.push_back(pCurve);
            //        continue;
            //    }
            //}
            continue;
        }
        else if (DRAWTYPE_PIECE == pShape->getDrawType())
        {
            bool toKeep = true;
            auto pPiece = dynamic_cast<CPiece*>(pShape);
            if (pPiece)
            {
                for (auto pDraw : pPiece->m_CurveList)
                {
                    if (DRAWTYPE_CURVE == pDraw->getDrawType())
                    {
                        auto pCrv = dynamic_cast<Curve*>(pDraw);
                        if (pCrv)
                        {
                            if (isRemovable(pCrv, curveSet, eleSet))
                            {
                                m_toRemoveCurves.push_back(pCrv);
                                toKeep = false;
                                continue;
                            }
                            m_toKeepDrawings.push_back(pCrv);
                        }
                    }
                }
            }

            if (!toKeep)
            {
                m_toRemovePieceOrGroups.push_back(pPiece);
                continue;
            }
        }
        else if (DRAWTYPE_GROUP == pShape->getDrawType())
        {
            bool toKeep = true;
            auto pGroup = dynamic_cast<CGroup*>(pShape);
            if (pGroup)
            {
                auto items = pGroup->getGroupList();
                for (auto item : items)
                {
                    if (DRAWTYPE_CURVE == item->getDrawType())
                    {
                        auto pCrv = dynamic_cast<Curve*>(item);
                        if (pCrv)
                        {
                            bool bRemovable1 = isRemovable(pCrv, curveSet, eleSet);
                            bool bRemovable2 = false;
                            if (!bRemovable1)
                            {
                                if (origToClonedMap.find(pCrv) != origToClonedMap.end())
                                {
                                    auto pCloned = origToClonedMap[pCrv];
                                    Curve* pClonedCrv = nullptr;

                                    auto localType = pCloned->getDrawType();
                                    if (DRAWTYPE_CURVE == localType ||
                                        DRAWTYPE_ELLIPSE == localType ||
                                        DRAWTYPE_CIRCLE == localType)
                                    {
                                        pClonedCrv = dynamic_cast<Curve*>(pCloned);
                                    }

                                    bRemovable2 = isRemovable(pClonedCrv, curveSet, eleSet);
                                }
                            }

                            if (bRemovable1 || bRemovable2)
                            {
                                //m_toRemoveCurves.push_back(pCrv);
                                toKeep = false;
                                continue;
                            }
                            //m_toKeepDrawings.push_back(pCrv->Clone());
                        }
                    }

                    if (!toKeep)
                    {
                        m_toRemovePieceOrGroups.push_back(pGroup);
                    }
                }

                if (!toKeep)
                {
                    continue;
                }
            }
        }

        m_toKeepDrawings.push_back(pShape);
    }
}

void PolygonBridgeAlgo::calcCutInfos(MxPoint p1, MxPoint p2, int width, std::vector<CutPtInfo>& leftCutPtInfos,
    std::vector<CutPtInfo>& rightCutPtInfos)
{
    MxPoint leftCutSegPS;
    MxPoint leftCutSegPE;
    MxPoint rightCutSegPS;
    MxPoint rightCutSegPE;
    int offset = width / 2;
    if (!BusinessUtility::offsetSegTwoSides(p1, p2, offset, leftCutSegPS, leftCutSegPE, rightCutSegPS, rightCutSegPE))
    {
        return;
    }

    auto infoPair = m_impl.calcSortedCutInfos(m_relevantCurves, m_crvToWrapperMap,
        leftCutSegPS, leftCutSegPE, rightCutSegPS, rightCutSegPE);

    auto localLeftCutPtInfos = infoPair.first;
    auto localRightCutPtInfos = infoPair.second;

    if (localLeftCutPtInfos.size() == localRightCutPtInfos.size())
    {
        leftCutPtInfos.insert(leftCutPtInfos.end(), localLeftCutPtInfos.begin(), localLeftCutPtInfos.end());
        rightCutPtInfos.insert(rightCutPtInfos.end(), localRightCutPtInfos.begin(), localRightCutPtInfos.end());
    }

    m_impl.sortCutInfos(leftCutPtInfos, leftCutSegPS);
    m_impl.sortCutInfos(rightCutPtInfos, rightCutSegPS);
}

CuttingSeg PolygonBridgeAlgo::getCorrespondingSeg(CuttingSeg& cutSeg, CuttingSegs& oneSideCuttingSegs,
    CuttingSegs& anotherSideCuttingSegs)
{
    int lineId = cutSeg.lineId;
    int localSegId = cutSeg.localSegId;

    if (lineId == 0)
    {
        return anotherSideCuttingSegs[localSegId];
    }
    return oneSideCuttingSegs[localSegId];
}

void PolygonBridgeAlgo::collectRelevantCurves(std::vector<CDraw*>& drawings)
{
    std::vector<CDraw*> closedPolygons;

    for (auto polygon : drawings)
    {
        if (!polygon->IsClosed())
        {
            continue;
        }

        DCurves drawCurves = GeoUtility::explode(polygon);
        auto type = polygon->getDrawType();
        if (DRAWTYPE_PIECE == type || DRAWTYPE_GROUP == type)
        {
            for (auto pCrv : drawCurves)
            {
                m_crvToWrapperMap[pCrv] = polygon;
            }
        }

        for (auto pCrv : drawCurves)
        {
            m_relevantCurves.push_back(pCrv);
        }

        closedPolygons.push_back(polygon);
    }
}

bool PolygonBridgeAlgo::isRemovable(Curve* pCurve, std::set<Curve*>& usedCurveSet, std::set<EleBasePtr>& usedEleSet)
{
    auto curveSet = m_impl.getUsedCurves();
    auto eleSet = m_impl.getUsedElements();
    auto origToClonedMap = m_impl.getOrigToClonedMap();

    Curve* pClonedCrv = nullptr;
    if (origToClonedMap.find(pCurve) != origToClonedMap.end())
    {
        auto pCloned = origToClonedMap[pCurve];

        auto type = pCloned->getDrawType();
        if (DRAWTYPE_CURVE == type ||
            DRAWTYPE_ELLIPSE == type ||
            DRAWTYPE_CIRCLE == type)
        {
            pClonedCrv = dynamic_cast<Curve*>(pCloned);
        }
    }

    if (pCurve)
    {
        if (curveSet.find(pCurve) != curveSet.end() ||
            curveSet.find(pClonedCrv) != curveSet.end())
        {
            return true;
        }

        int nLen = pCurve->GetEleListCount();
        for (int i = 0; i < nLen; i++)
        {
            auto pEle = pCurve->GetEleListNode(i);
            if (eleSet.find(pEle) != eleSet.end())
            {
                return true;
            }
        }
    }

    return false;
}

void PolygonBridgeAlgo::addUsedCurveAndDrawing(CuttingSeg& seg)
{
    addUsedCurveAndDrawingForOneCutPoint(seg.cutInfo1);
    addUsedCurveAndDrawingForOneCutPoint(seg.cutInfo2);
}

void PolygonBridgeAlgo::addUsedCurveAndDrawingForOneCutPoint(CutPtInfo& cutInfo)
{
    auto pOrigCurve = cutInfo.pOrigCurve;

    m_impl.addUsedCurve(pOrigCurve);

    if (m_crvToWrapperMap.find(pOrigCurve) != m_crvToWrapperMap.end())
    {
        auto pWrapper = m_crvToWrapperMap[pOrigCurve];
        m_impl.addUsedDrawing(pWrapper);
    }
}

void PolygonBridgeAlgo::clearUselessTechEdges(CGroup* pGroup)
{
    auto items = pGroup->getGroupList();

    for (auto& item : items)
    {
        if (DRAWTYPE_CURVE == item->getDrawType())
        {
            auto pCurve = dynamic_cast<Curve*>(item);
            if (pCurve)
            {
                auto eles = pCurve->GetEleList();

                for (auto ele : eles)
                {
                    auto tech = ele->getTechType();
                    if (TECH_RING_CUT == tech || TECH_OVERCUT == tech)
                    {
                        pCurve->RemoveOneEleList(ele);
                    }
                }
            }
        }
    }
}

bool bridgePieces(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2, int width,
    std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toKeepCurves,
    std::vector<CDraw*>& toRemovePieceOrGroups)
{
    PolygonBridgeAlgo pba;
    pba.bridge(drawings, p1, p2, width, newPolygons, toKeepCurves, toRemovePieceOrGroups);

    return true;
}

QList<CDraw*> extractEarliesOrigList(QList<CDraw*>& origList)
{
    QList<CDraw*> earliestOrigList;

    for (auto pShape : origList)
    {
        if (DRAWTYPE_GROUP == pShape->getDrawType())
        {
            auto pGrp = dynamic_cast<CGroup*>(pShape);

            if (!pGrp)
            {
                earliestOrigList.push_back(pShape);
                continue;
            }

            if (pGrp->getGroupType() != GT_BRIDGE)
            {
                earliestOrigList.push_back(pShape);
            }

            auto items = pGrp->getOrigList();
            QList<CDraw*> tmpList = extractEarliesOrigList(items);
            earliestOrigList.append(tmpList);
        }
        else
        {
            earliestOrigList.push_back(pShape);
        }
    }

    return earliestOrigList;
}

bool clearBridge(CDraw* pDrawing)
{
    if (!pDrawing)
    {
        return false;
    }

    if (DRAWTYPE_GROUP != pDrawing->getDrawType())
    {
        return false;
    }

    auto pGroup = dynamic_cast<CGroup*>(pDrawing);

    if (!pGroup)
    {
        return false;
    }

    if (pGroup->getGroupType() != GT_BRIDGE)
    {
        return false;
    }

    auto origList = pGroup->getOrigList();
    if (origList.empty())
    {
        return false;
    }

    auto items = pGroup->getGroupList();
    for (auto& item : items)
    {
        delete item;
        item = nullptr;
    }

    QList<CDraw*> earliestOrigList = extractEarliesOrigList(origList);
    pGroup->setGroupList(earliestOrigList);
    pGroup->clearOrigList();
    pGroup->setGroupType(GT_NONE);

    return true;
}