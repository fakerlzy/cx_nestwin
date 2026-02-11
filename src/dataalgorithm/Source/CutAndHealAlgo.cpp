#include "CutAndHealAlgo.h"

#include <optional>

#include "ContourHierarchy.h"
#include "DataBasic/BaseGeoUtil.h"
#include "BusinessUtility.h"
#include "enhanced_logging.h"

// 名称：缺口,封口
// 生效：Select时生效
//
// 原则：
// 1. only work for closed curve.
// 2. work flow : overcut -> seal, undercut -> seal, overcut -> undercut, undercut -> overcut

int countUnderCut(Curve* pCurve)
{
    if (!pCurve) {
        LOG_WARNING("pCurve is null in countUnderCut");
        return 0;
    }
    
    auto compEles = pCurve->getCompensateList();

    int nLen = 0;
    bool bHasComp = false;
    QList<ElementBase*> eles;

    if (compEles.size() > 0)
    {
        nLen = compEles.size();

        eles = pCurve->getCompensateList();
        bHasComp = true;
    }
    else
    {
        nLen = pCurve->GetEleListCount();
        eles = pCurve->GetEleList();
    }

    int nUnderCut = 0;

    for (int i = 0; i < nLen; i++)
    {
        auto ele = eles.at(i);

        if (ele->getTechType() == TECH_UNDERCUT)
        {
            nUnderCut++;
        }
    }

    return nUnderCut;
}

void clearUnderCut(Curve* pCurve)
{
    if (!pCurve) {
        LOG_WARNING("pCurve is null in clearUnderCut");
        return;
    }
    
    auto compEles = pCurve->getCompensateList();

    int nLen = 0;
    bool bHasComp = false;
    QList<ElementBase*> eles;

    if (compEles.size() > 0)
    {
        nLen = compEles.size();

        eles = pCurve->getCompensateList();
        bHasComp = true;
    }
    else
    {
        nLen = pCurve->GetEleListCount();
        eles = pCurve->GetEleList();
    }

    for (int i = 0; i < nLen; i++)
    {
        auto ele = eles.at(i);

        if (ele->getTechType() == TECH_UNDERCUT)
        {
            ele->setTechType(TECH_NONE);
        }
    }

    return;
}

CutHealContourType intToContourType(int type)
{
    if (0 == type)
    {
        return CHC_ALL;
    }

    if (1 == type)
    {
        return CHC_OUT;
    }

    if (2 == type)
    {
        return CHC_IN;
    }

    return CHC_NONE;
}

bool sealEllipse(Curve* pCurve)
{
    int nEle = pCurve->GetEleListCount();
    if (!pCurve || nEle == 0)
    {
        return false;
    }

    if (nEle == 1 && pCurve->GetEleListNode(0)->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pElement = pCurve->GetEleListNode(0);
        EleEllipsePtr pEllipse = dynamic_cast<EleEllipsePtr>(pElement);

        if (pEllipse)
        {
            int s = (int)pEllipse->getArcCount();
            QList<ElementBase*> arcs = pEllipse->getArcList();

            int nUnder = 0;
            int nOver = 0;

            QList<ElementBase*> validArcs;
            for (auto arc : arcs)
            {
                if (arc->getTechType() == TECH_OVERCUT)
                {
                    nOver++;
                    delete arc;
                    arc = nullptr;

                    continue;
                }

                if (arc->getTechType() == TECH_UNDERCUT)
                {
                    nUnder++;
                    arc->setTechType(TECH_NONE);
                }

                validArcs.push_back(arc);
            }

            pEllipse->setArcList(validArcs);
            return true;
        }
    }

    return false;
}

class CutAndHealAlgo
{
public:
    // revert overcut / undercut
    void seal(std::vector<CDraw*>& shapes);

    // cut stop before the end point
    void underCut(std::vector<CDraw*>& shapes);

    // cut stop after the end point
    void overCut(std::vector<CDraw*>& shapes);

