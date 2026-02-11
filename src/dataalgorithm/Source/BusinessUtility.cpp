#include "BusinessUtility.h"

#include <optional>
#include <tuple>
#include <vector>
#include <unordered_set>
#include <algorithm>

#include "ContourHierarchy.h"
#include "CutAndHealAlgo.h"
#include "RingCutAlgo.h"

#include <DataBasic/CGroup.h>
#include <DataBasic/ElementPoint.h>
#include <FillAlg.h>

#include <curveOptimization.h>
#include "enhanced_logging.h"

#include <clipper.offset.h>
#include <clipper.core.h>
#include <clipper.h>

using namespace Clipper2Lib;
using namespace std;

struct CutInfo
{
    Curve* pCurve = nullptr;
    int eleId = -1;
    int ptId = -1;
    MxPoint ptCut{};
};

struct PtAndDist
{
    MxPoint pt{};
    double dist = -1;
    int ptId = -1;
};

struct PtAndAngle
{
    MxPoint pt{};
    double angle = 0;
};

CRectEx CalcRect(const Paths64& paths)
{
    CRectEx rect{};

    if (paths.size() == 0 || paths[0].size() == 0)
    {
        LOG_WARNING("paths is empty in CalcRect");
        return rect;
    }

    std::deque<int> xValues;
    std::deque<int> yValues;

    for (auto& path : paths)
    {
        for (auto& pt : path)
        {
            xValues.push_back(pt.x);
            yValues.push_back(pt.y);
        }
    }

    auto [XminIt, XmaxIt] = std::minmax_element(xValues.begin(), xValues.end());
    auto [YminIt, YmaxIt] = std::minmax_element(yValues.begin(), yValues.end());
    rect = CRectEx(*XminIt, *YminIt, *XmaxIt, *YmaxIt);

    return rect;
}

CRectEx CalcRect(const std::vector<std::vector<MPoint>>& ptsList)
{
    CRectEx rect{};

    std::deque<int> xValues;
    std::deque<int> yValues;

    for (auto& pts : ptsList)
    {
        for (auto& pt : pts)
        {
            xValues.push_back(pt.x());
            yValues.push_back(pt.y());
        }
    }

    auto [XminIt, XmaxIt] = std::minmax_element(xValues.begin(), xValues.end());
    auto [YminIt, YmaxIt] = std::minmax_element(yValues.begin(), yValues.end());
    rect = CRectEx(*XminIt, *YminIt, *XmaxIt, *YmaxIt);

    return rect;
}

// 基础情况：只有一个参数时，直接返回该参数
int minValue(int a)
{
    return a;
}

// 递归情况：比较第一个参数和剩余参数的最小值
template <typename... Args>
int minValue(int a, Args... args)
{
    int minRest = minValue(args...);
    return a < minRest ? a : minRest;
}

// 计算 vec1 中所有点到 vec2 中所有点的最小距离
int minDistance(const std::vector<MPoint>& vec1, const std::vector<MPoint>& vec2)
{
    if (vec1.empty() || vec2.empty())
    {
        LOG_WARNING("vec1 or vec2 is empty in minDistance");
        return -1; // 处理边界情况
    }

    auto minDist = std::numeric_limits<int>::max();

    // 借助 std::transform 和 std::min_element 来找出最小距离
    std::for_each(vec1.begin(), vec1.end(), [&](const MPoint& p1)
        {
            auto distances = std::vector<int>(vec2.size());
            std::transform(vec2.begin(), vec2.end(), distances.begin(), [&](const MPoint& p2)
                {
                    int deltaX = (p1.x() - p2.x());
                    int deltaY = (p1.y() - p2.y());
                    return sqrt(deltaX * deltaX + deltaY * deltaY);
                });

            auto localMin = *std::min_element(distances.begin(), distances.end());
            minDist = std::min(minDist, localMin);
        });

    return minDist;
}

void makePathClosed(Path64& path)
{
    int tol_pt64 = g_tol_10;
    if (path.size() > 2)
    {
        auto fp = path.front();
        auto lp = path.back();
        if (abs(fp.x - lp.x) > tol_pt64 || abs(fp.y - lp.y) > tol_pt64)
        {
            path.push_back(fp);
        }
    }
}

Path64 ptsToPath(const std::vector<MPoint>& pts)
{
    Path64 path;
    for (auto& mPt : pts)
    {
        Point64 pt{ mPt.x(), mPt.y() };
        path.push_back(std::move(pt));
    }

    return path;
}

Paths64 ptsToPaths(const std::vector<MPoint>& pts)
{
    Path64 path = ptsToPath(pts);

    Paths64 paths;
    paths.push_back(std::move(path));

    return paths;
}

// curve to Paths64
Paths64 ptsListToPaths(const std::vector<std::vector<MPoint>>& ptsList)
{
    Paths64 paths;

    Path64 path;

    for (auto& pts : ptsList)
    {
        for (auto& mPt : pts)
        {
            Point64 pt{ mPt.x(), mPt.y() };
            path.push_back(std::move(pt));
        }
    }
    paths.push_back(std::move(path));

    return paths;
}

Curve* Path64ToCurve(const Path64& path)
{
    auto pCurve = new Curve();

    auto pPoly = new ElementPolyline();

    for (auto& pt64 : path)
    {
        pPoly->AddPoint({ static_cast<int>(pt64.x), static_cast<int>(pt64.y) });
    }
    pCurve->append(pPoly);

    return pCurve;
}

std::vector<Curve*> Paths64ToCurves(const Paths64& paths)
{
    std::vector<Curve*> curves;
    curves.reserve(paths.size());

    for (auto& path : paths)
    {
        Curve* pCurve = Path64ToCurve(path);
        curves.push_back(pCurve);
    }

    return curves;
}

// 函数用于将 PolyTree64 转换为 std::vector<Paths64>，并确保洞内无其他多边形
std::vector<Paths64> PolyTreeToPaths(const PolyTree64& polyTree)
{
    std::vector<Paths64> result;

    // 遍历 PolyTree64 的顶层节点
    for (int i = 0; i < polyTree.Count(); i++)
    {
        const auto& node = polyTree.Child(i);
        //for (const auto& node : polyTree.Childs()) {
        Paths64 paths;

        // 如果节点是一个多边形（非洞）
        if (!node->IsHole())
        {
            // 将多边形路径添加到结果中
            paths.push_back(node->Polygon());

            // 遍历该多边形的所有洞
            //for (const auto& holeNode : node->Childs()) {
            for (int j = 0; j < node->Count(); j++)
            {
                const auto& holeNode = node->Child(j);

                if (holeNode->IsHole())
                {
                    // 将洞的路径添加到结果中
                    paths.push_back(holeNode->Polygon());
                }
            }
        }

        // 如果有路径，则添加到最终结果中
        if (!paths.empty())
        {
            result.push_back(paths);
        }
    }

    return result;
}

std::vector<Paths64> subtract(const Path64& subject, Paths64& clipPaths)
{
    Clipper64 clipper;

    // 添加被减图形
    Paths64 subjects;
    subjects.push_back(subject);
    clipper.AddSubject(subjects);

    // 添加减数图形
    clipper.AddClip(clipPaths);

    // 执行减法操作
    PolyTree64 polytree;
    clipper.Execute(ClipType::Difference, FillRule::NonZero, polytree);

    std::vector<Paths64> solution = PolyTreeToPaths(polytree);

    return solution;
}

// 计算 Paths64 的包围框
Rect64 GetBounds(const Paths64& paths)
{
    if (paths.empty())
    {
        return Rect64();
    }

    // 初始化最小和最大坐标为第一个点的值
    int64_t minX = std::numeric_limits<int64_t>::max();
    int64_t minY = std::numeric_limits<int64_t>::max();
    int64_t maxX = std::numeric_limits<int64_t>::lowest();
    int64_t maxY = std::numeric_limits<int64_t>::lowest();

    // 遍历所有路径
    for (const auto& path : paths)
    {
        // 遍历路径中的每个点
        for (const auto& point : path)
        {
            if (point.x < minX) minX = point.x;
            if (point.y < minY) minY = point.y;
            if (point.x > maxX) maxX = point.x;
            if (point.y > maxY) maxY = point.y;
        }
    }

    // 创建并返回包围框
    return Rect64(minX, minY, maxX, maxY);
}

// -1 : subject not valid. 0 : subject valid, holes not valid. 1: clippedPathsVec valid
int checkSubstractStatus(Path64& subject, Paths64& holePaths, std::vector<Paths64>& clippedPathsVec)
{
    int nClippedPathsVec = clippedPathsVec.size();
    if (nClippedPathsVec > 1)
    {
        return 1;
    }
    if (nClippedPathsVec == 0)
    {
        return -1;
    }

    auto& clippedPaths = clippedPathsVec[0];

    int nClippedPaths = clippedPaths.size();
    if (nClippedPaths == 0)
    {
        return -1;
    }

    if (holePaths.size() + 1 != clippedPaths.size())
    {
        return 1;
    }

    if (subject.size() != clippedPaths[0].size())
    {
        return 1;
    }

    int nPtsOfHole = 0;
    int nPtsOfClipped = 0;
    for (auto& hole : holePaths)
    {
        nPtsOfHole += hole.size();
    }
    for (int i = 1; i < clippedPaths.size(); i++)
    {
        auto& clipped = clippedPaths[i];
        nPtsOfClipped += clipped.size();
    }

    if (nPtsOfHole != nPtsOfClipped)
    {
        return 1;
    }

    auto bound1 = GetBounds(holePaths);
    auto bound2 = GetBounds(subject);
    if (bound1.Contains(bound2))
    {
        return -1;
    }

    auto firstPt = subject[0];
    auto& contour = clippedPaths[0];
    auto it = find(contour.begin(), contour.end(), firstPt);

    if (it != contour.end())
    {
        auto dist = std::distance(clippedPaths[0].begin(), it);

        std::rotate(contour.begin(), contour.begin() + dist, contour.end());
        if (contour == subject)
        {
            // outer contour and inner ones don't touch
            return 0;
        }
    }

    return 1;
}

int findBiggestPaths64(Paths64& paths)
{
    int idx = -1;
    auto maxSize = std::numeric_limits<int>::min();

    for (int i = 0; i < paths.size(); i++)
    {
        auto& path = paths[i];
        auto minX = std::numeric_limits<int>::max();
        auto minY = std::numeric_limits<int>::max();
        auto maxX = std::numeric_limits<int>::min();
        auto maxY = std::numeric_limits<int>::min();

        for (auto& pt64 : path)
        {
            int x = pt64.x;
            int y = pt64.y;

            if (x < minX)
            {
                minX = x;
            }

            if (y < minY)
            {
                minY = y;
            }

            if (x > maxX)
            {
                maxX = x;
            }

            if (y > maxY)
            {
                maxY = y;
            }
        }

        int localSize = std::max(abs(maxX - minX), abs(maxY - minY));

        if (localSize > maxSize)
        {
            maxSize = localSize;
            idx = i;
        }
    }

    return idx;
}

std::vector<ElementPolyline*> Paths64ToPolylines(Paths64& paths)
{
    std::vector<ElementPolyline*> polygons;

    for (auto& path : paths)
    {
        auto pPoly = new ElementPolyline();

        for (auto& pt64 : path)
        {
            pPoly->AddPoint({ static_cast<int>(pt64.x), static_cast<int>(pt64.y) });
        }

        auto fp = pPoly->GetFirstPoint();
        auto lp = pPoly->GetLastPoint();
        if (!GeoUtility::samePoint(fp, lp))
        {
            pPoly->AddPoint(fp);
        }

        polygons.push_back(pPoly);
    }

    return polygons;
}

Path64 curveToPath(Curve* pCurve, int tol)
{
    if (!pCurve)
    {
        LOG_WARNING("pCurve is null in curveToPath");
        return {};
    }

    bool toCCW = true;
    std::vector<std::vector<MPoint>> ptsList = BusinessUtility::toPoints(pCurve, toCCW, tol);

    std::vector<MPoint> flatPts;
    for (auto& pts : ptsList)
    {
        flatPts.insert(flatPts.end(), std::make_move_iterator(pts.begin()), std::make_move_iterator(pts.end()));
    }

    return ptsToPath(flatPts);
}

Paths64 curveToPaths(Curve* pCurve, int tol)
{
    if (!pCurve)
    {
        LOG_WARNING("pCurve is null in curveToPaths");
        return {};
    }

    Paths64 paths;

    Path64 path = curveToPath(pCurve, tol);
    paths.push_back(path);

    return paths;
}

Paths64 curvesToPaths(std::vector<Curve*>& curves, int tol)
{
    if (curves.empty()) {
        LOG_WARNING("curves is empty in curvesToPaths");
    }
    
    Paths64 paths;

    for (auto c : curves)
    {
        if (!c) {
            LOG_ERROR("Null curve in curvesToPaths");
            continue;
        }
        Path64 path = curveToPath(c, tol);
        paths.push_back(path);
    }

    return paths;
}

static bool calcArcCircleDistNoInter(MxPoint ps1, MxPoint pe1, MxPoint pc1, int r1, bool ccw1, MxPoint ps2, MxPoint pc2,
    int r2, MxPoint& ptOnArc, MxPoint& ptOnCircle, double& dist)
{
    MxPoint dir1To2{ pc2.x() - pc1.x(), pc2.y() - pc1.y() };
    MxPoint ptOnCirlce1 = GeoUtility::extendPt(pc1, dir1To2, r1);

    MxPoint dir2To1{ pc1.x() - pc2.x(), pc1.y() - pc2.y() };
    MxPoint ptOnCirlce2 = GeoUtility::extendPt(pc2, dir2To1, r2);

    double pc2pcDist = GeoUtility::ptToPtDist(pc1, pc2);

    if (GeoUtility::isPtOnArcSimple(ptOnCirlce1, ps1, pe1, pc1, r1, ccw1))
    {
        dist = pc2pcDist - r1 - r2;
        ptOnArc = ptOnCirlce1;
        ptOnCircle = ptOnCirlce2;
        return true;
    }
    else
    {
        double d1 = GeoUtility::ptToPtDist(ps1, ptOnCirlce2);
        double d2 = GeoUtility::ptToPtDist(pe1, ptOnCirlce2);

        if (d1 < d2)
        {
            dist = d1;
            ptOnArc = ps1;
            ptOnCircle = ptOnCirlce2;
        }
        else
        {
            dist = d2;
            ptOnArc = pe1;
            ptOnCircle = ptOnCirlce2;
        }

        return true;
    }
}

std::vector<EleBasePtr> BusinessUtility::clonePartOfCurveInernal(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle,
    int ele2Id, int pt2Id, MxPoint pt2OnEle, bool bSameDir)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<EleBasePtr> results;

    PartialEleDir dir = PD_NONE;

    if (bSameDir)
    {
        auto eles = pCurve->GetEleList();

        for (int i = ele1Id; i <= ele2Id; i++)
        {
            auto pEle = eles.at(i);
            if (i == ele1Id)
            {
                dir = PD_MID_TO_END;
                auto maybeClone = clonePartOfElement(pEle, pt1OnEle, pt1Id, dir);
                if (maybeClone)
                {
                    results.push_back(maybeClone.value());
                }
            }
            else if (i == ele2Id)
            {
                dir = PD_START_TO_MID;
                auto maybeClone = clonePartOfElement(pEle, pt2OnEle, pt2Id, dir);
                if (maybeClone)
                {
                    results.push_back(maybeClone.value());
                }
            }
            else
            {
                auto pClone = pEle->Clone();
                results.push_back(pClone);
            }
        }
    }
    else
    {
        int a = 1;
    }

    return results;
}

std::optional<Curve*> BusinessUtility::clonePartOfCurveWithStartByNearPt(
    Curve* pCurve, MxPoint nearPt, bool inOriginalDirection)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    int s = pCurve->GetEleListCount();
    if (s == 0)
    {
        return std::nullopt;
    }

    int nearestEdgeIndex;
    int nearestPolyPointIndex;
    MxPoint nearestPt;
    if (!GeoUtility::calcNearestPtOnCurve(nearPt, pCurve, nearestEdgeIndex, nearestPolyPointIndex, nearestPt))
    {
        return std::nullopt;
    }

    auto fp = pCurve->GetFirstPoint();
    if (GeoUtility::samePoint(fp, nearestPt))
    {
        return std::nullopt;
    }

    auto pPartOfCurve = new Curve();

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    if (inOriginalDirection)
    {
        for (int i = 0; i <= nearestEdgeIndex; i++)
        {
            ElementBase* pEdge = eles.at(i);

            if (i < nearestEdgeIndex)
            {
                auto pCloned = pEdge->Clone();
                pPartOfCurve->append(pCloned);
            }
            else
            {
                auto maybeClonedEle = clonePartOfElement(pEdge, nearestPt, nearestPolyPointIndex);
                if (maybeClonedEle)
                {
                    pPartOfCurve->append(maybeClonedEle.value());
                }
            }
        }
    }
    else
    {
        for (int i = nearestEdgeIndex; i < s; i++)
        {
            ElementBase* pEdge = eles.at(i);

            if (i > nearestEdgeIndex)
            {
                auto pCloned = pEdge->Clone();
                pPartOfCurve->append(pCloned);
            }
            else
            {
                auto maybeClonedEle = clonePartOfElement(pEdge, nearestPt, nearestPolyPointIndex, PD_MID_TO_END);
                if (maybeClonedEle)
                {
                    pPartOfCurve->append(maybeClonedEle.value());
                }
            }
        }
    }

    return pPartOfCurve;
}

bool BusinessUtility::calcArcMidwayPointByLen(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
    double len, bool walkForward, int& polyPtIndex, MxPoint& midwayPt)
{
    double sweepAngle = len / r;

    MxPoint pt = walkForward ? ps : pe;
    bool walkCCW = walkForward ? ccw : !ccw;

    if (walkCCW)
    {
        midwayPt = GeoUtility::rotateCCW(pt, pc, sweepAngle);
    }
    else
    {
        midwayPt = GeoUtility::rotateCW(pt, pc, sweepAngle);
    }

    return true;
}

bool BusinessUtility::calcEdgeMidwayPointByLen(EleBasePtr pElement, double len, bool walkForward, int& polyPtIndex,
    MxPoint& midwayPt)
{
    if (!pElement)
    {
        LOG_ERROR("pElement is null in calcEdgeMidwayPointByLen");
        return false;
    }

    polyPtIndex = -1;

    if (pElement->getElementType() == ELEMENT_CIRCLE || pElement->getElementType() == ELEMENT_ARC)
    {
        MxPoint ps{};
        MxPoint pe{};
        MxPoint pc{};
        int r = 0;
        bool ccw = false;

        if (pElement->getElementType() == ELEMENT_CIRCLE)
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pElement);
            if (!pCircle)
            {
                LOG_ERROR("Failed to cast to circle in calcEdgeMidwayPointByLen");
                return false;
            }

            r = pCircle->getRadius();
            ccw = pCircle->getCCW();
            ps = pCircle->getStart();
            pe = ps;
            pc = pCircle->getCenter();
        }
        else if (pElement->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pElement);
            if (!pArc)
            {
                LOG_ERROR("Failed to cast to arc in calcEdgeMidwayPointByLen");
                return false;
            }

            r = pArc->getRadius();
            ccw = pArc->getCCW();
            ps = pArc->getStart();
            pe = pArc->getEnd();
            pc = pArc->getCenter();
        }

        calcArcMidwayPointByLen(ps, pe, pc, r, ccw, len, walkForward, polyPtIndex, midwayPt);
    }
    else if (pElement->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);

        if (!pPolyline)
        {
            LOG_ERROR("Failed to cast to polyline in calcEdgeMidwayPointByLen");
            return false;
        }

        double walkedLen = 0;
        auto pts = pPolyline->GetPts();
        int nLen = pts.size();

        if (walkForward)
        {
            for (int i = 0; i < nLen - 1; i++)
            {
                auto p1 = pts.at(i);
                auto p2 = pts.at(i + 1);

                double d = GeoUtility::ptToPtDist(p1, p2);
                if (walkedLen + d >= len)
                {
                    polyPtIndex = i;

                    MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };
                    midwayPt = GeoUtility::extendPt(p1, dir, len - walkedLen);
                    break;
                }
                walkedLen += d;
            }
        }
        else
        {
            int nLen = pPolyline->GetPtListCount();
            for (int i = nLen - 1; i > 0; i--)
            {
                auto p1 = pts.at(i);
                auto p2 = pts.at(i - 1);

                double d = GeoUtility::ptToPtDist(p1, p2);
                if (walkedLen + d >= len)
                {
                    polyPtIndex = i - 1; // so we can split from forward at the correct pt id.

                    MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };
                    midwayPt = GeoUtility::extendPt(p1, dir, len - walkedLen);
                    break;
                }
                walkedLen += d;
            }
        }
    }
    else if (pElement->getElementType() == ELEMENT_ELLIPSE)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);
        if (!pEllipse)
        {
            return false;
        }

        double totalLen = GeoUtility::calcEdgeLen(pElement);
        if (len > totalLen)
        {
            return false;
        }

        double curLen = 0;
        int nSize = pEllipse->getArcCount();

        if (nSize > 0)
        {
            QList<ElementBase*> arcs = pEllipse->getArcList();
            for (int j = 0; j < nSize; j++)
            {
                auto pLocalEle = arcs[j];
                double tmpLen = GeoUtility::calcEdgeLen(pLocalEle);

                if (curLen + tmpLen >= len)
                {
                    if (pLocalEle->getElementType() == ELEMENT_ARC)
                    {
                        auto pArc = dynamic_cast<ElementArc*>(pLocalEle);
                        if (!pArc)
                        {
                            return false;
                        }

                        int r = pArc->getRadius();
                        bool ccw = pArc->getCCW();
                        auto ps = pArc->getStart();
                        auto pe = pArc->getEnd();
                        auto pc = pArc->getCenter();

                        double lenToWalk = len - curLen;
                        calcArcMidwayPointByLen(ps, pe, pc, r, ccw, lenToWalk, walkForward, polyPtIndex, midwayPt);
                    }

                    polyPtIndex = j;
                    break;
                }

                curLen += tmpLen;
            }
        }
        else
        {
        }
    }

    return true;
}

bool BusinessUtility::calcCurveMidwayPointByLen(Curve* pCurve, double len,
    bool walkForward, bool& bOnCompensation,
    std::vector<int>& usedEdgeIndices,
    std::vector<int>& toDeleteEdgeIndices,
    int& polyPtIndex, MxPoint& midwayPt)
{
    if (!pCurve)
    {
        return false;
    }

    auto compEles = pCurve->getCompensateList();

    if (!compEles.empty())
    {
        bOnCompensation = true;
    }
    auto eles = bOnCompensation ? compEles : pCurve->GetEleList();

    int s = eles.size();
    if (s == 0)
    {
        return false;
    }

    // init
    polyPtIndex = -1;
    midwayPt.setX(0);
    midwayPt.setY(0);

    double walkedLen = 0;

    int nTry = 0;
    int i = walkForward ? 0 : s - 1;
    while (walkedLen < len)
    {
        i = (i + s) % s;
        auto edge = eles.at(i);

        usedEdgeIndices.push_back(i);

        // ignore ring cut edge
        if (TECH_RING_CUT == edge->getTechType())
        {
            toDeleteEdgeIndices.push_back(i);
            walkForward ? i++ : i--;
            continue;
        }

        double edgeLen = GeoUtility::calcEdgeLen(edge);
        if (walkedLen + edgeLen >= len)
        {
            return calcEdgeMidwayPointByLen(edge, len - walkedLen, walkForward, polyPtIndex, midwayPt);
        }
        walkedLen += edgeLen;

        walkForward ? i++ : i--;

        nTry++;
        if (nTry == s)
        {
            break;
        }
    }

    return true;
}

bool BusinessUtility::makeTeardrop(MxPoint p1, MxPoint p2, MxPoint p3, int length, std::vector<MxArcPtr>& arcs)
{
    MxPoint dir1{ p2.x() - p1.x(), p2.y() - p1.y() };
    MxPoint dir2{ p2.x() - p3.x(), p2.y() - p3.y() };

    return makeTeardropInner(p2, dir1, dir2, length, arcs);
}

bool BusinessUtility::makeTeardropInner(MxPoint pt, MxPoint dir1, MxPoint dir2, int length, std::vector<MxArcPtr>& arcs)
{
    arcs.clear();

    GeoDoublePoint normalizedVec1 = GeoUtility::normalize(dir1);
    GeoDoublePoint normalizedVec2 = GeoUtility::normalize(dir2);

    GeoDoublePoint midDir{ (normalizedVec1.x + normalizedVec2.x) / 2, (normalizedVec1.y + normalizedVec2.y) / 2 };
    GeoDoublePoint normalizedMidVec = GeoUtility::normalize(midDir);

    int halfStringLen = length / 2;
    GeoDoublePoint toMidPtVec{ normalizedMidVec.x * halfStringLen / 2, normalizedMidVec.y * halfStringLen / 2 };
    GeoDoublePoint stringDoubleMidPt{ pt.x() + toMidPtVec.x, pt.y() + toMidPtVec.y };
    MxPoint stringMidPt{ static_cast<int>(stringDoubleMidPt.x), static_cast<int>(stringDoubleMidPt.y) };
    //double d00 = GeoUtility::ptToPtDist(stringMidPt, pt);

    GeoDoublePoint rotatedNormVec1 = GeoUtility::rotate90CW(normalizedMidVec);
    GeoDoublePoint rotatedNormVec2 = GeoUtility::rotate90CCW(normalizedMidVec);

    // p1, p2: the perpendicular bisector of string line.
    int extLen = DATA_UNIT * 10;
    MxPoint p1{
        static_cast<int>(stringMidPt.x() + rotatedNormVec1.x * extLen),
        static_cast<int>(stringMidPt.y() + rotatedNormVec1.y * extLen)
    };
    MxPoint p2{
        static_cast<int>(stringMidPt.x() + rotatedNormVec2.x * extLen),
        static_cast<int>(stringMidPt.y() + rotatedNormVec2.y * extLen)
    };

    MxPoint ptOnDir1{ pt.x() + dir1.x(), pt.y() + dir1.y() };
    bool bOnLeft = GeoUtility::ptOnLineLeft(ptOnDir1, pt, stringMidPt);

    MxPoint rotatedDir1;
    MxPoint rotatedDir2;
    if (bOnLeft)
    {
        rotatedDir1 = GeoUtility::rotate90CW(dir1);
        rotatedDir2 = GeoUtility::rotate90CCW(dir2);
    }
    else
    {
        rotatedDir1 = GeoUtility::rotate90CCW(dir1);
        rotatedDir2 = GeoUtility::rotate90CW(dir2);
    }

    // seg1 : pt to pc of circle1.
    MxPoint ptToPC1{ pt.x() + rotatedDir1.x(), pt.y() + rotatedDir1.y() };

    // seg2 : pt to pc of circle2.
    MxPoint ptToPC2{ pt.x() + rotatedDir2.x(), pt.y() + rotatedDir2.y() };

    MxPoint pc1;
    EdgeRel rel1 = GeoUtility::calcLinesRel(pt, ptToPC1, p1, p2, pc1);

    MxPoint pc2;
    EdgeRel rel2 = GeoUtility::calcLinesRel(pt, ptToPC2, p1, p2, pc2);

    if (EdgeRel::EDGE_REL_INTERSECT_ONE != rel1 || EdgeRel::EDGE_REL_INTERSECT_ONE != rel2)
    {
        return false;
    }

    double r = GeoUtility::ptToPtDist(pt, pc1);

    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = GeoUtility::calcCirclesRel(pc1, pc2, r, r, interPt1, interPt2);
    double d1 = GeoUtility::ptToPtDist(pt, interPt1);
    double d2 = GeoUtility::ptToPtDist(pt, interPt2);
    MxPoint farInterPt = d1 > d2 ? interPt1 : interPt2;

    // pc of middle arc : at string line from pt for 1/2 length
    double factor = 0.5;
    double realStringLen = std::max(d1, d2);
    double len = factor * realStringLen;
    MxPoint pc{
        pt.x() + static_cast<int>(normalizedMidVec.x * len), pt.y() + static_cast<int>(normalizedMidVec.y * len)
    };

    // prepare arc1, arc2
    bool ptOnPC1ToMidLeft = GeoUtility::ptOnLineLeft(pt, pc1, stringMidPt);
    bool ccw1 = !ptOnPC1ToMidLeft;
    //double angle1 = calcSweepAngle(pt, stringMidPt, pc1, ccw1);
    bool ccw2 = ccw1;
    MxPoint ps1 = pt;
    MxPoint pe2 = pt;

    MxPoint pc1ToPCVec{ pc.x() - pc1.x(), pc.y() - pc1.y() };
    MxPoint pc2ToPCVec{ pc.x() - pc2.x(), pc.y() - pc2.y() };
    GeoDoublePoint normPC1ToPCVec = GeoUtility::normalize(pc1ToPCVec);
    GeoDoublePoint normPC2ToPCVec = GeoUtility::normalize(pc2ToPCVec);

    MxPoint pe1{ pc1.x() + static_cast<int>(normPC1ToPCVec.x * r), pc1.y() + static_cast<int>(normPC1ToPCVec.y * r) };
    MxPoint ps2{ pc2.x() + static_cast<int>(normPC2ToPCVec.x * r), pc2.y() + static_cast<int>(normPC2ToPCVec.y * r) };

    // make middle arc
    bool ccw = ccw1;
    MxPoint ps = pe1;
    MxPoint pe = ps2;
    MxPoint pm;
    int localR = -1;
    GeoUtility::calcArcMidPtAndR(ps, pe, pc, ccw, pm, localR);
    int teardropLen = GeoUtility::ptToPtDist(pm, pt);
    if (teardropLen > length)
    {
        return false;
    }

    // make arc1
    MxPoint pm1;
    GeoUtility::calcArcMidPtAndR(ps1, pe1, pc1, ccw1, pm1, localR);

    auto pArc1 = new ElementArc();
    pArc1->setCCW(ccw1);
    pArc1->setStart(ps1);
    pArc1->setEnd(pe1);
    pArc1->setCenter(pc1);
    pArc1->setMiddle(pm1);
    pArc1->setRadius(localR);

    // make arc2
    localR;
    MxPoint pm2;
    GeoUtility::calcArcMidPtAndR(ps2, pe2, pc2, ccw2, pm2, localR);

    auto pArc2 = new ElementArc();
    pArc2->setCCW(ccw2);
    pArc2->setStart(ps2);
    pArc2->setEnd(pe2);
    pArc2->setCenter(pc2);
    pArc2->setMiddle(pm2);
    pArc2->setRadius(localR);

    // middle arc
    localR = GeoUtility::ptToPtDist(ps, pc);
    auto pArc = new ElementArc();
    pArc->setCCW(ccw);
    pArc->setStart(ps);
    pArc->setEnd(pe);
    pArc->setCenter(pc);
    pArc->setMiddle(pm);
    pArc->setRadius(localR);

    short nLayer = 6;
    QString ringcutPenClr = CDraw::GetCadColor(8).name();

    pArc->SetDrawPen(ringcutPenClr, nLayer);
    pArc1->SetDrawPen(ringcutPenClr, nLayer);
    pArc2->SetDrawPen(ringcutPenClr, nLayer);

    freezeElement(pArc);
    freezeElement(pArc1);
    freezeElement(pArc2);

    //double d01 = GeoUtility::ptToPtDist(ps1, pe1);
    //double d02 = GeoUtility::ptToPtDist(ps2, pe2);

    // result
    arcs.push_back(pArc1);
    arcs.push_back(pArc);
    arcs.push_back(pArc2);

    return true;
}

