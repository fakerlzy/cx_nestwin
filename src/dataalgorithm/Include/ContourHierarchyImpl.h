#ifndef  _CONTOUR_HIERARCHY_IMPL_
#define  _CONTOUR_HIERARCHY_IMPL_

#pragma once

#include "RTree.h"

#include <vector>
#include <set>
#include <map>
#include<unordered_map>

#include "DataBasic/CCurve.h"
#include "DataBasic/ElementBase.h"
#include "GeoUtility.h"

#define N_NODE 32

static int nEdgeSearch1 = 0;
static int nEdgeSearch2 = 0;

/*
* necessary info of edge for searching in r-tree
* 边必要的相关信息。box和edge：用于挂载在r-tree上;
* 如果edge可以获取它的box，则此处不必有box字段
* pShape是pEdge所属的图形；如果pEdge和pShape可以互相索引，则此处无需存pShape
*/
struct EdgeInfo
{
    ElementBase* pEdge;
    MBBox b;
    Curve* pShape;
};

struct ShapeFullInfo
{
    Curve* pShape;
    MBBox b;

    std::vector<Curve*> fathers;
    std::vector<Curve*> sons;

    std::unordered_map<Curve*, ShapeRel> toOtherShapeRelMap;

    std::unordered_map<Curve*, std::vector<EdgeInfo*>> boxIntersectedEdgeMap;
    std::unordered_map<int, std::vector<EdgeInfo*>> yIntersectedEdgeMap;

    void saveToShapeRel(Curve* id, ShapeRel& rel);
};
#if 0
#endif

#if 0
template <typename ContainedT>
struct IntervalTypes
{
    using value_type = ContainedT;
    using interval_type = lib_interval_tree::interval <ContainedT>;
    using tree_type = lib_interval_tree::interval_tree <interval_type>;
    using iterator_type = typename tree_type::iterator;
};
#endif

static bool isAreaLessThanInner(Curve* pShape1, Curve* pShape2)
{
    int tol = 2;
    double ratio = DATA_UNIT / 10;//in case overflow

    auto rect1 = pShape1->CalcRect();
    auto rect2 = pShape2->CalcRect();

    int w1 = rect1.Width();
    int h1 = rect1.Height();
    int w2 = rect2.Width();
    int h2 = rect2.Height();

    if (abs(w1 - w2) < tol && abs(h1 - h2) < tol)
    {
        return pShape1 < pShape2;
    }

    if (w1 < w2 && h1 < h2)
    {
        return true;
    }

    w1 = w1 / ratio;
    h1 = h1 / ratio;
    w2 = w2 / ratio;
    h2 = h2 / ratio;

    double area1 = w1 * h1;
    double area2 = w2 * h2;
    if (area1 < area2 - tol)
    {
        return true;
    }

    if (abs(area1 - area2) < tol)
    {
        return pShape1 < pShape2;
    }

    return false;
}

static bool isAreaLessThanLocal(Curve* pShape1, Curve* pShape2)
{
    if (pShape1 == pShape2)
    {
        return false;
    }

    bool ok1 = isAreaLessThanInner(pShape1, pShape2);
    bool ok2 = isAreaLessThanInner(pShape2, pShape1);
    if (ok1 == ok2)
    {
        return pShape1 < pShape2;
    }

    return ok1;
}

struct ShapeAreaComparator
{
    bool operator()(Curve* pShape1, Curve* pShape2) const
    {
        return isAreaLessThanLocal(pShape1, pShape2);
    }
};

class ContourHierarchyImpl
{
public:
    ContourHierarchyImpl() {};
    ~ContourHierarchyImpl() {};

    void sort(std::vector<Curve*>& shapes);
    std::vector<std::set<Curve*>> sortToLayers(std::vector<Curve*>& shapes);

    std::vector<std::set<Curve*>> getLayers();
    std::vector<std::map<Curve*, std::vector<Curve*>>> getFatherToSonsMapByLayer();
    void calcFatherToSonsMapByLayer();

    std::map<Curve*, std::vector<Curve*>> getFatherMap();
    std::map<Curve*, std::vector<Curve*>> getSonMap();

#if 0
    void sort(std::vector<Curve >& shapes, const std::vector<int>& movedFlags);

    void moveAndSort(std::vector<Curve*>& shapes, std::vector<int>& shapeIndices);
    void clearInfos();

    int nPtRelSearch = 0;

private:
    // major functions

private:
    // minor functions

    void clearOldInfoForMovedShape(Curve* pShape);
    void calcNewInfoForMovedShape(Curve* pShape);

private:
    bool bHandleMovedShapeOnly = false;

    IntervalTypes <int>::tree_type m_edgeInfoIntervalTree;

#endif
    void sortContourInner();
    void adjustRelationTree();

    void buildShapeTree(std::vector<Curve*>& shapes);
    void buildEdgeTree(Curve* pShape);

    void findNearShapes(Curve* pShape, std::vector<Curve*>& nearShapes);
    void calcShapeToNearShapes(Curve* pShape);

    void sortShapesByBoxArea(std::vector<Curve*>& shapes);
    void sortShapesByBoxArea(std::vector<Curve*>& shapes, Curve* pCurrentShape);

    std::pair<ShapeRel, bool> calcShapesRel(Curve* pShape1, Curve* pShape2);

    void getNearEdgesByY(std::unordered_map<int, std::vector<EdgeInfo*>>& intersectedEdgeMap,
        std::vector<ElementBase*>& nearEdges, Curve* pShape, MBBox& b);

    void saveShapeToShapeRel(Curve* id1, Curve* id2, ShapeRel rel);

    void addSon(Curve* idShape, Curve* idSon);
    void addFather(Curve* idShape, Curve* idFather);

    std::vector<Curve*> getSons(Curve* idShape);
    std::vector<Curve*> getFathers(Curve* idShape);

    ShapeRel reCalcShapesRelWhenNoEdgeInter(Curve* pShape1, Curve* pShape2);

    PointToShapeRel calcPointShapeRel(MxPoint pt, Curve* pShape);

    bool isDistanceRelative(Curve* pShape1, Curve* pShape2);
    bool isGrandFatherOneTry(Curve* pShape1, Curve* pShape2);
    bool isGrandFatherRecursive(Curve* pAncestor, Curve* pOffspring);
    bool isGrandFather(Curve* pShape1, Curve* pShape2);
    bool isGrandson(Curve* pShape1, Curve* pShape2);

    RTree<Curve*, double, 2> getTree() { return m_shapeTree; }

private:
    std::map<ElementBase*, EdgeInfo*> m_edgeInfoMap;
    std::map<Curve*, ShapeFullInfo*> m_shapeFullInfoMap;

    std::vector<Curve*> m_shapes;
    RTree<Curve*, double, 2> m_shapeTree;
    RTree<EdgeInfo*, double, 2, double, N_NODE, N_NODE / 2> m_edgeTree;

    std::vector<std::set<Curve*, ShapeAreaComparator>> m_byLayershapes;
    std::vector<std::set<Curve*>> m_simpleByLayershapes;

    std::vector<std::map<Curve*, std::vector<Curve*>>> m_fatherToSonsMapByLayer;
};
#endif //_CONTOUR_HIERARCHY_IMPL_