    CutHealContourType getContourType() { return m_eContourType; }
    void setContourType(CutHealContourType eContourType) { m_eContourType = eContourType; }

    double getCutLen() { return m_dCutLen; }
    void setCutLen(double dCutLen) { m_dCutLen = dCutLen; }

    std::vector<std::set<Curve*>> getLayers() { return m_layers; }
    void setLayers(std::vector<std::set<Curve*>>& layers) { m_layers = layers; }

private:
    int getCurveLayerId(Curve* pCurve);
    bool isInValidLayer(Curve* pCurve);

private:
    CutHealContourType m_eContourType;
    float m_dCutLen = 0;

    std::vector<std::set<Curve*>> m_layers;
};

template<typename T>
static QList<T> stdVecToQList(const std::vector<T>& vec)
{
    QVector<T> qVec = QVector<T>::fromStdVector(vec);
    QList<T> qList = QList<CDraw*>::fromVector(qVec);
    return qList;
}

template<typename T>
static std::vector<T> qListToStdVec(const QList<T>& qList)
{
    auto qVec = qList.toVector();
    auto stdVec = qVec.toStdVector();

    return stdVec;
}

struct CutInfo
{
    bool bOnCompensation = false;
    int shapeId = -1;
    Curve* pCurve = nullptr;
    ELEMENT_TECHTYPE tech = TECH_NONE;
};

static bool isClosedCurve(Curve* pCurve)
{
    MxPoint ps = pCurve->GetFirstPoint();
    MxPoint pe = pCurve->GetLastPoint();
    return GeoUtility::samePoint(ps, pe);
}

static bool isCutCurve(Curve* pCurve, ELEMENT_TECHTYPE tech, bool checkOnCompEles = false)
{
    return BusinessUtility::hasTech(pCurve, tech, checkOnCompEles);
}

// return value: 0: no tech; -1:on compensation; 1:on normal curve
static int isCutCurveOnCompOrNormal(Curve* pCurve, ELEMENT_TECHTYPE tech)
{
    return BusinessUtility::hasTechOnCompOrNormal(pCurve, tech);
}

static std::vector<Curve*> filterClosedCurves(std::vector<CDraw*>& shapes)
{
    // only handle piece and curve now
    std::vector<Curve*> relatedCurves;

    for (auto pShape : shapes)
    {
        auto drawType = pShape->getDrawType();

        if (drawType == DRAWTYPE_GROUP)
        {
            continue;
        }
        else if (drawType == DRAWTYPE_PIECE)
        {
            DCurves curves = GeoUtility::explode(pShape);
            relatedCurves.insert(relatedCurves.end(), curves.begin(), curves.end());
        }
        else // curve
        {
            Curve* pCurve = dynamic_cast<Curve*>(pShape);
            if (pCurve)
            {
                relatedCurves.push_back(pCurve);
            }
        }
    }

    // only handle closed curve
    std::vector<Curve*> closedCurves;
    for (auto curve : relatedCurves)
    {
        if (GeoUtility::isClosedCurve(curve))
        {
            closedCurves.push_back(curve);
        }
    }

    return closedCurves;
}

static std::optional<CutInfo> calcCutInfo(Curve* pCurve)
{
    int nTech1 = isCutCurveOnCompOrNormal(pCurve, TECH_OVERCUT);

    if (nTech1 != 0)
    {
        CutInfo info;
        info.bOnCompensation = (nTech1 == -1);
        info.shapeId = -1;
        info.pCurve = pCurve;
        info.tech = TECH_OVERCUT;

        return info;
    }
    else
    {
        int nTech2 = isCutCurveOnCompOrNormal(pCurve, TECH_UNDERCUT);

        if (nTech2 != 0)
        {
            CutInfo info;
            info.bOnCompensation = (nTech2 == -1);
            info.shapeId = -1;
            info.pCurve = pCurve;
            info.tech = TECH_UNDERCUT;

            return info;
        }
    }

    return std::nullopt;
}

