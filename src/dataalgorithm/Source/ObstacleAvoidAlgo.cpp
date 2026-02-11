#include "ObstacleAvoidAlgo.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CPiece.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/ElementBase.h"

#include "DataBasic/BaseGeoUtil.h"
#include "ContourHierarchy.h"
#include "BusinessUtility.h"
#include "enhanced_logging.h"

#include <vector>
#include <algorithm>
#include <execution>
#include <type_traits>

using namespace std;

//#if _HAS_CXX23
//#elif _HAS_CXX20
//VERSION = 20;
//#endif

void ObstacleAvoidance::setTree(RTree<Curve*, double, 2>& tree)
{
    LOG_INFO("ObstacleAvoidance::setTree called");
    m_curveTree = tree;
}

void ObstacleAvoidance::buildTree(std::vector<CDraw*>& curves)
{
    LOG_INFO("ObstacleAvoidance::buildTree called with " << curves.size() << " curves");
    
    int successCount = 0;
    for (auto pCurve : curves)
    {
        if (!pCurve) {
            LOG_WARNING("Null pCurve in buildTree");
            continue;
        }
        
        CRectEx rect = pCurve->CalcRect();
        double minPt[2] = { (double)rect.Xmin, (double)rect.Ymin };
        double maxPt[2] = { (double)rect.Xmax, (double)rect.Ymax };

        auto pCrv = (Curve*)pCurve;
        if (pCrv)
        {
            m_curveTree.Insert(minPt, maxPt, pCrv);
            successCount++;
        }
    }
    
    LOG_INFO("ObstacleAvoidance::buildTree completed - inserted " << successCount << " curves");
    return;
}

void ObstacleAvoidance::execute(Curve* pCurve, std::vector<CDraw*>& drawList)
{
    if (!pCurve) {
        LOG_ERROR("pCurve is null in ObstacleAvoidance::execute");
        return;
    }
    
    LOG_INFO("ObstacleAvoidance::execute called with " << drawList.size() << " draw objects");
    
    auto rect = pCurve->CalcRect();
    double minX = rect.Xmin;
    double minY = rect.Ymin;
    double maxX = rect.Xmax;
    double maxY = rect.Ymax;

    std::set<Curve*> usedCurveSet{ pCurve };
    Curve* pCurve1 = pCurve;

    int s = (int)drawList.size();

    while ((int)usedCurveSet.size() < s)
    {
        std::vector<Curve*> nearCurves;
        findNearShapes(minX, minY, maxX, maxY, nearCurves);

        CurvePtInfo info1;
        CurvePtInfo info2;
        Curve* pCurve2 = findNearestCurve(pCurve1, nearCurves, usedCurveSet, info1, info2);
        if (!pCurve2)
        {
            return;
        }

        auto [successToAdjust1, toBeDeleted1, atTerminal1, newEdges1] = GeoUtility::adjustStartPoint(pCurve1, info1);
        auto [successToAdjust2, toBeDeleted2, atTerminal2, newEdges2] = GeoUtility::adjustStartPoint(pCurve2, info2);

        bool ok1 = GeoUtility::adjustCurveStartPoint(pCurve1, info1.eleId, toBeDeleted1, atTerminal1, info1.pt, newEdges1);
        bool ok2 = GeoUtility::adjustCurveStartPoint(pCurve2, info2.eleId, toBeDeleted2, atTerminal2, info2.pt, newEdges2);

        MxPoint lastPt = pCurve1->GetLastPoint();
        MxPoint firstPt = pCurve2->GetFirstPoint();
        //std::vector<MxPoint> interPts;
        //std::vector<int> edgeIndex;
        //EdgeRel rel = GeoUtility::calcSegCurveRel(lastPt, firstPt, pCurve1, interPts, edgeIndex);

        //double len = -10;
        //auto ptPair = GeoUtility::extendSeg(lastPt, firstPt, len);

        //auto ps = ptPair.first;
        //auto pe = ptPair.second;
        //bool bInter = GeoUtility::isSegCurveInter(ps, pe, pCurve1);

        if (ok1 && ok2)
        {
            usedCurveSet.insert(pCurve2);
            pCurve1 = pCurve2;
        }
    }

    return;
}

void ObstacleAvoidance::findNearShapes(double minX, double minY, double maxX, double maxY, std::vector<Curve*>& nearShapes)
{
    double min[2];
    double max[2];
    min[0] = minX;
    min[1] = minY;
    max[0] = maxX;
    max[1] = maxY;

    size_t constexpr maxHits = 10;
    nearShapes.clear();
    auto visitor = [&nearShapes, maxHits](void* pShapeInLoop, double) {  nearShapes.push_back((Curve*)pShapeInLoop);   return nearShapes.size() < maxHits; };

    //auto count = m_curveTree.NNSearch(min, max, visitor);

    return;
}

Curve* ObstacleAvoidance::findNearestCurve(Curve* pCurve, std::vector<Curve*>& nearCurves, std::set<Curve*>& usedCurveSet, CurvePtInfo& info1, CurvePtInfo& info2)
{
    double minDist = std::numeric_limits<double>::max();
    Curve* pNearCrv = nullptr;

    CurvePtInfo localInfo1;
    CurvePtInfo localInfo2;

    for (auto pCrv : nearCurves)
    {
        if (pCrv == pCurve || usedCurveSet.find(pCrv) != usedCurveSet.end())
        {
            continue;
        }

        CurvePtInfo tmpInfo1;
        CurvePtInfo tmpInfo2;
        auto maybeDist = BusinessUtility::calcCurvesMinDistByPoint(pCurve, pCrv, tmpInfo1, tmpInfo2);
        if (!maybeDist)
        {
            continue;
        }

        double d = maybeDist.value();
        if (d >= 0 && d < minDist)
        {
            minDist = d;
            localInfo1 = tmpInfo1;
            localInfo2 = tmpInfo2;

            pNearCrv = pCrv;
        }
    }

    info1 = localInfo1;
    info2 = localInfo2;

    return pNearCrv;
}