#ifndef  _OBSTACLE_AVOID_
#define  _OBSTACLE_AVOID_

#include <vector>
#include <set>

#include "GeoUtility.h"
#include "RTree.h"
#include "DataAlgorithm_global.h"
class DATA_ALGORITHM_EXPORT ObstacleAvoidance
{
public:
    void setTree(RTree<Curve*, double, 2>& tree);
    void buildTree(std::vector<CDraw*>& curves);
    void execute(Curve* pCurve, std::vector<CDraw*>& drawList);

private:
    void findNearShapes(double minX, double minY, double maxX, double maxY, std::vector<Curve*>& nearShapes);
    Curve* findNearestCurve(Curve* pCurve, std::vector<Curve*>& nearCurves, std::set<Curve*>& usedCurveSet, CurvePtInfo& info1, CurvePtInfo& info2);

private:
    RTree<Curve*, double, 2> m_curveTree;
    std::set<CDraw*> m_shapeSet;
};

#endif // _OBSTACLE_AVOID_