static void calcCutInfos(std::vector<CDraw*>& shapes, std::vector<CutInfo>& cutInfos)
{
    std::vector<Curve*> relatedCurves;

    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];

        auto drawType = pShape->getDrawType();

        if (drawType == DRAWTYPE_GROUP)
        {
            continue;
        }
        else if (drawType == DRAWTYPE_PIECE)
        {
            DCurves curves = GeoUtility::explode(pShape);

            for (auto curve : curves)
            {
                if (auto maybeCutInfo = calcCutInfo(curve))
                {
                    auto info = maybeCutInfo.value();

                    info.shapeId = i;
                    cutInfos.push_back(info);
                }
            }
        }
        else // curve
        {
            Curve* pCurve = dynamic_cast<Curve*>(pShape);
            if (pCurve)
            {
                if (auto maybeCutInfo = calcCutInfo(pCurve))
                {
                    auto info = maybeCutInfo.value();

                    info.shapeId = i;
                    cutInfos.push_back(info);
                }
            }
        }
    }

    return;
}

static std::vector<CDraw*> filterCutCurves(std::vector<CDraw*>& shapes)
{
    std::vector<CDraw*> cutCurves;

    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];

        auto drawType = pShape->getDrawType();

        if (drawType == DRAWTYPE_GROUP)
        {
            continue;
        }
        else if (drawType == DRAWTYPE_PIECE)
        {
            DCurves curves = GeoUtility::explode(pShape);

            for (auto curve : curves)
            {
                if (isCutCurve(curve, TECH_OVERCUT))
                {
                    cutCurves.push_back(curve);
                }
                else if (isCutCurve(curve, TECH_UNDERCUT))
                {
                    cutCurves.push_back(curve);
                }
            }
        }
        else // curve
        {
            Curve* pCurve = dynamic_cast<Curve*>(pShape);
            if (pCurve)
            {
                if (isCutCurve(pCurve, TECH_OVERCUT))
                {
                    cutCurves.push_back(pCurve);
                }
                else if (isCutCurve(pCurve, TECH_UNDERCUT))
                {
                    cutCurves.push_back(pCurve);
                }
            }
        }
    }

    return cutCurves;
}

static std::vector<CDraw*> filterClosedOrCutCurves(std::vector<CDraw*>& shapes)
{
    std::vector<CDraw*> closedOrCutCurves;

    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];

        auto drawType = pShape->getDrawType();

        DCurves curves;
        if (drawType == DRAWTYPE_GROUP)
        {
            curves = GeoUtility::explode(pShape);
        }
        else if (drawType == DRAWTYPE_PIECE)
        {
            curves = GeoUtility::explode(pShape);
        }
        else // curve
        {
            Curve* pCurve = dynamic_cast<Curve*>(pShape);
            if (pCurve)
            {
                curves.push_back(pCurve);
            }
        }

        for (auto curve : curves)
        {
            if (GeoUtility::isClosedCurve(curve))
            {
                closedOrCutCurves.push_back(curve);
                continue;
            }

            int nTech1 = isCutCurveOnCompOrNormal(curve, TECH_OVERCUT);
            if (nTech1 != 0)
            {
                closedOrCutCurves.push_back(curve);
                continue;
            }

            int nTech2 = isCutCurveOnCompOrNormal(curve, TECH_UNDERCUT);
            if (nTech2 != 0)
            {
                closedOrCutCurves.push_back(curve);
            }
        }
    }

    return closedOrCutCurves;
}

