#include "PolygonSegInterImpl.h"

#include "BusinessUtility.h"
#include "enhanced_logging.h"

// 1 degree
static MxPoint rotateALittle(MxPoint pt, MxPoint pc, bool ccw, double angle = M_PI / 180)
{
    MxPoint newPt;

    if (ccw)
    {
        newPt = GeoUtility::rotateCCW(pt, pc.x(), pc.y(), angle);
    }
    else
    {
        newPt = GeoUtility::rotateCW(pt, pc.x(), pc.y(), angle);
    }

    return newPt;
}

void PolygonSegInterImpl::setCutPtInfo(MxPoint& cutSegPS, MxPoint& cutSegPE, MxPoint& interPt,
    CutPtInfo& ci, CDraw* pDraw, Curve* pCurve, ElementBase* pEdge,
    int pieceId, int curveId, int elementId, int leftEleId, int rightEleId,
    int polylinePtId)
{
    LOG_DEBUG("setCutPtInfo called");
    
    ci.interPt = interPt;
    ci.pDraw = pDraw;
    ci.pCurve = pCurve;
    ci.pEdge = pEdge;
    ci.elementId = elementId;
    ci.pieceId = pieceId;
    ci.curveId = curveId;
    ci.leftEleId = leftEleId;
    ci.rightEleId = rightEleId;

    auto pPolyline = dynamic_cast<ElementPolyline*>(pEdge);
    if (pPolyline)
    {
        int s = pPolyline->GetPtListCount();
        int id1 = polylinePtId;
        int id2 = (polylinePtId + 1 + s) % s;
        if (s == 2)
        {
            id1 = 0;
            id2 = 1;
        }

        MxPoint nearPt1 = pPolyline->GetPtListNode(id1);
        bool onLeft1 = GeoUtility::ptOnLineLeft(nearPt1, cutSegPS, cutSegPE);

        if (onLeft1)
        {
            ci.leftPolylinePtId = id1;
            ci.rightPolylinePtId = id2;
        }
        else
        {
            ci.leftPolylinePtId = id2;
            ci.rightPolylinePtId = id1;
        }
    }
}

void PolygonSegInterImpl::setCutPtInfo(CutPtInfo& ci, MxPoint& interPt,
    CDraw* pDraw, Curve* pCurve, Curve* pOrigCurve, ElementBase* pEdge,
    int leftEleId, int rightEleId)
{
    ci.interPt = interPt;
    ci.pDraw = pDraw;
    ci.pCurve = pCurve;
    ci.pOrigCurve = pOrigCurve;
    ci.pEdge = pEdge;
    ci.leftEleId = leftEleId;
    ci.rightEleId = rightEleId;
}

std::vector<CutPtInfo> PolygonSegInterImpl::calcSortedCutInfos(int pieceId, CPiece* pPiece, MxPoint& cutSegPS,
    MxPoint& cutSegPE)
{
    std::vector<CutPtInfo> cutPtInfos;

    for (int i = 0; i < pPiece->m_CurveList.size(); i++)
    {
        auto contour = pPiece->m_CurveList[i];

        auto pCurve = dynamic_cast<Curve*>(contour);

        int nElements = pCurve->GetEleListCount();
        for (int j = 0; j < nElements; j++)
        {
            auto pEdge = pCurve->GetEleListNode(j);
            bool isPolyline = GeoUtility::isPolyline(pEdge);

            std::vector<MxPoint> interPts;
            std::vector<int> edgeIndexList;
            bool sweepFromLeft = false;
            EdgeRel rel = GeoUtility::calcSegEdgeRel(cutSegPS, cutSegPE, pEdge, interPts, edgeIndexList, sweepFromLeft);
            if (rel == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            int leftEleId = -1;
            int rightEleId = -1;
            if (nElements == 1)
            {
                leftEleId = j;
                rightEleId = j;
            }
            else
            {
                int preId = (j - 1 + nElements) % nElements;
                int nextId = (j + 1 + nElements) % nElements;
                if (sweepFromLeft)
                {
                    leftEleId = preId;
                    rightEleId = nextId;
                }
                else
                {
                    leftEleId = nextId;
                    rightEleId = preId;
                }
            }

            int s = static_cast<int>(edgeIndexList.size());
            if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE && s == 1)
            {
                CutPtInfo ci;

                int polylinePtId = edgeIndexList[0];
                setCutPtInfo(cutSegPS, cutSegPE, interPts[0], ci, pPiece, pCurve, pEdge, pieceId, i, j, leftEleId,
                    rightEleId, polylinePtId);

                cutPtInfos.push_back(ci);
            }
            else if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO && s == 2)
            {
                CutPtInfo ci1;
                CutPtInfo ci2;

                int polylinePtId1 = -1;
                int polylinePtId2 = -1;

                if (isPolyline && edgeIndexList.size() > 1)
                {
                    polylinePtId1 = edgeIndexList[0];
                    polylinePtId2 = edgeIndexList[1];
                }

                setCutPtInfo(cutSegPS, cutSegPE, interPts[0], ci1, pPiece, pCurve, pEdge, pieceId, i, j, leftEleId,
                    rightEleId, polylinePtId1);
                setCutPtInfo(cutSegPS, cutSegPE, interPts[1], ci2, pPiece, pCurve, pEdge, pieceId, i, j, leftEleId,
                    rightEleId, polylinePtId2);

                cutPtInfos.push_back(ci1);
                cutPtInfos.push_back(ci2);
            }
            else if (rel == EdgeRel::EDGE_REL_COMMON_END_POINT)
            {
            }
        }
    }

    sortCutInfos(cutPtInfos, cutSegPS);

    return cutPtInfos;
}

