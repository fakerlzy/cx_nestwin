#ifndef SORT_ALGO_H
#define SORT_ALGO_H

#include <string>
#include <QList>

#include "DataBasic/CDraw.h"
#include "DataBasic/LayerInfo.h"

#include "DataAlgorithm_global.h"

class LayerInfo;
class CDraw;

struct ParametersOfSort
{
    int nEnablePieceOutsideSort = -1;

    //零件间排序类型 0.栅格排序 1.局部空移最短路径 2.小图优先 3.从内到外 4.从左到右 5.从右到左 6.从上到下
    //7.从下到上  8.顺时针  9.逆时针
    int nPieceOutsideSortType = -1;

    //使能零件内排序
    int nEnablePieceInsideSort = -1;

    //零件内排序类型 0.网格排序 1.局部空移最短路径 2.小图优先 3.从内到外 4.从左到右 5.从右到左 6.从上到下
    //7.从下到上  8.顺时针  9.逆时针
    int nPieceInsideSortType = -1;

    //禁止改变切割方向 0.不禁止  1.禁止
    int nDisableChangeCutDir = -1;

    //使能优化起点 -针对外轮廓
    int nSmartSortOutsideFrame = -1;

    //使能优化起点 -针对内轮廓
    int nSmartSortInsideFrame = -1;

    //栅格排序参数 划分方向 0.水平 1.垂直
    int nGridSortDir = -1;

    //栅格排序参数 区域间距
    double dGridSortZoneSize = -1;

    //栅格排序参数 路径类型 0.迂回 1.Z字型
    int nGridSortRouteStyle = -1;

    //栅格排序参数 间隔切割
    int nEnableIntervalCut = -1;

    //零件排序使能图层顺序
    int nEnableLayerPieceSort = -1;

    //非加工图层禁止排序
    int nUnprocessedDisableSort = 1;

    //排序后把群组和零件打散成曲线
    int m_nEnableSortExtract = 1;

    //修改起点模式 0.蛙跳修改起点  1.避障修改起点
    int m_nChangeStartPtType = 0;
    // 是否考虑内外模
    bool bUseHierarchy = true;

    LayerInfo* pLayerInfo = nullptr;
};

enum SORT_METHOD : uint8_t
{
    SORT_NONE,
    SORT_SMART,
    SORT_LATTICE, // 栅格
    SORT_GRID, // 网格
    SORT_KNIFE, // 刀模
    SORT_NEAREST, // 最短空程
    SORT_SMALL_FIRST, // 小图优先
    SORT_INNER_FIRST, // 从内到外
    SORT_LEFT_TO_RIGHT, // 从左到右
    SORT_RIGHT_TO_LEFT,
    SORT_TOP_TO_BOT,
    SORT_BOT_TO_TOP,
    SORT_MATRIX,
    SORT_CW,
    SORT_CCW,
    SORT_MANUAL,
};

class SortAlgoImpl;

DATA_ALGORITHM_EXPORT class SortAlgo
{
public:
    SortAlgo(const std::vector<CDraw*>& shapes);

    void setParameters(const ParametersOfSort& param);

    ParametersOfSort getParameters() const;

    std::vector<CDraw*> sort(SORT_METHOD sortMethod);

private:
    std::shared_ptr<SortAlgoImpl> pImpl;
};

bool DATA_ALGORITHM_EXPORT sort(QList<CDraw*>& shapeList, const ParametersOfSort& parameters, const std::string& sortMethod);
bool DATA_ALGORITHM_EXPORT sort(std::vector<CDraw*>& shapeList, const ParametersOfSort& parameters, const std::string& sortMethod);

uint64_t DATA_ALGORITHM_EXPORT sortProgress();
QList<CDraw*> DATA_ALGORITHM_EXPORT getShapeList();

#endif // SORT_ALGO_H