void BusinessUtility::generateEmptyMoveEdges(std::vector<CDraw*>& shapes,
    MxPoint lastShapeLastPt, bool bUseLastPt, bool bAvoidObstacle)
{
    auto getLastWorkingShape = [](std::vector<CDraw*>& shapes, int startId)
        {
            CDraw* pDraw = nullptr;

            for (int i = startId; i >= 0; i--)
            {
                auto pShape = shapes.at(i);
                if (pShape != nullptr && pShape->getLayer() != 0)
                {
                    pDraw = pShape;
                    break;
                }
            }

            return pDraw;
        };

    for (int i = 0; i < shapes.size(); i++)
    {
        auto pShape = shapes[i];
        if (!pShape)
        {
            continue;
        }

        // 0 layer is non-working layer, so ignore.
        if (pShape->getLayer() == 0)
        {
            DCurves curves = GeoUtility::explode(pShape);
            for (auto pCurve : curves)
            {
                pCurve->releaseFastMoveList();
            }

            continue;
        }

        // calc last pt
        if (i > 0)
        {
            auto lastShape = getLastWorkingShape(shapes, i - 1);
            if (!lastShape || lastShape == pShape)
            {
                continue;
            }

            if (DRAWTYPE_PIECE == lastShape->getDrawType())
            {
                auto pLastPiece = dynamic_cast<CPiece*>(lastShape);
                if (pLastPiece && pLastPiece->m_CurveList.size() > 0)
                {
                    auto pLastCurve = dynamic_cast<Curve*>(pLastPiece->m_CurveList[0]);

                    std::optional<MxPoint> maybePt = getLastPointWithTech(pLastCurve);

                    if (!maybePt.has_value())
                    {
                        return;
                    }

                    lastShapeLastPt = maybePt.value();
                }
            }
            else if (DRAWTYPE_CURVE == lastShape->getDrawType())
            {
                auto pLastCurve = dynamic_cast<Curve*>(lastShape);

                std::optional<MxPoint> maybePt = getLastPointWithTech(pLastCurve);

                if (!maybePt.has_value())
                {
                    return;
                }

                lastShapeLastPt = maybePt.value();
            }
            else if (DRAWTYPE_ELLIPSE == lastShape->getDrawType())
            {
                auto pLastCurve = dynamic_cast<Curve*>(lastShape);

                std::optional<MxPoint> maybePt = getLastPointWithTech(pLastCurve);

                if (!maybePt.has_value())
                {
                    return;
                }

                lastShapeLastPt = maybePt.value();
            }
            else if (DRAWTYPE_GROUP == lastShape->getDrawType())
            {
                auto pGroup = dynamic_cast<CGroup*>(lastShape);
                if (pGroup)
                {
                    lastShapeLastPt = pGroup->GetLastPoint();
                }
            }
            else if (DRAWTYPE_TEXT == lastShape->getDrawType())
            {
                lastShapeLastPt = lastShape->GetLastPoint();
            }
            else if (DRAWTYPE_POINT == lastShape->getDrawType())
            {
                lastShapeLastPt = lastShape->GetLastPoint();
            }
            else
            {
                lastShapeLastPt = lastShape->GetLastPoint();
            }

            bUseLastPt = true;
        }

        // the first shape of all shapes
        if (DRAWTYPE_PIECE == pShape->getDrawType())
        {
            auto pPiece = dynamic_cast<CPiece*>(pShape);
            if (pPiece)
            {
                int nCurve = pPiece->m_CurveList.size();
                if (nCurve == 0)
                {
                    continue;
                }

                if (nCurve > 1)
                {
                    for (int j = 1; j < nCurve; j++)
                    {
                        auto pCurve = dynamic_cast<Curve*>(pPiece->m_CurveList[j]);
                        if (pCurve)
                        {
                            MxPoint lastCurveLastPt;

                            if (j == 1)
                            {
                                // connect the first hole of the first shape to the origin point
                                lastCurveLastPt = lastShapeLastPt;
                            }
                            else
                            {
                                auto pLastDraw = pPiece->m_CurveList[j - 1];
                                auto pLastCurve = dynamic_cast<Curve*>(pLastDraw);

                                std::optional<MxPoint> maybePt = getLastPointWithTech(pLastCurve);
                                if (!maybePt.has_value())
                                {
                                    return;
                                }
                                lastCurveLastPt = maybePt.value();
                            }

                            QList<CDraw*> tAvoidanceList;
                            QString strErr = "";
                            int nType = 0;
                            pCurve->CreateFastMoveCurve(lastCurveLastPt, tAvoidanceList, strErr, nType);
                        }
                    }

                    MxPoint lastInnerPt = pPiece->m_CurveList[nCurve - 1]->GetLastPoint();
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;

                    auto pFirstCurve = dynamic_cast<Curve*>(pPiece->m_CurveList[0]);
                    if (pFirstCurve)
                    {
                        pFirstCurve->CreateFastMoveCurve(lastInnerPt, tAvoidanceList, strErr, nType);
                    }
                }
                else
                {
                    auto pFirstCurve = dynamic_cast<Curve*>(pPiece->m_CurveList[0]);
                    if (pFirstCurve)
                    {
                        QList<CDraw*> tAvoidanceList;
                        QString strErr = "";
                        int nType = 0;

                        pFirstCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);
                    }
                }

                continue;
            }
        }

        if (DRAWTYPE_CURVE == pShape->getDrawType())
        {
            auto pCurve = dynamic_cast<Curve*>(shapes[i]);
            if (pCurve)
            {
                int n = pCurve->m_FastMoveList.size();
                bool bSkip = false;
                for (int j = 0; j < n; j++)
                {
                    ElementBase* pEdge = pCurve->m_FastMoveList[j];
                    if (pEdge->getElementType() == ELEMENT_ARC)
                    {
                        bSkip = true;
                        break;
                    }
                }
                if (bSkip)
                {
                    continue;
                }

                if (i == 0 && !bUseLastPt)
                {
                    pCurve->releaseFastMoveList();
                }
                else
                {
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;
                    pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);
                }

                lastShapeLastPt = pCurve->GetLastPoint();

                continue;
            }
        }

        if (DRAWTYPE_GROUP == pShape->getDrawType())
        {
            auto pGroup = dynamic_cast<CGroup*>(pShape);
            if (pGroup)
            {
                auto qVec = pGroup->getGroupList().toVector();
                auto stdShapes = qVec.toStdVector();

                generateEmptyMoveEdges(stdShapes, lastShapeLastPt, bUseLastPt, bAvoidObstacle);

                continue;
            }
        }

        if (DRAWTYPE_TEXT == pShape->getDrawType())
        {
            auto pCurve = dynamic_cast<Curve*>(shapes[i]);
            if (pCurve)
            {
                if (i == 0 && !bUseLastPt)
                {
                    pCurve->releaseFastMoveList();
                }
                else
                {
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;

                    pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);

                    lastShapeLastPt = pCurve->GetLastPoint();
                }

                continue;
            }
        }

        if (DRAWTYPE_POINT == pShape->getDrawType())
        {
            auto pCurve = dynamic_cast<Curve*>(shapes[i]);
            if (pCurve)
            {
                if (i == 0 && !bUseLastPt)
                {
                    pCurve->releaseFastMoveList();
                }
                else
                {
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;

                    pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);

                    lastShapeLastPt = pCurve->GetLastPoint();
                }

                continue;
            }
        }

        if (DRAWTYPE_ELLIPSE == pShape->getDrawType() || DRAWTYPE_CIRCLE == pShape->getDrawType())
        {
            auto pCurve = dynamic_cast<Curve*>(shapes[i]);
            if (pCurve)
            {
                if (i == 0 && !bUseLastPt)
                {
                    pCurve->releaseFastMoveList();
                }
                else
                {
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;

                    pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);

                    lastShapeLastPt = pCurve->GetLastPoint();
                }

                continue;
            }
        }

        {
            auto pCurve = dynamic_cast<Curve*>(pShape);//dynamic_cast<Curve*>(shapes[i]);
            if (pCurve)
            {
                if (i == 0 && !bUseLastPt)
                {
                    pCurve->releaseFastMoveList();
                }
                else
                {
                    QList<CDraw*> tAvoidanceList;
                    QString strErr = "";
                    int nType = 0;

                    pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);

                    lastShapeLastPt = pCurve->GetLastPoint();
                }
            }
        }
    }
}

void BusinessUtility::generateEmptyMoveEdges(std::vector<Curve*>& curves, bool bAvoidObstacle)
{
    LOG_INFO("generateEmptyMoveEdges (vector<Curve*>) called with " << curves.size() << " curves");
    
    for (int i = 0; i < curves.size(); i++)
    {
        auto pCurve = curves[i];
        if (!pCurve) {
            LOG_ERROR("Null curve at index " << i);
            continue;
        }

        MxPoint lastShapeLastPt{ 0, 0 };
        if (i > 0)
        {
            auto lastCurve = curves[i - 1];

            std::optional<MxPoint> maybePt = getLastPointWithTech(lastCurve);

            if (!maybePt.has_value())
            {
                LOG_ERROR("Failed to get last point from previous curve at index " << (i-1));
                return;
            }

            lastShapeLastPt = maybePt.value();
        }

        QList<CDraw*> tAvoidanceList;
        QString strErr = "";
        int nType = 0;
        pCurve->CreateFastMoveCurve(lastShapeLastPt, tAvoidanceList, strErr, nType);
    }
    
    LOG_INFO("generateEmptyMoveEdges (vector<Curve*>) completed");
}

void BusinessUtility::generateEmptyMoveEdges(QList<CDraw*>& shapes, int mode)
{
    if (shapes.isEmpty()) {
        LOG_WARNING("shapes is empty in generateEmptyMoveEdges");
        return;
    }
    
    auto qVec = shapes.toVector();
    auto stdShapes = qVec.toStdVector();

    bool bAvoidObstacle = false;
    if (1 == mode)
    {
        bAvoidObstacle = true;
    }

    MxPoint lastShapeLastPt{ 0, 0 };
    bool bUseLastPt = false;
    generateEmptyMoveEdges(stdShapes, lastShapeLastPt, bUseLastPt, bAvoidObstacle);
}

EleBasePtr BusinessUtility::getEleWithoutTech(Curve* pCurve, bool firstOrLast)
{
    if (!pCurve)
    {
        LOG_ERROR("pCurve is null in getEleWithoutTech");
        return nullptr;
    }

    int n = pCurve->GetEleListCount();
    if (n == 0)
    {
        LOG_WARNING("Curve has no elements in getEleWithoutTech");
        return nullptr;
    }

    for (int i = 0; i < n; i++)
    {
        ElementBase* pEdge = pCurve->GetEleListNode(i);
        if (TECH_NONE == pEdge->getTechType())
        {
        }
    }

    return EleBasePtr();
}

std::optional<MxPoint> BusinessUtility::getFirstPointWithTech(Curve* pCurve)
{
    if (!pCurve)
    {
        LOG_ERROR("pCurve is null in getFirstPointWithTech");
        return std::nullopt;
    }

    auto compEles = pCurve->getCompensateList();
    int nComp = compEles.size();

    if (nComp == 0)
    {
        int n = pCurve->GetEleListCount();
        if (n == 0)
        {
            LOG_WARNING("Curve has no elements in getFirstPointWithTech");
            return std::nullopt;
        }

        auto eles = pCurve->GetEleList();

        for (int i = 0; i < n; i++)
        {
            auto pEdge = eles.at(i);

            if (!pEdge)
            {
                LOG_ERROR("Null element at index " << i << " in getFirstPointWithTech");
                return std::nullopt;
            }

            // lead in edges
            QList<ElementBase*> leadInEdges = pEdge->getLeadInElements();
            if (leadInEdges.size() > 0)
            {
                return leadInEdges[0]->GetFirstPoint();
            }

            // skip gap cut edge
            auto type = pEdge->getTechType();
            if (TECH_UNDERCUT == type)
            {
                continue;
            }

            //TECH_OVERCUT,
            return pEdge->GetFirstPoint();
        }
    }
    else {
        if (nComp == 0)
        {
            return std::nullopt;
        }

        for (int i = 0; i < nComp; i++) {
            ElementBase* pEdge = compEles[i];
            if (!pEdge)
            {
                return std::nullopt;
            }
            // lead in edges
            QList<ElementBase*> leadInEdges = pEdge->getLeadInElements();
            if (leadInEdges.size() > 0)
            {
                return leadInEdges[0]->GetFirstPoint();
            }

            // skip gap cut edge
            auto type = pEdge->getTechType();
            if (TECH_UNDERCUT == type)
            {
                continue;
            }

            //TECH_OVERCUT,
            return pEdge->GetFirstPoint();
        }
    }

    return std::nullopt;
}

std::optional<MxPoint> BusinessUtility::getLastPointWithTech(Curve* pCurve)
{
    if (!pCurve)
    {
        LOG_ERROR("pCurve is null in getLastPointWithTech");
        return std::nullopt;
    }

    auto compEles = pCurve->getCompensateList();
    int nComp = compEles.size();

    if (nComp == 0) {
        int n = pCurve->GetEleListCount();
        if (n == 0)
        {
            LOG_WARNING("Curve has no elements in getLastPointWithTech");
            return std::nullopt;
        }

        auto eles = pCurve->GetEleList();

        for (int i = n - 1; i > -1; i--)
        {
            auto pEdge = eles.at(i);

            if (!pEdge)
            {
                LOG_ERROR("Null element at index " << i << " in getLastPointWithTech");
                return std::nullopt;
            }

            // lead out edges
            QList<ElementBase*> leadOutEdges = pEdge->getLeadOutElements();
            if (leadOutEdges.size() > 0)
            {
                return leadOutEdges.last()->GetLastPoint();
            }

            auto type = pEdge->getTechType();
            if (TECH_UNDERCUT == type)
            {
                continue;
            }

            if (ELEMENT_POLYLINE == pEdge->getElementType())
            {
                auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

                if (!pPolyline)
                {
                    continue;
                }

                int nPt = pPolyline->GetPtListCount();
                if (nPt == 0)
                {
                    continue;
                }
            }

            //TECH_OVERCUT,
            return pEdge->GetLastPoint();
        }
    }
    else {
        if (nComp == 0)
        {
            return std::nullopt;
        }
        for (int i = nComp - 1; i > -1; i--) {
            ElementBase* pEdge = compEles[i];
            if (!pEdge)
            {
                return std::nullopt;
            }

            // lead out edges
            QList<ElementBase*> leadOutEdges = pEdge->getLeadOutElements();
            if (leadOutEdges.size() > 0)
            {
                return leadOutEdges.last()->GetLastPoint();
            }

            auto type = pEdge->getTechType();
            if (TECH_UNDERCUT == type)
            {
                continue;
            }

            if (ELEMENT_POLYLINE == pEdge->getElementType())
            {
                auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);

                if (!pPolyline)
                {
                    continue;
                }

                int nPt = pPolyline->GetPtListCount();
                if (nPt == 0)
                {
                    continue;
                }
            }

            //TECH_OVERCUT,
            return pEdge->GetLastPoint();
        }
    }

    return std::nullopt;
}

bool BusinessUtility::offsetSegTwoSides(MxPoint ps, MxPoint pe, int offset, MxPoint& p11, MxPoint& p12, MxPoint& p21,
    MxPoint& p22)
{
    bool onLeft = true;
    GeoUtility::offsetSeg(ps, pe, offset, onLeft, p11, p12);
    GeoUtility::offsetSeg(ps, pe, offset, !onLeft, p21, p22);

    return true;
}

std::pair<bool, std::vector<Curve*>> BusinessUtility::cutCurve(Curve* pCurve, MxPoint p1, MxPoint p2)
{
    if (!pCurve)
    {
        LOG_ERROR("pCurve is null in BusinessUtility::cutCurve");
        return {};
    }

    LOG_INFO("BusinessUtility::cutCurve called");
    
    int nEdge = pCurve->GetEleListCount();
    if (nEdge == 0)
    {
        LOG_WARNING("Curve has no elements");
        return { false, {} };
    }

    std::vector<Curve*> newCurves;

    bool success = false;
    //  ele id, pt id, inter pts
    std::vector<std::tuple<int, std::vector<int>, std::vector<MxPoint>>> cutInfoVec;

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < nEdge; i++)
    {
        auto pEle = eles.at(i);

        std::vector<int> edgeIndex;
        std::vector<MxPoint> interPts;
        bool sweepFromLeft;
        EdgeRel rel = GeoUtility::calcSegEdgeRel(p1, p2, pEle, interPts, edgeIndex, sweepFromLeft);
        if (EdgeRel::EDGE_REL_ON_EDGE != rel && EdgeRel::EDGE_REL_INTERSECT_ONE != rel &&
            EdgeRel::EDGE_REL_INTERSECT_TWO != rel && EdgeRel::EDGE_REL_INTERSECT_MANY != rel)
        {
            continue;
        }

        auto tp = std::make_tuple(i, edgeIndex, interPts);
        cutInfoVec.push_back(tp);
    }

    if (cutInfoVec.size() == 0)
    {
        return { false, {} };
    }

    int lastEleId = -1;
    std::vector<EleBasePtr> lastNewEles;

    int nCutInfoVec = cutInfoVec.size();

    for (int i = 0; i < nCutInfoVec; i++)
    {
        auto& info = cutInfoVec[i];
        auto [eleId, edgeIds, interPts] = info;

        auto pElement = eles.at(eleId);

        std::optional<std::vector<EleBasePtr>> maybeEles = GeoUtility::splitElement(pElement, edgeIds, interPts);
        if (!maybeEles.has_value())
        {
            return { false, {} };
        }

        std::vector<EleBasePtr> newEles = maybeEles.value();
        int nNewEle = newEles.size();

        if (nEdge == 1 && nCutInfoVec == 1)
        {
            for (auto ele : newEles)
            {
                auto pNewCurve = new Curve();
                pNewCurve->append(ele);
                newCurves.push_back(pNewCurve);
            }
            break;
        }
        if (nCutInfoVec == 1)
        {
            lastNewEles = newEles;
        }

        // first part
        if (i == 0)
        {
            auto pNewCurve = new Curve();

            // orig eles
            for (int j = 0; j < eleId; j++)
            {
                auto pEle = eles.at(j);

                auto pClone = pEle->Clone();
                freezeElement(pClone);

                pNewCurve->append(pClone);
            }

            if (nNewEle > 0)
            {
                pNewCurve->append(newEles[0]);
            }
            newCurves.push_back(pNewCurve);
        }

        // middle part
        //if (nCutInfoVec == 1)
        //{
        //    Curve* pNewCurve = new Curve();
        //    if (nNewEle > 0)
        //    {
        //        pNewCurve->append(newEles[0]);
        //    }
        //}
        //else
        if (i > 0 && i <= nCutInfoVec - 1)
        {
            auto pNewCurve = new Curve();

            for (int j = 1; j < lastNewEles.size(); j++)
            {
                pNewCurve->append(lastNewEles.back());
            }

            // orig ele
            for (int j = lastEleId + 1; j < eleId; j++)
            {
                auto pClone = eles.at(j)->Clone();;

                freezeElement(pClone);

                pNewCurve->append(pClone);
            }

            if (pElement->getElementType() == ELEMENT_POLYLINE && nNewEle > 2)
            {
                for (int j = 1; j < nNewEle - 1; j++)
                {
                    auto ele = newEles[j];
                    auto pNewCurve = new Curve();
                    pNewCurve->append(ele);
                    newCurves.push_back(pNewCurve);
                }
            }

            if (nNewEle > 0)
            {
                pNewCurve->append(newEles[0]);
            }

            newCurves.push_back(pNewCurve);
        }

        // last part
        if (i == nCutInfoVec - 1)
        {
            auto pNewCurve = new Curve();

            if (nNewEle > 0)
            {
                pNewCurve->append(newEles.back());
            }

            // orig eles
            for (int j = eleId + 1; j < nEdge; j++)
            {
                auto pEle = eles.at(j);

                auto pClone = pEle->Clone();
                freezeElement(pClone);

                pNewCurve->append(pClone);
            }

            newCurves.push_back(pNewCurve);
        }

        lastNewEles = newEles;
        lastEleId = eleId;
    }

    // set color
    int nLayer = pCurve->GetEleListNode(0)->getLayer();
    auto strColor = CDraw::GetCadColor(nLayer).name();

    for (auto curve : newCurves)
    {
        curve->SetDrawPen(strColor, nLayer);
        curve->setLayer(nLayer);
    }

    success = true;
    LOG_INFO("BusinessUtility::cutCurve completed - created " << newCurves.size() << " new curves");
    return std::make_pair(success, newCurves);
}

void BusinessUtility::cutDrawings(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2,
    std::vector<CDraw*>& newCurves, std::vector<CDraw*>& toRemoveDrawings,
    std::vector<Curve*>& toDeleteCurves, std::vector<Curve*>& toKeepCurves)
{
    LOG_INFO("BusinessUtility::cutDrawings called with " << drawings.size() << " drawings");
    
    if (drawings.empty()) {
        LOG_WARNING("drawings is empty");
        return;
    }
    
    int processedDrawings = 0;
    int totalCurves = 0;
    for (auto drawing : drawings)
    {
        if (!drawing) {
            LOG_ERROR("Null drawing in cutDrawings");
            continue;
        }
        
        DCurves curves = GeoUtility::explode(drawing);
        totalCurves += curves.size();

        bool anyCurveBroken = false;
        for (auto pCurve : curves)
        {
            if (!pCurve) {
                LOG_ERROR("Null pCurve in cutDrawings");
                continue;
            }
            
            auto [success, curves] = cutCurve(pCurve, p1, p2);
            if (success)
            {
                anyCurveBroken = true;
                newCurves.insert(newCurves.end(), curves.begin(), curves.end());
                toDeleteCurves.push_back(pCurve);
            }
            else
            {
                toKeepCurves.push_back(pCurve);
            }
        }

        if (anyCurveBroken)
        {
            toRemoveDrawings.push_back(drawing);
            processedDrawings++;
        }
    }
    
    LOG_INFO("BusinessUtility::cutDrawings completed - processed " << processedDrawings << " drawings, total curves: " << totalCurves << ", new curves: " << newCurves.size());
}

bool BusinessUtility::deleteCurveFromDrawing(CDraw* pDraw, Curve* pCurve)
{
    LOG_INFO("deleteCurveFromDrawing called");
    
    if (!pDraw)
    {
        LOG_ERROR("pDraw is null in deleteCurveFromDrawing");
        return false;
    }
    
    if (!pCurve) {
        LOG_ERROR("pCurve is null in deleteCurveFromDrawing");
        return false;
    }

    if (pDraw->getDrawType() == DRAWTYPE_CURVE)
    {
        if (pDraw == pCurve)
        {
            delete pCurve;
            pCurve = nullptr;
            LOG_INFO("deleteCurveFromDrawing: deleted curve from DRAWTYPE_CURVE");
            return true;
        }

        LOG_WARNING("deleteCurveFromDrawing: DRAWTYPE_CURVE not matched");
        return false;
    }

    if (pDraw->getDrawType() == DRAWTYPE_PIECE)
    {
        bool ok = false;
        if (auto pPiece = dynamic_cast<CPiece*>(pDraw))
        {
            ok = pPiece->m_CurveList.removeOne(pCurve);
            if (ok) {
                LOG_INFO("deleteCurveFromDrawing: removed curve from DRAWTYPE_PIECE");
            } else {
                LOG_WARNING("deleteCurveFromDrawing: failed to remove curve from DRAWTYPE_PIECE");
            }
        }
        else {
            LOG_ERROR("Failed to cast to CPiece in deleteCurveFromDrawing");
        }

        return ok;
    }

    if (pDraw->getDrawType() == DRAWTYPE_GROUP)
    {
        if (auto pGroup = static_cast<CGroup*>(pDraw))
        {
            auto groupList = pGroup->getGroupList();
            for (auto& pGroupItem : groupList)
            {
                if (!pGroupItem) {
                    LOG_ERROR("Null group item in deleteCurveFromDrawing");
                    continue;
                }
                bool ok = deleteCurveFromDrawing(pGroupItem, pCurve);
                if (ok) return ok;
            }
        }
        else {
            LOG_ERROR("Failed to cast to CGroup in deleteCurveFromDrawing");
        }
    }

    LOG_WARNING("deleteCurveFromDrawing: could not find curve to delete");
    return false;
}

bool BusinessUtility::extSegToSeg(MxPoint p11, MxPoint p12, MxPoint p21, MxPoint p22, MxPoint& newPS, MxPoint& newPE)
{
    MxPoint interPt;
    bool ok = GeoUtility::calcLinesInter(p11, p12, p21, p22, interPt);
    if (!ok)
    {
        LOG_WARNING("Failed to calculate line intersection in extSegToSeg");
        return false;
    }

    double d1 = GeoUtility::ptToPtDistSimple(p11, interPt);
    double d2 = GeoUtility::ptToPtDistSimple(p12, interPt);
    if (d1 < d2)
    {
        newPS = interPt;
        newPE = p12;
    }
    else
    {
        newPS = p11;
        newPE = interPt;
    }

    return ok;
}

bool BusinessUtility::extSegToArc(MxPoint segPS, MxPoint segPE, MxPoint arcPS, MxPoint arcPE, MxPoint pc, int r,
    bool ccw, bool extStart, MxPoint& newPS, MxPoint& newPE)
{
    MxPoint interPt1;
    MxPoint interPt2;
    EdgeRel rel = GeoUtility::calcSegCircleRel(segPS, segPE, pc, r, interPt1, interPt2);
    if (rel != EdgeRel::EDGE_REL_INTERSECT_ONE && rel != EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        LOG_WARNING("Segment and arc/circle do not intersect in extSegToArc");
        return false;
    }

    if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
    {
        if (GeoUtility::isPtOnArcSimple(interPt1, arcPS, arcPE, pc, r, ccw))
        {
            return false;
        }

        double dist1 = GeoUtility::ptToPtDist(segPS, interPt1);
        double dist2 = GeoUtility::ptToPtDist(segPE, interPt2);

        if (extStart)
        {
            if (GeoUtility::samePoint(segPS, interPt1))
            {
                return false;
            }

            if (dist1 < dist2)
            {
                newPS = interPt1;
                newPE = segPE;
                return true;
            }
            return false;
        }
        if (GeoUtility::samePoint(segPE, interPt1))
        {
            return false;
        }

        if (dist2 < dist1)
        {
            newPS = segPS;
            newPE = interPt1;
            return true;
        }
        return false;
    }

    if (rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
    {
        if (extStart)
        {
            double dist1 = GeoUtility::ptToPtDist(segPS, interPt1);
            double dist2 = GeoUtility::ptToPtDist(segPE, interPt2);
            if (extStart && dist1 < dist2)
            {
            }
        }
    }

    return false;
}

bool BusinessUtility::extArcToSeg(MxPoint arcPS, MxPoint arcPE, MxPoint pc, int r, MxPoint segPS, MxPoint segPE,
    MxPoint& newPS, MxPoint& newPE)
{
    return false;
}

std::optional<MxArcPtr> BusinessUtility::calcTangentArc(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle,
    int tangentR)
{
    if (!pCurve)
    {
        LOG_ERROR("pCurve is null in calcTangentArc");
        return std::nullopt;
    }

    int val = GeoUtility::isAtNode(pCurve, eleId, ptId, ptOnEle);
    if (val < 0)
    {
        LOG_WARNING("Point is not at node in calcTangentArc");
        return std::nullopt;
    }

    bool bClosed = GeoUtility::isClosedCurve(pCurve);
    // first pt of first ele
    if (!bClosed && 0 == eleId && 0 == val)
    {
        LOG_WARNING("calcTangentArc: point is at first pt of unclosed curve");
        return std::nullopt;
    }

    // last pt of last ele
    int nEle = pCurve->GetEleListCount();
    if (!bClosed && nEle - 1 == eleId && val > 0)
    {
        auto lastPt = pCurve->GetLastPoint();

        if (GeoUtility::samePoint(lastPt, ptOnEle))
        {
            LOG_WARNING("calcTangentArc: point is at last pt of unclosed curve");
            return std::nullopt;
        }
    }

    // at inner node of polyline
    bool bAtPolylineInnerNode = false;
    auto pEle = pCurve->GetEleListNode(eleId);

    if (val > 0 && pEle->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            LOG_ERROR("Failed to cast element to polyline in calcTangentArc");
            return std::nullopt;
        }

        int nPt = pPolyline->GetPtListCount();
        if (nPt > 2 && val < nPt - 1)
        {
            bAtPolylineInnerNode = true;
        }
    }

    // case 1 : at inner node
    if (bAtPolylineInnerNode)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            LOG_ERROR("Failed to cast to polyline in case 1 of calcTangentArc");
            return std::nullopt;
        }

        auto p1 = pPolyline->GetPtListNode(ptId - 1);
        auto p2 = pPolyline->GetPtListNode(ptId);
        auto p3 = pPolyline->GetPtListNode(ptId + 1);

        std::optional<MxArcPtr> maybeArc = GeoUtility::calcTangentArc(p1, p2, p3, tangentR);
        return maybeArc;
    }

    EleBasePtr pEle1 = nullptr;
    EleBasePtr pEle2 = nullptr;
    auto eles = pCurve->GetEleList();

    if (!bAtPolylineInnerNode)
    {
        auto pEle = eles.at(eleId);
        auto firstPt = pEle->GetFirstPoint();
        bool atStartPt = GeoUtility::samePoint(firstPt, ptOnEle);

        if (atStartPt)
        {
            if (eleId == 0 && !bClosed)
            {
                LOG_WARNING("calcTangentArc: at start of first element in unclosed curve");
                return std::nullopt;
            }

            pEle1 = getPreviousEleWithoutTech(eles, eleId);
            pEle2 = eles.at(eleId);
        }
        else
        {
            if (nEle - 1 == eleId)
            {
                pEle1 = getPreviousEleWithoutTech(eles, eleId);
                pEle2 = eles.at(eleId);
            }
            else
            {
                pEle1 = eles.at(eleId);
                pEle2 = getNextEleWithoutTech(eles, eleId);
            }
        }
    }

    if (!pEle1) {
        LOG_ERROR("pEle1 is null in calcTangentArc");
        return std::nullopt;
    }
    if (!pEle2) {
        LOG_ERROR("pEle2 is null in calcTangentArc");
        return std::nullopt;
    }

    // case 2
    if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_ARC)
    {
        auto pArc1 = dynamic_cast<ElementArc*>(pEle1);
        auto pArc2 = dynamic_cast<ElementArc*>(pEle2);
        if (!pArc1 || !pArc2)
        {
            LOG_ERROR("Failed to cast to arc in case 2 of calcTangentArc");
            return std::nullopt;
        }

        std::optional<MxArcPtr> maybeArc = GeoUtility::calcTangentArc(pArc1, pArc2, tangentR);
        return maybeArc;
    }

    // case 3
    if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEle1);
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEle2);

        if (!pPolyline1 || !pPolyline2)
        {
            LOG_ERROR("Failed to cast to polyline in case 3 of calcTangentArc");
            return std::nullopt;
        }

        std::optional<MxArcPtr> maybeArc = GeoUtility::calcTangentArc(pPolyline1, pPolyline2, tangentR);
        return maybeArc;
    }

    // case 4
    if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_ARC)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle1);
        auto pArc = dynamic_cast<ElementArc*>(pEle2);

        if (!pPolyline || !pArc)
        {
            LOG_ERROR("Failed to cast in case 4 of calcTangentArc");
            return std::nullopt;
        }

        std::optional<MxArcPtr> maybeArc = GeoUtility::calcTangentArc(pArc, pPolyline, tangentR);
        return maybeArc;
    }

    // case 5
    if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle2);
        auto pArc = dynamic_cast<ElementArc*>(pEle1);

        if (!pPolyline || !pArc)
        {
            LOG_ERROR("Failed to cast in case 5 of calcTangentArc");
            return std::nullopt;
        }

        std::optional<MxArcPtr> maybeArc = GeoUtility::calcTangentArc(pArc, pPolyline, tangentR);
        return maybeArc;
    }

    return std::nullopt;
}

// chamfer
bool BusinessUtility::insertSmoothArc(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, ElementArc* pSmoothArc)
{
    if (!pCurve) {
        LOG_ERROR("pCurve is null in insertSmoothArc");
        return false;
    }
    
    if (!pSmoothArc) {
        LOG_ERROR("pSmoothArc is null in insertSmoothArc");
        return false;
    }
    
    int val = GeoUtility::isAtNode(pCurve, eleId, ptId, ptOnEle);
    if (val < 0)
    {
        LOG_WARNING("Point is not at node in insertSmoothArc");
        return false;
    }

    bool bClosed = GeoUtility::isClosedCurve(pCurve);
    // first pt of first ele
    if (!bClosed && 0 == eleId && 0 == val)
    {
        LOG_WARNING("insertSmoothArc: point is at first pt of unclosed curve");
        return false;
    }

    // last pt of last ele
    int nEle = pCurve->GetEleListCount();
    if (!bClosed && nEle - 1 == eleId && val > 0)
    {
        auto lastPt = pCurve->GetLastPoint();

        if (GeoUtility::samePoint(lastPt, ptOnEle))
        {
            LOG_WARNING("insertSmoothArc: point is at last pt of unclosed curve");

            return false;
        }
    }

    // at inner node of polyline
    bool bAtPolylineInnerNode = false;
    auto pEle = pCurve->GetEleListNode(eleId);
    if (val > 0 && pEle->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return false;
        }

        int nPt = pPolyline->GetPtListCount();
        if (nPt > 2 && val < nPt - 1)
        {
            bAtPolylineInnerNode = true;
        }
    }

    // case 1 : at inner node
    if (bAtPolylineInnerNode)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return false;
        }

        int nPt = pPolyline->GetPtListCount();
        ElePolyPtr pNewPoly1 = clonePartOfPolyline(pPolyline, 0, ptId - 1);
        ElePolyPtr pNewPoly2 = clonePartOfPolyline(pPolyline, ptId + 1, nPt - 1);

        pNewPoly1->PushBackListNode(pSmoothArc->getStart());
        pNewPoly2->insertListNode(0, pSmoothArc->getEnd());

        delete pPolyline;
        pPolyline = nullptr;

        pCurve->SetEleListNode(eleId, pNewPoly1);
        pCurve->insertEleListNode(eleId + 1, pSmoothArc);
        pCurve->insertEleListNode(eleId + 2, pNewPoly2);

        if (!GeoUtility::isClosedCurve(pCurve))
        {
            int a = 1;
        }

        return true;
    }

    EleBasePtr pEle1 = nullptr;
    EleBasePtr pEle2 = nullptr;
    int eleId1 = -1;
    int eleId2 = -1;
    if (!bAtPolylineInnerNode)
    {
        auto pEle = pCurve->GetEleListNode(eleId);
        auto firstPt = pEle->GetFirstPoint();
        bool atStartPt = GeoUtility::samePoint(firstPt, ptOnEle);

        if (atStartPt)
        {
            if (eleId == 0 && !bClosed)
            {
                return false;
            }
            eleId1 = (eleId - 1 + nEle) % nEle;
            eleId2 = eleId;
            pEle1 = pCurve->GetEleListNode(eleId1);
            pEle2 = pCurve->GetEleListNode(eleId2);
        }
        else
        {
            if (nEle - 1 == eleId)
            {
                eleId1 = (eleId - 1 + nEle) % nEle;
                eleId2 = eleId;
                pEle1 = pCurve->GetEleListNode((eleId - 1 + nEle) % nEle);
                pEle2 = pCurve->GetEleListNode(eleId);
            }
            else
            {
                eleId1 = eleId;
                eleId2 = eleId + 1;
                pEle1 = pCurve->GetEleListNode(eleId);
                pEle2 = pCurve->GetEleListNode(eleId + 1);
            }
        }
    }

    if (!pEle1 || !pEle2)
    {
        return false;
    }

    pEle1->deleteLeadOutElements();
    pEle2->deleteLeadInElements();

    // case 2
    if (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_ARC)
    {
        auto pArc1 = dynamic_cast<ElementArc*>(pEle1);
        auto pArc2 = dynamic_cast<ElementArc*>(pEle2);
        if (!pArc1 || !pArc2)
        {
            return false;
        }

        auto pe1 = pArc1->getEnd();
        auto ps2 = pArc2->getStart();

        auto ps1 = pArc1->getStart();
        auto pe2 = pArc2->getEnd();

        bool bConnectAtArc1End = GeoUtility::samePoint(pe1, ps2);
        bool bConnectAtArc2End = GeoUtility::samePoint(ps1, pe2);
        if (!bConnectAtArc1End && !bConnectAtArc2End)
        {
            return false;
        }

        pArc1->setDirty(true);
        pArc2->setDirty(true);

        if (bConnectAtArc1End)
        {
            pArc1->setEnd(pSmoothArc->getStart());
            pCurve->insertEleListNode(eleId2, pSmoothArc);
            pArc2->setStart(pSmoothArc->getEnd());
        }
        else
        {
            pArc2->setDirty(true);
            pArc2->setEnd(pSmoothArc->getStart());
            pCurve->insertEleListNode(eleId2, pSmoothArc);
            pArc1->setStart(pSmoothArc->getEnd());
        }

        pArc1->setDirty(false);
        pArc2->setDirty(false);

        return true;
    }

    // case 3
    if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEle1);
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEle2);

        if (!pPolyline1 || !pPolyline2)
        {
            return false;
        }

        auto pe1 = pPolyline1->GetPtListLast();
        auto ps2 = pPolyline2->GetPtListFirst();
        bool bConnectAtPoly1End = GeoUtility::samePoint(pe1, ps2);

        auto pe2 = pPolyline2->GetPtListLast();
        auto ps1 = pPolyline1->GetPtListFirst();
        bool bConnectAtPoly2End = GeoUtility::samePoint(pe2, ps1);
        if (!bConnectAtPoly1End && !bConnectAtPoly2End)
        {
            return false;
        }

        auto arcPS = pSmoothArc->getStart();
        auto arcPE = pSmoothArc->getEnd();

        if (bConnectAtPoly1End)
        {
            int s1 = pPolyline1->GetPtListCount();
            pPolyline1->SetPtListNode(s1 - 1, arcPS);

            pPolyline2->SetPtListNode(0, arcPE);

            pCurve->insertEleListNode(eleId2, pSmoothArc);
        }
        else
        {
            int s2 = pPolyline2->GetPtListCount();
            pPolyline2->SetPtListNode(s2 - 1, arcPE);

            pPolyline1->SetPtListNode(0, arcPS);

            pCurve->insertEleListNode(eleId1, pSmoothArc);
        }

        if (!GeoUtility::isClosedCurve(pCurve))
        {
            int a = 1;
        }

        return true;
    }

    // case 4, 5
    if ((pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_ARC) ||
        (pEle1->getElementType() == ELEMENT_ARC && pEle2->getElementType() == ELEMENT_POLYLINE))
    {
        ElePolyPtr pPolyline = nullptr;
        ElementArc* pArc = nullptr;

        if (pEle1->getElementType() == ELEMENT_POLYLINE && pEle2->getElementType() == ELEMENT_ARC)
        {
            pPolyline = dynamic_cast<ElePolyPtr>(pEle1);
            pArc = dynamic_cast<ElementArc*>(pEle2);
        }
        else
        {
            pPolyline = dynamic_cast<ElePolyPtr>(pEle2);
            pArc = dynamic_cast<ElementArc*>(pEle1);
        }

        if (!pPolyline || !pArc)
        {
            return false;
        }

        auto ps1 = pPolyline->GetPtListFirst();
        auto pe2 = pArc->getEnd();
        bool bConnectAtArcEnd = GeoUtility::samePoint(ps1, pe2);

        auto pe1 = pPolyline->GetPtListLast();
        auto ps2 = pArc->getStart();
        bool bConnectAtPolyEnd = GeoUtility::samePoint(pe1, ps2);

        if (!bConnectAtPolyEnd && !bConnectAtArcEnd)
        {
            return false;
        }

        pArc->setDirty(true);
        if (bConnectAtPolyEnd)
        {
            int s = pPolyline->GetPtListCount();
            pPolyline->SetPtListNode(s - 1, pSmoothArc->getStart());
            pArc->setStart(pSmoothArc->getEnd());
        }
        else
        {
            pArc->setEnd(pSmoothArc->getStart());
            int s = pPolyline->GetPtListCount();
            pPolyline->SetPtListNode(0, pSmoothArc->getEnd());
        }

        auto pc = pArc->getCenter();
        auto ps = pArc->getStart();
        auto pe = pArc->getEnd();
        bool ccw = pArc->getCCW();

        auto basePointList = BaseGeoUtil::arcToPoints(ps, pe, pc, ccw, M_PI / 50, false);
        pArc->setPoints(basePointList);

        pArc->setDirty(false);

        pCurve->insertEleListNode(eleId + 1, pSmoothArc);

        return true;
    }

    return false;
}

