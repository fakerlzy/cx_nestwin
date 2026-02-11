#ifndef BASIC_PLACEMENT_RULES_H
#define BASIC_PLACEMENT_RULES_H
#include"global.h"
#include <cstdint>
#include "clipper2/clipper.h"
/**
 * @brief 基本规则用于确定零件在当前情况下的放置位置
 */
class DLL_EXPORT BasicPlacementRules
{
public:


    static bool isLeftBottom(double cur_area, double old_area, Clipper2Lib::Point64 curP, Clipper2Lib::Point64 oldP);

    static bool isRightTop(double cur_area, double old_area, Clipper2Lib::Point64 curP, Clipper2Lib::Point64 oldP);

private:
};
#endif
