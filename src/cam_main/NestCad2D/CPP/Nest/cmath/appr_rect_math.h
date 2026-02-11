#ifndef APPR_RECT_MATH_H
#define APPR_RECT_MATH_H

#include "clipper2/clipper.h"
#include "rect_math.h"
#include"global.h"
/**
 * @brief Approximate Rectangle
 * 用于判别当前的排样结果的形态,在面积相同
 * 的情况下更方便余料利用的容器；（要求排样
 * 结果是矩形或者近似矩形）
 *      __________
 *     |          |
 *     |          |____
 *     |               |
 *     |_______________|
 */
class DLL_EXPORT ApprRectMath
{
public:
    ApprRectMath();
    ~ApprRectMath();
    ApprRectMath(const ApprRectMath& other);
    ApprRectMath& operator=(const ApprRectMath& other);
    ApprRectMath(Clipper2Lib::Path64 outline);
    ApprRectMath(Clipper2Lib::Paths64 outline);

    void setRectMath(RectMath data);
    void set_dVector(Clipper2Lib::Point64 data);
    Clipper2Lib::Point64 get_dVector();
    void addDataTo_rVector(int64_t data);
    void addDataTo_rVector(std::vector<int64_t> data);
    std::vector<int64_t> get_rVector();

    static ApprRectMath& getBestSolution(std::vector<ApprRectMath>& data);

private:
    //rect相应指标
    RectMath rectIndex;
    Clipper2Lib::Point64 dVector;

    //通用矢量结果   <dx,dy,angle,isMirr>
    std::vector<int64_t> rVector;
};

#endif // !APPR_RECT_MATH_H