double BusinessUtility::calcPartialCurveLength(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle, bool fromStart)
{
    double totalLength = 0;

    int end = eleId > 1 ? eleId : 1;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < end; i++)
    {
        auto pEle = eles.at(i);

        double len = 0;

        // calc edge full length
        if (i < eleId)
        {
            len = GeoUtility::calcEdgeLen(pEle);
        }
        else
        {
            len = GeoUtility::calcPartialEdgeLen(pEle, ptId, ptOnEle);
        }

        totalLength += len;
    }

    if (!fromStart)
    {
        double fullLen = calcCurveLength(pCurve);
        totalLength = fullLen - totalLength;
    }

    return totalLength;
}

double BusinessUtility::calcPartialCurveLength(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle, int ele2Id,
    int pt2Id, MxPoint pt2OnEle)
{
    return 0.0;
}

double BusinessUtility::calcCurveLength(Curve* pCurve)
{
    if (!pCurve)
    {
        return 0;
    }

    double totalLen = 0;

    auto eles = pCurve->GetEleList();
    int s = eles.size();

    for (int i = 0; i < s; i++)
    {
        auto pEle = eles.at(i);
        double len = GeoUtility::calcEdgeLen(pEle);
        totalLen += len;
    }

    return totalLen;
}

double BusinessUtility::calcElementsLength(std::vector<EleBasePtr>& eles)
{
    double totalLen = 0;

    for (auto ele : eles)
    {
        double len = GeoUtility::calcEdgeLen(ele);
        totalLen += len;
    }

    return totalLen;
}

MxArcPtr BusinessUtility::clonePartOfArc(MxArcPtr pArc, MxPoint ptOnArc, PartialEleDir dir)
{
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    auto pNewArc = new ElementArc();
    pNewArc->setDirty(true);

    pNewArc->setCenter(pc);
    pNewArc->setRadius(r);

    if (PD_START_TO_MID == dir)
    {
        pNewArc->setStart(ps);
        pNewArc->setEnd(ptOnArc);
        pNewArc->setCCW(ccw);
    }
    else if (PD_MID_TO_START == dir)
    {
        pNewArc->setEnd(ptOnArc);
        pNewArc->setStart(ps);
        pNewArc->setCCW(!ccw);
    }
    else if (PD_END_TO_MID == dir)
    {
        pNewArc->setStart(pe);
        pNewArc->setEnd(ptOnArc);
        pNewArc->setCCW(!ccw);
    }
    else if (PD_MID_TO_END == dir)
    {
        pNewArc->setStart(ptOnArc);
        pNewArc->setEnd(pe);
        pNewArc->setCCW(ccw);
    }

    int localR;
    MxPoint localPS = pNewArc->getStart();
    MxPoint localPE = pNewArc->getEnd();
    MxPoint midPt;
    GeoUtility::calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);
    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

MxArcPtr BusinessUtility::clonePartOfArc(MxArcPtr pArc, MxPoint ptOnArc1, MxPoint ptOnArc2, bool bOrigDir)
{
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    bool ccw = pArc->getCCW();

    if (!GeoUtility::samePoint(ps, pe))
    {
        double angle = GeoUtility::calcSweepAngle(ps, pe, pc, ccw);
        double angle1 = GeoUtility::calcSweepAngle(ps, ptOnArc1, pc, ccw);
        double angle2 = GeoUtility::calcSweepAngle(ps, ptOnArc2, pc, ccw);

        if (angle < 0 && angle1 < 0 && angle2 <= 0)
        {
            double a = abs(angle);
            double a1 = abs(angle1);
            double a2 = abs(angle2);

            if (a1 < a && a2 < a && a2 < a1)
            {
                return nullptr;
            }
        }
        else if (angle > 0 && angle1 > 0 && angle2 >= 0)
        {
            double a = abs(angle);
            double a1 = abs(angle1);
            double a2 = abs(angle2);

            if (a1 < a && a2 < a && a2 < a1)
            {
                return nullptr;
            }
        }
    }

    auto pNewArc = new ElementArc();
    pNewArc->setDirty(true);

    pNewArc->setStart(ptOnArc1);
    pNewArc->setEnd(ptOnArc2);
    if (bOrigDir)
    {
        pNewArc->setCCW(ccw);
    }
    else
    {
        //pNewArc->setStart(ptOnArc2);
        //pNewArc->setEnd(ptOnArc1);
        pNewArc->setCCW(!ccw);
    }

    pNewArc->setCenter(pc);
    pNewArc->setRadius(pArc->getRadius());

    int localR;
    MxPoint localPS = pNewArc->getStart();
    MxPoint localPE = pNewArc->getEnd();
    MxPoint midPt;
    GeoUtility::calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);

    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

MxArcPtr BusinessUtility::clonePartOfCircle(MxCirclePtr pCircle, MxPoint ptOnCircle, PartialEleDir dir)
{
    auto ps = pCircle->getStart();
    auto pe = ps;
    auto pc = pCircle->getCenter();
    int r = pCircle->getRadius();
    bool ccw = pCircle->getCCW();

    auto pNewArc = new ElementArc();
    pNewArc->setDirty(true);

    if (PD_START_TO_MID == dir)
    {
        pNewArc->setStart(ps);
        pNewArc->setEnd(ptOnCircle);
        pNewArc->setCenter(pc);
        pNewArc->setRadius(r);
        pNewArc->setCCW(ccw);
    }
    else
    {
        pNewArc->setStart(ptOnCircle);
        pNewArc->setEnd(pe);
        pNewArc->setCenter(pc);
        pNewArc->setRadius(r);
        pNewArc->setCCW(ccw);
    }

    int localR;
    MxPoint localPS = pNewArc->getStart();
    MxPoint localPE = pNewArc->getEnd();
    MxPoint midPt;
    GeoUtility::calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);

    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

MxArcPtr BusinessUtility::clonePartOfCircle(MxCirclePtr pCircle, MxPoint ptOnCircle1, MxPoint ptOnCircle2,
    PartialEleDir dir)
{
    auto pc = pCircle->getCenter();
    bool ccw = pCircle->getCCW();

    auto pNewArc = new ElementArc();

    pNewArc->setDirty(true);
    if (PD_MID_TO_MID_SAME_DIR == dir)
    {
        pNewArc->setStart(ptOnCircle1);
        pNewArc->setEnd(ptOnCircle2);
        pNewArc->setCCW(ccw);
    }
    else
    {
        pNewArc->setStart(ptOnCircle2);
        pNewArc->setEnd(ptOnCircle1);
        pNewArc->setCCW(!ccw);
    }

    pNewArc->setCenter(pc);
    pNewArc->setRadius(pCircle->getRadius());

    int localR;
    MxPoint localPS = pNewArc->getStart();
    MxPoint localPE = pNewArc->getEnd();
    MxPoint midPt;
    GeoUtility::calcArcMidPtAndR(localPS, localPE, pc, ccw, midPt, localR);

    pNewArc->setMiddle(midPt);

    freezeElement(pNewArc);

    return pNewArc;
}

ElePolyPtr BusinessUtility::clonePartOfPolyline(ElePolyPtr pPolyline, MxPoint ptOnPoly, int ptIndex, bool fromStart)
{
    auto pNewPoly = new ElementPolyline();

    int s = pPolyline->GetPtListCount();
    bool bClosed = GeoUtility::samePoint(pPolyline->GetPtListNode(0), pPolyline->GetPtListNode(s - 1));
    int end = bClosed ? s - 1 : s;

    if (fromStart)
    {
        for (int i = 0; i < end; i++)
        {
            if (i < ptIndex)
            {
                if (fromStart)
                {
                    pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
                }
            }
            else if (i == ptIndex)
            {
                if (fromStart)
                {
                    pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
                    pNewPoly->AddPoint(ptOnPoly);
                }
                else
                {
                    pNewPoly->AddPoint(ptOnPoly);
                }
            }
            else if (i > ptIndex)
            {
                if (!fromStart)
                {
                    pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
                }
            }
        }
    }
    else
    {
        for (int i = s - 1; i > 0; i--)
        {
            if (i > ptIndex || i == s - 1)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }

            if (i == ptIndex)
            {
                pNewPoly->AddPoint(ptOnPoly);
            }
        }
    }

    return pNewPoly;
}

ElePolyPtr BusinessUtility::clonePartOfPolyline(ElePolyPtr pPolyline, int ptId1, int ptId2)
{
    auto pNewPoly = new ElementPolyline();

    if (ptId1 < ptId2)
    {
        for (int i = ptId1; i <= ptId2; i++)
        {
            pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
        }
    }
    else
    {
        for (int i = ptId1; i >= ptId2; i--)
        {
            pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
        }
    }

    return pNewPoly;
}

ElePolyPtr BusinessUtility::clonePartOfOpenPolyline(ElePolyPtr pPolyline, int leftPtId, int rightPtId, MxPoint ptOnPoly,
    PartialEleDir dir)
{
    auto pNewPoly = new ElementPolyline();

    int s = pPolyline->GetPtListCount();
    //bool bClosed = GeoUtility::samePoint(pPolyline->GetPtListNode(0), pPolyline->GetPtListNode(s - 1));
    //int end = bClosed ? s - 1 : s;

    if (PD_MID_TO_START == dir)
    {
        pNewPoly->AddPoint(ptOnPoly);

        if (leftPtId < rightPtId)
        {
            for (int i = leftPtId; i >= 0; i--)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
        else
        {
            for (int i = leftPtId; i < s; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
    }
    else if (PD_MID_TO_END == dir)
    {
        pNewPoly->AddPoint(ptOnPoly);

        if (leftPtId < rightPtId)
        {
            for (int i = rightPtId; i < s; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
        else
        {
            for (int i = rightPtId; i >= 0; i--)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
    }
    else if (PD_START_TO_MID == dir)
    {
        if (leftPtId < rightPtId)
        {
            for (int i = 0; i <= leftPtId; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
        else
        {
            for (int i = s - 1; i >= leftPtId; i--)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }

        pNewPoly->AddPoint(ptOnPoly);
    }
    else if (PD_END_TO_MID == dir)
    {
        if (leftPtId < rightPtId)
        {
            for (int i = s - 1; i >= rightPtId; i--)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }
        else
        {
            for (int i = 0; i <= rightPtId; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }
        }

        pNewPoly->AddPoint(ptOnPoly);
    }

    return pNewPoly;
}

ElePolyPtr BusinessUtility::clonePartOfPolyline(ElePolyPtr pPolyline, int leftPtId1, int rightPtId1, MxPoint ptOnPoly1,
    int leftPtId2, int rightPtId2, MxPoint ptOnPoly2, bool walkToLeft)
{
    auto pNewPoly = new ElementPolyline();

    int s = pPolyline->GetPtListCount();
    bool bClosed = GeoUtility::samePoint(pPolyline->GetPtListNode(0), pPolyline->GetPtListNode(s - 1));

    bool bIncreasing = false;
    int start = -1;
    int end = -1;

    // same sub edge
    bool bSameSubEdge = false;
    if (leftPtId1 == leftPtId2 || rightPtId1 == rightPtId2)
    {
        bSameSubEdge = true;

        if (walkToLeft)
        {
            start = leftPtId1;
            end = rightPtId2;

            bIncreasing = leftPtId1 > rightPtId1 || (bClosed && leftPtId1 == 0);
        }
        else
        {
            start = rightPtId2;
            end = leftPtId1;

            bIncreasing = leftPtId1 < rightPtId1;
        }
    }
    else
    {
        if (walkToLeft)
        {
            start = leftPtId1;
            end = leftPtId2;

            bIncreasing = leftPtId1 > rightPtId1 || rightPtId1 == 0;
        }
        else
        {
            start = rightPtId1;
            end = rightPtId2;

            bIncreasing = rightPtId1 > leftPtId1 || leftPtId1 == 0;
        }
    }

    std::vector<int> ids;
    if (bClosed)
    {
        int i = start;
        while (true)
        {
            int realId = (i + s) % s;

            if (ids.size() > 0)
            {
                int lastId = ids.back();
                if ((lastId == 0 && realId == s - 1) || (lastId == s - 1 && realId == 0))
                {
                }
                else
                {
                    ids.push_back(realId);
                }
            }
            else
            {
                ids.push_back(realId);
            }

            if (bIncreasing)
            {
                i++;
            }
            else
            {
                i--;
            }

            if (realId == end)
            {
                break;
            }
        }
    }

    auto pts = pPolyline->GetPts();

    if (!bClosed)
    {
        // increasing
        if (leftPtId1 < leftPtId2)
        {
            pNewPoly->AddPoint(ptOnPoly1);

            int start = std::max(leftPtId1, rightPtId1);
            int end = std::min(leftPtId2, rightPtId2);

            for (int i = start; i <= end; i++)
            {
                pNewPoly->AddPoint(pts.at(i));
            }

            pNewPoly->AddPoint(ptOnPoly2);
        }
        // decreasing
        else
        {
            pNewPoly->AddPoint(ptOnPoly1);

            int start = std::min(leftPtId1, rightPtId1);
            int end = std::max(leftPtId2, rightPtId2);

            for (int i = start; i >= end; i--)
            {
                pNewPoly->AddPoint(pts.at(i));
            }

            pNewPoly->AddPoint(ptOnPoly2);
        }
    }
    else
    {
        MxPoint localPtOnPoly1 = ptOnPoly1;
        MxPoint localPtOnPoly2 = ptOnPoly2;

        if (bSameSubEdge)
        {
            auto nextCornerPt = pts.at(ids[0]);
            double d1 = GeoUtility::ptToPtDist(ptOnPoly1, nextCornerPt);
            double d2 = GeoUtility::ptToPtDist(ptOnPoly2, nextCornerPt);
            if (d1 > d2)
            {
                localPtOnPoly1 = ptOnPoly2;
                localPtOnPoly2 = ptOnPoly1;
            }
        }

        pNewPoly->AddPoint(localPtOnPoly1);
        for (auto id : ids)
        {
            pNewPoly->AddPoint(pts.at(id));
        }
        pNewPoly->AddPoint(localPtOnPoly2);
    }

    return pNewPoly;
}

ElePolyPtr BusinessUtility::clonePartOfPolyline(ElePolyPtr pPolyline, int ptId1, MxPoint ptOnPoly1, int ptId2,
    MxPoint ptOnPoly2, bool bOrigDir)
{
    int s = pPolyline->GetPtListCount();

    if (s == 2)
    {
        if (ptId1 == 0 && ptId2 == 0)
        {
            auto p0 = pPolyline->GetPtListNode(0);
            double d1 = GeoUtility::ptToPtDist(p0, ptOnPoly1);
            double d2 = GeoUtility::ptToPtDist(p0, ptOnPoly2);

            if (bOrigDir && d1 > d2)
            {
                return nullptr;
            }

            if (!bOrigDir && d1 < d2)
            {
                return nullptr;
            }
        }
    }
    else if (s > 2)
    {
        if (bOrigDir && ptId1 > ptId2)
        {
            return nullptr;
        }

        if (!bOrigDir && ptId1 < ptId2)
        {
            return nullptr;
        }
    }

    auto pNewPoly = new ElementPolyline();

    bool bClosed = GeoUtility::samePoint(pPolyline->GetPtListNode(0), pPolyline->GetPtListNode(s - 1));

    if (!bClosed || ptId1 < ptId2)
    {
        int startPtId;
        int endPtId;
        MxPoint ps;
        MxPoint pe;

        if (ptId1 < ptId2)
        {
            startPtId = ptId1;
            endPtId = ptId2;
            ps = ptOnPoly1;
            pe = ptOnPoly2;
        }
        else
        {
            startPtId = ptId2;
            endPtId = ptId1;
            ps = ptOnPoly2;
            pe = ptOnPoly1;
        }

        pNewPoly->AddPoint(ps);
        for (int i = startPtId + 1; i <= endPtId; i++)
        {
            pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
        }
        pNewPoly->AddPoint(pe);
    }
    // closed && ptId1 > ptId2
    else
    {
        if (ptId1 == ptId2)
        {
            pNewPoly->AddPoint(ptOnPoly1);
            pNewPoly->AddPoint(ptOnPoly2);
        }
        else
        {
            pNewPoly->AddPoint(ptOnPoly1);

            for (int i = ptId1 + 1; i <= s - 2; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }

            for (int i = 0; i <= ptId2; i++)
            {
                pNewPoly->AddPoint(pPolyline->GetPtListNode(i));
            }

            pNewPoly->AddPoint(ptOnPoly2);
        }
    }

    return pNewPoly;
}

std::optional<EleBasePtr> BusinessUtility::clonePartOfElement(EleBasePtr pElement, MxPoint ptOnEdge, int subId,
    PartialEleDir dir)
{
    auto type = pElement->getElementType();

    if (type == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pElement);
        if (pCircle)
        {
            MxArcPtr pNewArc = clonePartOfCircle(pCircle, ptOnEdge, dir);

            if (pNewArc)
            {
                return pNewArc;
            }
        }

        return std::nullopt;
    }

    if (type == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pElement);
        if (pArc)
        {
            MxArcPtr pNewArc = clonePartOfArc(pArc, ptOnEdge, dir);

            if (pNewArc)
            {
                return pNewArc;
            }
        }

        return std::nullopt;
    }

    if (type == ELEMENT_POLYLINE && subId >= 0)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pElement);
        if (!pPolyline)
        {
            return std::nullopt;
        }

        bool bOrigDir = (PD_START_TO_MID == dir);

        ElePolyPtr pNewPolyline = nullptr;

        if (bOrigDir)
        {
            auto fp = pPolyline->GetFirstPoint();
            pNewPolyline = clonePartOfPolyline(pPolyline, 0, fp, subId, ptOnEdge, bOrigDir);
        }
        else
        {
            auto lp = pPolyline->GetLastPoint();
            int s = pPolyline->GetPtListCount();
            pNewPolyline = clonePartOfPolyline(pPolyline, subId, ptOnEdge, s - 1, lp, bOrigDir);
        }

        if (pNewPolyline)
        {
            return pNewPolyline;
        }

        return std::nullopt;
    }

    if (type == ELEMENT_ELLIPSE && subId >= 0)
    {
        auto pEllipse = dynamic_cast<ElementEllipse*>(pElement);
        if (!pEllipse)
        {
            return std::nullopt;
        }

        auto arcs = pEllipse->getArcList();

        if (PD_START_TO_MID == dir)
        {
            auto pNewEllipse = new ElementEllipse();

            QList<ElementBase*> arcList;
            for (int i = 0; i < subId; i++)
            {
                arcList.append(arcs[i]->Clone());
            }

            auto pOrigLastEle = arcs.back();
            auto pOrigLastArc = dynamic_cast<ElementArc*>(pOrigLastEle);
            MxArcPtr pNewLastArc = clonePartOfArc(pOrigLastArc, ptOnEdge, dir);

            arcList.append(pNewLastArc);

            pNewEllipse->setArcList(arcList);
        }

        return std::nullopt;
    }

    return std::nullopt;
}

std::vector<EleBasePtr> BusinessUtility::clonePartOfCurve(Curve* pCurve, int ele1Id, int pt1Id, MxPoint pt1OnEle,
    int ele2Id, int pt2Id, MxPoint pt2OnEle)
{
    std::vector<EleBasePtr> results;

    if (!pCurve || GeoUtility::samePoint(pt1OnEle, pt2OnEle))
    {
        return results;
    }

    int nEle = pCurve->GetEleListCount();
    if (ele1Id < 0 || ele1Id >= nEle || ele2Id < 0 || ele2Id >= nEle)
    {
        return results;
    }

    auto eles = pCurve->GetEleList();

    bool bClosed = GeoUtility::isClosedCurve(pCurve);
    bool bInOrigDir = true;

    // check whether it is in the original direction
    if (!bClosed)
    {
        if (ele1Id < ele2Id || (ele1Id == ele2Id && pt1Id < pt2Id))
        {
            bInOrigDir = true;
        }
        else if (ele1Id > ele2Id || (ele1Id == ele2Id && pt1Id > pt2Id))
        {
            bInOrigDir = false;
        }

        if (ele1Id == ele2Id && pt1Id == pt2Id)
        {
            auto pEle = eles.at(ele1Id);

            if (pEle->getElementType() == ELEMENT_POLYLINE)
            {
                auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
                if (pPolyline)
                {
                    auto p0 = pPolyline->GetPtListNode(pt1Id);
                    double d1 = GeoUtility::ptToPtDist(p0, pt1OnEle);
                    double d2 = GeoUtility::ptToPtDist(p0, pt2OnEle);

                    bInOrigDir = d1 < d2;
                }
            }
            else if (pEle->getElementType() == ELEMENT_ARC)
            {
                auto pArc = dynamic_cast<ElementArc*>(pEle);
                if (pArc)
                {
                    bInOrigDir = isInOrigDir(pArc, pt1OnEle, pt2OnEle);
                }
            }
        }
    }
    // should be specified by user
    else
    {
        bInOrigDir = true;
    }

    // same ele
    if (ele1Id == ele2Id)
    {
        auto pEle = eles.at(ele1Id);

        //if (!bClosed)
        {
            EleBasePtr pClone = nullptr;

            // same polyline, in the original direction
            if (pEle->getElementType() == ELEMENT_POLYLINE)
            {
                auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
                if (!pPolyline)
                {
                    return results;
                }

                if (bInOrigDir)
                {
                    pClone = clonePartOfPolyline(pPolyline, pt1Id, pt1OnEle, pt2Id, pt2OnEle);
                }
                else
                {
                    pClone = clonePartOfPolyline(pPolyline, pt2Id, pt2OnEle, pt1Id, pt1OnEle);
                }
            }

            if (pEle->getElementType() == ELEMENT_ARC)
            {
                auto pArc = dynamic_cast<ElementArc*>(pEle);
                if (!pArc)
                {
                    return results;
                }

                pClone = clonePartOfArc(pArc, pt1OnEle, pt2OnEle, bInOrigDir);

                if (!pClone && nEle > 1)
                {
                    if (bInOrigDir)
                    {
                        auto pe = pArc->getEnd();
                        auto pClone1 = clonePartOfArc(pArc, pt1OnEle, pe, bInOrigDir);

                        if (pClone1)
                        {
                            results.push_back(pClone1);
                        }

                        for (int i = ele1Id + 1; i < nEle; i++)
                        {
                            auto pEle = eles.at(i);

                            auto pLocalClone = pEle->Clone();
                            results.push_back(pLocalClone);
                        }

                        for (int i = 0; i < ele1Id; i++)
                        {
                            auto pEle = eles.at(i);
                            auto pLocalClone = pEle->Clone();
                            results.push_back(pLocalClone);
                        }

                        auto ps = pArc->getStart();
                        auto pClone2 = clonePartOfArc(pArc, ps, pt2OnEle, bInOrigDir);

                        if (pClone2)
                        {
                            results.push_back(pClone2);
                        }
                    }
                }
            }

            if (pEle->getElementType() == ELEMENT_CIRCLE)
            {
                auto pCircle = dynamic_cast<ElementCircle*>(pEle);
                if (!pCircle)
                {
                    return results;
                }

                PartialEleDir partialEleDir = PD_MID_TO_MID_SAME_DIR;
                pClone = clonePartOfCircle(pCircle, pt1OnEle, pt2OnEle, partialEleDir);
            }

            if (pEle->getElementType() == ELEMENT_ELLIPSE && pt1Id >= 0 && pt2Id >= 0)
            {
                auto pEllipse = dynamic_cast<ElementEllipse*>(pEle);
                if (pEllipse)
                {
                    auto arcs = pEllipse->getArcList();
                    int nArc = arcs.size();
                    if (pt1Id < nArc && pt2Id < nArc)
                    {
                        if (pt1Id < pt2Id)
                        {
                            auto pEle1 = arcs[pt1Id];
                            auto pEle2 = arcs[pt2Id];

                            auto pArc1 = dynamic_cast<ElementArc*>(pEle1);
                            auto pArc2 = dynamic_cast<ElementArc*>(pEle2);

                            if (pArc1 && pArc2)
                            {
                                auto pe1 = pArc1->getEnd();
                                auto ps2 = pArc2->getStart();

                                auto pClone1 = clonePartOfArc(pArc1, pt1OnEle, pe1, bInOrigDir);
                                auto pClone2 = clonePartOfArc(pArc2, ps2, pt2OnEle, bInOrigDir);

                                if (pClone1 && pClone2)
                                {
                                    results.push_back(pClone1);

                                    for (int i = pt1Id + 1; i < pt2Id; i++)
                                    {
                                        auto pLocalEle = arcs[i];
                                        auto pLocalArc = dynamic_cast<ElementArc*>(pLocalEle);
                                        if (pLocalArc)
                                        {
                                            results.push_back(pLocalArc->Clone());
                                        }
                                    }

                                    results.push_back(pClone2);
                                }
                            }
                        }
                        else if (pt2Id < pt1Id)
                        {
                            auto pEle1 = arcs[pt1Id];
                            auto pEle2 = arcs[pt2Id];

                            auto pArc1 = dynamic_cast<ElementArc*>(pEle1);
                            auto pArc2 = dynamic_cast<ElementArc*>(pEle2);

                            if (pArc1 && pArc2)
                            {
                                auto pe1 = pArc1->getEnd();
                                auto ps2 = pArc2->getStart();

                                auto pClone1 = clonePartOfArc(pArc1, pt1OnEle, pe1, bInOrigDir);
                                auto pClone2 = clonePartOfArc(pArc2, ps2, pt2OnEle, bInOrigDir);

                                if (pClone1 && pClone2)
                                {
                                    results.push_back(pClone1);

                                    for (int i = pt1Id + 1; i < nArc; i++)
                                    {
                                        auto pLocalEle = arcs[i];
                                        auto pLocalArc = dynamic_cast<ElementArc*>(pLocalEle);
                                        if (pLocalArc)
                                        {
                                            results.push_back(pLocalArc->Clone());
                                        }
                                    }

                                    for (int i = 0; i < pt2Id; i++)
                                    {
                                        auto pLocalEle = arcs[i];
                                        auto pLocalArc = dynamic_cast<ElementArc*>(pLocalEle);
                                        if (pLocalArc)
                                        {
                                            results.push_back(pLocalArc->Clone());
                                        }
                                    }

                                    results.push_back(pClone2);
                                }
                            }
                        }
                    }
                }
            }

            if (pClone)
            {
                results.push_back(pClone);
            }

            return results;
        }
#if 0
    else
    {
        if (pEle->getElementType() == ELEMENT_POLYLINE)
        {
            ElePolyPtr pPolyline = dynamic_cast<ElePolyPtr>(pEle);
            if (!pPolyline)
            {
                return results;
            }

            if (bInOrigDir)
            {
                ElePolyPtr pClone = clonePartOfPolyline(pPolyline, pt1Id, pt1OnEle, pt2Id, pt2OnEle);
                results.push_back(pClone);

                return results;
            }
        }

        if (pEle->getElementType() == ELEMENT_CIRCLE)
        {
            EleCirClePtr pCircle = dynamic_cast<EleCirClePtr>(pEle);
            if (pCircle)
            {
                MxArcPtr pClone = BusinessUtility::clonePartOfCircle(pCircle, pt1OnEle, pt2OnEle);
                results.push_back(pClone);

                return results;
            }
        }
    }
#endif
    }

    // not closed, or closed && ele1Id < ele2Id (not cross original point)
    if (ele1Id < ele2Id)
    {
        if (bInOrigDir)
        {
            results = clonePartOfCurveInernal(pCurve, ele1Id, pt1Id, pt1OnEle, ele2Id, pt2Id, pt2OnEle);
        }
        else
        {
            // TODO: when user specify measure reversely
            results = clonePartOfCurveInernal(pCurve, ele1Id, pt1Id, pt1OnEle, ele2Id, pt2Id, pt2OnEle);
        }
    }

    // closed && ele1Id > ele1Id (cross original point)
    if (ele1Id > ele2Id)
    {
        auto pEle1 = eles.at(ele1Id);

        PartialEleDir dir = PD_MID_TO_END;
        std::optional<EleBasePtr> maybeEle1 = clonePartOfElement(pEle1, pt1OnEle, pt1Id, dir);
        if (!maybeEle1)
        {
            return {};
        }
        results.push_back(maybeEle1.value());

        std::vector<EleBasePtr> eles1 = clonePartOfCurve(pCurve, ele1Id + 1, nEle - 1);
        results.insert(results.end(), eles1.begin(), eles1.end());

        std::vector<EleBasePtr> eles2 = clonePartOfCurve(pCurve, 0, ele2Id - 1);
        results.insert(results.end(), eles2.begin(), eles2.end());

        auto pEle2 = eles.at(ele2Id);

        std::optional<EleBasePtr> maybeEle2 = clonePartOfElement(pEle2, pt2OnEle, pt2Id);
        if (!maybeEle2)
        {
            return {};
        }
        results.push_back(maybeEle2.value());
    }

    return results;
}

std::vector<EleBasePtr> BusinessUtility::clonePartOfCurve(Curve* pCurve, int ele1Id, int ele2Id)
{
    std::vector<EleBasePtr> results;

    if (!pCurve)
    {
        return results;
    }

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = ele1Id; i <= ele2Id; i++)
    {
        auto pEle = eles.at(i);

        auto pClone = pEle->Clone();
        results.push_back(pClone);
    }

    return results;
}

std::vector<ElementBase*> BusinessUtility::divideByNear(Curve* pCurve, int eleId, QList<CDraw*>& drawList)
{
    if (!pCurve)
    {
        return {};
    }

    auto rect = pCurve->CalcRect();

    auto eles = pCurve->GetEleList();
    std::set<ElementBase*> toIgnoreEles(eles.begin(), eles.end());

    auto pEle = eles.at(eleId);
    return divideByNear(pEle, toIgnoreEles, drawList);
}

std::vector<ElementBase*> BusinessUtility::divideByNear(ElementBase* pEle, std::set<ElementBase*>& toIgnoreEles,
    QList<CDraw*>& drawList)
{
    std::vector<ElementBase*> results;

    if (!pEle)
    {
        return {};
    }

    auto rect = pEle->CalcRect();
    std::set<ElementBase*> relatedEles = collectRelatedElements(rect, drawList);

    if (relatedEles.size() == 0)
    {
        return {};
    }

    for (auto pIgnore : toIgnoreEles)
    {
        relatedEles.erase(pIgnore);
    }

    auto eType = pEle->getElementType();

    // calc intersection points
    if (eType == ELEMENT_ARC || eType == ELEMENT_CIRCLE)
    {
        std::vector<MxPoint> allInterPts;
        bool ccw = false;
        MxPoint pc;
        MxPoint ps;
        MxPoint pe;
        int r = 0;

        if (eType == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pEle);
            if (!pArc)
            {
                return {};
            }

            ps = pArc->getStart();
            pe = pArc->getEnd();
            pc = pArc->getCenter();
            r = pArc->getRadius();
            ccw = pArc->getCCW();

            std::vector<PtAndAngle> ptAndAngleVec;

            // calc inter pt
            for (auto pCloseEle : relatedEles)
            {
                std::vector<MxPoint> interPts;
                std::vector<int> edgeIndex;

                EdgeRel rel = GeoUtility::calcArcEdgeRel(ps, pe, pc, r, ccw, pCloseEle, interPts, edgeIndex);
                if (interPts.size() > 0)
                {
                    allInterPts.insert(allInterPts.end(), interPts.begin(), interPts.end());
                }
            }
        }
        else
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pEle);
            if (!pCircle)
            {
                return {};
            }

            pc = pCircle->getCenter();
            r = pCircle->getRadius();
            ccw = pCircle->getCCW();

            for (auto pCloseEle : relatedEles)
            {
                std::vector<MxPoint> interPts;
                std::vector<int> edgeIndex;

                EdgeRel rel = GeoUtility::calcCircleEdgeRel(pc, r, ccw, pCloseEle, interPts, edgeIndex);

                if (interPts.size() > 0)
                {
                    allInterPts.insert(allInterPts.end(), interPts.begin(), interPts.end());
                }
            }

            if (allInterPts.size() > 0)
            {
                ps = pCircle->getStart();
                pe = ps;
            }
        }

        if (allInterPts.size() == 0)
        {
            return {};
        }

        MxPoint tmpStart = ps;
        if (eType == ELEMENT_CIRCLE)
        {
            tmpStart = allInterPts[0];
        }

        // sort
        std::vector<PtAndAngle> paVec;
        for (auto& pt : allInterPts)
        {
            PtAndAngle pa;
            pa.pt = pt;
            double angle = GeoUtility::calcAngleSigned(tmpStart, pc, pt, ccw);
            if (ccw && angle < 0)
            {
                angle += M_PI * 2;
            }
            else if (!ccw)
            {
                if (angle > 0)
                {
                    angle = abs(angle - M_PI * 2);
                }
                else if (angle < 0)
                {
                    angle = abs(angle);
                }
            }

            pa.angle = angle;

            paVec.push_back(pa);
        }
        std::sort(paVec.begin(), paVec.end(), [](PtAndAngle& pa1, PtAndAngle& pa2) { return pa1.angle < pa2.angle; });

        // first sub arc
        if (eType == ELEMENT_ARC && paVec.size() > 0)
        {
            auto localPs = paVec.front().pt;

            if (!GeoUtility::samePoint(localPs, ps))
            {
                auto pNewArc = new ElementArc();

                pNewArc->setCenter(pc);
                pNewArc->setRadius(r);
                pNewArc->setCCW(ccw);

                pNewArc->setStart(ps);
                pNewArc->setEnd(localPs);

                MxPoint pm;
                int localR = -1;
                GeoUtility::calcArcMidPtAndR(pNewArc->getStart(), pNewArc->getEnd(), pc, ccw, pm, localR);
                pNewArc->setMiddle(pm);

                freezeElement(pNewArc);

                results.push_back(pNewArc);
            }
        }

        // middle sub arcs
        for (int i = 1; i < paVec.size(); i++)
        {
            auto& pa = paVec[i];

            MxPoint localPs;
            MxPoint localPe;

            auto& lastPA = paVec[i - 1];
            localPs = lastPA.pt;
            localPe = pa.pt;

            if (GeoUtility::samePoint(localPs, localPe))
            {
                continue;
            }

            auto pNewArc = new ElementArc();

            pNewArc->setStart(localPs);
            pNewArc->setEnd(localPe);

            pNewArc->setCenter(pc);
            pNewArc->setRadius(r);
            pNewArc->setCCW(ccw);

            MxPoint pm;
            int localR = -1;
            GeoUtility::calcArcMidPtAndR(pNewArc->getStart(), pNewArc->getEnd(), pc, ccw, pm, localR);
            pNewArc->setMiddle(pm);

            freezeElement(pNewArc);

            results.push_back(pNewArc);
        }

        // last sub arc
        if (paVec.size() > 0)
        {
            auto localPs = paVec.back().pt;

            if (!GeoUtility::samePoint(localPs, pe))
            {
                auto pNewArc = new ElementArc();

                pNewArc->setCenter(pc);
                pNewArc->setRadius(r);
                pNewArc->setCCW(ccw);

                pNewArc->setStart(localPs);
                if (eType == ELEMENT_ARC)
                {
                    pNewArc->setEnd(pe);
                }
                else
                {
                    pNewArc->setEnd(tmpStart);
                }

                MxPoint pm;
                int localR = -1;
                GeoUtility::calcArcMidPtAndR(pNewArc->getStart(), pNewArc->getEnd(), pc, ccw, pm, localR);
                pNewArc->setMiddle(pm);

                freezeElement(pNewArc);

                results.push_back(pNewArc);
            }
        }

        int a = 1;
    }
    else if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return {};
        }

        std::vector<MxPoint> interPts1;
        std::vector<int> ids1;

        // 1. to other elements
        auto pts = pPolyline->GetPts();
        int c = pts.size();

        for (int i = 0; i < c - 1; i++)
        {
            auto p1 = pts.at(i);
            auto p2 = pts.at(i + 1);

            for (auto pNearEle : relatedEles)
            {
                std::vector<MxPoint> interPts;
                std::vector<int> edgeIndex;
                bool sweepFromLeft;
                EdgeRel rel = GeoUtility::calcSegEdgeRel(p1, p2, pNearEle, interPts, edgeIndex, sweepFromLeft);

                if (interPts.size() > 0)
                {
                    std::vector<PtAndDist> ptAndDistVec;

                    for (auto& p : interPts)
                    {
                        PtAndDist pd;

                        double dist = GeoUtility::ptToPtDist(p, p1);
                        pd.dist = dist;
                        pd.pt = p;
                        pd.ptId = i;

                        ptAndDistVec.push_back(pd);
                    }

                    // sort
                    sort(ptAndDistVec.begin(), ptAndDistVec.end(), [](PtAndDist& pd1, PtAndDist& pd2)
                        {
                            return pd1.dist < pd2.dist;
                        });

                    for (auto& pd : ptAndDistVec)
                    {
                        interPts1.push_back(pd.pt);
                        ids1.push_back(pd.ptId);
                    }
                }
            }
        }

        // 2. to itself
        std::vector<MxPoint> interPts2;
        std::vector<int> ids2;
        EdgeRel rel = GeoUtility::calcPolylineItSelfRel(pPolyline, interPts2, ids2);

        int idMin = -1;
        int idMax = -1;
        if (ids1.size() == 0 && ids2.size() == 0)
        {
            return {};
        }

        if (ids1.size() > 0 && ids2.size() > 0)
        {
            int idMin1 = ids1[0];
            int idMax1 = ids1.back();

            int idMin2 = ids2[0];
            int idMax2 = ids2.back();

            idMin = std::min(idMin1, idMin2);
            idMax = std::max(idMax1, idMax2);
        }
        else if (ids1.size() > 0 && ids2.size() == 0)
        {
            idMin = ids1[0];
            idMax = ids1.back();
        }
        else if (ids2.size() > 0 && ids1.size() == 0)
        {
            idMin = ids2[0];
            idMax = ids2.back();
        }

        std::vector<MxPoint> allInterPts;
        std::vector<int> allPtIds;

        for (int i = idMin; i <= idMax; i++)
        {
            int index1 = -1;
            for (int m = 0; m < ids1.size(); m++)
            {
                if (ids1[m] == i)
                {
                    index1 = m;
                    break;
                }
            }

            int index2 = -1;
            for (int n = 0; n < ids2.size(); n++)
            {
                if (ids2[n] == i)
                {
                    index2 = n;
                    break;
                }
            }

            if (index1 < 0 && index2 < 0)
            {
                continue;
            }

            std::vector<MxPoint> fromOneOrigPtInterPts;

            if (index1 >= 0)
            {
                //allPtIds.push_back(ids1[index1]);
                for (int m = 0; m < ids1.size(); m++)
                {
                    if (ids1[m] == i)
                    {
                        fromOneOrigPtInterPts.push_back(interPts1[m]);
                    }
                }
            }

            if (index2 >= 0)
            {
                //allPtIds.push_back(ids2[index2]);
                for (int m = 0; m < ids2.size(); m++)
                {
                    if (ids2[m] == i)
                    {
                        fromOneOrigPtInterPts.push_back(interPts2[m]);
                    }
                }
            }

            auto origPt = pPolyline->GetPtListNode(i);
            sort(fromOneOrigPtInterPts.begin(), fromOneOrigPtInterPts.end(),
                [&](MxPoint& p1, const MxPoint& p2)
                {
                    double d1 = GeoUtility::ptToPtDist(origPt, p1);
                    double d2 = GeoUtility::ptToPtDist(origPt, p2);
                    return d1 < d2;
                });

            for (auto& pt : fromOneOrigPtInterPts)
            {
                allPtIds.push_back(i);
                allInterPts.push_back(pt);
            }
        }

        // split
        std::vector<ElePolyPtr> subPolys = splitPolyline(pPolyline, allInterPts, allPtIds);
        for (auto poly : subPolys)
        {
            results.push_back(poly);
        }

        int a = 1;
    }

    return results;
}

