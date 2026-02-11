#include "RingCutAlgo.h"

#include "DataBasic/BaseGeoUtil.h"
#include "ContourHierarchy.h"
#include "BusinessUtility.h"
#include "enhanced_logging.h"

enum RingCutType
{
    RC_NONE,
    // when CP_POSITIVE, only ring cut outter corner;
    // when CP_NEGATIVE, only ring cut inner corner.
    RC_AUTO,
    RC_OUT,
    RC_IN,
    RC_IN_OUT
};

enum CutPolarity
{
    CP_UNKNOWN,
    CP_POSITIVE,
    CP_NEGATIVE
};

static auto getNegPosCut(Curve* pCurve)
{
    auto mask0 = 0b00000001; // 启用位掩码
    auto mask1 = 0b00000010; // 数值位掩码

    unsigned char cLeaderLineDir = pCurve->getFiberLaserTech().m_cLeaderLineDir;
    char enableBit = cLeaderLineDir & mask0;
    char valueBit = cLeaderLineDir & mask1;
    // 是否启动阴阳切
    bool bEnableNegPosCut = (enableBit == 1);
    bool bNegtiveCut = (0 == valueBit);

    std::pair<bool, bool> p{ bEnableNegPosCut, bNegtiveCut };

    return p;
}

class RingCutAlgo
{
public:
    bool ringCut(QList<CDraw*>& shapes);

    template <typename Container>
    bool clearRingCut(Container& shapes);

    bool getOfflight() { return m_bOfflight; }
    void setOfflight(bool offlight) { m_bOfflight = offlight; }

    RingCutType getRingCutType() { return m_eRingCutType; }
    void setRingCutType(RingCutType eRingCutType) { m_eRingCutType = eRingCutType; }

    double getMaxAngle() { return m_dMaxAngle; }
    void setMaxAngle(double dRingCutMaxAngle) { m_dMaxAngle = dRingCutMaxAngle; }

    double getMinEdgeLen() { return m_dMinEdgeLen; }
    void setMinEdgeLen(double dMinEdgeLen) { m_dMinEdgeLen = dMinEdgeLen; }

    double getExtLen() { return m_dExtLen; }
    void setExtLen(double dExtLen) { m_dExtLen = dExtLen; }

    std::vector<std::set<Curve*>> getLayers() { return m_layers; }
    void setLayers(std::vector<std::set<Curve*>>& layers) { m_layers = layers; }

private:
    void makeRingBetweenEdges(Curve* pCurve, bool bClosed, CutPolarity polarity);
    void makeRingInPolyline(Curve* pCurve, bool bClosed, CutPolarity polarity);

    std::vector<MxArcPtr> makeRingBetweenEdges(Curve* pCurve, ElementBase* pEdge1, ElementBase* pEdge2,
        CutPolarity polarity);
    std::vector<ElementBase*> makeRingInPolyline(Curve* pCurve, ElePolyPtr pPolyline, CutPolarity polarity);

    CutPolarity getCutPolarity(Curve* pCurve);
    bool isValidAngleByInOutPolarityAndType(PointToShapeRel rel, CutPolarity polarity, RingCutType eRingCutType);

    void markRingCutEdges(std::vector<MxArcPtr>& arcs, int nLayer);

    bool isValidEdgePair(ElementBase* pEdge1, ElementBase* pEdge2);

    //环切不开光
    bool m_bOfflight = false;
    //环切模式
    RingCutType m_eRingCutType;
    //环切最大夹角 (弧度）
    double m_dMaxAngle = 0;
    //环切最短边长
    double m_dMinEdgeLen = 0;
    //环切外引长度
    double m_dExtLen = 0;

    std::vector<std::set<Curve*>> m_layers;
};