std::pair<std::vector<CutPtInfo>, std::vector<CutPtInfo>> PolygonSegInterImpl::calcSortedCutInfos(
    int pieceId, CPiece* pPiece,
    const MxPoint& leftCutSegPS, const MxPoint& leftCutSegPE,
    const MxPoint& rightCutSegPS, const MxPoint& rightCutSegPE)
{
    std::vector<CutPtInfo> leftCutPtInfos;
    std::vector<CutPtInfo> rightCutPtInfos;

    for (int i = 0; i < pPiece->m_CurveList.size(); i++)
    {
        auto contour = pPiece->m_CurveList[i];

        auto pCurve = dynamic_cast<Curve*>(contour);
        if (!pCurve)
        {
            continue;
        }

        std::vector<int> eleIds;
        std::vector<int> ptIds;
        std::vector<MxPoint> pts;
        std::vector<MxPoint> leftInterPts;
        std::vector<MxPoint> rightInterPts;

        int nElements = pCurve->GetEleListCount();
        for (int j = 0; j < nElements; j++)
        {
            auto pEdge = pCurve->GetEleListNode(j);

            std::vector<int> ptIds1;
            std::vector<MxPoint> interPts1;
            bool sweepFromLeft1 = false;
            EdgeRel rel = GeoUtility::calcSegEdgeRel(leftCutSegPS, leftCutSegPE, pEdge, interPts1, ptIds1,
                sweepFromLeft1);
            if (rel == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            std::vector<int> ptIds2;
            std::vector<MxPoint> interPts2;
            bool sweepFromLeft2 = false;
            EdgeRel rel2 = GeoUtility::calcSegEdgeRel(rightCutSegPS, rightCutSegPE, pEdge, interPts2, ptIds2,
                sweepFromLeft2);
            if (rel2 == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            if (interPts1.size() != interPts2.size())
            {
                continue;
            }

            for (int m = 0; m < interPts1.size(); m++)
            {
                eleIds.push_back(j);
            }
            ptIds.insert(ptIds.end(), ptIds1.begin(), ptIds1.end());
            pts.insert(pts.end(), interPts1.begin(), interPts1.end());

            for (int m = 0; m < interPts2.size(); m++)
            {
                eleIds.push_back(j);
            }
            ptIds.insert(ptIds.end(), ptIds2.begin(), ptIds2.end());
            pts.insert(pts.end(), interPts2.begin(), interPts2.end());
            leftInterPts.insert(leftInterPts.end(), interPts1.begin(), interPts1.end());
            rightInterPts.insert(rightInterPts.end(), interPts2.begin(), interPts2.end());
        }

        auto pClone = pCurve->Clone();
        auto pClonedCurve = dynamic_cast<Curve*>(pClone);
        bool ok = false;
        if (pClonedCurve)
        {
            ok = GeoUtility::splitClosedCurveInternally(pClonedCurve, eleIds, ptIds, pts);
        }
        m_origToClonedMap[pCurve] = pClone;

        if (ok)
        {
            m_splitCurveSet.insert(pClonedCurve);
        }
        if (!ok)
        {
            continue;
        }

        std::vector<int> leftEdgeIds;
        std::vector<int> rightEdgeIds;
        int nEle = pClonedCurve->GetEleListCount();
        for (int j = 0; j < nEle; j++)
        {
            auto pEdge = pClonedCurve->GetEleListNode(j);
            MxPoint prePt;

            auto pPolyline = dynamic_cast<ElementPolyline*>(pEdge);
            if (pPolyline)
            {
                int nPt = pPolyline->GetPtListCount();
                prePt = pPolyline->GetPtListNode(nPt - 2);
            }

            auto pArc = dynamic_cast<EleArcPtr>(pEdge);
            if (pArc)
            {
                auto pc = pArc->getCenter();
                auto pe = pArc->getEnd();
                bool ccw = pArc->getCCW();
                prePt = GeoUtility::extendALittle(pe, pc, !pArc->getCCW());
            }

            auto pEllipse = dynamic_cast<ElementEllipse*>(pEdge);
            if (pEllipse)
            {
                int s = pEllipse->getArcCount();
                if (s > 0)
                {
                    QList<ElementBase*> arcs = pEllipse->getArcList();
                    auto pLastEdge = arcs.back();
                    auto pLastArc = dynamic_cast<EleArcPtr>(pLastEdge);
                    if (pLastArc)
                    {
                        prePt = pLastArc->getStart();
                    }
                }
            }

            auto lastPt = pEdge->GetLastPoint();
            for (auto pt : leftInterPts)
            {
                if (!GeoUtility::samePoint(pt, lastPt))
                {
                    continue;
                }

                bool onLeft = GeoUtility::ptOnLineLeft(prePt, leftCutSegPS, leftCutSegPE);

                CutPtInfo info;
                int leftEleId = onLeft ? j : (j + 1) % nEle;
                int rightEleId = onLeft ? (j + 1) % nEle : j;
                setCutPtInfo(info, pt, pPiece, pClonedCurve, pCurve, pEdge, leftEleId, rightEleId);

                leftCutPtInfos.push_back(info);
                leftEdgeIds.push_back(j);
            }

            for (auto pt : rightInterPts)
            {
                if (!GeoUtility::samePoint(pt, lastPt))
                {
                    continue;
                }

                bool onLeft = GeoUtility::ptOnLineLeft(prePt, rightCutSegPS, rightCutSegPE);

                CutPtInfo info;
                int leftEleId = onLeft ? j : (j + 1) % nEle;
                int rightEleId = onLeft ? (j + 1) % nEle : j;
                setCutPtInfo(info, pt, pPiece, pClonedCurve, pCurve, pEdge, leftEleId, rightEleId);

                rightCutPtInfos.push_back(info);
                rightEdgeIds.push_back(j);
            }
        }

        int a = 1;
    }

    return { leftCutPtInfos, rightCutPtInfos };
}

std::pair<std::vector<CutPtInfo>, std::vector<CutPtInfo>> PolygonSegInterImpl::calcSortedCutInfos(
    std::vector<Curve*>& curves, std::map<Curve*, CDraw*>& crvToWrapperMap,
    const MxPoint& leftCutSegPS, const MxPoint& leftCutSegPE,
    const MxPoint& rightCutSegPS, const MxPoint& rightCutSegPE)
{
    std::vector<CutPtInfo> leftCutPtInfos;
    std::vector<CutPtInfo> rightCutPtInfos;

    for (int i = 0; i < curves.size(); i++)
    {
        Curve* pCurve = curves[i];
        if (!pCurve)
        {
            continue;
        }

        std::vector<int> eleIds;
        std::vector<int> ptIds;
        std::vector<MxPoint> pts;
        std::vector<MxPoint> leftInterPts;
        std::vector<MxPoint> rightInterPts;

        int nElements = pCurve->GetEleListCount();
        for (int j = 0; j < nElements; j++)
        {
            auto pEdge = pCurve->GetEleListNode(j);

            // ring cut / over cut edges are not valid, they will be deleted after bridge.
            auto tech = pEdge->getTechType();
            if (TECH_RING_CUT == tech || TECH_OVERCUT == tech)
            {
                continue;
            }

            std::vector<int> ptIds1;
            std::vector<MxPoint> interPts1;
            bool sweepFromLeft1 = false;
            EdgeRel rel = GeoUtility::calcSegEdgeRel(leftCutSegPS, leftCutSegPE, pEdge, interPts1, ptIds1,
                sweepFromLeft1);
            if (rel == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            std::vector<int> ptIds2;
            std::vector<MxPoint> interPts2;
            bool sweepFromLeft2 = false;
            EdgeRel rel2 = GeoUtility::calcSegEdgeRel(rightCutSegPS, rightCutSegPE, pEdge, interPts2, ptIds2,
                sweepFromLeft2);
            if (rel2 == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            if (interPts1.size() != interPts2.size())
            {
                continue;
            }

            for (int m = 0; m < interPts1.size(); m++)
            {
                eleIds.push_back(j);
            }
            ptIds.insert(ptIds.end(), ptIds1.begin(), ptIds1.end());
            pts.insert(pts.end(), interPts1.begin(), interPts1.end());

            for (int m = 0; m < interPts2.size(); m++)
            {
                eleIds.push_back(j);
            }
            ptIds.insert(ptIds.end(), ptIds2.begin(), ptIds2.end());
            pts.insert(pts.end(), interPts2.begin(), interPts2.end());
            leftInterPts.insert(leftInterPts.end(), interPts1.begin(), interPts1.end());
            rightInterPts.insert(rightInterPts.end(), interPts2.begin(), interPts2.end());
        }

        auto pClone = pCurve->Clone();
        auto pClonedCurve = dynamic_cast<Curve*>(pClone);
        bool ok = false;
        if (pClonedCurve)
        {
            ok = GeoUtility::splitClosedCurveInternally(pClonedCurve, eleIds, ptIds, pts);
        }

        m_origToClonedMap[pCurve] = pClone;
        if (ok)
        {
            m_splitCurveSet.insert(pClonedCurve);
        }
        if (!ok)
        {
            continue;
        }

        std::vector<int> leftEdgeIds;
        std::vector<int> rightEdgeIds;
        int nEle = pClonedCurve->GetEleListCount();
        for (int j = 0; j < nEle; j++)
        {
            auto pEdge = pClonedCurve->GetEleListNode(j);
            MxPoint prePt;

            auto pPolyline = dynamic_cast<ElementPolyline*>(pEdge);
            if (pPolyline)
            {
                int nPt = pPolyline->GetPtListCount();
                prePt = pPolyline->GetPtListNode(nPt - 2);
            }

            auto pArc = dynamic_cast<EleArcPtr>(pEdge);
            if (pArc)
            {
                auto pc = pArc->getCenter();
                auto pe = pArc->getEnd();
                bool ccw = pArc->getCCW();
                prePt = GeoUtility::extendALittle(pe, pc, !pArc->getCCW());
            }

            auto pEllipse = dynamic_cast<ElementEllipse*>(pEdge);
            if (pEllipse)
            {
                int s = pEllipse->getArcCount();
                if (s > 0)
                {
                    QList<ElementBase*> arcs = pEllipse->getArcList();
                    auto pLastEdge = arcs.back();
                    auto pLastArc = dynamic_cast<EleArcPtr>(pLastEdge);
                    if (pLastArc)
                    {
                        prePt = pLastArc->getStart();
                    }
                }
            }

            auto lastPt = pEdge->GetLastPoint();
            for (auto pt : leftInterPts)
            {
                if (!GeoUtility::samePoint(pt, lastPt))
                {
                    continue;
                }

                bool onLeft = GeoUtility::ptOnLineLeft(prePt, leftCutSegPS, leftCutSegPE);

                CutPtInfo info;
                int leftEleId = onLeft ? j : (j + 1) % nEle;
                int rightEleId = onLeft ? (j + 1) % nEle : j;
                CDraw* pWrapper = nullptr;
                if (crvToWrapperMap.find(pCurve) != crvToWrapperMap.end())
                {
                    pWrapper = crvToWrapperMap[pCurve];
                }
                setCutPtInfo(info, pt, pWrapper, pClonedCurve, pCurve, pEdge, leftEleId, rightEleId);

                leftCutPtInfos.push_back(info);
                leftEdgeIds.push_back(j);
            }

            for (auto pt : rightInterPts)
            {
                if (!GeoUtility::samePoint(pt, lastPt))
                {
                    continue;
                }

                bool onLeft = GeoUtility::ptOnLineLeft(prePt, rightCutSegPS, rightCutSegPE);

                CutPtInfo info;
                int leftEleId = onLeft ? j : (j + 1) % nEle;
                int rightEleId = onLeft ? (j + 1) % nEle : j;
                CDraw* pWrapper = nullptr;
                if (crvToWrapperMap.find(pCurve) != crvToWrapperMap.end())
                {
                    pWrapper = crvToWrapperMap[pCurve];
                }
                setCutPtInfo(info, pt, pWrapper, pClonedCurve, pCurve, pEdge, leftEleId, rightEleId);

                rightCutPtInfos.push_back(info);
                rightEdgeIds.push_back(j);
            }
        }

        int a = 1;
    }

    return { leftCutPtInfos, rightCutPtInfos };
}

void PolygonSegInterImpl::sortCutInfos(std::vector<CutPtInfo>& cutPtInfos, MxPoint cutSegPS)
{
    auto visitor = [&cutSegPS](CutPtInfo& ci1, CutPtInfo& ci2)
        {
            double dist1 = GeoUtility::ptToPtDist(ci1.interPt, cutSegPS);
            double dist2 = GeoUtility::ptToPtDist(ci2.interPt, cutSegPS);
            return dist1 < dist2;
        };

    std::sort(cutPtInfos.begin(), cutPtInfos.end(), visitor);
}

bool PolygonSegInterImpl::walkCutEdge(CuttingSeg& cuttingSeg, MxPoint& cutSegPS, MxPoint& cutSegPE, bool reverse,
    Curve* pContour)
{
    ElementPolyline* pCutSeg = GeoUtility::makeSeg(cutSegPS, cutSegPE);
    addEdgeToResult(pContour, pCutSeg);

    m_usedCutSegIdSet.insert(cuttingSeg.segId);

    return true;
}

bool PolygonSegInterImpl::walkSplittedEdge(CuttingSeg& cuttingSeg, CuttingSeg& correspondingSeg,
    CuttingSeg& sameLineNextCuttingSeg,
    CutStatus status, MxPoint& endPoint, Curve* pContour)
{
    auto ci11 = cuttingSeg.cutInfo1;
    auto ci12 = cuttingSeg.cutInfo2;
    auto ci21 = correspondingSeg.cutInfo1;
    auto ci22 = correspondingSeg.cutInfo2;

    CutPtInfo cutInfo1;
    CutPtInfo cutInfo2;

    if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
    {
        cutInfo1 = ci11;
        cutInfo2 = ci21;
    }
    else if (CS_SECOND_LINE_AFTER_BRIDGE == status)
    {
        cutInfo1 = ci21;
        cutInfo2 = ci11;
    }
    else if (CS_FIRST_LINE_AFTER_BRIDGE == status)
    {
        cutInfo1 = ci12;
        cutInfo2 = ci22;
    }
    else if (CS_SECOND_LINE_BEFORE_BRIDGE == status)
    {
        cutInfo1 = ci11;
        cutInfo2 = ci12;
    }

    auto cutPS1 = cuttingSeg.cutInfo1.interPt;
    auto cutPE1 = cuttingSeg.cutInfo2.interPt;

    ElementBase* pEle = cutInfo1.pEdge;

    if (ELEMENT_POLYLINE == pEle->getElementType())
    {
        auto pPolyline = dynamic_cast<ElementPolyline*>(pEle);
        if (!pPolyline)
        {
            return false;
        }

        int leftPtId1 = -1;
        int rightPtId1 = -1;
        MxPoint ptOnPoly1;

        int leftPtId2 = -1;
        int rightPtId2 = -1;
        MxPoint ptOnPoly2;

        leftPtId1 = cutInfo1.leftPolylinePtId;
        rightPtId1 = cutInfo1.rightPolylinePtId;
        ptOnPoly1 = cutInfo1.interPt;

        leftPtId2 = cutInfo2.leftPolylinePtId;
        rightPtId2 = cutInfo2.rightPolylinePtId;
        ptOnPoly2 = cutInfo2.interPt;

        bool bNextCutSegOnSameLine = false;
        if (cuttingSeg.localSegId != sameLineNextCuttingSeg.localSegId)
        {
            if (pPolyline == cuttingSeg.cutInfo2.pEdge && cuttingSeg.cutInfo2.pEdge == sameLineNextCuttingSeg.cutInfo1.
                pEdge)
            {
                bNextCutSegOnSameLine = true;

                if (m_walkLeft)
                {
                    leftPtId2 = sameLineNextCuttingSeg.cutInfo1.leftPolylinePtId;
                    rightPtId2 = sameLineNextCuttingSeg.cutInfo1.rightPolylinePtId;
                    ptOnPoly2 = sameLineNextCuttingSeg.cutInfo1.interPt;
                }
                else
                {
                    rightPtId2 = sameLineNextCuttingSeg.cutInfo1.leftPolylinePtId;
                    leftPtId2 = sameLineNextCuttingSeg.cutInfo1.rightPolylinePtId;
                    ptOnPoly2 = sameLineNextCuttingSeg.cutInfo1.interPt;
                }
            }
            else if (pPolyline == cuttingSeg.cutInfo1.pEdge && cuttingSeg.cutInfo1.pEdge == sameLineNextCuttingSeg.
                cutInfo2.pEdge)
            {
                bNextCutSegOnSameLine = true;

                if (m_walkLeft)
                {
                    leftPtId2 = sameLineNextCuttingSeg.cutInfo2.leftPolylinePtId;
                    rightPtId2 = sameLineNextCuttingSeg.cutInfo2.rightPolylinePtId;
                    ptOnPoly2 = sameLineNextCuttingSeg.cutInfo2.interPt;
                }
                else
                {
                    rightPtId2 = sameLineNextCuttingSeg.cutInfo2.leftPolylinePtId;
                    leftPtId2 = sameLineNextCuttingSeg.cutInfo2.rightPolylinePtId;
                    ptOnPoly2 = sameLineNextCuttingSeg.cutInfo2.interPt;
                }
            }
        }

        bool bClosed = GeoUtility::isPolylineClosed(pPolyline);
        if (bClosed)
        {
            // close polygon was cut though
            if (ci11.pEdge == ci12.pEdge && ci21.pEdge == ci22.pEdge && ci11.pEdge == ci21.pEdge)
            {
                if (CS_FIRST_LINE_AFTER_BRIDGE == status)
                {
                    leftPtId2 = ci11.leftPolylinePtId;
                    rightPtId2 = ci11.rightPolylinePtId;
                    ptOnPoly2 = ci11.interPt;
                }

                ElePolyPtr pNewPolyline = BusinessUtility::clonePartOfPolyline(
                    pPolyline, leftPtId1, rightPtId1, ptOnPoly1, leftPtId2, rightPtId2, ptOnPoly2, m_walkLeft);

                freezeElement(pNewPolyline);
                addEdgeToResult(pContour, pNewPolyline);
                m_usedElementSet.insert(pEle);

                endPoint = pNewPolyline->GetLastPoint();
            }
            // positive bridge
            else if (ci11.pEdge != ci12.pEdge && ci21.pEdge != ci22.pEdge && cutInfo1.pEdge == cutInfo2.pEdge &&
                cutInfo1.pEdge == pPolyline)
            {
                ElePolyPtr pNewPolyline = nullptr;
                if (CS_SECOND_LINE_AFTER_BRIDGE == status)
                {
                    pNewPolyline = BusinessUtility::clonePartOfPolyline(pPolyline, leftPtId1, rightPtId1, ptOnPoly1,
                        leftPtId2, rightPtId2, ptOnPoly2, !m_walkLeft);
                }
                else
                {
                    pNewPolyline = BusinessUtility::clonePartOfPolyline(pPolyline, leftPtId1, rightPtId1, ptOnPoly1,
                        leftPtId2, rightPtId2, ptOnPoly2, m_walkLeft);
                }

                freezeElement(pNewPolyline);
                addEdgeToResult(pContour, pNewPolyline);
                m_usedElementSet.insert(pEle);

                endPoint = pNewPolyline->GetLastPoint();

                if (bNextCutSegOnSameLine)
                {
                    setStatus(CS_FIRST_LINE_BEFORE_BRIDGE);
                }
                else
                {
                    if (GeoUtility::samePoint(correspondingSeg.cutInfo2.interPt, endPoint))
                    {
                        setStatus(CS_SECOND_LINE_AFTER_BRIDGE);
                    }
                    else
                    {
                        setStatus(CS_SECOND_LINE_BEFORE_BRIDGE);
                    }
                }
            }
        }
        // open polyline
        else
        {
            // one cut line only intersect this polyline by one pt
            if (ci11.pEdge != ci12.pEdge)
            {
                PartialEleDir dir = PD_NONE;
                MxPoint ptOnPoly = ptOnPoly1;

                if (CS_FIRST_LINE_AFTER_BRIDGE == status)
                {
                    dir = m_walkLeft ? PD_MID_TO_START : PD_MID_TO_END;
                }
                else if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
                {
                    dir = m_walkLeft ? PD_START_TO_MID : PD_END_TO_MID;
                }
                else if (CS_SECOND_LINE_AFTER_BRIDGE == status)
                {
                    if (m_walkLeft)
                    {
                        dir = leftPtId1 < rightPtId1 ? PD_MID_TO_END : PD_MID_TO_START;
                    }
                    else
                    {
                        dir = leftPtId1 > rightPtId1 ? PD_MID_TO_START : PD_MID_TO_END;
                    }

                    if (PD_MID_TO_END)
                    {
                        auto leftPt = pPolyline->GetPtListNode(leftPtId1);
                        auto rightPt = pPolyline->GetPtListNode(rightPtId1);

                        if (leftPtId1 < rightPtId1)
                        {
                            double d1 = GeoUtility::ptToPtDist(ptOnPoly1, rightPt);
                            double d2 = GeoUtility::ptToPtDist(ptOnPoly2, rightPt);
                            ptOnPoly = d1 < d2 ? ptOnPoly1 : ptOnPoly2;
                        }
                        else
                        {
                            double d1 = GeoUtility::ptToPtDist(ptOnPoly1, leftPt);
                            double d2 = GeoUtility::ptToPtDist(ptOnPoly2, leftPt);
                            ptOnPoly = d1 < d2 ? ptOnPoly1 : ptOnPoly2;
                        }
                    }

                    int a = 1;
                }

                ElePolyPtr pNewPolyline = BusinessUtility::clonePartOfOpenPolyline(
                    pPolyline, leftPtId1, rightPtId1, ptOnPoly, dir);

                freezeElement(pNewPolyline);
                addEdgeToResult(pContour, pNewPolyline);
                m_usedElementSet.insert(pEle);

                endPoint = pNewPolyline->GetLastPoint();
            }
            // one cut line only intersect this polyline by two pts
            if (ci11.pEdge == ci12.pEdge)
            {
            }
        }

        return true;
    }
    if (ELEMENT_CIRCLE == pEle->getElementType())
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pEle);
        if (pCircle)
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();
            bool ccw = m_walkLeft;

            bool newCCW = calcCCW(cutPS1, pc, ccw, cutPS1, cutPE1, status);

            MxPoint ps;
            MxPoint pe;

            if (ci11.pCurve != ci12.pCurve)
            {
                if (ci11.pEdge == pCircle)
                {
                    ps = cutPS1;
                }
                else
                {
                    ps = cutPE1;
                }

                auto correspondingCutPS = correspondingSeg.cutInfo1.interPt;
                pe = correspondingCutPS;

                //setCutlineId(correspondingSeg.lineId);
                setStatus(CS_SECOND_LINE_BEFORE_BRIDGE);
            }
            else
            {
                ps = cutPE1;
                pe = cutPS1;
            }

            endPoint = pe;
            MxArcPtr pNewArc = GeoUtility::makeArc(pc, ps, pe, r, newCCW);

            freezeElement(pNewArc);

            addEdgeToResult(pContour, pNewArc);
            m_usedElementSet.insert(pEle);

            return true;
        }
    }
    else if (ELEMENT_ARC == pEle->getElementType())
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        if (pArc)
        {
            auto pc = pArc->getCenter();
            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            int r = pArc->getRadius();
            bool ccw = pArc->getCCW();

            MxPoint interPt;
            MxPoint interPt1;
            MxPoint interPt2;
            if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
            {
                interPt = cuttingSeg.cutInfo1.interPt;
                interPt1 = cuttingSeg.cutInfo1.interPt;
                interPt2 = cuttingSeg.cutInfo2.interPt;
            }
            else if (CS_FIRST_LINE_AFTER_BRIDGE == status)
            {
                interPt = cuttingSeg.cutInfo2.interPt;
                interPt1 = cuttingSeg.cutInfo2.interPt;
                interPt2 = cuttingSeg.cutInfo1.interPt;
            }
            else
            {
                return false;
            }

            // calc ccw
            bool newCCW = calcCCW(interPt, pc, ccw, cutPS1, cutPE1, status);
            MxPoint rotatedPt = rotateALittle(interPt, pc, ccw);
            bool onLeft = GeoUtility::ptOnLineLeft(rotatedPt, cutPS1, cutPE1);

            // calc ps, pe
            MxPoint newPS;
            MxPoint newPE;

            // cut same arc by one pt
            if (ci11.pEdge != ci12.pEdge)
            {
                if (CS_FIRST_LINE_AFTER_BRIDGE == status)
                {
                    if (m_walkLeft)
                    {
                        if (onLeft)
                        {
                            newPS = cutPE1;
                            newPE = pe;
                        }
                        else
                        {
                            newPS = cutPE1;
                            newPE = ps;
                        }
                    }
                    else
                    {
                        if (onLeft)
                        {
                            newPS = cutPE1;
                            newPE = ps;
                        }
                        else
                        {
                            newPS = cutPE1;
                            newPE = pe;
                        }
                    }
                }
                else if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
                {
                    newPE = cutPS1;

                    if (m_walkLeft)
                    {
                        if (onLeft)
                        {
                            newPS = pe;
                        }
                        else
                        {
                            newPS = ps;
                        }
                    }
                    else
                    {
                        if (onLeft)
                        {
                            newPS = ps;
                        }
                        else
                        {
                            newPS = pe;
                        }
                    }
                }
            }
            // cut same arc by two pts
            else
            {
                bool psOnLeft = GeoUtility::ptOnLineLeft(ps, cutPS1, cutPE1);
                bool peOnLeft = GeoUtility::ptOnLineLeft(pe, cutPS1, cutPE1);

                MxPoint rotatedPt2 = rotateALittle(interPt2, pc, ccw);
                bool onLeft2 = GeoUtility::ptOnLineLeft(rotatedPt2, cutPS1, cutPE1);

                if (m_walkLeft)
                {
                    // walk middle arc
                    if (!psOnLeft && !peOnLeft)
                    {
                        newPS = cuttingSeg.cutInfo2.interPt;
                        newPE = cuttingSeg.cutInfo1.interPt;

                        if (onLeft && !onLeft2)
                        {
                            newCCW = !ccw;
                        }
                        else if (!onLeft && onLeft2)
                        {
                            newCCW = ccw;
                        }
                    }
                    else
                    {
                    }
                }

                //if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
                //{
                //    newPS = cuttingSeg.cutInfo1.interPt;
                //    newPE = cuttingSeg.cutInfo2.interPt;
                //}
                //else if (CS_FIRST_LINE_AFTER_BRIDGE == status)
                //{
                //    newPS = cuttingSeg.cutInfo2.interPt;
                //    newPE = cuttingSeg.cutInfo1.interPt;
                //}
            }

            endPoint = newPE;

            MxArcPtr pNewArc = GeoUtility::makeArc(pc, newPS, newPE, r, newCCW);
            freezeElement(pNewArc);

            addEdgeToResult(pContour, pNewArc);
            m_usedElementSet.insert(pEle);

            return true;
        }
    }

    return false;
}

