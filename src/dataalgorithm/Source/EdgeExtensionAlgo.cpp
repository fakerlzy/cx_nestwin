#include "EdgeExtensionAlgo.h"
#include "enhanced_logging.h"

// 名称：延伸
// 生效：Hover时生效
//
// 原则：
// 1.只能延伸到非组的线
// 2.鼠标离哪端近则延伸哪端
// 3.可以延伸线段，圆弧，多段线，不可延伸椭圆

class EdgeExtensionAlgo
{
public:
    ElementBase* extend(ElementBase* pEdge);
};

ElementBase* EdgeExtensionAlgo::extend(ElementBase* pEdge)
{
    return nullptr;
}

ElementBase* extendEdge(ElementBase* pEdge)
{
    if (!pEdge) {
        LOG_ERROR("pEdge is null in extendEdge");
        return nullptr;
    }
    
    LOG_INFO("extendEdge called");
    
    EdgeExtensionAlgo eea;
    auto result = eea.extend(pEdge);
    
    if (!result) {
        LOG_WARNING("extendEdge returned null result");
    } else {
        LOG_INFO("extendEdge completed successfully");
    }
    
    return result;
}