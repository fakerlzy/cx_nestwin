#include "SortAlgo.h"

#include "DataBasic/CPiece.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/ElementBase.h"

#include "LightDB/MxElementId.h"

#include "RTree.h"
#include "DataBasic/BaseGeoUtil.h"
#include "ContourHierarchy.h"
#include "BusinessUtility.h"
#include "ObstacleAvoidAlgo.h"
#include "enhanced_logging.h"

#include <vector>
#include <algorithm>
#include <execution>
#include <type_traits>
#include <limits>
#include <thread>
#include <curveOptimization.h>

#include <QThread>

using namespace std;

#define DEBUG_SORT 0

uint64_t g_sortProgress = 0;
QList<CDraw*> g_shapeList;
ParametersOfSort g_parameters;
std::string g_sortMethod;

enum MATRIX_SORT_START_POS : uint8_t
{
    MATRIX_SORT_FROM_LEFT_TOP,
    MATRIX_SORT_FROM_RIGHT_TOP,
    MATRIX_SORT_FROM_RIGHT_BOT,
    MATRIX_SORT_FROM_LEFT_BOT,
};

enum LATTICE_ROUTE_STYLE : uint8_t
{
    ROUTE_SNAKE,
    ROUTE_Z,
};

struct ShapeInfo
{
    CRectEx rect;
    std::vector<CDraw*> edges;
    double dist;
    double angle;
    int ring = -1;
    double area;
    MxPoint firstPt;
    MxPoint centerPt;
};

using SIVec = std::vector<ShapeInfo>;
using SIMatrix = std::vector<SIVec>;

struct SiInfo
{
    int siIdx;
    bool walked;
};

static void add_leader_line(CDraw* pDraw)
{
    if (!pDraw)
    {
        LOG_WARNING("pDraw is null in add_leader_line");
        return;
    }

    Curve* pCurve1 = dynamic_cast<Curve*>(pDraw);

    if (pCurve1)
    {
        BusinessUtility::deleteLeads(pCurve1);
    }

    //调用引线
    CurveOptm cvoptm;
    QList<CDraw*> tSelList{ pDraw };
    cvoptm.IAddLead(tSelList, true);

    QList<CDraw*> outputDraw;
    uint64_t m_entsPtr = 0;
    while (true)
    {
        QThread::msleep(100);

        m_entsPtr = cvoptm.IAddLeadProgress(outputDraw);
        if (m_entsPtr > 100)break;
    }

    int type1 = pDraw->getDrawType();
    if (outputDraw.size() == 1)
    {
        auto pDraw2 = outputDraw.at(0);
        int type2 = pDraw2->getDrawType();

        if (type1 == type2 && type2 <= DRAWTYPE_CURVE)
        {
            Curve* pCurve2 = dynamic_cast<Curve*>(pDraw2);

            if (pCurve1 && pCurve2)
            {
                std::vector<int> ids = BusinessUtility::getLeadInIds(pCurve1);

                int nEle1 = pCurve1->GetEleListCount();

                for (int i = 0; i < nEle1; i++)
                {
                    pCurve1->DeleteOneEle(i);
                }

                auto eles2 = pCurve2->GetEleList();
                pCurve1->SetEleList(eles2);
                pCurve2->ClearEleList();
            }
        }
    }
    else
    {
        for (auto pD : outputDraw)
        {
            delete pD;
        }
    }

    return;
}

static SORT_METHOD stringToSortMethod(const std::string& sortMethod)
{
    SORT_METHOD sortMethodEnum = SORT_NONE;

    if (sortMethod == "smart")
    {
        //智能排序
        sortMethodEnum = SORT_SMART;
    }
    else if (sortMethod == "grid")
    {
        //网格排序
        //sortMethodEnum = SORT_GRID;
        sortMethodEnum = SORT_LATTICE; // 栅格
    }
    else if (sortMethod == "short_path")
    {
        //局部最短空移
        sortMethodEnum = SORT_NEAREST;
    }
    else if (sortMethod == "knife")
    {
        //刀模排序
        sortMethodEnum = SORT_KNIFE;
    }
    else if (sortMethod == "thumbnail")
    {
        //小图优先
        sortMethodEnum = SORT_SMALL_FIRST;
    }
    else if (sortMethod == "inside_to_outside")
    {
        //由内到外
        sortMethodEnum = SORT_INNER_FIRST;
    }
    else if (sortMethod == "left_to_right")
    {
        //从左到右
        sortMethodEnum = SORT_LEFT_TO_RIGHT;
    }
    else if (sortMethod == "right_to_left")
    {
        //从右到左
        sortMethodEnum = SORT_RIGHT_TO_LEFT;
    }
    else if (sortMethod == "up_to_down")
    {
        //从上到下
        sortMethodEnum = SORT_TOP_TO_BOT;
    }
    else if (sortMethod == "down_to_up")
    {
        //从下到上
        sortMethodEnum = SORT_BOT_TO_TOP;
    }
    else if (sortMethod == "cw")
    {
        //顺时针
        sortMethodEnum = SORT_CW;
    }
    else if (sortMethod == "ccw")
    {
        //逆时针
        sortMethodEnum = SORT_CCW;
    }
    else if (sortMethod == "manual")
    {
        //手动排序
        sortMethodEnum = SORT_MANUAL;
    }

    return sortMethodEnum;
}

static SORT_METHOD intToSortMethod(int sortMethod)
{
    SORT_METHOD sortMethodEnum = SORT_NONE;

    switch (sortMethod)
    {
    case 0:
        sortMethodEnum = SORT_NEAREST;
        break;
    case 1:
        sortMethodEnum = SORT_SMALL_FIRST;
        break;
    case 2:
        sortMethodEnum = SORT_INNER_FIRST;
        break;
    case 3:
        sortMethodEnum = SORT_LEFT_TO_RIGHT;
        break;
    case 4:
        sortMethodEnum = SORT_LEFT_TO_RIGHT;
        break;
    case 5:
        sortMethodEnum = SORT_TOP_TO_BOT;
        break;
    case 6:
        sortMethodEnum = SORT_BOT_TO_TOP;
        break;
    case 7:
        sortMethodEnum = SORT_CW;
        break;
    case 8:
        sortMethodEnum = SORT_CCW;
        break;
    default:
        sortMethodEnum = SORT_NONE;
        break;
    }

    return sortMethodEnum;
}

template <typename T>
static std::vector<T> flatten(const std::vector<std::vector<T>>& nestedVector)
{
    return std::accumulate(nestedVector.begin(), nestedVector.end(), std::vector<T>{},
        [](std::vector<T> acc, const std::vector<T>& inner)
        {
            acc.insert(acc.end(), inner.begin(), inner.end());
            return acc;
        });
}

// check whether rect1 and rect3 are blocked by rect2
static bool isBlocked(const CRectEx& rect1, const CRectEx& rect2, const CRectEx& rect3)
{
    int minX1 = rect1.Xmin;
    int maxX1 = rect1.Xmax;

    int minX2 = rect2.Xmin;
    int maxX2 = rect2.Xmax;

    int minX3 = rect3.Xmin;
    int maxX3 = rect3.Xmax;

    int minY1 = rect1.Ymin;
    int maxY1 = rect1.Ymax;

    int minY2 = rect2.Ymin;
    int maxY2 = rect2.Ymax;

    int minY3 = rect3.Ymin;
    int maxY3 = rect3.Ymax;

    // x direction
    if (maxX1 < minX2 && maxX2 < minX3)
    {
        bool hasCommonR2ToR1ByY = GeoUtility::hasCommon(minY2, maxY2, minY1, maxY1);
        bool hasCommonR2ToR3ByY = GeoUtility::hasCommon(minY2, maxY2, minY3, maxY3);

        return hasCommonR2ToR1ByY && hasCommonR2ToR3ByY;
    }

    if (maxX3 < minX2 && maxX2 < minX1)
    {
        bool hasCommonR2ToR1ByY = GeoUtility::hasCommon(minY2, maxY2, minY1, maxY1);
        bool hasCommonR2ToR3ByY = GeoUtility::hasCommon(minY2, maxY2, minY3, maxY3);

        return hasCommonR2ToR1ByY && hasCommonR2ToR3ByY;
    }

    // y direction
    if (maxY1 < minY2 && maxY2 < minY3)
    {
        bool hasCommonR2ToR1ByX = GeoUtility::hasCommon(minX2, maxX2, minX1, maxX1);
        bool hasCommonR2ToR3ByX = GeoUtility::hasCommon(minX2, maxX2, minX3, maxX3);

        return hasCommonR2ToR1ByX && hasCommonR2ToR3ByX;
    }

    if (maxY3 < minY2 && maxY2 < minY1)
    {
        bool hasCommonR2ToR1ByX = GeoUtility::hasCommon(minX2, maxX2, minX1, maxX1);
        bool hasCommonR2ToR3ByX = GeoUtility::hasCommon(minX2, maxX2, minX3, maxX3);

        return hasCommonR2ToR1ByX && hasCommonR2ToR3ByX;
    }

    return false;
}

// in ascending order
static std::vector<Curve*> reorder(std::vector<int>& values, std::vector<Curve*>& curves)
{
    // 创建索引向量
    std::vector<size_t> indices(values.size());
    for (size_t i = 0; i < values.size(); ++i)
    {
        indices[i] = i;
    }

    // 对索引向量排序，依据 values 中的值
    std::sort(indices.begin(), indices.end(),
        [&values](size_t i1, size_t i2)
        {
            return values[i1] < values[i2];
        });

    // 复制排序后的元素
    std::vector<Curve*> sortedCurves(curves.size());
    std::transform(indices.begin(), indices.end(), sortedCurves.begin(),
        [&curves](size_t i)
        {
            return curves[i];
        }
    );

    return sortedCurves;
}

template <typename T>
static std::vector<std::vector<T*>> splitShapesByGraphLayer(const std::vector<T*>& shapes, const std::vector<int>& ids)
{
    std::vector<std::vector<T*>> result;
    std::vector<T*> remaining = shapes;

    for (int id : ids)
    {
        auto partitionIt = std::partition(remaining.begin(), remaining.end(), [id](const T* pShape)
            {
                return pShape->getLayer() != id;
            });

        std::vector<T*> subset(partitionIt, remaining.end());
        result.push_back(subset);
        remaining.erase(partitionIt, remaining.end());
    }

    if (!remaining.empty())
    {
        result.push_back(remaining);
    }

    return result;
}

template <typename T>
static std::vector<T*> sortShapesByGraphLayer(const std::vector<T*>& shapes, const std::vector<int>& ids)
{
    std::vector<T*> sortedShapes;
    std::vector<T*> remaining = shapes;

    for (int id : ids)
    {
        auto partitionIt = std::partition(remaining.begin(), remaining.end(), [id](const T* pShape)
            {
                return pShape->getLayer() != id;
            });

        std::vector<T*> subset(partitionIt, remaining.end());
        sortedShapes.insert(sortedShapes.end(), subset.begin(), subset.end());
        remaining.erase(partitionIt, remaining.end());
    }

    if (!remaining.empty())
    {
        sortedShapes.insert(sortedShapes.end(), remaining.begin(), remaining.end());
    }

    return sortedShapes;
}

template <typename T>
static std::vector<T*> extractShapesByGraphLayer(const std::vector<T*>& shapes, int& id)
{
    std::vector<T*> sortedShapes;
    std::vector<T*> remaining = shapes;

    auto partitionIt = std::partition(remaining.begin(), remaining.end(), [id](const T* pShape)
        {
            return pShape->getLayer() != id;
        });

    std::vector<T*> subset(partitionIt, remaining.end());
    sortedShapes.insert(sortedShapes.end(), subset.begin(), subset.end());
    remaining.erase(partitionIt, remaining.end());

    if (!remaining.empty())
    {
        sortedShapes.insert(sortedShapes.end(), remaining.begin(), remaining.end());
    }

    return sortedShapes;
}

static std::vector<std::int64_t> getCurveIds(const std::vector<Curve*>& curves)
{
    std::vector<std::int64_t> ids(curves.size());

    std::transform(curves.begin(), curves.end(), ids.begin(),
        [](Curve* ptr) { return ptr->getUid(); });

    return ids;
}

template <typename T>
static std::vector<std::int64_t> getDrawIds(const std::vector<T*>& drawings)
{
    std::vector<std::int64_t> ids(drawings.size());

    std::transform(drawings.begin(), drawings.end(), ids.begin(),
        [](CDraw* ptr)
        {
            if (DRAWTYPE_CURVE == ptr->getDrawType())
            {
                auto pCurve = dynamic_cast<Curve*>(ptr);
                if (pCurve)
                {
                    return pCurve->getUid();
                }
            }

            std::int64_t id = -1;
            return id;
        }
    );

    return ids;
}

static SIMatrix arrayToMatrixByDist(SIVec& siVec)
{
    SIMatrix siMatrix;
    double tol = 2;

    if (siVec.empty())
    {
        return siMatrix;
    }

    double currentDist = siVec[0].dist;

    SIVec sameDistSIVec;
    int s = static_cast<int>(siVec.size());
    for (int i = 0; i < s; i++)
    {
        if (auto si = siVec[i]; abs(currentDist - si.dist) < tol)
        {
            sameDistSIVec.push_back(si);
        }
        else
        {
            siMatrix.push_back(sameDistSIVec);
            sameDistSIVec.clear();
            sameDistSIVec.push_back(si);
            currentDist = si.dist;
        }

        if (i == s - 1)
        {
            siMatrix.push_back(sameDistSIVec);
        }
    }

    return siMatrix;
}

static bool angleLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.angle < si2.angle;
}

static bool angleMoreThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.angle > si2.angle;
}

static bool distLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.dist < si2.dist;
}

static bool xLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.rect.Xmin < si2.rect.Xmin;
}

static bool xMoreThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.rect.Xmax > si2.rect.Xmax;
}

static bool yLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.rect.Ymin < si2.rect.Ymin;
}

static bool yMoreThan(ShapeInfo& si1, ShapeInfo& si2)
{
    return si1.rect.Ymax > si2.rect.Ymax;
}

static bool xLessYLess(ShapeInfo& si1, ShapeInfo& si2)
{
    if (si1.rect.Xmin < si2.rect.Xmin)
    {
        return true;
    }

    if (si1.rect.Ymin < si2.rect.Ymin)
    {
        return true;
    }

    return false;
}

static bool yLessXLess(ShapeInfo& si1, ShapeInfo& si2)
{
    int tol = 50;
    int deltaY = si1.rect.Ymin - si2.rect.Ymin;
    int positiveDeltaY = abs(deltaY);
    if (deltaY < 0 && positiveDeltaY > tol)
    {
        return true;
    }

    if (positiveDeltaY < tol)
    {
        if (si1.rect.Xmin < si2.rect.Xmin)
        {
            return true;
        }
    }

    return false;
}

static bool yMoreXLess(ShapeInfo& si1, ShapeInfo& si2)
{
    int tol = 50;
    int deltaY = si1.rect.Ymax - si2.rect.Ymax;
    int positiveDeltaY = abs(deltaY);
    if (deltaY > 0 && positiveDeltaY > tol)
    {
        return true;
    }

    if (positiveDeltaY < tol)
    {
        if (si1.rect.Xmin > si2.rect.Xmin)
        {
            return true;
        }
    }

    return false;
}

static bool angleLessThanDistLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    if (si1.angle < si2.angle)
    {
        return true;
    }
    return false;
}

static bool angleMoreThanDistLessThan(ShapeInfo& si1, ShapeInfo& si2)
{
    if (si1.angle > si2.angle)
    {
        return true;
    }
    return false;
}

static void updateAngle(SIVec& siVec, MxPoint pc)
{
    for (auto& si : siVec)
    {
        auto localPC = si.rect.CenterPoint();
        int vec1X = (localPC.x() - pc.x()) / DATA_UNIT;
        int vec1Y = (localPC.y() - pc.y()) / DATA_UNIT;
        int vec2X = 1;
        int vec2Y = 0;

        // angle
        double angle = GeoUtility::calcVecAngle(vec1X, vec1Y, vec2X, vec2Y);
        angle = GeoUtility::adjustAngleByVec(abs(angle), vec1X, vec1Y);
        si.angle = angle;
    }
}

static void updateInfoByCenterX(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        auto pc = si.rect.CenterPoint();
        si.dist = pc.x();
    }
}

static void updateInfoByCenterY(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        auto pc = si.rect.CenterPoint();
        si.dist = pc.y();
    }
}

static void updateInfoByMaxX(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        si.dist = si.rect.Xmax;
    }
}

static void updateInfoByMinX(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        si.dist = si.rect.Xmin;
    }
}

static void updateInfoByMaxY(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        si.dist = si.rect.Ymax;
    }
}

static void updateInfoByMinY(SIVec& siVec)
{
    for (auto& si : siVec)
    {
        si.dist = si.rect.Ymin;
    }
}

static void updateInfoForInnerFirst(SIVec& siVec, MxPoint center)
{
    for (auto& si : siVec)
    {
        auto pc = si.rect.CenterPoint();
        int vec1X = (pc.x() - center.x()) / DATA_UNIT;
        int vec1Y = (pc.y() - center.y()) / DATA_UNIT;
        int vec2X = 1;
        int vec2Y = 0;

        // angle
        double angle = GeoUtility::calcVecAngle(vec1X, vec1Y, vec2X, vec2Y);
        angle = GeoUtility::adjustAngleByVec(abs(angle), vec1X, vec1Y);
        si.angle = angle;

        // dist
        double dist = GeoUtility::ptToPtDist(GeoUtility::toMPoint(si.rect.CenterPoint()), center);
        si.dist = dist;

        // pt
        si.centerPt = GeoUtility::toMPoint(si.rect.CenterPoint());
        if (!si.edges.empty())
        {
            auto pFirstEdge = GeoUtility::firstEdge(si.edges[0]);
            if (pFirstEdge)
            {
                si.firstPt = pFirstEdge->GetFirstPoint();
            }
        }
    }
}

static void updateArea(SIVec& siVec)
{
    double ratio = DATA_UNIT;

    for (auto& si : siVec)
    {
        int w = si.rect.Width();
        int h = si.rect.Height();

        // horizontal/vertical segment.
        if (si.edges.size() == 1)
        {
            auto pDraw = si.edges.at(0);

            auto pCurve = dynamic_cast<Curve*>(pDraw);
            if (pCurve)
            {
                int n = pCurve->GetEleListCount();
                if (n == 1)
                {
                    auto pEle = pCurve->GetEleListNode(0);
                    if (pEle->getElementType() == ELEMENT_POLYLINE)
                    {
                        auto pPolyline = dynamic_cast<ElePolyPtr>(pEle);

                        if (pPolyline)
                        {
                            int nPt = pPolyline->GetPtListCount();
                            if (nPt == 2)
                            {
                                auto p1 = pPolyline->GetPtListNode(0);
                                auto p2 = pPolyline->GetPtListNode(1);

                                if (GeoUtility::samePoint(p1, p2))
                                {
                                    si.area = 0;
                                    continue;
                                }

                                int x1 = p1.x();
                                int y1 = p1.y();
                                int x2 = p2.x();
                                int y2 = p2.y();

                                double factorForOrthogonalSeg = 0.00001;
                                if (abs(x1 - x2) < g_tol_3)
                                {
                                    si.area = abs(y1 - y2) * factorForOrthogonalSeg;
                                    continue;
                                }

                                if (abs(y1 - y2) < g_tol_3)
                                {
                                    si.area = abs(x1 - x2) * factorForOrthogonalSeg;
                                    continue;
                                }
                            }
                        }
                    }

                    else if (pEle->getElementType() == ELEMENT_POINT)
                    {
                        si.area = 0;
                        continue;
                    }
                }
            }
        }

        si.area = (w / ratio) * (h / ratio);
    }
}

static int findNearest(ShapeInfo& si, SIVec& siVec)
{
    int index = -1;
    int minDist = 0;
    MxPoint pt = GeoUtility::toMPoint(si.rect.CenterPoint());

    int s = siVec.size();
    for (int i = 0; i < s; i++)
    {
        auto& localSr = siVec[i];
        MxPoint pc = GeoUtility::toMPoint(localSr.rect.CenterPoint());
        double dist = GeoUtility::ptToPtDist(pt, pc);
        if (i == 0)
        {
            minDist = dist;
            index = 0;
        }
        else if (dist < minDist)
        {
            minDist = dist;
            index = i;
        }
    }

    return index;
}

static SIVec siMatrixToSiVec(SIMatrix& siMatrix)
{
    SIVec resultSIVec;

    int s = siMatrix.size();
    for (int i = 0; i < s; i++)
    {
        auto& siArr = siMatrix[i];

        int index = 0;
        if (i > 0 && !resultSIVec.empty())
        {
            auto lastSr = resultSIVec[resultSIVec.size() - 1];
            const int localIndex = findNearest(lastSr, siArr);

            if (localIndex >= 0)
            {
                index = localIndex;
            }
        }

        size_t s0 = siArr.size();
        for (size_t j = 0; j < s0; j++)
        {
            auto& si = siArr[(j + index) % s0];
            resultSIVec.push_back(si);
        }
    }

    return resultSIVec;
}

static DShapes siVecToShapes(SIVec& resultSIVec)
{
    DShapes results;
    for (auto& si : resultSIVec)
    {
        for (auto pDraw : si.edges)
        {
            results.push_back(pDraw);
        }
    }

    return results;
}

static SIVec shapesToSiVec(DShapes& shapes)
{
    SIVec siVec;

    siVec.resize(shapes.size(), {});

    auto calcSI = [&](CDraw* pShape)
        {
            ShapeInfo si;
            si.rect = pShape->CalcRect();
            si.edges.push_back(pShape);
            return si;
        };

    std::transform(std::execution::par, shapes.begin(), shapes.end(), siVec.begin(), calcSI);

    return siVec;
}

