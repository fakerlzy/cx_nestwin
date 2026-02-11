#include "EdgeCombineAlgo.h"
#include "enhanced_logging.h"

// 名称：合并相连线
// 生效：Select时生效
//
// 原则：
// 1.从选择的线选择未封闭的
// 2.结果为组（多段线，或线弧混合）

class EdgeCombineAlgo
{
public:
    std::vector<ElementBase*> combine(std::vector<ElementBase*> pEdge);
};

std::vector<CDraw*> combine(QList<CDraw*>& curves, MxPoint p1, MxPoint p2)
{
    return std::vector<CDraw*>();
}

std::vector<ElementBase*> EdgeCombineAlgo::combine(std::vector<ElementBase*> pEdge)
{
    EdgeCombineAlgo eca;
    //eca.combine();

    std::vector<ElementBase*> result;
    return result;
}