bool RingCutAlgo::ringCut(QList<CDraw*>& shapes)
{
    if (shapes.isEmpty()) {
        LOG_WARNING("shapes is empty in ringCut");
        return false;
    }
    
    for (auto pShape : shapes)
    {
        if (!pShape) {
            LOG_WARNING("pShape is null in ringCut");
            continue;
        }
        DCurves curves = GeoUtility::explode(pShape);

        for (auto pCurve : curves)
        {
            int s = pCurve->GetEleListCount();
            unsigned char ret = 0;
            //设置启用环切
            ret = 0x08;
            pCurve->setCharValue("m_cBitRingFunc", ret, 1); //或运算
            //设置环切线是否开光
            if (m_bOfflight)
            {
                ret = 0x04;
                pCurve->setCharValue("m_cBitRingFunc", ret, 1); //或运算
            }
            else
            {
                ret = 0xfb; //环切不开光
                pCurve->setCharValue("m_cBitRingFunc", ret, 2); //与运算
            }

            //设置环切模式
            ret = 0xfc; //1111 1100
            pCurve->setCharValue("m_cBitRingFunc", ret, 2); //与运算
            if (m_eRingCutType == RC_AUTO)
            {
                //根据内外模自动判断
                ret = 0xfc; //1111 1100
                pCurve->setCharValue("m_cBitRingFunc", ret, 2); //与运算
            }
            else if (m_eRingCutType == RC_OUT)
            {
                //环切轮廓外边
                ret = 0x01; //0000 0001
                pCurve->setCharValue("m_cBitRingFunc", ret, 1); //或运算
            }
            else if (m_eRingCutType == RC_IN)
            {
                //环切轮廓内边
                ret = 0x02; //0000 0010
                pCurve->setCharValue("m_cBitRingFunc", ret, 1); //或运算
            }
            else if (m_eRingCutType == RC_IN_OUT)
            {
                //环切轮廓内边和外边
                ret = 0x03; //0000 0011
                pCurve->setCharValue("m_cBitRingFunc", ret, 1); //或运算
            }
            pCurve->setFloatValue("m_fMinSideLen", m_dMinEdgeLen / DATA_UNIT, 0);
            pCurve->setFloatValue("m_fLeadLen", m_dExtLen / DATA_UNIT, 0);
            pCurve->setFloatValue("m_fMaxAngle", m_dMaxAngle * 180 / M_PI, 0);

            bool bClosed = GeoUtility::isClosedCurve(pCurve);
            CutPolarity polarity = CP_UNKNOWN;
            if (bClosed)
            {
                if (GeoUtility::isCircle(pCurve))
                {
                    continue;
                }

                if (RC_AUTO == m_eRingCutType)
                {
                    if (BusinessUtility::isPostiveLead(pCurve))
                    {
                        polarity = CP_POSITIVE;
                    }
                    else
                    {
                        polarity = CP_NEGATIVE;
                    }
                }
            }

            makeRingBetweenEdges(pCurve, bClosed, polarity);
            makeRingInPolyline(pCurve, bClosed, polarity);
        }
    }

    return true;
}

template <typename Container>
bool RingCutAlgo::clearRingCut(Container& shapes)
{
    for (auto pShape : shapes)
    {
        DCurves curves = GeoUtility::explode(pShape);

        for (auto pCurve : curves)
        {
            if (!pCurve) { continue; }
            pCurve->setCharValue("m_cBitRingFunc", 0, 0);

            auto compEles = pCurve->getCompensateList();

            QList<ElementBase*> withElementList;
            if (compEles.size() > 0)
            {
                withElementList = collectRingEdges(compEles);

                if (withElementList.size() > 0)
                {
                    for (auto pEle : withElementList)
                    {
                        compEles.removeOne(pEle);
                        delete pEle;
                        pEle = nullptr;
                    }

                    pCurve->setCompensateList(compEles);
                }
            }
            else
            {
                auto eles = pCurve->GetEleList();
                withElementList = collectRingEdges(eles);

                for (auto pEle : withElementList)
                {
                    pCurve->RemoveOneEleList(pEle);
                    delete pEle;
                    pEle = nullptr;
                }
            }
        }
    }

    return true;
}

void RingCutAlgo::makeRingBetweenEdges(Curve* pCurve, bool bClosed, CutPolarity polarity)
{
    auto compEles = pCurve->getCompensateList();

    int s = 0;
    bool bHasComp = false;
    if (compEles.size() > 0)
    {
        s = compEles.size();

        bHasComp = true;
    }
    else
    {
        s = pCurve->GetEleListCount();
    }

    if (s == 1)
    {
        return;
    }

    QList<ElementBase*> elementList;

    auto eles = pCurve->GetEleList();

    int end = bClosed ? s : s - 1;
    for (int i = 0; i < end; i++)
    {
        auto pEle1 = bHasComp ? compEles.at(i) : eles.at(i);

        // don't ringcut the start point of the curve
        int id2 = (i + 1) % s;
        if (id2 == 0)
        {
            elementList.append(pEle1);
            continue;
        }

        auto pEle2 = bHasComp ? compEles.at(id2) : eles.at(id2);

        if (!isValidEdgePair(pEle1, pEle2))
        {
            elementList.append(pEle1);
            continue;
        }

        std::vector<MxArcPtr> arcs = makeRingBetweenEdges(pCurve, pEle1, pEle2, polarity);

        elementList.append(pEle1);
        for (auto pArc : arcs)
        {
            elementList.append(pArc);
        }

        if (i == end - 1 && !bClosed)
        {
            elementList.append(pEle2);
        }
    }

    if (bHasComp)
    {
        pCurve->setCompensateList(elementList);
    }
    else
    {
        pCurve->SetEleList(elementList);
    }
}

