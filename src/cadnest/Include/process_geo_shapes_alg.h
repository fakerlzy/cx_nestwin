#ifndef PROCESS_GEO_SHAPES_ALG_H
#define PROCESS_GEO_SHAPES_ALG_H
#include"global.h"
/**
 * @brief 用于简化图形、减少计算量
 *
 */
#include "clipper2/clipper.h"
class DLL_EXPORT ProcessGenmetricShapesAlg
{
private:

public:
    ProcessGenmetricShapesAlg();
    ~ProcessGenmetricShapesAlg();

    /**
   * @brief 计算两个点之间的距离平方。
   * 给定两个点，使用平方距离公式计算它们之间的距离的平方值。
   * @param p1 第一个点。
   * @param p2 第二个点。
   * @return 两点之间距离的平方值。
   */
    double getSqDist(Clipper2Lib::Point64 p1, Clipper2Lib::Point64 p2);

    /**
     * @brief 计算点到线段的距离平方。
     *
     * 给定一个点和一条线段（由两个点定义），计算该点到线段的距离的平方值。
     *
     * @param p 要计算距离的点。
     * @param p1 线段的第一个端点。
     * @param p2 线段的第二个端点。
     * @return 点到线段距离的平方值。
     */
    double getSqSegDist(Clipper2Lib::Point64 p, Clipper2Lib::Point64 p1, Clipper2Lib::Point64 p2);

    /**
     * @brief 基于径向距离进行多边形简化。
     *
     * 使用给定的点向量和平方容差进行简化操作，返回简化后的点向量。
     *
     * @param points 要简化的点向量，表示多边形的顶点。
     * @param sqTolerance 平方容差值，用于控制简化的程度。
     * @return 简化后的点向量。
     */
    Clipper2Lib::Path64 simplifyRadialDist(Clipper2Lib::Path64, double& sqTolerance);

    /**
     * @brief 执行 Douglas-Peucker 算法的一步。
     *
     * 这是 Douglas-Peucker 算法的内部步骤，用于递归地简化点向量。
     *
     * @param points 要简化的点向量。
     * @param first 起始索引。
     * @param last 结束索引。
     * @param sqTolerance 平方容差值。
     * @param simplified 存储简化后的点向量的容器。
     */
    void simplifyDPStep(Clipper2Lib::Path64, size_t first, size_t last, double& sqTolerance, Clipper2Lib::Path64& simplified);

    /**
     * @brief 使用 Douglas-Peucker 算法进行多边形简化。
     *
     * 给定一个点向量和平方容差，应用 Douglas-Peucker 算法进行简化操作，返回简化后的点向量。
     *
     * @param points 要简化的点向量。
     * @param sqTolerance 平方容差值。
     * @return 简化后的点向量。
     */
    Clipper2Lib::Path64 simplifyDouglasPeucker(Clipper2Lib::Path64 points, double& sqTolerance);

    /**
     * @brief 结合两种算法实现多边形简化，并可选择最高质量模式。
     *
     * 使用两种不同的简化算法结合起来对多边形进行简化，并可根据需要选择最高质量的简化模式。
     *
     * @param points 要简化的点向量。
     * @param tolerance 容差值，用于控制简化的程度。
     * @param highestQuality 是否选择最高质量的简化模式，默认为 false。
     */
    void simplifyPolygon(Clipper2Lib::Path64& points, double& tolerance, bool highestQuality);
};

#endif