static void rectToRings(CRectEx& rect, MxPoint& pc, int shapeAmount, std::vector<double>& rings)
{
    int w = rect.Width();
    int h = rect.Height();

    int nRing = 5;
    if (shapeAmount < 10)
    {
        nRing = 1;
    }

    int d = std::max(w, h);
    int r = d / 2;

    for (int i = 0; i < nRing; i++)
    {
        rings.push_back(r / nRing * i);
    }

    pc = GeoUtility::toMPoint(rect.CenterPoint());
}

static int calcRingIndex(MxPoint pt, MxPoint pc, std::vector<double>& rings)
{
    double dist = GeoUtility::ptToPtDist(pt, pc);

    double tol = 1e-6;
    int index = -1;
    for (int i = static_cast<int>(rings.size()) - 1; i >= 0; i--)
    {
        double currentR = rings[i];
        if (dist > currentR || abs(dist - currentR) < tol)
        {
            index = i;
            break;
        }
    }

    return index;
}

static void splitSiVecByRings(SIVec& siVec, MxPoint pc, std::vector<double>& rings, SIMatrix& siMatrix)
{
    siMatrix.clear();

    int nRing = static_cast<int>(rings.size());
    for (int i = 0; i < nRing + 1; i++)
    {
        SIVec localSiVec;
        siMatrix.push_back(localSiVec);
    }

    for (auto& si : siVec)
    {
        MxPoint center = GeoUtility::toMPoint(si.rect.CenterPoint());

        double dist = GeoUtility::ptToPtDist(center, pc);
        int index = calcRingIndex(center, pc, rings);
        si.ring = index;
        si.dist = dist;

        if (index >= 0)
        {
            siMatrix[index].push_back(si);
        }
    }
}

static void sortSrInRings(SIVec& inSiVec, MxPoint pc, bool ccw)
{
    updateAngle(inSiVec, pc);

    auto comparator = ccw ? angleLessThanDistLessThan : angleMoreThanDistLessThan;
    std::sort(inSiVec.begin(), inSiVec.end(), comparator);
}

static CRectEx calcShapesRect(SIVec siVec)
{
    CRectEx bigRect;
    if (siVec.empty())
    {
        return bigRect;
    }

    bigRect = siVec[0].rect;
    for (auto& si : siVec)
    {
        bigRect = bigRect.UnionRect(bigRect, si.rect);
    }

    return bigRect;
}

static bool findPtGridIdx(CRectEx& rect, MxPoint pt, int nGrid, int& xIdx, int& yIdx)
{
    //int nGrid = 10;
    int w = rect.Width();
    int h = rect.Height();
    int minX = rect.Xmin;
    int minY = rect.Ymin;
    int wStep = w / nGrid;
    int hStep = h / nGrid;

    xIdx = (pt.x() - minX) / wStep;
    yIdx = (pt.y() - minY) / hStep;

    if (xIdx == nGrid)
    {
        xIdx = nGrid - 1;
    }
    if (yIdx == nGrid)
    {
        yIdx = nGrid - 1;
    }

    return true;
}

static bool isValidGrid(int xIdx, int yIdx, vector<vector<vector<SiInfo>>>& shapeGridMat,
    vector<vector<bool>>& gridCheckedMat)
{
    if (yIdx >= static_cast<int>(gridCheckedMat.size()) || xIdx >= static_cast<int>(gridCheckedMat[yIdx].size()) ||
        gridCheckedMat[yIdx][
            xIdx])
    {
        return false;
    }

    int nRow = static_cast<int>(shapeGridMat.size());
    int nCol = 0;
    if (!shapeGridMat.empty())
    {
        nCol = static_cast<int>(shapeGridMat[0].size());
    }

    if (xIdx < 0 || yIdx < 0 || xIdx > nRow - 1 || yIdx > nCol - 1)
    {
        return false;
    }

    int s = static_cast<int>(shapeGridMat[yIdx][xIdx].size());
    bool allWalked = true;
    for (auto& info : shapeGridMat[yIdx][xIdx])
    {
        if (!info.walked)
        {
            allWalked = false;
            break;
        }
    }

    return s > 0 && !allWalked;
}

static bool findNearestGridByGrid(int xIdx, int yIdx, vector<vector<vector<SiInfo>>>& shapeGridMat, int& nearXIdx,
    int& nearYIdx)
{
    int nRow = static_cast<int>(shapeGridMat.size());
    int nCol = 0;
    if (!shapeGridMat.empty())
    {
        nCol = static_cast<int>(shapeGridMat[0].size());
    }

    int minDist = 99999;
    int x = -1;
    int y = -1;
    bool found = false;

    for (int i = 0; i < nRow; i++)
    {
        for (int j = 0; j < nCol; j++)
        {
            if (shapeGridMat[i][j].empty())
            {
                continue;
            }

            for (auto& item : shapeGridMat[i][j])
            {
                if (item.walked)
                {
                    continue;
                }

                int localDist = i + j;
                if (localDist < minDist)
                {
                    minDist = localDist;
                    x = i;
                    y = j;
                    found = true;
                }
            }
        }
    }

    if (found && x >= 0 && y >= 0)
    {
        nearXIdx = x;
        nearYIdx = y;
        return true;
    }

    return false;
}

static bool findNearestGridByPt(CRectEx& rect, MxPoint pt, int nGrid, vector<vector<vector<SiInfo>>>& shapeGridMat,
    int& nearXIdx, int& nearYIdx)
{
    int xIdx = -1;
    int yIdx = -1;
    findPtGridIdx(rect, pt, nGrid, xIdx, yIdx);

    if (xIdx < 0 || yIdx < 0)
    {
        return false;
    }

    // 从上一次切割过的图形的终点出发，所检查过的格子。
    int nRow = static_cast<int>(shapeGridMat.size());
    int nCol = 0;
    if (!shapeGridMat.empty())
    {
        nCol = static_cast<int>(shapeGridMat[0].size());
    }

    vector<vector<bool>> gridCheckedMat(nRow, vector<bool>(nCol));
    gridCheckedMat[yIdx][xIdx] = true;

    bool ok = findNearestGridByGrid(xIdx, yIdx, shapeGridMat, nearXIdx, nearYIdx);
    return ok;
}

static std::vector<Curve*> filterOutBlockedShapes(Curve* pShape, std::vector<Curve*>& shapes)
{
    std::set<Curve*> blockedShapeSet;
    std::set<Curve*> unBlockedShapeSet;

    auto rect1 = pShape->CalcRect();

    for (size_t i = 0; i < shapes.size(); i++)
    {
        auto pShape2 = shapes[i];
        if (pShape2 == pShape)
        {
            continue;
        }

        if (blockedShapeSet.find(pShape2) != blockedShapeSet.end())
        {
            continue;
        }

        auto rect2 = pShape2->CalcRect();

        for (size_t j = i + 1; j < shapes.size(); j++)
        {
            auto pShape3 = shapes[j];
            if (pShape3 == pShape)
            {
                continue;
            }

            if (blockedShapeSet.find(pShape2) != blockedShapeSet.end())
            {
                continue;
            }

            auto rect3 = pShape3->CalcRect();

            if (isBlocked(rect1, rect2, rect3))
            {
                blockedShapeSet.insert(pShape3);
            }

            if (isBlocked(rect1, rect3, rect2))
            {
                blockedShapeSet.insert(pShape2);
            }
        }
    }

    std::set<Curve*> shapeSet(shapes.begin(), shapes.end());
    std::set<Curve*> diffSet;

    std::set_difference(shapeSet.begin(), shapeSet.end(),
        blockedShapeSet.begin(), blockedShapeSet.end(),
        std::inserter(diffSet, diffSet.begin()));

    diffSet.erase(pShape);

    std::vector<Curve*> unBlockedShapes{ diffSet.begin(), diffSet.end() };
#if DEBUG_SORT
    std::vector<std::int64_t> ids = getDrawIds(unBlockedShapes);
#endif

    return unBlockedShapes;
}

static std::vector<Curve*> adjustStartWithStartingCurveByNearest(Curve* pStartCrv, std::vector<Curve*>& curves)
{
    if (!pStartCrv || curves.empty())
    {
        return {};
    }

    //double totalEmptyMoveLen1 = BusinessUtility::calcEmptyMoveLen(curves);

#if DEBUG_SORT
    std::vector<std::int64_t> ids1 = getDrawIds(curves);
#endif

    Curve* pLastCrv = pStartCrv;
    std::vector<Curve*> sortedVec;
    std::set<Curve*> toSortedSet( curves.begin(), curves.end() );

    bool success = true;
    while (!toSortedSet.empty())
    {
#if DEBUG_SORT
        auto id1 = pLastCrv->getUid();
        auto fp1 = pLastCrv->GetFirstPoint();
#endif

        std::vector<Curve*> localToSorted{ toSortedSet.begin(), toSortedSet.end() };
        auto unBlockedShapes = filterOutBlockedShapes(pLastCrv, localToSorted);

        if (auto maybeCurveInterInfo = BusinessUtility::calcToCurvesMinDist(pLastCrv, unBlockedShapes))
        {
            auto curveInterInfo = maybeCurveInterInfo.value();
            auto pNearestCrv = curveInterInfo.pCurve2;

#if DEBUG_SORT
            auto id2 = pNearestCrv->getUid();
            auto fp2 = pNearestCrv->GetFirstPoint();
#endif

            sortedVec.push_back(pNearestCrv);
            toSortedSet.erase(pNearestCrv);

            {
                int eleId1 = curveInterInfo.eleId1;
                int subId1 = curveInterInfo.subId1;
                auto pt1 = curveInterInfo.pt1;

                [[maybe_unused]] bool ok1 = GeoUtility::adjustCurveStartPointOneShot(pLastCrv, eleId1, subId1, pt1);
            }

            {
                int eleId2 = curveInterInfo.eleId2;
                int subId2 = curveInterInfo.subId2;
                auto pt2 = curveInterInfo.pt2;

                [[maybe_unused]] bool ok2 = GeoUtility::adjustCurveStartPointOneShot(pNearestCrv, eleId2, subId2, pt2);
            }

            pLastCrv = pNearestCrv;
        }
        else
        {
            success = false;
            sortedVec = curves;

            break;
        }
    }

#if DEBUG_SORT
    std::vector<std::int64_t> ids2 = getDrawIds(sortedVec);
#endif

    //double totalEmptyMoveLen2 = BusinessUtility::calcEmptyMoveLen(sortedVec);

    return sortedVec;
}

static std::vector<Curve*> getNearByRect(CRectEx rect, std::vector<Curve*>& curves)
{
    std::vector<Curve*> nearCurves;

    for (auto pCrv : nearCurves)
    {
        auto localRect = pCrv->CalcRect();

        CRectEx tmpRect;
        if (rect.IntersectRect(localRect, tmpRect))
        {
            nearCurves.push_back(pCrv);
        }
    }

    return nearCurves;
}

static bool allIntersectByRect(CRectEx rect, std::vector<Curve*>& curves)
{
    std::vector<Curve*> nearCurves;

    for (auto pCrv : nearCurves)
    {
        auto localRect = pCrv->CalcRect();

        CRectEx tmpRect;
        if (!rect.IntersectRect(localRect, tmpRect))
        {
            return false;
        }
    }

    return true;
}

template <typename Container>
static auto getNearestByStart(MxPoint checkPt, Container& container)
{
    int minDist = std::numeric_limits<int>::max();
    Curve* pNearestCrv = nullptr;

    for (const auto& pCurve : container)
    {
        {
            auto pt = pCurve->GetFirstPoint();
            double dist = GeoUtility::ptToPtDist(pt, checkPt);
            if (dist < minDist)
            {
                minDist = dist;
                pNearestCrv = pCurve;
            }
        }
    }

    return pNearestCrv;
}

static std::optional<std::vector<Curve*>> adjustStartByEmptyMove(MxPoint p1, MxPoint p2, std::vector<Curve*>& curves,
    std::map<Curve*, std::vector<Curve*>>& fatherMap, bool adjustOpenPolylineStartToMid = false)
{
    int minX = std::min(p1.x(), p2.x());
    int minY = std::min(p1.y(), p2.y());
    int maxX = std::max(p1.x(), p2.x());
    int maxY = std::max(p1.y(), p2.y());
    CRectEx emptyMoveSegRect{ minX, minY, maxX, maxY };

    if (!allIntersectByRect(emptyMoveSegRect, curves))
    {
        return std::nullopt;
    }

    std::vector<std::vector<CurvePtInfo>> interInfoVec;
    for (auto pCrv : curves)
    {
        std::vector<CurvePtInfo> interInfos;
        EdgeRel rel = GeoUtility::calcSegCurveRel(p1, p2, pCrv, interInfos);

        if (rel == EdgeRel::EDGE_REL_DISJOINT || interInfos.empty())
        {
            return std::nullopt;
        }

        interInfoVec.push_back(interInfos);
    }

    for (size_t i = 0; i < curves.size(); i++)
    {
        auto pCrv = curves[i];

        CurvePtInfo curveInterInfo;
        int minDist = std::numeric_limits<int>::max();
        //int nearestToEndId = -1;

        for (size_t j = 0; j < interInfoVec[i].size(); j++)
        {
            auto pt = interInfoVec[i][j].pt;
            double dist = GeoUtility::ptToPtDist(pt, p2);
            if (dist < minDist)
            {
                minDist = dist;
                curveInterInfo = interInfoVec[i][j];
            }
        }

        int eleId1 = curveInterInfo.eleId;
        int subId1 = curveInterInfo.ptId;
        auto pt1 = curveInterInfo.pt;

        if (!adjustOpenPolylineStartToMid && !pCrv->IsClosed())
        {
            auto lp = pCrv->GetLastPoint();
            if (!GeoUtility::samePoint(pt1, lp))
            {
                continue;
            }
        }

       [[maybe_unused]]  bool ok1 = GeoUtility::adjustCurveStartPointOneShot(pCrv, eleId1, subId1, pt1);
    }

    return curves;
}

static std::optional<std::vector<Curve*>> tryAdjustOnce(std::vector<Curve*>& curves,
    std::map<Curve*, std::vector<Curve*>>& fatherMap,
    int startPos, int endPos)
{
    std::vector<Curve*> tmpCurves{ curves.begin() + startPos, curves.begin() + endPos + 1 };

    bool hasSon = false;
    std::set<int> hierarchyIdSet;
    for (auto pCrv : tmpCurves)
    {
        hierarchyIdSet.insert(pCrv->iParentLevel + 1);

        if (fatherMap.find(pCrv) != fatherMap.end())
        {
            hasSon = true;
        }
    }

    if (hierarchyIdSet.size() == 1 && hasSon)
    {
        return std::nullopt;
    }

#if DEBUG_SORT
    std::vector<std::int64_t> ids = getDrawIds(tmpCurves);
#endif

    std::vector<MxPoint> ptVec;
    for (auto pCrv : tmpCurves)
    {
        ptVec.push_back(pCrv->GetFirstPoint());
    }

    auto pStartCrv = curves[startPos];
    auto pEndCrv = curves[endPos];
    auto p1 = pStartCrv->GetFirstPoint();
    auto p2 = pEndCrv->GetFirstPoint();

    // don't adjust the start points of the first & last curves
    std::vector<Curve*> toAdjustCurves{ curves.begin() + startPos + 1, curves.begin() + endPos };

    auto maybeAdjustedCurves = adjustStartByEmptyMove(p1, p2, toAdjustCurves, fatherMap);
    return maybeAdjustedCurves;
}

static bool allPointsOnSameLine(const std::vector<MxPoint>& points, int tol = g_tol_50)
{
    size_t nPts = points.size();

    if (nPts < 3)
    {
        return true;
    }

    MxPoint p1 = points.front();
    MxPoint p2 = points.back();

    for (int i = 1; i < nPts - 1; i++)
    {
        auto pt = points[i];

        MxPoint nearestPt;
        double dist;
        if (!GeoUtility::calcFootOnSeg(pt, p1, p2, nearestPt, dist))
        {
            return false;
        }

        if (dist > tol)
        {
            return false;
        }
    }

    return true;
}

static bool allStartPointsOnSameLine(std::vector<Curve*>& curves, int tol = g_tol_50)
{
    std::vector<MxPoint> points;

    for (auto pCrv : curves)
    {
        auto ps = pCrv->GetFirstPoint();
        points.push_back(ps);
    }

    return allPointsOnSameLine(points, tol);
}

static std::vector<Curve*> adjustStartByEmptyMove(std::vector<Curve*>& curves, std::map<Curve*, std::vector<Curve*>>& fatherMap)
{
    size_t s = curves.size();
    if (s <= 2)
    {
        return curves;
    }

    int startPos = 0;
    int bigStep = 3;
    int smallStep = 2;

    std::vector<Curve*> sortedCurves;

    while (startPos < s - 1)
    {
        int endPos = startPos;

        if (startPos + bigStep < s)
        {
            endPos = startPos + bigStep;

            if (allStartPointsOnSameLine(curves))
            {
                startPos = endPos;
                continue;
            }

            auto maybeAdjustedCurves = tryAdjustOnce(curves, fatherMap, startPos, endPos);
            if (maybeAdjustedCurves)
            {
                startPos = endPos;
                continue;
            }
        }

        if (startPos + smallStep < s)
        {
            endPos = startPos + smallStep;

            if (allStartPointsOnSameLine(curves))
            {
                startPos = endPos;
                continue;
            }

            auto maybeAdjustedCurves = tryAdjustOnce(curves, fatherMap, startPos, endPos);

            if (maybeAdjustedCurves)
            {
                startPos = endPos;
                continue;
            }
        }

        startPos += 1;
    }

    return sortedCurves;
}

// keep curves in the order as they are
static void adjustStartOnly(std::vector<Curve*>& curves, bool allowChangeOutContourStartPt, bool allowChangeHoleStartPt)
{
    for (size_t i = 1; i < curves.size(); i++)
    {
        auto pCurve1 = curves[i - 1];
        auto pCurve2 = curves[i];

        int nHierarchyLayer1 = pCurve1->iParentLevel + 1;
        int nHierarchyLayer2 = pCurve2->iParentLevel + 1;
        bool isOutContour1 = (nHierarchyLayer1 % 2 == 0);
        bool isOutContour2 = (nHierarchyLayer2 % 2 == 0);

        auto maybeCurveDistInfo = BusinessUtility::calcCurvesMinDist(pCurve1, pCurve2);

        if (!maybeCurveDistInfo)
        {
            continue;
        }

        auto curveDistInfo = maybeCurveDistInfo.value();
        //auto pNearestCrv = curveDistInfo.pCurve2;

#if DEBUG_SORT
        auto id2 = pNearestCrv->getUid();
        auto fp2 = pNearestCrv->GetFirstPoint();
#endif

        if ((isOutContour1 && allowChangeOutContourStartPt) || (!isOutContour1 && allowChangeHoleStartPt))
        {
            int eleId1 = curveDistInfo.eleId1;
            int subId1 = curveDistInfo.subId1;
            auto pt1 = curveDistInfo.pt1;

            [[maybe_unused]] bool ok1 = GeoUtility::adjustCurveStartPointOneShot(pCurve1, eleId1, subId1, pt1);
        }

        if ((isOutContour2 && allowChangeOutContourStartPt) || (!isOutContour2 && allowChangeHoleStartPt))
        {
            int eleId2 = curveDistInfo.eleId2;
            int subId2 = curveDistInfo.subId2;
            auto pt2 = curveDistInfo.pt2;

            [[maybe_unused]] bool ok2 = GeoUtility::adjustCurveStartPointOneShot(pCurve2, eleId2, subId2, pt2);
        }
    }
}

static std::vector<Curve*> adjustStartOfSameLevelByNearest(std::vector<Curve*>& curves)
{
    if (curves.empty())
    {
        return {};
    }

    //double totalEmptyMoveLen1 = BusinessUtility::calcEmptyMoveLen(curves);

#if DEBUG_SORT
    std::vector<std::int64_t> ids1 = getDrawIds(curves);
#endif

    Curve* pLastCrv = curves[0];
    std::vector<Curve*> toSortedVec{ curves.begin() + 1, curves.end() };

    std::vector<Curve*> sortedVec = adjustStartWithStartingCurveByNearest(pLastCrv, toSortedVec);
    sortedVec.insert(sortedVec.begin(), pLastCrv);

    return sortedVec;
}

template <typename T>
static void g_findNearShapes(double minX, double minY, double maxX, double maxY,
    const RTree<T*, double, 2>& shapeTree, std::vector<T*>& nearShapes, int maxHits = 3)
{
    double min[2];
    double max[2];
    min[0] = minX;
    min[1] = minY;
    max[0] = maxX;
    max[1] = maxY;

    nearShapes.clear();
    auto visitor = [&nearShapes, maxHits](T* pShapeInLoop, double)
        {
            nearShapes.push_back(pShapeInLoop);
            return nearShapes.size() < maxHits;
        };

    [[maybe_unused]]auto count = shapeTree.NNSearch(min, max, visitor);
}

