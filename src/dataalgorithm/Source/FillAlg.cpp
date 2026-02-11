#include "FillAlg.h"
#include "enhanced_logging.h"

#include <clipper.simplify.hpp>
#include <clipper.offset.h>
#include <clipper.core.h>
#include <clipper.engine.h>

FillAlg::FillAlg()
{
}

void FillAlg::dkdx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    if (in_paths.empty())
    {
        LOG_WARNING("Input paths is empty");
        return;
    }

    if (gap <= 0)
    {
        LOG_ERROR("Invalid gap value: " << gap);
        return;
    }

    LOG_INFO("Called with " << in_paths.size() << " paths, side=" << side << ", gap=" << gap);

    //[1]设置小线段间距
    set_stub(0 * gap * 2);
    //[2]获取一个缩放后的轮廓
    get_inner(in_paths, m_paths, side);
    //[3]把轮廓打散成点
    outlineToPoint(gap);
    //[4]把散点连起来
    dkdx_pointToPath(out_paths);

    LOG_INFO("Generated " << out_paths.size() << " output paths");
}

void FillAlg::dkgx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    //[1]设置小线段间距
    set_stub(0 * gap * 2);

    //[2]获取一个缩放后的轮廓
    //get_inner(in_paths, m_paths, side);
    m_paths = in_paths;

    //[3]把轮廓打散成点
    outlineToPoint(gap);
    //[4]把散点连起来
    dkgx_pointToPath(out_paths);
}

void FillAlg::gx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    if (in_paths.empty())
    {
        LOG_WARNING("Input paths is empty");
        return;
    }

    if (gap <= 0)
    {
        LOG_ERROR("Invalid gap value: " << gap);
        return;
    }

    LOG_INFO("Called with " << in_paths.size() << " paths, side=" << side << ", gap=" << gap);

    //[1]设置小线段间距
    set_stub(gap * 2);
    //[2]获取一个缩放后的轮廓
    get_inner(in_paths, m_paths, side);
    //[3]把轮廓打散成点
    outlineToPoint(gap);
    //[4]把散点连起来
    pointToPath(out_paths);

    LOG_INFO("Generated " << out_paths.size() << " output paths");
}

void FillAlg::gx2_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    //[1]获取一个缩放后的轮廓
    get_inner(in_paths, m_paths, side);
    //[2]把轮廓打散成点
    outlineToPoint(gap);

    //[3]把散点连起来
    while (searchPoint()) {
        out_paths.push_back(m_path);
    }
}

void FillAlg::hx_fill_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    if (in_paths.empty())
    {
        LOG_WARNING("Input paths is empty");
        return;
    }

    if (gap <= 0)
    {
        LOG_ERROR("Invalid gap value: " << gap);
        return;
    }

    LOG_INFO("Called with " << in_paths.size() << " paths, side=" << side << ", gap=" << gap);

    //    Paths64 t_paths;
    //    get_inner(in_paths, out_paths, side);
    //    std::vector<int>::size_type count = 0;
    //    while (out_paths.size() > count) {
    //        // 更新计数
    //        count = out_paths.size();
    //        // 重新获取一次
    //        side += gap;
    //        get_inner(in_paths, t_paths, side);
    //        foreach (Path pt, t_paths) {
    //            out_paths<<pt;
    //        }
    //    }

    Paths64 t_paths;
    // 加入首轮廓
    side -= gap;
    get_inner(in_paths, t_paths, side);
    foreach(auto pt, t_paths) {
        pt.push_back(pt.at(0));
        out_paths.push_back(std::move(pt));
    }

    // 加入后续轮廓
    std::vector<int>::size_type count = 0;
    while (out_paths.size() > count) {
        // 更新计数
        count = out_paths.size();

        // 重新获取一次
        side -= gap;

        get_inner(in_paths, t_paths, side);

        foreach(auto pt, t_paths) {
            pt.push_back(pt.at(0));
            out_paths.push_back(std::move(pt));
        }
    }

    return;
}

void FillAlg::hx_single_alg(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    Paths64 t_paths;

    // 加入首轮廓
    side -= gap;

    get_inner(in_paths, t_paths, side);

    foreach(auto pt, t_paths) {
        pt.push_back(pt.at(0));
        out_paths.push_back(std::move(pt));
    }
}

void FillAlg::hx_single_exp(Paths64& in_paths, Paths64& out_paths, int side, int gap)
{
    //Paths64 t_paths;
    // 加入首轮廓
    side += gap;

    ClipperOffset co;
    co.AddPaths(in_paths, JoinType::Miter, Clipper2Lib::EndType::Polygon);
    co.Execute(side, out_paths); //求外轮廓

    int nLen = out_paths.size();
    if (nLen == 0) {
        return;
    }

    //把末尾点与起点连接起来
//    Path tmpPt = out_paths[0];
//    tmpPt<<tmpPt.at(0);
//    out_paths<<tmpPt;
}

