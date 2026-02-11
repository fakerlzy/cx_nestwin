#include "EdgeCutAlgo.h"
#include "enhanced_logging.h"

// 名称：裁剪
// 生效：Hover时生效
//
// 原则：
// 1.只能裁剪非组的线
// 2.可裁剪被交点打断的一段线
// 3.可裁剪闭合多段线的一段(该段与其它线相交于端点时), 不可裁剪开放多段线

class EdgeCutAlgo
{
public:
    std::vector<ElementBase*> cutEdge(ElementBase* pEdge, MxPoint pt);
};

std::vector<ElementBase*> EdgeCutAlgo::cutEdge(ElementBase* pEdge, MxPoint pt)
{
    return std::vector<ElementBase*>();
}

std::vector<ElementBase*> cutEdge(ElementBase* pEdge, MxPoint pt)
{
    return std::vector<ElementBase*>();
}