CutStatus PolygonSegInterImpl::walkOriginalEdges(CuttingSeg& cuttingSeg, CutPtInfo& ci, MxPoint& endPoint,
    int& nextSegIndex, bool& atStart, Curve* pContour)
{
    Curve* pCurve = ci.pCurve;
    ElementBase* pElement = ci.pEdge;
    int pieceId = ci.pieceId;
    int curveId = ci.curveId;
    int firstElementId = ci.elementId;
    int firstNextEleId = m_walkLeft ? ci.leftEleId : ci.rightEleId;
    int firstLeftEleId = ci.leftEleId;
    int firstRightEleId = ci.rightEleId;
    int leftPolylinePtId = ci.leftPolylinePtId;
    int rightPolylinePtId = ci.rightPolylinePtId;

    int localSegId = cuttingSeg.localSegId;
    int totalCutSegInLine = cuttingSeg.totalCutSegInLine;

    int nEdge = pCurve->GetEleListCount();

    CuttingSegs& oneSideCuttingSegs = m_walkLeft ? m_leftCuttingSegs : m_rightCuttingSegs;
    CuttingSegs& anotherSideCuttingSegs = m_walkLeft ? m_rightCuttingSegs : m_leftCuttingSegs;

    bool bNextEdgeSplit = false;

    int nextEleId = firstNextEleId;
    int elementId = firstElementId;

    while (!bNextEdgeSplit)
    {
        ElementBase* pEle = pCurve->GetEleListNode(nextEleId);
        if (!pEle)
        {
            return m_status;
        }
        elementId = nextEleId;

        ElementPolyline* pPolyline = nullptr;
        if (GeoUtility::isPolyline(pEle) || GeoUtility::isSeg(pEle))
        {
            pPolyline = dynamic_cast<ElementPolyline*>(pEle);
        }

        if (pPolyline)
        {
            bool bClosed = GeoUtility::isPolylineClosed(pPolyline);

            int nPoints = pPolyline->GetPtListCount();
            int nextPolyEdgePSId = -1;
            int nextPolyEdgePEId = -1;

            auto fp = pPolyline->GetFirstPoint();

            bool ok = GeoUtility::samePoint(fp, m_lastPt);

            if (ok)
            {
                nextPolyEdgePSId = 0;
                nextPolyEdgePEId = 1;
            }
            else
            {
                nextPolyEdgePSId = nPoints - 1;
                nextPolyEdgePEId = nPoints - 2;
            }

            bool checkPolyPtId = false;
            if (nPoints == 2)
            {
                checkPolyPtId = false;
            }

            // quick check
            int nextSegIndexTmp = -1;
            bool bSplit = isSplittedEdge(pieceId, curveId, elementId, nextPolyEdgePSId, nextPolyEdgePEId, checkPolyPtId,
                oneSideCuttingSegs, nextSegIndexTmp, atStart);
            if ((bSplit && pElement != pEle) || (bSplit && totalCutSegInLine == 1))
            {
                nextSegIndex = (localSegId + 1) % totalCutSegInLine;

                CutPtInfo curCI;
                if (nextSegIndex <= localSegId)
                {
                    m_status = CS_FIRST_LINE_BEFORE_BRIDGE;
                    curCI = cuttingSeg.cutInfo1;
                }
                else
                {
                    m_status = CS_FIRST_LINE_AFTER_BRIDGE;
                    curCI = cuttingSeg.cutInfo2;
                }

                break;
            }

            // it is split polyline
            if (bSplit)
            {
                break;
            }
            // not split
            else
            {
                auto fp = pPolyline->GetFirstPoint();
                auto pNewPolyline = pPolyline->Clone();

                if (GeoUtility::samePoint(fp, m_lastPt))
                {
                    nextEleId = (nextEleId + 1) % nEdge;
                }
                else
                {
                    bool ok = GeoUtility::reverseElement(pNewPolyline);
                    nextEleId = (nextEleId - 1 + nEdge) % nEdge;
                }
                endPoint = pNewPolyline->GetLastPoint();

                addEdgeToResult(pContour, pNewPolyline);
                m_usedElementSet.insert(pEle);
            }
        }
        else if (ELEMENT_CIRCLE == pEle->getElementType())
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pEle);
            if (pCircle)
            {
                auto pc = pCircle->getCenter();
                int r = pCircle->getRadius();
                bool ccw = !m_walkLeft;
                MxPoint ps = ci.interPt;
            }

            return m_status;
        }
        else if (ELEMENT_ARC == pEle->getElementType())
        {
            int nextPolyEdgePSId = -1;
            int nextPolyEdgePEId = -1;
            bool checkPolyPtId = false;
            if (isSplittedEdge(pieceId, curveId, elementId, nextPolyEdgePSId, nextPolyEdgePEId, checkPolyPtId,
                oneSideCuttingSegs, nextSegIndex, atStart))
            {
                m_status = atStart ? CS_FIRST_LINE_BEFORE_BRIDGE : CS_FIRST_LINE_AFTER_BRIDGE;
                return m_status;
            }

            if (isSplittedEdge(pieceId, curveId, elementId, nextPolyEdgePSId, nextPolyEdgePEId, checkPolyPtId,
                anotherSideCuttingSegs, nextSegIndex, atStart))
            {
                m_status = atStart ? CS_SECOND_LINE_BEFORE_BRIDGE : CS_SECOND_LINE_AFTER_BRIDGE;
                return m_status;
            }

            auto pArc = dynamic_cast<EleArcPtr>(pEle);
            if (pArc)
            {
                auto pNewEle = pArc->Clone();
                auto pNewArc = pNewEle;

                if (pNewArc)
                {
                    auto ps = pArc->getStart();

                    if (!GeoUtility::samePoint(ps, endPoint))
                    {
                        pNewArc = GeoUtility::reverseArc(pNewArc);
                        nextEleId = (nextEleId - 1 + nEdge) % nEdge;
                    }
                    else
                    {
                        nextEleId = (nextEleId + 1) % nEdge;
                    }

                    freezeElement(pNewArc);

                    addEdgeToResult(pContour, pNewArc);
                    m_usedElementSet.insert(pEle);
                    endPoint = pNewArc->getEnd();
                }
            }
        }
    }

    endPoint = pContour->GetLastPoint();

    return m_status;
}