std::vector<ElementBase*> BusinessUtility::divideByElement(ElementBase* pEle, std::vector<ElementBase*>& eleList)
{
    std::vector<ElementBase*> results;

    return results;
}

std::vector<ElePolyPtr> BusinessUtility::divideBySelf(ElePolyPtr pPolyline)
{
    std::vector<ElePolyPtr> results;

    if (!pPolyline)
    {
        return results;
    }

    // pt id ~ inter pts
    std::map<int, std::vector<MxPoint>> interMap;

    int tol = g_tol_2;
    auto pts = pPolyline->GetPts();
    int nPt = pts.size();

    for (int i = 0; i < nPt - 1; i++)
    {
        auto p11 = pts.at(i);
        auto p12 = pts.at(i + 1);

        for (int j = i + 2; j < nPt - 1; j++)
        {
            auto p21 = pts.at(j);

            if (GeoUtility::samePoint(p12, p21, tol))
            {
                continue;
            }

            auto p22 = pts.at(j + 1);

            MxPoint interPt;
            EdgeRel rel = GeoUtility::calcSegsRel(p11, p12, p21, p22, interPt);
            if (rel == EdgeRel::EDGE_REL_DISJOINT)
            {
                continue;
            }

            interMap[i].push_back(interPt);
            interMap[j].push_back(interPt);
        }
    }

    return results;
}

std::optional<MxPoint> BusinessUtility::extendToNear(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle,
    CRectEx bigRect, QList<CDraw*>& drawList, bool extendFirstHalf)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    auto pEle = pCurve->GetEleListNode(eleId);

    std::set<ElementBase*> toIgnoreEles{ };

    // extend
    return extendToNear(pEle, bigRect, drawList, toIgnoreEles, extendFirstHalf);
}

std::optional<MxPoint> BusinessUtility::extendToNear(ElementBase* pEle, CRectEx bigRect, QList<CDraw*>& drawList,
    std::set<ElementBase*>& toIgnoreEles, bool extendFirstHalf)
{
    if (!pEle)
    {
        return std::nullopt;
    }

    auto eType = pEle->getElementType();

    if (eType == ELEMENT_CIRCLE)
    {
        return std::nullopt;
    }

    CRectEx rect;
    if (eType == ELEMENT_POLYLINE)
    {
        rect = pEle->CalcRect();
    }
    else if (eType == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pEle);
        if (pCircle)
        {
            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();
            int pcx = pc.x();
            int pcy = pc.y();

            rect.Xmin = pcx - r;
            rect.Ymin = pcy - r;
            rect.Xmax = pcx + r;
            rect.Ymax = pcy + r;
        }
    }
    else if (eType == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pEle);
        if (pArc)
        {
            auto pc = pArc->getCenter();
            int r = pArc->getRadius();
            int pcx = pc.x();
            int pcy = pc.y();

            rect.Xmin = pcx - r;
            rect.Ymin = pcy - r;
            rect.Xmax = pcx + r;
            rect.Ymax = pcy + r;
        }
    }

    std::set<ElementBase*> relatedEles;

    // calc intersection points
    if (eType == ELEMENT_ARC)
    {
        relatedEles = collectRelatedElements(rect, drawList);

        if (relatedEles.size() == 0)
        {
            return std::nullopt;
        }

        for (auto pIgnore : toIgnoreEles)
        {
            relatedEles.erase(pIgnore);
        }

        std::vector<MxPoint> allInterPts;

        auto pArc = dynamic_cast<ElementArc*>(pEle);
        if (!pArc)
        {
            return std::nullopt;
        }

        MxPoint ps = pArc->getStart();
        MxPoint pe = pArc->getEnd();
        MxPoint pc = pArc->getCenter();
        double r = pArc->getRadius();
        bool ccw = pArc->getCCW();

        // calc inter pt
        for (auto pEle : relatedEles)
        {
            std::vector<MxPoint> interPts;
            std::vector<int> edgeIndex;

            MxPoint localPS = pe;
            MxPoint localPE = ps;
            EdgeRel rel = GeoUtility::calcArcEdgeRel(localPS, localPE, pc, r, ccw, pEle, interPts, edgeIndex);
            if (interPts.size() > 0)
            {
                allInterPts.insert(allInterPts.end(), interPts.begin(), interPts.end());
            }
        }

        if (allInterPts.size() > 0)
        {
            MxPoint ps = pArc->getStart();
            MxPoint pe = pArc->getEnd();
            MxPoint pc = pArc->getCenter();
            double r = pArc->getRadius();
            bool ccw = pArc->getCCW();

            MxPoint nearestPt = findNearestPoint(ps, pe, pc, r, ccw, allInterPts, extendFirstHalf);

            if (extendFirstHalf)
            {
                if (GeoUtility::samePoint(ps, nearestPt))
                {
                    return std::nullopt;
                }
            }
            else
            {
                if (GeoUtility::samePoint(pe, nearestPt))
                {
                    return std::nullopt;
                }
            }

            return nearestPt;
        }
    }
    else if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return std::nullopt;
        }

        std::optional<std::pair<MxPoint, MxPoint>> maybePair = getPolyTerminalSeg(pPolyline, extendFirstHalf);
        if (!maybePair)
        {
            return std::nullopt;
        }

        auto [p1, p2] = maybePair.value();

        int bigWidth = bigRect.Width();
        int bigHeight = bigRect.Height();
        int minX = std::min(p1.x(), p2.x());
        int maxX = std::max(p1.x(), p2.x());
        int minY = std::min(p1.y(), p2.y());
        int maxY = std::max(p1.y(), p2.y());
        CRectEx segRect(minX, minY, maxX, maxY);
        int width = segRect.Width();
        int height = segRect.Height();
        double ratio = height * 1.0 / width;

        if (bigWidth <= width)
        {
            return std::nullopt;
        }

        int tol = g_tol_10;
        if (width < tol && height < tol)
        {
            return std::nullopt;
        }

        int times = 1;
        bool bMovedByX = width > height;
        if (bMovedByX)
        {
            times = bigWidth / width + 1;
        }
        else
        {
            times = bigHeight / height + 1;
        }

        std::vector<MxPoint> allInterPts;
        CRectEx tmpRect;
        MxPoint dir{ p2.x() - p1.x(), p2.y() - p1.y() };

        for (int i = 0; i < times; i++)
        {
            int movedDist = bMovedByX ? width * (i + 1) : height * (i + 1);
            auto movedRect = moveRect(rect, dir, movedDist, bMovedByX);
            if (!movedRect.IntersectRect(bigRect, tmpRect))
            {
                break;
            }

            relatedEles = collectRelatedElements(movedRect, drawList);
            if (relatedEles.size() == 0)
            {
                continue;
            }

            for (auto pIgnore : toIgnoreEles)
            {
                relatedEles.erase(pIgnore);
            }

            auto [newP1, newP2] = movePoints(p1, p2, dir, movedDist, bMovedByX);

            // calc inter pt
            for (auto pEle : relatedEles)
            {
                std::vector<MxPoint> interPts;
                std::vector<int> edgeIndex;
                bool sweepFromLeft;
                EdgeRel rel = GeoUtility::calcSegEdgeRel(newP1, newP2, pEle, interPts, edgeIndex, sweepFromLeft);
                if (interPts.size() > 0)
                {
                    allInterPts.insert(allInterPts.end(), interPts.begin(), interPts.end());
                }
            }
        }

        if (allInterPts.size() > 0)
        {
            MxPoint nearestPt = findNearestPoint(p1, p2, allInterPts, extendFirstHalf);

            if (extendFirstHalf)
            {
                auto ps = pPolyline->GetFirstPoint();

                if (GeoUtility::samePoint(ps, nearestPt))
                {
                    return std::nullopt;
                }
            }
            else
            {
                auto pe = pPolyline->GetLastPoint();
                if (GeoUtility::samePoint(pe, nearestPt))
                {
                    return std::nullopt;
                }
            }

            return nearestPt;
        }
    }

    return std::nullopt;
}

void BusinessUtility::extCurveTerminal(Curve* pCurve, MxPoint newPt, bool extendStart)
{
    if (!pCurve)
    {
        return;
    }

    int nEle = pCurve->GetEleListCount();

    int eleId = extendStart ? 0 : nEle - 1;
    ElementBase* pEle = pCurve->GetEleListNode(eleId);

    auto eType = pEle->getElementType();

    if (eType == ELEMENT_CIRCLE)
    {
        return;
    }

    if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (pPolyline)
        {
            if (extendStart)
            {
                pPolyline->SetFirstPoint(newPt);
            }
            else
            {
                pPolyline->SetLastPoint(newPt);
            }
        }
    }
    else if (eType == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pEle);
        if (pArc)
        {
            pArc->setDirty(true);
            if (extendStart)
            {
                pArc->setStart(newPt);
            }
            else
            {
                pArc->setEnd(newPt);
            }
            freezeElement(pArc);
        }
    }

    pEle->resetRect();
    pEle->CalcRect();
}

ElementBase* BusinessUtility::makeExtendedPartAtTerminal(Curve* pCurve, MxPoint newPt, bool extendStart)
{
    if (!pCurve)
    {
        return nullptr;
    }

    int nEle = pCurve->GetEleListCount();

    int eleId = extendStart ? 0 : nEle - 1;
    if (eleId >= nEle)
    {
        return nullptr;
    }

    ElementBase* pEle = pCurve->GetEleListNode(eleId);

    auto eType = pEle->getElementType();

    if (eType == ELEMENT_CIRCLE)
    {
        return nullptr;
    }

    int nLayer = pCurve->GetEleListNode(0)->getLayer();

    if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (pPolyline)
        {
            auto pNewPolyline = new ElementPolyline();

            if (extendStart)
            {
                pNewPolyline->AddPoint(pPolyline->GetPtListNode(0));
                pNewPolyline->AddPoint(newPt);
            }
            else
            {
                pNewPolyline->AddPoint(pPolyline->GetLastPoint());
                pNewPolyline->AddPoint(newPt);
            }

            pNewPolyline->setLayer(nLayer);

            return pNewPolyline;
        }
    }
    else if (eType == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pEle);
        if (pArc)
        {
            auto pNewArc = pArc->Clone();

            pArc->setDirty(true);
            if (extendStart)
            {
                pNewArc->setStart(pArc->getStart());
                pNewArc->setEnd(newPt);
                pNewArc->setCCW(!pArc->getCCW());
            }
            else
            {
                pNewArc->setStart(pArc->getEnd());
                pNewArc->setEnd(newPt);
            }

            auto pc = pNewArc->getCenter();
            auto ps = pNewArc->getStart();
            auto pe = pNewArc->getEnd();
            bool ccw = pNewArc->getCCW();

            int localR;
            MxPoint pm;
            GeoUtility::calcArcMidPtAndR(ps, pe, pc, ccw, pm, localR);
            pNewArc->setMiddle(pm);

            freezeElement(pNewArc);

            return pNewArc;
        }
    }

    return nullptr;
}

bool BusinessUtility::isInOrigDir(ElementArc* pArc, MxPoint pt1OnEle, MxPoint pt2OnEle)
{
    if (!pArc)
    {
        return false;
    }

    auto pc = pArc->getCenter();
    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    bool ccw = pArc->getCCW();

    double angle = GeoUtility::calcAngleSigned(ps, pc, pe, ccw);
    double rotateAngle = GeoUtility::calcAngleSigned(pt1OnEle, pc, pt2OnEle, ccw);

    if (abs(rotateAngle) > abs(angle))
    {
        return false;
    }

    return angle * rotateAngle > 0;
}

bool BusinessUtility::isInFirstHalf(ElementArc* pArc, MxPoint pt)
{
    if (!pArc)
    {
        return false;
    }

    auto pc = pArc->getCenter();
    auto pm = pArc->getMiddle();
    bool ccw = pArc->getCCW();

    double rotateAngle1 = GeoUtility::calcAngleSigned(pt, pc, pm, ccw);
    double rotateAngle2 = GeoUtility::calcAngleSigned(pt, pc, pm, !ccw);

    double posRotAng1 = abs(rotateAngle1);
    double posRotAng2 = abs(rotateAngle2);
    return posRotAng1 < posRotAng2;
}

int BusinessUtility::isNearCurveTerminal(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle)
{
    if (!pCurve)
    {
        return -1;
    }

    if (GeoUtility::isClosedCurve(pCurve))
    {
        return -1;
    }

    auto pEle = pCurve->GetEleListNode(eleId);
    int nEle = pCurve->GetEleListCount();
    if (nEle == 0)
    {
        return -1;
    }

    if (eleId != 0 && eleId != nEle - 1)
    {
        return -1;
    }

    auto eType = pEle->getElementType();

    if (eType == ELEMENT_CIRCLE)
    {
        return -1;
    }

    if (eType == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        if (!pPolyline)
        {
            return -1;
        }
        int nPt = pPolyline->GetPtListCount();

        if (nEle == 1)
        {
            // on first or last seg
            if (ptId != 0 && ptId != nPt - 2)
            {
                return -1;
            }

            if (nPt > 2)
            {
                auto p11 = pPolyline->GetPtListNode(0);
                auto p12 = pPolyline->GetPtListNode(1);
                bool on1 = GeoUtility::isPtOnSeg(ptOnEle, p11, p12);
                if (on1)
                {
                    return 0;
                }

                auto p21 = pPolyline->GetPtListNode(nPt - 2);
                auto p22 = pPolyline->GetPtListNode(nPt - 1);
                bool on2 = GeoUtility::isPtOnSeg(ptOnEle, p21, p22);
                if (on2)
                {
                    return 1;
                }
            }
            else if (nPt == 2)
            {
                auto p1 = pPolyline->GetPtListNode(0);
                auto p2 = pPolyline->GetPtListNode(1);
                double d1 = GeoUtility::ptToPtDist(ptOnEle, p1);
                double d2 = GeoUtility::ptToPtDist(ptOnEle, p2);
                if (d1 < d2)
                {
                    return 0;
                }
                return 1;
            }

            return -1;
        }

        if ((eleId == 0 && ptId != 0) || (eleId > 0 && ptId != nPt - 2))
        {
            return -1;
        }

        if (eleId == 0 && ptId == 0)
        {
            return 0;
        }

        if (eleId > 0 && ptId == nPt - 2)
        {
            return 1;
        }
    }

    if (eType == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pEle);
        if (!pArc)
        {
            return -1;
        }

        bool bInFirstHalf = isInFirstHalf(pArc, ptOnEle);
        if (nEle > 1)
        {
            if ((eleId == 0 && !bInFirstHalf) || (eleId > 0 && bInFirstHalf))
            {
                return -1;
            }

            if (eleId == 0 && bInFirstHalf)
            {
                return 0;
            }

            if (eleId > 0 && !bInFirstHalf)
            {
                return 1;
            }
        }
        // nEle == 1
        else
        {
            if (eleId == 0 && bInFirstHalf)
            {
                return 0;
            }

            if (eleId == 0 && !bInFirstHalf)
            {
                return 1;
            }
        }
    }

    return -1;
}

std::set<ElementBase*> BusinessUtility::collectRelatedElements(CRectEx rect, std::vector<CDraw*>& drawings)
{
    std::set<CDraw*> relatedDrawings;

    for (auto pDraw : drawings)
    {
        auto rect2 = pDraw->CalcRect();

        CRectEx tmpRect;
        if (!rect2.IntersectRect(rect, tmpRect))
        {
            continue;
        }

        relatedDrawings.insert(pDraw);
    }

    std::set<ElementBase*> relatedEles;
    for (auto pDraw : relatedDrawings)
    {
        DCurves curves = GeoUtility::explode(pDraw);

        for (auto pNearCurve : curves)
        {
            std::set<ElementBase*> localRelatedEles = collectRelatedElements(rect, pNearCurve);

            std::set_union(relatedEles.begin(), relatedEles.end(),
                localRelatedEles.begin(), localRelatedEles.end(),
                std::inserter(relatedEles, relatedEles.begin()));
        }
    }

    return relatedEles;
}

std::set<ElementBase*> BusinessUtility::collectRelatedElements(CRectEx rect, QList<CDraw*>& drawings)
{
    std::vector<CDraw*> relatedDrawings;

    for (auto pDraw : drawings)
    {
        auto rect2 = pDraw->CalcRect();

        CRectEx tmpRect;
        if (!rect2.IntersectRect(rect, tmpRect))
        {
            continue;
        }

        relatedDrawings.push_back(pDraw);
    }

    std::set<ElementBase*> relatedEles;
    for (auto pDraw : relatedDrawings)
    {
        DCurves curves = GeoUtility::explode(pDraw);

        for (auto pNearCurve : curves)
        {
            std::set<ElementBase*> localRelatedEles = collectRelatedElements(rect, pNearCurve);

            std::set_union(relatedEles.begin(), relatedEles.end(),
                localRelatedEles.begin(), localRelatedEles.end(),
                std::inserter(relatedEles, relatedEles.begin()));
        }
    }

    return relatedEles;
}

std::set<ElementBase*> BusinessUtility::collectRelatedElements(CRectEx rect, Curve* pCurve)
{
    std::set<ElementBase*> relatedEles;

    if (!pCurve)
    {
        return {};
    }

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);
        auto rect2 = pEle->CalcRect();

        CRectEx tmpRect;
        if (!rect2.IntersectRect(rect, tmpRect))
        {
            continue;
        }

        relatedEles.insert(pEle);
    }

    return relatedEles;
}

CRectEx BusinessUtility::moveRect(CRectEx rect, MxPoint dir, int moveDist, bool bMovedByX)
{
    CRectEx movedRect;

    auto [deltaX, deltaY] = getMovedXY(dir, moveDist, bMovedByX);

    movedRect.Xmax = rect.Xmax + deltaX;
    movedRect.Xmin = rect.Xmin + deltaX;
    movedRect.Ymax = rect.Ymax + deltaY;
    movedRect.Ymin = rect.Ymin + deltaY;

    return movedRect;
}

std::pair<MxPoint, MxPoint> BusinessUtility::movePoints(MxPoint p1, MxPoint p2, MxPoint dir, int moveDist,
    bool bMovedByX)
{
    auto [deltaX, deltaY] = getMovedXY(dir, moveDist, bMovedByX);

    MxPoint newP1{ p1.x() + deltaX, p1.y() + deltaY };
    MxPoint newP2{ p2.x() + deltaX, p2.y() + deltaY };

    return std::make_pair(newP1, newP2);
}

std::optional<std::pair<MxPoint, MxPoint>> BusinessUtility::getPolyTerminalSeg(ElePolyPtr pPolyline, bool atBegining)
{
    if (!pPolyline)
    {
        return {};
    }

    int nPt = pPolyline->GetPtListCount();
    if (nPt < 2)
    {
        return std::nullopt;
    }

    if (atBegining)
    {
        auto p1 = pPolyline->GetPtListNode(1);
        auto p2 = pPolyline->GetPtListNode(0);
        return std::make_pair(p1, p2);
    }

    auto p1 = pPolyline->GetPtListNode(nPt - 2);
    auto p2 = pPolyline->GetPtListNode(nPt - 1);

    return std::make_pair(p1, p2);
}

CRectEx BusinessUtility::calcRect(std::vector<CDraw*>& shapes)
{
    CRectEx rect;
    if (shapes.size() == 0)
    {
        return rect;
    }

    rect = shapes[0]->CalcRect();
    for (int i = 1; i < shapes.size(); i++)
    {
        auto rectLocal = shapes[i]->CalcRect();
        rect.AddRect(rectLocal);
    }

    return rect;
}

CRectEx BusinessUtility::calcRect(std::vector<Curve*>& shapes)
{
    CRectEx rect;
    if (shapes.size() == 0)
    {
        return rect;
    }

    rect = shapes[0]->CalcRect();
    for (int i = 1; i < shapes.size(); i++)
    {
        auto rectLocal = shapes[i]->CalcRect();
        rect.AddRect(rectLocal);
    }

    return rect;
}

CRectEx BusinessUtility::calcRect(QList<CDraw*>& shapes)
{
    CRectEx rect;
    if (shapes.size() == 0)
    {
        return rect;
    }

    rect = shapes[0]->CalcRect();
    for (int i = 1; i < shapes.size(); i++)
    {
        auto rectLocal = shapes[i]->CalcRect();
        rect.AddRect(rectLocal);
    }

    return rect;
}

CRectEx BusinessUtility::calcRect(std::vector<CPiece*>& pieces)
{
    CRectEx rect;
    if (pieces.size() == 0)
    {
        return rect;
    }

    rect = pieces[0]->CalcRect();
    for (int i = 1; i < pieces.size(); i++)
    {
        auto rectLocal = pieces[i]->CalcRect();
        rect.AddRect(rectLocal);
    }

    return rect;
}

CRectEx BusinessUtility::calcRect(std::vector<ElementBase*>& edges)
{
    CRectEx rect;
    if (edges.size() == 0)
    {
        return rect;
    }

    rect = edges[0]->CalcRect();
    for (int i = 1; i < edges.size(); i++)
    {
        auto rectLocal = edges[i]->CalcRect();
        rect.AddRect(rectLocal);
    }

    return rect;
}

MxPoint BusinessUtility::findNearestPoint(MxPoint ps, MxPoint pe, std::vector<MxPoint>& pts, bool checkStartPt)
{
    MxPoint checkPt = checkStartPt ? ps : pe;
    return findNearestPoint(checkPt, pts);
}

MxPoint BusinessUtility::findNearestPoint(MxPoint pt, std::vector<MxPoint>& pts)
{
    MxPoint nearestPt;
    int s = static_cast<int>(pts.size());
    if (s == 0)
    {
        return nearestPt;
    }

    double minDist = GeoUtility::ptToPtDist(pt, pts[0]);
    nearestPt = pts[0];

    for (int i = 1; i < s; i++)
    {
        auto& point = pts[i];
        double dist = GeoUtility::ptToPtDist(pt, point);
        if (dist < minDist)
        {
            minDist = dist;
            nearestPt = point;
        }
    }

    return nearestPt;
}

MxPoint BusinessUtility::findNearestPoint(MxPoint ps, MxPoint pe, MxPoint pc, int r, bool ccw,
    std::vector<MxPoint>& pts, bool checkStartPt)
{
    //double angle = GeoUtility::calcAngleSigned(ps, pc, pe, ccw);
    MxPoint checkPt = checkStartPt ? ps : pe;
    MxPoint nearestPt;
    bool extendByCCW = checkStartPt ? !ccw : ccw;

    double minAngle = 4 * M_PI;

    if (pts.size() == 2)
    {
        MxPoint p1 = pts[0];
        MxPoint p2 = pts[1];

        nearestPt = GeoUtility::getNearPtOnArc(ps, pe, pc, ccw, r, checkPt, p1, p2, checkStartPt, extendByCCW);
    }
    else
    {
        for (int i = 0; i < pts.size(); i++)
        {
            auto ptOnEle = pts[i];
            double rotateAngle = GeoUtility::calcAngleSigned(checkPt, pc, ptOnEle, extendByCCW);

            double ang = abs(rotateAngle);

            if (ang < minAngle)
            {
                minAngle = ang;
                nearestPt = pts[i];
            }
        }
    }

    return nearestPt;
}

std::vector<ElePolyPtr> BusinessUtility::splitPolyline(ElePolyPtr pPolyline, std::vector<MxPoint>& pts,
    std::vector<int>& ptIds)
{
    if (!pPolyline)
    {
        return {};
    }

    std::vector<ElePolyPtr> results;
    auto localPts = pPolyline->GetPts();
    int nPt = localPts.size();

    for (int i = 0; i < ptIds.size(); i++)
    {
        int startPtId = ptIds[i];
        if (i > 0)
        {
            startPtId = ptIds[i - 1];
        }
        int endPtId = ptIds[i];

        QVector<MxPoint> pointList;
        if (i == 0)
        {
            for (int j = 0; j <= startPtId; j++)
            {
                auto pt = localPts.at(j);
                pointList.push_back(pt);
            }

            pointList.push_back(pts[i]);
        }
        else
        {
            if (endPtId == startPtId)
            {
                pointList.push_back(pts[i - 1]);
                pointList.push_back(pts[i]);
            }
            else if (endPtId > startPtId)
            {
                pointList.push_back(pts[i - 1]);

                for (int j = startPtId + 1; j <= endPtId; j++)
                {
                    auto pt = localPts.at(j);
                    pointList.push_back(pt);
                }

                pointList.push_back(pts[i]);
            }
        }

        bool bValid = true;
        if (pointList.size() == 2)
        {
            auto p1 = pointList[0];
            auto p2 = pointList[1];
            if (GeoUtility::samePoint(p1, p2))
            {
                bValid = false;
            }
        }

        if (bValid)
        {
            auto pNewPoly = new ElementPolyline();
            pNewPoly->SetPtList(pointList);

            results.push_back(pNewPoly);
        }
    }

    if (ptIds.size() > 0)
    {
        int lastSplitPtId = ptIds.back();

        QVector<MxPoint> pointList{ pts.back() };

        for (int j = lastSplitPtId + 1; j < nPt; j++)
        {
            auto pt = localPts.at(j);
            pointList.push_back(pt);
        }

        bool bValid = true;
        if (pointList.size() == 2)
        {
            auto p1 = pointList[0];
            auto p2 = pointList[1];
            if (GeoUtility::samePoint(p1, p2))
            {
                bValid = false;
            }
        }

        if (bValid)
        {
            auto pNewPoly = new ElementPolyline();
            pNewPoly->SetPtList(pointList);

            results.push_back(pNewPoly);
        }
    }

    return results;
}

std::vector<ElePolyPtr> BusinessUtility::splitPolyline(ElePolyPtr pPolyline, std::vector<int>& ptIds)
{
    if (!pPolyline)
    {
        return {};
    }

    std::vector<ElePolyPtr> results;
    if (ptIds.size() == 0)
    {
        return results;
    }

    auto localPts = pPolyline->GetPts();
    int nPt = localPts.size();

    for (int i = 0; i < ptIds.size(); i++)
    {
        int startPtId = 0;
        if (i > 0)
        {
            startPtId = ptIds[i - 1];
        }
        int endPtId = ptIds[i];
        if (endPtId == 0)
        {
            continue;
        }

        QVector<MxPoint> pointList;

        for (int j = startPtId; j <= endPtId; j++)
        {
            auto pt = localPts.at(j);
            pointList.push_back(pt);
        }

        if (pointList.size() == 2)
        {
            auto p1 = pointList[0];
            auto p2 = pointList[1];
            if (GeoUtility::samePoint(p1, p2))
            {
                continue;
            }
        }

        auto pNewPoly = new ElementPolyline();
        pNewPoly->SetPtList(pointList);

        results.push_back(pNewPoly);
    }

    if (ptIds.size() > 0)
    {
        int lastSplitPtId = ptIds.back();
        auto lastSplitPt = localPts.at(lastSplitPtId);

        QVector<MxPoint> pointList{ lastSplitPt };

        for (int j = lastSplitPtId + 1; j < nPt; j++)
        {
            auto pt = localPts.at(j);
            pointList.push_back(pt);
        }

        bool bValid = true;
        if (pointList.size() == 2)
        {
            auto p1 = pointList[0];
            auto p2 = pointList[1];
            if (GeoUtility::samePoint(p1, p2))
            {
                bValid = false;
            }
        }

        if (bValid)
        {
            auto pNewPoly = new ElementPolyline();
            pNewPoly->SetPtList(pointList);

            results.push_back(pNewPoly);
        }
    }

    return results;
}

std::vector<int> BusinessUtility::checkCoolAnglesInPolyline(ElePolyPtr pPolyline, double maxAngle)
{
    if (!pPolyline)
    {
        return {};
    }

    std::vector<int> validAnglePtIds;

    auto localPts = pPolyline->GetPts();
    int nPt = localPts.size();

    for (int i = 1; i < nPt - 1; i++)
    {
        auto p1 = localPts.at(i - 1);
        auto p2 = localPts.at(i);
        auto p3 = localPts.at(i + 1);

        bool ccw = true;
        double sweep0 = abs(GeoUtility::calcSweepAngle(p1, p3, p2, ccw));
        double sweep1 = M_PI * 2 - sweep0;
        double minAngle = std::min(sweep0, sweep1);
        double sweep = minAngle;

        if (abs(sweep) < maxAngle)
        {
            validAnglePtIds.push_back(i);
        }
    }

    return validAnglePtIds;
}

int BusinessUtility::onWhichEle(MxPoint pt, std::vector<ElementBase*>& subEles)
{
    int id = -1;
    for (int i = 0; i < subEles.size(); i++)
    {
        auto pEle = subEles[i];
        auto eType = pEle->getElementType();

        if (eType == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pEle);
            if (!pArc)
            {
                id = -1;
                break;
            }

            if (GeoUtility::isPtOnArcSimple(pt, pArc))
            {
                id = i;
                break;
            }
        }
        else if (eType == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

            if (!pPolyline)
            {
                id = -1;
                break;
            }

            if (GeoUtility::isPtOnPolyline(pt, pPolyline))
            {
                id = i;
                break;
            }
        }
        else if (eType == ELEMENT_CIRCLE)
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pEle);

            if (!pCircle)
            {
                id = -1;
                break;
            }

            if (GeoUtility::isPtOnCircle(pt, pCircle))
            {
                id = i;
                break;
            }
        }
    }

    return id;
}

