#include "ContourHierarchyImpl.h"

#include <algorithm>
#include <GeoUtility.h>
#include "enhanced_logging.h"

#define USE_SHAPE_TO_FIND_NEAR_EDGES 0
#define PRINT_FOR_PT_IN_POLY 0
#define PRINT_RESULT 0
#define USE_SIMPLE_ON_ARC 1
#define USE_SHAPEFULLINFO 1
#define DEBUG 0

static void getMinMaxFromShape(Curve* pShape, double* pMin, double* pMax)
{
    auto rect = pShape->CalcRect();

    pMin[0] = rect.Xmin;
    pMin[1] = rect.Ymin;
    pMax[0] = rect.Xmax;
    pMax[1] = rect.Ymax;
}

static bool saveInterPoint(std::vector<MxPoint>& pts, MxPoint& pt, double tol = 1)
{
    if (pts.size() == 2)
    {
        return false;
    }

    if (pts.empty())
    {
        pts.push_back(pt);
        return true;
    }

    if (pts.size() == 1)
    {
        if (abs(pt.x() - pts[0].x()) > tol && abs(pt.y() - pts[0].y()) > tol)
        {
            pts.push_back(pt);
            return true;
        }
    }

    return false;
}

#if 0
static std::vector<Curve* > results;

//using namespace MxContourHierarchy;
//namespace MxContourHierarchy
//{
    // get box considering offset.
    // 计算box（考虑offset）
MBBox getRealBox(Curve* pShape)
{
    MBBox box{ pShape->ptBottomLeft.x() + pShape->dOffsetX, pShape->ptBottomLeft.y() + pShape->dOffsetY,
        pShape->ptUpperRight.x() + pShape->dOffsetX, pShape->ptUpperRight.y() + pShape->dOffsetY };
    return box;
}

// for debug
bool findPtInShape(std::vector<Curve*>& shapes, MxPoint& pt, int& shapeIndex, int& edgeIndex)
{
    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];
        for (int j = 0; j < pShape->m_ElementList.size(); j++)
        {
            auto pEdge = pShape->m_ElementList[j];
            if (GeoUtility::samePoint(pt, pEdge.ptStart))
            {
                shapeIndex = i;
                edgeIndex = j;
                return true;
            }
        }
    }

    return false;
}

// for debug
bool findEdgeInShape(std::vector<Curve*>& shapes, ElementBase* pEdge, int& shapeIndex, int& edgeIndex)
{
    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];

        for (int j = 0; j < pShape->m_ElementList.size(); j++)
        {
            auto pEdge2 = pShape->m_ElementList[j];
            pShape->m_ElementList[j].ptStart;
            if (GeoUtility::samePoint(pEdge->ptStart, pEdge2.ptStart) && GeoUtility::samePoint(pEdge->ptEnd, pEdge2.ptEnd))
            {
                shapeIndex = i;
                edgeIndex = j;
                return true;
            }
        }
    }

    return false;
}

#if PRINT_FOR_PT_IN_POLY
void printForPtInPoly(Curve* pShape1, Curve* pShape2, MBBox& box1, MBBox& box2, MBBoxRel boxRel)
{
    std::cout << "pt in poly detail��" << std::endl
        << "shape1 id :" << pShape1 << ", shape1 id:" << pShape2 << std::endl
        << "box1:" << box1.minX << "," << box1.minY << "," << box1.maxX << "," << box1.maxY << "." << std::endl
        << "box2:" << box2.minX << "," << box2.minY << "," << box2.maxX << "," << box2.maxY << "." << std::endl
        << "box rel:" << (int)boxRel << std::endl
        << std::endl;
}
#endif
#endif