static SORT_METHOD smartToSpecific(int type)
{
    //零件间排序类型 0.栅格排序 1.局部空移最短路径 2.小图优先 3.从内到外 4.从左到右 5.从右到左 6.从上到下
    //7.从下到上  8.顺时针  9.逆时针

    if (0 == type)
    {
        return SORT_LATTICE;
    }

    if (1 == type)
    {
        return SORT_NEAREST;
    }

    if (2 == type)
    {
        return SORT_SMALL_FIRST;
    }

    if (3 == type)
    {
        return SORT_INNER_FIRST;
    }

    if (4 == type)
    {
        return SORT_LEFT_TO_RIGHT;
    }

    if (5 == type)
    {
        return SORT_RIGHT_TO_LEFT;
    }

    if (6 == type)
    {
        return SORT_TOP_TO_BOT;
    }

    if (7 == type)
    {
        return SORT_BOT_TO_TOP;
    }

    if (8 == type)
    {
        return SORT_CW;
    }

    if (9 == type)
    {
        return SORT_CCW;
    }

    return SORT_NEAREST;
}

static SORT_METHOD innerSortTypeToMethod(int type)
{
    if (0 == type)
    {
        return SORT_NEAREST;
    }

    if (1 == type)
    {
        return SORT_SMALL_FIRST;
    }

    if (2 == type)
    {
        return SORT_INNER_FIRST;
    }

    if (3 == type)
    {
        return SORT_LEFT_TO_RIGHT;
    }

    if (4 == type)
    {
        return SORT_RIGHT_TO_LEFT;
    }

    if (5 == type)
    {
        return SORT_TOP_TO_BOT;
    }

    if (6 == type)
    {
        return SORT_BOT_TO_TOP;
    }

    if (7 == type)
    {
        return SORT_CW;
    }

    if (8 == type)
    {
        return SORT_CCW;
    }

    return SORT_NEAREST;
}

std::vector<Curve*> getCurvesOfDrawings(std::vector<CDraw*>& drawings, std::map<Curve*, CDraw*>& virtualCrvToDrawMap)
{
    std::vector<Curve*> allCurves;

    std::vector<CGroup*> groups;
    std::vector<CDraw*> validDrawings;

    for (auto pDraw : drawings)
    {
        if (pDraw->getDrawType() != DRAWTYPE_GROUP)
        {
            validDrawings.push_back(pDraw);
            continue;
        }

        auto pGroup = static_cast<CGroup*>(pDraw);
        if (!pGroup)
        {
            validDrawings.push_back(pDraw);
            continue;
        }

        auto groupType = pGroup->getGroupType();
        if (groupType != GT_COEDGE && groupType != GT_FLYCUT)
        {
            validDrawings.push_back(pDraw);
            continue;
        }

        groups.push_back(pGroup);
    }

    // explode to curves
    std::map<CDraw*, CDraw*> edgeToShapeMap;
    std::map<CDraw*, std::vector<Curve*>> shapeToEdgesMap;
    GeoUtility::explodeToMap(validDrawings, edgeToShapeMap, shapeToEdgesMap);

    for (auto item : shapeToEdgesMap)
    {
        allCurves.insert(allCurves.end(), item.second.begin(), item.second.end());
    }

    for (auto pGroup : groups)
    {
        auto rect = pGroup->CalcRect();

        auto pCrv = new Curve();

        auto pPoly = new ElementPolyline();
        // to make sure it is not necessary to adjust start point.
        pPoly->setTechType(TECH_FLYCUT_OFF);

        MxPoint p1 = GeoUtility::getRectCorner(rect, 1);
        MxPoint p2 = GeoUtility::getRectCorner(rect, 2);
        MxPoint p3 = GeoUtility::getRectCorner(rect, 3);
        MxPoint p4 = GeoUtility::getRectCorner(rect, 4);
        pPoly->AddPoint(p1);
        pPoly->AddPoint(p2);
        pPoly->AddPoint(p3);
        pPoly->AddPoint(p4);

        pCrv->append(pPoly);

        allCurves.push_back(pCrv);
        virtualCrvToDrawMap[pCrv] = pGroup;
    }

    return allCurves;
}

template <typename T>
class SortStrategy;
class SideSortStrategy;
class InnerFirstSortStrategy;
class ClockSortStrategy;
class SmallFirstSortStrategy;
class GridSortStrategy;
class LatticeSortStrategy;
class NearestSortStrategy;

template <typename T>
static std::shared_ptr<SortStrategy<T>> makeStrategy(SORT_METHOD sortMethod, const ParametersOfSort& parameters,
    int nShapes, bool bFullMatrix = false)
{
    std::shared_ptr<SortStrategy<T>> pStrategy;

    if (sortMethod == SORT_SMART)
    {
        sortMethod = smartToSpecific(parameters.nPieceOutsideSortType);
    }

    if (sortMethod == SORT_SMALL_FIRST && bFullMatrix)
    {
        sortMethod = SORT_LEFT_TO_RIGHT;
    }

    switch (sortMethod)
    {
    case SORT_LEFT_TO_RIGHT:
    case SORT_RIGHT_TO_LEFT:
    case SORT_TOP_TO_BOT:
    case SORT_BOT_TO_TOP:
    {
        pStrategy = std::make_shared<SideSortStrategy>();
        break;
    }

    case SORT_INNER_FIRST:
    {
        pStrategy = std::make_shared<InnerFirstSortStrategy>();
        break;
    }

    case SORT_CW:
    {
        pStrategy = std::make_shared<ClockSortStrategy>();
        pStrategy->setSortMethod(SORT_CW);
        break;
    }

    case SORT_CCW:
    {
        pStrategy = std::make_shared<ClockSortStrategy>();
        pStrategy->setSortMethod(SORT_CCW);
        break;
    }

    case SORT_SMALL_FIRST:
    {
        pStrategy = std::make_shared<SmallFirstSortStrategy>();
        break;
    }

    case SORT_GRID:
    {
        pStrategy = std::make_shared<GridSortStrategy>();
        break;
    }

    case SORT_LATTICE:
    {
        pStrategy = std::make_shared<LatticeSortStrategy>();

        auto pLatticeStrategy = std::dynamic_pointer_cast<LatticeSortStrategy>(pStrategy);
        if (pLatticeStrategy)
        {
            bool bVerticalLattice = (parameters.nGridSortDir == 1);
            // min allowed : 10 mm
            double zoneSize = std::fmax(parameters.dGridSortZoneSize * DATA_UNIT, 10 * DATA_UNIT);
            LATTICE_ROUTE_STYLE routeStyle = (0 == parameters.nGridSortRouteStyle) ? ROUTE_SNAKE : ROUTE_Z;
            bool splitOddEvenZone = (1 == parameters.nEnableIntervalCut);

            bool allowChangeDir = !parameters.nDisableChangeCutDir;
            bool allowAdjustOutContourStart = parameters.nSmartSortOutsideFrame;
            bool allowAdjustInContourStart = parameters.nSmartSortInsideFrame;

            pLatticeStrategy->setParams(bVerticalLattice, zoneSize, routeStyle, splitOddEvenZone,
                allowChangeDir, allowAdjustOutContourStart, allowAdjustInContourStart);
        }

        break;
    }

    case SORT_NEAREST:
    {
        pStrategy = std::make_shared<NearestSortStrategy>();
        auto pNearestStrategy = std::dynamic_pointer_cast<NearestSortStrategy>(pStrategy);
        if (pNearestStrategy)
        {
            pNearestStrategy->setAllowChangeDir(parameters.nDisableChangeCutDir == 0);
        }

        break;
    }

    case SORT_SMART:
    {
        pStrategy = std::make_shared<NearestSortStrategy>();
        break;
    }

    case SORT_MATRIX:
    {
        pStrategy = std::make_shared<LatticeSortStrategy>();
    }

    case SORT_NONE:
    case SORT_KNIFE:
    case SORT_MANUAL:

    default:
    {
        pStrategy = std::make_shared<NearestSortStrategy>();
        break;
    }
    }

    if (pStrategy)
    {
        pStrategy->setSortMethod(sortMethod);
    }

    return pStrategy;
}

template <typename T>
class SortStrategy
{
public:
    virtual ~SortStrategy() = default;

    virtual std::vector<T> sort(std::vector<T>&) = 0;

    virtual void setSortMethod(SORT_METHOD sortMethod) = 0;

    virtual SORT_METHOD getSortMethod() = 0;
};

template <typename T>
class SortStrategyImpl : public SortStrategy<T>
{
public:
    std::vector<T> sort(std::vector<T>&) override { return {}; };

    void setSortMethod(SORT_METHOD sortMethod) override { m_sortMethod = sortMethod; };
    SORT_METHOD getSortMethod() override { return m_sortMethod; };

protected:
    std::map<CDraw*, CRectEx> m_rectMap;

private:
    SORT_METHOD m_sortMethod = SORT_NONE;
};

class MatrixSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        bool byRow = !m_bVertical;
        auto maybeMatrix = GeoUtility::toMatrix(shapes, byRow);
        if (!maybeMatrix)
        {
            return shapes;
        }

        auto shapeMatrix = maybeMatrix.value();

        // reverse shape lines
        //if ((byRow && (MATRIX_SORT_FROM_LEFT_TOP == m_ePosition || MATRIX_SORT_FROM_RIGHT_TOP == m_ePosition)) ||
        //    (!byRow && (MATRIX_SORT_FROM_RIGHT_TOP == m_ePosition || MATRIX_SORT_FROM_RIGHT_BOT == m_ePosition))) {
        //    std::reverse(shapeMatrix.begin(), shapeMatrix.end());
        //}

        // reverse shapes in a single line
        //if (m_bUTurning) {
        //    bool bReverseEvenLine = false;
        //    if (shapeMatrix.size() > 0 && shapeMatrix[0].size() > 1) {
        //        auto pFirstShape = shapeMatrix[0].front();
        //        auto pLastShape = shapeMatrix[0].back();
        //        double dist1 = GeoUtility::ptToPtDist(pFirstShape->GetLastPoint(), m_lastPt);
        //        double dist2 = GeoUtility::ptToPtDist(pLastShape->GetLastPoint(), m_lastPt);

        //        if (dist2 < dist1) {
        //            bReverseEvenLine = true;
        //        }
        //    }

        //    int startLineId = bReverseEvenLine ? 0 : 1;
        //    for (size_t i = startLineId; i < shapeMatrix.size(); i += 2) {
        //        std::reverse(shapeMatrix[i].begin(), shapeMatrix[i].end());
        //    }
        //}

        auto visitor = [&](CDraw* pShape1, CDraw* pShape2)
            {
                auto rect1 = pShape1->CalcRect();
                auto rect2 = pShape2->CalcRect();

                double dist1 = GeoUtility::calcPtToRectDist(m_lastPt, rect1);
                double dist2 = GeoUtility::calcPtToRectDist(m_lastPt, rect2);

                return dist1 < dist2;
            };

        for (size_t i = 0; i < shapeMatrix.size(); i++)
        {
#if DEBUG_SORT
            std::vector<std::int64_t> ids1 = getDrawIds(shapeMatrix[i]);
#endif

            std::sort(shapeMatrix[i].begin(), shapeMatrix[i].end(), visitor);

#if DEBUG_SORT
            std::vector<std::int64_t> ids2 = getDrawIds(shapeMatrix[i]);
#endif

            if (m_bUTurning && i % 2 == 1)
            {
                std::reverse(shapeMatrix[i].begin(), shapeMatrix[i].end());
            }

#if DEBUG_SORT
            std::vector<std::int64_t> ids3 = getDrawIds(shapeMatrix[i]);
#endif
            //int a = 1;
        }

        return flatten(shapeMatrix);
    };

    void setStartPosition(MATRIX_SORT_START_POS pos) { m_ePosition = pos; };
    void setLastPt(MxPoint pt) { m_lastPt = pt; };
    void setDirection(bool bVertical) { m_bVertical = bVertical; };
    void setTurningStyle(bool bUTurning) { m_bUTurning = bUTurning; };

private:
    bool m_bVertical = false;
    bool m_bUTurning = false;
    MxPoint m_lastPt{ 0, 0 };
    MATRIX_SORT_START_POS m_ePosition = MATRIX_SORT_FROM_LEFT_BOT;
};

// 最短空移路径
class NearestSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        DShapes sortedShapes = sortFromPosition(shapes, m_startPt);
        return sortedShapes;
    };

    MxPoint getStartPt() const { return m_startPt; };

    void setStartPt(MxPoint startPt) { m_startPt = startPt; };

    void buildShapeTree(std::vector<CDraw*>& shapes)
    {
        for (auto& pShape : shapes)
        {
            CRectEx rect = pShape->CalcRect();
            double minPt[2] = { static_cast<double>(rect.Xmin), static_cast<double>(rect.Ymin) };
            double maxPt[2] = { static_cast<double>(rect.Xmax), static_cast<double>(rect.Ymax) };

            if (auto pCurve = static_cast<Curve*>(pShape))
            {
                m_shapeTree.Insert(minPt, maxPt, pCurve);
            }
        }
    }

    void findNearShapes(CDraw* pShape, std::set<CDraw*>& shapeSet, std::vector<CDraw*>& nearShapes)
    {
        if (m_rectMap.find(pShape) == m_rectMap.end())
        {
            return;
        }

        auto lastPt = pShape->GetLastPoint();
        int x = lastPt.x();
        int y = lastPt.y();

        CRectEx rect = m_rectMap[pShape];

        double min[2]{ x - DATA_UNIT, y - DATA_UNIT };
        double max[2]{ x + DATA_UNIT, y + DATA_UNIT };

        size_t constexpr maxHits = 5;
        nearShapes.clear();
        auto visitor = [&nearShapes, &shapeSet, pShape, maxHits](CDraw* pShapeInLoop, double)
            {
                if (pShapeInLoop != pShape && shapeSet.find(pShapeInLoop) == shapeSet.end())
                {
                    nearShapes.push_back(pShapeInLoop);
                }

                return nearShapes.size() < maxHits;
            };

        [[maybe_unused]] auto count = m_shapeTree.NNSearch(min, max, visitor);
    }

    void findNearShapes(double minX, double minY, double maxX, double maxY, std::vector<Curve*>& nearShapes) const
    {
        int maxHits = 3;
        g_findNearShapes(minX, minY, maxX, maxY, m_shapeTree, nearShapes, maxHits);
    }

    int findUnSavedShape(const std::vector<CDraw*>& nearShapes)
    {
        int index = -1;
        int s = static_cast<int>(nearShapes.size());
        for (int i = 0; i < s; i++)
        {
            if (m_shapeSet.find(nearShapes[i]) != m_shapeSet.end())
            {
                continue;
            }
            index = i;
            break;
        }

        return index;
    }

    void clearSavedShape()
    {
        m_shapeSet.clear();
    }

    void sortByDistToPt(const MxPoint& pt, std::vector<CDraw*>& nearShapes) const
    {
        if (nearShapes.size() <= 1)
        {
            return;
        }

        using ShapeAndDist = std::pair<CDraw*, double>;
        std::vector<ShapeAndDist> shapeAndDists;

        for (auto pShape : nearShapes)
        {
            auto ps = pShape->GetFirstPoint();
            bool bOpen = false;
            if (m_bAllowChangeDir)
            {
                bOpen = BusinessUtility::isOpenCurve(pShape);
            }

            double dist = 0;
            if (m_bAllowChangeDir && bOpen)
            {
                auto pe = pShape->GetLastPoint();

                double dist1 = GeoUtility::ptToPtDist(ps, pt);
                double dist2 = GeoUtility::ptToPtDist(pe, pt);
                dist = std::min(dist1, dist2);
            }
            else
            {
                dist = GeoUtility::ptToPtDist(ps, pt);
            }

            shapeAndDists.push_back({ pShape, dist });
        }

        auto comp = [](std::pair<CDraw*, int> a, std::pair<CDraw*, int> b)
            {
                return a.second < b.second;
            };

        std::sort(shapeAndDists.begin(), shapeAndDists.end(), comp);

        nearShapes.clear();
        for (auto pr : shapeAndDists)
        {
            nearShapes.push_back(pr.first);
        }
    }

    DShapes sortFromPosition(DShapes& shapes, MxPoint pt)
    {
        DShapes sortedShapes;

        int nCol;
        int nRow;
        bool bEqualMatrix = GeoUtility::isEqualDistMatrix(shapes, nCol, nRow);
        GeoUtility::recordRects<CDraw*>(shapes, m_rectMap);

        CRectEx bigRect;
        auto maybeRect = GeoUtility::calcRect(m_rectMap);
        if (!maybeRect.has_value())
        {
            return shapes;
        }
        bigRect = maybeRect.value();

        // sort by SideSortStrategy
        if (bEqualMatrix)
        {
            return sortAsBySide(shapes, bigRect, nCol, nRow);
        }

        m_shapeTree.RemoveAll();
        buildShapeTree(shapes);

        //double tol = DATA_UNIT;
        double minX = pt.x() - DATA_UNIT;
        double minY = pt.y() - DATA_UNIT;
        double maxX = pt.x() + DATA_UNIT;
        double maxY = pt.y() + DATA_UNIT;

        std::vector<Curve*> tmpShapes;
        findNearShapes(minX, minY, maxX, maxY, tmpShapes);
        if (tmpShapes.empty())
        {
            return shapes;
        }

        std::vector<CDraw*> nearShapes(tmpShapes.begin(), tmpShapes.end());

        sortByDistToPt(pt, nearShapes);
        int index = findUnSavedShape(nearShapes);
        if (index < 0)
        {
            return {};
        }

        auto nearestShape = nearShapes[index];

        if (m_bAllowChangeDir)
        {
            if (BusinessUtility::isOpenCurve(nearestShape))
            {
                if (DRAWTYPE_CURVE == nearestShape->getDrawType())
                {
                    auto pCurve = dynamic_cast<Curve*>(nearestShape);
                    if (pCurve)
                    {
                        auto fp = nearestShape->GetFirstPoint();
                        auto lp = nearestShape->GetLastPoint();

                        double dist1 = GeoUtility::ptToPtDist(fp, pt);
                        double dist2 = GeoUtility::ptToPtDist(lp, pt);
                        if (dist2 < dist1)
                        {
                            GeoUtility::reverseCurve(pCurve);
                        }
                    }
                }
            }
        }

        sortedShapes.push_back(nearestShape);
        m_shapeSet.insert(nearestShape);

        while (true)
        {
            std::vector<CDraw*> localNearShapes;
            findNearShapes(nearestShape, m_shapeSet, localNearShapes);

            auto lastPt = nearestShape->GetLastPoint();
            sortByDistToPt(lastPt, localNearShapes);

            int localIndex = findUnSavedShape(localNearShapes);
            if (localIndex < 0)
            {
                break;
            }

#if USE_CPP_LATEST
#endif
            nearestShape = localNearShapes[localIndex];

            if (m_bAllowChangeDir)
            {
                bool bOpen = BusinessUtility::isOpenCurve(nearestShape);
                if (bOpen)
                {
                    auto ps = nearestShape->GetFirstPoint();
                    auto pe = nearestShape->GetLastPoint();

                    double dist1 = GeoUtility::ptToPtDist(ps, lastPt);
                    double dist2 = GeoUtility::ptToPtDist(pe, lastPt);
                    if (dist2 < dist1)
                    {
                        auto pCurve = static_cast<Curve*>(nearestShape);
                        if (pCurve)
                        {
                            GeoUtility::reverseCurve(pCurve);
                        }
                    }
                }
            }

            if (m_allowAdjustOutContourStart && m_allowAdjustInContourStart)
            {
            }

            sortedShapes.push_back(nearestShape);
            m_shapeSet.insert(nearestShape);

            if (sortedShapes.size() == shapes.size())
            {
                break;
            }
        }

        if (false)
        {
            if (sortedShapes.size() > 1)
            {
                for (size_t i = 0; i < sortedShapes.size(); i++)
                {
                    auto eId = MxElementId(i + 1);
                    sortedShapes[i]->setId(eId);
                }

                ObstacleAvoidance oa;
                oa.buildTree(sortedShapes);

                auto pCurve = static_cast<Curve*>(sortedShapes[0]);
                oa.execute(pCurve, sortedShapes);
            }
        }

        return sortedShapes;
    }

    DShapes sortAsBySide(DShapes& shapes, CRectEx bigRect, int nCol, int nRow) const
    {
        auto c = bigRect.CenterPoint();
        int pcx = c.x();
        int pcy = c.y();
        int sx = m_startPt.x();
        int sy = m_startPt.x();

        SORT_METHOD method = SORT_NONE;
        if (nRow < nCol || nRow == nCol)
        {
            if (sy < pcy)
            {
                method = SORT_BOT_TO_TOP;
            }
            else
            {
                method = SORT_TOP_TO_BOT;
            }
        }
        else if (nRow > nCol)
        {
            if (sx < pcx)
            {
                method = SORT_LEFT_TO_RIGHT;
            }
            else
            {
                method = SORT_RIGHT_TO_LEFT;
            }
        }

        ParametersOfSort parameters;
        auto pStrategry = makeStrategy<CDraw*>(method, parameters, static_cast<int>(shapes.size()));

        if (!pStrategry)
        {
            return shapes;
        }

        DShapes sortedShapes = pStrategry->sort(shapes);
        return sortedShapes;
    }

    void setAllowChangeDir(bool bAllowChangeDir)
    {
        m_bAllowChangeDir = bAllowChangeDir;
    }

    void setAllowAdjustOutContourStart(bool bAllowAdjustStart)
    {
        m_allowAdjustOutContourStart = bAllowAdjustStart;
    }

    void setAllowAdjustInContourStart(bool bAllowAdjustStart)
    {
        m_allowAdjustInContourStart = bAllowAdjustStart;
    }

private:
    bool m_bAllowChangeDir = false;
    bool m_allowAdjustOutContourStart = false;
    bool m_allowAdjustInContourStart = false;

    MxPoint m_startPt{};
    RTree<Curve*, double, 2> m_shapeTree;
    std::set<CDraw*> m_shapeSet;
};