void FillAlg::get_single_inner(Paths64& in_paths, Paths64& out_paths, int side)
{
    get_inner(in_paths, out_paths, side);
    //    foreach (Path pt, out_paths) {
    //        pt<<pt.at(0);
    //    }

    std::vector<int>::size_type count = 0;
    while (out_paths.size() > count) {
        out_paths.at(count).push_back(out_paths.at(count).at(0));
        count++;
    }
}

void FillAlg::get_inner(Paths64& in_paths, Paths64& out_paths, int side)
{
    ClipperOffset co;
    co.AddPaths(in_paths, JoinType::Round, Clipper2Lib::EndType::Polygon);
    co.Execute(side, out_paths); //求外轮廓
}

void FillAlg::outlineToPoint(int gap)
{
    if (m_paths.empty())
    {
        LOG_WARNING("m_paths is empty");
        return;
    }

    if (gap <= 0)
    {
        LOG_ERROR("Invalid gap value: " << gap);
        return;
    }

    //获取区间
    Rect64 rect = GetBounds(m_paths);
    {
        m_points.clear();
        m_pointY.clear();
    }

    const int region = rect.bottom - rect.top;

    //减小误差，以内部填充密集些的方式进行填充，确定行数和初始高度
    bool isFix = (region % gap) > (0.25 * gap);
    int tcount = isFix ? region / gap + 2 : region / gap + 1;
    auto yDown = rect.top;

    //预留内存空间
    m_pointY.reserve(tcount);//构建Y的索引
    auto tydown = yDown;

    for (int i = 0; i < tcount; i++) {
        m_pointY.append(tydown);
        tydown += gap;
    }

    if (isFix && tcount >= 3) {
        int fixData = (region % gap + 2 * gap) / 3;
        m_pointY.replace(tcount - 1, rect.bottom);
        m_pointY.replace(tcount - 2, rect.bottom - fixData);
        m_pointY.replace(tcount - 3, rect.bottom - fixData * 2);
    }

    m_points.resize(tcount);
    QList<int64_t>* pData = m_points.data();

    //开始进行数据轮询
    Point64 point1, point2, tempP;
    int upNum, downNum;
    double k, xDown;

    Paths64::iterator it;
    Path64::iterator p;

    for (it = m_paths.begin(); it != m_paths.end(); it++) {
        p = it->begin();
        if (it->empty())
            continue;

        point1 = it->back();
        point2 = it->front();
        int num = it->size();

        for (int i = 0; i < num; i++) {
            //取点，并保证point1在point2上面，若水平则直接添加
            if (i > 0) {
                point1 = *p;
                point2 = *(++p);
            }

            if (point2.y > point1.y) {
                tempP = point1;
                point1 = point2;
                point2 = tempP;
            }
            else if (point2.y == point1.y) {
                if (point1.y == yDown) {
                    pData->append(point1.x);
                    pData->append(point2.x);
                }
                continue;
            }

            //确定上下边界
            upNum = (point1.y - yDown) / gap;
            downNum = (point2.y - yDown) / gap + 1;
            if (upNum < downNum)
                continue;

            k = (1.0 * (point2.x - point1.x)) / (point2.y - point1.y);//斜率倒数
            xDown = (yDown + downNum * gap - point2.y) * k + point2.x;

            //依次添加线段上的所有点
            if (upNum > downNum) {
                int yNum = upNum - downNum + 1;
                double td = k * gap;
                for (int m = 0; m < yNum; m++) {
                    (pData + downNum + m)->append(xDown);
                    xDown += td;
                }
            }
            else
                (pData + downNum)->append(xDown);
        }
    }

    //对获取到的点进行排序
    for (int i = 0; i < tcount; i++)
        qSort((pData + i)->begin(), (pData + i)->end());
}

void FillAlg::dkgx_pointToPath(Paths64& paths)
{
    while (dkgx_searchPoint()) {//
        //while (dk_getUpPoint());
        paths.push_back(m_path);
    }
}

bool FillAlg::dkgx_searchPoint()
{
    m_path.clear();
    int count = m_pointY.count();
    for (int i = 0; i < count; i++) {
        int nLen = m_points.at(i).count();
        if (!m_points.at(i).isEmpty()) {
            if (i % 2 == 0) {
                dkgx_addNextPoint(i, 0);
            }
            else {
                dkgx_addNextPoint(i, nLen - 1);
            }
            return true;
        }
    }

    return false;//没有别的点了
}

void FillAlg::dkgx_addNextPoint(int i, int j)
{
    int sep = j % 2 == 0 ? 1 : -1;

    //进行对邻点线段的加载
    m_path.push_back(Point64(m_points.at(i).at(j), m_pointY.at(i)));
    m_path.push_back(Point64(m_points.at(i).at(j + sep), m_pointY.at(i)));

    //刷新参数与数据
    indexi = i;
    QList<int64_t>* pData = m_points.data();

    if (sep > 0) {//从左往右遍历
        indexj = j;
        isLtoR = false;
        (pData + i)->removeAt(j);
        (pData + i)->removeAt(j);
    }
    else {
        indexj = j - 2;
        isLtoR = true;
        (pData + i)->removeAt(j - 1);
        (pData + i)->removeAt(j - 1);
    }

    return;
}

