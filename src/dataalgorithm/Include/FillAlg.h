#ifndef FILLALG_H
#define FILLALG_H

#include <QVector>
#include <QList>
#include "clipper2/clipper.h"

#include "DataAlgorithm_global.h"

using namespace Clipper2Lib;

class DATA_ALGORITHM_EXPORT FillAlg
{
public:
    FillAlg();

    //dkdx_表示雕刻算法单向扫描
    // 对外算法接口部分
    void dkdx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap);  //雕刻单向扫描
    void dkgx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap);  //雕刻单向扫描
    void gx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap);  //节约时间版 side填充与外轮廓边距 gap弓形自己的边距
    void gx2_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap); //从头到尾版 side填充与外轮廓边距 gap弓形自己的边距
    void hx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap); //side填充与外轮廓边距 gap回形自己的边距
    //内缩一圈
    void hx_single_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap);
    //外扩一圈
    void hx_single_exp(Paths64& in_paths, Paths64& out_paths, int side, int gap);
    void get_single_inner(Paths64& in_paths, Paths64& out_paths, int side);     //获取单层内轮廓，内缩则side为负

    void set_stub(int length) { m_stub = length; }
protected:
    //获取内缩外扩数据，side为负就输出内缩  正则输出外扩
    void get_inner(Paths64& in_paths, Paths64& out_paths, int side);
    // 算法的过程工具函数
    void outlineToPoint(int gap);

    // 下面四组函数用于将点连成线
    void dkgx_pointToPath(Paths64& paths);
    bool dkgx_searchPoint();
    void dkgx_addNextPoint(int i, int j);
    bool dkgx_getUpPoint();

    void dkdx_pointToPath(Paths64& paths);
    bool dkdx_searchPoint();
    void dkdx_addNextPoint(int i, int j);
    bool dkdx_getUpPoint();

    void pointToPath(Paths64& paths);
    bool searchPoint();
    void addNextPoint(int i, int j);
    bool getUpPoint();

private:
    // 私有变量，会在算法中用到
    int   m_stub = 40;     //弓型填充的短间距自动相连
    Path64 m_path;     //用于扫描路径优化的临时变量
    int   indexi;     //针对scanFill的i值
    int   indexj;     //针对scanFill的j值
    bool  isLtoR;     //标记当前弓形顺序

    Paths64 m_paths;                 //用于作为填充的临时变量
    QVector<QList<int64_t>> m_points;  //用于将轮廓打散为点的临时变量
    QVector<int64_t>    m_pointY;  //用于记录m_points的Y坐标
};

#endif // FILLALG_H