std::vector<Curve*> BusinessUtility::splitCurveBySubEle(Curve* pCurve, std::vector<ElementBase*>& subEles,
    int splitEleId, int toDeleteSubEleId)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<Curve*> newCurves;

    int nLayer = pCurve->getLayer();
    auto pNewCurve1 = new Curve();
    auto pNewCurve2 = new Curve();

    std::unordered_set<ElementBase*> usedSet1;
    std::unordered_set<ElementBase*> usedSet2;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    // curve1. add original no-split edges
    for (int i = 0; i < splitEleId; i++)
    {
        auto pEle = eles.at(i);
        usedSet1.insert(pEle);

        auto pClone = pEle->Clone();
        freezeElement(pClone);

        pNewCurve1->append(pClone);
    }

    // curve1. add split edges
    for (int i = 0; i < toDeleteSubEleId; i++)
    {
        auto pEle = subEles[i];
        if (usedSet1.find(pEle) != usedSet1.end())
        {
            continue;
        }

        auto pClone = pEle->Clone();
        freezeElement(pClone);

        pNewCurve1->append(pClone);
    }

    // curve2. add split edges
    for (int i = toDeleteSubEleId + 1; i < subEles.size(); i++)
    {
        auto pEle = subEles[i];
        usedSet2.insert(pEle);

        auto pClone = pEle->Clone();
        freezeElement(pClone);

        pNewCurve2->append(pClone);
    }

    // curve2. add original no-split edges
    for (int i = splitEleId + 1; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        if (usedSet2.find(pEle) != usedSet2.end())
        {
            continue;
        }

        auto pClone = pEle->Clone();
        freezeElement(pClone);

        pNewCurve2->append(pClone);
    }

    int nEle1 = pNewCurve1->GetEleListCount();
    int nEle2 = pNewCurve2->GetEleListCount();
    if (nEle1 == 0)
    {
        delete pNewCurve1;
    }
    if (nEle2 == 0)
    {
        delete pNewCurve2;
    }

    if (nEle1 > 0)
    {
        pNewCurve1->setLayer(nLayer);
        newCurves.push_back(pNewCurve1);
    }

    if (nEle2 > 0)
    {
        pNewCurve2->setLayer(nLayer);
        newCurves.push_back(pNewCurve2);
    }

    return newCurves;
}

bool BusinessUtility::coolDownManually(Curve* pCurve, int eleId, int ptId, MxPoint ptOnEle)
{
    if (!pCurve)
    {
        return false;
    }

    int count = pCurve->GetEleListCount();
    if (eleId >= count)
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(eleId);
    if (!pEle)
    {
        return false;
    }

    auto fp = pEle->GetFirstPoint();
    auto lp = pEle->GetLastPoint();

    if (GeoUtility::samePoint(fp, ptOnEle))
    {
        ElementPoint* pNewPt = makeCoolDownPoint(ptOnEle);

        pCurve->insertEleListNode(eleId, pNewPt);

        return true;
    }

    if (GeoUtility::samePoint(lp, ptOnEle))
    {
        ElementPoint* pNewPt = makeCoolDownPoint(ptOnEle);

        pCurve->insertEleListNode(eleId + 1, pNewPt);

        return true;
    }

    auto maybeEles = GeoUtility::splitElement(pEle, ptOnEle, ptId);
    if (!maybeEles)
    {
        return false;
    }

    auto eles = maybeEles.value();
    if (eles.size() != 2)
    {
        return false;
    }

    ElementPoint* pNewPt = makeCoolDownPoint(ptOnEle);

    pCurve->DeleteOneEle(pEle);

    pCurve->insertEleListNode(eleId, eles[0]);
    pCurve->insertEleListNode(eleId + 1, pNewPt);
    pCurve->insertEleListNode(eleId + 2, eles[1]);

    return true;
}

bool BusinessUtility::coolDownAutomatically(Curve* pCurve, bool checkLeadIn, bool checkAngle, double maxAngle)
{
    if (!pCurve)
    {
        return false;
    }

    if (checkAngle)
    {
        auto eles = pCurve->GetEleList();
        int nEle = eles.size();

        std::set<int> eleWithCoolAtEndIds;
        std::map<int, std::vector<ElePolyPtr>> polyToSubPolys;
        std::vector<ElementBase*> toDeletePolys;

        for (int i = 0; i < nEle; i++)
        {
            auto pEle = eles.at(i);

            std::vector<ElePolyPtr> subPolys;
            if (pEle->getElementType() == ELEMENT_POLYLINE)
            {
                auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);
                if (pPolyline)
                {
                    std::vector<int> ptIds = checkCoolAnglesInPolyline(pPolyline, maxAngle);
                    auto subPolys = splitPolyline(pPolyline, ptIds);

                    if (subPolys.size() > 0)
                    {
                        polyToSubPolys[i] = subPolys;
                        toDeletePolys.push_back(pEle);
                    }
                }
            }

            if (nEle == 1)
            {
                break;
            }

            if (!checkLeadIn && i + 1 > nEle - 1)
            {
                continue;
            }

            auto pEle1 = eles.at(i);
            auto pEle2 = eles.at((i + 1) % nEle);

            std::optional<double> maybeSweep = calcCoolAngleBetweenEdges(pEle1, pEle2);
            if (!maybeSweep)
            {
                continue;
            }
            double sweep = maybeSweep.value();
            if (abs(sweep) > maxAngle)
            {
                continue;
            }

            eleWithCoolAtEndIds.insert(i);
        }

        QList<ElementBase*> newEleList;

        for (int i = 0; i < nEle; i++)
        {
            auto pEle = eles.at(i);

            if (polyToSubPolys.find(i) != polyToSubPolys.end())
            {
                auto subPolys = polyToSubPolys[i];

                int nSub = static_cast<int>(subPolys.size());
                for (int j = 0; j < nSub; j++)
                {
                    auto pPoly = subPolys[j];
                    newEleList.append(pPoly);

                    if (j != nSub - 1)
                    {
                        ElementPoint* pNewPt = makeCoolDownPoint(pPoly->GetLastPoint());
                        newEleList.append(pNewPt);
                    }
                }
            }
            else
            {
                newEleList.append(pEle);
            }

            if (eleWithCoolAtEndIds.find(i) != eleWithCoolAtEndIds.end())
            {
                ElementPoint* pNewPt = makeCoolDownPoint(pEle->GetLastPoint());
                newEleList.append(pNewPt);
            }
        }

        if (nEle > 1 && polyToSubPolys.find(nEle - 1) == polyToSubPolys.end())
        {
            auto pLastEle = pCurve->GetEleListLast();
            auto pEle = newEleList.back();
            if (pLastEle != pEle)
            {
                newEleList.append(pLastEle);
            }
        }

        // clean up
        for (auto pToDelete : toDeletePolys)
        {
            pCurve->RemoveOneEleList(pToDelete);
        }
        pCurve->ClearEleList();

        for (auto pToDelete : toDeletePolys)
        {
            delete pToDelete;
            pToDelete = nullptr;
        }

        pCurve->SetEleList(newEleList);
    }

    return true;
}

bool BusinessUtility::coolDownAutomatically(QList<CDraw*>& drawings, bool checkLeadIn, bool checkAngle, double maxAngle)
{
    auto qVec = drawings.toVector();
    auto stdShapes = qVec.toStdVector();

    for (auto pShape : stdShapes)
    {
        DCurves curves = GeoUtility::explode(pShape);

        for (auto pCurve : curves)
        {
            coolDownAutomatically(pCurve, checkLeadIn, checkAngle, maxAngle);
        }
    }

    return true;
}

std::optional<double> BusinessUtility::calcAngleBetweenEdges(ElementBase* pEle1, ElementBase* pEle2)
{
    if (!pEle1 || !pEle2)
    {
        return std::nullopt;
    }

    auto maybeTuple = GeoUtility::makeAngle(pEle1, pEle2);
    if (!maybeTuple.has_value())
    {
        return std::nullopt;
    }

    auto [p1, p2, p3] = maybeTuple.value();

    // calc direction 1
    std::optional<MxPoint> maybeDir1 = GeoUtility::getEdgeEndDir(pEle1);
    if (!maybeDir1.has_value())
    {
        return std::nullopt;
    }
    auto dir1 = maybeDir1.value();

    // calc direction 2
    std::optional<MxPoint> maybeDir2 = GeoUtility::getEdgeStartDir(pEle2);
    if (!maybeDir2.has_value())
    {
        return std::nullopt;
    }
    auto dir2 = maybeDir2.value();

    bool onLeft = GeoUtility::ptOnLineLeft(p3, p2, p1);
    bool ccw = onLeft;
    MxPoint reversedDir1{ -dir1.x(), -dir1.y() };
    double sweep = GeoUtility::calcSweepAngle(reversedDir1, dir2, ccw);

    return sweep;
}

std::optional<double> BusinessUtility::calcCoolAngleBetweenEdges(ElementBase* pEle1, ElementBase* pEle2)
{
    if (!pEle1 || !pEle2)
    {
        return std::nullopt;
    }

    auto maybeTuple = GeoUtility::makeAngle(pEle1, pEle2);
    if (!maybeTuple.has_value())
    {
        return std::nullopt;
    }

    auto [p1, p2, p3] = maybeTuple.value();

    bool ccw = true;
    double sweep0 = abs(GeoUtility::calcSweepAngle(p1, p3, p2, ccw));
    double sweep1 = M_PI * 2 - sweep0;
    double minAngle = std::min(sweep0, sweep1);
    double sweep = minAngle;

    return sweep;
}

bool BusinessUtility::clearCoolDown(QList<CDraw*>& drawings)
{
    for (auto drawing : drawings)
    {
        DCurves curves = GeoUtility::explode(drawing);

        for (auto pCurve : curves)
        {
            clearCoolDown(pCurve);
        }
    }

    return true;
}

bool BusinessUtility::clearCoolDown(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    std::vector<EleBasePtr> coolPtVec;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        if (pEle->getElementType() == ELEMENT_POINT)
        {
            auto pPoint = dynamic_cast<ElementPoint*>(pEle);
            if (pPoint)
            {
                if (pPoint->m_bCoolDown)
                {
                    coolPtVec.push_back(pEle);
                }
            }
        }
    }

    for (auto pPoint : coolPtVec)
    {
        pCurve->DeleteOneEle(pPoint);
    }

    return true;
}

ElementPoint* BusinessUtility::makeCoolDownPoint(MxPoint pt)
{
    auto pNewPt = new ElementPoint();
    pNewPt->m_point = pt;
    pNewPt->m_bCoolDown = true;
    pNewPt->setTechType(TECH_COLDPOINT);

    return pNewPt;
}

CRectEx BusinessUtility::calcPieceRect(CPiece* pPiece)
{
    if (!pPiece)
    {
        return {};
    }

    auto rect = pPiece->m_CurveList[0]->CalcRect();

    for (auto c : pPiece->m_CurveList)
    {
        auto tmpRect = c->CalcRect();
        rect = rect.UnionRect(rect, tmpRect);
    }

    return rect;
}

bool BusinessUtility::removeDrawingFromPiece(CDraw* pDrawing, CPiece* pPiece)
{
    if (!pPiece)
    {
        return false;
    }

    for (auto pDraw : pPiece->m_CurveList)
    {
        if (pPiece->m_CurveList.removeOne(pDraw))
        {
            return true;
        }
    }

    return false;
}

QList<CDraw*> BusinessUtility::makeFullLayout(QList<CDraw*>& drawings, MxPoint location, int containerWidth,
    int containerHeight, int containerMargin, int pieceSpacing)
{
    QList<CDraw*> results;

    CRectEx rect = calcRect(drawings);
    int w = rect.Width() - 2 * containerMargin;
    int h = rect.Height() - 2 * containerMargin;

    int nHorizontal = w / (containerWidth + pieceSpacing);
    int remainingW = w % (containerWidth + pieceSpacing);
    if (remainingW > containerWidth)
    {
        nHorizontal += 1;
    }
    int widthWithGap = containerWidth + pieceSpacing;

    int nVetical = h / (containerHeight + pieceSpacing);
    int remainingH = w % (containerHeight + pieceSpacing);
    if (remainingH > containerHeight)
    {
        nVetical += 1;
    }
    int heightWithGap = containerHeight + pieceSpacing;

    int x0 = location.x() + containerMargin;
    int y0 = location.y() + containerMargin;

    for (int i = 0; i < nHorizontal; i++)
    {
        int x = x0 + i * widthWithGap;

        for (int j = 0; j < nVetical; j++)
        {
            int y = y0 + j * heightWithGap;

            for (auto pDraw : drawings)
            {
                auto pClone = pDraw->Clone();
                pClone->TransMove(x, y);

                results.append(pClone);
            }
        }
    }

    return results;
}

bool BusinessUtility::isSameShape(CDraw* pDrawing1, CDraw* pDrawing2)
{
    if (!pDrawing1 || !pDrawing2)
    {
        return false;
    }

    auto dType1 = pDrawing1->getDrawType();
    auto dType2 = pDrawing2->getDrawType();

    if (DRAWTYPE_CURVE == dType1 && DRAWTYPE_CURVE == dType2)
    {
        auto pCurve1 = dynamic_cast<Curve*>(pDrawing1);
        auto pCurve2 = dynamic_cast<Curve*>(pDrawing2);

        int nEle1 = pCurve1->GetEleListCount();
        int nEle2 = pCurve2->GetEleListCount();
        if (nEle1 == 0 || nEle2 == 0 || nEle1 != nEle2)
        {
            return false;
        }

        auto eles1 = pCurve1->GetEleList();
        auto eles2 = pCurve2->GetEleList();

        for (int i = 0; i < nEle1; i++)
        {
            auto pEle1 = eles1.at(i);
            auto pEle2 = eles2.at(i);

            if (!isSameShape(pEle1, pEle2))
            {
                return false;
            }
        }

        return true;
    }

    return false;
}

bool BusinessUtility::isSameShape(EleBasePtr pEle1, EleBasePtr pEle2)
{
    if (!pEle1 || !pEle2)
    {
        return false;
    }

    auto eType1 = pEle1->getElementType();
    auto eType2 = pEle2->getElementType();

    if (ELEMENT_POLYLINE == eType1 && ELEMENT_POLYLINE == eType2)
    {
        auto pPolyline1 = dynamic_cast<ElePolyPtr>(pEle1);
        auto pPolyline2 = dynamic_cast<ElePolyPtr>(pEle2);

        // only check rect polygon created by array
        if (pPolyline1 && pPolyline2)
        {
            int nLen1 = pPolyline1->GetPtListCount();
            int nLen2 = pPolyline2->GetPtListCount();
            if (nLen1 == 0 || nLen2 == 0 || nLen1 != nLen2)
            {
                return false;
            }

            auto pts1 = pPolyline1->GetPts();
            auto pts2 = pPolyline2->GetPts();

            int x1 = pts1[0].x();
            int y1 = pts1[0].y();
            int x2 = pts2[0].x();
            int y2 = pts2[0].y();

            offsetPts(pts1, x1, y1);
            offsetPts(pts2, x2, y2);

            return samePts(pts1, pts2);
        }
    }

    return false;
}

void BusinessUtility::offsetPts(QVector<MxPoint>& pts, int x, int y)
{
    for (auto& pt : pts)
    {
        pt.setX(pt.x() - x);
        pt.setY(pt.y() - y);
    }
}

bool BusinessUtility::samePts(QVector<MxPoint>& pts1, QVector<MxPoint>& pts2)
{
    int nPt1 = pts1.size();
    int nPt2 = pts2.size();
    if (nPt1 != nPt2)
    {
        return false;
    }

    int tol = g_tol_20;
    for (int i = 0; i < nPt1; i++)
    {
        if (!GeoUtility::samePoint(pts1[i], pts2[i], tol))
        {
            return false;
        }
    }

    return true;
}

void BusinessUtility::filterBiggestRectOrCircle(std::vector<Curve*> curves, bool collectRect,
    std::vector<Curve*>& validCurves,
    std::vector<std::vector<Curve*>>& innerCurves,
    std::vector<Curve*>& remainingCurves)
{
    std::vector<Curve*> unIncludedRectCurves;

    ContourHierarchy contourHierarchyAlgo;
    contourHierarchyAlgo.sort(curves);
    auto contourLayers = contourHierarchyAlgo.getLayers();
    //auto fatherMap = contourHierarchyAlgo.getFatherMap();
    auto sonMap = contourHierarchyAlgo.getSonMap();

    auto topLayerCurves = contourLayers[0];

    for (auto c : topLayerCurves)
    {
        int w;
        int h;

        bool ok = GeoUtility::isFuzzyCircle(c);

        if (collectRect && GeoUtility::isPolyRect(c, w, h))
        {
            validCurves.push_back(c);
            continue;
        }

        if (!collectRect)
        {
            if (GeoUtility::isCircle(c))
            {
                validCurves.push_back(c);
                continue;
            }

            if (GeoUtility::isFuzzyCircle(c))
            {
                auto rect = c->CalcRect();
                int r = rect.Width() / 2;
                auto qCenter = rect.CenterPoint();
                MxPoint center{ qCenter.x(), qCenter.y() };
                MxPoint start{ center.x() + r, center.y() };
                MxPoint mid{ center.x() - r, center.y() };

                c->RemoveAllEleList();

                auto pArc = new ElementArc();
                pArc->setStart(start);
                pArc->setEnd(start);
                pArc->setMiddle(mid);
                pArc->setCenter(center);
                pArc->setRadius(r);

                c->append(pArc);

                validCurves.push_back(c);
                continue;
            }
        }

        remainingCurves.push_back(c);
    }

    for (auto rectCurve : validCurves)
    {
        std::vector<Curve*> sons;

        if (sonMap.find(rectCurve) != sonMap.end())
        {
            auto sonsSet = sonMap[rectCurve];
            sons = { sonsSet.begin(), sonsSet.end() };
        }

        innerCurves.push_back(sons);
    }
}

std::pair<int, int> BusinessUtility::getMovedXY(MxPoint dir, int moveDist, bool bMovedByX)
{
    double deltaX = 0;
    double deltaY = 0;

    int dirX = dir.x();
    int dirY = dir.y();

    int tol = g_tol_2;
    double ratio = 1;

    if (bMovedByX)
    {
        ratio = abs(dirY * 1.0 / dirX);

        if (dirX > 0)
        {
            deltaX = moveDist;
        }
        else
        {
            deltaX = -moveDist;
        }

        if (dirY > 0)
        {
            deltaY = moveDist * ratio;
        }
        else
        {
            deltaY = -moveDist * ratio;
        }
    }
    else
    {
        ratio = abs(dirX * 1.0 / dirY);

        if (dirY > 0)
        {
            deltaY = moveDist;
        }
        else
        {
            deltaY = -moveDist;
        }

        if (dirX > 0)
        {
            deltaX = moveDist * ratio;
        }
        else
        {
            deltaX = -moveDist * ratio;
        }
    }

    return std::make_pair(deltaX, deltaY);
}

Curve* BusinessUtility::getFather(Curve* pCurve, std::map<Curve*, std::vector<Curve*>>& fatherMap)
{
    Curve* father = nullptr;
    if (!pCurve)
    {
        return father;
    }

    if (-1 == pCurve->iParentLevel)
    {
        //m_contourLayers
    }
    else
    {
        if (fatherMap.find(pCurve) == fatherMap.end())
        {
            return nullptr;
        }

        auto fathers = fatherMap[pCurve];
        if (fathers.size() == 0)
        {
            return nullptr;
        }
        father = fathers[0];
    }

    return father;
}

std::vector<Curve*> BusinessUtility::getSons(Curve* pCurve, std::map<Curve*, std::vector<Curve*>>& sonMap)
{
    std::vector<Curve*> sons;
    if (!pCurve)
    {
        return sons;
    }

    if (-1 == pCurve->iChildLevel)
    {
        //m_contourLayers
    }
    else
    {
        if (sonMap.find(pCurve) == sonMap.end())
        {
            return sons;
        }

        sons = sonMap[pCurve];
    }

    return sons;
}

void BusinessUtility::freezeCurve(Curve* pCurve)
{
    if (!pCurve)
    {
        return;
    }

#if USE_RANGE_V3
    using namespace ranges;
    auto origEleList = pCurve->GetEleList();

    //origEleList | views::transform(freezeElement();) ;
#else
    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);
        freezeElement(pEle);
    }
#endif
}

bool BusinessUtility::isOpenCurve(CDraw* pDraw)
{
    if (!pDraw)
    {
        return false;
    }

    if (pDraw->getDrawType() != DRAWTYPE_CURVE)
    {
        return false;
    }

    auto ps = pDraw->GetFirstPoint();
    auto pe = pDraw->GetLastPoint();

    if (GeoUtility::samePoint(ps, pe))
    {
        return false;
    }

    return true;
}

std::optional<double> BusinessUtility::calcCurvesMinDistByPoint(Curve* pCurve1, Curve* pCurve2, CurvePtInfo& info1,
    CurvePtInfo& info2)
{
    std::optional<double> minDist = std::nullopt;

    if (!pCurve1 || !pCurve2)
    {
        return minDist;
    }

    auto eles1 = pCurve1->GetEleList();
    auto eles2 = pCurve2->GetEleList();
    int s1 = eles1.size();
    int s2 = eles2.size();

    MxPoint localP1;
    MxPoint localP2;
    int localEleId1 = -1;
    int localEleId2 = -1;
    int localPtId1 = -1;
    int localPtId2 = -1;

    for (int i = 0; i < s1; i++)
    {
        auto pEle1 = eles1.at(i);

        for (int j = 0; j < s2; j++)
        {
            auto pEle2 = eles2.at(j);

            if (pEle1 == pEle2)
            {
                continue;
            }
            auto r2 = pEle2->CalcRect();

            auto localMaybeInfo = calcElementsDist(pEle1, pEle2);
            if (!localMaybeInfo)
            {
                continue;
            }

            auto localInfo = localMaybeInfo.value();

            MxPoint tmpP1 = localInfo.p1;
            MxPoint tmpP2 = localInfo.p2;
            int tmpPtId1 = localInfo.subId1;
            int tmpPtId2 = localInfo.subId2;

            auto localDist = localInfo.dist;
            if (localDist < 0)
            {
                continue;
            }

            bool bValidDist = !minDist || (minDist.has_value() && localDist < minDist.value());

            if (!bValidDist && minDist.has_value() && localDist == minDist.value())
            {
                auto ps1 = pEle1->GetFirstPoint();
                auto ps2 = pEle2->GetFirstPoint();

                if (GeoUtility::samePoint(tmpP1, ps1) || GeoUtility::samePoint(tmpP2, ps2))
                {
                    bValidDist = true;
                }
            }

            if (bValidDist)
            {
                minDist = localDist;
                localP1 = tmpP1;
                localP2 = tmpP2;

                localEleId1 = i;
                localEleId2 = j;

                localPtId1 = tmpPtId1;
                localPtId2 = tmpPtId2;
            }
        }
    }

    info1.pt = localP1;
    info2.pt = localP2;

    info1.eleId = localEleId1;
    info2.eleId = localEleId2;

    info1.ptId = localPtId1;
    info2.ptId = localPtId2;

    return minDist;
}

std::optional<CurveDistInfo> BusinessUtility::calcCurvesMinDist(Curve* pCurve1, Curve* pCurve2,
    bool keepFlyCutStart, bool keepCoEdgeStart)
{
    if (!pCurve1 || !pCurve2)
    {
        return std::nullopt;
    }

    //int uid1 = pCurve1->getUid();

    MPoint fp1 = pCurve1->GetFirstPoint();
    MPoint lp1 = pCurve1->GetLastPoint();
    MPoint fp2 = pCurve2->GetFirstPoint();
    MPoint lp2 = pCurve2->GetLastPoint();

    bool isFlycutCurve1 = keepFlyCutStart && hasTech(pCurve1, TECH_FLYCUT_OFF);
    bool isFlycutCurve2 = keepFlyCutStart && hasTech(pCurve2, TECH_FLYCUT_OFF);

    bool bClosed1 = GeoUtility::samePoint(fp1, lp1);
    bool bClosed2 = GeoUtility::samePoint(fp2, lp2);

    bool checkMidPtOfOpenPolyline1 = bClosed1;
    bool checkMidPtOfOpenPolyline2 = bClosed2;

    std::optional<CurveDistInfo> maybeCurveDistInfo;
    auto minDist = std::numeric_limits<int>::max();

    // case 1
    if (isFlycutCurve1 && isFlycutCurve2)
    {
        double d1 = GeoUtility::ptToPtDist(fp1, fp2);
        double d2 = GeoUtility::ptToPtDist(fp1, lp2);

        double d3 = GeoUtility::ptToPtDist(lp1, fp2);
        double d4 = GeoUtility::ptToPtDist(lp1, lp2);

        std::vector<double> distVec{ d1,d2,d3,d4 };
        auto minMaxXVal = std::minmax_element(begin(distVec), end(distVec));

        minDist = *minMaxXVal.first;

        int pos = abs(std::distance(minMaxXVal.first, distVec.begin()));

        CurveDistInfo curveDistInfo;
        curveDistInfo.pCurve1 = pCurve1;
        curveDistInfo.pCurve2 = pCurve2;
        curveDistInfo.eleId1 = 0;
        curveDistInfo.eleId2 = 0;

        if (0 == pos)
        {
            curveDistInfo.pt1 = fp1;
            curveDistInfo.pt2 = fp2;
        }
        else if (1 == pos)
        {
            curveDistInfo.pt1 = fp1;
            curveDistInfo.pt2 = lp2;
        }
        else if (2 == pos)
        {
            curveDistInfo.pt1 = lp1;
            curveDistInfo.pt2 = fp2;
        }
        else if (3 == pos)
        {
            curveDistInfo.pt1 = lp1;
            curveDistInfo.pt2 = lp2;
        }

        curveDistInfo.subId1 = 0;
        curveDistInfo.subId2 = 0;
        curveDistInfo.dist = minDist;

        maybeCurveDistInfo = curveDistInfo;

        return maybeCurveDistInfo;
    }

    // case 2
    auto eles1 = pCurve1->GetEleList();
    int n1 = eles1.size();
    auto eles2 = pCurve2->GetEleList();
    int n2 = eles2.size();

    if (isFlycutCurve1 && !isFlycutCurve2)
    {
        for (int i = 0; i < n2; i++)
        {
            auto pEle = eles2.at(i);

            if (auto maybeInfo = calcPointToElementDist(fp1, pEle, false, checkMidPtOfOpenPolyline2))
            {
                auto info = maybeInfo.value();

                if (info.dist < minDist)
                {
                    minDist = info.dist;

                    CurveDistInfo curveDistInfo;
                    curveDistInfo.pCurve1 = pCurve1;
                    curveDistInfo.pCurve2 = pCurve2;
                    curveDistInfo.eleId1 = 0;
                    curveDistInfo.eleId2 = i;
                    curveDistInfo.pt1 = info.p1;
                    curveDistInfo.pt2 = info.p2;
                    curveDistInfo.subId1 = info.subId1;
                    curveDistInfo.subId2 = info.subId2;
                    curveDistInfo.dist = info.dist;

                    maybeCurveDistInfo = curveDistInfo;
                }
            }
        }
    }

    // case 2
    if (!isFlycutCurve1 && isFlycutCurve2)
    {
        for (int i = 0; i < n1; i++)
        {
            auto pEle = eles1.at(i);

            if (auto maybeInfo = calcPointToElementDist(fp2, pEle, checkMidPtOfOpenPolyline2, false))
            {
                auto info = maybeInfo.value();

                if (info.dist < minDist)
                {
                    minDist = info.dist;

                    CurveDistInfo curveDistInfo;
                    curveDistInfo.pCurve1 = pCurve1;
                    curveDistInfo.pCurve2 = pCurve2;
                    curveDistInfo.eleId1 = i;
                    curveDistInfo.eleId2 = 0;

                    curveDistInfo.pt1 = info.p2;
                    curveDistInfo.pt2 = info.p1;
                    curveDistInfo.subId1 = info.subId2;
                    curveDistInfo.subId2 = info.subId1;
                    curveDistInfo.dist = info.dist;

                    maybeCurveDistInfo = curveDistInfo;
                }
            }
        }
    }

    // case 4
    if (!isFlycutCurve1 && !isFlycutCurve2)
    {
        for (int i = 0; i < n1; i++)
        {
            auto pEle1 = eles1.at(i);

            for (int j = 0; j < n2; j++)
            {
                auto pEle2 = eles2.at(j);

                if (auto maybeInfo = calcElementsDist(pEle1, pEle2,
                    checkMidPtOfOpenPolyline1, checkMidPtOfOpenPolyline2))
                {
                    auto info = maybeInfo.value();
                    if (info.dist < minDist)
                    {
                        minDist = info.dist;

                        CurveDistInfo curveDistInfo;
                        curveDistInfo.pCurve1 = pCurve1;
                        curveDistInfo.pCurve2 = pCurve2;
                        curveDistInfo.eleId1 = i;
                        curveDistInfo.eleId2 = j;
                        curveDistInfo.pt1 = info.p1;
                        curveDistInfo.pt2 = info.p2;
                        curveDistInfo.subId1 = info.subId1;
                        curveDistInfo.subId2 = info.subId2;
                        curveDistInfo.dist = info.dist;

                        maybeCurveDistInfo = curveDistInfo;
                    }
                }
            }
        }

        if (maybeCurveDistInfo)
        {
            auto curveDistInfo = maybeCurveDistInfo.value();

            auto pEle1 = eles1.at(curveDistInfo.eleId1);

            auto lastPt1 = pEle1->GetLastPoint();
            if (GeoUtility::samePoint(lastPt1, curveDistInfo.pt1))
            {
                int c1 = curveDistInfo.pCurve1->GetEleListCount();
                curveDistInfo.eleId1 = (curveDistInfo.eleId1 + 1) % c1;
            }

            auto pEle2 = eles2.at(curveDistInfo.eleId2);
            auto lastPt2 = pEle2->GetLastPoint();

            if (GeoUtility::samePoint(lastPt2, curveDistInfo.pt2))
            {
                int c2 = curveDistInfo.pCurve2->GetEleListCount();
                curveDistInfo.eleId2 = (curveDistInfo.eleId2 + 1) % c2;
            }

            maybeCurveDistInfo = curveDistInfo;
        }
    }

    return maybeCurveDistInfo;
}

std::optional<CurveDistInfo> BusinessUtility::calcToCurvesMinDist(Curve* pCurve, std::vector<Curve*>& curves,
    bool keepFlyCutStart, bool keepCoEdgeStart)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    std::optional<CurveDistInfo> maybeCurveDistInfo;
    auto minDist = std::numeric_limits<int>::max();

    for (auto pOtherCurve : std::as_const(curves))
    {
        if (auto localMaybeCurveDistInfo = calcCurvesMinDist(pCurve, pOtherCurve, keepFlyCutStart, keepCoEdgeStart))
        {
            auto curveDistInfo = localMaybeCurveDistInfo.value();

            if (curveDistInfo.dist < minDist)
            {
                minDist = curveDistInfo.dist;
                maybeCurveDistInfo = localMaybeCurveDistInfo;
            }
        }
    }

    return maybeCurveDistInfo;
}

std::optional<PtToDrawDistInfo> BusinessUtility::calcPtToDrawMinDist(MxPoint pt, CDraw* pDraw)
{
    std::optional<PtToDrawDistInfo> maybePtToDrawDistInfo;
    if (!pDraw)
    {
        return maybePtToDrawDistInfo;
    }

    int pieceItemId = -1;
    int groupItemId = -1;
    int elemId = -1;
    int nodeId = -1;
    MPoint outputPos;

    int type = pDraw->getDrawType();

    if (DRAWTYPE_PIECE == type)
    {
        auto pPiece = dynamic_cast<CPiece*>(pDraw);
        if (!pPiece)
        {
            return maybePtToDrawDistInfo;
        }

        for (size_t i = 0; i < pPiece->m_CurveList.size(); i++)
        {
            pieceItemId = i;

            auto pLocalDraw = pPiece->m_CurveList[i];
            auto pCurve = dynamic_cast<Curve*>(pLocalDraw);

            if (!pCurve)
            {
                return maybePtToDrawDistInfo;
            }

            maybePtToDrawDistInfo = calcPtToDrawMinDist(pt, pLocalDraw);
            return maybePtToDrawDistInfo;
        }
    }

    if (DRAWTYPE_GROUP == type)
    {
        auto pGroup = dynamic_cast<CGroup*>(pDraw);
        if (!pGroup)
        {
            return maybePtToDrawDistInfo;
        }

        auto minDist = std::numeric_limits<double>::max();

        auto groupList = pGroup->getGroupList();
        for (int i = 0; i < groupList.size(); i++)
        {
            auto pGroupItem = groupList[i];

            if (auto maybeInfo = calcPtToDrawMinDist(pt, pGroupItem))
            {
                auto info = maybeInfo.value();
                if (info.dist < minDist)
                {
                    groupItemId = i;
                    minDist = info.dist;

                    maybePtToDrawDistInfo = maybeInfo;
                }
            }
        }

        return maybePtToDrawDistInfo;
    }

    if (DRAWTYPE_CURVE == type)
    {
        auto pCurve = dynamic_cast<Curve*>(pDraw);
        if (auto maybePtToCurveDistInfo = calcPtToCurveMinDist(pt, pCurve))
        {
            auto info = maybePtToCurveDistInfo.value();

            PtToDrawDistInfo ptToDrawDistInfo;
            ptToDrawDistInfo.nodeId = info.nodeId;
            ptToDrawDistInfo.eleId = info.eleId;
            ptToDrawDistInfo.nearestPt = info.nearestPt;
            ptToDrawDistInfo.groupItemId = -1;
            ptToDrawDistInfo.pieceItemId = -1;

            return ptToDrawDistInfo;
        }
    }

    return maybePtToDrawDistInfo;
}

std::optional<PtToCurveDistInfo> BusinessUtility::calcPtToCurveMinDist(const MxPoint& pt, Curve* pCurve)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    PtToCurveDistInfo ptToCurveDistInfo;

    int n = pCurve->GetEleListCount();

    auto minDist = std::numeric_limits<double>::max();

    auto eles = pCurve->GetEleList();
    int n1 = eles.size();

    for (int i = 0; i < n; i++)
    {
        auto pEle = eles.at(i);

        if (auto maybePtToEleDistInfo = calcPtToElementMinDist(pt, pEle))
        {
            auto info = maybePtToEleDistInfo.value();
            if (info.dist < minDist)
            {
                minDist = info.dist;

                ptToCurveDistInfo.nodeId = info.nodeId;
                ptToCurveDistInfo.dist = info.dist;
                ptToCurveDistInfo.nearestPt = info.nearestPt;
                ptToCurveDistInfo.eleId = i;
            }
        }
    }

    if (minDist < std::numeric_limits<double>::max())
    {
        return ptToCurveDistInfo;
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<PtToEleDistInfo> BusinessUtility::calcPtToElementMinDist(const MxPoint& pt, ElementBase* pEle)
{
    if (!pEle)
    {
        return std::nullopt;
    }

    std::optional<PtToEleDistInfo> maybePtToEleDistInfo;
    int type = pEle->getElementType();

    if (type == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

        return calcPtToPolylineMinDist(pt, pPolyline);
    }

    if (type == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);

        return calcPtToArcMinDist(pt, pArc);
    }

    if (type == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEle);

        return calcPtToCircleMinDist(pt, pCircle);
    }

    return maybePtToEleDistInfo;
}