// 从上/下/左/右四个方向进行排序
// sort from left/right/top/bot
class SideSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        SIVec siVec;
        for (auto shape : shapes)
        {
            ShapeInfo si;
            si.rect = shape->CalcRect();
            si.centerPt = GeoUtility::toMPoint(si.rect.CenterPoint());
            si.edges.push_back(shape);
            siVec.push_back(si);
        }

        auto method = getSortMethod();

        if (SORT_LEFT_TO_RIGHT == method)
        {
            updateInfoByMinX(siVec);

            std::sort(siVec.begin(), siVec.end(), xLessThan);
        } 
        else if (SORT_RIGHT_TO_LEFT == method)
        {
            updateInfoByMaxX(siVec);

            std::sort(siVec.begin(), siVec.end(), xMoreThan);
        }

        else if (SORT_TOP_TO_BOT == method)
        {
            updateInfoByMaxY(siVec);

            std::sort(siVec.begin(), siVec.end(), yMoreXLess);
        }
        else if (SORT_BOT_TO_TOP == method )
        {
            updateInfoByMinY(siVec);

            std::sort(siVec.begin(), siVec.end(), yLessXLess);
        }

        SIMatrix siMatrix = arrayToMatrixByDist(siVec);

        for (size_t i = 0; i < siMatrix.size(); i++)
        {
            auto& siArr = siMatrix[i];

            if (SORT_LEFT_TO_RIGHT == method || SORT_RIGHT_TO_LEFT == method)
            {
                updateInfoByCenterY(siArr);
                if (i % 2 == 1)
                {
                    std::sort(siArr.begin(), siArr.end(), yMoreThan);
                }
                else
                {
                    std::sort(siArr.begin(), siArr.end(), yLessThan);
                }
            }
            else if (SORT_TOP_TO_BOT == method || SORT_BOT_TO_TOP == method)
            {
                updateInfoByCenterX(siArr);

                if (i % 2 == 1)
                {
                    std::sort(siArr.begin(), siArr.end(), xMoreThan);
                }
                else
                {
                    std::sort(siArr.begin(), siArr.end(), xLessThan);
                }
            }
        }

        SIMatrix resultMatrices;
        for (auto& siArr : siMatrix)
        {
            resultMatrices.push_back(siArr);
        }

        SIVec resultSIVec = siMatrixToSiVec(siMatrix);
        DShapes results = siVecToShapes(resultSIVec);
        return results;
    };
};

// 从内到外排序
// sort from inner
class InnerFirstSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        if (shapes.empty())
        {
            return {};
        }

        // calc rect for all the shapes
        SIVec siVec = shapesToSiVec(shapes);
        CRectEx bigRect = shapes[0]->CalcRect();
        for (auto& si : siVec)
        {
            bigRect = bigRect.UnionRect(bigRect, si.rect);
        }

        MxPoint bigRectCenter = GeoUtility::toMPoint(bigRect.CenterPoint());
        updateInfoForInnerFirst(siVec, bigRectCenter);

        // sort by dist to center
        std::sort(siVec.begin(), siVec.end(), distLessThan);

        // split shapes by dist to center
        SIMatrix siMatrix = arrayToMatrixByDist(siVec);

        // sort by CCW
        for (auto& siArr : siMatrix)
        {
            std::sort(siArr.begin(), siArr.end(), angleLessThan);
        }

        SIVec resultSIVec = siMatrixToSiVec(siMatrix);
        DShapes results = siVecToShapes(resultSIVec);
        return results;
    };
};

// 顺时针，逆时针排序
// sort in cw/ccw
class ClockSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        SIVec siVec = shapesToSiVec(shapes);
        CRectEx bigRect = calcShapesRect(siVec);
        MxPoint bigRectCenter = GeoUtility::toMPoint(bigRect.CenterPoint());

        std::vector<double> rings;
        rectToRings(bigRect, bigRectCenter, static_cast<int>(shapes.size()), rings);

        SIMatrix siMatrix;
        splitSiVecByRings(siVec, bigRectCenter, rings, siMatrix);

        size_t maxSize = 0;
        for (const auto& subVec : siMatrix)
        {
            maxSize = std::max(maxSize, subVec.size());
        }

        if (maxSize < 4)
        {
            rings.clear();
            siMatrix.clear();

            rectToRings(bigRect, bigRectCenter, 0, rings);

            splitSiVecByRings(siVec, bigRectCenter, rings, siMatrix);
        }

        for (auto& siArr : siMatrix)
        {
            sortSrInRings(siArr, bigRectCenter, getSortMethod() == SORT_CCW);
        }

        SIVec resultSIVec = siMatrixToSiVec(siMatrix);
        DShapes results = siVecToShapes(resultSIVec);
#if DEBUG_SORT
        auto ids1 = getDrawIds(results);
#endif

        return results;
    };
};

// 网格排序
class GridSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        SIVec siVec = shapesToSiVec(shapes);
        CRectEx bigRect = calcShapesRect(siVec);

        int nGrid = 10;
        //int minX = bigRect.Xmin;
        //int minY = bigRect.Ymin;

        int nRow = nGrid;
        int nCol = nGrid;
        vector<vector<vector<SiInfo>>> shapeGridMat(nRow, vector<vector<SiInfo>>(nCol));
        vector<vector<bool>> gridCheckedMat(nRow, vector<bool>(nCol));

        size_t s = siVec.size();
        for (size_t i = 0; i < s; i++)
        {
            auto& si = siVec[i];

            MxPoint pc = GeoUtility::toMPoint(si.rect.CenterPoint());

            int xIdx = 0;
            int yIdx = 0;
            findPtGridIdx(bigRect, pc, nGrid, xIdx, yIdx);

            SiInfo info{ (int)i, false };
            shapeGridMat[yIdx][xIdx].push_back(info);
        }

        // find first curve
        SIVec resultSIVec;
        int nearXIdx;
        int nearYIdx;
        [[maybe_unused]] bool ok = findNearestGridByGrid(0, 0, shapeGridMat, nearXIdx, nearYIdx);

        int siIdx = shapeGridMat[nearXIdx][nearYIdx][0].siIdx;
        auto si = siVec[siIdx];
        resultSIVec.push_back(si);
        shapeGridMat[nearXIdx][nearYIdx][0].walked = true;

        MxPoint lastPt;
        auto lastCurve = si.edges[si.edges.size() - 1];
        [[maybe_unused]] bool ok1 = GeoUtility::getLastPt(lastCurve, lastPt);

        // find following curves by grid
        bool foundNext = true;
        while (foundNext)
        {
            int nearXIdx0 = -1;
            int nearYIdx0 = -1;
            foundNext = findNearestGridByPt(bigRect, lastPt, nGrid, shapeGridMat, nearXIdx0, nearYIdx0);
            if (!foundNext || (nearXIdx0 >= 0 && nearYIdx0 >= 0 && shapeGridMat[nearXIdx0][nearXIdx0].empty()))
            {
                break;
            }

            int siIdx0 = shapeGridMat[nearXIdx0][nearXIdx0][0].siIdx;
            auto si0 = siVec[siIdx0];
            resultSIVec.push_back(si0);
            shapeGridMat[nearXIdx0][nearYIdx0][0].walked = true;

            auto lastCurve0 = si.edges[si.edges.size() - 1];
            [[maybe_unused]] bool ok0 = GeoUtility::getLastPt(lastCurve0, lastPt);
        }

        DShapes results = siVecToShapes(resultSIVec);
        return results;
    };
};

class LatticeSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        GeoUtility::recordRects<CDraw*>(shapes, m_rectMap);
        auto maybeRect = GeoUtility::calcRect(m_rectMap);
        if (!maybeRect.has_value())
        {
            return shapes;
        }

        m_rectOfAllShapes = maybeRect.value();

        ParametersOfSort parameters;
        auto pStrategry = makeStrategy<CDraw*>(SORT_NEAREST, parameters, static_cast<int>(shapes.size()));
        auto pNearestStrategy = std::dynamic_pointer_cast<NearestSortStrategy>(pStrategry);
        if (!pNearestStrategy)
        {
            return shapes;
        }

        pNearestStrategy->setAllowChangeDir(m_allowChangeDir);
        pNearestStrategy->setAllowAdjustOutContourStart(m_allowAdjustOutContourStart);
        pNearestStrategy->setAllowAdjustInContourStart(m_allowAdjustInContourStart);

        DShapes results;

        if (m_splitOddEvenZone)
        {
            std::vector<std::vector<CDraw*>> oddZoneShapes;
            std::vector<std::vector<CDraw*>> evenZoneShapes;
            splitShapesToOddEvenZones(shapes, m_zoneSize, m_bVerticalLattice, oddZoneShapes, evenZoneShapes);

            auto evenResults = walkZones(evenZoneShapes, pNearestStrategy);

#if DEBUG_SORT
            auto ids1 = getDrawIds(evenResults);
#endif
            auto oddResults = walkZones(oddZoneShapes, pNearestStrategy);
#if DEBUG_SORT
            auto ids2 = getDrawIds(oddResults);
#endif

            results.insert(results.end(), evenResults.begin(), evenResults.end());
            results.insert(results.end(), oddResults.begin(), oddResults.end());
        }
        else
        {
            std::vector<std::vector<CDraw*>> zoneShapes;
            calcZones(m_rectOfAllShapes);
            splitShapesToZones(shapes, m_zoneSize, m_bVerticalLattice, zoneShapes);

            results = walkZones(zoneShapes, pNearestStrategy);

            size_t s = zoneShapes.size();
            for (size_t i = 0; i < s; i++)
            {
                m_shapeZones[i] = zoneShapes[i];
            }
        }

        return results;
    }

    void setParams(bool bVertical, int zoneSize, LATTICE_ROUTE_STYLE style, bool splitOddEvenZone,
        bool allowChangeDir, bool allowAdjustOutContourStart, bool allowAdjustInContourStart)
    {
        m_bVerticalLattice = bVertical;
        m_zoneSize = zoneSize;
        m_turningStyle = style;
        m_splitOddEvenZone = splitOddEvenZone;

        m_allowChangeDir = allowChangeDir;
        m_allowAdjustOutContourStart = allowAdjustOutContourStart;
        m_allowAdjustInContourStart = allowAdjustInContourStart;
    }

    void setContourLayers(const std::vector<std::set<Curve*>>& contourLayers)
    {
        m_contourLayers = contourLayers;
    }

    void setFatherToSonsMapByLayer(const std::vector<std::map<Curve*, std::vector<Curve*>>>& fatherToSonsMapByLayer)
    {
        m_fatherToSonsMapByHierarchy = fatherToSonsMapByLayer;
    }

    void setFatherMap(const std::map<Curve*, std::vector<Curve*>>& fatherMap)
    {
        m_fatherMap = fatherMap;
    }

    void setSonMap(const std::map<Curve*, std::vector<Curve*>>& sonMap)
    {
        m_sonMap = sonMap;
    }

    std::vector<std::set<Curve*>> getContourLayers()
    {
        return m_contourLayers;
    }

    std::vector<std::map<Curve*, std::vector<Curve*>>> getFatherToSonsMapByLayer()
    {
        return m_fatherToSonsMapByHierarchy;
    }

    std::map<Curve*, std::vector<Curve*>> getFatherMap()
    {
        return m_fatherMap;
    }

    std::map<Curve*, std::vector<Curve*>> getSonMap()
    {
        return m_sonMap;
    }

    void setStartPosition(MATRIX_SORT_START_POS pos) { m_eStartingPosition = pos; };

    std::map<int, std::vector<CDraw*>> getShapesByZone()
    {
        return m_shapeZones;
    }

    std::vector<CRectEx> getZones()
    {
        return m_zones;
    }

    std::vector<MxPoint> getStartPts()
    {
        return m_startPts;
    }

    void setInnerStrategy(const std::shared_ptr<SortStrategy<CDraw*>>& stragegy)
    {
        m_inStrategy = stragegy;
    }

    std::shared_ptr<SortStrategy<CDraw*>> getInnerStrategy()
    {
        return m_inStrategy;
    }

private:
    void calcZoneIndices(std::vector<CDraw*>& shapes, int zoneSize, bool bVertical, std::vector<int>& zoneIndices) const
    {
        int startingVal = 0;

        if (bVertical)
        {
            if (MATRIX_SORT_FROM_LEFT_TOP == m_eStartingPosition || MATRIX_SORT_FROM_LEFT_BOT == m_eStartingPosition)
            {
                startingVal = m_rectOfAllShapes.Xmin;
            }
            else
            {
                startingVal = m_rectOfAllShapes.Xmax;
            }
        }
        else
        {
            if (MATRIX_SORT_FROM_LEFT_BOT == m_eStartingPosition || MATRIX_SORT_FROM_RIGHT_BOT == m_eStartingPosition)
            {
                startingVal = m_rectOfAllShapes.Ymin;
            }
            else
            {
                startingVal = m_rectOfAllShapes.Ymax;
            }
        }

        auto calcZoneIndex = [&](CDraw* pShape)
            {
                if (zoneSize == 0)
                {
                    return 0; // no split at all
                }

                auto rect = pShape->CalcRect();
                int val = bVertical ? rect.CenterPoint().x() : rect.CenterPoint().y();

                int n = abs(val - startingVal) / zoneSize;
                return n;
            };

        zoneIndices.resize(shapes.size(), -1);

        std::transform(std::execution::par,
            shapes.begin(), shapes.end(),
            zoneIndices.begin(),
            calcZoneIndex
        );
    }

    void splitShapesToOddEvenZones(std::vector<CDraw*>& shapes, int zoneSize, bool bVertical,
        std::vector<std::vector<CDraw*>>& oddZoneShapes,
        std::vector<std::vector<CDraw*>>& evenZoneShapes) const
    {
        std::vector<int> zoneIndices;
        calcZoneIndices(shapes, zoneSize, bVertical, zoneIndices);

        int s = static_cast<int>(shapes.size());
        std::vector<std::vector<CDraw*>> tmpOddZoneShapes;
        std::vector<std::vector<CDraw*>> tmpEvenZoneShapes;
        tmpOddZoneShapes.resize(s, {});
        tmpEvenZoneShapes.resize(s, {});

        for (int i = 0; i < s; i++)
        {
            int zoneIndex = zoneIndices[i];
            if (zoneIndex >= tmpEvenZoneShapes.size())
            {
                continue;
            }

            if (zoneIndex % 2 == 0)
            {
                tmpEvenZoneShapes[zoneIndex].push_back(shapes[i]);
            }
            else
            {
                tmpOddZoneShapes[zoneIndex].push_back(shapes[i]);
            }
        }

        auto removeEmptyVec = [](std::vector<std::vector<CDraw*>>& tmpZoneShapes,
            std::vector<std::vector<CDraw*>>& zoneShapes)
            {
                for (auto& vec : tmpZoneShapes)
                {
                    if (0 == vec.size())
                    {
                        continue;
                    }

                    zoneShapes.push_back(std::move(vec));
                }
            };

        removeEmptyVec(tmpEvenZoneShapes, evenZoneShapes);
        removeEmptyVec(tmpOddZoneShapes, oddZoneShapes);
    }

    void splitShapesToZones(std::vector<CDraw*>& shapes, int zoneSize, bool bVertical,
        std::vector<std::vector<CDraw*>>& zoneShapes) const
    {
        if (shapes.empty())
        {
            return;
        }

        std::vector<int> zoneIndices;
        calcZoneIndices(shapes, zoneSize, bVertical, zoneIndices);

        int nZone = *max_element(zoneIndices.begin(), zoneIndices.end());
        zoneShapes.clear();
        zoneShapes.resize(nZone + 1, {});

        for (int i = 0; i < shapes.size(); i++)
        {
            int zoneIndex = zoneIndices[i];
            if (zoneIndex < 0 || zoneIndex > zoneShapes.size() - 1)
            {
                continue;
            }

            zoneShapes[zoneIndex].push_back(shapes[i]);
        }

        zoneShapes.erase(std::remove_if(zoneShapes.begin(), zoneShapes.end(),
            [](const std::vector<CDraw*>& vec)
            {
                return vec.empty();
            }),
            zoneShapes.end());
    }

    DShapes walkZones(std::vector<std::vector<CDraw*>>& zoneShapes,
        const std::shared_ptr<NearestSortStrategy>& pNearestStrategy)
    {
        DShapes results;

        for (int i = 0; i < zoneShapes.size(); i++)
        {
            auto& oneZoneShapes = zoneShapes[i];
            if (i > 0 && !results.empty())
            {
                m_lastPt = results.back()->GetLastPoint();
            }

            bool bOutContour = false;
            if (!oneZoneShapes.empty())
            {
                auto pCurve = dynamic_cast<Curve*>(oneZoneShapes[0]);
                bOutContour = pCurve->iParentLevel == -1;
            }

            DShapes sortedShapes;
            if (bOutContour)
            {
                auto [startPt, ePos] = calcStartPtForZone(i, m_zoneSize);

                sortedShapes = sortZoneByDeepest(oneZoneShapes, startPt);

                if (false)
                {
                    std::vector<MxPoint> startPts;
                    std::for_each(sortedShapes.begin(), sortedShapes.end(),
                        [&](CDraw* pCurve)
                        {
                            startPts.push_back(pCurve->GetFirstPoint());
                        }
                    );
                    [[maybe_unused]]int a = 1;
                }
            }
            else
            {
                MxPoint pt;
                if (!results.empty())
                {
                    pt = results.back()->GetLastPoint();
                }
                sortedShapes = pNearestStrategy->sortFromPosition(oneZoneShapes, pt);
            }

            results.insert(results.end(), sortedShapes.begin(), sortedShapes.end());
        }

        return results;
    }

    std::vector<CDraw*> sortZoneByDeepest(std::vector<CDraw*>& shapes, MxPoint startPt)
    {
        auto distFunc = [&startPt](const MxPoint& p)
            {
                return GeoUtility::ptToPtDist(startPt, p);
            };

        std::vector<int> minDistVec;
        auto calcSubCurvesToStartPtDist = [&](Curve* pCurve)
            {
                int minDist = std::numeric_limits<int>::max();

                if (pCurve)
                {
                    // has son
                    if (m_sonMap.find(pCurve) != m_sonMap.end())
                    {
                        auto sonCurves = m_sonMap[pCurve];

                        if (!sonCurves.empty())
                        {
                            std::vector<CRectEx> rects;
                            std::vector<MxPoint> centers;
                            std::for_each(sonCurves.begin(), sonCurves.end(),
                                [&](CDraw* pShape)
                                {
                                    if (pShape)
                                    {
                                        auto r = pShape->CalcRect();
                                        rects.push_back(std::move(r));

                                        auto tmpPt = r.CenterPoint();
                                        MxPoint pc(tmpPt.x(), tmpPt.y());
                                        centers.push_back(pc);
                                    }
                                }
                            );

                            auto minIt = std::min_element(centers.begin(), centers.end(),
                                [&distFunc](const MxPoint& p1, const MxPoint& p2)
                                {
                                    return distFunc(p1) < distFunc(p2);
                                });

                            minDist = static_cast<int>(distFunc(*minIt));
                        }
                    }
                    else
                    {
                        //auto fp = pCurve->GetFirstPoint();
                        //minDist = distFunc(fp);
                        auto rect = pCurve->CalcRect();
                        minDist = GeoUtility::calcPtToRectDist(startPt, rect);
                    }
                }

                minDistVec.push_back(minDist);
            };

        std::vector<Curve*> curveVec(shapes.size());
        std::transform(shapes.begin(), shapes.end(), curveVec.begin(),
            [](CDraw* ptr) { return dynamic_cast<Curve*>(ptr); });

        std::vector<std::int64_t> ids1 = getDrawIds(curveVec);
        std::for_each(curveVec.begin(), curveVec.end(), calcSubCurvesToStartPtDist);
        std::vector<std::int64_t> ids2 = getDrawIds(curveVec);

        std::vector<Curve*> sortedByLatticeZoneStartVec = reorder(minDistVec, curveVec);
        auto sortedVec = adjustStartOfSameLevelByNearest(sortedByLatticeZoneStartVec);

        //adjustStartOfSameLevel(curves);

        std::vector<CDraw*> baseVector;
        baseVector.resize(sortedVec.size());
        std::transform(sortedVec.begin(), sortedVec.end(), baseVector.begin(),
            [](Curve* ptr) { return static_cast<CDraw*>(ptr); });

        return baseVector;
    }

    // vertical   :
    // snake :
    // even zone starts from left bottom;  odd: left top
    // z:
    // even zone starts from left bottom;  odd: left bottom
    //
    // horizontal :
    // snake :
    // even zone starts from left bottom;  odd: right bottom
    // z:
    // even zone starts from left bottom;  odd: left bottom
    std::pair<MxPoint, MATRIX_SORT_START_POS> calcStartPtForZone(int zoneIndex, int zoneSize) const
    {
        MATRIX_SORT_START_POS ePosition = MATRIX_SORT_FROM_LEFT_BOT;
        MxPoint startPt{ 0, 0 };
        bool bEven = (zoneIndex % 2 == 0);

        int minX = m_rectOfAllShapes.Xmin;
        int minY = m_rectOfAllShapes.Ymin;
        int maxX = m_rectOfAllShapes.Xmax;
        int maxY = m_rectOfAllShapes.Ymax;

        if (MATRIX_SORT_FROM_LEFT_BOT == m_eStartingPosition)
        {
            if (m_bVerticalLattice)
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(minX + zoneIndex * zoneSize);
                    startPt.setY(minY);
                    ePosition = MATRIX_SORT_FROM_LEFT_BOT;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(minX + zoneIndex * zoneSize);
                        startPt.setY(minY);
                        ePosition = MATRIX_SORT_FROM_LEFT_BOT;
                    }
                    else
                    {
                        startPt.setX(minX + zoneIndex * zoneSize);
                        startPt.setY(maxY);
                        ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                    }
                }
            }
            else
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(minX);
                    ePosition = MATRIX_SORT_FROM_LEFT_BOT;

                    startPt.setY(minY + zoneIndex * zoneSize);
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(minX);
                        startPt.setY(minY + zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_LEFT_BOT;
                    }
                    else
                    {
                        startPt.setX(maxX);
                        startPt.setY(minY + zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_RIGHT_BOT;
                    }
                }
            }
        }
        else if (MATRIX_SORT_FROM_RIGHT_BOT == m_eStartingPosition)
        {
            if (m_bVerticalLattice)
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(maxX - zoneIndex * zoneSize);
                    startPt.setY(minY);
                    ePosition = MATRIX_SORT_FROM_RIGHT_BOT;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(maxX - zoneIndex * zoneSize);
                        startPt.setY(minY);
                        ePosition = MATRIX_SORT_FROM_RIGHT_BOT;
                    }
                    else
                    {
                        startPt.setX(maxX - zoneIndex * zoneSize);
                        startPt.setY(maxY);
                        ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                    }
                }
            }
            else
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(maxX);
                    ePosition = MATRIX_SORT_FROM_RIGHT_BOT;

                    startPt.setY(minY + zoneIndex * zoneSize);
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(maxX);
                        startPt.setY(minY + zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_RIGHT_BOT;
                    }
                    else
                    {
                        startPt.setX(minX);
                        startPt.setY(minY + zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_LEFT_BOT;
                    }
                }
            }
        }
        else if (MATRIX_SORT_FROM_RIGHT_TOP == m_eStartingPosition)
        {
            if (m_bVerticalLattice)
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(maxX - zoneIndex * zoneSize);
                    startPt.setY(maxY);
                    ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(maxX - zoneIndex * zoneSize);
                        startPt.setY(maxY);
                        ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                    }
                    else
                    {
                        startPt.setX(maxX - zoneIndex * zoneSize);
                        startPt.setY(minY);
                        ePosition = MATRIX_SORT_FROM_RIGHT_BOT;
                    }
                }
            }
            else
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(maxX);
                    startPt.setY(maxY - zoneIndex * zoneSize);
                    ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(maxX);
                        startPt.setY(maxY - zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                    }
                    else
                    {
                        startPt.setX(minX);
                        startPt.setY(maxY - zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                    }
                }
            }
        }
        else if (MATRIX_SORT_FROM_LEFT_TOP == m_eStartingPosition)
        {
            if (m_bVerticalLattice)
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(minX + zoneIndex * zoneSize);
                    startPt.setY(maxY);
                    ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(minX + zoneIndex * zoneSize);
                        startPt.setY(maxY);
                        ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                    }
                    else
                    {
                        startPt.setX(minX + zoneIndex * zoneSize);
                        startPt.setY(minY);
                        ePosition = MATRIX_SORT_FROM_LEFT_BOT;
                    }
                }
            }
            else
            {
                if (ROUTE_Z == m_turningStyle)
                {
                    startPt.setX(minX);
                    startPt.setY(maxY - zoneIndex * zoneSize);
                    ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                }
                else
                {
                    if (bEven)
                    {
                        startPt.setX(minX);
                        startPt.setY(maxY - zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_LEFT_TOP;
                    }
                    else
                    {
                        startPt.setX(maxX);
                        startPt.setY(maxY - zoneIndex * zoneSize);
                        ePosition = MATRIX_SORT_FROM_RIGHT_TOP;
                    }
                }
            }
        }

        return { startPt, ePosition };
    }

    // vertical : left to right; horizontal: bottom to top
    void calcZones(CRectEx rectOfShapes)
    {
        m_zones.clear();
        m_startPts.clear();

        int startingVal = m_bVerticalLattice ? rectOfShapes.Xmin : rectOfShapes.Ymin;
        int nZone = m_bVerticalLattice ? rectOfShapes.Width() / m_zoneSize : rectOfShapes.Height() / m_zoneSize;

        for (int i = 0; i < nZone; i++)
        {
            CRectEx rect;
            MxPoint startPt;

            bool bEven = (i % 2 == 0);

            if (m_bVerticalLattice)
            {
                rect.Ymin = rectOfShapes.Ymin;
                rect.Ymax = rectOfShapes.Ymax;

                rect.Xmin = rectOfShapes.Xmin + m_zoneSize * i;
                rect.Xmax = rect.Xmin + m_zoneSize;

                if (bEven)
                {
                    startPt.setX(rect.Xmin);
                    startPt.setY(rect.Ymin);
                }
                else
                {
                    startPt.setX(rect.Xmin);
                    startPt.setY(rect.Ymax);
                }
            }
            else
            {
                rect.Xmin = rectOfShapes.Xmin;
                rect.Xmax = rectOfShapes.Xmax;

                rect.Ymin = rectOfShapes.Ymin + m_zoneSize * i;
                rect.Ymax = rect.Ymin + m_zoneSize;

                if (bEven)
                {
                    startPt.setX(rect.Xmin);
                    startPt.setY(rect.Ymin);
                }
                else
                {
                    startPt.setX(rect.Xmax);
                    startPt.setY(rect.Ymin);
                }
            }

            m_zones.push_back(rect);
            m_startPts.push_back(startPt);
        }
    }

    // between holes
    std::shared_ptr<SortStrategy<CDraw*>> m_inStrategy;

    bool m_bVerticalLattice = false;
    int m_zoneSize = 10 * DATA_UNIT;
    LATTICE_ROUTE_STYLE m_turningStyle = ROUTE_SNAKE; // snake or Z
    bool m_splitOddEvenZone = false;
    MxPoint m_lastPt{ 0, 0 };

    bool m_allowChangeDir = false;
    bool m_allowAdjustOutContourStart = false;
    bool m_allowAdjustInContourStart = false;

    // starting cutting point of all the shapes
    MATRIX_SORT_START_POS m_eStartingPosition;

    CRectEx m_rectOfAllShapes;
    std::vector<CRectEx> m_zones;
    std::vector<MxPoint> m_startPts;

    std::vector<std::set<Curve*>> m_contourLayers;
    std::map<int, std::vector<CDraw*>> m_shapeZones;

    std::vector<std::map<Curve*, std::vector<Curve*>>> m_fatherToSonsMapByHierarchy;
    std::map<Curve*, std::vector<Curve*>> m_fatherMap;
    std::map<Curve*, std::vector<Curve*>> m_sonMap;
};