void PolygonSegInterImpl::addEdgeToResult(Curve* pContour, ElementBase* pEle)
{
    if (!pContour || !pEle)
    {
        return;
    }

    pContour->append(pEle);
    m_lastPt = pEle->GetLastPoint();

    //if (m_usedPointSet.find(m_lastPt) == m_usedPointSet.end())
    //{
    //    m_usedPointSet.insert(m_lastPt);
    //}
}

void PolygonSegInterImpl::makeCutInfoPairs(std::vector<CutPtInfo>& cutPtInfos,
    std::vector<std::pair<int, int>>& ciPairs)
{
    if (cutPtInfos.size() < 2)
    {
        return;
    }

    //Curve* pOutContour;
    //if (!GeoUtility::getPieceOutContour(cutPtInfos[0].pPiece, &pOutContour))
    //{
    //    return;
    //}

    auto& p1 = cutPtInfos[0].interPt;
    auto& p2 = cutPtInfos[1].interPt;
    MxPoint midPt{ (p1.x() + p2.x()) / 2, (p1.y() + p2.y()) / 2 };

    for (int i = 0; i < cutPtInfos.size() - 1; i += 2)
    {
        auto& ci1 = cutPtInfos[i];
        auto& ci2 = cutPtInfos[i + 1];

        auto p = std::make_pair(i, i + 1);
        ciPairs.push_back(p);
    }
}