void RingCutAlgo::makeRingInPolyline(Curve* pCurve, bool bClosed, CutPolarity polarity)
{
    auto compEles = pCurve->getCompensateList();

    int s = 0;
    bool bHasComp = false;
    if (compEles.size() > 0)
    {
        s = compEles.size();

        bHasComp = true;
    }
    else
    {
        s = pCurve->GetEleListCount();
    }

    QList<ElementBase*> elementList;
    std::vector<ElementBase*> toDeleteDlementList;

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < s; i++)
    {
        auto pEle = bHasComp ? compEles.at(i) : eles.at(i);

        if (!pEle)
        {
            continue;
        }

        if (pEle->getElementType() != ELEMENT_POLYLINE)
        {
            elementList.push_back(pEle);
            continue;
        }

        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
        if (!pPolyline)
        {
            elementList.push_back(pEle);
            continue;
        }

        std::vector<ElementBase*> edges = makeRingInPolyline(pCurve, pPolyline, polarity);

        if (edges.size() > 1)
        {
            for (auto edge : edges)
            {
                elementList.push_back(edge);
            }

            toDeleteDlementList.push_back(pPolyline);
        }
        else
        {
            elementList.push_back(pPolyline);
        }
    }

    if (bHasComp)
    {
        for (auto ele : elementList)
        {
            auto tech = ele->getTechType();
            if (TECH_NONE == tech)
            {
                ele->setTechType(TECH_COMPENSATE);
            }
        }

        pCurve->setCompensateList(elementList);
    }
    else
    {
        pCurve->SetEleList(elementList);
    }
}

std::vector<MxArcPtr> RingCutAlgo::makeRingBetweenEdges(Curve* pCurve, ElementBase* pEdge1, ElementBase* pEdge2,
    CutPolarity polarity)
{
    // successive cocentric arcs: not necessary to ring cut
    std::vector<EleBasePtr> edges{ pEdge1, pEdge2 };
    if (GeoUtility::isCocentricSuccessiveArcs(edges))
    {
        return {};
    }

    // calc direction 1
    std::optional<MxPoint> maybeDir1 = GeoUtility::getEdgeEndDir(pEdge1);
    if (!maybeDir1.has_value())
    {
        return {};
    }
    auto dir1 = maybeDir1.value();

    // calc direction 2
    std::optional<MxPoint> maybeDir2 = GeoUtility::getEdgeStartDir(pEdge2);
    if (!maybeDir2.has_value())
    {
        return {};
    }
    auto dir2 = maybeDir2.value();

    MxPoint p2 = pEdge1->GetLastPoint();

    // make the angle
    MxPoint p1{ p2.x() - dir1.x(), p2.y() - dir1.y() };
    MxPoint p3{ p2.x() + dir2.x(), p2.y() + dir2.y() };

    // check whether to handle this corner by polarity and in/out.
    PointToShapeRel rel = POINT_SHAPE_REL_UNKNOWN;
    if (RC_IN_OUT != m_eRingCutType)
    {
        int extLen = 100;
        //MxPoint extPt = GeoUtility::extendPt(p2, dir1, extLen);
        MxPoint checkPt;
        GeoUtility::extendApex(p1, p2, p3, checkPt, extLen);

        rel = GeoUtility::calcPointShapeRel(checkPt, pCurve);

        if (!isValidAngleByInOutPolarityAndType(rel, polarity, m_eRingCutType))
        {
            return {};
        }
    }

    // check whether it is valid angle
    double len1 = GeoUtility::calcEdgeLastPartLen(pEdge1);
    if (len1 < m_dMinEdgeLen)
    {
        return {};
    }
    double len2 = GeoUtility::calcEdgeFirstPartLen(pEdge2);
    if (len2 < m_dMinEdgeLen)
    {
        return {};
    }

    bool onLeft = GeoUtility::ptOnLineLeft(p3, p2, p1);
    bool ccw = onLeft;
    MxPoint reversedDir1{ -dir1.x(), -dir1.y() };
    double sweep = GeoUtility::calcSweepAngle(reversedDir1, dir2, ccw);
    if (abs(sweep) > m_dMaxAngle)
    {
        return {};
    }

    // make ringcut teardrop
    int length = m_dExtLen;
    std::vector<MxArcPtr> arcs;

    bool ok = BusinessUtility::makeTeardrop(p1, p2, p3, length, arcs);
    int nLayer = pEdge1->getLayer();
    markRingCutEdges(arcs, nLayer);

    return arcs;
}

