#include "basic_placement_rules.h"


//
bool BasicPlacementRules::isLeftBottom(double cur_area, double old_area, Clipper2Lib::Point64 curP, Clipper2Lib::Point64 oldP)
{
    if (cur_area <= old_area)
    {
        if (curP.x < oldP.x && curP.y < oldP.y)
        {
            return true;
        }
        else if (curP.x < oldP.x || curP.y < oldP.y)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}

bool BasicPlacementRules::isRightTop(double cur_area, double old_area, Clipper2Lib::Point64 curP, Clipper2Lib::Point64 oldP)
{
    if (cur_area < old_area)
    {
        if (curP.x > oldP.x || curP.y > oldP.y) { return true; }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}