void PolygonSegInterImpl::makeCutSegs(std::vector<CutPtInfo>& cutPtInfos, int lineId, CuttingSegs& cuttingSegs)
{
    std::vector<std::pair<int, int>> ciPairs;
    makeCutInfoPairs(cutPtInfos, ciPairs);

    int count = static_cast<int>(ciPairs.size());

    for (int i = 0; i < count; i++)
    {
        auto& ciPair = ciPairs[i];

        int idx1 = ciPair.first;
        int idx2 = ciPair.second;

        CuttingSeg cuttingSeg;
        cuttingSeg.cutInfo1 = cutPtInfos[idx1];
        cuttingSeg.cutInfo2 = cutPtInfos[idx2];
        cuttingSeg.walked = false;
        cuttingSeg.lineId = lineId;
        cuttingSeg.localSegId = i;
        cuttingSeg.segId = m_nCutSeg;
        cuttingSeg.totalCutSegInLine = count;

        cuttingSegs.push_back(cuttingSeg);

        m_nCutSeg++;
    }
}

bool PolygonSegInterImpl::isSplittedEdge(int pieceId, int curveId, int elementId, int leftPolylinePtId,
    int rightPolylinePtId,
    bool checkPolyPtId, CuttingSegs& oneSideCuttingSegs, int& nextSegIndex,
    bool& atStart)
{
    for (int i = 0; i < oneSideCuttingSegs.size(); i++)
    {
        auto& cuttingSeg = oneSideCuttingSegs[i];

        if (isSameCutPtInfo(pieceId, curveId, elementId, leftPolylinePtId, rightPolylinePtId, cuttingSeg.cutInfo1,
            checkPolyPtId))
        {
            nextSegIndex = i;
            atStart = true;
            return true;
        }

        if (isSameCutPtInfo(pieceId, curveId, elementId, leftPolylinePtId, rightPolylinePtId, cuttingSeg.cutInfo2,
            checkPolyPtId))
        {
            nextSegIndex = i;
            atStart = false;
            return true;
        }
    }

    return false;
}