// 小图优先
class SmallFirstSortStrategy : public SortStrategyImpl<CDraw*>
{
public:
    DShapes sort(DShapes& shapes) override
    {
        SIVec siVec = shapesToSiVec(shapes);
        updateArea(siVec);
        std::sort(siVec.begin(), siVec.end(), [](ShapeInfo& si1, ShapeInfo& si2) { return si1.area < si2.area; });

        DShapes results = siVecToShapes(siVec);
        return results;
    };
};

class SortAlgoImpl
{
public:
    SortAlgoImpl();
    SortAlgoImpl(const std::vector<CDraw*>& shapes);

    void setParameters(const ParametersOfSort& param);

    ParametersOfSort getParameters() const;

    void setShapes(const std::vector<CDraw*>& shapes);

    std::vector<CDraw*> sort(SORT_METHOD sortMethod);

    std::vector<Curve*> getRelatedCurves();

private:
    void getValidGraphLayerIds();
    void getHierarchyInfos(std::vector<Curve*>& allCurves);

    std::vector<CDraw*> sortWithHierarchy(SORT_METHOD sortMethod);

    void recordCurveWithLead(std::vector<Curve*>& allCurves);
    void generateCurveLead();

    void generateEmptyMoves();

    bool sortByMatrix(std::vector<CDraw*>& oneGraphLayerShapes, int nHierarchyLayer, int bFullMatrix);

    std::vector<CDraw*> sortWithoutHierarchy(SORT_METHOD sortMethod);

    void setParamForLattice(std::vector<CDraw*>& oneGraphLayerShapes) const;

    void sortByHierarchyLayer(SORT_METHOD sortMethod);

    void sortByHierarchyLayerInner(std::vector<CDraw*>& oneGraphLayerShapes, SORT_METHOD sortMethod,
        int hierarchyLayer = -1, int graphLayer = -1);

    void sortInner(const std::vector<CDraw*>& shapeVec, SORT_METHOD outerSortMethod);

    void findNearShapes(const MxPoint& point, Curve* pCurve, int hierarchyLayer, int graphLayer, int maxNear,
        std::vector<Curve*>& nearShapes) const;

    std::pair<int, bool> findNearestShapes(const MxPoint& point, const Curve* pCurve, const std::vector<Curve*>& nearCurves);

    std::pair<Curve*, Curve*> findDeepestNearestCurve(const MxPoint& point, const Curve* pCurve, const std::vector<Curve*>& nearCurves);

    //void setTree(RTree<Curve*, double, 2>& shapeTree) { m_shapeTree = shapeTree; }
    template <typename T>
    void buildCurveTree(std::vector<T*>& curves);

    void visitByNearest(MxPoint checkPt, int hierarchyLayer, int graphLayer);

    void sortSameGraphLayerCurves(Curve* nearestCurve, MxPoint checkPt, MxPoint& lastPt,
        std::vector<Curve*>& shapesOneGraphLayer);

    void visitOffspring(MxPoint checkPt, Curve* pCurCurve, int graphLayer = -1);

    void visitBrothers(MxPoint checkPt, Curve* pCurCurve, int graphLayer = -1);

    void visitFather(MxPoint checkPt, Curve* pCurCurve);

    void visitByHierarchyLayer(std::vector<CDraw*>& oneLayerShapes, int graphLayer, int hierarchyLayer);

    void adjustLastCurve() const;

    std::vector<CDraw*> sortCurvesSameLevelSameFather(std::vector<CDraw*>& oneGraphLayerShapes, int graphLayer,
        int hierarchyLayer);

    void visitSameLevelByNearest(const std::vector<std::vector<Curve*>>& shapesByLayer,
        const std::shared_ptr<NearestSortStrategy>& pNearestStrategy,
        std::vector<Curve*>& sortedNeighborHoles,
        std::vector<Curve*>& neighborHoles);

    bool switchLastTwoCurvesByDist(Curve* pWalkedHole, Curve* pWalkedHole2, Curve* pWalkedContour,
        const std::vector<Curve*>& neighborHoles);

    void sortInnerCurves(std::vector<std::vector<Curve*>>& shapesByLayer,
        std::vector<Curve*>& sortedNeighborHoles,
        std::vector<Curve*>& neighborHoles);

    void adjustContourStart(std::vector<Curve*>& neighborHoles);

    void visitFromDeepest(Curve* pCurve, int nLevel);

    void calcLastPtForLattice(CDraw* pLastDraw);

    MxPoint getLastVisitedPoint() const;

    std::vector<Curve*> getOffsprings(Curve* pCurve);

    std::vector<Curve*> getBrothers(Curve* pCurve, int graphLayer = -1);

    Curve* getFather(Curve* pCurve);

    std::vector<Curve*> getSons(Curve* pCurve);

    void record(Curve* pCurve);

    void adjustOutContourStartByNearNeighborHole(Curve* pMyHole, Curve* pMyContour, Curve* pNeighborHole,
        bool allowChangeOutContourStartPt, bool allowChangeHoleStartPt);

    void adjustOutContourStartByNearNeighborHoles(Curve* pMyHole, Curve* pMyContour,
        std::vector<Curve*>& neighborHoles,
        bool allowChangeOutContourStartPt, bool allowChangeHoleStartPt);

    void adjustOutContourStartBySortedNeighborHoles(Curve* pMyHole, Curve* pMyContour,
        const std::vector<Curve*>& neighborHoles,
        bool allowChangeOutContourStartPt, bool allowChangeHoleStartPt);

    void recordPieces();

    void recordPieceCurveIds(Curve* father);

    std::vector<CDraw*> reGroupSortedCurves();

    //RTree<Curve*, double, 2> m_curveTree;
    RTree<CDraw*, double, 2> m_curveTree;

    std::vector<CDraw*> m_shapes;
    std::map<Curve*, CDraw*> m_virtualCrvToDrawMap;
    ParametersOfSort m_parameters;

    std::vector<std::set<Curve*>> m_contourLayers;
    std::vector<std::map<Curve*, std::vector<Curve*>>> m_fatherToSonsMapByHierarchy;
    std::map<Curve*, std::vector<Curve*>> m_fatherMap;
    std::map<Curve*, std::vector<Curve*>> m_sonMap;

    // record curve to start point if it has lead edges
    std::map<Curve*, MxPoint> m_leadMap;

    std::set<Curve*> m_visitedCurveSet;
    std::vector<Curve*> m_sortedCurves;

    // out contour to piece
    std::map<Curve*, CDraw*> m_contourToPieceMap;
    // index of inner curves in m_sortedCurves
    std::vector<std::tuple<int, int, CPiece*>> m_idsVec;

    // between pieces
    std::shared_ptr<SortStrategy<CDraw*>> m_outStrategy;
    // between holes
    std::shared_ptr<SortStrategy<CDraw*>> m_inStrategy;

    std::optional<MxPoint> m_checkPt{};

    SORT_METHOD m_sortMethod{};

    bool m_sortByGraphLayer = false;
    // sorted graph layer ids
    std::vector<int> m_graphLayerIds{};

    // smart method - parameters of sort
    SORT_METHOD m_betweenComponents{};
    SORT_METHOD m_inComponents{};
    // smart method - parameters of sort - route
    bool m_allowChangeDir = false;

    // smart method - lattice style
    bool m_bVerticalLattice = false;
    int m_zoneSize{};
    LATTICE_ROUTE_STYLE m_routeStyle = ROUTE_SNAKE;
    bool m_splitOddEvenZone = false;

    std::optional<MxPoint> m_maybeLastPt;
};

void SortAlgoImpl::adjustOutContourStartByNearNeighborHole(Curve* pMyHole, Curve* pMyContour, Curve* pNeighborHole,
    bool allowChangeOutContourStartPt,
    bool allowChangeHoleStartPt)
{
    auto maybeCurveDistInfo = BusinessUtility::calcCurvesMinDist(pMyHole, pNeighborHole);
    if (!maybeCurveDistInfo)
    {
        return;
    }

    auto curveDistInfo = maybeCurveDistInfo.value();

    auto pt1 = curveDistInfo.pt1;
    auto pt2 = curveDistInfo.pt2;
    int eleId1 = curveDistInfo.eleId1;
    int eleId2 = curveDistInfo.eleId2;
    int ptId1 = curveDistInfo.subId1;
    int ptId2 = curveDistInfo.subId2;

    bool success1 = false;
    bool success2 = false;

    if (allowChangeHoleStartPt)
    {
        auto pEle1 = pMyHole->GetEleListNode(eleId1);
        auto [tmpSuccess1, toDelete1, atTerminal1, newEdges1] = GeoUtility::adjustStartPoint(pEle1, ptId1, pt1);

        auto pEle2 = pNeighborHole->GetEleListNode(eleId2);
        auto [tmpSuccess2, toDelete2, atTerminal2, newEdges2] = GeoUtility::adjustStartPoint(pEle2, ptId2, pt2);

        [[maybe_unused]] bool ok1 = GeoUtility::adjustCurveStartPoint(pMyHole, eleId1, toDelete1, atTerminal1, pt1, newEdges1);
        [[maybe_unused]] bool ok2 = GeoUtility::adjustCurveStartPoint(pNeighborHole, eleId2, toDelete2, atTerminal2, pt2,
            newEdges2);

        success1 = tmpSuccess1;
        success2 = tmpSuccess2;
    }

    if (success1 && success2)
    {
        if (allowChangeOutContourStartPt)
        {
            std::vector<int> ptIndices;
            std::vector<int> edgeIndices;
            std::vector<MxPoint> interPts;

            EdgeRel rel = GeoUtility::calcSegCurveRel(pt1, pt2, pMyContour, interPts, edgeIndices, ptIndices);
            if ((rel == EdgeRel::EDGE_REL_INTERSECT_ONE ||
                rel == EdgeRel::EDGE_REL_INTERSECT_TWO ||
                rel == EdgeRel::EDGE_REL_INTERSECT_MANY) &&
                interPts.size() >= 1 && edgeIndices.size() >= 1 && ptIndices.size() >= 1)
            {
                int eleId = edgeIndices[0];
                int ptId = ptIndices[0];
                MxPoint pt = interPts[0];

                auto pEle = pMyContour->GetEleListNode(eleId);
                auto [success, toDelete, atTerminal, newEdges] = GeoUtility::adjustStartPoint(pEle, ptId, pt);

               [[maybe_unused]] bool ok = GeoUtility::adjustCurveStartPoint(pMyContour, eleId, toDelete, atTerminal, pt, newEdges);
            }
            else
            {
               [[maybe_unused]] int a = 1;
            }
        }
    }
    else
    {
       [[maybe_unused]] int a = 1;
    }
}

void SortAlgoImpl::adjustOutContourStartByNearNeighborHoles(Curve* pMyHole, Curve* pMyContour,
    std::vector<Curve*>& neighborHoles,
    bool allowChangeOutContourStartPt,
    bool allowChangeHoleStartPt)
{
    if (!pMyHole || !pMyContour || neighborHoles.empty() ||
        (!allowChangeOutContourStartPt && !allowChangeHoleStartPt))
    {
        return;
    }

    auto r = pMyHole->CalcRect();
    auto tmpPt = r.CenterPoint();
    MxPoint startPt(tmpPt.x(), tmpPt.y());

    std::vector<CRectEx> rects;
    std::vector<MxPoint> centers;
    std::vector<int> distVec;

    std::for_each(neighborHoles.begin(), neighborHoles.end(),
        [&](CDraw* pShape)
        {
            if (pShape)
            {
                auto r = pShape->CalcRect();
                rects.push_back(std::move(r));

                auto tmpPt = r.CenterPoint();
                MxPoint pc(tmpPt.x(), tmpPt.y());
                centers.push_back(pc);

                int dist = GeoUtility::ptToPtDist(startPt, pc);
                distVec.push_back(dist);
            }
        }
    );

    std::vector<Curve*> sortedVec = reorder(distVec, neighborHoles);

    auto pNearest = sortedVec.front();
    adjustOutContourStartByNearNeighborHole(pMyHole, pMyContour, pNearest,
        allowChangeOutContourStartPt, allowChangeHoleStartPt);

    neighborHoles = sortedVec;
}

void SortAlgoImpl::adjustOutContourStartBySortedNeighborHoles(Curve* pMyHole, Curve* pMyContour,
    const std::vector<Curve*>& neighborHoles,
    bool allowChangeOutContourStartPt,
    bool allowChangeHoleStartPt)
{
    auto pNearest = neighborHoles.front();
    adjustOutContourStartByNearNeighborHole(pMyHole, pMyContour, pNearest,
        allowChangeOutContourStartPt, allowChangeHoleStartPt);
}

void SortAlgoImpl::recordPieces()
{
    LOG_INFO("SortAlgoImpl::recordPieces called");
    
    int recordedCount = 0;
    for (auto pShape : m_shapes)
    {
        if (!pShape) {
            LOG_ERROR("recordPieces: null shape");
            continue;
        }
        
        if (pShape->getDrawType() != DRAWTYPE_PIECE)
        {
            continue;
        }

        auto pPiece = static_cast<CPiece*>(pShape);
        if (!pPiece)
        {
            LOG_ERROR("recordPieces: failed to cast to CPiece");
            continue;
        }

        if (pPiece->m_CurveList.empty())
        {
            LOG_WARNING("recordPieces: piece has empty curve list");
            continue;
        }

        auto pFirstDraw = pPiece->m_CurveList.at(0);
        if (!pFirstDraw) {
            LOG_ERROR("recordPieces: null first draw");
            continue;
        }
        
        if (pFirstDraw->getDrawType() != DRAWTYPE_CURVE)
        {
            LOG_WARNING("recordPieces: first draw is not DRAWTYPE_CURVE");
            continue;
        }

        auto pCurve = dynamic_cast<Curve*>(pFirstDraw);
        if (!pCurve)
        {
            LOG_ERROR("recordPieces: failed to cast to Curve");
            continue;
        }

        m_contourToPieceMap[pCurve] = pShape;
        recordedCount++;
    }
    
    LOG_INFO("SortAlgoImpl::recordPieces completed - recorded " << recordedCount << " pieces");
}

void SortAlgoImpl::recordPieceCurveIds(Curve* father)
{
    LOG_INFO("SortAlgoImpl::recordPieceCurveIds called");
    if (!father) {
        LOG_ERROR("recordPieceCurveIds: null father curve");
        return;
    }
    if (m_contourToPieceMap.find(father) != m_contourToPieceMap.end())
    {
        int nContour = 0;
        auto pShape = m_contourToPieceMap[father];
        if (!pShape) {
            LOG_ERROR("recordPieceCurveIds: null shape from map");
            return;
        }
        CPiece* pPiece = nullptr;
        if (pShape->getDrawType() == DRAWTYPE_PIECE)
        {
            pPiece = dynamic_cast<CPiece*>(pShape);
            if (pPiece)
            {
                nContour = pPiece->m_CurveList.size();
            }
            else {
                LOG_ERROR("recordPieceCurveIds: failed to cast to CPiece");
                return;
            }
        }
        else {
            LOG_WARNING("recordPieceCurveIds: shape is not DRAWTYPE_PIECE");
        }

        int m = m_sortedCurves.size();
        if (m >= nContour)
        {
            std::tuple<int, int, CPiece*> tp;

            std::get<0>(tp) = m - nContour;
            std::get<1>(tp) = m - 1;
            std::get<2>(tp) = pPiece;

            m_idsVec.push_back(tp);
            LOG_INFO("recordPieceCurveIds: recorded piece with range [" << (m - nContour) << ", " << (m - 1) << "]");
        }
        else {
            LOG_WARNING("recordPieceCurveIds: sorted curves size " << m << " < contour size " << nContour);
        }
    }
    else {
        LOG_DEBUG("recordPieceCurveIds: father not found in contourToPieceMap");
    }
}