std::vector<ElementBase*> RingCutAlgo::makeRingInPolyline(Curve* pCurve, ElePolyPtr pPolyline, CutPolarity polarity)
{
    int s = pPolyline->GetPtListCount();
    if (s < 3)
    {
        return {};
    }

    bool bClosed = GeoUtility::isPolylineClosed(pPolyline);
    // don't ringcut the start point of the curve
    bool bCutStartPoint = !bClosed;

    std::vector<int> ringPositionVec;
    std::vector<std::vector<MxArcPtr>> arcsVec;

    int nLayer = pPolyline->getLayer();
    int end = bClosed ? s - 1 : s - 3;
    for (int i = 0; i <= end; i++)
    {
        int id2 = (i + 1 + s) % s;
        int id3 = (i + 2 + s) % s;
        if (bClosed && id2 == s - 1)
        {
            id3 = 1;
        }

        MxPoint p1 = pPolyline->GetPtListNode(i);
        MxPoint p2 = pPolyline->GetPtListNode(id2);
        MxPoint p3 = pPolyline->GetPtListNode(id3);

        // don't cut the first point
        if (bClosed && !bCutStartPoint && (id2 == s - 1 || id2 == 0))
        {
            continue;
        }

        int length = m_dExtLen;

        // check whether it is valid angle by length
        double len1 = GeoUtility::ptToPtDist(p1, p2);
        if (len1 < m_dMinEdgeLen)
        {
            continue;
        }
        double len2 = GeoUtility::ptToPtDist(p2, p3);
        if (len2 < m_dMinEdgeLen)
        {
            continue;
        }

        // check whether to handle this corner by polarity and in/out.
        PointToShapeRel rel = POINT_SHAPE_REL_UNKNOWN;
        if (RC_IN_OUT != m_eRingCutType)
        {
            MxPoint checkPt;
            int extLen = 100;
            GeoUtility::extendApex(p1, p2, p3, checkPt, extLen);

            rel = GeoUtility::calcPointShapeRel(checkPt, pCurve);

            if (!isValidAngleByInOutPolarityAndType(rel, polarity, m_eRingCutType))
            {
                continue;
            }
        }

        // check whether to handle this corner by angle
        bool onLeft = GeoUtility::ptOnLineLeft(p3, p2, p1);
        bool ccw = onLeft;
        double sweep = GeoUtility::calcSweepAngle(p1, p3, p2, ccw);
        if (abs(sweep) > m_dMaxAngle)
        {
            continue;
        }

        // make ringcut teardrop
        std::vector<MxArcPtr> arcs;
        bool ok = BusinessUtility::makeTeardrop(p1, p2, p3, length, arcs);
        markRingCutEdges(arcs, nLayer);

        ringPositionVec.push_back(id2);
        arcsVec.push_back(arcs);
    }

    auto leadInEles = pPolyline->getLeadInElements();
    auto leadOutEles = pPolyline->getLeadOutElements();

    // split polyline by ring cut edges
    std::vector<ElementBase*> results;
    for (int i = 0; i < ringPositionVec.size(); i++)
    {
        int start = ((i == 0) ? 0 : ringPositionVec[i - 1]);

        auto pNewPolyline = new ElementPolyline();
        pNewPolyline->setLayer(nLayer);

        int end = ringPositionVec[i];
        for (int j = start; j <= end; j++)
        {
            MxPoint pt = pPolyline->GetPtListNode(j);
            pNewPolyline->AddPoint(pt);
        }

        results.push_back(pNewPolyline);
        results.insert(results.end(), arcsVec[i].begin(), arcsVec[i].end());
    }

    //if (!bClosed && ringPositionVec.size() > 0)
    if (ringPositionVec.size() > 0)
    {
        int start = ringPositionVec[ringPositionVec.size() - 1];
        int end = s - 1;
        if (end > start)
        {
            auto pNewPolyline = new ElementPolyline();
            pNewPolyline->setLayer(nLayer);

            for (int j = start; j <= end; j++)
            {
                MxPoint pt = pPolyline->GetPtListNode(j);
                pNewPolyline->AddPoint(pt);
            }
            results.push_back(pNewPolyline);
        }
    }

    if (results.size() > 0)
    {
        auto newLeadIns = BusinessUtility::cloneElements(leadInEles);
        auto newLeadOuts = BusinessUtility::cloneElements(leadOutEles);

        results.front()->setLeadInElements(newLeadIns);
        results.back()->setLeadOutElements(newLeadOuts);
    }

    return results;
}