std::optional<PtToEleDistInfo> BusinessUtility::calcPtToPolylineMinDist(const MxPoint& pt, const ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return std::nullopt;
    }

    PtToEleDistInfo info;

    auto minDist = std::numeric_limits<int>::max();

    int nPt = pPolyline->GetPtListCount();
    for (int i = 1; i < nPt; i++)
    {
        auto p1 = pPolyline->GetPtListNode(i - 1);
        auto p2 = pPolyline->GetPtListNode(i);

        auto pr = GeoUtility::ptToSegDist(pt, p1, p2);

        int dist = pr.first;
        if (dist < minDist)
        {
            minDist = dist;

            info.nearestPt = pr.second;
            info.nodeId = i - 1;
            info.dist = dist;
        }
    }

    if (minDist < std::numeric_limits<int>::max())
    {
        return info;
    }
    else
    {
        return std::nullopt;
    }
}

std::optional<PtToEleDistInfo> BusinessUtility::calcPtToArcMinDist(const MxPoint& pt, const ElementArc* pArc)
{
    if (!pArc)
    {
        return std::nullopt;
    }

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    int r = pArc->getRadius();
    bool ccw = pArc->getCCW();

    std::pair<double, MxPoint> distPair = GeoUtility::ptToArcDist(pt, ps, pe, pc, ccw, r);

    PtToEleDistInfo info;
    info.nearestPt = distPair.second;
    info.nodeId = 0;
    info.dist = distPair.first;

    return info;
}

std::optional<PtToEleDistInfo> BusinessUtility::calcPtToCircleMinDist(const MxPoint& pt, const MxCirclePtr pCircle)
{
    if (!pCircle)
    {
        return std::nullopt;
    }

    int r = pCircle->getRadius();
    auto pc = pCircle->getCenter();

    auto distPair = GeoUtility::ptToCircleDist(pt, pc, r);

    PtToEleDistInfo info;
    info.nearestPt = distPair.second;
    info.nodeId = 0;
    info.dist = distPair.first;

    return info;
}

std::optional<PtToEleDistInfo> BusinessUtility::calcPtToEllipseMinDist(MxPoint pt, EleEllipsePtr pEllipse)
{
    return std::optional<PtToEleDistInfo>();
}

std::optional<EleInterInfo> BusinessUtility::calcElementsDist(ElementBase* pEle1, ElementBase* pEle2,
    bool checkMidPtOfOpenPolyline1, bool checkMidPtOfOpenPolyline2)
{
    if (!pEle1 || !pEle2)
    {
        return std::nullopt;
    }

    std::optional<double> minDist = std::nullopt;

    int subId1 = -1;
    int subId2 = -1;
    MxPoint p1;
    MxPoint p2;

    auto type1 = pEle1->getElementType();
    auto type2 = pEle2->getElementType();

    if (ELEMENT_POLYLINE == type1 && ELEMENT_POLYLINE == type2)
    {
        auto pPoly1 = static_cast<ElementPolyline*>(pEle1);
        auto pPoly2 = static_cast<ElementPolyline*>(pEle2);

        int c1 = pPoly1->GetPtListCount();
        int c2 = pPoly2->GetPtListCount();
        int maxPt = 500;
        if (c1 > maxPt)
        {
            checkMidPtOfOpenPolyline1 = false;
        }
        if (c2 > maxPt)
        {
            checkMidPtOfOpenPolyline2 = false;
        }

        std::optional<EleInterInfo> maybeInfo = calcPolysDist(pPoly1, pPoly2,
            checkMidPtOfOpenPolyline1, checkMidPtOfOpenPolyline2);

        return maybeInfo;
    }

    if (ELEMENT_ARC == type1 && ELEMENT_ARC == type2)
    {
        auto pArc1 = static_cast<ElementArc*>(pEle1);
        auto pArc2 = static_cast<ElementArc*>(pEle2);

        int r1 = pArc1->getRadius();
        int r2 = pArc2->getRadius();
        auto pc1 = pArc1->getCenter();
        auto pc2 = pArc2->getCenter();
        double distC2C = GeoUtility::ptToPtDist(pc1, pc2);
        if (distC2C > r1 + r2)
        {
            MxPoint dir1{ pc2.x() - pc1.x(), pc2.y() - pc1.y() };
            MxPoint dir2{ pc1.x() - pc2.x(), pc1.y() - pc2.y() };

            MxPoint ptOnArc1 = GeoUtility::extendPt(pc1, dir1, r1);
            MxPoint ptOnArc2 = GeoUtility::extendPt(pc2, dir2, r2);

            bool bOn1 = GeoUtility::isPtOnArcSimple(ptOnArc1, pArc1);
            bool bOn2 = GeoUtility::isPtOnArcSimple(ptOnArc2, pArc2);
            if (bOn1 && bOn2)
            {
                EleInterInfo info{ distC2C - r1 - r2, ptOnArc1, ptOnArc2, -1, -1 };
                return info;
            }
        }

        auto ps1 = pArc1->getStart();
        auto pe1 = pArc1->getEnd();
        auto ps2 = pArc2->getStart();
        auto pe2 = pArc2->getEnd();

        double dist11 = GeoUtility::ptToPtDist(ps1, ps2);
        double dist12 = GeoUtility::ptToPtDist(ps1, pe2);
        double dist21 = GeoUtility::ptToPtDist(pe1, ps2);
        double dist22 = GeoUtility::ptToPtDist(pe1, ps2);

        std::vector<double> distVec{ dist11, dist12, dist21, dist22 };

        auto minMaxXVal = std::minmax_element(begin(distVec), end(distVec));

        minDist = *minMaxXVal.first;

        int pos = abs(std::distance(minMaxXVal.first, distVec.begin()));
        if (0 == pos)
        {
            p1 = ps1;
            p2 = ps2;
        }
        else if (1 == pos)
        {
            p1 = ps1;
            p2 = pe2;
        }
        else if (2 == pos)
        {
            p1 = pe1;
            p2 = ps2;
        }
        else if (3 == pos)
        {
            p1 = pe2;
            p2 = ps2;
        }

        if (minDist)
        {
            EleInterInfo info{ minDist.value(), p1, p2, -1, -1 };
            return info;
        }
        return nullopt;
    }

    if (ELEMENT_CIRCLE == type1 && ELEMENT_CIRCLE == type2)
    {
        auto pCircle1 = static_cast<ElementCircle*>(pEle1);
        auto pCircle2 = static_cast<ElementCircle*>(pEle2);

        auto pc1 = pCircle1->getCenter();
        auto pc2 = pCircle2->getCenter();

        MxPoint interPt11;
        MxPoint interPt12;
        EdgeRel rel1 = GeoUtility::calcSegCircleRel(pc1, pc2, pCircle1, interPt11, interPt12);
        if (rel1 != EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            return nullopt;
        }

        MxPoint interPt21;
        MxPoint interPt22;
        EdgeRel rel2 = GeoUtility::calcSegCircleRel(pc1, pc2, pCircle2, interPt21, interPt22);
        if (rel2 != EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            return nullopt;
        }

        p1 = interPt11;
        p2 = interPt21;

        minDist = GeoUtility::ptToPtDist(p1, p2);

        if (minDist)
        {
            EleInterInfo info{ minDist.value(), p1, p2, -1, -1 };
            return info;
        }
        return nullopt;
    }

    if ((ELEMENT_POLYLINE == type1 && ELEMENT_ARC == type2) || (ELEMENT_POLYLINE == type2 && ELEMENT_ARC == type1))
    {
        ElementPolyline* pPoly = nullptr;
        ElementArc* pArc = nullptr;

        bool checkMidPtOfOpenPolyline = false;

        if (ELEMENT_POLYLINE == type1)
        {
            checkMidPtOfOpenPolyline = checkMidPtOfOpenPolyline1;
            pPoly = static_cast<ElementPolyline*>(pEle1);
            pArc = static_cast<ElementArc*>(pEle2);
        }
        else
        {
            checkMidPtOfOpenPolyline = checkMidPtOfOpenPolyline2;
            pPoly = static_cast<ElementPolyline*>(pEle2);
            pArc = static_cast<ElementArc*>(pEle1);
        }

        auto ps = pArc->getStart();
        auto pe = pArc->getEnd();

        MxPoint arcPt;
        MxPoint polyPt;

        int s = pPoly->GetPtListCount();
        int polyPtId = -1;
        int arcPtId = -1;

        auto maybeDistTuple = calcPolylineArcDist(pPoly, pArc, checkMidPtOfOpenPolyline);

        if (maybeDistTuple)
        {
            auto polyArcInterInfo = maybeDistTuple.value();

            if (ELEMENT_POLYLINE == type1)
            {
                p1 = polyArcInterInfo.p1;
                p2 = polyArcInterInfo.p2;
                subId1 = polyArcInterInfo.subId1;
                subId2 = polyArcInterInfo.subId2;
            }
            else
            {
                p1 = polyArcInterInfo.p2;
                p2 = polyArcInterInfo.p1;
                subId1 = polyArcInterInfo.subId2;
                subId2 = polyArcInterInfo.subId1;
            }

            EleInterInfo info{ polyArcInterInfo.dist, p1, p2, subId1, subId2 };
            return info;
        }
        return nullopt;
    }

    if ((ELEMENT_POLYLINE == type1 && ELEMENT_CIRCLE == type2) || (ELEMENT_POLYLINE == type2 && ELEMENT_CIRCLE ==
        type1))
    {
        ElementPolyline* pPoly = nullptr;
        ElementCircle* pCircle = nullptr;
        bool checkMidPtOfOpenPolyline = false;

        if (ELEMENT_POLYLINE == type1)
        {
            checkMidPtOfOpenPolyline = checkMidPtOfOpenPolyline1;
            pPoly = static_cast<ElementPolyline*>(pEle1);
            pCircle = static_cast<ElementCircle*>(pEle2);
        }
        else
        {
            checkMidPtOfOpenPolyline = checkMidPtOfOpenPolyline2;
            pPoly = static_cast<ElementPolyline*>(pEle2);
            pCircle = static_cast<ElementCircle*>(pEle1);
        }

        int c = pPoly->GetPtListCount();
        int maxPt = 500;
        if (c > maxPt)
        {
            checkMidPtOfOpenPolyline = false;
        }

        if (auto maybeDistTuple = calcPolylineCircleDist(pPoly, pCircle, checkMidPtOfOpenPolyline))
        {
            auto polyCircleInterInfo = maybeDistTuple.value();

            if (ELEMENT_POLYLINE == type1)
            {
                p1 = polyCircleInterInfo.p1;
                p2 = polyCircleInterInfo.p2;
                subId1 = polyCircleInterInfo.subId1;
                subId2 = polyCircleInterInfo.subId2;
            }
            else
            {
                p1 = polyCircleInterInfo.p2;
                p2 = polyCircleInterInfo.p1;
                subId1 = polyCircleInterInfo.subId2;
                subId2 = polyCircleInterInfo.subId1;
            }

            EleInterInfo info{ polyCircleInterInfo.dist, p1, p2, subId1, subId2 };
            return info;
        }
        return nullopt;
    }

    if ((ELEMENT_ARC == type1 && ELEMENT_CIRCLE == type2) || (ELEMENT_ARC == type2 && ELEMENT_CIRCLE == type1))
    {
        ElementArc* pArc;
        MxCirclePtr pCircle;

        if (ELEMENT_ARC == type1)
        {
            pArc = dynamic_cast<ElementArc*>(pEle1);
            pCircle = dynamic_cast<ElementCircle*>(pEle2);
        }
        else
        {
            pArc = dynamic_cast<ElementArc*>(pEle2);
            pCircle = dynamic_cast<ElementCircle*>(pEle1);
        }

        // TODO
        auto maybeDistTuple = calcArcCircleDist(pArc, pCircle);

        if (maybeDistTuple && ELEMENT_CIRCLE == type1)
        {
            auto v = maybeDistTuple.value();
            auto pt = v.p1;
            v.p1 = v.p2;
            v.p2 = pt;
            maybeDistTuple = v;
        }

        return maybeDistTuple;
    }

    return std::nullopt;
}

std::optional<EleInterInfo> BusinessUtility::calcPointToElementDist(MxPoint pt, ElementBase* pEle, bool checkMidPtOfOpenPolyline1, bool checkMidPtOfOpenPolyline2)
{
    if (!pEle)
    {
        return std::nullopt;
    }

    ElementPolyline poly;
    poly.AddPoint(pt);

    return calcElementsDist(&poly, pEle, checkMidPtOfOpenPolyline1, checkMidPtOfOpenPolyline2);
}

std::optional<EleInterInfo> BusinessUtility::calcPolylineArcDist(ElementPolyline* pPolyline, ElementArc* pArc, bool checkMidPtOfOpenPolyline)
{
    if (!pPolyline || !pArc)
    {
        return std::nullopt;
    }

    int origPtCount = pPolyline->GetPtListCount();

    int nPt = 0;
    QVector<MPoint> pts;

    auto fp = pPolyline->GetFirstPoint();
    auto lp = pPolyline->GetLastPoint();

    if (!checkMidPtOfOpenPolyline)
    {
        nPt = 2;

        pts.push_back(fp);
        pts.push_back(lp);
    }
    else
    {
        pts = pPolyline->GetPts();
        nPt = pts.size();
    }

    if (nPt < 2)
    {
        return std::nullopt;
    }

    auto ps = pArc->getStart();
    auto pe = pArc->getEnd();
    auto pc = pArc->getCenter();
    bool ccw = pArc->getCCW();
    int r = pArc->getRadius();

    if (checkMidPtOfOpenPolyline)
    {
        std::vector<EleInterInfo> interInfoVec;

        for (int i = 1; i < nPt; i++)
        {
            auto p1 = pts[i - 1];
            auto p2 = pts[i];

            if (auto maybeDistPair = calcSegArcDist(p1, p2, ps, pe, pc, ccw, r))
            {
                maybeDistPair.value().subId1 = i - 1;
                interInfoVec.push_back(maybeDistPair.value());
            }
        }

        if (interInfoVec.size() > 0)
        {
            std::sort(interInfoVec.begin(), interInfoVec.end(), [](auto& info1, auto& info2)
                {
                    return info1.dist < info2.dist;
                });

            return { interInfoVec.at(0) };
        }
    }
    else
    {
        std::pair<double, MxPoint> distPair1 = GeoUtility::ptToArcDist(fp, ps, pe, pc, ccw, r);
        std::pair<double, MxPoint> distPair2 = GeoUtility::ptToArcDist(lp, ps, pe, pc, ccw, r);

        EleInterInfo info;

        if (distPair1.first < distPair2.first)
        {
            info.dist = distPair1.first;
            info.p1 = fp;
            info.p2 = distPair1.second;
            info.subId1 = 0;
            info.subId2 = 0;
        }
        else
        {
            info.dist = distPair2.first;
            info.p1 = lp;
            info.p2 = distPair2.second;
            info.subId1 = origPtCount - 1;
            info.subId2 = 0;
        }

        return info;
    }

    return nullopt;
}

std::optional<EleInterInfo> BusinessUtility::calcPolylineCircleDist(ElementPolyline* pPolyline, MxCirclePtr pCircle, bool checkMidPtOfOpenPolyline)
{
    if (!pPolyline || !pCircle)
    {
        return std::nullopt;
    }

    int origPtCount = pPolyline->GetPtListCount();

    int nPt = 0;
    QVector<MPoint> pts;

    auto fp = pPolyline->GetFirstPoint();
    auto lp = pPolyline->GetLastPoint();
    bool bOpenPolyline = origPtCount > 2 && !GeoUtility::samePoint(fp, lp);

    bool bOnlyCheckTwoEndPts = bOpenPolyline && !checkMidPtOfOpenPolyline;
    if (bOnlyCheckTwoEndPts)
    {
        nPt = 2;

        pts.push_back(fp);
        pts.push_back(lp);
    }
    else
    {
        pts = pPolyline->GetPts();
        nPt = pts.size();
    }

    if (nPt < 2)
    {
        return std::nullopt;
    }

    auto pc = pCircle->getCenter();
    int r = pCircle->getRadius();

    if (!bOnlyCheckTwoEndPts)
    {
        std::vector<EleInterInfo> interInfoVec;

        for (int i = 1; i < nPt; i++)
        {
            auto p1 = pts[i - 1];
            auto p2 = pts[i];

            auto maybeDistPair = calcSegCircleDist(p1, p2, pc, r);
            if (maybeDistPair)
            {
                maybeDistPair.value().subId1 = i - 1;
                interInfoVec.push_back(maybeDistPair.value());
            }
        }

        if (interInfoVec.size() > 0)
        {
            std::sort(interInfoVec.begin(), interInfoVec.end(), [](auto& info1, auto& info2)
                {
                    return info1.dist < info2.dist;
                });

            return { interInfoVec.at(0) };
        }
    }
    else
    {
        std::pair<double, MxPoint> distPair1 = GeoUtility::ptToCircleDist(fp, pc, r);
        std::pair<double, MxPoint> distPair2 = GeoUtility::ptToCircleDist(lp, pc, r);

        EleInterInfo info;

        if (distPair1.first < distPair2.first)
        {
            info.dist = distPair1.first;
            info.p1 = fp;
            info.p2 = distPair1.second;
            info.subId1 = 0;
            info.subId2 = 0;
        }
        else
        {
            info.dist = distPair2.first;
            info.p1 = lp;
            info.p2 = distPair2.second;
            info.subId1 = origPtCount - 1;
            info.subId2 = 0;
        }

        return info;
    }

    return nullopt;
}

std::optional<EleInterInfo> BusinessUtility::calcPolysDist(ElementPolyline* pPoly1, ElementPolyline* pPoly2,
    bool checkMidPtOfOpenPolyline1, bool checkMidPtOfOpenPolyline2)
{
    if (!pPoly1 || !pPoly2)
    {
        return std::nullopt;
    }

    int origPtCount1 = pPoly1->GetPtListCount();
    auto fp1 = pPoly1->GetFirstPoint();
    auto lp1 = pPoly1->GetLastPoint();

    int origPtCount2 = pPoly2->GetPtListCount();
    auto fp2 = pPoly2->GetFirstPoint();
    auto lp2 = pPoly2->GetLastPoint();

    std::optional<EleInterInfo> maybeEleInterInfo;
    auto minDist = std::numeric_limits<int>::max();

    if (!checkMidPtOfOpenPolyline1 && !checkMidPtOfOpenPolyline2)
    {
        double d1 = GeoUtility::ptToPtDist(fp1, fp2);
        double d2 = GeoUtility::ptToPtDist(fp1, lp2);

        double d3 = GeoUtility::ptToPtDist(lp1, fp2);
        double d4 = GeoUtility::ptToPtDist(lp1, lp2);

        std::vector<std::tuple<double, MxPoint, MxPoint>> distTupleVec;
        distTupleVec.push_back({ d1, fp1, fp2 });
        distTupleVec.push_back({ d2, fp1, lp2 });
        distTupleVec.push_back({ d3, lp1, fp2 });
        distTupleVec.push_back({ d4, lp1, lp2 });

        std::sort(distTupleVec.begin(), distTupleVec.end(), [](auto& tp1, auto& tp2)
            {
                return std::get<0>(tp1) < std::get<0>(tp2);
            });

        auto tp = distTupleVec[0];

        auto p1 = std::get<1>(tp);
        auto p2 = std::get<2>(tp);

        EleInterInfo eleInterInfo;
        eleInterInfo.dist = std::get<0>(tp);
        eleInterInfo.p1 = p1;
        eleInterInfo.p2 = p2;

        eleInterInfo.subId1 = GeoUtility::samePoint(p1, fp1) ? 0 : origPtCount1 - 1;
        eleInterInfo.subId2 = GeoUtility::samePoint(p2, fp2) ? 0 : origPtCount2 - 1;

        return eleInterInfo;
    }

    if (!checkMidPtOfOpenPolyline1 && checkMidPtOfOpenPolyline2)
    {
        auto pts = pPoly2->GetPts();

        auto tp = GeoUtility::twoPtsToPointsDist(fp1, lp1, pts);

        int id1 = std::get<1>(tp);
        int id2 = std::get<2>(tp);

        EleInterInfo eleInterInfo;
        eleInterInfo.dist = std::get<0>(tp);
        eleInterInfo.p1 = id1 == 0 ? fp1 : lp1;
        eleInterInfo.p2 = std::get<3>(tp);
        eleInterInfo.subId1 = id1 == 0 ? 0 : origPtCount1 - 1;
        eleInterInfo.subId2 = id2;

        return eleInterInfo;
    }

    if (checkMidPtOfOpenPolyline1 && !checkMidPtOfOpenPolyline2)
    {
        auto pts = pPoly1->GetPts();

        auto tp = GeoUtility::twoPtsToPointsDist(fp2, lp2, pts);

        int id1 = std::get<1>(tp);
        int id2 = std::get<2>(tp);

        EleInterInfo eleInterInfo;
        eleInterInfo.dist = std::get<0>(tp);
        eleInterInfo.p1 = std::get<3>(tp);
        eleInterInfo.p2 = id1 == 0 ? fp2 : lp2;
        eleInterInfo.subId1 = id2;
        eleInterInfo.subId2 = id1 == 0 ? 0 : origPtCount2 - 1;

        return eleInterInfo;
    }

    if (checkMidPtOfOpenPolyline1 && checkMidPtOfOpenPolyline2)
    {
        int nPt1 = pPoly1->GetPtListCount();
        int nPt2 = pPoly2->GetPtListCount();
        auto pts1 = pPoly1->GetPts();
        auto pts2 = pPoly2->GetPts();

        for (int i = 0; i < nPt1 - 1; i++)
        {
            auto p11 = pts1[i];
            auto p12 = pts1[i + 1];

            for (int j = 0; j < nPt2 - 1; j++)
            {
                auto p21 = pts2[j];
                auto p22 = pts2[j + 1];

                if (auto maybeInfo = calcSegsDist(p11, p12, p21, p22))
                {
                    auto info = maybeInfo.value();
                    if (info.dist < minDist)
                    {
                        minDist = info.dist;

                        EleInterInfo eleInterInfo;
                        eleInterInfo.dist = minDist;
                        eleInterInfo.p1 = info.p1;
                        eleInterInfo.p2 = info.p2;
                        eleInterInfo.subId1 = i;
                        eleInterInfo.subId2 = j;

                        maybeEleInterInfo = eleInterInfo;
                    }
                }
            }
        }

        return maybeEleInterInfo;
    }

    return maybeEleInterInfo;
}

std::optional<EleInterInfo> BusinessUtility::calcArcCircleDist(ElementArc* pArc, MxCirclePtr pCircle)
{
    std::optional<EleInterInfo> maybeEleInterInfo;

    if (!pArc || !pCircle)
    {
        return maybeEleInterInfo;
    }

    auto pc1 = pArc->getCenter();
    auto ps1 = pArc->getStart();
    auto pe1 = pArc->getEnd();
    auto r1 = pArc->getRadius();
    auto ccw1 = pArc->getCCW();

    auto ps2 = pCircle->getStart();
    auto pc2 = pCircle->getCenter();
    auto r2 = pCircle->getRadius();

    // cocentric
    if (GeoUtility::samePoint(pc1, pc2))
    {
        MxPoint dir{ ps1.x() - pc1.x(), ps1.y() - pc1.y() };
        MxPoint ptOnCirlce = GeoUtility::extendPt(pc1, dir, r2);

        EleInterInfo info;
        info.dist = abs(r1 - r2);
        info.p1 = ps1;
        info.p2 = ptOnCirlce;
        info.subId1 = -1;
        info.subId2 = -1;

        maybeEleInterInfo = info;
        return maybeEleInterInfo;
    }

    // disjoint
    double pc2pcDist = GeoUtility::ptToPtDist(pc1, pc2);
    if (pc2pcDist > r1 + r2)
    {
        double dist;
        MxPoint ptOnArc;
        MxPoint ptOnCircle;

        calcArcCircleDistNoInter(ps1, pe1, pc1, r1, ccw1, ps2, pc2, r2, ptOnArc, ptOnCircle, dist);
        EleInterInfo info;
        info.dist = dist;
        info.p1 = ptOnArc;
        info.p2 = ptOnCircle;
        info.subId1 = -1;
        info.subId2 = -1;

        maybeEleInterInfo = info;
        return maybeEleInterInfo;
    }

    if (pc2pcDist < r1 + r2)
    {
        MxPoint interPt1;
        MxPoint interPt2;
        EdgeRel rel = GeoUtility::calcArcCircleRel(ps1, pe1, pc1, r1, ccw1, ps2, pc2, r2, interPt1, interPt2);

        if (rel == EdgeRel::EDGE_REL_DISJOINT)
        {
            double dist;
            MxPoint ptOnArc;
            MxPoint ptOnCircle;

            calcArcCircleDistNoInter(ps1, pe1, pc1, r1, ccw1, ps2, pc2, r2, ptOnArc, ptOnCircle, dist);
            EleInterInfo info;
            info.dist = dist;
            info.p1 = ptOnArc;
            info.p2 = ptOnCircle;
            info.subId1 = -1;
            info.subId2 = -1;

            maybeEleInterInfo = info;
            return maybeEleInterInfo;
        }
        else if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE ||
            rel == EdgeRel::EDGE_REL_INTERSECT_TWO)
        {
            EleInterInfo info;

            info.dist = 0;
            info.p1 = interPt1;
            info.p2 = interPt1;
            info.subId1 = -1;
            info.subId2 = -1;

            return info;
        }
    }

    return maybeEleInterInfo;
}

std::optional<PtToPtInfo> BusinessUtility::calcSegsDist(const MxPoint& p11, const MxPoint& p12, const MxPoint& p21,
    const MxPoint& p22)
{
    std::vector<std::tuple<double, MxPoint, MxPoint>> distTupleVec;

    MxPoint nearestPt1;
    double arcToSegDist1;
    if (GeoUtility::calcFootOnSeg(p11, p21, p22, nearestPt1, arcToSegDist1))
    {
        distTupleVec.push_back({ arcToSegDist1, p11, nearestPt1 });
    }

    MxPoint nearestPt2;
    double arcToSegDist2;
    if (GeoUtility::calcFootOnSeg(p12, p21, p22, nearestPt2, arcToSegDist2))
    {
        distTupleVec.push_back({ arcToSegDist2, p12, nearestPt2 });
    }

    MxPoint nearestPt3;
    double arcToSegDist3;
    if (GeoUtility::calcFootOnSeg(p21, p11, p12, nearestPt3, arcToSegDist3))
    {
        distTupleVec.push_back({ arcToSegDist3, nearestPt3, p21 });
    }

    MxPoint nearestPt4;
    double arcToSegDist4;
    if (GeoUtility::calcFootOnSeg(p22, p11, p12, nearestPt4, arcToSegDist4))
    {
        distTupleVec.push_back({ arcToSegDist3, nearestPt4, p22 });
    }

    double d1 = GeoUtility::ptToPtDist(p11, p21);
    double d2 = GeoUtility::ptToPtDist(p11, p22);

    double d3 = GeoUtility::ptToPtDist(p12, p21);
    double d4 = GeoUtility::ptToPtDist(p12, p22);

    distTupleVec.push_back({ d1, p11, p21 });
    distTupleVec.push_back({ d2, p11, p22 });
    distTupleVec.push_back({ d3, p12, p21 });
    distTupleVec.push_back({ d4, p12, p22 });

    std::sort(distTupleVec.begin(), distTupleVec.end(), [](auto& tp1, auto& tp2)
        {
            return std::get<0>(tp1) < std::get<0>(tp2);
        });

    auto tp = distTupleVec[0];
    PtToPtInfo info{ std::get<0>(tp), std::get<1>(tp), std::get<2>(tp) };
    return info;
}

// pre-condition: seg don't intersect arc
std::optional<EleInterInfo> BusinessUtility::calcSegArcDist(const MxPoint& pt1, const MxPoint& pt2,
    const MxPoint& ps, const MxPoint& pe, const MxPoint& pc,
    bool ccw, int r)
{
    std::vector<EleInterInfo> interInfoVec;

    // 1. seg to arc
    std::pair<double, MxPoint> distPair1 = GeoUtility::ptToArcDist(pt1, ps, pe, pc, ccw, r);
    std::pair<double, MxPoint> distPair2 = GeoUtility::ptToArcDist(pt2, ps, pe, pc, ccw, r);
    interInfoVec.push_back({ distPair1.first, pt1, distPair1.second, -1, -1 });
    interInfoVec.push_back({ distPair2.first, pt2, distPair2.second, -1, -1 });

    // 2. arc endpoints to seg
    MxPoint nearestPt1;
    double arcToSegDist1;
    bool on1 = GeoUtility::calcFootOnSeg(ps, pt1, pt2, nearestPt1, arcToSegDist1);
    if (on1)
    {
        interInfoVec.push_back({ arcToSegDist1, nearestPt1, ps, -1, -1 });
    }

    MxPoint nearestPt2;
    double arcToSegDist2;
    bool on2 = GeoUtility::calcFootOnSeg(pe, pt1, pt2, nearestPt2, arcToSegDist2);
    if (on2)
    {
        interInfoVec.push_back({ arcToSegDist2, nearestPt2, pe, -1, -1 });
    }

    // 3. pc to seg
    MxPoint nearestPt;
    double pcToSegDist;
    bool onSeg = GeoUtility::calcFootOnSeg(pc, pt1, pt2, nearestPt, pcToSegDist);
    if (onSeg)
    {
        bool bPtInArcRange = GeoUtility::isPtInArcRange(nearestPt, ps, pe, pc, ccw, r);

        if (bPtInArcRange)
        {
            MxPoint dir{ nearestPt.x() - pc.x(), nearestPt.y() - pc.y() };
            MxPoint ptOnArc = GeoUtility::extendPt(pc, dir, r);

            interInfoVec.push_back({ pcToSegDist - r, nearestPt, ptOnArc, -1, -1 });
        }
    }

    if (interInfoVec.size() > 0)
    {
        std::sort(interInfoVec.begin(), interInfoVec.end(), [](auto& info1, auto& info2)
            {
                return info1.dist < info2.dist;
            });

        return { interInfoVec.at(0) };
    }

    return nullopt;
}

std::optional<EleInterInfo> BusinessUtility::calcSegCircleDist(const MxPoint& pt1, const MxPoint& pt2,
    const MxPoint& pc, int r)
{
    double d1 = GeoUtility::ptToPtDist(pt1, pc);
    double d2 = GeoUtility::ptToPtDist(pt2, pc);

    if ((d1 < r && d2 > r) || (d2 < r && d1 > r))
    {
        MxPoint interPt1;
        MxPoint interPt2;
        EdgeRel rel = GeoUtility::calcSegCircleRel(pt1, pt2, pc, r, interPt1, interPt2);

        if (rel == EdgeRel::EDGE_REL_INTERSECT_ONE)
        {
            EleInterInfo info;

            info.dist = 0;
            info.p1 = interPt1;
            info.p2 = interPt1;
            info.subId1 = -1;
            info.subId2 = -1;

            return info;
        }

        return std::nullopt;
    }

    if (d1 < r && d2 < r)
    {
        double d1 = GeoUtility::ptToPtDist(pt1, pc);
        double d2 = GeoUtility::ptToPtDist(pt2, pc);

        MxPoint nearPt = d1 > d2 ? pt1 : pt2;
        MxPoint dir{ nearPt.x() - pc.x(), nearPt.y() - pc.y() };
        MxPoint ptOnArc = GeoUtility::extendPt(pc, dir, r);

        EleInterInfo info;

        info.dist = r - std::max(d1, d2);
        info.p1 = nearPt;
        info.p2 = ptOnArc;
        info.subId1 = -1;
        info.subId2 = -1;

        return info;
    }

    if (d1 > r && d2 > r)
    {
        std::vector<std::pair<double, MxPoint>> distPtPairs;

        double d1 = GeoUtility::ptToPtDist(pt1, pc);
        double d2 = GeoUtility::ptToPtDist(pt2, pc);

        distPtPairs.push_back({ d1, pt1 });
        distPtPairs.push_back({ d2, pt2 });

        MxPoint foot;
        double dist;
        bool ok = GeoUtility::calcFootOnSeg(pc, pt1, pt2, foot, dist);
        if (ok)
        {
            distPtPairs.push_back({ dist, foot });
        }

        sort(distPtPairs.begin(), distPtPairs.end(), [](auto& pr1, auto& pr2) { return pr1.first < pr2.first; });

        EleInterInfo info;

        auto nearPt = distPtPairs[0].second;
        MxPoint dir{ nearPt.x() - pc.x(), nearPt.y() - pc.y() };
        MxPoint ptOnArc = GeoUtility::extendPt(pc, dir, r);

        info.dist = distPtPairs[0].first;
        info.p1 = nearPt;
        info.p2 = ptOnArc;
        info.subId1 = -1;
        info.subId2 = -1;

        return info;
    }

    return nullopt;
}

std::optional<EleInterInfo> BusinessUtility::calcSegCircleDist(const MxPoint& arcPS, const MxPoint& arcPE,
    const MxPoint& arcPC, int arcR, bool ccw,
    const MxPoint& pc, int r)
{
    return std::optional<EleInterInfo>();
}

std::vector<ElementPolyline*> BusinessUtility::explodePolyline(ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return {};
    }

    std::vector<ElementPolyline*> results;

    int nPt = pPolyline->GetPtListCount();

    for (int i = 1; i < nPt; i++)
    {
        auto p1 = pPolyline->GetPtListNode(i - 1);
        auto p2 = pPolyline->GetPtListNode(i);

        auto pPoly = new ElementPolyline();
        pPoly->AddPoint(p1);
        pPoly->AddPoint(p2);

        results.push_back(pPoly);
    }

    return results;
}

std::vector<Curve*> BusinessUtility::explodeCurve(Curve* pCurve)
{
    if (!pCurve)
    {
        return {};
    }

    cancelTech(pCurve);

    int nLayer = pCurve->getLayer();

    std::vector<Curve*> results;

    auto eles = pCurve->GetEleList();
    int n = eles.size();

    if (n == 1)
    {
        auto pEle = pCurve->GetEleListNode(0);
        if (pEle->getElementType() != ELEMENT_POLYLINE)
        {
            return {};
        }
    }

    for (int i = 0; i < n; i++)
    {
        auto pEle = eles.at(i);

        if (pEle->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

            if (pPolyline)
            {
                std::vector<ElementPolyline*> polys = explodePolyline(pPolyline);
                for (auto pPoly : polys)
                {
                    auto pCurve = new Curve();
                    pCurve->append(pPoly);

                    results.push_back(pCurve);
                }
            }
        }
        else
        {
            auto pCurve = new Curve();
            pCurve->append(pEle);

            results.push_back(pCurve);
        }
    }

    // set layer (color)
    for (auto pCrv : results)
    {
        pCrv->setLayer(nLayer);
    }

    return results;
}

bool BusinessUtility::cancelTech(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    std::vector<CDraw*> curves{ pCurve };
    clearRingCut(curves);

    seal(curves);

    return true;
}

