#ifndef RECT_MATH_H
#define RECT_MATH_H
#include "clipper2/clipper.h"
/**
 * @brief 计算和获取凸包的参数，用于规则的执行指标
 * 凸包更小，凸包更近似于矩形--利于余料利用等指标
 */
class HullMath
{
public:
    HullMath();
    ~HullMath();

private:
    Clipper2Lib::Path64 outline = {};  //凸包可用单条完整多段线描述
};

#endif // !rect_math_h