std::vector<CDraw*> SortAlgoImpl::reGroupSortedCurves()
{
    LOG_INFO("SortAlgoImpl::reGroupSortedCurves called");
    if (!m_idsVec.empty())
    {
        std::vector<CDraw*> reGroupVector;

        int lastId = 0;
        int recordCount = 0;
        for (auto [id1, id2, pPiece] : m_idsVec)
        {
            if (!pPiece) {
                LOG_ERROR("reGroupSortedCurves: null pPiece in idsVec");
                continue;
            }
            if (id1 < 0 || id2 < 0 || id1 > id2) {
                LOG_ERROR("reGroupSortedCurves: invalid id range [" << id1 << ", " << id2 << "]");
                continue;
            }
            if (lastId > id1)
            {
                lastId = id1;
            }

            const auto iter1 = m_sortedCurves.begin() + lastId;
            const auto iter2 = m_sortedCurves.begin() + id1;

            reGroupVector.insert(reGroupVector.end(), iter1, iter2);

            pPiece->m_CurveList.clear();
            int addedCount = 0;
            for (int i = id1; i <= id2; i++)
            {
                if (i >= 0 && i < static_cast<int>(m_sortedCurves.size())) {
                    pPiece->m_CurveList.append(m_sortedCurves[i]);
                    addedCount++;
                }
                else {
                    LOG_ERROR("reGroupSortedCurves: index " << i << " out of range");
                }
            }

            reGroupVector.push_back(pPiece);
            lastId = id2 + 1;
            recordCount++;
            LOG_INFO("reGroupSortedCurves: processed piece with " << addedCount << " curves");
        }

        LOG_INFO("SortAlgoImpl::reGroupSortedCurves completed - processed " << recordCount << " pieces");
        return reGroupVector;
    }

    LOG_INFO("SortAlgoImpl::reGroupSortedCurves: idsVec is empty, using sorted curves directly");
    std::vector<CDraw*> reGroupVector{ m_sortedCurves.begin(), m_sortedCurves.end() };

    int replacedCount = 0;
    for (auto [pCrv, pDraw] : m_virtualCrvToDrawMap)
    { 
        if (!pCrv) {
            LOG_ERROR("reGroupSortedCurves: null virtual curve");
            continue;
        }
        if (!pDraw) {
            LOG_ERROR("reGroupSortedCurves: null draw mapping");
            continue;
        }
        auto it = std::find(reGroupVector.begin(), reGroupVector.end(), pCrv);

        if (it != reGroupVector.end())
        {
            int pos = std::distance(reGroupVector.begin(), it);
            reGroupVector[pos] = pDraw;
            replacedCount++;

            delete pCrv;
        }
    }

    LOG_INFO("SortAlgoImpl::reGroupSortedCurves completed - replaced " << replacedCount << " virtual curves");
    return reGroupVector;
}

void SortAlgoImpl::findNearShapes(const MxPoint& point, Curve* pCurve, int hierarchyLayer, int graphLayer, int maxNear,
                              std::vector<Curve*>& nearShapes) const
{
    int x = point.x();
    int y = point.y();

    double min[2];
    double max[2];
    min[0] = x - DATA_UNIT;
    min[1] = y - DATA_UNIT;
    max[0] = x + DATA_UNIT;
    max[1] = y + DATA_UNIT;

    nearShapes.clear();

    auto visitor = [&nearShapes, pCurve, maxNear, hierarchyLayer, graphLayer](CDraw* pShapeInLoop, double)
        {
            if (pShapeInLoop != pCurve)
            {
                auto pCurveInLoop = static_cast<Curve*>(pShapeInLoop);
                if (!pCurveInLoop) {
                    LOG_ERROR("findNearShapes visitor: null curve cast");
                    return true;
                }

                bool bValidHierarchyLayer = hierarchyLayer < 0 || (hierarchyLayer >= 0 && hierarchyLayer == pCurveInLoop->iParentLevel + 1);
                bool bValidGraphLayer = graphLayer < 0 || (graphLayer >= 0 && graphLayer == pCurveInLoop->getLayer());

                if (bValidHierarchyLayer && bValidGraphLayer)
                {
                    nearShapes.push_back(pCurveInLoop);
                }
            }

            if (maxNear > 0)
            {
                return nearShapes.size() < maxNear;
            }

            return false;
        };

    auto count = m_curveTree.NNSearch(min, max, visitor);
    LOG_DEBUG("findNearShapes: found " << nearShapes.size() << " curves (search count=" << count << ")");
}

// return : ele id, whether to reverse
std::pair<int, bool> SortAlgoImpl::findNearestShapes(const MxPoint& point, const Curve* pCurve, const std::vector<Curve*>& nearCurves)
{
    bool needReverse = false;
    std::pair<int, bool> idAndReversedPair{ -1, needReverse };

    if (nearCurves.empty())
    {
        LOG_DEBUG("findNearestShapes: nearCurves is empty");
        return idAndReversedPair;
    }

    std::vector<int> distVec;
    std::vector<bool> needReverseVec;
    int maxInt = std::numeric_limits<int>::max();

    int visitedCount = 0;
    for (auto nearCurve : nearCurves)
    {
        if (!nearCurve) {
            LOG_ERROR("findNearestShapes: null nearCurve");
            distVec.push_back(maxInt);
            needReverseVec.push_back(false);
            continue;
        }
        if (m_visitedCurveSet.find(nearCurve) != m_visitedCurveSet.end())
        {
            distVec.push_back(maxInt);
            needReverseVec.push_back(false);
            visitedCount++;
            continue;
        }

        if (nearCurve == pCurve)
        {
            distVec.push_back(maxInt);
            needReverseVec.push_back(false);
            continue;
        }

        if (!GeoUtility::isClosedCurve(nearCurve) && !m_parameters.nDisableChangeCutDir)
        {
            auto fp = nearCurve->GetFirstPoint();
            auto lp = nearCurve->GetLastPoint();

            double dist1 = GeoUtility::ptToPtDist(point, fp);
            double dist2 = GeoUtility::ptToPtDist(point, lp);
            double dist = std::min(dist1, dist2);

            distVec.push_back(dist);
            needReverseVec.push_back(dist1 > dist2);
        }
        else
        {
            std::optional<MxPoint> maybeStartPt = BusinessUtility::getFirstPointWithTech(nearCurve);
            if (!maybeStartPt.has_value())
            {
                LOG_ERROR("findNearestShapes: failed to get start point");
                return idAndReversedPair;
            }

            MxPoint startPt = maybeStartPt.value();
            double dist = GeoUtility::ptToPtDist(point, startPt);

            distVec.push_back(dist);
            needReverseVec.push_back(false);
        }
    }

    int startingVal = *min_element(distVec.begin(), distVec.end());
    const auto iter = std::find(distVec.begin(), distVec.end(), startingVal);
    int pos = std::distance(distVec.begin(), iter);

    idAndReversedPair.first = pos;
    idAndReversedPair.second = needReverseVec[pos];

    LOG_DEBUG("findNearestShapes: found nearest at pos=" << pos << ", needReverse=" << idAndReversedPair.second);

    return idAndReversedPair;
}

std::pair<Curve*, Curve*> SortAlgoImpl::findDeepestNearestCurve(const MxPoint& point, const Curve* pCurve,
    const std::vector<Curve*>& nearCurves)
{
    std::vector<Curve*> allCurves;
    std::vector<std::set<Curve*>> curveGroups;

    for (auto nearCurve : nearCurves)
    {
        std::vector<Curve*> offsprings = getOffsprings(nearCurve);

        if (!offsprings.empty() )
        {
            allCurves.insert(allCurves.end(), offsprings.begin(), offsprings.end());
        }
        else
        {
            allCurves.push_back(nearCurve);
        }

        std::set<Curve*> curveSet(offsprings.begin(), offsprings.end());
        curveGroups.push_back(curveSet);
    }

    auto idAndReversedPair = findNearestShapes(point, pCurve, allCurves);
    int pos = idAndReversedPair.first;
    if (pos > allCurves.size() - 1)
    {
        return { nullptr, nullptr };
    }

    Curve* deepestCurve = allCurves[pos];

    bool needReverse = idAndReversedPair.second;

    if (needReverse && !m_parameters.nDisableChangeCutDir)
    {
        GeoUtility::reverseCurve(deepestCurve);
    }

    Curve* topCurve = nullptr;
    for (int i = 0; i < curveGroups.size(); i++)
    {
        auto& curveSet = curveGroups[i];
        if (curveSet.find(deepestCurve) != curveSet.end())
        {
            topCurve = nearCurves[i];
            break;
        }
    }

    if (!topCurve)
    {
        topCurve = deepestCurve;
    }

    return { deepestCurve, topCurve };
}

template <typename T>
void SortAlgoImpl::buildCurveTree(std::vector<T*>& shapes)
{
    LOG_DEBUG("SortAlgoImpl::buildCurveTree called with " << shapes.size() << " shapes");
    if (shapes.empty()) {
        LOG_WARNING("buildCurveTree: empty shapes vector");
        return;
    }
    for (auto pShape : shapes)
    {
        if (!pShape) {
            LOG_ERROR("buildCurveTree: null shape");
            continue;
        }
        CRectEx rect = pShape->CalcRect();

        double minPt[2] = { static_cast<double>(rect.Xmin), static_cast<double>(rect.Ymin) };
        double maxPt[2] = { static_cast<double>(rect.Xmax), static_cast<double>(rect.Ymax) };

        m_curveTree.Insert(minPt, maxPt, pShape);
    }
    LOG_DEBUG("SortAlgoImpl::buildCurveTree completed");
}

void SortAlgoImpl::visitByNearest(MxPoint checkPt, int hierarchyLayer, int graphLayer)
{
    LOG_INFO("SortAlgoImpl::visitByNearest called - hierarchy=" << hierarchyLayer << ", graph=" << graphLayer);
    std::vector<Curve*> nearCurves;

    Curve* pNullCurve = nullptr;

    int maxNear = 5;
    findNearShapes(checkPt, pNullCurve, hierarchyLayer, graphLayer, maxNear, nearCurves);
    if (nearCurves.empty()) {
        LOG_WARNING("visitByNearest: no near shapes found");
        return;
    }

    auto idAndReversedPair = findNearestShapes(checkPt, pNullCurve, nearCurves);
    int pos = idAndReversedPair.first;
    if (pos < 0 || pos > static_cast<int>(nearCurves.size() - 1))
    {
        LOG_ERROR("visitByNearest: invalid nearest shape position " << pos);
        return;
    }
    Curve* nearestCurve = nearCurves[pos];
    if (!nearestCurve) {
        LOG_ERROR("visitByNearest: null nearest curve");
        return;
    }

    // offsprings
    LOG_INFO("visitByNearest: visiting offspring and brothers");
    visitOffspring(checkPt, nearestCurve);
    record(nearestCurve);

    // brothers
    std::optional<MxPoint> maybeLastPt = BusinessUtility::getLastPointWithTech(nearestCurve);
    if (!maybeLastPt.has_value())
    {
        LOG_WARNING("visitByNearest: failed to get last point with tech");
        return;
    }

    MxPoint lastPt = maybeLastPt.value();
    visitBrothers(lastPt, nearestCurve, graphLayer);

    // father
    MxPoint lastVisitedPt = getLastVisitedPoint();
    visitFather(lastVisitedPt, nearestCurve);
    LOG_INFO("SortAlgoImpl::visitByNearest completed");
}

void SortAlgoImpl::sortSameGraphLayerCurves(Curve* nearestCurve, MxPoint checkPt, MxPoint& lastPt,
    std::vector<Curve*>& shapesOneGraphLayer)
{
    LOG_INFO("SortAlgoImpl::sortSameGraphLayerCurves called with " << shapesOneGraphLayer.size() << " curves");
    Curve* pCheckCurve = nullptr;
    int processedCount = 0;
    while (!shapesOneGraphLayer.empty())
    {
        auto idAndReversedPair = findNearestShapes(checkPt, pCheckCurve , shapesOneGraphLayer);
        int pos = idAndReversedPair.first;
        if (pos < 0 || pos > static_cast<int>(shapesOneGraphLayer.size() - 1))
        {
            LOG_ERROR("sortSameGraphLayerCurves: invalid position " << pos << " for size " << shapesOneGraphLayer.size());
            return;
        }

        nearestCurve = shapesOneGraphLayer[pos];
        if (!nearestCurve) {
            LOG_ERROR("sortSameGraphLayerCurves: null nearest curve");
            return;
        }
        bool needReverse = idAndReversedPair.second;
        if (needReverse && !m_parameters.nDisableChangeCutDir)
        {
            GeoUtility::reverseCurve(nearestCurve);
            LOG_DEBUG("sortSameGraphLayerCurves: reversed curve");
        }

        std::optional<MxPoint> maybeLastPt = BusinessUtility::getLastPointWithTech(nearestCurve);
        if (!maybeLastPt.has_value())
        {
            LOG_WARNING("sortSameGraphLayerCurves: failed to get last point");
            return;
        }
        lastPt = maybeLastPt.value();

        checkPt = lastPt;
        pCheckCurve = nearestCurve;

        int localGraphLayer = -1;
        visitOffspring(checkPt, nearestCurve, localGraphLayer);
        record(nearestCurve);

        auto it = std::find(shapesOneGraphLayer.begin(), shapesOneGraphLayer.end(), nearestCurve);
        if (it != shapesOneGraphLayer.end())
        {
            shapesOneGraphLayer.erase(it);
            processedCount++;
        }
    }
    LOG_INFO("SortAlgoImpl::sortSameGraphLayerCurves completed - processed " << processedCount << " curves");
}

void SortAlgoImpl::visitOffspring(MxPoint checkPt, Curve* pCurCurve, int graphLayer)
{
    LOG_INFO("SortAlgoImpl::visitOffspring called");
    if (!pCurCurve) {
        LOG_ERROR("visitOffspring: null parent curve");
        return;
    }
    auto sons = getSons(pCurCurve);
    if (sons.empty())
    {
        LOG_DEBUG("visitOffspring: no sons found");
        return;
    }

    MxPoint lastPt;
    Curve* nearestCurve = nullptr;

    auto shapesByGraphLayer = splitShapesByGraphLayer(sons, m_graphLayerIds);
    if (shapesByGraphLayer.empty()) {
        LOG_WARNING("visitOffspring: no graph layers found");
        return;
    }

    int layerCount = 0;
    for (auto shapesOneGraphLayer : shapesByGraphLayer)
    {
        if (shapesOneGraphLayer.empty())
        {
            LOG_DEBUG("visitOffspring: layer " << layerCount << " is empty");
            layerCount++;
            continue;
        }

        // sort same graph layer sons
        sortSameGraphLayerCurves(nearestCurve, checkPt, lastPt, shapesOneGraphLayer);
        layerCount++;
    }

    visitBrothers(lastPt, nearestCurve, graphLayer);
    LOG_INFO("SortAlgoImpl::visitOffspring completed");
}

void SortAlgoImpl::visitBrothers(MxPoint point, Curve* pCurCurve, int graphLayer)
{
    LOG_INFO("SortAlgoImpl::visitBrothers called");
    std::vector<Curve*> brothers = getBrothers(pCurCurve, graphLayer);

    if (brothers.empty())
    {
        LOG_DEBUG("visitBrothers: no brothers found");
        return;
    }

    // visit brothers
    Curve* pLastCurve = pCurCurve;
    if (!pLastCurve) {
        LOG_ERROR("visitBrothers: null current curve");
        return;
    }

    int nVisit = 0;
    int s = static_cast<int>(brothers.size());
    int visitedCount = 0;
    while (nVisit < s)
    {
        std::optional<MxPoint> maybeEndPt = BusinessUtility::getLastPointWithTech(pLastCurve);
        if (!maybeEndPt.has_value())
        {
            LOG_WARNING("visitBrothers: failed to get last point at iteration " << nVisit);
            return;
        }
        MxPoint endPt = maybeEndPt.value();

        auto edgePair = findDeepestNearestCurve(endPt, pLastCurve, brothers);
        Curve* nearestOffspring = edgePair.first;
        Curve* nearestBro = edgePair.second;
        if (!nearestOffspring)
        {
            LOG_DEBUG("visitBrothers: no nearest offspring found at iteration " << nVisit);
            continue;
        }
        if (!nearestBro) {
            LOG_ERROR("visitBrothers: null nearest brother at iteration " << nVisit);
            continue;
        }

        int localGraphLayer = -1;
        visitOffspring(endPt, nearestBro, localGraphLayer);
        record(nearestBro);

        pLastCurve = nearestBro;
        nVisit++;
        visitedCount++;
    }
    LOG_INFO("SortAlgoImpl::visitBrothers completed - visited " << visitedCount << " brothers");
}

void SortAlgoImpl::visitFather(MxPoint checkPt, Curve* pCurCurve)
{
    LOG_INFO("SortAlgoImpl::visitFather called");
    Curve* father = getFather(pCurCurve);
    if (!father)
    {
        LOG_DEBUG("visitFather: no father found");
        return;
    }
    if (!pCurCurve) {
        LOG_ERROR("visitFather: null current curve");
        return;
    }

    record(father);

    std::optional<MxPoint> maybeEndPt = BusinessUtility::getLastPointWithTech(father);
    if (!maybeEndPt.has_value())
    {
        LOG_WARNING("visitFather: failed to get last point from father");
        return;
    }
    MxPoint endPt = maybeEndPt.value();

    visitBrothers(endPt, father);

    Curve* grandFather = getFather(father);
    if (!grandFather)
    {
        LOG_DEBUG("visitFather: no grandfather found");
        return;
    }

    visitFather(endPt, father);
    LOG_INFO("SortAlgoImpl::visitFather completed");
}

void SortAlgoImpl::visitByHierarchyLayer(std::vector<CDraw*>& oneGraphLayerShapes, int graphLayer, int hierarchyLayer)
{
    std::vector<std::int64_t> ids1 = getDrawIds(oneGraphLayerShapes);

    // sort curves of the same level of the same father
    auto sorted = sortCurvesSameLevelSameFather(oneGraphLayerShapes, graphLayer, hierarchyLayer);

#if DEBUG_SORT
    std::vector<std::int64_t> ids2 = getDrawIds(sorted);
#endif

    for (auto pDraw : sorted)
    {
        if (auto pCurve = dynamic_cast<Curve*>(pDraw))
        {
            visitFromDeepest(pCurve, hierarchyLayer);
        }
    }

    std::vector<std::int64_t> ids3 = getCurveIds(m_sortedCurves);
}

void SortAlgoImpl::adjustLastCurve() const
{
    int s = m_sortedCurves.size();
    bool allowChangeOutContourStartPt = m_parameters.nSmartSortOutsideFrame > 0;

    if (s > 1 && allowChangeOutContourStartPt)
    {
        auto pCrv1 = m_sortedCurves[s - 2];
        auto pCrv2 = m_sortedCurves[s - 1];

        std::vector<Curve*> curves{ pCrv2 };
        if (auto maybeCurveInterInfo = BusinessUtility::calcToCurvesMinDist(pCrv1, curves))
        {
            auto curveInterInfo = maybeCurveInterInfo.value();
            int eleId2 = curveInterInfo.eleId2;
            int subId2 = curveInterInfo.subId2;
            auto pt2 = curveInterInfo.pt2;

            [[maybe_unused]] bool ok = GeoUtility::adjustCurveStartPointOneShot(pCrv2, eleId2, subId2, pt2);
        }
    }
}

std::vector<CDraw*> SortAlgoImpl::sortCurvesSameLevelSameFather(std::vector<CDraw*>& oneGraphLayerShapes, int graphLayer,
    int hierarchyLayer)
{
    std::vector<CDraw*> sortedDraws;
    std::vector<CDraw*> curves{ oneGraphLayerShapes.begin(), oneGraphLayerShapes.end() };
    auto sortedDrawsOneLayer = m_outStrategy->sort(curves);
    sortedDraws.insert(sortedDraws.end(), sortedDrawsOneLayer.begin(), sortedDrawsOneLayer.end());

    if (!sortedDraws.empty() )
    {
        auto pLastDraw = sortedDraws.back();
        calcLastPtForLattice(pLastDraw);
    }

    return sortedDrawsOneLayer;
}

void SortAlgoImpl::calcLastPtForLattice(CDraw* pLastDraw)
{
    if (!pLastDraw)
    {
        return;
    }

    if (!m_maybeLastPt)
    {
        MxPoint lastPt{};
        m_maybeLastPt = lastPt;

        return;
    }

    auto pCurve = dynamic_cast<Curve*>(pLastDraw);

    // should be hole
    if (pCurve->iParentLevel != 0)
    {
        return;
    }

    auto pLatticeStrategy = std::dynamic_pointer_cast<LatticeSortStrategy>(m_outStrategy);
    if (!pLatticeStrategy)
    {
        m_maybeLastPt = pCurve->GetLastPoint();
        return;
    }

    auto fatherMap = pLatticeStrategy->getFatherMap();
    if (fatherMap.find(pCurve) == fatherMap.end())
    {
        m_maybeLastPt = pCurve->GetLastPoint();
        return;
    }

    auto fathers = fatherMap.at(pCurve);
    if (fathers.empty())
    {
        m_maybeLastPt = pCurve->GetLastPoint();
        return;
    }

    auto pContour = fathers[0];

    auto shapesByZone = pLatticeStrategy->getShapesByZone();
    int zoneId = -1;
    for (auto& item : shapesByZone)
    {
        auto& curves = item.second;
        if (std::find(curves.begin(), curves.end(), pContour) != curves.end())
        {
            zoneId = item.first;
            break;
        }
    }

    auto pts = pLatticeStrategy->getStartPts();
    if (zoneId >= 0 && zoneId < pts.size())
    {
        m_maybeLastPt = pts.at(zoneId);
    }
}