bool FillAlg::dkgx_getUpPoint()
{
    int tindexi = indexi + 1;
    //判断是否到达顶部
    if (tindexi >= m_pointY.count())
        return false;

    //开始搜寻上面的点
    int begin = isLtoR ? 0 : 1;
    int count = m_points.at(tindexi).count();
    int lastX = m_path.back().x;
    int tempDis;

    for (int i = begin; i < count; i += 2) {
        tempDis = qAbs(m_points.at(tindexi).at(i) - lastX);
        if (tempDis < m_stub) { //决定线段距离
            dkgx_addNextPoint(tindexi, i);
            return true;
        }
    }

    return false;
}

void FillAlg::dkdx_pointToPath(Paths64& paths)
{
    while (dkdx_searchPoint()) {//
        //while (dk_getUpPoint());
        paths.push_back(m_path);
    }
}
bool FillAlg::dkdx_searchPoint()
{
    m_path.clear();
    int count = m_pointY.count();
    for (int i = 0; i < count; i++) {
        if (!m_points.at(i).isEmpty()) {
            dkdx_addNextPoint(i, 0);
            return true;
        }
    }

    return false;//没有别的点了
}

void FillAlg::dkdx_addNextPoint(int i, int j)
{
    int sep = j % 2 == 0 ? 1 : -1;

    //进行对邻点线段的加载
    m_path.push_back(Point64(m_points.at(i).at(j), m_pointY.at(i)));
    m_path.push_back(Point64(m_points.at(i).at(j + sep), m_pointY.at(i)));

    //刷新参数与数据
    indexi = i;
    QList<int64_t>* pData = m_points.data();
    if (sep > 0) {//从左往右遍历
        indexj = j;
        isLtoR = false;
        (pData + i)->removeAt(j);
        (pData + i)->removeAt(j);
    }
    else {
        indexj = j - 2;
        isLtoR = true;
        (pData + i)->removeAt(j - 1);
        (pData + i)->removeAt(j - 1);
    }
}
bool FillAlg::dkdx_getUpPoint()
{
    int tindexi = indexi + 1;
    //判断是否到达顶部
    if (tindexi >= m_pointY.count())
        return false;

    //开始搜寻上面的点
    int begin = isLtoR ? 0 : 1;
    int count = m_points.at(tindexi).count();
    int lastX = m_path.back().x;
    int tempDis;

    for (int i = begin; i < count; i += 2) {
        tempDis = qAbs(m_points.at(tindexi).at(i) - lastX);
        if (tempDis < m_stub) { //决定线段距离
            dkdx_addNextPoint(tindexi, i);
            return true;
        }
    }
    return false;
}

void FillAlg::pointToPath(Paths64& paths)
{
    while (searchPoint()) {//
        while (getUpPoint());
        paths.push_back(m_path);
    }
}
bool FillAlg::searchPoint()
{
    m_path.clear();
    int count = m_pointY.count();
    for (int i = 0; i < count; i++) {
        if (!m_points.at(i).isEmpty()) {
            addNextPoint(i, 0);
            return true;
        }
    }
    return false;//没有别的点了
}
void FillAlg::addNextPoint(int i, int j)
{
    int sep = j % 2 == 0 ? 1 : -1;

    //进行对邻点线段的加载
    m_path.push_back(Point64(m_points.at(i).at(j), m_pointY.at(i)));
    m_path.push_back(Point64(m_points.at(i).at(j + sep), m_pointY.at(i)));

    //刷新参数与数据
    indexi = i;
    QList<int64_t>* pData = m_points.data();

    if (sep > 0) {//从左往右遍历
        indexj = j;
        isLtoR = false;
        (pData + i)->removeAt(j);
        (pData + i)->removeAt(j);
    }
    else {
        indexj = j - 2;
        isLtoR = true;
        (pData + i)->removeAt(j - 1);
        (pData + i)->removeAt(j - 1);
    }

    return;
}

bool FillAlg::getUpPoint()
{
    int tindexi = indexi + 1;
    //判断是否到达顶部
    if (tindexi >= m_pointY.count())
        return false;

    //开始搜寻上面的点
    int begin = isLtoR ? 0 : 1;
    int count = m_points.at(tindexi).count();
    int lastX = m_path.back().x;
    int tempDis;

    for (int i = begin; i < count; i += 2) {
        tempDis = qAbs(m_points.at(tindexi).at(i) - lastX);
        if (tempDis < m_stub) { //决定线段距离
            addNextPoint(tindexi, i);
            return true;
        }
    }

    return false;
}