bool PolygonSegInterImpl::isSplitPtOnCurCutLine(ElementPolyline* pPolyline, int leftPolylinePtId, int rightPolylinePtId,
    CuttingSegs& oneSideCuttingSegs, CuttingSegs& anotherSideCuttingSegs,
    int nextSegIndex, bool atStart)
{
    auto start = pPolyline->GetPtListNode(leftPolylinePtId);
    auto& cutSeg1 = oneSideCuttingSegs[nextSegIndex];
    auto& cutSeg2 = anotherSideCuttingSegs[nextSegIndex];
    auto p1 = atStart ? cutSeg1.cutInfo1.interPt : cutSeg1.cutInfo2.interPt;
    auto p2 = atStart ? cutSeg2.cutInfo1.interPt : cutSeg2.cutInfo2.interPt;

    return GeoUtility::isNearer(start, p1, p2);
}

bool PolygonSegInterImpl::isSameCutPtInfo(int pieceId, int curveId, int elementId, int leftPolylinePtId,
    int rightPolylinePtId, CutPtInfo& cutPtInfo, bool checkPolyPtId)
{
    if (cutPtInfo.pieceId != pieceId)
    {
        return false;
    }

    if (cutPtInfo.curveId != curveId || cutPtInfo.elementId != elementId)
        //if (cutPtInfo.curveId != curveId)
    {
        return false;
    }

    if (checkPolyPtId)
    {
        if (cutPtInfo.leftPolylinePtId == leftPolylinePtId && cutPtInfo.rightPolylinePtId == rightPolylinePtId)
        {
            return true;
        }

        if (cutPtInfo.leftPolylinePtId == rightPolylinePtId && cutPtInfo.rightPolylinePtId == leftPolylinePtId)
        {
            return true;
        }
    }
    else
    {
        return true;
    }

    return false;
}