bool BusinessUtility::hasTech(Curve* pCurve, ELEMENT_TECHTYPE tech, bool checkOnCompEles)
{
    if (!pCurve)
    {
        LOG_WARNING("pCurve is null in hasTech");
        return false;
    }

    QList<ElementBase*> eles;

    if (checkOnCompEles)
    {
        auto compEles = pCurve->getCompensateList();

        if (!compEles.empty())
        {
            eles = compEles;
        }
    }
    else
    {
        eles = pCurve->GetEleList();
    }

    auto iter = std::find_if(eles.begin(), eles.end(),
        [tech](ElementBase* pEle) { return tech == pEle->getTechType(); });

    return iter != eles.end();
}

// whether there is ringcut, overcut, undercut, micro link, leadin, leadout
bool BusinessUtility::hasTech(Curve* pCurve)
{
    if (!pCurve)
    {
        LOG_WARNING("pCurve is null in hasTech");
        return false;
    }

    // leadin, leadout
    auto [hasLeadIns, hasLeadOuts] = hasLeadEdges(pCurve);
    if (hasLeadIns || hasLeadOuts)
    {
        return true;
    }

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();
    
    if (nEle == 0) {
        LOG_WARNING("hasTech: curve has no elements");
        return false;
    }

    // ringcut
    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);
        if (!pEle) { 
            LOG_ERROR("Null element at index " << i << " in hasTech");
            continue; 
        }

        if (pEle->getElementType() == ELEMENT_ARC && pEle->getTechType() == TECH_RING_CUT)
        {
            return true;
        }
    }

    // overcut
    if (hasTech(pCurve, TECH_OVERCUT))
    {
        return true;
    }

    // undercut
    if (hasTech(pCurve, TECH_UNDERCUT))
    {
        return true;
    }

    // micro link
    if (hasTech(pCurve, TECH_MICRO))
    {
        return true;
    }

    return false;
}

bool BusinessUtility::hasTech(ElementBase* pEle)
{
    if (!pEle)
    {
        LOG_WARNING("pEle is null in hasTech");
        return false;
    }

#if 0
    bool hasLeadIns = false;
    bool hasLeadOuts = false;

    if (!hasLeadIns)
    {
        auto leadInEles = pEle->getLeadInElements();
        hasLeadIns = leadInEles.size() > 0;
        if (hasLeadIns)
        {
            return true;
        }
    }

    if (!hasLeadOuts)
    {
        auto leadOutEles = pEle->getLeadOutElements();
        hasLeadOuts = leadOutEles.size() > 0;

        if (hasLeadOuts)
        {
            return true;
        }
    }
#endif

    auto techType = pEle->getTechType();
    if (techType != TECH_NONE && techType != TECH_MOVE && techType != TECH_COMPENSATE)
    {
        return true;
    }

    return false;
}

int BusinessUtility::hasTechOnCompOrNormal(Curve* pCurve, ELEMENT_TECHTYPE tech)
{
    if (!pCurve)
    {
        return -1;
    }

    QList<ElementBase*> eles;

    auto compEles = pCurve->getCompensateList();
    bool hasComp = !compEles.empty();
    if (hasComp)
    {
        eles = compEles;
    }
    else
    {
        eles = pCurve->GetEleList();
    }

    auto iter = std::find_if(eles.begin(), eles.end(),
        [tech](ElementBase* pEle) { return tech == pEle->getTechType(); });

    bool hasTech = iter != eles.end();

    if (hasComp)
    {
        return hasTech ? -1 : 0;
    }

    return hasTech ? 1 : 0;
}

bool BusinessUtility::calcTech(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param,
    bool useTechFromCurve)
{
    if (!pCurve)
    {
        return false;
    }

    // prepare parameters
    RingCutParam ringCutParameter{};
    bool hasRingCut = (useTechFromCurve && hasTech(pCurve, TECH_RING_CUT)) || param.hasRingCut;
    if (hasRingCut)
    {
        ringCutParameter = param.ringCutParam;
    }

    bool hasOverCut = (useTechFromCurve && hasTech(pCurve, TECH_OVERCUT)) || param.hasOverCut;
    bool hasGapCut = false;
    if (!hasOverCut)
    {
        hasGapCut = (useTechFromCurve && hasTech(pCurve, TECH_UNDERCUT)) || param.hasUnderCut;
    }

    CutHealParameter cutHealParameter{};
    if (hasOverCut || hasGapCut)
    {
        cutHealParameter.overCutLen = param.underOverCutParam.dOvercutLen;
        cutHealParameter.underCutLen = param.underOverCutParam.dGapcutLen;

        if (hasOverCut)
        {
            cutHealParameter.contourType = param.underOverCutParam.nOvercutTypeIndex;
        }
        else
        {
            cutHealParameter.contourType = param.underOverCutParam.nGapcutTypeIndex;
        }
    }

    // recover to prevent too short edges
    if (hasOverCut || hasGapCut)
    {
        QList<CDraw*> selectedShapes{ pCurve };
        seal(selectedShapes);
    }

    if (hasRingCut)
    {
        QList<CDraw*> selectedShapes{ pCurve };
        clearRingCut(selectedShapes);

        ringCut(allShapes, selectedShapes, ringCutParameter);
    }

    if (hasOverCut || hasGapCut)
    {
        QList<CDraw*> selectedShapes{ pCurve };
        if (hasGapCut)
        {
            underCut(allShapes, selectedShapes, cutHealParameter);
        }
        else if (hasOverCut)
        {
            overCut(allShapes, selectedShapes, cutHealParameter);
        }
    }

    return true;
}

bool BusinessUtility::calcTechForOffset(Curve* pCurve, const TechParameter& param, bool useTechFromCurve)
{
    if (!pCurve)
    {
        return false;
    }

    // 1. undercut & overcut
    bool hasOverCut = (useTechFromCurve && hasTech(pCurve, TECH_OVERCUT)) || param.hasOverCut;
    bool hasGapCut = false;
    if (!hasOverCut)
    {
        hasGapCut = (useTechFromCurve && hasTech(pCurve, TECH_UNDERCUT)) || param.hasUnderCut;
    }

    CutHealParameter cutHealParameter{};
    if (hasOverCut || hasGapCut)
    {
        cutHealParameter.overCutLen = param.underOverCutParam.dOvercutLen;
        cutHealParameter.underCutLen = param.underOverCutParam.dGapcutLen;

        if (hasOverCut)
        {
            cutHealParameter.contourType = param.underOverCutParam.nOvercutTypeIndex;
        }
        else
        {
            cutHealParameter.contourType = param.underOverCutParam.nGapcutTypeIndex;
        }
    }

    // recover to prevent too short edges
    if (hasOverCut || hasGapCut)
    {
        QList<CDraw*> selectedShapes{ pCurve };
        seal(selectedShapes);
    }

    if (hasOverCut || hasGapCut)
    {
        QList<CDraw*> allShapes;
        QList<CDraw*> selectedShapes{ pCurve };

        if (hasGapCut)
        {
            underCut(allShapes, selectedShapes, cutHealParameter);
        }
        else if (hasOverCut)
        {
            overCut(allShapes, selectedShapes, cutHealParameter);
        }
    }

    // 2. micro link
    //CurveOptm cvoptm;
    //auto microParam = param.microParam;
    //cvoptm.IAddMicroSetting(&microParam);
    //cvoptm.IAddMicro({ pCurve });

    // 3. lead in
    //m_CompensateList;

    // 4. ringcut
    std::vector<CDraw*> shapes{ pCurve };
    clearRingCut(shapes);

    return true;
}

std::pair<int, int> BusinessUtility::getOverUnderCutLen(Curve* pCurve)
{
    if (!pCurve)
    {
        return {};
    }

    std::pair<int, int> lenPair;
    int overCutLen = 0;
    int underCutLen = 0;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    QList<ElementBase*> resultElementList;
    QList<ElementBase*> toDelElementList;

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        if (TECH_OVERCUT == pEle->getTechType())
        {
            double len = GeoUtility::calcEdgeLen(pEle);
            overCutLen += static_cast<int>(len);
        }
        else if (TECH_UNDERCUT == pEle->getTechType())
        {
            double len = GeoUtility::calcEdgeLen(pEle);
            underCutLen += static_cast<int>(len);
        }
    }

    lenPair.first = overCutLen;
    lenPair.second = underCutLen;

    return lenPair;
}

std::optional<std::pair<ElementBase*, int>> BusinessUtility::getNextEle(Curve* pCurve, MxPoint pt)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    int n = pCurve->GetEleListCount();
    if (n == 0)
    {
        return std::nullopt;
    }

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < n; i++)
    {
        auto pEdge = eles.at(i);

        if (!pEdge)
        {
            return std::nullopt;
        }

        auto fp = pEdge->GetFirstPoint();

        if (GeoUtility::samePoint(fp, pt))
        {
            std::pair<ElementBase*, int> pr;
            pr.first = pEdge;
            pr.second = i;
            return pr;
        }
    }

    return std::nullopt;
}

std::optional<std::pair<ElementBase*, int>> BusinessUtility::getNextEle(MxPoint ps, MxPoint pe, Curve* pCurve,
    MxPoint pt, bool walkLeft)
{
    if (!pCurve)
    {
        return std::nullopt;
    }

    int n = pCurve->GetEleListCount();
    if (n == 0)
    {
        return std::nullopt;
    }

    std::vector<ElementBase*> relatedEdges;
    std::vector<int> relatedIds;

    auto eles = pCurve->GetEleList();

    for (int i = 0; i < n; i++)
    {
        auto pEdge = eles.at(i);

        if (!pEdge)
        {
            return std::nullopt;
        }

        auto fp = pEdge->GetFirstPoint();
        if (GeoUtility::samePoint(fp, pt))
        {
            relatedEdges.push_back(pEdge);
            relatedIds.push_back(i);
            continue;
        }

        auto lp = pEdge->GetLastPoint();
        if (GeoUtility::samePoint(lp, pt))
        {
            relatedEdges.push_back(pEdge);
            relatedIds.push_back(i);
        }
    }

    for (int i = 0; i < relatedEdges.size(); i++)
    {
        auto pEdge = relatedEdges[i];

        auto maybeExtendedPt = GeoUtility::extendALittle(pEdge, pt);
        if (maybeExtendedPt)
        {
            auto extendedPt = maybeExtendedPt.value();
            bool onLeft = GeoUtility::ptOnLineLeft(extendedPt, ps, pe);

            if (walkLeft == onLeft)
            {
                return std::make_pair(pEdge, i);
            }
        }
    }

    return std::nullopt;
}

std::pair<bool, bool> BusinessUtility::hasLeadEdges(Curve* pCurve)
{
    if (!pCurve)
    {
        return {};
    }

    bool hasLeadIns = false;
    bool hasLeadOuts = false;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        if (!hasLeadIns)
        {
            auto leadInEles = pEle->getLeadInElements();
            hasLeadIns = leadInEles.size() > 0;
        }

        if (!hasLeadOuts)
        {
            auto leadOutEles = pEle->getLeadOutElements();
            hasLeadOuts = leadOutEles.size() > 0;
        }

        if (hasLeadIns && hasLeadOuts)
        {
            break;
        }
    }

    return { hasLeadIns, hasLeadOuts };
}

std::vector<int> BusinessUtility::getLeadInIds(Curve* pCurve)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<int> ids;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        auto leadInEles = pEle->getLeadInElements();
        if (leadInEles.size() > 0)
        {
            ids.push_back(i);
        }
    }

    return ids;
}

std::vector<int> BusinessUtility::getLeadOutIds(Curve* pCurve)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<int> ids;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        auto leadOutEles = pEle->getLeadOutElements();
        if (leadOutEles.size() > 0)
        {
            ids.push_back(i);
        }
    }

    return ids;
}

bool BusinessUtility::deleteLeads(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    bool foundLead = false;

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    auto pFirstEle = pCurve->GetEleListFirst();
    auto pLastEle = pCurve->GetEleListLast();

    if (pFirstEle && pLastEle)
    {
        QList<ElementBase*> emptyList;

        pFirstEle->deleteLeadInElements();
        pFirstEle->deleteLeadOutElements();

        pFirstEle->setLeadInElements(emptyList);
        pFirstEle->setLeadOutElements(emptyList);
        pLastEle->setLeadInElements(emptyList);
        pLastEle->setLeadOutElements(emptyList);
    }

    return foundLead;
}

bool BusinessUtility::mirrorSegOnEdge(ElePolyPtr pSeg, ElementBase* pEdge)
{
    if (!pSeg || !pEdge)
    {
        return false;
    }

    int c = pSeg->GetPtListCount();
    if (c != 2)
    {
        return false;
    }

    auto segPS = pSeg->GetPtListNode(0);
    auto segPE = pSeg->GetPtListNode(1);

    if (pEdge->getElementType() == ELEMENT_POLYLINE)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(pEdge);
        auto segPS2 = pPolyline->GetPtListNode(0);
        auto segPE2 = pPolyline->GetPtListNode(1);

        MxPoint nearPt = GeoUtility::samePoint(segPE, segPS2) ? segPE2 : segPS2;
        MxPoint rotatedPt = GeoUtility::rotatePt90CW(nearPt, segPE);

        std::optional<MxPoint> maybeMirrorPt = mirrorPtBySeg(segPS, rotatedPt, segPE);
        if (maybeMirrorPt)
        {
            auto pt = maybeMirrorPt.value();
            pSeg->SetFirstPoint(pt);
            return true;
        }

        return false;
    }

    if (pEdge->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<ElementCircle*>(pEdge);
        if (!pCircle)
        {
            return false;
        }

        MxPoint pc = pCircle->getCenter();

        std::optional<MxPoint> maybeMirrorPt = mirrorPtBySeg(segPS, pc, segPE);
        if (maybeMirrorPt)
        {
            auto pt = maybeMirrorPt.value();
            pSeg->SetFirstPoint(pt);
            return true;
        }

        return false;
    }

    if (pEdge->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<ElementArc*>(pEdge);

        if (!pArc)
        {
            return false;
        }

        MxPoint pc = pArc->getCenter();

        std::optional<MxPoint> maybeMirrorPt = mirrorPtBySeg(segPS, pc, segPE);
        if (maybeMirrorPt)
        {
            auto pt = maybeMirrorPt.value();
            pSeg->SetFirstPoint(pt);

            return true;
        }

        return false;
    }

    //TODO other type ele

    return false;
}

std::optional<MxPoint> BusinessUtility::mirrorPtBySeg(MxPoint pt, ElePolyPtr pPolyline)
{
    if (!pPolyline)
    {
        return std::nullopt;
    }

    int c = pPolyline->GetPtListCount();
    if (c < 2)
    {
        return std::nullopt;
    }

    // take the first two pts
    auto segPS = pPolyline->GetPtListNode(0);
    auto segPE = pPolyline->GetPtListNode(1);

    return mirrorPtBySeg(pt, segPS, segPE);
}

std::optional<MxPoint> BusinessUtility::mirrorPtBySeg(MxPoint pt, MxPoint segPS, MxPoint segPE)
{
    double dist;
    MxPoint foot;

    bool ok = GeoUtility::calcFootOnLine(pt, segPS, segPE, foot, dist);
    if (!ok)
    {
        return std::nullopt;
    }

    return GeoUtility::mirror(pt, foot);
}

bool BusinessUtility::adjustCurveStartPoint(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param,
    int eleId, int nodeId, MxPoint pt, bool bReCalcTech)
{
    if (!pCurve)
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(eleId);

    // don't adjust curve start point on tech ele
    if (hasTech(pEle))
    {
        return false;
    }

    auto [success, toDelete, atTerminal, newEdges] = GeoUtility::adjustStartPoint(pEle, nodeId, pt);

    if (!success)
    {
        return false;
    }

    bool hasLeadIns = false;
    if (bReCalcTech)
    {
        auto leadInEles = pEle->getLeadInElements();
        hasLeadIns = leadInEles.size() > 0;
    }

    if (toDelete)
    {
        pCurve->RemoveOneEleList(pEle);

        for (int i = 0; i < newEdges.size(); i++)
        {
            auto e = newEdges[i];
            pCurve->InsertEleList(eleId + i, e);
        }

        auto eles = pCurve->GetEleList();
        pCurve->ClearEleList();

        int s = eles.size();
        for (int i = 0; i < s; i++)
        {
            auto ele = eles[(eleId + 1 + i) % s];
            pCurve->append(ele);
        }

        delete pEle;
    }
    // adjust start point only, no deletion, no split.
    else
    {
        if (-1 == atTerminal)
        {
            return false;
        }

        int s = pCurve->GetEleListCount();
        int startIdx = (0 == atTerminal) ? eleId : (eleId + 1) % s;

        auto eles = pCurve->GetEleList();
        if (eles.size() > 1)
        {
            pCurve->ClearEleList();

            for (int i = 0; i < s; i++)
            {
                auto ele = eles[(startIdx + i) % s];
                pCurve->append(ele);
            }
        }
    }

    auto eles = pCurve->GetEleList();
    for (auto ele : eles)
    {
        ele->ClearLeaderLine();
    }

    calcTech(pCurve, allShapes, param);

    return true;
}

bool BusinessUtility::adjustCurveStartPoint(Curve* pCurve, QList<CDraw*>& allShapes,
    const TechParameter& param, int eleId, int nodeId, MxPoint pt1, MxPoint pt2,
    bool bReCalcTech)
{
    if (!pCurve)
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(eleId);

    // don't adjust curve start point on tech ele
    if (hasTech(pEle))
    {
        return false;
    }

    bool bReCalcTechLocal = false;
    bool ok = adjustCurveStartPoint(pCurve, allShapes, param, eleId, nodeId, pt2, bReCalcTechLocal);
    if (!ok)
    {
        return false;
    }

    if (!bReCalcTech)
    {
        return true;
    }

    calcTech(pCurve, allShapes, param);

    auto eles = pCurve->GetEleList();
    int nEle = eles.size();

    // add lead in (seg)
    int newLeadInEleId = -1;
    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        auto fp = pEle->GetFirstPoint();
        if (!GeoUtility::samePoint(pt2, fp))
        {
            continue;
        }

        // clear current lead in elements, set segment as new lead in
        auto pPolyline = new ElementPolyline();
        pPolyline->AddPoint(pt1);
        pPolyline->AddPoint(pt2);
        QList<ElementBase*> newList{ pPolyline };
        pEle->setLeadInElements(newList);
        newLeadInEleId = i;

        break;
    }

    // remove old lead in eles
    if (newLeadInEleId >= 0)
    {
        for (int i = 0; i < nEle; i++)
        {
            if (i == newLeadInEleId)
            {
                continue;
            }

            auto pEle = eles.at(i);

            if (pEle->HasLeadEdges())
            {
                pEle->ClearLeaderLine();
            }
        }
    }

    // for seg lead in
    auto tech = pCurve->getFiberLaserTech();
    tech.m_sBitLeadLineFunc = 41311;
    pCurve->setFiberLaserTech(tech);

    return true;
}

bool BusinessUtility::reverseCurveWithTech(Curve* pCurve, QList<CDraw*>& allShapes, const TechParameter& param,
    bool useTechFromCurve)
{
    if (!pCurve)
    {
        return false;
    }

    if ((useTechFromCurve && !param.hasTech) || !hasTech(pCurve))
    {
        GeoUtility::reverseCurve(pCurve);
        return true;
    }

    auto [hasLeadIns, hasLeadOuts] = hasLeadEdges(pCurve);
    bool hasUnderCut = hasTech(pCurve, TECH_UNDERCUT);
    bool hasOverCut = hasTech(pCurve, TECH_OVERCUT);
    bool hasRingCut = hasTech(pCurve, TECH_RING_CUT);

    useTechFromCurve = false;
    TechParameter localParam = param;
    localParam.hasLeadIn = hasLeadIns;
    localParam.hasLeadOut = hasLeadOuts;
    localParam.hasUnderCut = hasUnderCut;
    localParam.hasOverCut = hasOverCut;
    localParam.hasRingCut = hasRingCut;

    bool hasSegLeadIn = false;
    if (hasLeadIns)
    {
        std::vector<int> ids = getLeadInIds(pCurve);

        for (auto id : ids)
        {
            auto pEle = pCurve->GetEleListNode(id);
            pEle->deleteLeadInElements();
        }
    }

    bool hasSegLeadOut = false;
    if (hasLeadOuts)
    {
        std::vector<int> ids = getLeadOutIds(pCurve);

        for (auto id : ids)
        {
            auto pEle = pCurve->GetEleListNode(id);
            pEle->deleteLeadOutElements();
        }
    }

    cancelTech(pCurve);

    GeoUtility::reverseCurve(pCurve);

    MxPoint pt1;
    MxPoint pt2;
    if (hasSegLeadIn)
    {
        auto pEle = pCurve->GetEleListNode(0);
        auto leadInEles = pEle->getLeadInElements();
        if (leadInEles.size() == 1)
        {
            auto pLeadInEle = leadInEles.at(0);
            auto pPolyline = dynamic_cast<ElePolyPtr>(pLeadInEle);

            if (pPolyline)
            {
                int c = pPolyline->GetPtListCount();
                if (c == 2)
                {
                    pt1 = pPolyline->GetPtListNode(0);
                    pt2 = pPolyline->GetPtListNode(1);
                }
            }
        }
    }

    calcTech(pCurve, allShapes, localParam, useTechFromCurve);

    // undercut may delete lead in, so we set seg lead in.
    if (hasSegLeadIn)
    {
        auto pEle = pCurve->GetEleListNode(0);

        auto leadInEles = pEle->getLeadInElements();
        if (leadInEles.size() == 1)
        {
            auto pLeadInEle = leadInEles.at(0);
            auto pPolyline = dynamic_cast<ElePolyPtr>(pLeadInEle);

            if (pPolyline)
            {
                int c = pPolyline->GetPtListCount();
                if (c == 0)
                {
                    pPolyline->AddPoint(pt1);
                    pPolyline->AddPoint(pt2);
                }
            }
        }
    }

    if (false)
    {
        auto [hasLeadIns, hasLeadOuts] = hasLeadEdges(pCurve);
        bool hasUnderCut = hasTech(pCurve, TECH_UNDERCUT);
        bool hasOverCut = hasTech(pCurve, TECH_OVERCUT);
        bool hasRing = hasTech(pCurve, TECH_RING_CUT);
        int a = 1;
    }

    return true;
}

bool BusinessUtility::reverseDrawWithTech(CDraw* pDrawing, QList<CDraw*>& allShapes, const TechParameter& param,
    bool useTechFromCurve)
{
    if (!pDrawing)
    {
        return false;
    }

    DCurves curves = GeoUtility::explode(pDrawing);

    for (auto pCurve : curves)
    {
        reverseCurveWithTech(pCurve, allShapes, param, useTechFromCurve);
    }

    return true;
}

bool BusinessUtility::isPt(ElePolyPtr pPolyline)
{
    if (!pPolyline)
    {
        return false;
    }

    if (pPolyline && pPolyline->GetPtListCount() == 2)
    {
        auto pt1 = pPolyline->GetPtListNode(0);
        auto pt2 = pPolyline->GetPtListNode(1);

        if (GeoUtility::samePoint(pt1, pt2))
        {
            return true;
        }
    }

    return false;
}

bool BusinessUtility::isInShape(CDraw* pDraw1, CDraw* pDraw2)
{
    if (!pDraw1 || !pDraw2)
    {
        return false;
    }

    auto type = pDraw2->getDrawType();

    if (DRAWTYPE_CURVE == type)
    {
        return pDraw1 == pDraw2;
    }

    DCurves curves = GeoUtility::explode(pDraw2);

    return std::find(curves.begin(), curves.end(), pDraw1) != curves.end();
}

std::vector<MPoint> BusinessUtility::curveToPoints(Curve* pCurve, bool toCCW, int tol)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<std::vector<MPoint>> ptsVec = toPoints(pCurve);
    if (ptsVec.size() == 0)
    {
        return {};
    }

    int n = 0;
    for (auto pts : ptsVec)
    {
        n += pts.size();
    }

    std::vector<MPoint> pts;
    pts.reserve(n);
    for (auto tmpPts : ptsVec)
    {
        pts.insert(pts.end(), std::make_move_iterator(tmpPts.begin()), std::make_move_iterator(tmpPts.end()));
    }

    if (toCCW && GeoUtility::isEdgeChainCCW(pCurve))
    {
        std::reverse(pts.begin(), pts.end());
    }

    return pts;
}

std::vector<std::vector<MPoint>> BusinessUtility::pieceToPoints(CDraw* pDraw, bool closedOnly, bool toCCW, int tol)
{
    if (!pDraw)
    {
        return {};
    }

    std::vector<std::vector<MPoint>> results;

    auto pPiece = dynamic_cast<CPiece*>(pDraw);
    if (pPiece)
    {
        for (int i = 0; i < pPiece->m_CurveList.size(); i++)
        {
            auto pDraw = pPiece->m_CurveList[i];
            auto pCurve = dynamic_cast<Curve*>(pDraw);
            if (!pCurve)
            {
                continue;
            }

            if (closedOnly && !GeoUtility::isClosedCurve(pCurve))
            {
                continue;
            }

            auto pts = curveToPoints(pCurve, toCCW, tol);
            results.push_back({ pts });
        }
    }

    return results;
}

std::vector<std::vector<MPoint>> BusinessUtility::toPoints(Curve* pCurve, bool useOriginList, bool closedOnly, bool toCCW, int tol, 
    bool ignoreShortArcInClosedCurve, bool ignoreTechEdge)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<std::vector<MPoint>> results;

    if (pCurve->GetEleListCount() == 0)
    {
        return results;
    }

    bool bClosed = isClosed(pCurve);

    auto removeDuplicatedEndPt = [](std::vector<MPoint>& pts)
        {
            if (pts.size() > 2)
            {
                auto fp = pts.front();
                auto lp = pts.back();

                if (GeoUtility::samePoint(fp, lp))
                {
                    pts.pop_back();
                }
            }
        };

    auto arcToPoints = [&tol](ElementBase* pEle)
        {
            std::vector<MPoint> results;
            auto pArc = dynamic_cast<ElementArc*>(pEle);
            if (!pArc)
            {
                return results;
            }

            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            auto pc = pArc->getCenter();
            int r = pArc->getRadius();
            bool ccw = pArc->getCCW();

            auto pts = GeoUtility::arcToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), pe.x(), pe.y(), ccw, tol);
            return pts;
        };

    MPoint lastPt;

    auto origEles = pCurve->getOrigList();
    QList<ElementBase*> eles = useOriginList && !origEles.empty() ? origEles : pCurve->GetEleList();
    int nEle = eles.size();

    for (int i = 0; i < nEle; i++)
    {
        auto pEle = eles.at(i);

        if (ignoreTechEdge)
        {
            auto techType = pEle->getTechType();
            if (TECH_RING_CUT == techType || TECH_OVERCUT == techType)
            {
                continue;
            }
        }

        if (i > 0 && results.size() > 0 && results[0].size() > 0)
        {
            lastPt = results.back().back();
        }

        if (pEle->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(pEle);

            if (pPolyline)
            {
                if (auto maybePtPair = toVerticalLine(pPolyline))
                {
                    auto ptPair = maybePtPair.value();
                    results.push_back({ ptPair.first, ptPair.second });
                }
                else if (auto maybePtPair = toHorizontalLine(pPolyline))
                {
                    auto ptPair = maybePtPair.value();
                    results.push_back({ ptPair.first, ptPair.second });
                }
                else
                {
                    auto ptsQVec = pPolyline->GetPts();
                    auto pts = ptsQVec.toStdVector();
                    removeDuplicatedEndPt(pts);

                    if (i > 0 && pts.size() > 0)
                    {
                        if (GeoUtility::samePoint(pts[0], lastPt))
                        {
                            pts[0] = lastPt;
                        }
                    }

                    results.push_back(std::move(pts));
                }
            }
        }

        else if (pEle->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<EleArcPtr>(pEle);
            if (pArc)
            {
                bool bIgnored = false;

                double tolPtToArc = g_tol_10;

                if (bClosed && ignoreShortArcInClosedCurve)
                {
                    auto ps = pArc->getStart();
                    auto pe = pArc->getEnd();

                    int psx = ps.x();
                    int psy = ps.y();
                    int pex = pe.x();
                    int pey = pe.y();

                    int deltaX = abs(psx - pex);
                    int deltaY = abs(psy - pey);

                    if (deltaX < tolPtToArc && deltaY < tolPtToArc)
                    {
                        bIgnored = true;
                    }
                }

                if (GeoUtility::isShortMinorArc(pArc, tolPtToArc))
                {
                    int a = 1;
                }

                if (!bIgnored)
                {
                    auto pts = GeoUtility::arcToPointsStdByTol(pArc, tolPtToArc);

                    if (i > 0 && pts.size() > 0)
                    {
                        if (GeoUtility::samePoint(pts[0], lastPt))
                        {
                            pts[0] = lastPt;
                        }
                    }

                    results.push_back(std::move(pts));
                }
            }
        }

        else if (pEle->getElementType() == ELEMENT_ELLIPSE)
        {
            auto pEllipse = dynamic_cast<ElementEllipse*>(pEle);
            if (!pEllipse)
            {
                return results;
            }

            int nSize = pEllipse->getArcCount();
            QList<ElementBase*> arcs = pEllipse->getArcList();

            for (int j = 0; j < nSize; j++)
            {
                auto pLocalEle = arcs[j];
                auto pts = arcToPoints(pLocalEle);

                if (j > 0 && pts.size() > 0)
                {
                    if (GeoUtility::samePoint(pts[0], lastPt))
                    {
                        pts[0] = lastPt;
                    }
                }

                lastPt = pts.back();

                results.push_back(std::move(pts));
            }
        }

        else if (pEle->getElementType() == ELEMENT_CIRCLE)
        {
            auto pCircle = dynamic_cast<ElementCircle*>(pEle);
            if (!pCircle)
            {
                return results;
            }

            auto pc = pCircle->getCenter();
            int r = pCircle->getRadius();
            bool ccw = pCircle->getCCW();
            auto ps = pCircle->getStart();

            auto pts = GeoUtility::circleToPointsByTol(pc.x(), pc.y(), r, ps.x(), ps.y(), ccw, tol);

            removeDuplicatedEndPt(pts);

            if (i > 0 && pts.size() > 0)
            {
                if (GeoUtility::samePoint(pts[0], lastPt))
                {
                    pts[0] = lastPt;
                }
            }

            results.push_back(std::move(pts));
        }
    }

    if (toCCW && GeoUtility::isEdgeChainCCW(pCurve))
    {
        std::reverse(results.begin(), results.end());
    }

    for (auto& pts : results)
    {
        pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
    }

    return results;
}

std::vector<std::vector<std::vector<MPoint>>> BusinessUtility::toPoints(CDraw* pDraw, bool closedOnly, bool toCCW,
    int tol, bool ignoreShortArcInClosedCurve)
{
    if (!pDraw)
    {
        return {};
    }

    std::vector<std::vector<std::vector<MPoint>>> results;

    auto removeDuplicatedPts = [](std::vector<std::vector<std::vector<MPoint>>>& ptsVecVec)
        {
            for (auto& ptsVec : ptsVecVec)
            {
                for (auto& pts : ptsVec)
                {
                    pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
                }
            }
        };

    if (DRAWTYPE_GROUP == pDraw->getDrawType())
    {
        auto pGroup = dynamic_cast<CGroup*>(pDraw);
        if (pGroup)
        {
            auto groupList = pGroup->getGroupList();
            for (auto pDrawing : groupList)
            {
                if (DRAWTYPE_GROUP == pDrawing->getDrawType())
                {
                    continue; // TODO
                }

                if (DRAWTYPE_CURVE == pDrawing->getDrawType())
                {
                    auto pCurve = dynamic_cast<Curve*>(pDrawing);
                    if (pCurve)
                    {
                        auto pts = curveToPoints(pCurve, toCCW, tol);
                        results.push_back({ pts });
                    }
                }
                else if (DRAWTYPE_PIECE == pDrawing->getDrawType())
                {
                    auto ptsMatrix = pieceToPoints(pDrawing, closedOnly, toCCW, tol);
                    results.push_back(std::move(ptsMatrix));
                }
            }
        }

        removeDuplicatedPts(results);
        return results;
    }

    if (DRAWTYPE_CURVE == pDraw->getDrawType())
    {
        auto pCurve = dynamic_cast<Curve*>(pDraw);
        if (pCurve)
        {
            auto pts = curveToPoints(pCurve, toCCW, tol);
            results.push_back({ pts });
        }

        removeDuplicatedPts(results);
        return results;
    }

    if (DRAWTYPE_PIECE == pDraw->getDrawType())
    {
        auto ptsMatrix = pieceToPoints(pDraw, closedOnly, toCCW, tol);
        results.push_back(std::move(ptsMatrix));

        removeDuplicatedPts(results);
        return results;
    }

    return results;
}

std::vector<ElePolyPtr> BusinessUtility::toPolylines(Curve* pCurve, bool toCCW, int tol)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<ElePolyPtr> polylines;

    std::vector<std::vector<MPoint>> ptsList = toPoints(pCurve, tol);
    for (auto& pts : ptsList)
    {
        auto pPoly = new ElementPolyline();
        QVector<MPoint> qVec = QVector<MPoint>::fromStdVector(pts);
        pPoly->SetPtList(qVec);

        polylines.push_back(pPoly);
    }

    return polylines;
}

bool BusinessUtility::isClosed(CDraw* pDraw)
{
    if (!pDraw)
    {
        return false;
    }

    if (DRAWTYPE_CIRCLE == pDraw->getDrawType())
    {
        return true;
    }

    if (DRAWTYPE_ELLIPSE == pDraw->getDrawType())
    {
        return true;
    }

    if (DRAWTYPE_CURVE == pDraw->getDrawType())
    {
        auto pCurve = dynamic_cast<Curve*>(pDraw);
        if (!pCurve)
        {
            return false;
        }

        MPoint ps = pCurve->GetFirstPoint();
        MPoint pe = pCurve->GetLastPoint();
        return GeoUtility::samePoint(ps, pe);
    }

    if (DRAWTYPE_PIECE == pDraw->getDrawType())
    {
        auto pPiece = dynamic_cast<CPiece*>(pDraw);
        if (!pPiece)
        {
            return false;
        }

        for (int i = 0; i < pPiece->m_CurveList.size(); i++)
        {
            auto pLocalDraw = pPiece->m_CurveList[i];
            auto pCurve = dynamic_cast<Curve*>(pLocalDraw);
            if (!pCurve)
            {
                return false;
            }

            if (!isClosed(pCurve))
            {
                return false;
            }
        }

        return true;
    }

    if (DRAWTYPE_GROUP == pDraw->getDrawType())
    {
        auto pGroup = dynamic_cast<CGroup*>(pDraw);
        if (!pGroup)
        {
            return false;
        }

        auto groupList = pGroup->getGroupList();
        for (auto pDrawing : groupList)
        {
            if (DRAWTYPE_GROUP == pDrawing->getDrawType())
            {
                continue; // TODO
            }

            if (!isClosed(pDrawing))
            {
                return false;
            }
        }

        return true;
    }

    return false;
}