static std::vector<Curve*> filterClosedTechCurves(std::vector<CDraw*>& shapes, std::vector<ELEMENT_TECHTYPE>& techs)
{
    auto closedCurves = filterClosedCurves(shapes);

    std::vector<Curve*> withTechCurves;
    auto visitor = [&techs](ElementBase* pEle)
        {
            auto iter = std::find_if(techs.begin(), techs.end(), [&pEle](ELEMENT_TECHTYPE tech) {return tech == pEle->getTechType(); });
            return iter != techs.end();
        };

    for (auto curve : closedCurves)
    {
        auto& eles = curve->GetEleList();
        auto iter = std::find_if(eles.begin(), eles.end(), visitor);
        if (iter != eles.end())
        {
            withTechCurves.push_back(curve);
        }
    }

    return withTechCurves;
}

static bool sealCurve(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    //auto eles = pCurve->m_ElementList;
    int s = (int)pCurve->GetEleListCount();
    if (s == 0)
    {
        return false;
    }

    auto visitor = [](ElementBase* pEdge) {return TECH_OVERCUT == pEdge->getTechType() || TECH_UNDERCUT == pEdge->getTechType(); };

    int chunkSize = s / 4 + 1;
    std::vector<ElementBase*> cuttedEdges;
    //par_copy_if_split(eles.begin(), eles.end(), cuttedEdges.begin(), visitor, chunkSize);

    return true;
}

static bool isEllipse(Curve* pCurve)
{
    int nEle = pCurve->GetEleListCount();

    if (nEle != 1 && pCurve->GetEleListNode(0)->getElementType() != ELEMENT_ELLIPSE)
    {
        return false;
    }

    auto pElement = pCurve->GetEleListNode(0);
    EleEllipsePtr pEllipse = dynamic_cast<EleEllipsePtr>(pElement);

    if (!pEllipse)
    {
        return false;
    }

    return true;
}

static bool underCutEllipse(Curve* pCurve, int polyPtIndex, MxPoint midwayPt)
{
    if (!isEllipse(pCurve))
    {
        return false;
    }

    auto pElement = pCurve->GetEleListNode(0);
    EleEllipsePtr pEllipse = dynamic_cast<EleEllipsePtr>(pElement);
    if (!pEllipse)
    {
        return false;
    }

    bool cloneOldArc = false;
    std::vector<std::vector<MxArcPtr>> arcGroups =
        GeoUtility::splitEllipseToArcGroups(pEllipse, polyPtIndex, midwayPt, cloneOldArc);

    if (arcGroups.size() != 2)
    {
        return false;
    }

    for (auto arc : arcGroups[0])
    {
        arc->setTechType(TECH_UNDERCUT);
    }

    int subArcId = polyPtIndex;
    int s = (int)pEllipse->getArcCount();
    QList<ElementBase*> arcs = pEllipse->getArcList();

    if (subArcId >= 0 && subArcId < s)
    {
        auto pEdge = arcs[subArcId];
        delete pEdge;
        pEdge = nullptr;
    }

    QList<ElementBase*> list;
    for (auto& arcs : arcGroups)
    {
        for (auto arc : arcs)
        {
            list.push_back(arc);
        }
    }

    pEllipse->setArcList(list);

    return true;
}

static bool overCutEllipse(Curve* pCurve, int polyPtIndex, MxPoint midwayPt)
{
    if (!isEllipse(pCurve))
    {
        return false;
    }

    auto pElement = pCurve->GetEleListNode(0);
    EleEllipsePtr pEllipse = dynamic_cast<EleEllipsePtr>(pElement);

    if (!pEllipse)
    {
        return false;
    }

    QList<ElementBase*> arcs = pEllipse->getArcList();
    QList<ElementBase*> overCutEdges;
    for (int i = 0; i < polyPtIndex - 1; i++)
    {
        auto pClone = arcs[i]->Clone();
        overCutEdges.push_back(pClone);
    }

    auto dir = PD_START_TO_MID;
    auto maybeClone = BusinessUtility::clonePartOfElement(arcs[polyPtIndex], midwayPt, 0, dir);
    if (maybeClone)
    {
        overCutEdges.push_back(maybeClone.value());
    }

    for (auto pNew : overCutEdges)
    {
        pNew->setTechType(TECH_OVERCUT);
        arcs.push_back(pNew);
    }

    pEllipse->setArcList(arcs);

    if (0)
    {
        int nOver = 0;
        QList<ElementBase*> arcs = pEllipse->getArcList();
        for (auto arc : arcs)
        {
            if (TECH_OVERCUT == arc->getTechType())
            {
                nOver++;
            }
        }

        int a = 1;
    }

    return true;
}

