#ifndef COEDGEALGO_H
#define COEDGEALGO_H

#include "GeoUtility.h"

#include "DataBasic/CDraw.h"
#include "DataAlgorithm_global.h"
#include <qlist.h>

// 注意 :（根据bochu的行为）非完整矩阵（即每行零件数目都相同，每列数目都相同，且对齐摆放）,则只能走C字形轨迹
// note : unfull matrix could only walk in c snake style
enum CE_PATH_TYPE
{
    // C字型
    CE_STYLE_C_SNAKE,
    // 横平竖直
    CE_STYLE_ORTH,
    // 外框最先
    CE_STYLE_OUT_FIRST,
    // 外框最后
    CE_STYLE_OUT_LAST,
    // 逐个蛇形
    CE_STYLE_INDIVIDUAL_SNAKE,
    // 逐个阶梯
    CE_STYLE_INDIVIDUAL_LADDER
};

// co edge start postion
enum CE_StartPostion
{
    CE_RIGHT_TOP,
    CE_LEFT_TOP,
    CE_LEFT_BOT,
    CE_RIGHT_BOT,
};

class CoEdgeAlgoImpl;

// 通用共边算法参数
struct DATA_ALGORITHM_EXPORT UniversalCoEdgeParam {
    int tolerance = 100;           // 共边检测容差（微米）
    bool enableForNonRect = true;  // 允许非矩形共边
    bool useOptimizedPath = true;  // 使用优化路径
    int arcSegmentCount = 32;      // 圆弧离散化段数
};

class DATA_ALGORITHM_EXPORT CoEdgeAlgo
{
public:
    explicit CoEdgeAlgo();
    ~CoEdgeAlgo();

    // movable:
    CoEdgeAlgo(CoEdgeAlgo&& rhs) noexcept;
    CoEdgeAlgo& operator=(CoEdgeAlgo&& rhs) noexcept;

    // and copyable
    CoEdgeAlgo(const CoEdgeAlgo& rhs);
    CoEdgeAlgo& operator=(const CoEdgeAlgo& rhs);

    void setStartPos(CE_StartPostion pos);
    CE_StartPostion getStartPos();

    void setPathType(CE_PATH_TYPE type);
    CE_PATH_TYPE getPathType();

    void setOverCut(bool bOverCut);
    bool getOverCut();

    void setOverCutLen(int overCutLen);
    int getOverCutLen();

    bool calcCoEdge(QList<CDraw*>& shapes, QList<CDraw*>& paths);

    // 通用共边算法：支持任意形状的共边处理
    bool calcUniversalCoEdge(QList<CDraw*>& shapes, QList<CDraw*>& paths, 
                             const UniversalCoEdgeParam& param = UniversalCoEdgeParam());

    bool clearCoEdge(CDraw* pShape);

private:
    std::unique_ptr<CoEdgeAlgoImpl> m_pImpl;
};

#endif // COEDGEALGO_H