#if 0
// for debug
void printResult(std::vector<std::set<Curve*, ShapeAreaComparator>>& m_byLayershapes,
    RTree<EdgeInfo*, double, 2, double, N_NODE, N_NODE / 2>& m_edgeTree,
    int nEdgeSearch1, int nEdgeSearch2)
{
    //std::cout << std::endl;

    //std::cout << "m_edgeTree size:" << m_edgeTree.Count() << std::endl;
    std::cout << "edge size:" << m_edgeTree.Count() << std::endl;
    std::cout << "result : " << m_byLayershapes.size() << " layers." << std::endl;
    std::cout << std::endl;

    std::cout << "nEdgeSearch1:" << nEdgeSearch1 << std::endl;
    std::cout << "nEdgeSearch2:" << nEdgeSearch2 << std::endl;

    std::cout << std::endl;

#if	PRINT_RESULT

    for (int i = 0; i < m_byLayershapes.size(); i++)
    {
        std::set<Curve*>& oneLayer = m_byLayershapes[i];
        std::cout << "layer" << i << ":" << std::endl;

        for (auto& pShape : oneLayer)
        {
            std::cout << pShape << ", ";
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;

#endif
}

int doubleEquals(double const a, double const b)
{
    return fabs(a - b) < ZERO;
}
#endif

void ContourHierarchyImpl::sort(std::vector<Curve*>& shapes)
{
    LOG_INFO("Called with " << shapes.size() << " shapes");

    m_shapes = shapes;

    for (auto& pShape : shapes)
    {
        if (!pShape)
        {
            LOG_WARNING("Null shape pointer in shapes list");
            continue;
        }
        buildEdgeTree(pShape);
    }

    sortContourInner();

    LOG_INFO("Completed, generated " << m_byLayershapes.size() << " layers");
}

std::vector<std::set<Curve*>> ContourHierarchyImpl::getLayers()
{
    if (m_byLayershapes.size() > 0 && m_simpleByLayershapes.empty())
    {
        for (auto shapeSet : m_byLayershapes)
        {
            std::set<Curve*> curveSet{ shapeSet.begin(), shapeSet.end() };
            m_simpleByLayershapes.push_back(curveSet);
        }
    }

    return m_simpleByLayershapes;
}

std::vector<std::map<Curve*, std::vector<Curve*>>> ContourHierarchyImpl::getFatherToSonsMapByLayer()
{
    if (m_fatherToSonsMapByLayer.empty())
    {
        calcFatherToSonsMapByLayer();
    }

    return m_fatherToSonsMapByLayer;
}

void ContourHierarchyImpl::calcFatherToSonsMapByLayer()
{
    m_fatherToSonsMapByLayer.clear();

    for (size_t i = 0; i < m_byLayershapes.size(); i++)
    {
        auto shapesInOneLayer = m_byLayershapes[i];
        std::map<Curve*, std::vector<Curve*>> fatherToSonsMap;

        std::set<Curve*> fatherSet;
        for (auto s : shapesInOneLayer)
        {
            if (m_shapeFullInfoMap.find(s) == m_shapeFullInfoMap.end())
            {
                continue;
            }

            auto& fathers = m_shapeFullInfoMap[s]->fathers;
            if (fathers.empty())
            {
                continue;
            }

            fatherSet.insert(fathers[0]);
        }

        // top layer
        if (i == 0 && fatherSet.empty())
        {
            std::vector<Curve*> curves;
            for (auto s : shapesInOneLayer)
            {
                auto pCurve = s;
                if (pCurve)
                {
                    curves.push_back(pCurve);
                }
            }

            fatherToSonsMap.insert({ nullptr, curves });
        }
        else
        {
            for (auto f : fatherSet)
            {
                auto sons = m_shapeFullInfoMap[f]->sons;
                fatherToSonsMap.insert({ f, sons });
            }
        }

        m_fatherToSonsMapByLayer.push_back(fatherToSonsMap);
    }
}

std::map<Curve*, std::vector<Curve*>> ContourHierarchyImpl::getFatherMap()
{
    std::map<Curve*, std::vector<Curve*>> fatherMap;

    for (auto item : m_shapeFullInfoMap)
    {
        Curve* pCurve = item.first;
        auto fathers = item.second->fathers;
        if (fathers.empty())
        {
            continue;
        }

        fatherMap.insert_or_assign(pCurve, fathers);
    }

    return fatherMap;
}

std::map<Curve*, std::vector<Curve*>> ContourHierarchyImpl::getSonMap()
{
    std::map<Curve*, std::vector<Curve*>> sonMap;

    for (auto item : m_shapeFullInfoMap)
    {
        Curve* pCurve = item.first;
        auto sons = item.second->sons;
        if (sons.empty())
        {
            continue;
        }

        sonMap.insert_or_assign(pCurve, sons);
    }

    return sonMap;
}

std::vector<std::set<Curve*>> ContourHierarchyImpl::sortToLayers(std::vector<Curve*>& shapes)
{
    sort(shapes);

    std::vector<std::set<Curve*>> byLayershapes;

    for (auto shapeSet : m_byLayershapes)
    {
        std::set<Curve*> curveSet{ shapeSet.begin(), shapeSet.end() };
        byLayershapes.push_back(curveSet);
    }

    return byLayershapes;
}

#if 0
void ContourHierarchyImpl::moveAndSort(std::vector<Curve*>& shapes, std::vector<int>& shapeIndices)
{
    // clear old infos before recalc any one.
    for (auto id : shapeIndices)
    {
        Curve* pShape = m_shapeFullInfoMap[id]->pShape;
        clearOldInfoForMovedShape(pShape);
    }

    for (auto id : shapeIndices)
    {
        Curve* pShape = m_shapeFullInfoMap[id]->pShape;
        calcNewInfoForMovedShape(pShape);
    }
}

void ContourHierarchyImpl::clearInfos()
{
    for (auto eInfo : m_edgeInfoMap)
    {
        EdgeInfo* pEdgeInfo = eInfo.second;
        delete pEdgeInfo;
        pEdgeInfo = nullptr;
    }

    for (auto shapeFullInfo : m_shapeFullInfoMap)
    {
        ShapeFullInfo* pShapeInfo = shapeFullInfo.second;
        delete pShapeInfo;
        pShapeInfo = nullptr;
    }
}

void ContourHierarchyImpl::sort(std::vector<Curve >& shapes, const std::vector<int>& movedFlags)
{
    for (auto& shape : shapes)
    {
        reCheckLeadLineAndIsClosed(&shape);
    }

    //if (movedFlags.size() > 0)
    //{
    //	bHandleMovedShapeOnly = true;
    //}
    //std::unordered_set<int> indexSet{ movedFlags.begin(),  movedFlags.end() };

    for (auto& shape : shapes)
    {
        // filter out move edges.
        if (shape.iImgFlag < 0)
        {
            continue;
        }

        buildEdgeTree(&shape);

        // case: only handle moved shape
        //if (movedFlags.size() > 0 && indexSet.find(shape.iImgFlag) != indexSet.end())
        //{
        //	m_shapes.push_back(&shape);
        //}
        //else
        {
            m_shapes.push_back(&shape);
        }
    }

    sortContourInner();
}

#endif

void ContourHierarchyImpl::sortContourInner()
{
    LOG_INFO("Started with " << m_shapes.size() << " shapes");

    m_shapeTree.RemoveAll();

    sortShapesByBoxArea(m_shapes);
    buildShapeTree(m_shapes);

    //int nShape = m_shapeTree.Count();
    //int nEdge = m_edgeTree.Count();

    for (size_t i = 0; i < m_shapes.size(); i++)
    {
        auto& pShape = m_shapes[i];

#if DEBUG
        int checkIdx = 359;
        auto fp = pShape->GetFirstPoint();

        MxPoint tmpPt{ (int)(441 * DATA_UNIT),(int)(220 * DATA_UNIT) };
        int tol = DATA_UNIT;
        if (GeoUtility::samePoint(fp, tmpPt, tol))
        {
            int a = 1;
        }

#endif

        if (!pShape)
        {
            LOG_WARNING("Null shape pointer at index " << i);
            continue;
        }

        calcShapeToNearShapes(pShape);
    }

    adjustRelationTree();

    LOG_INFO("Completed");
}

// use shape bounding box to get near shapes, considering offset.
void ContourHierarchyImpl::findNearShapes(Curve* pShape, std::vector<Curve*>& nearShapes)
{
    double min[2];
    double max[2];
    getMinMaxFromShape(pShape, min, max);

    nearShapes.clear();
    auto visitor = [&nearShapes, pShape](Curve* pShapeInLoop)
        {
            if (pShapeInLoop != pShape) { nearShapes.push_back(pShapeInLoop); }
            return true;
        };
    m_shapeTree.Search(min, max, visitor);
}

// cacl shape to shape relation
std::pair<ShapeRel, bool> ContourHierarchyImpl::calcShapesRel(Curve* pShape1, Curve* pShape2)
{
    if (!pShape1 || !pShape2)
    {
        LOG_ERROR("Called with null shape pointer");
        return { SHAPE_REL_DISJOINT, false };
    }

    if (!pShape1->IsClosed() && !pShape2->IsClosed())
    {
        return { SHAPE_REL_DISJOINT, false };
    }

    auto id1 = pShape1;
    auto id2 = pShape2;

    // special case 1 : if the opposite rel is calculated, just reverse it.
    if (m_shapeFullInfoMap[id2]->toOtherShapeRelMap.find(id1) != m_shapeFullInfoMap[id2]->toOtherShapeRelMap.end())
    {
        ShapeRel testedRel = m_shapeFullInfoMap[id2]->toOtherShapeRelMap[id1];
        auto reversedRel = GeoUtility::reverseShapeRel(testedRel);
        m_shapeFullInfoMap[id1]->toOtherShapeRelMap[id2] = reversedRel;

        return { reversedRel, true };
    }

    // special case 2 : if area of near shape is smaller than mine, and its father is my son, so it is not close enough, then igore this case.
    if (isDistanceRelative(pShape1, pShape2))
    {
        ShapeRel testedRel = SHAPE_REL_DISTANCE_RELATIVE;
        // dont' save so the map is small and we can search faster.

        return { testedRel, false };
    }

    std::vector<MxPoint> interPoints;

    auto fp = pShape1->GetFirstPoint();
    auto lp = pShape1->GetLastPoint();
    bool bClosed = GeoUtility::samePoint(fp, lp);
    bool bFirstPtOnNearEdge = false;
    bool bLastPtOnNearEdge = false;

    auto eles = pShape1->GetEleList();
    int edge1Count = eles.size();

    for (int i = 0; i < edge1Count; i++)
    {
        ElementBase* pEdge1 = eles.at(i);
        if (m_edgeInfoMap.find(pEdge1) == m_edgeInfoMap.end())
        {
            continue;
        }

        EdgeInfo* pEdgeInfo = m_edgeInfoMap[pEdge1];
        MBBox b1 = pEdgeInfo->b;
        std::vector<ElementBase*> nearEdges;
        getNearEdgesByY(m_shapeFullInfoMap[pShape1]->yIntersectedEdgeMap, nearEdges, pShape2, b1);

        nEdgeSearch1++;

        auto edgeRel = EdgeRel::EDGE_REL_DISJOINT;

        for (auto& pEdge2 : nearEdges)
        {
            // TODO: loop edgeInfo and get edge from edgeInfo
            MBBox b2 = GeoUtility::getElementBox(pEdge2);

            MBBoxRel boxRel = GeoUtility::calcBoxRel(b1, b2);
            if (boxRel == BOX_REL_DISJOINT)
            {
                continue;
            }

            std::vector<MxPoint> interPts;
            edgeRel = GeoUtility::calcEdgesRel(pEdge1, pEdge2, interPts);

            if (!bClosed && i == 0 && edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE && interPts.size() == 1)
            {
                bFirstPtOnNearEdge = GeoUtility::samePoint(fp, interPts[0]);
            }

            if (!bClosed && i == edge1Count - 1 && edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE && interPts.size() == 1)
            {
                bLastPtOnNearEdge = GeoUtility::samePoint(lp, interPts[0]);
            }

            if ((edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE && !bFirstPtOnNearEdge) || edgeRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                break;
            }

            // we need to check pt in poly for this case
            if (edgeRel == EdgeRel::EDGE_REL_INTERSECT_TWO_AT_ENDPOINT)
            {
                if (interPts.size() == 2)
                {
                    saveInterPoint(interPoints, interPts[0]);
                    saveInterPoint(interPoints, interPts[1]);
                }
            }
            else if (edgeRel == EdgeRel::EDGE_REL_COMMON_END_POINT || edgeRel == EdgeRel::EDGE_REL_ON_EDGE)
            {
                if (interPts.size() > 0)
                {
                    saveInterPoint(interPoints, interPts[0]);
                }
            }
        }

        // speed up for real intersection
        if (!bFirstPtOnNearEdge)
        {
            if (edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE || edgeRel == EdgeRel::EDGE_REL_INTERSECT_TWO)
            {
                ShapeRel testedRel = SHAPE_REL_INTER;
                saveShapeToShapeRel(pShape1, pShape2, testedRel);
                return { testedRel, false };
            }
        }

        if (interPoints.size() >= 2)
        {
            break;
        }
    }

    ShapeRel testedRel = reCalcShapesRelWhenNoEdgeInter(pShape1, pShape2);
    saveShapeToShapeRel(pShape1, pShape2, testedRel);

    return { testedRel, false };
}

void ContourHierarchyImpl::calcShapeToNearShapes(Curve* pShape)
{
    std::vector<Curve*> nearShapes;
    findNearShapes(pShape, nearShapes);

    // try near shapes from small to big, so that we can find direct father quickly.
    // If succeed, abort.
    sortShapesByBoxArea(nearShapes, pShape);

    for (auto& pNearShape : nearShapes)
    {
#if DEBUG
        int uid1 = pShape->getUid();
        int uid2 = pNearShape->getUid();

        if ( (uid1 == 11 && uid2==12)|| (uid2 == 11 && uid1==12) )
        {
            int a = 8;
        }
#endif

        auto result = calcShapesRel(pShape, pNearShape);
        ShapeRel shapeIntersectType = result.first;

        if (bool tested = result.second)
        {
            // don't add son/father again
            continue;
        }

        if (shapeIntersectType == SHAPE_REL_COVER)
        {
            addSon(pShape, pNearShape);
            addFather(pNearShape, pShape);
        }
        else if (shapeIntersectType == SHAPE_REL_WITHIN)
        {
            addSon(pNearShape, pShape);
            addFather(pShape, pNearShape);

            // it is good enough to find one father, don't find more fathers.
            break;
        }
    }
}

// adjust shape to shape relation in the multi layer vector, so the first layer is out layer, the second is inner, the third is outter, and so on.
void ContourHierarchyImpl::adjustRelationTree()
{
    LOG_INFO("Started");

    m_byLayershapes.clear();

    std::set<Curve*, ShapeAreaComparator> oneLayer{ m_shapes.begin(), m_shapes.end() };
    m_byLayershapes.push_back(oneLayer);

    // split shapes by layer.
    int testLevel = 0;
    int nTry = 0;
    while (true)
    {
        bool anyoneHasFatherInCurrentLayer = false;
        auto& currentLayer = m_byLayershapes[testLevel];

        std::set<Curve*, ShapeAreaComparator> nextLayer;
        for (auto it = currentLayer.begin(); it != currentLayer.end();)
        {
            auto pShape = *it;

            // has a father
            auto& fathers = m_shapeFullInfoMap[pShape]->fathers;
            bool foundFatherInCurrentLayer = false;
            for (auto& father : fathers)
            {
                auto posFather = currentLayer.find(father);
                // father is in current layer, so move it to the next layer
                if (posFather != currentLayer.end())
                {
                    auto pos = currentLayer.find(pShape);
                    if (pos != currentLayer.end())
                    {
                        it = currentLayer.erase(pos);
                        nextLayer.insert(pShape);
                        foundFatherInCurrentLayer = true;
                        anyoneHasFatherInCurrentLayer = true;
                        break;
                    }
                }
            }

            if (!foundFatherInCurrentLayer)
            {
                ++it;
            }
        }

        if (!anyoneHasFatherInCurrentLayer)
        {
            break;
        }
        m_byLayershapes.push_back(nextLayer);
        testLevel++;
        nTry++;

        if (nTry > 1000)
        {
            LOG_WARNING("Too many iterations (" << nTry << "), potential infinite loop");
            break;
        }
    }

    // assign level num to shapes
    for (size_t i = 0; i < m_byLayershapes.size(); i++)
    {
        auto& layer = m_byLayershapes[i];

        for (auto& pShape : layer)
        {
            if (!pShape)
            {
                LOG_WARNING("Null shape in layer " << i);
                continue;
            }

            auto& fathers = m_shapeFullInfoMap[pShape]->fathers;
            auto& sons = m_shapeFullInfoMap[pShape]->sons;

            pShape->iChildLevel = sons.size() > 0 ? i + 1 : -1;
            pShape->iParentLevel = fathers.size() > 0 ? i - 1 : -1;
        }
    }

    LOG_INFO("Completed, created " << m_byLayershapes.size() << " layers in " << nTry << " iterations");

    //printResult(m_byLayershapes, m_edgeTree, nEdgeSearch1, nEdgeSearch2);
}

// build shape search tree considering offset.
void ContourHierarchyImpl::buildShapeTree(std::vector<Curve*>& shapes)
{
    for (auto& pShape : shapes)
    {
        CRectEx rect = pShape->CalcRect();
        double minPt[2] = { static_cast<double>(rect.Xmin), static_cast<double>(rect.Ymin) };
        double maxPt[2] = { static_cast<double>(rect.Xmax), static_cast<double>(rect.Ymax) };

        m_shapeTree.Insert(minPt, maxPt, pShape);

        auto pShapeFullInfo = new ShapeFullInfo();
        pShapeFullInfo->b.minX = minPt[0];
        pShapeFullInfo->b.minY = minPt[1];
        pShapeFullInfo->b.maxX = maxPt[0];
        pShapeFullInfo->b.maxY = maxPt[1];
        m_shapeFullInfoMap[pShape] = pShapeFullInfo;
    }
}

// build edge search tree considering offset.
void ContourHierarchyImpl::buildEdgeTree(Curve* pShape)
{
    auto eles = pShape->GetEleList();
    int nLen = eles.size();

    for (int i = 0; i < nLen; i++)
    {
        auto pEdge = eles.at(i);
        MBBox b = GeoUtility::getElementBox(pEdge);

        double minPt[2] = { b.minX, b.minY };
        double maxPt[2] = { b.maxX, b.maxY };

        auto pEdgeInfo = new EdgeInfo{ pEdge, b, pShape };
        m_edgeInfoMap[pEdge] = pEdgeInfo;

        m_edgeTree.Insert(minPt, maxPt, pEdgeInfo);
    }
}

// if there is no edge intersection for two shapes, we need to check whether one point of shape A is in shape B.
ShapeRel ContourHierarchyImpl::reCalcShapesRelWhenNoEdgeInter(Curve* pShape1, Curve* pShape2)
{
    if (!pShape1 || !pShape2)
    {
        LOG_ERROR("Called with null shape pointer");
        return SHAPE_REL_DISJOINT;
    }

    // two boxes interact, but no real edge-edge interaction, we need to check which contains which.
    /* A ______         _______      D  ___________________
    *    |    |    C    |     |         |                 *|
    *    |    |    /\   |     |         |               * *|
    *    |    |   /__\  |     |         |    E         *  *|
    *    |    |_________|     |         |    *********   * |
    *    |        ____        |         |   *           *  |
    *    |       | B  |       |         |  *    *******    |
    *    |       |____|       |         | *  **            |
    *    |____________________|         |*_________________|
    */

    MBBox box1 = GeoUtility::getCurveBox(pShape1);
    MBBox box2 = GeoUtility::getCurveBox(pShape2);

    MBBoxRel boxRel = GeoUtility::calcBoxRel(box1, box2);

    Curve* pLocalShape1 = pShape1;
    Curve* pLocalShape2 = pShape2;
    if (boxRel == BOX_REL_COVER)
    {
        pLocalShape1 = pShape2;
        pLocalShape2 = pShape1;
    }

    bool bClosed = pLocalShape2->IsClosed();

    ShapeRel resultRel = SHAPE_REL_DISJOINT;

    auto eles = pLocalShape1->GetEleList();
    int nLen = eles.size();

    int idx = 0;
    while (idx < nLen)
    {
        int localIdx = nLen > idx + 1 ? idx + 1 : idx;
        auto pt = eles.at(localIdx)->GetFirstPoint();

        if (boxRel == BOX_REL_COVER)
        {
#if PRINT_FOR_PT_IN_POLY
            printForPtInPoly(pShape1, pShape2, box1, box2, boxRel);
#endif

            PointToShapeRel ptRel = POINT_SHAPE_REL_UNKNOWN;

            if (bClosed)
            {
                ptRel = calcPointShapeRel(pt, pLocalShape2);
            }

            if (ptRel == POINT_SHAPE_REL_IN)
            {
                // example: A to B
                resultRel = SHAPE_REL_WITHIN;
                break;
            }
            if (ptRel == POINT_SHAPE_REL_OUT)
            {
                // example: A to C
                resultRel = SHAPE_REL_DISJOINT;
                break;
            }
        }
        else if (boxRel == BOX_REL_WITHIN)
        {
#if PRINT_FOR_PT_IN_POLY
            printForPtInPoly(pShape1, pShape2, box1, box2, boxRel);
#endif
            PointToShapeRel ptRel = POINT_SHAPE_REL_UNKNOWN;

            if (bClosed)
            {
                ptRel = calcPointShapeRel(pt, pLocalShape2);
            }

            if (ptRel == POINT_SHAPE_REL_UNKNOWN)
            {
                idx++;
                continue;
            }

            if (ptRel == POINT_SHAPE_REL_IN)
            {
                // example: B to A
                resultRel = SHAPE_REL_WITHIN;
                break;
            }
            if (ptRel == POINT_SHAPE_REL_OUT)
            {
                // example: C to A
                resultRel = SHAPE_REL_DISJOINT;
                break;
            }
        }
        else if (boxRel == BOX_REL_SAME)
        {
#if PRINT_FOR_PT_IN_POLY
            printForPtInPoly(pShape1, pShape2, box1, box2, boxRel);
#endif

            // need iterate
            PointToShapeRel ptRel = calcPointShapeRel(pt, pLocalShape2);

            if (ptRel == POINT_SHAPE_REL_IN)
            {
                // example: E to D
                resultRel = SHAPE_REL_WITHIN;
                break;
            }
            if (ptRel == POINT_SHAPE_REL_OUT)
            {
                // example: D to E
                resultRel = SHAPE_REL_COVER;
                break;
            }
        }
        else
        {
            //int a = 1;
        }
        idx++;
    }

    if (boxRel == BOX_REL_COVER)
    {
        resultRel = GeoUtility::reverseShapeRel(resultRel);
    }

    return resultRel;
}

/* calc point to shape relation
   pre-conditions:
   1. edges of the shape are on m_edgeTree
   2. shape is closed
   3. shape has no dangling edges
*/
PointToShapeRel ContourHierarchyImpl::calcPointShapeRel(MxPoint pt, Curve* pShape)
{
    if (!pShape)
    {
        LOG_ERROR("Called with null shape pointer");
        return POINT_SHAPE_REL_UNKNOWN;
    }

    double tol_search = 10;
    auto rect = pShape->CalcRect();
    double farAway = rect.Width() + 2;

    double minX = pt.x() - tol_search;
    double minY = pt.y() - tol_search;
    double maxX = pt.x() + farAway;
    double maxY = pt.y() + tol_search;

    double min[2] = { minX, minY };
    double max[2] = { maxX, maxY };

    std::vector<ElementBase*> nearEdges;
    //nPtRelSearch++;

    MBBox b1;
    b1.minX = min[0];
    b1.minY = min[1];
    b1.maxX = max[0];
    b1.maxY = max[1];
    getNearEdgesByY(m_shapeFullInfoMap[pShape]->yIntersectedEdgeMap, nearEdges, pShape, b1);

    nEdgeSearch2++;

    if (nearEdges.empty())
    {
        return POINT_SHAPE_REL_OUT;
    }

    MxPoint p1(pt.x(), pt.y());
    MxPoint p2(pt.x() + farAway, pt.y());
    std::vector<MxPoint> pointList{ p1, p2 };

    int nInter = 0;
    MxPoint interPt1;
    MxPoint interPt2;
    std::vector<std::pair<EdgeRel, MxPoint>> results;
    for (auto& pEdge : nearEdges)
    {
        MBBox b2 = GeoUtility::getElementBox(pEdge);

        MBBoxRel boxRel = GeoUtility::calcBoxRel(b1, b2);
        if (boxRel == BOX_REL_DISJOINT)
        {
            continue;
        }

        std::vector<MxPoint> interPts;

        bool allowInterPtAtStart = false;
        EdgeRel edgeRel = GeoUtility::calcRayEdgeRel(p1, p2, pEdge, allowInterPtAtStart, interPts);

        if (interPts.size() > 0 && (edgeRel == EdgeRel::EDGE_REL_INTERSECT_ONE || edgeRel == EdgeRel::EDGE_REL_ON_EDGE))
        {
            auto& interPt1 = interPts[0];
            std::pair<EdgeRel, MxPoint> result{ edgeRel, interPt1 };
            GeoUtility::saveEdgeInterResult(results, result);
        }
        else if (edgeRel == EdgeRel::EDGE_REL_INTERSECT_TWO || edgeRel == EdgeRel::EDGE_REL_INTERSECT_MANY)
        {
            double tolBig = 100;
            for (auto interPt : interPts)
            {
                std::pair<EdgeRel, MxPoint> result{ edgeRel, interPt };
                GeoUtility::saveEdgeInterResult(results, result, tolBig);
            }
        }
    }

    nInter = static_cast<int>(results.size());

    if (nInter == 2)
    {
        if (DRAWTYPE_CURVE == pShape->getDrawType())
        {
            if (auto pCurve = pShape)
            {
                auto localInterPt1 = results[0].second;
                auto localInterPt2 = results[1].second;

                int n = pCurve->GetEleListCount();
                for (int i = 0; i < n; i++)
                {
                    auto pEle = pCurve->GetEleListNode(i);

                    if (pEle->getElementType() != ELEMENT_POLYLINE)
                    {
                        continue;
                    }

                    auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

                    int nPt = pPolyline->GetPtListCount();
                    for (int j = 0; j < nPt - 1; j++)
                    {
                        auto p1 = pPolyline->GetPtListNode(j);
                        auto p2 = pPolyline->GetPtListNode(j + 1);

                        if ((GeoUtility::samePoint(p1, localInterPt1) && GeoUtility::samePoint(p2, localInterPt2)) ||
                            (GeoUtility::samePoint(p2, localInterPt1) && GeoUtility::samePoint(p1, localInterPt2)))
                        {
                            nInter = 1;
                        }
                    }
                }
            }
        }
    }

    if (nInter % 2 == 1)
    {
        return POINT_SHAPE_REL_IN;
    }

    if (results.size() == 2)
    {
        if (results[0].first == EdgeRel::EDGE_REL_ON_EDGE && results[1].first == EdgeRel::EDGE_REL_ON_EDGE)
        {
            return POINT_SHAPE_REL_UNKNOWN;
        }
    }

    return POINT_SHAPE_REL_OUT;
}

// sort shapes from small to big
void ContourHierarchyImpl::sortShapesByBoxArea(std::vector<Curve*>& shapes)
{
    for (size_t i = 0; i < shapes.size(); i++)
    {
        Curve* pShape1 = shapes[i];

        for (size_t j = i + 1; j < shapes.size(); j++)
        {
            Curve* pShape2 = shapes[j];

            bool ok1 = isAreaLessThanLocal(pShape1, pShape2);
            bool ok2 = isAreaLessThanLocal(pShape2, pShape1);
            if (ok1 == ok2)
            {
                //int a = 1;
            }
        }
    }

    auto visitor = [](Curve* pShape1, Curve* pShape2) { return isAreaLessThanLocal(pShape1, pShape2); };
    std::sort(shapes.begin(), shapes.end(), visitor);
}

// if there is any bigger shape, sort shapes from small to big,
// if there is no bigger shape, sort shapes from big to small,
// so that we can find shape whose area is close enough as mine.
//
// caution: if area comparison fails, for example, if we consider  the area of grandfather is less than that of the grandson,
// then it will calc shape rel for grandfather with grandson, and consider the grandson as son.
void ContourHierarchyImpl::sortShapesByBoxArea(std::vector<Curve*>& shapes, Curve* pCurrentShape)
{
    bool foundBiggerArea = false;

    for (auto& pShape : shapes)
    {
        if (pCurrentShape && !foundBiggerArea && isAreaLessThanLocal(pCurrentShape, pShape))
        {
            foundBiggerArea = true;
        }
    }

    auto visitor = [foundBiggerArea](Curve* pShape1, Curve* pShape2)
        {
            return foundBiggerArea ? isAreaLessThanLocal(pShape1, pShape2) : isAreaLessThanLocal(pShape2, pShape1);
        };

    std::sort(shapes.begin(), shapes.end(), visitor);
}

void ContourHierarchyImpl::addSon(Curve* idShape, Curve* idSon)
{
    m_shapeFullInfoMap[idShape]->sons.push_back(idSon);
}

void ContourHierarchyImpl::addFather(Curve* idShape, Curve* idFather)
{
    m_shapeFullInfoMap[idShape]->fathers.push_back(idFather);
}

std::vector<Curve*> ContourHierarchyImpl::getSons(Curve* idShape)
{
    auto sons = m_shapeFullInfoMap[idShape]->sons;
    return sons;
}

std::vector<Curve*> ContourHierarchyImpl::getFathers(Curve* idShape)
{
    auto fathers = m_shapeFullInfoMap[idShape]->fathers;
    return fathers;
}

bool ContourHierarchyImpl::isGrandFatherOneTry(Curve* pShape1, Curve* pShape2)
{
    if (!pShape1 || !pShape2)
    {
        return false;
    }

    if (m_shapeFullInfoMap[pShape1]->toOtherShapeRelMap[pShape2] == SHAPE_REL_DISTANCE_RELATIVE)
    {
        return true;
    }

    return false;
}

bool ContourHierarchyImpl::isGrandFatherRecursive(Curve* pAncestor, Curve* pOffspring)
{
    if (isGrandFatherOneTry(pAncestor, pOffspring))
    {
        return true;
    }

    auto sonsOfAncestor = (m_shapeFullInfoMap)[pAncestor]->sons;
    for (auto& sonOfAncestor : sonsOfAncestor)
    {
        bool ok = isGrandFatherRecursive(sonOfAncestor, pOffspring);
        if (ok)
        {
            return true;
        }

        auto fathersOfOffspring = (m_shapeFullInfoMap)[pOffspring]->fathers;
        for (auto& fatherOfOffspring : fathersOfOffspring)
        {
            bool ok = isGrandFatherRecursive(sonOfAncestor, fatherOfOffspring);
            if (ok)
            {
                return true;
            }
        }
    }

    return false;
}

// if A covers B, B covers C, then A and C are distance relatives.
bool ContourHierarchyImpl::isDistanceRelative(Curve* pShape1, Curve* pShape2)
{
    if (isAreaLessThanLocal(pShape1, pShape2) && isGrandson(pShape1, pShape2))
    {
        return true;
    }

    if (isAreaLessThanLocal(pShape2, pShape1))
    {
        if (isGrandFather(pShape1, pShape2))
        {
            return true;
        }
    }

    return false;
}

bool ContourHierarchyImpl::isGrandson(Curve* pShape1, Curve* pShape2)
{
    auto fathersOfShape1 = m_shapeFullInfoMap[pShape1]->fathers;
    auto sonsOfShape2 = m_shapeFullInfoMap[pShape2]->sons;

    for (auto& fatherOfShape1 : fathersOfShape1)
    {
        if (std::find(sonsOfShape2.begin(), sonsOfShape2.end(), fatherOfShape1) != sonsOfShape2.end())
        {
            return true;
        }
    }

    return false;
}

bool ContourHierarchyImpl::isGrandFather(Curve* pShape1, Curve* pShape2)
{
    // case 1 :
    auto rect1 = pShape1->CalcRect();
    auto box1 = GeoUtility::rectToMBBox(rect1);

    auto& fathersOfShape2 = m_shapeFullInfoMap[pShape2]->fathers;

    for (auto father : fathersOfShape2)
    {
        if (father == pShape1)
        {
            continue;
        }

        auto rect2 = father->CalcRect();
        auto box2 = GeoUtility::rectToMBBox(rect2);

        MBBoxRel boxRel = GeoUtility::calcBoxRel(box1, box2);
        if (boxRel == BOX_REL_COVER) // don't save in m_testedContourRelMap to make it too big to search.
        {
            return true;
        }
    }

    // case 2 : son of shape1 is father of shape2
    auto& sonsOfShape1 = m_shapeFullInfoMap[pShape1]->sons;
    for (auto& sonOfShape1 : sonsOfShape1)
    {
        if (std::find(fathersOfShape2.begin(), fathersOfShape2.end(), sonOfShape1) != fathersOfShape2.end())
        {
            return true;
        }
    }

    // case 3 : ancestor and offspring
    Curve* pAncestor = pShape1;
    Curve* pOffspring = pShape2;

    bool status = isGrandFatherRecursive(pAncestor, pOffspring);

    return status;
}

// use coordinate y as key to get corresponding close shapes.
// from shape1 : intersectedEdgeMap,
// from shape2 (pShape): nearEdges
void ContourHierarchyImpl::getNearEdgesByY(std::unordered_map<int, std::vector<EdgeInfo*>>& intersectedEdgeMap,
    std::vector<ElementBase*>& nearEdges, Curve* pShape, MBBox& b)
{
    // accuracy : 1 mm
    int start = static_cast<int>(b.minY / DATA_UNIT);

    std::vector<EdgeInfo*> validEdgeInfos;

    if (intersectedEdgeMap.find(start) != intersectedEdgeMap.end())
    {
        const std::vector<EdgeInfo*>& edgeInfos = intersectedEdgeMap[start];

        for (auto& pEdgeInfo2 : edgeInfos)
        {
            if (pEdgeInfo2->pShape != pShape)
            {
                continue;
            }

            validEdgeInfos.push_back(pEdgeInfo2);
        }
    }

    if (validEdgeInfos.size() > 0)
    {
        for (auto& pEdgeInfo2 : validEdgeInfos)
        {
            MBBox& b2 = pEdgeInfo2->b;
            MBBoxRel boxRel = GeoUtility::calcBoxRel(b, b2);
            if (boxRel != BOX_REL_DISJOINT)
            {
                nearEdges.push_back(pEdgeInfo2->pEdge);
            }
        }

        return;
    }

    std::vector<EdgeInfo*> edgeInfos;
    auto visitor = [&edgeInfos, pShape](EdgeInfo* pEdgeInfo2)
        {
            if (pEdgeInfo2->pShape == pShape)
            {
                edgeInfos.push_back(pEdgeInfo2);
            }
            return true;
        };

    int startY = start * DATA_UNIT;
    int endY = (start + 1) * DATA_UNIT;

    double min[2] = { b.minX, startY };
    double max[2] = { b.maxX, endY };
    m_edgeTree.Search(min, max, visitor);

    for (auto info : edgeInfos)
    {
        auto pEdge = info->pEdge;
        nearEdges.push_back(pEdge);
    }

    intersectedEdgeMap[start] = edgeInfos;
}

#if 0
void ContourHierarchyImpl::clearOldInfoForMovedShape(Curve* pShape)
{
    MBBox oldBox = m_shapeFullInfoMap[pShape]->b;

    double oldMin[2] = { oldBox.minX, oldBox.minY };
    double oldMax[2] = { oldBox.maxX, oldBox.maxY };

    double newMin[2];
    double newMax[2];
    getMinMaxFromShape(pShape, newMin, newMax);

    MBBox newBox;
    newBox.minX = newMin[0];
    newBox.minY = newMin[1];
    newBox.maxX = newMax[0];
    newBox.maxY = newMax[1];

    // in case the shape is not moved.
    MBBoxRel boxRel = GeoUtility::calcBoxRel(oldBox, newBox);
    if (boxRel == BOX_REL_SAME)
    {
        return;
    }

    double movedX = newBox.maxX - oldBox.maxX;
    double movedY = newBox.maxY - oldBox.maxY;

    // 1. update shape tree
    // 1.1 remove the old one
    m_shapeTree.Remove(oldMin, oldMax, pShape);
    // 1.2 add the new one
    m_shapeTree.Insert(newMin, newMax, pShape);

    // 2. update edge tree
    for (auto& edge : pShape->m_ElementList)
    {
        EdgeInfo* pEdgeInfo = m_edgeInfoMap[&edge];
        MBBox oldEdgeBox = pEdgeInfo->b;
        // 2.1 remove the old one
        m_edgeTree.Remove(oldMin, oldMax, pEdgeInfo);

        MBBox newEdgeBox = oldEdgeBox;
        newEdgeBox.minX += movedX;
        newEdgeBox.minY += movedY;
        newEdgeBox.maxX += movedX;
        newEdgeBox.maxY += movedY;

        // 2.2 add the new one
        pEdgeInfo->b = oldEdgeBox;
        double minPt[2] = { newEdgeBox.minX, newEdgeBox.minY };
        double maxPt[2] = { newEdgeBox.maxX, newEdgeBox.maxY };
        m_edgeTree.Insert(minPt, maxPt, pEdgeInfo);
    }

    // 3. update edge infos : no need
    //std::map<ElementBase *, EdgeInfo*> m_edgeInfoMap;

    // 4. clear fathers, sons and maps.
    ShapeFullInfo* pShapeFullInfo = m_shapeFullInfoMap[pShape];
    pShapeFullInfo->fathers.clear();
    pShapeFullInfo->sons.clear();
    pShapeFullInfo->toOtherShapeRelMap.clear();
    pShapeFullInfo->yIntersectedEdgeMap.clear();
}

void ContourHierarchyImpl::calcNewInfoForMovedShape(Curve* pShape)
{
    // 1. re-calculate shape-shape relation for the moved shape.
    // update contour's fathers and sons
    // update contour relation
    calcShapeToNearShapes(pShape);
}
#endif

void ContourHierarchyImpl::saveShapeToShapeRel(Curve* id1, Curve* id2, ShapeRel rel)
{
    m_shapeFullInfoMap[id1]->saveToShapeRel(id2, rel);
    auto reversedRel = GeoUtility::reverseShapeRel(rel);
    m_shapeFullInfoMap[id2]->saveToShapeRel(id1, reversedRel);
}