static std::optional<std::pair<QList<ElementBase*>, bool>> overCutCurve(Curve* pCurve, double len)
{
    QList<ElementBase*> eleList;

    bool walkForward = true;
    std::vector<int> usedEdgeIndices;
    std::vector<int> toDeleteEdgeIndices;
    int polyPtIndex = -1;
    MxPoint midwayPt{};

    bool bOnCompensation = false;

    if (!BusinessUtility::calcCurveMidwayPointByLen(pCurve, len, walkForward, bOnCompensation,
        usedEdgeIndices, toDeleteEdgeIndices, polyPtIndex, midwayPt))
    {
        return std::nullopt;
    }

    if (usedEdgeIndices.empty())
    {
        return std::nullopt;
    }

    bool ok = overCutEllipse(pCurve, polyPtIndex, midwayPt);
    if (!ok)
    {
        short nLayer = 6;
        QString lightOnPenClr = CDraw::GetCadColor(6).name();
        //pNewCurve->SetDrawPen(lightOnPenClr, nLayer);

        int s = (int)usedEdgeIndices.size();

        auto compEles = pCurve->getCompensateList();
        auto eles = bOnCompensation ? compEles : pCurve->GetEleList();

        for (int i = 0; i < s; i++)
        {
            int edgeId = usedEdgeIndices[i];
            auto pElement = eles.at(edgeId);

            if (i < s - 1)
            {
                auto pNewEle = pElement->Clone();
                pNewEle->setTechType(TECH_OVERCUT);
                eleList.push_back(pNewEle);
            }
            else
            {
                std::optional<EleBasePtr> maybeElePtr = BusinessUtility::clonePartOfElement(pElement, midwayPt, polyPtIndex);

                if (!maybeElePtr.has_value())
                {
                    return std::nullopt;
                }
                auto pNewEle = maybeElePtr.value();
                pNewEle->setTechType(TECH_OVERCUT);

                freezeElement(pElement);

                eleList.push_back(pNewEle);
            }
        }
    }

    return std::make_pair(eleList, bOnCompensation);
}