std::vector<CDraw*> BusinessUtility::getClosedShapes(std::vector<CDraw*>& shapes)
{
    std::vector<CDraw*> closedShapes;

    std::copy_if(shapes.begin(), shapes.end(), std::back_inserter(closedShapes), [](const CDraw* pShape)
        {
            return pShape->m_bClosed;
        });

    return closedShapes;
}

std::pair<bool, std::vector<Curve*>> BusinessUtility::offset(Curve* pCurve, int cornerType, bool asNewCurve, int dist,
    bool ignoreShortArcInClosedCurve)
{
    if (!pCurve)
    {
        return { false, {} };
    }

    if (GeoUtility::isCircle(pCurve))
    {
        Curve* pNewCurve = asNewCurve ? new Curve() : nullptr;

        QList<ElementBase*> qList;
        auto origList = pCurve->getOrigList();
        int nOrig = origList.size();
        auto eles = nOrig ? origList : pCurve->GetEleList();
        int n = eles.size();

        // there may be more than one arcs to form the circle
        for (int i = 0; i < n; i++)
        {
            auto pEle = eles.at(i);
            auto pClone = pEle->Clone();

            if (adjustCircleRadius(pClone, dist))
            {
                pClone->setTechType(TECH_COMPENSATE);
                qList.append(pClone);

                if (asNewCurve)
                {
                    pNewCurve->append(pClone);
                }
            }
            else
            {
                delete pClone;
                return { false, {} };
            }
        }

        if (!asNewCurve)
        {
            pCurve->setCompensateList(qList);
        }

        if (pNewCurve)
        {
            return { true, {pNewCurve} };
        }
        else
        {
            return { true, {} };
        }
    }

    bool closedOnly = false;
    bool useOriginList = true;
    bool toCCW = false;
    int tol = g_tol_5;
    std::vector<std::vector<MPoint>> ptsList = toPoints(pCurve, useOriginList, closedOnly, toCCW, tol, ignoreShortArcInClosedCurve);
    if (ptsList.size() == 0)
    {
        return { false, {} };
    }

    // make the loop close
    std::optional<MPoint> maybeFirstPt = std::nullopt;
    if (!ptsList.at(0).empty())
    {
        maybeFirstPt = ptsList.at(0).at(0);
    }

    int lastChainId = ptsList.size() - 1;
    std::optional<MPoint> maybeLastPt = std::nullopt;
    if (!ptsList.at(lastChainId).empty())
    {
        maybeLastPt = ptsList.at(lastChainId).at(0);
    }

    if (maybeFirstPt && maybeLastPt)
    {
        auto fp = maybeFirstPt.value();
        auto lp = maybeLastPt.value();
        if (!GeoUtility::samePoint(fp, lp))
        {
            ptsList.at(lastChainId).push_back(fp);
        }
    }

    Paths64 inPaths = ptsListToPaths(ptsList);

    auto joinType = JoinType::Round;
    if (cornerType == 2)
    {
        joinType = JoinType::Square;
    }
    else if (cornerType == 1)
    {
        joinType = JoinType::Miter;
    }
    else if (cornerType == 3)
    {
        joinType = JoinType::Bevel;
    }

    auto endType = GeoUtility::isClosedCurve(pCurve) ? EndType::Polygon : EndType::Round;

    ClipperOffset co;
    co.AddPaths(inPaths, joinType, endType);

    Paths64 outPaths;
    co.Execute(dist, outPaths);

    int nLen = outPaths.size();
    if (nLen == 0)
    {
        return { false, {} };
    }

    int idx = findBiggestPaths64(outPaths);
    if (idx < 0)
    {
        return { false, {} };
    }

    Paths64 paths = { outPaths[idx] };
    std::vector<ElementPolyline*> polygons = Paths64ToPolylines(paths);

    if (asNewCurve)
    {
        std::vector<Curve*> newCurves;
        for (auto& poly : polygons)
        {
            auto pNewCurve = new Curve();
            pNewCurve->append(poly);

            newCurves.push_back(pNewCurve);
        }

        return { true, newCurves };
    }

    QList<ElementBase*> qList;
    for (auto poly : polygons)
    {
        poly->setTechType(TECH_COMPENSATE);
        qList.append(poly);
    }

    pCurve->setCompensateList(qList);
    return { true, {} };
}

std::pair<bool, std::vector<Curve*>> BusinessUtility::offset(Curve* pCurve, std::vector<Curve*>& holes, int cornerType,
    bool asNewCurve, int dist, bool ignoreShortArcInClosedCurve)
{
    if (!pCurve)
    {
        return { false, {} };
    }

    int tol = g_tol_100;
    Paths64 holePaths = curvesToPaths(holes, tol);
    bool hasHole = holePaths.size() > 0;

    if (GeoUtility::isCircle(pCurve))
    {
        Curve* pNewCurve = asNewCurve ? new Curve() : nullptr;

        auto pEle = pCurve->GetEleListNode(0);
        auto pClone = pEle->Clone();

        if (adjustCircleRadius(pClone, dist))
        {
            if (!hasHole)
            {
                QList<ElementBase*> qList;
                pClone->setTechType(TECH_COMPENSATE);
                qList.append(pClone);

                if (asNewCurve)
                {
                    pNewCurve->append(pClone);
                }
                else
                {
                    pCurve->setCompensateList(qList);
                }
            }
            else
            {
                if (pNewCurve)
                {
                    pNewCurve->append(pClone);

                    Path64 subject = curveToPath(pNewCurve, tol);

                    std::vector<Paths64> clippedPathsVec = subtract(subject, holePaths);

                    int status = checkSubstractStatus(subject, holePaths, clippedPathsVec);
                    if (0 == status)
                    {
                        return { true, {pNewCurve} };
                    }
                    if (-1 == status)
                    {
                        delete pNewCurve;
                        return { false, {} };
                    }

                    std::vector<Curve*> curves;
                    curves.reserve(clippedPathsVec.size());
                    for (auto& paths : clippedPathsVec)
                    {
                        for (auto& path : paths)
                        {
                            makePathClosed(path);
                        }

                        std::vector<Curve*> tmpCurves = Paths64ToCurves(paths);
                        curves.insert(curves.end(), std::make_move_iterator(tmpCurves.begin()),
                            std::make_move_iterator(tmpCurves.end()));
                    }

                    delete pNewCurve;
                    return { true, curves };
                }
            }
        }
        else
        {
            delete pClone;
            return { false, {} };
        }

        return { true, {pNewCurve} };
    }

    std::vector<std::vector<MPoint>> ptsList = toPoints(pCurve);
    Paths64 inPaths = ptsListToPaths(ptsList);

    auto joinType = JoinType::Round;
    if (cornerType == 2)
    {
        joinType = JoinType::Square;
    }
    else if (cornerType == 1)
    {
        joinType = JoinType::Miter;
    }
    else if (cornerType == 3)
    {
        joinType = JoinType::Bevel;
    }

    auto endType = GeoUtility::isClosedCurve(pCurve) ? EndType::Polygon : EndType::Round;

    ClipperOffset co;
    co.AddPaths(inPaths, joinType, endType);

    Paths64 outPaths;
    co.Execute(dist, outPaths);

    int nLen = outPaths.size();
    if (nLen == 0)
    {
        return { false, {} };
    }

    Paths64 validOutPaths;
    for (auto& outPath : outPaths)
    {
        std::vector<Paths64> clippedPathsVec = subtract(outPath, holePaths);
        int status = checkSubstractStatus(outPath, holePaths, clippedPathsVec);

        for (auto clippedPaths : clippedPathsVec)
        {
            for (auto clippedPath : clippedPaths)
            {
                makePathClosed(clippedPath);
            }
        }

        if (-1 == status)
        {
            continue;
        }

        if (0 == status)
        {
            validOutPaths.push_back(std::move(outPath));
        }
        else
        {
            for (auto& paths : clippedPathsVec)
            {
                if (paths.size() > 0)
                {
                    validOutPaths.push_back(std::move(paths[0]));
                }
            }
        }
    }

    std::vector<ElementPolyline*> polygons = Paths64ToPolylines(validOutPaths);

    if (asNewCurve)
    {
        std::vector<Curve*> newCurves;
        for (auto& poly : polygons)
        {
            auto pNewCurve = new Curve();
            pNewCurve->append(poly);

            newCurves.push_back(pNewCurve);
        }

        return { true, newCurves };
    }
    for (auto poly : polygons)
    {
        poly->setTechType(TECH_COMPENSATE);
    }

    QList<EleBasePtr> qList;
    foreach(auto pBase, polygons)
    {
        qList.append(pBase);
    }

    //        QList<ElementBase*> qList{ polygons.begin(), polygons.end() };

    pCurve->setCompensateList(qList);
    return { true, {} };
}

std::pair<bool, std::vector<Curve*>> BusinessUtility::offset(CDraw* pDraw, int cornerType, bool asNewCurve, int dist, bool ignoreShortArcInClosedCurve)
{
    if (!pDraw)
    {
        return {};
    }

    std::vector<CDraw*> toHandleShapes{ pDraw };
    auto [closedShapeVec, openShapeVec] = partitionShapesByClosed(toHandleShapes);
    if (closedShapeVec.size() == 0)
    {
        return { false, {} };
    }

    std::vector<CDraw*> handledShapes;
    std::vector<Curve*> newCurves;

    for (auto closedShape : closedShapeVec)
    {
        DCurves curves = GeoUtility::explode(closedShape);

        for (auto pCurve : curves)
        {
            auto [ok, tmpNewCurves] = offset(pCurve, cornerType, asNewCurve, dist, ignoreShortArcInClosedCurve);
            if (ok)
            {
                newCurves.insert(newCurves.end(), std::make_move_iterator(tmpNewCurves.begin()),
                    std::make_move_iterator(tmpNewCurves.end()));
            }
        }

        handledShapes.push_back(closedShape);
    }

    return { handledShapes.size() > 0, newCurves };
}

bool BusinessUtility::offsetWithHierarchy(std::vector<Curve*>& curves, QList<CDraw*>& newShapes,
    const OffsetParam& offsetParam)
{
    if (curves.size() == 0)
    {
        return false;
    }

    int outerOffset = abs(offsetParam.outerOffset);
    if (!offsetParam.enlargeOutterContour)
    {
        outerOffset *= -1;
    }

    int innerOffset = abs(offsetParam.innerOffset);
    if (offsetParam.shrinkInnerContour)
    {
        innerOffset *= -1;
    }

    bool asNewCurve = offsetParam.keepOriginalCurve;
    bool ignoreShortArcInClosedCurve = true;

    for (auto pCurve : curves)
    {
        int localOffset = (pCurve->iParentLevel + 1 % 2 == 0) ? outerOffset : innerOffset;

        // don't compensate fly cut/ coedge curve
        if (hasTech(pCurve, TECH_FLYCUT_OFF))
        {
            continue;
        }

        auto [ok, tmpNewCurves] = offset(pCurve, offsetParam.cornerType, asNewCurve, localOffset, ignoreShortArcInClosedCurve);

        if (asNewCurve && ok && tmpNewCurves.size() > 0)
        {
            for (auto c : tmpNewCurves)
            {
                newShapes.append(c);
            }
        }
    }

    return true;
}

std::pair<bool, std::vector<Curve*>> BusinessUtility::offsetWithTech(Curve* pCurve, const TechParameter& param,
    bool useTechFromCurve)
{
    if (!pCurve)
    {
        return {};
    }

    int dist = 0;

    // shrink all
    if (!param.offsetParam.enlargeOutterContour && param.offsetParam.shrinkInnerContour)
    {
        dist = -abs(param.offsetParam.innerOffset);
    }
    // enlarge all
    else if (param.offsetParam.enlargeOutterContour && !param.offsetParam.shrinkInnerContour)
    {
        dist = abs(param.offsetParam.outerOffset);
    }

    int cornerType = param.offsetParam.cornerType;
    bool asNewCurve = param.offsetParam.keepOriginalCurve;

    if (param.offsetParam.keepOriginalCurve)
    {
        auto [ok, tmpNewCurves] = offset(pCurve, cornerType, asNewCurve, dist);

        if (!ok || tmpNewCurves.size() == 0)
        {
            return { false, {} };
        }

        std::vector<Curve*> newCurves;

        for (auto c : tmpNewCurves)
        {
            calcTechForOffset(c, param, useTechFromCurve);
            newCurves.push_back(c);
        }

        return { true, newCurves };
    }
    auto [ok, tmpNewCurves] = offset(pCurve, cornerType, asNewCurve, dist);
    if (!ok) { return { false, {} }; }

    calcTechForOffset(pCurve, param, useTechFromCurve);

    return { true, {} };
}

bool BusinessUtility::offsetWithTech(QList<CDraw*>& selectedShapes, QList<CDraw*>& allShapes, QList<CDraw*>& newShapes,
    const TechParameter& param, bool useTechFromCurve)
{
    auto parameter = param.offsetParam;
    bool asNewCurve = param.offsetParam.keepOriginalCurve;

    bool needCheckHierarchy = false;
    if ((parameter.shrinkInnerContour && parameter.enlargeOutterContour) || (!parameter.shrinkInnerContour && !parameter
        .enlargeOutterContour))
    {
        needCheckHierarchy = true;
    }

    DrawList validDrawList;
    for (auto pDraw : selectedShapes)
    {
        if (DRAWTYPE_GROUP == pDraw->getDrawType())
        {
            auto pGroup = dynamic_cast<CGroup*>(pDraw);

            if (pGroup)
            {
                auto groupType = pGroup->getGroupType();
                if (groupType == GroupType::GT_COEDGE || groupType == GroupType::GT_FLYCUT)
                {
                    continue;
                }
            }
        }
        else
        {
            validDrawList.push_back(pDraw);
        }
    }

    DCurves curves = GeoUtility::explode(validDrawList);
    std::vector<CDraw*> drawings{ curves.begin(),curves.end() };
    clearRingCut(drawings);

    if (needCheckHierarchy)
    {
        ContourHierarchy contourHierarchyAlgo;
        contourHierarchyAlgo.sort(curves);
        auto contourLayers = contourHierarchyAlgo.getLayers();

        auto [closedShapeVec, openShapeVec] = partitionShapesByClosed(curves);

        {
            offsetWithHierarchy(closedShapeVec, newShapes, parameter);

            if (asNewCurve)
            {
                for (auto pDraw : newShapes)
                {
                    auto pCurve = static_cast<Curve*>(pDraw);
                    calcTechForOffset(pCurve, param, useTechFromCurve);
                }
            }
            else
            {
                for (auto pCurve : closedShapeVec)
                {
                    calcTechForOffset(pCurve, param, useTechFromCurve);
                }
            }
        }

        if (parameter.offsetOpenCurve)
        {
            offsetWithHierarchy(openShapeVec, newShapes, parameter);

            if (asNewCurve)
            {
                for (auto pDraw : newShapes)
                {
                    auto pCurve = static_cast<Curve*>(pDraw);
                    calcTechForOffset(pCurve, param, useTechFromCurve);
                }
            }
            else
            {
                for (auto pCurve : openShapeVec)
                {
                    calcTechForOffset(pCurve, param, useTechFromCurve);
                }
            }
        }

        return true;
    }
    for (auto pCurve : curves)
    {
        auto [ok, tmpNewCurves] = offsetWithTech(pCurve, param, useTechFromCurve);
        if (ok)
        {
            for (auto c : tmpNewCurves)
            {
                newShapes.push_back(c);
            }
        }
    }

    return true;
}

bool BusinessUtility::fillOnePiece(CPiece* pPiece, const FillParam& param)
{
    if (!pPiece)
    {
        return false;
    }

    int nLayer = -1;
    int tol = param.nTolArcSplitToPoints > 0 ? param.nTolArcSplitToPoints : g_tol_40;
    std::vector<std::vector<MPoint>> ptsList = pieceToPoints(pPiece, tol);
    if (ptsList.size() == 0)
    {
        return false;
    }

    int offsetVal = -abs(param.dFillSpacing);
    int cornerType = param.cornerType;

    //填充类型  0.直线填充  1.回型填充
    if (param.nFillupType == 0)
    {
        Paths64 tmpInPaths = ptsToPaths(ptsList[0]);

        Paths64 holePaths;
        if (ptsList.size() > 1)
        {
            for (int i = 1; i < ptsList.size(); i++)
            {
                Path64 tmpPath = ptsToPath(ptsList[i]);
                holePaths.push_back(std::move(tmpPath));
            }
        }

        if (tmpInPaths.size() != 1)
        {
            return false;
        }
        Paths64 inPaths;
        inPaths.push_back(std::move(tmpInPaths[0]));
        inPaths.insert(inPaths.end(), std::make_move_iterator(holePaths.begin()),
            std::make_move_iterator(holePaths.end()));

        Paths64 outPaths;

        FillAlg fa;
        int lineGap = abs(offsetVal);
        fa.dkgx_fill_alg(inPaths, outPaths, 0, lineGap);

        auto pNewCurve = new Curve();
        pNewCurve->setLayer(nLayer);

        for (auto& path : outPaths)
        {
            auto pPoly = new ElementPolyline();
            pPoly->setLayer(nLayer);

            for (auto& pt64 : path)
            {
                pPoly->AddPoint({ static_cast<int>(pt64.x), static_cast<int>(pt64.y) });
            }

            pNewCurve->append(pPoly);
        }

        pPiece->m_FillList.push_back(pNewCurve);

        return true;
    }
    Curve* pCurve = nullptr;

    std::vector<Curve*> innerCurves;
    if (pPiece->m_CurveList.size() > 0)
    {
        auto pDraw = pPiece->m_CurveList[0];
        pCurve = static_cast<Curve*>(pDraw);
        nLayer = pDraw->getLayer();

        for (int i = 1; i < pPiece->m_CurveList.size(); i++)
        {
            auto pTmpCurve = static_cast<Curve*>(pPiece->m_CurveList[i]);
            if (pTmpCurve)
            {
                innerCurves.push_back(pTmpCurve);
            }
        }
    }

    Paths64 inPaths = ptsToPaths(ptsList[0]);

    Paths64 holePaths;
    if (ptsList.size() > 1)
    {
        for (int i = 1; i < ptsList.size(); i++)
        {
            Path64 tmpPath = ptsToPath(ptsList[i]);
            holePaths.push_back(std::move(tmpPath));
        }
    }

    Paths64 outPaths;

    bool asNewCurve = true;
    int dist = 100;

    if (param.bEnableFillup)
    {
        bool offsetSuccess = true;
        int count = 1;
        while (offsetSuccess)
        {
            auto [ok, tmpNewCurves] = offset(pCurve, innerCurves, cornerType, asNewCurve, offsetVal * count);

            offsetSuccess = tmpNewCurves.size() > 0;
            count++;

            if (ok && tmpNewCurves.size() > 0)
            {
                for (auto c : tmpNewCurves)
                {
                    c->setLayer(nLayer);
                    pPiece->m_FillList.push_back(c);
                }
            }
        }

        return true;
    }
    for (int i = 0; i < param.nInternalFillCirclesNum; i++)
    {
        auto [ok, tmpNewCurves] = offset(pCurve, innerCurves, cornerType, asNewCurve, offsetVal * (i + 1));
        if (!ok) { break; }

        if (ok && tmpNewCurves.size() > 0)
        {
            for (auto c : tmpNewCurves)
            {
                c->setLayer(nLayer);
                pPiece->m_FillList.push_back(c);
            }
        }
    }

    for (auto pCrv : innerCurves)
    {
        for (int i = 0; i < param.nInternalFillCirclesNum; i++)
        {
            auto [ok, tmpNewCurves] = offset(pCrv, cornerType, asNewCurve, abs(offsetVal * (i + 1)));
            if (!ok) { break; }

            if (ok && tmpNewCurves.size() > 0)
            {
                for (auto c : tmpNewCurves)
                {
                    c->setLayer(nLayer);
                    pPiece->m_FillList.push_back(c);
                }
            }
        }
    }

    return true;

    return false;
}

bool BusinessUtility::fillPiece(CPiece* pPiece, const FillParam& param)
{
    if (!pPiece)
    {
        return false;
    }

    std::vector<CPiece*> pieces = getInnerPieces(pPiece);
    pieces.push_back(pPiece);

    for (auto pOnePiece : pieces)
    {
        fillOnePiece(pOnePiece, param);
    }

    return true;
}

bool BusinessUtility::adjustCircleRadius(Curve* pCurve, int expand)
{
    if (!pCurve)
    {
        return false;
    }

    if (!GeoUtility::isCircle(pCurve))
    {
        return false;
    }

    auto pEle = pCurve->GetEleListNode(0);
    return adjustCircleRadius(pEle, expand);
}

bool BusinessUtility::adjustCircleRadius(EleBasePtr pEle, int expand)
{
    if (!pEle)
    {
        return false;
    }

    if (pEle->getElementType() == ELEMENT_CIRCLE)
    {
        auto pCircle = dynamic_cast<EleCirclePtr>(pEle);
        if (!pCircle)
        {
            return false;
        }

        int r = pCircle->getRadius();
        int newR = r + expand;
        if (newR > 0)
        {
            pCircle->setRadius(newR);

            auto ps = pCircle->getStart();
            auto pc = pCircle->getCenter();

            MxPoint dir{ ps.x() - pc.x(), ps.y() - pc.y() };
            MxPoint newPs = GeoUtility::extendPt(pc, dir, newR);
            pCircle->setStart(newPs);

            return true;
        }
        return false;
    }

    if (pEle->getElementType() == ELEMENT_ARC)
    {
        auto pArc = dynamic_cast<EleArcPtr>(pEle);
        if (!pArc)
        {
            return false;
        }

        pArc->setSamePtAsFullCircle(true);
        pArc->m_bFinished = true;
        pArc->m_cDrawStep = -1;

        int r = pArc->getRadius();
        int newR = r + expand;
        if (newR > 0)
        {
            pArc->setRadius(newR);

            auto ps = pArc->getStart();
            auto pe = pArc->getEnd();
            auto pc = pArc->getCenter();
            bool ccw = pArc->getCCW();

            MxPoint dir1{ ps.x() - pc.x(), ps.y() - pc.y() };
            MxPoint newPs = GeoUtility::extendPt(pc, dir1, newR);
            pArc->setStart(newPs);

            MxPoint dir2{ pe.x() - pc.x(), pe.y() - pc.y() };
            MxPoint newPe = GeoUtility::extendPt(pc, dir2, newR);
            pArc->setEnd(newPe);

            auto basePointList = BaseGeoUtil::arcToPoints(newPs, newPe, pc, ccw, M_PI / 50, false);
            pArc->setPoints(basePointList);

            return true;
        }
        return false;
    }

    return false;
}

std::vector<MPoint> BusinessUtility::rectToPts(CRectEx r)
{
    std::vector<MPoint> pts;
    pts.reserve(4);

    pts.emplace_back(r.Xmin, r.Ymax);
    pts.emplace_back(r.Xmin, r.Ymin);
    pts.emplace_back(r.Xmax, r.Ymin);
    pts.emplace_back(r.Xmax, r.Ymax);

    return pts;
}

int BusinessUtility::calcBoxDist(CRectEx r1, CRectEx r2)
{
    CRectEx r;
    if (r1.IntersectRect(r2, r))
    {
        return 0;
    }

    auto pts1 = rectToPts(r1);
    auto pts2 = rectToPts(r2);

    auto P1 = pts1.at(0);
    auto P2 = pts1.at(1);
    auto P3 = pts1.at(2);

    auto Q1 = pts2.at(0);
    auto Q2 = pts2.at(1);
    auto Q3 = pts2.at(2);

    auto minDist = [](int m1, int m2, int n1, int n2)
        {
            int dist1 = abs(m1 - n1);
            int dist2 = abs(m1 - n2);
            int dist3 = abs(m2 - n1);
            int dist4 = abs(m2 - n2);
            return minValue(dist1, dist2, dist3, dist4);
        };

    if (GeoUtility::isOverlapVertically(P1, P2, Q1, Q2))
    {
        int y1 = P1.y();
        int y2 = P2.y();
        int y3 = Q1.y();
        int y4 = Q2.y();

        return minDist(y1, y2, y3, y4);
    }
    if (GeoUtility::isOverlapHorizontally(P2, P3, Q2, Q3))
    {
        int x1 = P1.x();
        int x2 = P2.x();
        int x3 = Q1.x();
        int x4 = Q2.x();

        return minDist(x1, x2, x3, x4);
    }
    return minDistance(pts1, pts2);

    return -1;
}

bool BusinessUtility::calcNearestPts(Curve* pCurve1, Curve* pCurve2, std::tuple<int, int, MxPoint>& info1,
    std::tuple<int, int, MxPoint>& info2)
{
    if (!pCurve1 || !pCurve2)
    {
        return false;
    }

    int n1 = pCurve1->GetEleListCount();
    int n2 = pCurve2->GetEleListCount();
    if (n1 == 0 || n2 == 0)
    {
        return false;
    }

    auto eles1 = pCurve1->GetEleList();
    auto eles2 = pCurve2->GetEleList();

    using EdgeBoxDist = std::tuple<EleBasePtr, EleBasePtr, double>;
    vector<EdgeBoxDist> distVec;

    std::for_each(eles1.begin(), eles1.end(), [&](EleBasePtr pEle1)
        {
            auto r1 = pEle1->CalcRect();
            vector<EdgeBoxDist> tmpDistVec;

            std::transform(eles2.begin(), eles2.end(), std::back_inserter(tmpDistVec), [&](EleBasePtr pEle2)
                {
                    auto r2 = pEle2->CalcRect();
                    return std::make_tuple(pEle1, pEle2, calcBoxDist(r1, r2));
                });

            distVec.insert(distVec.end(), tmpDistVec.begin(), tmpDistVec.end());
        });

    std::sort(distVec.begin(), distVec.end(), [](const auto& d1, const auto& d2)
        {
            return std::get<2>(d1) < std::get<2>(d2);
        });

    return false;
}

std::vector<CPiece*> BusinessUtility::getInnerPieces(CPiece* pPiece)
{
    if (!pPiece)
    {
        return {};
    }

    std::vector<CPiece*> innerPieces;

    for (int i = 0; i < pPiece->m_CurveList.size(); i++)
    {
        auto pDraw = pPiece->m_CurveList[i];
        auto pCurve = static_cast<Curve*>(pDraw);

        auto localPieces = pCurve->m_PieceList;
        for (auto localPiece : localPieces)
        {
            innerPieces.push_back(localPiece);

            std::vector<CPiece*> tmpPieces = getInnerPieces(localPiece);
            for (auto tmpPiece : tmpPieces)
            {
                innerPieces.push_back(tmpPiece);
            }
        }
    }

    return innerPieces;
}

void BusinessUtility::setGraphLayer(CDraw* pDrawing, int graphLayer)
{
    if (!pDrawing)
    {
        return;
    }

    if (DRAWTYPE_CURVE == pDrawing->getDrawType())
    {
        auto pCurve = dynamic_cast<Curve*>(pDrawing);
        pCurve->setLayer(graphLayer);

        return;
    }

    if (DRAWTYPE_PIECE == pDrawing->getDrawType())
    {
        auto pPiece = dynamic_cast<CPiece*>(pDrawing);
        if (pPiece)
        {
            pPiece->setLayer(graphLayer);

            for (auto pDraw : pPiece->m_CurveList)
            {
                setGraphLayer(pDraw, graphLayer);
            }
        }

        return;
    }

    if (DRAWTYPE_GROUP == pDrawing->getDrawType())
    {
        auto pGroup = dynamic_cast<CGroup*>(pDrawing);
        pGroup->setLayer(graphLayer);

        if (pGroup)
        {
            auto groupList = pGroup->getGroupList();
            for (auto pItem : groupList)
            {
                setGraphLayer(pItem, graphLayer);
            }
        }
    }
}

bool BusinessUtility::getPointOnDraw(const QList<CDraw*>& drawList,
    const MPoint& inputPos, int& drawId,
    int& pieceItemId, int& groupItemId,
    int& elemId, int& nodeId, MPoint& outputPos)
{
    drawId = -1;
    pieceItemId = -1;
    groupItemId = -1;
    elemId = -1;
    nodeId = -1;

    int s = drawList.size();
    std::vector<double> distVec;
    distVec.resize(s);
    std::fill(distVec.begin(), distVec.end(), -1);

    // calc dist from pt to box of drawing
    for (int i = 0; i < s; i++)
    {
        auto draw = drawList[i];

        auto rect = draw->CalcRect();
        QPoint qp{ inputPos.x(),  inputPos.y() };
        if (rect.PtInRect(qp))
        {
            distVec[i] = 0;
        }
        else
        {
            double dist = GeoUtility::calcPtToRectDist(inputPos, rect);
            distVec[i] = dist;
        }
    }

    // sort near drawings by dist
    std::vector<std::tuple<double, int, CDraw*>> distAndDrawVec;
    for (int i = 0; i < s; i++)
    {
        double dist = distVec[i];
        if (dist >= 0)
        {
            std::tuple<double, int, CDraw*> tp{ dist, i, drawList.at(i) };
            distAndDrawVec.push_back(tp);
        }
    }

    std::sort(distAndDrawVec.begin(), distAndDrawVec.end(),
        [](const auto& tp1, const auto& tp2)
        {
            return std::get<0>(tp1) < std::get<0>(tp2);
        });

    auto minDist = std::numeric_limits<int>::max();

    // calc real dist from pt to drawing
    int maxTryForPostiveDist = 3;
    int tryTime = 0;

    for (auto tp : distAndDrawVec)
    {
        auto pDraw = std::get<2>(tp);
        double distPtToRect = std::get<0>(tp);
        if (distPtToRect > 0)
        {
            tryTime++;
            if (tryTime > maxTryForPostiveDist)
            {
                break;
            }
        }

        if (auto maybePtToDrawDistInfo = calcPtToDrawMinDist(inputPos, pDraw))
        {
            auto ptToDrawDistInfo = maybePtToDrawDistInfo.value();

            if (ptToDrawDistInfo.dist < minDist)
            {
                minDist = ptToDrawDistInfo.dist;

                drawId = std::get<1>(tp);
                pieceItemId = ptToDrawDistInfo.pieceItemId;
                groupItemId = ptToDrawDistInfo.groupItemId;
                elemId = ptToDrawDistInfo.eleId;
                nodeId = ptToDrawDistInfo.nodeId;
                outputPos = ptToDrawDistInfo.nearestPt;
            }
        }
    }

    return drawId >= 0;
}

bool BusinessUtility::isVerticalLine(ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return false;
    }

    int tol = g_tol_5;

    int nLen = pPolyline->GetPtListCount();

    if (nLen < 2)
    {
        return false;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    int x = p1.x();

    for (int i = 1; i < nLen; i++)
    {
        auto pt = pPolyline->GetPtListNode(i);
        if (abs(pt.x() - x) > tol)
        {
            return false;
        }
    }

    return true;
}

bool BusinessUtility::isHorizontalLine(ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return false;
    }

    int tol = g_tol_5;

    int nLen = pPolyline->GetPtListCount();

    if (nLen < 2)
    {
        return false;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    int y = p1.y();

    for (int i = 1; i < nLen; i++)
    {
        auto pt = pPolyline->GetPtListNode(i);
        if (abs(pt.y() - y) > tol)
        {
            return false;
        }
    }

    return true;
}

std::optional<std::pair<MxPoint, MxPoint>> BusinessUtility::toVerticalLine(ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return std::nullopt;
    }

    int tol = g_tol_5;

    int nLen = pPolyline->GetPtListCount();

    if (nLen < 2)
    {
        return std::nullopt;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    int x = p1.x();

    auto minY = std::numeric_limits<int>::max();
    auto maxY = std::numeric_limits<int>::min();

    auto pts = pPolyline->GetPts();

    for (int i = 0; i < nLen; i++)
    {
        auto pt = pts.at(i);

        if (abs(pt.x() - x) > tol)
        {
            return std::nullopt;
        }

        int localY = pt.y();
        if (localY < minY)
        {
            minY = localY;
        }

        if (localY > maxY)
        {
            maxY = localY;
        }
    }

    bool p1NearToMax = abs(p1.y() - maxY) < abs(p1.y() - minY);
    int y1 = p1NearToMax ? maxY : minY;
    int y2 = p1NearToMax ? minY : maxY;

    MxPoint ps{ x, y1 };
    MxPoint pe{ x, y2 };

    return std::make_pair(ps, pe);
}

std::optional<std::pair<MxPoint, MxPoint>> BusinessUtility::toHorizontalLine(ElementPolyline* pPolyline)
{
    if (!pPolyline)
    {
        return std::nullopt;
    }

    int tol = g_tol_5;

    int nLen = pPolyline->GetPtListCount();

    if (nLen < 2)
    {
        return std::nullopt;
    }

    auto p1 = pPolyline->GetPtListNode(0);
    int y = p1.y();

    auto minX = std::numeric_limits<int>::max();
    auto maxX = std::numeric_limits<int>::min();

    auto pts = pPolyline->GetPts();

    for (int i = 0; i < nLen; i++)
    {
        auto pt = pts.at(i);

        if (abs(pt.y() - y) > tol)
        {
            return std::nullopt;
        }

        int localX = pt.x();
        if (localX < minX)
        {
            minX = localX;
        }

        if (localX > maxX)
        {
            maxX = localX;
        }
    }

    bool p1NearToMax = abs(p1.x() - maxX) < abs(p1.x() - minX);
    int x1 = p1NearToMax ? maxX : minX;
    int x2 = p1NearToMax ? minX : maxX;

    MxPoint ps{ x1, y };
    MxPoint pe{ x2, y };

    return std::make_pair(ps, pe);
}

bool BusinessUtility::isPostiveLead(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    return pCurve->getFiberLaserTech().m_cLeaderLineDir == 3;
}

bool BusinessUtility::isNegtiveLead(Curve* pCurve)
{
    if (!pCurve)
    {
        return false;
    }

    return pCurve->getFiberLaserTech().m_cLeaderLineDir == 0;
}

ElementBase* BusinessUtility::getNextEleWithoutTech(const QList<ElementBase*>& eles, int currentEleId, bool allowTurnAround)
{
    int s = eles.size();

    int i = allowTurnAround ? (currentEleId + 1) % s : currentEleId + 1;
    if (i >= s)
    {
        return nullptr;
    }

    while (true)
    {
        if (i >= s)
        {
            return nullptr;
        }

        auto pEle = eles.at(i);

        if (i == currentEleId)
        {
            return pEle;
        }

        auto type = pEle->getTechType();
        if (TECH_RING_CUT == type || TECH_OVERCUT == type || TECH_COLDPOINT == type)
        {
            allowTurnAround ? i = (i + 1) % s : i+1;
            continue;
        }

        return pEle;
    }

    return nullptr;
}

ElementBase* BusinessUtility::getPreviousEleWithoutTech(const QList<ElementBase*>& eles, int currentEleId, bool allowTurnAround)
{
    int s = eles.size();

    int i = allowTurnAround ? (currentEleId - 1 + s) % s : currentEleId - 1;
    if (i >= s || i < 0)
    {
        return nullptr;
    }

    while (true)
    {
        if (i >= s || i < 0)
        {
            return nullptr;
        }

        auto pEle = eles.at(i);

        if (i == currentEleId)
        {
            return pEle;
        }

        auto type = pEle->getTechType();
        if (TECH_RING_CUT == type || TECH_OVERCUT == type || TECH_COLDPOINT == type)
        {
            allowTurnAround ? i = (i - 1 + s) % s : i-1;
            continue;
        }

        return pEle;
    }

    return nullptr;
}