void PolygonSegInterImpl::addUsedCurve(Curve* ptr)
{
    m_usedCurveSet.insert(ptr);
}

void PolygonSegInterImpl::addUsedElement(EleBasePtr ptr)
{
    m_usedElementSet.insert(ptr);
}

std::set<EleBasePtr> PolygonSegInterImpl::getUsedElements()
{
    return m_usedElementSet;
}

void PolygonSegInterImpl::addUsedInfo(UsedDrawInfo info)
{
    bool bRecorded = false;
    for(auto& localInfo:m_usedDrawInfos)
    {
        if (localInfo.pCurve == info.pCurve && localInfo.pDraw == info.pDraw &&
            localInfo.pEdge == info.pEdge && localInfo.pOrigCurve == info.pOrigCurve)
        {
            bRecorded = true;
            break;
        }
    }

    if (!bRecorded)
    {
        m_usedDrawInfos.push_back(info);
    }
}

std::vector<UsedDrawInfo> PolygonSegInterImpl::getUsedInfos()
{
    return m_usedDrawInfos;
}

void PolygonSegInterImpl::setCuttingSegs(CuttingSegs& leftCuttingSegs, CuttingSegs& rightCuttingSegs)
{
    m_leftCuttingSegs = leftCuttingSegs;
    m_rightCuttingSegs = rightCuttingSegs;
}