static std::optional<Curve*> underCutCurve(Curve* pCurve, double len)
{
    int nEle = pCurve->GetEleListCount();
    if (!pCurve || nEle == 0)
    {
        return std::nullopt;
    }

    Curve* pNewCurve = nullptr;

    bool walkForward = false;
    std::vector<int> usedEdgeIndices;
    std::vector<int> toDeleteEdgeIndices;
    int polyPtIndex = -1;
    MxPoint midwayPt{};

    bool bOnCompensation = false;
    if (!BusinessUtility::calcCurveMidwayPointByLen(pCurve, len, walkForward, bOnCompensation,
        usedEdgeIndices, toDeleteEdgeIndices, polyPtIndex, midwayPt))
    {
        return std::nullopt;
    }

    if (usedEdgeIndices.empty())
    {
        return std::nullopt;
    }

    auto pElement0 = pCurve->GetEleListNode(0);
    int nLayer = pElement0->getLayer();
    QString lightOnPenClr = CDraw::GetCadColor(6).name();

    std::vector<EleBasePtr> resultEdges;
    int splitEdgeId = usedEdgeIndices.back();
    std::vector<EleBasePtr> toDeleteEdgePtrs;

    int nUnderCut = countUnderCut(pCurve);
    if (nUnderCut > 0)
    {
        clearUnderCut(pCurve);
    }

    bool ok = underCutEllipse(pCurve, polyPtIndex, midwayPt);

    if (!ok)
    {
        auto eles = pCurve->GetEleList();

        int n = eles.size();

        for (int i = 0; i < n; i++)
        {
            auto pElement = eles.at(i);

            if (i < splitEdgeId)
            {
                resultEdges.push_back(pElement);
            }
            else if (i == splitEdgeId)
            {
                // the edge is undercut so we ignore it.
                std::optional<std::vector<EleBasePtr>> maybeEdgesPtr = GeoUtility::splitElement(pElement, midwayPt, polyPtIndex);

                if (!maybeEdgesPtr.has_value())
                {
                    if (pNewCurve)
                    {
                        delete pNewCurve;
                    }

                    return std::nullopt;
                }
                auto edges = maybeEdgesPtr.value();

                if (edges.size() == 2)
                {
                    auto pNewEle1 = edges[0];
                    auto pNewEle2 = edges[1];

                    MxArcPtr pArc1 = dynamic_cast<MxArcPtr>(pNewEle1);
                    MxArcPtr pArc2 = dynamic_cast<MxArcPtr>(pNewEle2);

                    if (pArc1 && pArc2)
                    {
                        auto pts1 = GeoUtility::arcToPointsStdByTol(pArc1);
                        auto pts2 = GeoUtility::arcToPointsStdByTol(pArc2);

                        auto qVec1 = QVector<MxPoint>::fromStdVector(pts1);
                        auto qVec2 = QVector<MxPoint>::fromStdVector(pts2);

                        pArc1->setPoints(qVec1);
                        pArc2->setPoints(qVec2);

                        freezeElement(pArc1);
                        freezeElement(pArc2);
                    }

                    if (bOnCompensation)
                    {
                        pNewEle1->setTechType(TECH_COMPENSATE);
                    }

                    pNewEle2->setTechType(TECH_UNDERCUT);

                    toDeleteEdgePtrs.push_back(pElement);
                    splitEdgeId = i;

                    resultEdges.push_back(pNewEle1);
                    resultEdges.push_back(pNewEle2);
                }
            }
            else
            {
                if (TECH_RING_CUT == pElement->getTechType())
                {
                    toDeleteEdgePtrs.push_back(pElement);
                    continue;
                }

                resultEdges.push_back(pElement);
                pElement->setTechType(TECH_UNDERCUT);
            }
        }

        if (toDeleteEdgePtrs.size() > 0)
        {
            if (bOnCompensation)
            {
                QList<ElementBase*> newComps;
                for (auto edge : resultEdges)
                {
                    freezeElement(edge);
                    newComps.push_back(edge);
                }

                pCurve->setCompensateList(newComps);
            }
            else
            {
                pCurve->ClearEleList();
                for (auto edge : resultEdges)
                {
                    freezeElement(edge);
                    pCurve->PushBackEleListNode(edge);
                }
            }

            for (auto edge : toDeleteEdgePtrs)
            {
                delete edge;
                edge = nullptr;
            }
        }
    }

    auto eles = pCurve->GetEleList();
    for (auto ele : eles)
    {
        ele->setLayer(nLayer);
    }

    return pCurve;
}