bool SortAlgoImpl::switchLastTwoCurvesByDist(Curve* pWalkedHole, Curve* pWalkedHole2, Curve* pWalkedContour,
    const std::vector<Curve*>& neighborHoles)
{
    LOG_INFO("SortAlgoImpl::switchLastTwoCurvesByDist called");
    // 210龙门架4.5板子-不共边.dxf
    if (pWalkedHole && pWalkedHole2 && pWalkedContour && !neighborHoles.empty())
    {
        auto fp1 = pWalkedHole->GetFirstPoint();
        auto fp2 = pWalkedHole2->GetFirstPoint();
        auto fp = pWalkedContour->GetFirstPoint();
        auto fpOfNeighborHole = neighborHoles[0]->GetFirstPoint();

        double hole2_to_hole1_dist = GeoUtility::ptToPtDist(fp2, fp1);
        double hole1_to_neighbor_hole_dist = GeoUtility::ptToPtDist(fp1, fpOfNeighborHole);
        int emptyMoveLen1 = hole2_to_hole1_dist + hole1_to_neighbor_hole_dist;

        double hole1_to_hole2_dist = hole2_to_hole1_dist;
        double hole2_to_neighbor_hole_dist = GeoUtility::ptToPtDist(fp2, fpOfNeighborHole);
        int emptyMoveLen2 = hole1_to_hole2_dist + hole2_to_neighbor_hole_dist;

        if (emptyMoveLen2 < emptyMoveLen1)
        {
            int nWalked = m_sortedCurves.size();
            if (nWalked >= 3) {
                m_sortedCurves[nWalked - 2] = pWalkedHole2;
                m_sortedCurves[nWalked - 3] = pWalkedHole;
                LOG_INFO("SortAlgoImpl::switchLastTwoCurvesByDist: curves switched, len2=" << emptyMoveLen2 << " < len1=" << emptyMoveLen1);
                return true;
            }
            else {
                LOG_ERROR("switchLastTwoCurvesByDist: invalid sorted curves size=" << nWalked);
            }
        }
    }
    else {
        if (!pWalkedHole) LOG_WARNING("switchLastTwoCurvesByDist: pWalkedHole is null");
        if (!pWalkedHole2) LOG_WARNING("switchLastTwoCurvesByDist: pWalkedHole2 is null");
        if (!pWalkedContour) LOG_WARNING("switchLastTwoCurvesByDist: pWalkedContour is null");
        if (neighborHoles.empty()) LOG_WARNING("switchLastTwoCurvesByDist: neighborHoles is empty");
    }

    return false;
}

void SortAlgoImpl::visitSameLevelByNearest(const std::vector<std::vector<Curve*>>& shapesByLayer,
    const std::shared_ptr<NearestSortStrategy>& pNearestStrategy,
    std::vector<Curve*>& sortedNeighborHoles,
    std::vector<Curve*>& neighborHoles)
{
    LOG_INFO("SortAlgoImpl::visitSameLevelByNearest called");
    if (!pNearestStrategy) {
        LOG_ERROR("visitSameLevelByNearest: null NearestSortStrategy");
        return;
    }
    MxPoint startPt{ 0, 0 };
    Curve* pLastDraw = nullptr;
    if (!shapesByLayer.empty() && !shapesByLayer.at(0).empty())
    {
        pLastDraw = shapesByLayer.at(0).back();
    }

    calcLastPtForLattice(pLastDraw);
    if (m_maybeLastPt)
    {
        startPt = m_maybeLastPt.value();
    }

#if DEBUG_SORT
    std::vector<std::int64_t> ids0 = getCurveIds(shapesByLayer[0]);
    std::vector<std::int64_t> ids1 = getCurveIds(m_sortedCurves);
    std::vector<std::int64_t> ids2 = getCurveIds(neighborHoles);
#endif

    if (m_sortedCurves.size() > 2)
    {
        int n = m_sortedCurves.size();
        auto pLastCrv = m_sortedCurves.at(n - 1);
        auto pSecondLastCrv = m_sortedCurves.at(n - 2);
        Curve* pLastHole = pSecondLastCrv->iParentLevel == 0 ? pSecondLastCrv : nullptr;
        Curve* pLastContour = pLastCrv->iParentLevel == -1 ? pLastCrv : nullptr;

        if (pLastHole && pLastContour)
        {
            startPt = pLastHole->GetFirstPoint();
        }
    }

    int layerCount = 0;
    for (auto shapeOneLayer : shapesByLayer)
    {
        std::vector<CDraw*> baseVector;
        baseVector.resize(shapeOneLayer.size());

        std::transform(shapeOneLayer.begin(), shapeOneLayer.end(), baseVector.begin(),
            [](Curve* ptr) { return static_cast<CDraw*>(ptr); });

        pNearestStrategy->clearSavedShape();
        if (!sortedNeighborHoles.empty() )
        {
            startPt = sortedNeighborHoles.back()->GetLastPoint();
        }
        DShapes sortedDrawings = pNearestStrategy->sortFromPosition(baseVector, startPt);

        if (sortedDrawings.size() == shapeOneLayer.size())
        {
            std::vector<Curve*> derivedVector;
            derivedVector.resize(sortedDrawings.size());
            std::transform(sortedDrawings.begin(), sortedDrawings.end(), derivedVector.begin(),
                [](CDraw* ptr) { return dynamic_cast<Curve*>(ptr); });

            sortedNeighborHoles.insert(sortedNeighborHoles.end(), derivedVector.begin(), derivedVector.end());
            layerCount++;
        }
        else {
            LOG_WARNING("visitSameLevelByNearest: layer " << layerCount << " sort size mismatch: "
                << sortedDrawings.size() << " != " << shapeOneLayer.size());
        }
    }

    neighborHoles = sortedNeighborHoles;
    LOG_INFO("SortAlgoImpl::visitSameLevelByNearest completed - processed " << layerCount << " layers");
}

void SortAlgoImpl::sortInnerCurves(std::vector<std::vector<Curve*>>& shapesByLayer,
    std::vector<Curve*>& sortedNeighborHoles,
    std::vector<Curve*>& neighborHoles)
{
    LOG_INFO("SortAlgoImpl::sortInnerCurves called");
    if (shapesByLayer.empty()) {
        LOG_WARNING("sortInnerCurves: shapesByLayer is empty");
        return;
    }
    auto pNearestStrategy = std::dynamic_pointer_cast<NearestSortStrategy>(m_inStrategy);

    if (pNearestStrategy)
    {
        visitSameLevelByNearest(shapesByLayer, pNearestStrategy, sortedNeighborHoles, neighborHoles);
    }
    else
    {
        for (auto& shapeOneLayer : shapesByLayer)
        {
            std::vector<CDraw*> baseVector;
            baseVector.resize(shapeOneLayer.size());

            std::transform(shapeOneLayer.begin(), shapeOneLayer.end(), baseVector.begin(),
                [](Curve* ptr) { return static_cast<CDraw*>(ptr); });

            auto localSorted = m_inStrategy->sort(baseVector);

            std::vector<Curve*> derivedVector;
            derivedVector.resize(localSorted.size());
            std::transform(localSorted.begin(), localSorted.end(), derivedVector.begin(),
                [](CDraw* ptr) { return dynamic_cast<Curve*>(ptr); });

            sortedNeighborHoles.insert(sortedNeighborHoles.end(), derivedVector.begin(), derivedVector.end());
        }

        neighborHoles = sortedNeighborHoles;
    }

    if (pNearestStrategy)
    {
        bool allowChangeOutContourStartPt = m_parameters.nSmartSortOutsideFrame > 0;
        bool allowChangeHoleStartPt = m_parameters.nSmartSortInsideFrame > 0;

        if (allowChangeOutContourStartPt && allowChangeHoleStartPt)
        {
            auto shapesByLayer0 = splitShapesByGraphLayer(neighborHoles, m_graphLayerIds);

            neighborHoles.clear();
            for (auto shapeOneLayer : shapesByLayer0)
            {
                std::set<Curve*> crvSet(shapeOneLayer.begin(), shapeOneLayer.end());

                Curve* pStartCrv = nullptr;
                if (!neighborHoles.empty())
                {
                    Curve* pLastCrv = neighborHoles.back();
                    MxPoint lastPt = pLastCrv->GetFirstPoint();

                    pStartCrv = getNearestByStart(lastPt, crvSet);
                }
                else
                {
                    pStartCrv = shapeOneLayer[0];
                }

                crvSet.erase(pStartCrv);
                std::vector<Curve*> toSort{ crvSet.begin(), crvSet.end() };

                auto tmpSorted = adjustStartWithStartingCurveByNearest(pStartCrv, toSort);

                neighborHoles.push_back(pStartCrv);
                neighborHoles.insert(neighborHoles.end(), tmpSorted.begin(), tmpSorted.end());

#if DEBUG_SORT
                std::vector<std::int64_t> ids2 = getCurveIds(neighborHoles);
                int a = 1;
#endif
            }
        }
    }
    LOG_INFO("SortAlgoImpl::sortInnerCurves completed");
}

void SortAlgoImpl::adjustContourStart(std::vector<Curve*>& neighborHoles)
{
    LOG_INFO("SortAlgoImpl::adjustContourStart called");
    std::vector<std::int64_t> ids2 = getCurveIds(neighborHoles);

    bool allowChangeOutContourStartPt = m_parameters.nSmartSortOutsideFrame > 0;
    bool allowChangeHoleStartPt = m_parameters.nSmartSortInsideFrame > 0;

    int nWalked = m_sortedCurves.size();
    if (nWalked > 2 && (allowChangeOutContourStartPt || allowChangeHoleStartPt))
    {
        size_t n = m_sortedCurves.size();
        auto pLastCrv = m_sortedCurves.at(n - 1);
        auto pSecondLastCrv = m_sortedCurves.at(n - 2);
        auto pThirdLastCrv = nWalked > 3 ? m_sortedCurves.at(n - 3) : nullptr;

        if (!pLastCrv) {
            LOG_ERROR("adjustContourStart: pLastCrv is null");
            return;
        }
        if (!pSecondLastCrv) {
            LOG_ERROR("adjustContourStart: pSecondLastCrv is null");
            return;
        }

        Curve* pWalkedHole = pSecondLastCrv->iParentLevel == 0 ? pSecondLastCrv : nullptr;
        Curve* pWalkedHole2 = (pThirdLastCrv && pThirdLastCrv->iParentLevel == 0) ? pThirdLastCrv : nullptr;
        Curve* pWalkedContour = pLastCrv->iParentLevel == -1 ? pLastCrv : nullptr;

        if (switchLastTwoCurvesByDist(pWalkedHole, pWalkedHole2, pWalkedContour, neighborHoles))
        {
            auto tmp = pWalkedHole;
            pWalkedHole = pWalkedHole2;
            pWalkedHole2 = tmp;
        }

        if (pWalkedHole && pWalkedContour)
        {
            adjustOutContourStartBySortedNeighborHoles(pWalkedHole, pWalkedContour, neighborHoles,
                allowChangeOutContourStartPt, allowChangeHoleStartPt);
        }
        else if (pWalkedContour)
        {
            auto sorted = adjustStartWithStartingCurveByNearest(pWalkedContour, neighborHoles);
        }
        else {
            LOG_WARNING("adjustContourStart: no valid hole/contour found for adjustment");
        }
    }
    else {
        if (nWalked <= 2) LOG_WARNING("adjustContourStart: insufficient walked curves: " << nWalked);
        if (!allowChangeOutContourStartPt && !allowChangeHoleStartPt) 
            LOG_WARNING("adjustContourStart: contour adjustment disabled");
    }

    int recordedCount = 0;
    for (auto pCrv : neighborHoles)
    {
        if (pCrv) {
            record(pCrv);
            recordedCount++;
        }
        else {
            LOG_ERROR("adjustContourStart: null curve in neighborHoles");
        }
    }
    LOG_INFO("SortAlgoImpl::adjustContourStart completed - recorded " << recordedCount << " curves");
}

void SortAlgoImpl::visitFromDeepest(Curve* pCurve, int nLevel)
{
    LOG_INFO("SortAlgoImpl::visitFromDeepest called with nLevel=" << nLevel);
    if (!pCurve) {
        LOG_ERROR("visitFromDeepest: null curve pointer");
        return;
    }
    size_t testLevel = nLevel + 1;
    if (testLevel >= m_fatherToSonsMapByHierarchy.size())
    {
        record(pCurve);
        LOG_INFO("visitFromDeepest: reached max hierarchy level, recording curve");
        return;
    }

    const auto& curLevelFatherToSonsMap = m_fatherToSonsMapByHierarchy.at(testLevel);

    if (curLevelFatherToSonsMap.find(pCurve) == curLevelFatherToSonsMap.end())
    {
        record(pCurve);
        LOG_INFO("visitFromDeepest: curve not found in level " << testLevel << ", recording");
        return;
    }

    const auto& sons = curLevelFatherToSonsMap.at(pCurve);
    if (sons.empty()) {
        LOG_WARNING("visitFromDeepest: no sons found for curve at level " << testLevel);
    }

    if (bool deeperLevelExist = nLevel + 2 <= m_fatherToSonsMapByHierarchy.size() - 1)
    {
        int sonCount = 0;
        for (auto son : sons)
        {
            if (son) {
                visitFromDeepest(son, testLevel);
                sonCount++;
            }
            else {
                LOG_ERROR("visitFromDeepest: null son in hierarchy");
            }
        }
        LOG_INFO("visitFromDeepest: processed " << sonCount << " sons at level " << testLevel);
    }
    else
    {
        std::vector<Curve*> neighborHoles = sons;

        std::vector<std::int64_t> ids1 = getCurveIds(neighborHoles);

        std::vector<std::vector<Curve*>> shapesByLayer;
        if (m_sortByGraphLayer)
        {
            shapesByLayer = splitShapesByGraphLayer(neighborHoles, m_graphLayerIds);
        }
        else
        {
            shapesByLayer.push_back(neighborHoles);
        }

        if (m_inStrategy)
        {
            std::vector<Curve*> sortedNeighborHoles;
            sortInnerCurves(shapesByLayer, sortedNeighborHoles, neighborHoles);
        }
        else {
            LOG_ERROR("visitFromDeepest: null inner sort strategy");
        }

        bool allowChangeOutContourStartPt = m_parameters.nSmartSortOutsideFrame > 0;
        bool allowChangeHoleStartPt = m_parameters.nSmartSortInsideFrame > 0;

        bool isOutContour = false;
        if (!neighborHoles.empty())
        {
            int nHierarchyLayer = neighborHoles.front()->iParentLevel + 1;
            isOutContour = (nHierarchyLayer % 2 == 0);
        }

        if ((allowChangeOutContourStartPt && isOutContour) || (allowChangeHoleStartPt && !isOutContour))
        {
            if (!m_sortedCurves.empty())
            {
                adjustContourStart(neighborHoles);
            }
            else
            {
                // adjust first contour by its holes
                LOG_INFO("visitFromDeepest: adjusting first contour");
                adjustStartWithStartingCurveByNearest(pCurve, neighborHoles);
            }
        }

        int recordedCount = 0;
        for (auto h : neighborHoles)
        {
            if (h) {
                record(h);
                recordedCount++;
            }
            else {
                LOG_ERROR("visitFromDeepest: null curve in neighborHoles");
            }
        }
        LOG_INFO("visitFromDeepest: recorded " << recordedCount << " neighbor holes");
    }

    if (pCurve)
    {
        record(pCurve);

        recordPieceCurveIds(pCurve);
    }
    LOG_INFO("visitFromDeepest completed - nLevel=" << nLevel);
}

MxPoint SortAlgoImpl::getLastVisitedPoint() const
{
    int s = static_cast<int>(m_sortedCurves.size());
    if (s == 0)
    {
        LOG_DEBUG("getLastVisitedPoint: no sorted curves");
        return {};
    }

    auto lastShape = m_sortedCurves.back();

    auto pLastCurve = lastShape;
    if (!pLastCurve)
    {
        LOG_ERROR("getLastVisitedPoint: null last curve");
        return {};
    }

    std::optional<MxPoint> maybeLastPt = BusinessUtility::getLastPointWithTech(pLastCurve);
    if (!maybeLastPt.has_value())
    {
        LOG_WARNING("getLastVisitedPoint: failed to get last point with tech");
        return {};
    }
    MxPoint lastPt = maybeLastPt.value();

    return lastPt;
}

std::vector<Curve*> SortAlgoImpl::getOffsprings(Curve* pCurve)
{
    std::vector<Curve*> offsprings;

    auto sons = getSons(pCurve);

    for (auto son : sons)
    {
        std::vector<Curve*> offspringsLocal = getOffsprings(son);

        if (!offspringsLocal.empty())
        {
            offsprings.insert(offsprings.end(), offspringsLocal.begin(), offspringsLocal.end());
        }
        else
        {
            offsprings.push_back(son);
        }
    }

    return offsprings;
}

std::vector<Curve*> SortAlgoImpl::getBrothers(Curve* pCurve, int graphLayer)
{
    if (!pCurve)
    {
        return {};
    }

    std::vector<Curve*> brothers;
    std::vector<Curve*> validBrothers;

    Curve* father = getFather(pCurve);
    if (!father)
    {
        if (!m_contourLayers.empty())
        {
            auto& topLayer = m_contourLayers[0];
            for (auto pEdge : topLayer)
            {
                if (pEdge == pCurve)
                {
                    continue;
                }

                brothers.push_back(pEdge);
            }
        }
    }
    else
    {
        auto sons = getSons(father);

        sons.erase(std::remove(sons.begin(), sons.end(), pCurve), sons.end());

        validBrothers = sons;
    }

    for (auto bro : brothers)
    {
        if (m_visitedCurveSet.find(bro) != m_visitedCurveSet.end())
        {
            continue;
        }

        if (graphLayer >= 0 && bro->getLayer() != graphLayer)
        {
            continue;
        }

        validBrothers.push_back(bro);
    }

    return validBrothers;
}

Curve* SortAlgoImpl::getFather(Curve* pCurve)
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
        if (m_fatherMap.find(pCurve) == m_fatherMap.end())
        {
            return nullptr;
        }

        auto fathers = m_fatherMap[pCurve];
        if (fathers.empty())
        {
            return nullptr;
        }
        father = fathers[0];
    }

    return father;
}

std::vector<Curve*> SortAlgoImpl::getSons(Curve* pCurve)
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
        if (m_sonMap.find(pCurve) == m_sonMap.end())
        {
            return sons;
        }

        sons = m_sonMap[pCurve];
    }

    return sons;
}

void SortAlgoImpl::record(Curve* pCurve)
{
    LOG_INFO("SortAlgoImpl::record called");
    if (!pCurve) {
        LOG_ERROR("record: null curve pointer");
        return;
    }
    auto result = m_visitedCurveSet.insert(pCurve);
    if (bool ok = result.second)
    {
        m_sortedCurves.push_back(pCurve);
        LOG_INFO("SortAlgoImpl::record completed - curve recorded");
    }
    else
    {
        LOG_WARNING("record: curve already visited");
    }
}

SortAlgoImpl::SortAlgoImpl()
{

}

SortAlgoImpl::SortAlgoImpl(const std::vector<CDraw*>& shapes)
{
    m_shapes = shapes;
}

void SortAlgoImpl::setShapes(const std::vector<CDraw*>& shapes)
{
    m_shapes = shapes;
}

void SortAlgoImpl::setParameters(const ParametersOfSort& param)
{
    m_parameters = param;
}

ParametersOfSort SortAlgoImpl::getParameters() const
{
    return m_parameters;
}

std::vector<CDraw*> SortAlgoImpl::sort(SORT_METHOD sortMethod)
{
    LOG_INFO("SortAlgoImpl::sort called - sortMethod=" << static_cast<int>(sortMethod));
    auto result = sortWithHierarchy(sortMethod);
    LOG_INFO("SortAlgoImpl::sort completed - returned " << result.size() << " draws");
    return result;
}

std::vector<Curve*> SortAlgoImpl::getRelatedCurves()
{
    return getCurvesOfDrawings(m_shapes, m_virtualCrvToDrawMap);
}

void SortAlgoImpl::getHierarchyInfos(std::vector<Curve*>& allCurves)
{
    LOG_INFO("SortAlgoImpl::getHierarchyInfos called with " << allCurves.size() << " curves");
    // calc contour layers.
    ContourHierarchy contourHierarchyAlgo;
    contourHierarchyAlgo.sort(allCurves);

    m_contourLayers = contourHierarchyAlgo.getLayers();
    m_fatherToSonsMapByHierarchy = contourHierarchyAlgo.getFatherToSonsMapByLayer();
    m_fatherMap = contourHierarchyAlgo.getFatherMap();
    m_sonMap = contourHierarchyAlgo.getSonMap();
    
    LOG_INFO("SortAlgoImpl::getHierarchyInfos completed - " << m_contourLayers.size() << " layers found");
}