void PolygonSegInterImpl::setWalkDirection(bool walkLeft)
{
    m_walkLeft = walkLeft;
}

bool PolygonSegInterImpl::isCuttingSegUsed(CuttingSeg& cuttingSeg)
{
    return m_usedCutSegIdSet.find(cuttingSeg.segId) != m_usedCutSegIdSet.end();
}

int PolygonSegInterImpl::getCutlineId()
{
    return m_nCutLineId;
}

void PolygonSegInterImpl::setCutlineId(int id)
{
    m_nCutLineId = id;
}

CutStatus PolygonSegInterImpl::getStatus()
{
    return m_status;
}

void PolygonSegInterImpl::setStatus(CutStatus status)
{
    m_status = status;
}

bool PolygonSegInterImpl::calcCCW(MxPoint interPt, MxPoint pc, bool ccw, MxPoint cutPS, MxPoint cutPE, CutStatus status)
{
    bool newCCW = false;
    MxPoint rotatedPt = rotateALittle(interPt, pc, ccw);
    bool onLeft = GeoUtility::ptOnLineLeft(rotatedPt, cutPS, cutPE);

    if (CS_FIRST_LINE_BEFORE_BRIDGE == status)
    {
        if (m_walkLeft)
        {
            newCCW = !onLeft ? ccw : !ccw;
        }
        else
        {
            newCCW = onLeft ? ccw : !ccw;
        }
    }
    else if (CS_FIRST_LINE_AFTER_BRIDGE == status)
    {
        if (m_walkLeft)
        {
            newCCW = onLeft ? ccw : !ccw;
        }
        else
        {
            newCCW = !onLeft ? ccw : !ccw;
        }
    }

    return newCCW;
}

std::set<Curve*> PolygonSegInterImpl::getSplitCurves()
{
    return m_splitCurveSet;
}

std::map<CDraw*, CDraw*> PolygonSegInterImpl::getOrigToClonedMap()
{
    return m_origToClonedMap;
}

std::set<Curve*> PolygonSegInterImpl::getUsedCurves()
{
    return m_usedCurveSet;
}

void PolygonSegInterImpl::addUsedDrawing(CDraw* pDraw)
{
    m_usedDrawingSet.insert(pDraw);
}

std::set<CDraw*> PolygonSegInterImpl::getUsedDrawings()
{
    return m_usedDrawingSet;
}