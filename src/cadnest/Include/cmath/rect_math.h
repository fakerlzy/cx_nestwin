#ifndef RECT_MATH_H
#define RECT_MATH_H
#include<vector>
#include "clipper2/clipper.h"
#include"global.h"
/**
 * @brief 主要用于“左底规则”的指标计算
 */
class DLL_EXPORT RectMath
{
private:
    //左上角坐标，统一于Qt基本坐标系
    int64_t m_x;
    int64_t m_y;
    int64_t m_width;
    int64_t m_height;
public:
    RectMath(int64_t x, int64_t y, int64_t width, int64_t height);
    RectMath();
    ~RectMath();
    std::vector<int64_t> getRect();
    int64_t getWidth();
    int64_t getX();
    int64_t getY();
    int64_t getHeight();
    int64_t getArea();

    /**
     * @brief 获取中心点坐标
     * @return (cx,cy)
     */
    Clipper2Lib::Point64 getCenterPoint();
    /**
     * @brief 获取空间坐标位置信息
     *
     * @return  从左上角顶点起依次逆时针
     */
    Clipper2Lib::Path64 getSpatialData();

    Clipper2Lib::Path64 translateRect(int64_t dx, int64_t dy);

    Clipper2Lib::Path64 rotateRect(double angle);

    static RectMath getPolygonRect(Clipper2Lib::Paths64 polys);

    static RectMath getPolygonRect(Clipper2Lib::Path64 poly);
};
#endif