void SortAlgoImpl::getValidGraphLayerIds()
{
    LOG_DEBUG("SortAlgoImpl::getValidGraphLayerIds called");
    if (m_parameters.nEnableLayerPieceSort != 1 || !m_parameters.pLayerInfo || m_parameters.pLayerInfo->m_LayerList.
        size() <= 1)
    {
        m_sortByGraphLayer = false;
        LOG_DEBUG("getValidGraphLayerIds: layer piece sort disabled");
    }
    else
    {
        m_sortByGraphLayer = true;

        auto layers = m_parameters.pLayerInfo->m_LayerList;

        m_graphLayerIds.resize(layers.size());

        // get layer ids
        std::transform(layers.begin(), layers.end(), m_graphLayerIds.begin(),
            [](const LayerNode* pLayer) { 
                if (!pLayer) {
                    LOG_ERROR("getValidGraphLayerIds: null layer node");
                    return -1;
                }
                return pLayer->m_nLayer; 
            });
        
        LOG_DEBUG("getValidGraphLayerIds: found " << m_graphLayerIds.size() << " layers");
    }
}

std::vector<CDraw*> SortAlgoImpl::sortWithHierarchy(SORT_METHOD sortMethod)
{
    LOG_INFO("SortAlgoImpl::sortWithHierarchy called");
    getValidGraphLayerIds();

    recordPieces();

    std::vector<Curve*> allCurves = getRelatedCurves();
    if (allCurves.empty()) {
        LOG_ERROR("sortWithHierarchy: no related curves found");
    }
    buildCurveTree(allCurves);

    recordCurveWithLead(allCurves);

    getHierarchyInfos(allCurves);

    sortByHierarchyLayer(sortMethod);

    generateCurveLead();

    // adjust pre/next empty move seg.
    generateEmptyMoves();

    // regroup to pieces / groups
    auto result = reGroupSortedCurves();
    LOG_INFO("SortAlgoImpl::sortWithHierarchy completed - returned " << result.size() << " items");
    return result;
}

void SortAlgoImpl::recordCurveWithLead(std::vector<Curve*>& allCurves)
{
    LOG_INFO("SortAlgoImpl::recordCurveWithLead called with " << allCurves.size() << " curves");
    int recordedCount = 0;
    for (auto pDraw: allCurves)
    {
        auto pCurve = dynamic_cast<Curve*>(pDraw);
        if (!pCurve)
        {
            if (pDraw) LOG_WARNING("recordCurveWithLead: cast to Curve failed");
            continue;
        }

        auto [hasLeadIns, hasLeadOuts] = BusinessUtility::hasLeadEdges(pCurve);
        if (hasLeadIns)
        {
            MxPoint pt = pCurve->GetFirstPoint();
            m_leadMap.insert({ pCurve, pt });
            recordedCount++;
        }
    }
    LOG_INFO("SortAlgoImpl::recordCurveWithLead completed - recorded " << recordedCount << " curves with lead");
}

void SortAlgoImpl::generateCurveLead()
{
    for (auto pCrv : m_sortedCurves)
    {
        if (m_leadMap.find(pCrv) == m_leadMap.end())
        {
            continue;
        }

        auto oldStartPt = m_leadMap[pCrv];
        auto startPt = pCrv->GetFirstPoint();

        if (GeoUtility::samePoint(startPt, oldStartPt))
        {
            continue;
        } 

        add_leader_line(pCrv);
    }
}

void SortAlgoImpl::generateEmptyMoves()
{
    LOG_INFO("SortAlgoImpl::generateEmptyMoves called");
    MxPoint lastShapeLastPt;
    bool bUseLastPt = false;

    if (m_sortedCurves.empty()) {
        LOG_WARNING("generateEmptyMoves: no sorted curves");
        return;
    }

    std::vector<CDraw*> baseVector;
    baseVector.resize(m_sortedCurves.size());
    std::transform(m_sortedCurves.begin(), m_sortedCurves.end(), baseVector.begin(),
        [](Curve* ptr) { 
            if (!ptr) LOG_ERROR("generateEmptyMoves: null curve in transform");
            return static_cast<CDraw*>(ptr); 
        });
    BusinessUtility::generateEmptyMoveEdges(baseVector, lastShapeLastPt, bUseLastPt);
    LOG_INFO("SortAlgoImpl::generateEmptyMoves completed");
}

std::vector<CDraw*> SortAlgoImpl::sortWithoutHierarchy(SORT_METHOD sortMethod)
{
    LOG_INFO("SortAlgoImpl::sortWithoutHierarchy called - sortMethod=" << static_cast<int>(sortMethod));
    std::vector<CDraw*> resultVec;

    // 1. sort outer contour
    m_outStrategy = makeStrategy<CDraw*>(sortMethod, m_parameters, static_cast<int>(m_shapes.size()));

    if (m_outStrategy)
    {
        resultVec = m_outStrategy->sort(m_shapes);
        LOG_INFO("sortWithoutHierarchy: outer contour sorted - " << resultVec.size() << " items");
    }
    else {
        LOG_ERROR("sortWithoutHierarchy: failed to create outer strategy");
    }

    if (resultVec.size() < m_shapes.size())
    {
        LOG_WARNING("sortWithoutHierarchy: sort result size " << resultVec.size() << " < input size " << m_shapes.size());
        resultVec = m_shapes;
    }

    g_sortProgress = 30;
    // 2. sort inner contour of component (piece)
    sortInner(resultVec, m_outStrategy->getSortMethod());

    g_sortProgress = 60;
    // 3. adjust pre/next empty move seg.
    MxPoint lastShapeLastPt;
    bool bUseLastPt = false;
    BusinessUtility::generateEmptyMoveEdges(resultVec, lastShapeLastPt, bUseLastPt);

    LOG_INFO("SortAlgoImpl::sortWithoutHierarchy completed - returned " << resultVec.size() << " items");
    return resultVec;
}

bool SortAlgoImpl::sortByMatrix(std::vector<CDraw*>& oneGraphLayerShapes, int nHierarchyLayer, int bFullMatrix)
{
    if (0 == nHierarchyLayer && bFullMatrix)
    {
        auto method = m_outStrategy->getSortMethod();

        if (m_outStrategy && (SORT_LATTICE == method || SORT_NEAREST == method))
        {
            auto pMatrixStrategy = std::make_shared<MatrixSortStrategy>();
            pMatrixStrategy->setDirection(false);
            pMatrixStrategy->setTurningStyle(true);
            auto sorted = pMatrixStrategy->sort(oneGraphLayerShapes);

            for (auto pDraw : sorted)
            {
                if (auto pCurve = dynamic_cast<Curve*>(pDraw))
                {
                    visitFromDeepest(pCurve, nHierarchyLayer);
                }
            }

#if DEBUG_SORT
            std::vector<std::int64_t> ids = getDrawIds(oneGraphLayerShapes);
            std::vector<std::int64_t> ids2 = getDrawIds(m_sortedCurves);
#endif

            return true;
        }
    }

    return false;
}

void SortAlgoImpl::setParamForLattice(std::vector<CDraw*>& oneGraphLayerShapes) const
{
    if (SORT_LATTICE == m_outStrategy->getSortMethod())
    {
        if (auto pLatticeStrategy = std::dynamic_pointer_cast<LatticeSortStrategy>(m_outStrategy))
        {
            pLatticeStrategy->setInnerStrategy(m_inStrategy);
            pLatticeStrategy->setContourLayers(m_contourLayers);
            pLatticeStrategy->setFatherToSonsMapByLayer(m_fatherToSonsMapByHierarchy);
            pLatticeStrategy->setFatherMap(m_fatherMap);
            pLatticeStrategy->setSonMap(m_sonMap);

            MATRIX_SORT_START_POS pos = MATRIX_SORT_FROM_LEFT_BOT;
            if (!m_sortedCurves.empty())
            {
                auto lastPt = m_sortedCurves.back()->GetLastPoint();
                CRectEx rect = BusinessUtility::calcRect(oneGraphLayerShapes);
                int minX = rect.Xmin;
                int minY = rect.Ymin;
                int maxX = rect.Xmax;
                int maxY = rect.Ymax;

                MxPoint p1{ minX, minY };
                MxPoint p2{ maxX, minY };
                MxPoint p3{ maxX, maxY };
                MxPoint p4{ minX, maxY };

                double dist1 = GeoUtility::ptToPtDist(p1, lastPt);
                double dist2 = GeoUtility::ptToPtDist(p2, lastPt);
                double dist3 = GeoUtility::ptToPtDist(p3, lastPt);
                double dist4 = GeoUtility::ptToPtDist(p4, lastPt);
                std::vector<double> distVec = { dist1, dist2, dist3, dist4 };

                auto result = std::minmax_element(distVec.begin(), distVec.end());
                size_t min_index = (size_t)std::distance(distVec.begin(), result.first);

                if (min_index == 1)
                {
                    pos = MATRIX_SORT_FROM_RIGHT_BOT;
                }
                else if (min_index == 2)
                {
                    pos = MATRIX_SORT_FROM_RIGHT_TOP;
                }
                else if (min_index == 3)
                {
                    pos = MATRIX_SORT_FROM_LEFT_TOP;
                }
            }

            pLatticeStrategy->setStartPosition(pos);
        }
    }
}

void SortAlgoImpl::sortByHierarchyLayer(SORT_METHOD sortMethod)
{
    LOG_INFO("SortAlgoImpl::sortByHierarchyLayer called");
    // split shapes by layer id
    if (m_contourLayers.empty()) {
        LOG_ERROR("sortByHierarchyLayer: m_contourLayers is empty");
        return;
    }
    auto& shapeSet = m_contourLayers[0];
    std::vector<CDraw*> topHierarchyCurves(shapeSet.begin(), shapeSet.end());
    if (topHierarchyCurves.empty()) {
        LOG_WARNING("sortByHierarchyLayer: no top hierarchy curves");
    }

    int hierarchyLayer = 0;
    if (m_sortByGraphLayer)
    {
        auto shapesByGraphLayer = splitShapesByGraphLayer(topHierarchyCurves, m_graphLayerIds);

        int layerCount = 0;
        for (size_t i = 0; i < shapesByGraphLayer.size(); i++)
        {
            int graphLayer = m_graphLayerIds[i];

            auto shapesOneGraphLayer = shapesByGraphLayer[i];
            if (shapesOneGraphLayer.empty())
            {
                continue;
            }

            sortByHierarchyLayerInner(shapesOneGraphLayer, sortMethod, hierarchyLayer, graphLayer);
            layerCount++;
        }
        LOG_INFO("sortByHierarchyLayer: processed " << layerCount << " graph layers");
    }
    else
    {
        sortByHierarchyLayerInner(topHierarchyCurves, sortMethod, hierarchyLayer);
    }

    // in case curves are missing.
    if (m_sortedCurves.empty())
    {
        LOG_WARNING("sortByHierarchyLayer: m_sortedCurves is empty, using all contour layers");
        for (auto& contours : m_contourLayers)
        {
            m_sortedCurves.insert(m_sortedCurves.end(), contours.begin(), contours.end());
        }
    }
    LOG_INFO("SortAlgoImpl::sortByHierarchyLayer completed");
}

void SortAlgoImpl::sortByHierarchyLayerInner(std::vector<CDraw*>& oneGraphLayerShapes,
    SORT_METHOD sortMethod, int hierarchyLayer, int graphLayer)
{
    LOG_INFO("SortAlgoImpl::sortByHierarchyLayerInner called with " << oneGraphLayerShapes.size() 
        << " shapes, hierarchy=" << hierarchyLayer);
    if (oneGraphLayerShapes.empty())
    {
        LOG_WARNING("sortByHierarchyLayerInner: empty shapes");
        return;
    }

    bool allowChangeOutContourStartPt = m_parameters.nSmartSortOutsideFrame > 0;
    bool allowChangeHoleStartPt = m_parameters.nSmartSortInsideFrame > 0;

    auto pFirstCrv = oneGraphLayerShapes.front();
    if (!pFirstCrv) {
        LOG_ERROR("sortByHierarchyLayerInner: null first curve");
        return;
    }
    int nLayer = pFirstCrv->getLayer();
    std::vector<CDraw*> sameLayerShapes;
    for (auto pShape : m_shapes)
    {
        if (pShape && pShape->getLayer() == nLayer)
        {
            sameLayerShapes.push_back(pShape);
        }
    }
    //double totalEmptyMoveLen1 = BusinessUtility::calcEmptyMoveLen(sameLayerShapes);

    int nHierarchyLayer = -1;
    if (DRAWTYPE_CURVE == pFirstCrv->getDrawType())
    {
        auto pCurve = dynamic_cast<Curve*>(pFirstCrv);
        if (!pCurve) {
            LOG_ERROR("sortByHierarchyLayerInner: failed to cast to Curve");
            return;
        }
        nHierarchyLayer = pCurve->iParentLevel + 1;
    }

    //std::vector<CDraw*> backup;
    //bool isOutContour = (nHierarchyLayer % 2 == 0);
    //if ((isOutContour && allowChangeOutContourStartPt) ||
    //    (!isOutContour && allowChangeHoleStartPt))
    //{
    //    for (auto pCrv : oneGraphLayerShapes)
    //    {
    //        backup.push_back(pCrv->Clone());
    //    }
    //}

    bool bFullMatrix = GeoUtility::isFullMatrix(oneGraphLayerShapes);

    int nShape = static_cast<int>(oneGraphLayerShapes.size());
    m_outStrategy = makeStrategy<CDraw*>(sortMethod, m_parameters, nShape, bFullMatrix);
    if (!m_outStrategy)
    {
        LOG_ERROR("sortByHierarchyLayerInner: failed to create outer sort strategy");
        return;
    }

    SORT_METHOD inSortMethod = intToSortMethod(m_parameters.nPieceInsideSortType);
    if (SORT_NONE == inSortMethod)
    {
        inSortMethod = sortMethod;
    }
    m_inStrategy = makeStrategy<CDraw*>(inSortMethod, m_parameters, nShape, bFullMatrix);
    if (!m_inStrategy) {
        LOG_WARNING("sortByHierarchyLayerInner: failed to create inner sort strategy");
    }

    // don't adjust start if not in smart mode
    if (SORT_SMART != inSortMethod)
    {
        m_parameters.nSmartSortOutsideFrame = -1;
        m_parameters.nSmartSortInsideFrame = -1;
    }

    setParamForLattice(oneGraphLayerShapes);

    // special case: full matrix
    if (sortByMatrix(oneGraphLayerShapes, nHierarchyLayer, bFullMatrix))
    {
        if (m_parameters.nSmartSortOutsideFrame >= 0 && m_parameters.nSmartSortInsideFrame >= 0)
        {
            adjustStartOnly(m_sortedCurves, allowChangeOutContourStartPt, allowChangeHoleStartPt);

            adjustStartByEmptyMove(m_sortedCurves, m_fatherMap);
            //double totalEmptyMoveLen2 = BusinessUtility::calcEmptyMoveLen(m_sortedCurves);
            adjustStartByEmptyMove(m_sortedCurves, m_fatherMap);
            //double totalEmptyMoveLen3 = BusinessUtility::calcEmptyMoveLen(m_sortedCurves);
        }

        g_sortProgress = 70;
        LOG_INFO("SortAlgoImpl::sortByHierarchyLayerInner: matrix sort completed");
        return;
    }

    g_sortProgress = 30;
    auto outSortMethod = m_outStrategy->getSortMethod();
    if (outSortMethod == SORT_NEAREST && !bFullMatrix)
    {
        auto lastPt = m_checkPt ? m_checkPt.value() : MxPoint(0, 0);
        visitByNearest(lastPt, hierarchyLayer, graphLayer);
    }
    else
    {
        visitByHierarchyLayer(oneGraphLayerShapes, graphLayer, hierarchyLayer);
    }

    if (SORT_LATTICE != outSortMethod)
    {
        adjustStartOnly(m_sortedCurves, allowChangeOutContourStartPt, allowChangeHoleStartPt);
    }

    adjustLastCurve();

    std::vector<Curve*> sortedSameLayerShapes;
    for (auto pShape : m_sortedCurves)
    {
        if (pShape->getLayer() == nLayer)
        {
            sortedSameLayerShapes.push_back(pShape);
        }
    }

#if DEBUG_SORT
    std::vector<std::int64_t> ids = getDrawIds(sortedSameLayerShapes);
#endif

    adjustStartByEmptyMove(sortedSameLayerShapes, m_fatherMap);
    [[maybe_unused]] double totalEmptyMoveLen2 = BusinessUtility::calcEmptyMoveLen(sortedSameLayerShapes);
    adjustStartByEmptyMove(sortedSameLayerShapes, m_fatherMap);
    [[maybe_unused]] double totalEmptyMoveLen3 = BusinessUtility::calcEmptyMoveLen(sortedSameLayerShapes);

    //if (totalEmptyMoveLen3 > totalEmptyMoveLen1)
    //{
    //    for (auto pCrv : oneGraphLayerShapes)
    //    {
    //        delete pCrv;
    //    }

    //    oneGraphLayerShapes = backup;
    //}
    //else
    //{
    //    for (auto pCrv : backup)
    //    {
    //        delete pCrv;
    //    }
    //}

    g_sortProgress = 60;
}

void SortAlgoImpl::sortInner(const std::vector<CDraw*>& shapeVec, SORT_METHOD outerSortMethod)
{
    // hole curve & inner pieces : use strategy as the out contour if the strategy of outer is not smart
    bool bSortInnerEnabled = (1 == m_parameters.nEnablePieceInsideSort);
    SORT_METHOD inSortMethod = bSortInnerEnabled
        ? innerSortTypeToMethod(m_parameters.nPieceInsideSortType)
        : outerSortMethod;

    m_inStrategy = makeStrategy<CDraw*>(inSortMethod, m_parameters, static_cast<int>(m_shapes.size()));

    for (auto shape : shapeVec)
    {
        auto pPiece = dynamic_cast<CPiece*>(shape);
        if (!pPiece)
        {
            continue;
        }

        int nContour = pPiece->m_CurveList.size();
        if (nContour <= 1)
        {
            continue;
        }
        //if (nContour == 2)
        //{
        //	Curve* pCurve = dynamic_cast<Curve*>(pPiece->m_CurveList[1]);
        //	if (pCurve)
        //	{
        //		if (pCurve->m_PieceList.empty())
        //		{
        //			continue;
        //		}
        //	}
        //}

        auto qVec = pPiece->m_CurveList.toVector();
        auto curves = qVec.toStdVector();

        auto firstCurve = curves[0];
        std::vector<CDraw*> innerCurve{ curves.begin() + 1, curves.end() };
        std::vector<CDraw*> sortedInnerVec = m_inStrategy->sort(innerCurve);

        pPiece->m_CurveList.clear();
        pPiece->m_CurveList.push_back(firstCurve);

        for (auto curve : sortedInnerVec)
        {
            pPiece->m_CurveList.push_back(curve);
        }
    }
}

void sortThread()
{
    SORT_METHOD sortMethodEnum = stringToSortMethod(g_sortMethod);

    auto qVec = g_shapeList.toVector();
    auto shapes = qVec.toStdVector();

    std::vector<CDraw*> nonZeroLayerShapes;
    std::vector<CDraw*> zeroLayerShapes;

    nonZeroLayerShapes.reserve(shapes.size());
    zeroLayerShapes.reserve(shapes.size());

    std::partition_copy(shapes.begin(), shapes.end(),
        std::back_inserter(nonZeroLayerShapes),
        std::back_inserter(zeroLayerShapes),
        [](const CDraw* draw) { return draw->getLayer() != 0; });

    SortAlgo sortAlgo(nonZeroLayerShapes);
    sortAlgo.setParameters(g_parameters);
    auto sorted = sortAlgo.sort(sortMethodEnum);

    std::vector<CDraw*> results = zeroLayerShapes;
    results.insert(results.end(), sorted.begin(), sorted.end());

    //unsigned int s = static_cast<unsigned int>(results.size());
    //if (s > 0 && s == shapes.size())
    {
        std::vector<std::int64_t> ids = getDrawIds(results);

        QVector<CDraw*> newQVec = QVector<CDraw*>::fromStdVector(results);
        g_shapeList = QList<CDraw*>::fromVector(newQVec);

        //return true;
    }
    //else
    {
        //return false;
    }
    g_sortProgress = 101;
}

bool sort(QList<CDraw*>& shapeList, const ParametersOfSort& parameters, const std::string& sortMethod)
{
    g_sortProgress = 0;
    g_shapeList = shapeList;
    g_parameters = parameters;
    g_sortMethod = sortMethod;
    std::thread trd(sortThread);
    trd.detach();
    return true;
}

bool DATA_ALGORITHM_EXPORT sort(std::vector<CDraw*>& shapeList, const ParametersOfSort& parameters, const std::string& sortMethod)
{
    g_sortProgress = 0;

    QVector<CDraw*> qvec;
    qvec.fromStdVector(shapeList);
    g_shapeList.fromVector(qvec);

    g_parameters = parameters;
    g_sortMethod = sortMethod;
    std::thread trd(sortThread);
    trd.detach();
    return true;
}

uint64_t sortProgress()
{
    return g_sortProgress;
}

QList<CDraw*> getShapeList()
{
    return g_shapeList;
}

SortAlgo::SortAlgo(const std::vector<CDraw*>& shapes)
{
    pImpl = std::make_shared<SortAlgoImpl>(shapes);
}

void SortAlgo::setParameters(const ParametersOfSort& param)
{
    pImpl->setParameters(param);
}

ParametersOfSort SortAlgo::getParameters() const
{
    return pImpl->getParameters();
}

std::vector<CDraw*> SortAlgo::sort(SORT_METHOD sortMethod)
{
    return pImpl->sort(sortMethod);
}