// 1. for overcut:  delete the elements with TECH_OVERCUT
// 2. for undercut: combine the first element with TECH_UNDERCUT with the previous one
void CutAndHealAlgo::seal(std::vector<CDraw*>& shapes)
{
    for (auto shape : shapes)
    {
        if (DRAWTYPE_CURVE == shape->getDrawType() ||
            DRAWTYPE_ELLIPSE == shape->getDrawType())
        {
            Curve* pCurve = dynamic_cast<Curve*>(shape);
            if (pCurve)
            {
                sealEllipse(pCurve);
            }
        }
    }

    std::vector<CutInfo> cutInfos;
    calcCutInfos(shapes, cutInfos);

    for (auto info : cutInfos)
    {
        auto tech = info.tech;
        bool bOnCompensation = info.bOnCompensation;

        if (TECH_OVERCUT == tech)
        {
            auto eles = bOnCompensation ? info.pCurve->getCompensateList() : info.pCurve->GetEleList();

            info.pCurve->setCharValue("m_cHandleJunction", 0, 0);//标记工艺参数
            QList<ElementBase*> withoutTechEleList;

            for (auto pEle : eles)
            {
                if (pEle->getTechType() == TECH_OVERCUT)
                {
                    delete pEle;
                    pEle = nullptr;
                }
                else
                {
                    withoutTechEleList.push_back(pEle);
                }
            }

            if (bOnCompensation)
            {
                info.pCurve->setCompensateList(withoutTechEleList);
            }
            else
            {
                info.pCurve->SetEleList(withoutTechEleList);
            }
        }
        else if (TECH_UNDERCUT == tech)
        {
            auto eles = bOnCompensation ? info.pCurve->getCompensateList() : info.pCurve->GetEleList();

            auto iter = std::find_if(eles.begin(), eles.end(), [tech](ElementBase* pEle) {return tech == pEle->getTechType(); });
            if (iter != eles.end())
            {
                EleBasePtr pEle2 = *iter;
                int d = std::distance(eles.begin(), iter);
                if (d == 0)
                {
                    continue;
                }
                EleBasePtr pEle1 = eles[d - 1];

                if (GeoUtility::combineElements(pEle1, pEle2))
                {
                    if (bOnCompensation)
                    {
                        eles.removeOne(pEle2);
                        info.pCurve->setCompensateList(eles);
                    }
                    else
                    {
                        info.pCurve->RemoveOneEleList(pEle2);
                    }

                    delete pEle2;
                    pEle2 = nullptr;

                    pEle1->setTechType(TECH_NONE);
                }
                else
                {
                    pEle1->setTechType(TECH_NONE);
                    pEle2->setTechType(TECH_NONE);
                }
            }

            clearUnderCut(info.pCurve);
        }
    }

    return;
}

void CutAndHealAlgo::underCut(std::vector<CDraw*>& shapes)
{
    // 1. find closed or cut curves.
    std::vector<CDraw*> toRecoverCurves = filterClosedOrCutCurves(shapes);

    // 2. recover cut curves.
    seal(toRecoverCurves);

    // 3. under cut
    for (auto pShape : toRecoverCurves)
    {
        Curve* pCurve = dynamic_cast<Curve*>(pShape);

        if (!pCurve)
        {
            continue;
        }
        pCurve->setCharValue("m_cHandleJunction", 0x02, 0);
        pCurve->setFloatValue("m_fGapLen", m_dCutLen, 0);

        if (!isInValidLayer(pCurve))
        {
            continue;
        }

        if (!GeoUtility::isClosedCurve(pCurve))
        {
            continue;
        }

        auto maybeCurve = underCutCurve(pCurve, m_dCutLen);
        if (!maybeCurve.has_value())
        {
            return;
        }
    }

    return;
}