CutPolarity RingCutAlgo::getCutPolarity(Curve* pCurve)
{
    for (int i = 0; i < m_layers.size(); i++)
    {
        auto& shapeSet = m_layers[i];

        auto iter = shapeSet.find(pCurve);
        if (iter != shapeSet.end())
        {
            return i % 2 == 0 ? CP_POSITIVE : CP_NEGATIVE;
        }
    }

    return CP_UNKNOWN;
}

bool RingCutAlgo::isValidAngleByInOutPolarityAndType(PointToShapeRel rel, CutPolarity polarity,
    RingCutType eRingCutType)
{
    if (RC_IN_OUT == eRingCutType)
    {
        return true;
    }

    if (POINT_SHAPE_REL_UNKNOWN == rel)
    {
        return false;
    }

    if (RC_AUTO == eRingCutType)
    {
        if ((CP_POSITIVE == polarity && POINT_SHAPE_REL_IN == rel) || (CP_NEGATIVE == polarity && POINT_SHAPE_REL_OUT ==
            rel))
        {
            return false;
        }
    }
    else if (RC_OUT == m_eRingCutType)
    {
        if (POINT_SHAPE_REL_IN == rel)
        {
            return false;
        }
    }
    else if (RC_IN == m_eRingCutType)
    {
        if (POINT_SHAPE_REL_OUT == rel)
        {
            return false;
        }
    }

    return true;
}

// set ring cut edges as offlight, TECH_RING_CUT
void RingCutAlgo::markRingCutEdges(std::vector<MxArcPtr>& arcs, int nLayer)
{
    for (auto arc : arcs)
    {
        if (arc)
        {
            if (m_bOfflight)
            {
                arc->m_cLaserOpen = 0;
            }
            arc->setTechType(TECH_RING_CUT);
            arc->setLayer(nLayer);
        }
    }
}

bool RingCutAlgo::isValidEdgePair(ElementBase* pEdge1, ElementBase* pEdge2)
{
    if (TECH_UNDERCUT == pEdge1->getTechType() || TECH_UNDERCUT == pEdge2->getTechType())
    {
        return false;
    }

    return true;
}

bool ringCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, RingCutParam parameter)
{
    RingCutAlgo algo;

    algo.setOfflight(parameter.nRingCutCloseLight == 1);

    RingCutType eRingCutType = RC_IN_OUT;
    if (0 == parameter.nRingCutTypeIndex)
    {
        eRingCutType = RC_AUTO;
    }
    else if (1 == parameter.nRingCutTypeIndex)
    {
        eRingCutType = RC_OUT;
    }
    else if (2 == parameter.nRingCutTypeIndex)
    {
        eRingCutType = RC_IN;
    }
    else
    {
        eRingCutType = RC_IN_OUT;
    }
    algo.setRingCutType(eRingCutType);

    algo.setMaxAngle(parameter.dRingCutMaxAngle / 180 * M_PI);
    algo.setMinEdgeLen(parameter.dRingCutMinSide * DATA_UNIT);
    algo.setExtLen(parameter.dRingCutLength * DATA_UNIT);

    ContourHierarchy contourHierarchy;
    contourHierarchy.sort(allShapes);
    std::vector<std::set<Curve*>> layers = contourHierarchy.getLayers();
    algo.setLayers(layers);

    return algo.ringCut(selectedShapes);
}

QList<ElementBase*> collectRingEdges(QList<ElementBase*>& elementList)
{
    QList<ElementBase*> withElementList;
    int nEle = elementList.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = elementList.at(i);
        if (!pEle) { continue; }

        if (pEle->getElementType() == ELEMENT_ARC && pEle->getTechType() == TECH_RING_CUT)
        {
            withElementList.append(pEle);
        }
    }

    return withElementList;
}

bool clearRingCut(QList<CDraw*>& shapes)
{
    RingCutAlgo algo;
    return algo.clearRingCut(shapes);
}

bool DATA_ALGORITHM_EXPORT clearRingCut(std::vector<CDraw*>& shapes)
{
    RingCutAlgo algo;
    return algo.clearRingCut(shapes);
}