void CutAndHealAlgo::overCut(std::vector<CDraw*>& shapes)
{
    // 1. find closed or cut curves.
    std::vector<CDraw*> toRecoverCurves = filterClosedOrCutCurves(shapes);

    // 2. recover cut curves.
    seal(toRecoverCurves);

    // 3. over cut
    for (auto pShape : toRecoverCurves)
    {
        Curve* pCurve = dynamic_cast<Curve*>(pShape);
        if (!pCurve)
        {
            continue;
        }
        pCurve->setCharValue("m_cHandleJunction", 0x04, 0);
        pCurve->setFloatValue("m_fOvercutLen", m_dCutLen, 0);

        if (!isInValidLayer(pCurve))
        {
            continue;
        }

        if (!GeoUtility::isClosedCurve(pCurve))
        {
            continue;
        }

        auto maybePair = overCutCurve(pCurve, m_dCutLen);
        if (!maybePair.has_value())
        {
            return;
        }
        auto pair = maybePair.value();
        QList<ElementBase*> newComps = pair.first;
        bool bOnCompensation = pair.second;

        if (!newComps.empty())
        {
            QList<ElementBase*> eles;
            if (bOnCompensation)
            {
                eles = pCurve->getCompensateList();
                for (auto e : newComps)
                {
                    eles.push_back(e);
                }

                pCurve->setCompensateList(eles);
                eles = pCurve->getCompensateList();
            }
            else
            {
                eles = pCurve->GetEleList();

                for (auto compEle : newComps)
                {
                    eles.push_back(compEle);
                }

                pCurve->MoveEleList(eles);
            }

            int nLen = eles.size();

            for (int i = 0; i < nLen; i++)
            {
                auto ele = eles.at(i);
                freezeElement(ele);
            }
        }
    }

    return;
}

int CutAndHealAlgo::getCurveLayerId(Curve* pCurve)
{
    for (int i = 0; i < m_layers.size(); i++)
    {
        auto& shapeSet = m_layers[i];

        auto iter = shapeSet.find(pCurve);
        if (iter != shapeSet.end())
        {
            return i;
        }
    }

    return -1;
}

bool CutAndHealAlgo::isInValidLayer(Curve* pCurve)
{
    int nLayer = getCurveLayerId(pCurve);;
    if (CHC_IN == m_eContourType && nLayer % 2 == 0)
    {
        return false;
    }

    if (CHC_OUT == m_eContourType && nLayer % 2 == 1)
    {
        return false;
    }

    if (CHC_NONE == m_eContourType)
    {
        return false;
    }

    return true;
}

/******************************* API ******************************/
QList<CDraw*> seal(QList<CDraw*>& curves)
{
    auto shapes = qListToStdVec(curves);

    CutAndHealAlgo algo;
    algo.seal(shapes);

    return stdVecToQList<CDraw*>(shapes);
}

QList<CDraw*> seal(std::vector<CDraw*>& curves)
{
    if (curves.empty()) {
        LOG_WARNING("curves is empty in seal");
        return QList<CDraw*>();
    }
    
    CutAndHealAlgo algo;
    algo.seal(curves);

    return stdVecToQList<CDraw*>(curves);
}

QList<CDraw*> underCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, CutHealParameter parameter)
{
    if (selectedShapes.isEmpty()) {
        LOG_WARNING("selectedShapes is empty in underCut");
        return QList<CDraw*>();
    }
    
    auto shapes = qListToStdVec(selectedShapes);

    ContourHierarchy contourHierarchy;
    contourHierarchy.sort(allShapes);
    std::vector<std::set<Curve*>> layers = contourHierarchy.getLayers();

    CutAndHealAlgo algo;
    algo.setLayers(layers);
    CutHealContourType cType = intToContourType(parameter.contourType);
    algo.setContourType(cType);
    algo.setCutLen(parameter.underCutLen);

    algo.underCut(shapes);

    return stdVecToQList<CDraw*>(shapes);
}

QList<CDraw*> overCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, CutHealParameter parameter)
{
    if (selectedShapes.isEmpty()) {
        LOG_WARNING("selectedShapes is empty in overCut");
        return QList<CDraw*>();
    }
    
    auto shapes = qListToStdVec(selectedShapes);

    ContourHierarchy contourHierarchy;
    contourHierarchy.sort(allShapes);
    std::vector<std::set<Curve*>> layers = contourHierarchy.getLayers();

    CutAndHealAlgo algo;
    algo.setLayers(layers);
    CutHealContourType cType = intToContourType(parameter.contourType);
    algo.setContourType(cType);
    algo.setCutLen(parameter.overCutLen);

    algo.overCut(shapes);

    return stdVecToQList<CDraw*>(shapes);
}