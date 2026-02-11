#include "CoEdgeAlgo.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_set>
#include <vector>

#include <qlist.h>
#include <qlogging.h>
#include <qpoint.h>
#include <qvector.h>

#include "BusinessUtility.h"
#include "enhanced_logging.h"
#include "DataBasic/CCurve.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CLineEx.h"
#include "DataBasic/ElementArc.h"
#include "DataBasic/ElementPolyline.h"
#include <DataBasic/CDraw.h>
#include <DataBasic/CRectEx.h>
#include <GeoUtility.h>
#include "enhanced_logging.h"

using namespace std;

#define COEDGE_DEBUG 1
#define COEDGE_ASSERT assert
#define N_NODE 32

static int gIndex = 0;

struct compareMxPoint
{
    bool operator()(const MxPoint& left, const MxPoint& right) const
    {
        int x1 = left.x();
        int y1 = left.y();
        int x2 = right.x();
        int y2 = right.y();
        return x1 < x2 || y1 < y2;

        if (x1 == x2 && y1 == y2)
        {
            return false;
        }

        if (x1 < x2)
        {
            return true;
        }

        if (y1 < y2)
        {
            return true;
        }
    }
};

bool lessXOfMxPoint(const MxPoint& p1, const MxPoint& p2)
{
    return p1.x() < p2.x();
}

bool lessYOfMxPoint(const MxPoint& p1, const MxPoint& p2)
{
    return p1.y() < p2.y();
}

std::optional<MxPoint> calcLeftOrRightMostExtPt(int overCutLen, MxPoint p1, MxPoint p2, int minY, int maxY)
{
    if (overCutLen <= 0) {
        LOG_WARNING("overCutLen is <= 0");
        return std::nullopt;
    }

    MxPoint dir;
    dir.setX(p1.x() - p2.x());
    dir.setY(p1.y() - p2.y());

    auto extendedPt = GeoUtility::extendPt(p1, dir, overCutLen);

    if (extendedPt.y() < maxY && extendedPt.y() > minY)
    {
        return extendedPt;
    }

    LOG_WARNING("Extended point out of Y range");
    return std::nullopt;
};

std::optional<MxPoint> calcBotOrTopMostExtPt(int overCutLen, MxPoint p1, MxPoint p2, int minX, int maxX)
{
    if (overCutLen <= 0) {
        LOG_WARNING("overCutLen is <= 0");
        return std::nullopt;
    }

    MxPoint dir;
    dir.setX(p1.x() - p2.x());
    dir.setY(p1.y() - p2.y());

    auto extendedPt = GeoUtility::extendPt(p1, dir, overCutLen);

    if (extendedPt.x() < maxX && extendedPt.x() > minX)
    {
        return extendedPt;
    }

    LOG_WARNING("Extended point out of X range");
    return std::nullopt;
}

std::optional<std::pair<MxPoint, MxPoint>> findLeftOrRightMostPtPair(const std::vector<MxPoint>& pts, int x)
{
    if (pts.empty()) {
        LOG_WARNING("findLeftOrRightMostPtPair: pts is empty");
        return std::nullopt;
    }
    
    int tol = 3;

    size_t s = pts.size();

    if (s >= 2)
    {
        auto p1 = pts.at(s - 2);
        auto p2 = pts.at(s - 1);

        int x1 = p1.x();
        int x2 = p2.x();

        if (abs(x1 - x2) < tol && abs(x1 - x) < tol)
        {
            return std::make_pair(p1, p2);
        }
    }

    if (s >= 3)
    {
        auto p1 = pts.at(s - 3);
        auto p2 = pts.at(s - 2);

        int x1 = p1.x();
        int x2 = p2.x();

        if (abs(x1 - x2) < tol && abs(x1 - x) < tol)
        {
            return std::make_pair(p1, p2);
        }
    }

    return std::nullopt;
}

std::optional<std::pair<MxPoint, MxPoint>> findBotOrTopMostPtPair(const std::vector<MxPoint>& pts, int y)
{
    if (pts.empty()) {
        LOG_WARNING("findBotOrTopMostPtPair: pts is empty");
        return std::nullopt;
    }
    
    int tol = 3;

    int s = pts.size();

    if (s >= 2)
    {
        auto p1 = pts.at(s - 2);
        auto p2 = pts.at(s - 1);

        int y1 = p1.y();
        int y2 = p2.y();

        if (abs(y1 - y2) < tol && abs(y1 - y) < tol)
        {
            return std::make_pair(p1, p2);
        }
    }

    if (s >= 3)
    {
        auto p1 = pts.at(s - 3);
        auto p2 = pts.at(s - 2);

        int y1 = p1.y();
        int y2 = p2.y();

        if (abs(y1 - y2) < tol && abs(y1 - y) < tol)
        {
            return std::make_pair(p1, p2);
        }
    }

    return std::nullopt;
}

void insertOverCutPt(std::vector<MxPoint>& pts, MxPoint overCutPt)
{
    int s = pts.size();
    if (s < 3)
    {
        return;
    }

    auto p3 = pts[s - 1];
    auto p2 = pts[s - 2];
    auto p1 = pts[s - 3];

    int p3x = p3.x();
    int p3y = p3.y();
    int p2x = p2.x();
    int p2y = p2.y();
    int p1x = p1.x();
    int p1y = p1.y();

    int x = overCutPt.x();
    int y = overCutPt.y();

    int tol = 3;
    if ((abs(p3x - p2x) < tol && abs(p3x - x) < tol) ||
        (abs(p3y - p2y) < tol && abs(p3y - y) < tol))
    {
        pts.pop_back();

        pts.push_back(overCutPt);
        pts.push_back(p3);
    }
    else if ((abs(p1x - p2x) < tol && abs(p1x - x) < tol) ||
        (abs(p1y - p2y) < tol && abs(p1y - y) < tol))
    {
        pts.pop_back();
        pts.pop_back();

        pts.push_back(overCutPt);
        pts.push_back(p2);
        pts.push_back(p3);
    }
}

struct ShapePtrAndRect
{
    EleBasePtr pFirstPoly;
    CRectEx rect;
    int index = -1; // index in components vector
};

struct ChainWithIndex
{
    MxChain chain;
    CRectEx rect;
    int index = -1;
};

using IdxChains = std::vector<ChainWithIndex>;
using SrArray = std::vector<ShapePtrAndRect>;
using SrMatrix = std::vector<SrArray>;

struct MxPointSeg
{
    MxPoint ps;
    MxPoint pe;
};

using MxPointSegs = std::vector<MxPointSeg>;

enum ObliqueArraySeq
{
    OB_ARR_NONE,
    OB_ARR_LEFT_BOT_TO_RIGHT_TOP,
    OB_ARR_RIGHT_TOP_TO_LEFT_BOT,
    OB_ARR_RIGHT_BOT_TO_LEFT_TOP,
    OB_ARR_LEFT_TOP_TO_RIGHT_BOT,
    OB_ARR_END,
};

enum TECH_TYPE
{
    LIGHT_ON,
    LIGHT_OFF,
    EMPTY_MOVE
};

enum SegDir
{
    SEG_DIR_VERTICAL,
    SEG_DIR_HORIZONTAL,
    SEG_DIR_OBLIQUE,
};

// point sequence of rect walking
//   1___4
//   |   |
//  2|___|3
enum RectWalkSeq
{
    RECT_SEQ_NONE,

    RECT_SEQ_12,
    RECT_SEQ_21,

    RECT_SEQ_14,
    RECT_SEQ_41,

    RECT_SEQ_34,
    RECT_SEQ_43,

    RECT_SEQ_23,
    RECT_SEQ_32,

    RECT_SEQ_123,
    RECT_SEQ_321,

    RECT_SEQ_432,
    RECT_SEQ_234,

    RECT_SEQ_412,
    RECT_SEQ_214,

    RECT_SEQ_143,
    RECT_SEQ_341,

    RECT_SEQ_1234,
    RECT_SEQ_4321,

    RECT_SEQ_1432,
    RECT_SEQ_4123,

    RECT_SEQ_3412,
    RECT_SEQ_2143,

    RECT_SEQ_2341,
    RECT_SEQ_3214,

    RECT_SEQ_12341,
    RECT_SEQ_41234,

    RECT_SEQ_21432,
    RECT_SEQ_34123,

    RECT_SEQ_43214,
};

enum ParalllelSegRel
{
    REL_OTHER,
    REL_PARALLEL,
    REL_COLLLINEAR,
};

enum CoEdgeRel
{
    CO_EDGE_REL_SEPARATE,
    CO_EDGE_REL_IN,
    CO_EDGE_REL_CONTAIN,
    CO_EDGE_REL_OVERLAP,
    CO_EDGE_REL_PARTIAL_OVERLAP,
};

struct CoEdgeRect;

struct CoEdge
{
    MxPoint ps;
    MxPoint pe;
    CoEdgeRect* pShape1 = nullptr;
    CoEdgeRect* pShape2 = nullptr;
    bool walked = false;
};

struct RefCoEdge
{
    CoEdge* pEdge;
    bool reversed;
};

struct CoEdgeRect
{
    std::vector<RefCoEdge> edges;
    CRectEx rect;
};

struct CoEdgeComponent
{
    CoEdgeRect coEdgeRect;
    MxChains chains;
};

using CoEdgeComponents = std::vector<CoEdgeComponent>;

// component edge
struct CompEdge
{
    CompEdge()
    {
        index = gIndex;
        gIndex++;
    };

    ~CompEdge()
    {
        pEdge = nullptr;
    }

    CLineEx* pEdge = nullptr;
    CRectEx box{ 0, 0, 0, 0 };

#if COEDGE_DEBUG
    int index = 0;
#endif

    bool bReversed = false;
    bool bCoEdge = false;
    bool bWalked = false;
    bool bCut = false;
};

bool isNotNull(CompEdge* pCompEdge)
{
    if (!pCompEdge)
    {
        LOG_WARNING("isNotNull: pCompEdge is null");
        return false;
    }
    
    if (!pCompEdge->pEdge)
    {
        LOG_WARNING("isNotNull: pCompEdge->pEdge is null");
        return false;
    }

    return true;
}

CRectEx calcRect(SrMatrix& srMatrix)
{
    CRectEx rect;
    CRectEx tmpRect;

    if (srMatrix.empty() || srMatrix[0].empty())
    {
        return rect;
    }

    rect = srMatrix[0][0].rect;

    for (auto& srArr : srMatrix)
    {
        for (auto& sr : srArr)
        {
            rect = rect.UnionRect(sr.rect, rect);
        }
    }

    return rect;
}

using ComponentChain = std::vector<CompEdge*>;
using ComponentContour = std::vector<CompEdge*>;
using ComponentLoops = std::vector<std::vector<CompEdge*>>;
using ComponentVec = std::vector<std::vector<std::vector<CompEdge*>>>;

static void countEdges(MxEdges& edgesOfPath, int& move, int& lightOff, int& lightOnUnExploded, int& lightOnExploded)
{
    for (auto edge : edgesOfPath)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(edge);

        if (edge->m_cEmptyMove)
        {
            move++;
        }
        else if (edge->m_cLaserOpen == 0)
        {
            lightOff++;
        }
        else if (edge->m_cLaserOpen == 1)
        {
            lightOnUnExploded++;

            if (pPolyline)
            {
                int s = pPolyline->GetPtListCount();
                lightOnExploded += s - 1;
            }
            else
            {
                lightOnExploded++;
            }
        }
    }
}

static void global_printSnakeResults(CE_StartPostion pos, CE_PATH_TYPE type, int row, MxEdges& edgesOfPath)
{
    int move = 0;
    int lightOff = 0;
    int lightOnUnExploded = 0;
    int lightOnExploded = 0;

    countEdges(edgesOfPath, move, lightOff, lightOnUnExploded, lightOnExploded);

    //int nInnerChain = 0;
    //for (auto& comp : m_components)
    //{
    //	int s = (int)comp.size();
    //	if (s > 1)
    //	{
    //		nInnerChain += s - 1;
    //	}
    //}

#if 0
    if (0)
    {
        //std::cout << "chain size:" << m_chains.size() << std::endl;

        //std::cout << "component size:" << m_components.size() << std::endl;
        //std::cout << "inner chain size:" << nInnerChain << std::endl;
        std::cout << "path edge (polyline unexploded) size:" << edgesOfPath.size() << std::endl;
        //std::cout << "path edge (polyline exploded) size:" << nAllEdgeExploded << std::endl;

        std::cout << "empty move edge size:" << move << std::endl;
        std::cout << "light off edge size:" << lightOff << std::endl;
        std::cout << "light on edge size:" << lightOn << std::endl;
        std::cout << "light on (exploded) edge size:" << lightOnExploded << std::endl;
    }
    else
#endif
    {
        qDebug() << "-----------walk in snake start ---------------";
        qDebug() << "row: " << row << "finished. Status:";

        qDebug() << "";

        //qDebug() << "chain size: " << m_chains.size();
        //qDebug() << "component size:" << m_components.size();
        //qDebug() << "inner chain size:" << nInnerChain;
        qDebug() << "all edge (polyline unexploded) size:" << edgesOfPath.size();
        qDebug() << "all edge (polyline exploded) size:" << move + lightOff + lightOnExploded;

        qDebug() << "";
        qDebug() << "empty move edge size:" << move;
        qDebug() << "light off edge size:" << lightOff;
        qDebug() << "light on (unExploded) edge size:" << lightOnUnExploded;
        qDebug() << "light on (exploded)   edge size:" << lightOnExploded;

        qDebug() << "";
        qDebug() << "************walk in snake end*****************";
    }
}

// step: 0: before start, 1: inner, 2: horizontal, 3 : vertical, 4 : outer
static void global_printOrthResults(CE_StartPostion pos, CE_PATH_TYPE type, MxEdges& edgesOfPath, int status)
{
    int move = 0;
    int lightOff = 0;
    int lightOnUnExploded = 0;
    int lightOnExploded = 0;

    countEdges(edgesOfPath, move, lightOff, lightOnUnExploded, lightOnExploded);

    qDebug() << "-----------walk in orth start ---------------";
    if (status == 0)
    {
        qDebug() << "before start. Status:";
    }
    else if (status == 1)
    {
        qDebug() << "inner edges finished. Status:";
    }
    else if (status == 2)
    {
        qDebug() << "horizontal edges finished. Status:";
    }
    else if (status == 3)
    {
        qDebug() << "vertical edges finished. Status:";
    }
    else if (status == 4)
    {
        qDebug() << "outer edges finished. Status:";
    }

    qDebug() << "";

    qDebug() << "all edge (polyline unexploded) size:" << edgesOfPath.size();
    qDebug() << "all edge (polyline exploded) size:" << move + lightOff + lightOnExploded;

    qDebug() << "";
    qDebug() << "empty move edge size:" << move;
    qDebug() << "light off edge size:" << lightOff;
    qDebug() << "light on (unExploded) edge size:" << lightOnUnExploded;
    qDebug() << "light on (exploded)   edge size:" << lightOnExploded;

    qDebug() << "";
    qDebug() << "************walk in orth end*****************";
}

void printCompEdge(CompEdge* pCompEdge)
{
#if 0
    if (!pCompEdge || !pCompEdge->pEdge)
    {
        return;
    }

    auto p1 = pCompEdge->pEdge->GetQpt1();
    auto p2 = pCompEdge->pEdge->GetQpt2();

    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();

    qDebug() << "comp edge x1: " << x1 << ", y1:" << y1
        << ", x2:" << x2 << ", y2:" << y2
        << ", coedge:" << pCompEdge->bCoEdge
        << ", walked:" << pCompEdge->bWalked
#if COEDGE_DEBUG
        << ", index:" << pCompEdge->index
        ;
#endif
#endif
}

namespace std
{
    template <>
    struct hash<CompEdge*>
    {
        size_t operator()(const CompEdge* pCompEdge) const
        {
            if (!pCompEdge || !pCompEdge->pEdge)
            {
                return {};
            }

            std::string key = "";
#if 0
            int psX = pCompEdge->pEdge->pt1.X_um();
            int psY = pCompEdge->pEdge->pt1.Y_um();
            int peX = pCompEdge->pEdge->pt2.X_um();
            int peY = pCompEdge->pEdge->pt2.Y_um();

            std::string psXStr = std::to_string(psX);
            std::string psYStr = std::to_string(psY);
            std::string peXStr = std::to_string(peX);
            std::string peYStr = std::to_string(peY);

            if (psX != peX)
            {
                if (psX < peX)
                {
                    key = psX + psY + peX + peY;
                }
                else if (psX > peX)
                {
                    key = peX + peY + psX + psY;
                }
            }
            else if (psY != peY)
            {
                if (psY < peY)
                {
                    key = psX + psY + peX + peY;
                }
                else if (psY > peY)
                {
                    key = peX + peY + psX + psY;
                }
            }
            else
            {
                return {};
            }

            int iReversed = pCompEdge->bReversed ? 1 : 0;
            std::string reverseFlagStr = std::to_string(iReversed);
            key += reverseFlagStr;
#endif

            return std::hash<std::string>()(key);
        }
    };
} // end of namespace std

struct CompEdgeEqual
{
    bool operator()(CompEdge* pEdge1, CompEdge* pEdge2) const
    {
        if (!pEdge1 || !pEdge2 || !pEdge1->pEdge || !pEdge2->pEdge || pEdge1->bReversed != pEdge1->bReversed)
        {
            return false;
        }

#if  0
        MxPoint ps1 = pEdge1->pEdge->GetQpt1();
        MxPoint pe1 = pEdge1->pEdge->GetQpt2();
        MxPoint ps2 = pEdge2->pEdge->GetQpt1();
        MxPoint pe2 = pEdge2->pEdge->GetQpt2();

        bool bPs1SameToPs2 = GeoUtility::samePoint(ps1, ps2);
        bool bPe1SameToPe2 = GeoUtility::samePoint(pe1, pe2);
        if (bPs1SameToPs2 && bPe1SameToPe2)
        {
            return true;
        }

        bool bPs1SameToPe2 = GeoUtility::samePoint(ps1, pe2);
        bool bPe1SameToPs2 = GeoUtility::samePoint(pe1, ps2);
        if (bPs1SameToPe2 && bPe1SameToPs2)
        {
            return true;
        }
#endif

        return false;
    }
};

static RectWalkSeq getCSnakeWalkSeq(int row, int col, int rowSize, int colSize)
{
    // 0. first row, first col
    if (row == 0 && col == 0)
    {
        return RECT_SEQ_123;
    }

    bool atFirstRow = (row == 0);
    bool atLastRow = (row == rowSize - 1);

    // 1. first row
    if (atFirstRow && col < colSize - 1)
    {
        return RECT_SEQ_321;
    }

    bool atLeft = (col == 0);
    bool atRight = (col == colSize - 1);

    if (atFirstRow && atRight)
    {
        return RECT_SEQ_4321;
    }

    bool fromRightToLeft = (row % 2 == 1);
    //bool fromLeftToRight = !fromRightToLeft;

    // 2.1 middle row - right to left
    if (!atFirstRow && !atLastRow && fromRightToLeft)
    {
        if (atRight)
        {
            return RECT_SEQ_432;
        }

        // in the middle
        if (!atLeft && !atRight)
        {
            return RECT_SEQ_234;
        }

        if (atLeft)
        {
            return RECT_SEQ_1234;
        }
    }

    // 2.2 middle row - left to right
    if (!atFirstRow && !atLastRow && !fromRightToLeft)
    {
        if (atLeft)
        {
            return RECT_SEQ_123;
        }

        if (!atLeft && !atRight)
        {
            return RECT_SEQ_321;
        }

        if (atRight)
        {
            return RECT_SEQ_4321;
        }
    }

    // 3.1 last row - right to left
    if (atLastRow)
    {
        if (fromRightToLeft)
        {
            if (!atLeft)
            {
                return RECT_SEQ_1432;
            }
            return RECT_SEQ_12341;
        }
        // 3.2 last row - left to right
        if (!atRight)
        {
            return RECT_SEQ_4123;
        }
        return RECT_SEQ_41234;
    }

    return RECT_SEQ_NONE;
}

static bool isFromRightToLeft(CE_StartPostion pos, int row)
{
    bool bFromRightToLeft = false;
    if ((pos == CE_RIGHT_BOT || pos == CE_RIGHT_TOP) && (row % 2 == 0))
    {
        bFromRightToLeft = true;
    }
    else if ((pos == CE_LEFT_BOT || pos == CE_LEFT_TOP) && (row % 2 == 1))
    {
        bFromRightToLeft = true;
    }

    return bFromRightToLeft;
}

static RectWalkSeq getIndividualSnakeWalkSeq(CE_StartPostion pos, bool bReversed, int row, int col, int rowSize,
    int colSize)
{
    // 0. first row, first col
    if (row == 0 && col == 0)
    {
        if (pos == CE_LEFT_BOT)
        {
            return RECT_SEQ_21432;
        }
        if (pos == CE_RIGHT_BOT)
        {
            return RECT_SEQ_34123;
        }
        if (pos == CE_LEFT_TOP)
        {
            return RECT_SEQ_12341;
        }
        if (pos == CE_RIGHT_TOP)
        {
            return RECT_SEQ_43214;
        }
    }

    bool fromTopToBot = ((pos == CE_LEFT_TOP || pos == CE_RIGHT_TOP));
    bool fromBotToTop = !fromTopToBot;
    bool fromRightToLeft = isFromRightToLeft(pos, row);
    //bool fromLeftToRight = !fromRightToLeft;

    bool atFirstRow = (row == 0);
    //bool atLastRow = (row == rowSize - 1);
    bool atFirst = (col == 0);
    bool atLast = (col == colSize - 1);

    if (bReversed && (atFirst || atLast))
    {
        atFirst = !atFirst;
        atLast = !atLast;
    }

    // 1. first row
    if (atFirstRow)
    {
        if (fromBotToTop)
        {
            if (fromRightToLeft)
            {
                if (atFirst)
                {
                    return RECT_SEQ_34123;
                }
                return RECT_SEQ_4123;
            }
            // left to right
            if (atFirst)
            {
                return RECT_SEQ_21432;
            }
            return RECT_SEQ_1432;
        }
        // top to bot
        if (fromRightToLeft)
        {
            if (atFirst)
            {
                return RECT_SEQ_43214;
            }
            return RECT_SEQ_3214;
        }
        // left to right
        if (atFirst)
        {
            return RECT_SEQ_12341;
        }
        return RECT_SEQ_2341;
    }

    // 2. middle row && 3. last row
    //if (!atFirstRow && !atLastRow)
    {
        if (fromBotToTop)
        {
            if (fromRightToLeft)
            {
                if (atFirst)
                {
                    return RECT_SEQ_3412;
                }
                return RECT_SEQ_412;
            }
            // left to right
            if (atFirst)
            {
                return RECT_SEQ_2143;
            }
            return RECT_SEQ_143;
        }

        // top to bot
        if (fromRightToLeft)
        {
            if (atFirst)
            {
                return RECT_SEQ_4321;
            }
            return RECT_SEQ_321;
        }

        // left to right
        if (atFirst)
        {
            return RECT_SEQ_1234;
        }

        return RECT_SEQ_234;
    }

    //return RECT_SEQ_NONE;
}

// handle out contour last / first style
static RectWalkSeq getOutIndependantSnakeWalkSeq(CE_StartPostion pos, bool bReversed, int row, int col, int rowSize,
    int colSize, bool outFirst)
{
    bool fromRightToLeft = isFromRightToLeft(pos, row);
    bool fromLeftToRight = !fromRightToLeft;
    bool fromTopToBot = ((pos == CE_LEFT_TOP || pos == CE_RIGHT_TOP));
    //bool fromBotToTop = !fromTopToBot;

    bool atFirstRow = (row == 0);
    bool atLastRow = (row == rowSize - 1);
    bool atFirst = (col == 0);
    bool atLast = (col == colSize - 1);
    if (bReversed && (atFirst || atLast))
    {
        atFirst = !atFirst;
        atLast = !atLast;
    }

    // 1. first row
    if (atFirstRow)
    {
        if (fromTopToBot)
        {
            if (fromLeftToRight)
            {
                if (atLast)
                {
                    return RECT_SEQ_23;
                }
                return RECT_SEQ_234;
            }
            if (atLast)
            {
                return RECT_SEQ_32;
            }
            return RECT_SEQ_321;
        }
        // from bot to top
        if (fromLeftToRight)
        {
            if (atLast)
            {
                return RECT_SEQ_14;
            }
            return RECT_SEQ_143;
        }
        if (atLast)
        {
            return RECT_SEQ_41;
        }
        return RECT_SEQ_412;
    }

    // 2. middle row
    if (!atFirstRow && !atLastRow)
    {
        if (fromTopToBot)
        {
            if (fromRightToLeft)
            {
                if (outFirst && !atLast)
                {
                    return RECT_SEQ_321;
                }
                if (atFirst)
                {
                    return RECT_SEQ_123;
                }

                if (!atFirst && !atLast)
                {
                    return RECT_SEQ_321;
                }

                if (atLast)
                {
                    return RECT_SEQ_32;
                }
            }
            else
            {
                if (outFirst && !atLast)
                {
                    return RECT_SEQ_234;
                }
                if (atFirst)
                {
                    return RECT_SEQ_432;
                }

                if (!atFirst && !atLast)
                {
                    return RECT_SEQ_234;
                }

                if (atLast)
                {
                    return RECT_SEQ_23;
                }
            }
        }
        // from bot to top
        else
        {
            if (fromRightToLeft)
            {
                if (outFirst && !atLast)
                {
                    return RECT_SEQ_412;
                }
                if (atFirst)
                {
                    return RECT_SEQ_214;
                }

                if (!atFirst && !atLast)
                {
                    return RECT_SEQ_412;
                }

                if (atLast)
                {
                    return RECT_SEQ_41;
                }
            }
            // from left to right
            else
            {
                if (outFirst && !atLast)
                {
                    return RECT_SEQ_143;
                }
                if (atFirst)
                {
                    return RECT_SEQ_341;
                }

                if (!atFirst && !atLast)
                {
                    return RECT_SEQ_143;
                }

                if (atLast)
                {
                    return RECT_SEQ_14;
                }
            }
        }
    }

    if (atLastRow)
    {
        if (fromTopToBot)
        {
            if (fromRightToLeft)
            {
                if (!atLast)
                {
                    return RECT_SEQ_12;
                }
            }
            else
            {
                if (!atLast)
                {
                    return RECT_SEQ_43;
                }
            }
        }
        // from bot to top
        else
        {
            if (fromRightToLeft)
            {
                if (!atLast)
                {
                    return RECT_SEQ_21;
                }
            }
            else
            {
                if (!atLast)
                {
                    return RECT_SEQ_34;
                }
            }
        }
    }

    return RECT_SEQ_NONE;
}

static void atObliqueArrEnd(CE_StartPostion pos, int row, int col, int rowSize, int colSize,
    bool& atFirstRow, bool& atFirstCol, bool& atLastRow, bool& atLastCol,
    bool& atObliqueRowFirst, bool& atObliqueRowLast)
{
    int obliqueRowIndex = row + col;
    bool oddRow = obliqueRowIndex % 2;

    atFirstRow = (row == 0);
    atFirstCol = (col == 0);
    atLastRow = (row == (rowSize - 1));
    atLastCol = (col == (colSize - 1));

    // 相对于该角落位置的局部坐标系的：右下角，左上角
    // based on local coordinate system
    bool atRightBot = atFirstRow || atLastCol;
    bool atLeftTop = atFirstCol || atLastRow;

    if (pos == CE_LEFT_BOT)
    {
        if (oddRow)
        {
            if (atRightBot)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
        else
        {
            if (atRightBot)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
        }
    }

    if (pos == CE_RIGHT_BOT)
    {
        if (oddRow)
        {
            if (atRightBot)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
        else
        {
            if (atRightBot)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
        }
    }

    if (pos == CE_LEFT_TOP)
    {
        if (oddRow)
        {
            if (atRightBot)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
        else
        {
            if (atLeftTop)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atRightBot)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
    }

    if (pos == CE_RIGHT_TOP)
    {
        if (oddRow)
        {
            if (atRightBot)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atLeftTop)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
        else
        {
            if (atLeftTop)
            {
                atObliqueRowFirst = true;
                atObliqueRowLast = false;
            }
            else if (atRightBot)
            {
                atObliqueRowFirst = false;
                atObliqueRowLast = true;
            }
        }
    }
}

static RectWalkSeq getIndividualLadderWalkSeq(CE_StartPostion pos, int row, int col, int rowSize, int colSize,
    bool& atObliqueRowFirst, bool& atObliqueRowLast)
{
    int obliqueRowIndex = row + col;
    bool oddRow = obliqueRowIndex % 2;

    //bool fromRightBotToLeftTop = false;
    //bool fromLeftTopToRightBot = false;

    //bool fromRightTopToLeftBot = false;
    //bool fromLeftBotToRightTop = false;

    bool atFirstGrid = (obliqueRowIndex == 0);
    bool atLastGrid = (obliqueRowIndex == rowSize + colSize - 2);

    bool atFirstRow;
    bool atFirstCol;
    bool atLastRow;
    bool atLastCol;
    atObliqueArrEnd(pos, row, col, rowSize, colSize, atFirstRow, atFirstCol, atLastRow, atLastCol, atObliqueRowFirst,
        atObliqueRowLast);

    if (pos == CE_LEFT_BOT)
    {
        if (atFirstGrid)
        {
            return RECT_SEQ_21432;
        }

        if (atLastGrid)
        {
            if ((row + col) % 2 == 0)
            {
                return RECT_SEQ_143;
            }
            return RECT_SEQ_341;
        }

        // fromRightBotToLeftTop
        if (oddRow)
        {
            if (atObliqueRowFirst)
            {
                if (atFirstRow)
                {
                    return RECT_SEQ_2341;
                }
                if (atLastCol)
                {
                    return RECT_SEQ_341;
                }
            }

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    return RECT_SEQ_3412;
                }
                if (atLastRow)
                {
                    return RECT_SEQ_341;
                }
            }

            // in the middle
            return RECT_SEQ_341;
        }
        // fromLeftTopToRightBot / !oddRow
        if (atObliqueRowFirst)
        {
            if (atFirstCol)
            {
                return RECT_SEQ_2143;
            }
            if (atLastRow)
            {
                return RECT_SEQ_143;
            }
        }

        if (atObliqueRowLast)
        {
            if (atFirstRow)
            {
                return RECT_SEQ_1432;
            }
            if (atLastCol)
            {
                return RECT_SEQ_143;
            }
        }

        // in the middle
        return RECT_SEQ_143;
    }

    if (pos == CE_RIGHT_BOT)
    {
        if (atFirstGrid)
        {
            return RECT_SEQ_34123;
        }

        if (atLastGrid)
        {
            return RECT_SEQ_412;
        }

        // fromLeftBotToRightTop
        if (oddRow)
        {
            if (atObliqueRowFirst)
            {
                if (atFirstRow)
                {
                    return RECT_SEQ_3214;
                }
                if (atLastCol)
                {
                    return RECT_SEQ_214;
                }
            }

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    return RECT_SEQ_2143;
                }
                if (atLastRow)
                {
                    return RECT_SEQ_214;
                }
            }

            // in the middle
            return RECT_SEQ_214;
        }
        // fromRightTopToLeftBot / !oddRow
        if (atObliqueRowFirst)
        {
            if (atFirstCol)
            {
                return RECT_SEQ_3412;
            }
            if (atLastRow)
            {
                return RECT_SEQ_412;
            }
        }

        if (atObliqueRowLast)
        {
            if (atFirstRow)
            {
                return RECT_SEQ_4123;
            }
            if (atLastCol)
            {
                return RECT_SEQ_412;
            }
        }

        // in the middle
        return RECT_SEQ_412;
    }

    if (pos == CE_LEFT_TOP)
    {
        if (atFirstGrid)
        {
            return RECT_SEQ_12341;
        }

        if (atLastGrid)
        {
            return RECT_SEQ_234;
        }

        // fromRightTopToLeftBot
        if (oddRow)
        {
            if (atObliqueRowFirst)
            {
                if (atFirstRow)
                {
                    return RECT_SEQ_1432;
                }
                if (atLastCol)
                {
                    return RECT_SEQ_432;
                }
            }

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    return RECT_SEQ_4321;
                }
                if (atLastRow)
                {
                    return RECT_SEQ_432;
                }
            }

            // in the middle
            return RECT_SEQ_432;
        }
        // fromLeftBotToRightTop / !oddRow
        if (atObliqueRowFirst)
        {
            if (atFirstCol)
            {
                return RECT_SEQ_1234;
            }
            if (atLastRow)
            {
                return RECT_SEQ_234;
            }
        }

        if (atObliqueRowLast)
        {
            if (atFirstRow)
            {
                return RECT_SEQ_2341;
            }
            if (atLastCol)
            {
                return RECT_SEQ_234;
            }
        }

        // in the middle
        return RECT_SEQ_234;
    }

    if (pos == CE_RIGHT_TOP)
    {
        if (atFirstGrid)
        {
            return RECT_SEQ_43214;
        }

        if (atLastGrid)
        {
            return RECT_SEQ_321;
        }

        // fromLeftTopToRightBot
        if (oddRow)
        {
            if (atObliqueRowFirst)
            {
                if (atFirstRow)
                {
                    return RECT_SEQ_4123;
                }
                if (atLastCol)
                {
                    return RECT_SEQ_123;
                }
            }

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    return RECT_SEQ_1234;
                }
                if (atLastRow)
                {
                    return RECT_SEQ_123;
                }
            }

            // in the middle
            return RECT_SEQ_123;
        }
        // fromRightBotToLeftTop / !oddRow
        if (atObliqueRowFirst)
        {
            if (atFirstCol)
            {
                return RECT_SEQ_4321;
            }
            if (atLastRow)
            {
                return RECT_SEQ_321;
            }
        }

        if (atObliqueRowLast)
        {
            if (atFirstRow)
            {
                return RECT_SEQ_3214;
            }
            if (atLastCol)
            {
                return RECT_SEQ_321;
            }
        }

        // in the middle
        return RECT_SEQ_321;
    }

    return RECT_SEQ_NONE;
}

static void getNextGrid(CE_StartPostion pos, int row, int col, int rowSize, int colSize, int& nextRow, int& nextCol)
{
    int obliqueArrIdx = row + col;
    bool oddNum = (obliqueArrIdx % 2 == 1);

    bool atFirstRow;
    bool atFirstCol;
    bool atLastRow;
    bool atLastCol;
    bool atObliqueRowFirst = false;
    bool atObliqueRowLast = false;
    atObliqueArrEnd(pos, row, col, rowSize, colSize, atFirstRow, atFirstCol, atLastRow, atLastCol, atObliqueRowFirst,
        atObliqueRowLast);

    ObliqueArraySeq seq = OB_ARR_NONE;

    if (row < 0 && col < 0)
    {
        nextRow = 0;
        nextCol = 0;
        return;
    }

    bool bFirstGrid = (row == 0 && col == 0);
    if (bFirstGrid)
    {
        nextRow = row;
        nextCol = col + 1;
        return;
    }

    // 左下角起始，则单数行从右下往左上，双数行左上往右下
    if (CE_LEFT_BOT == pos)
    {
        if (oddNum)
        {
            seq = OB_ARR_RIGHT_BOT_TO_LEFT_TOP;

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
                else if (atLastRow)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
            }
            else
            {
                nextRow = row + 1;
                nextCol = col - 1;
            }
        }
        else
        {
            seq = OB_ARR_LEFT_TOP_TO_RIGHT_BOT;

            if (atObliqueRowLast)
            {
                if (atFirstRow && !atLastCol)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
                else if (atLastCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
            }
            else
            {
                nextRow = row - 1;
                nextCol = col + 1;
            }
        }
    }

    // 右下角起始，则单数行从左下往右上，双数行右上往左下
    if (CE_RIGHT_BOT == pos)
    {
        if (oddNum)
        {
            seq = OB_ARR_LEFT_BOT_TO_RIGHT_TOP;

            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
                else if (atLastRow)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
            }
            else
            {
                nextRow = row + 1;
                nextCol = col - 1;
            }
        }
        else
        {
            seq = OB_ARR_RIGHT_TOP_TO_LEFT_BOT;

            if (atObliqueRowLast)
            {
                if (atFirstRow && !atLastCol)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
                else if (atLastCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
            }
            else
            {
                nextRow = row - 1;
                nextCol = col + 1;
            }
        }
    }

    // 左上角起始，则单数行从右上往左下，双数行左下往右上
    if (CE_LEFT_TOP == pos)
    {
        if (oddNum)
        {
            seq = OB_ARR_RIGHT_TOP_TO_LEFT_BOT;
            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
                else if (atLastRow)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
            }
            else
            {
                nextRow = row + 1;
                nextCol = col - 1;
            }
        }
        else
        {
            seq = OB_ARR_LEFT_BOT_TO_RIGHT_TOP;
            if (atObliqueRowLast)
            {
                if (atFirstRow && !atLastCol)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
                else if (atLastCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
            }
            else
            {
                nextRow = row - 1;
                nextCol = col + 1;
            }
        }
    }

    // 右上角起始，则单数行从左上往右下，双数行右下往左上
    if (CE_RIGHT_TOP == pos)
    {
        if (oddNum)
        {
            seq = OB_ARR_LEFT_TOP_TO_RIGHT_BOT;
            if (atObliqueRowLast)
            {
                if (atFirstCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
                else if (atLastRow)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
            }
            else
            {
                nextRow = row + 1;
                nextCol = col - 1;
            }
        }
        else
        {
            seq = OB_ARR_RIGHT_BOT_TO_LEFT_TOP;
            if (atObliqueRowLast)
            {
                if (atFirstRow && !atLastCol)
                {
                    nextRow = row;
                    nextCol = col + 1;
                }
                else if (atLastCol)
                {
                    nextRow = row + 1;
                    nextCol = col;
                }
            }
            else
            {
                nextRow = row - 1;
                nextCol = col + 1;
            }
        }
    }

    if (nextCol < 0)
    {
        nextCol = 0;
    }

    if (nextRow < 0)
    {
        nextRow = 0;
    }

    if (atObliqueRowLast)
    {
        if (atFirstCol && atLastRow)
        {
            if (nextRow > rowSize - 1)
            {
                nextRow = row;
                nextCol = col + 1;
            }
            else if (nextCol > colSize - 1)
            {
                nextRow = row + 1;
                nextCol = col;
            }
        }
    }

    if (nextCol > colSize - 1)
    {
        nextCol = colSize - 1;
    }

    if (nextRow > rowSize - 1)
    {
        nextRow = rowSize - 1;
    }
}

static RectWalkSeq getSnakeWalkSeq(CE_StartPostion pos, CE_PATH_TYPE type, bool bReversed, int row, int col,
    int rowSize, int colSize)
{
    if (type == CE_STYLE_C_SNAKE)
    {
        return getCSnakeWalkSeq(row, col, rowSize, colSize);
    }
    if (type == CE_STYLE_INDIVIDUAL_SNAKE)
    {
        return getIndividualSnakeWalkSeq(pos, bReversed, row, col, rowSize, colSize);
    }
    if (type == CE_STYLE_OUT_FIRST)
    {
        return getOutIndependantSnakeWalkSeq(pos, bReversed, row, col, rowSize, colSize, true);
    }
    if (type == CE_STYLE_OUT_LAST)
    {
        return getOutIndependantSnakeWalkSeq(pos, bReversed, row, col, rowSize, colSize, false);
    }
    if (type == CE_STYLE_INDIVIDUAL_LADDER)
    {
    }

    return RECT_SEQ_NONE;
}

// 注意 :（根据bochu的行为）非完整矩阵（即每行零件数目都相同，每列数目都相同，且对齐摆放）,则只能走C字形轨迹
// note : unfull matrix could only walk in c snake style
template <typename T>
class WalkStrategy
{
public:
    virtual ~WalkStrategy() = default;
    virtual void walk(T&) = 0;

    virtual void setStartPos(CE_StartPostion pos) = 0;
    virtual CE_StartPostion getStartPos() = 0;

    virtual void setPathType(CE_PATH_TYPE type) = 0;
    virtual CE_PATH_TYPE getPathType() = 0;

    virtual void setOverCut(bool bOverCut) = 0;
    virtual bool getOverCut() = 0;

    virtual void setOverCutLen(int overCutLen) = 0;
    virtual int getOverCutLen() = 0;

    virtual MxEdges getPath() = 0;
    virtual std::vector<TECH_TYPE> getTechs() = 0;
};

template <typename T>
class WalkStrategyImpl : public WalkStrategy<T>
{
public:
    void walk(T&) override { clearPath(); };

    void clearPath()
    {
        m_pathVec.clear();
        m_techVec.clear();
    };

    void setStartPos(CE_StartPostion pos) override { m_pos = pos; };
    CE_StartPostion getStartPos() override { return m_pos; };

    void setPathType(CE_PATH_TYPE type) override { m_type = type; };
    CE_PATH_TYPE getPathType() override { return m_type; };

    void setOverCut(bool bOverCut) override { m_bOverCut = bOverCut; };
    bool getOverCut() override { return m_bOverCut; };

    void setOverCutLen(int overCutLen) override { m_overCutLen = overCutLen; };
    int getOverCutLen() override { return m_overCutLen; };

    MxEdges getPath() override
    {
        return m_pathVec;
    };

    std::vector<TECH_TYPE> getTechs() override { return m_techVec; };

    MxPoint getLastPt()
    {
        MxPoint lastPt(0, 0);

        if (m_pathVec.empty())
        {
            return lastPt;
        }

        EleBasePtr pLastEdge = m_pathVec.back();
        lastPt = GeoUtility::getEdgeLastPt(pLastEdge);

        return lastPt;
    }

    void addToPath(MxPoint& p1, MxPoint& p2, TECH_TYPE tech = LIGHT_ON, int nLayer = 6)
    {
        auto pNewPoly = new ElementPolyline();

        auto strColor = CDraw::GetCadColor(nLayer).name();
        pNewPoly->setLayer((unsigned char)nLayer);
        pNewPoly->SetDrawPen(strColor, (short)nLayer);

        pNewPoly->AddPoint(p1);
        pNewPoly->AddPoint(p2);
        addToPath(pNewPoly, tech);
    }

    void addToPath(MxPoints& pts, TECH_TYPE tech = LIGHT_ON, int nLayer = 6)
    {
        auto pNewPoly = new ElementPolyline();

        auto strColor = CDraw::GetCadColor(nLayer).name();
        pNewPoly->setLayer((unsigned char)nLayer);
        pNewPoly->SetDrawPen(strColor, (short)nLayer);

        for (auto& pt : pts)
        {
            pNewPoly->AddPoint(pt);
        }

        addToPath(pNewPoly, tech, false);
    }

    void addToPath(EleBasePtr pElement, TECH_TYPE tech = LIGHT_ON, bool needClone = false)
    {
        if (EMPTY_MOVE == tech)
        {
            // don't need any more
            return;
        }

        auto pNewElement = needClone ? pElement->Clone() : pElement;

        if (tech == LIGHT_ON)
        {
            pNewElement->m_cLaserOpen = 1;

            auto pPolyline = dynamic_cast<ElementPolyline*>(pNewElement);
            if (pPolyline)
            {
                int nPt = pPolyline->GetPtListCount();

                m_nLightOnPoly++;
                m_nLightOnEdge += (nPt - 1);
            }
            else
            {
                m_nLightOnEdge++;
            }
        }
        else if (tech == LIGHT_OFF)
        {
            pNewElement->m_cLaserOpen = 0;
        }

        if (tech == EMPTY_MOVE)
        {
            pNewElement->m_cEmptyMove = 1;

            m_cEmptyMoveEdge++;
        }
        else
        {
            pNewElement->m_cEmptyMove = 0;
        }

        m_pathVec.push_back(pElement);
        m_techVec.push_back(tech);
    }

    bool walkInnerChains(MxChains& chains)
    {
        for (size_t i = 0; i < chains.size(); i++)
        {
            auto& chain = chains[i];

            MxChain copyedChain;
            for (auto e : chain)
            {
                copyedChain.push_back(e->Clone());
            }

            walkOneChain(copyedChain);
        }

        return true;
    }

    bool walkOneChain(MxChain& chain)
    {
        for (auto pEle : chain)
        {
            addToPath(pEle);
        }

        return true;
    }

    bool getRectCorners(CRectEx& rect, MxPoints& pts)
    {
        int xMin = rect.Xmin;
        int yMin = rect.Ymin;
        int xMax = rect.Xmax;
        int yMax = rect.Ymax;

        // int w = rect.Width();
        // int h = rect.Height();

        MxPoint leftTopPt{ xMin, yMax };
        MxPoint leftBotPt{ xMin, yMin };
        MxPoint rightBotPt{ xMax, yMin };
        MxPoint rightTopPt{ xMax, yMax };
        pts = { leftTopPt, leftBotPt, rightBotPt, rightTopPt };
        return true;
    }

    bool sortComponetsByCenter(MxComponents& components, SrMatrix& srMatrix)
    {
        std::vector<ShapePtrAndRect> srVec;

        for (size_t i = 0; i < components.size(); i++)
        {
            auto& component = components[i];
            if (component.empty() || component[0].empty())
            {
                continue;
            }

            int nEdge = component[0].size();
            auto pPolyline = dynamic_cast<ElementPolyline*>(component[0][0]);
            if (!pPolyline)
            {
                continue;
            }

            ShapePtrAndRect sr;
            sr.pFirstPoly = pPolyline;
            sr.index = (int)i;

            sr.rect = BusinessUtility::calcRect(component[0]);

            srVec.push_back(sr);
        }

        std::set<int> xSet;
        std::set<int> ySet;
        for (auto& sr : srVec)
        {
            auto pc = sr.rect.CenterPoint();
            xSet.insert(pc.x());
            ySet.insert(pc.y());
        }

        std::vector<int> xVec(xSet.begin(), xSet.end());
        std::vector<int> yVec(ySet.begin(), ySet.end());

        auto startPos = getStartPos();
        std::sort(xVec.begin(), xVec.end());
        std::sort(yVec.begin(), yVec.end());

        if (getPathType() != CE_STYLE_C_SNAKE)
        {
            // reverse x if start from right
            if (startPos == CE_RIGHT_TOP || startPos == CE_RIGHT_BOT)
            {
                reverse(xVec.begin(), xVec.end());
            }
            // reverse y if start from top
            if (startPos == CE_RIGHT_TOP || startPos == CE_LEFT_TOP)
            {
                reverse(yVec.begin(), yVec.end());
            }
        }

        int colSize = static_cast<int>(xVec.size());
        int rowSize = static_cast<int>(yVec.size());

        SrMatrix localSrMatrix(rowSize, vector<ShapePtrAndRect>(colSize));

        for (auto& sr : srVec)
        {
            auto pc = sr.rect.CenterPoint();
            int x = pc.x();
            int y = pc.y();

            int rowIndex = -1;
            int colIndex = -1;

            auto iter1 = find(yVec.begin(), yVec.end(), y);
            if (iter1 != yVec.end())
            {
                rowIndex = static_cast<int>(iter1 - yVec.begin());
            }

            auto iter2 = find(xVec.begin(), xVec.end(), x);
            if (iter2 != xVec.end())
            {
                colIndex = static_cast<int>(iter2 - xVec.begin());
            }

            if (rowIndex >= 0 && colIndex >= 0)
            {
                localSrMatrix[rowIndex][colIndex] = sr;
            }
        }

        srMatrix.clear();
        localSrMatrix.swap(srMatrix);
        return true;
    }

    bool getRectRect(ElementPolyline* pPolyline, CRectEx& rect)
    {
        rect = pPolyline->CalcRect();
        return true;
    }

    bool getChainFirstPt(MxChain& chain, MxPoint& pt)
    {
        if (chain.size() <= 0)
        {
            return false;
        }

        pt = GeoUtility::getEdgeFirstPt(chain[0]);

        return true;
    }

    bool getComponentFirstInnerPt(MxComponent& component, MxPoint& pt)
    {
        if (component.size() <= 1)
        {
            return false;
        }

        MxChain& chain = component[1];
        return getChainFirstPt(chain, pt);
    }

    void getXY(SrMatrix& srMatrix, std::set<int>& xSet, std::set<int>& ySet)
    {
        xSet.clear();
        ySet.clear();

        for (auto& srArray : srMatrix)
        {
            for (auto& sr : srArray)
            {
                auto rect = sr.rect;

                xSet.insert(rect.Xmin);
                xSet.insert(rect.Xmax);

                ySet.insert(rect.Ymin);
                ySet.insert(rect.Ymax);
            }
        }
    }

    //   1___4
    //   |   |
    //  2|___|3
    bool calcRectWalkPts(CRectEx& rect, RectWalkSeq seq, MxPoints& pts)
    {
        std::vector<MxPoint> cornerPts;
        getRectCorners(rect, cornerPts);

        switch (seq)
        {
        case RECT_SEQ_12:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_21:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_14:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_41:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_34:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_43:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_23:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_32:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_123:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_321:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_432:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_234:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_412:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_214:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_143:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_341:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_1234:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_4321:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_1432:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_4123:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_3412:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_2143:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_2341:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_3214:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_12341:
        {
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            break;
        }
        case RECT_SEQ_41234:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            break;
        }
        case RECT_SEQ_21432:
        {
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            break;
        }
        case RECT_SEQ_34123:
        {
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[2]);
            break;
        }
        case RECT_SEQ_43214:
        {
            pts.push_back(cornerPts[3]);
            pts.push_back(cornerPts[2]);
            pts.push_back(cornerPts[1]);
            pts.push_back(cornerPts[0]);
            pts.push_back(cornerPts[3]);
            break;
        }

        default:
            break;
        }

        return true;
    }

    // individual snake
    MxPoint calcSnakeOverCutPt(const std::vector<MxPoint>& pts, int overCutLen, int row, int col, int rowSize, int colSize)
    {
        // first grid
        if (row == 0 && col == 0)
        {
            auto p2 = pts[1];
            auto p3 = pts[2];

            MxPoint dir;
            dir.setX(p3.x() - p2.x());
            dir.setY(p3.y() - p2.y());

            return GeoUtility::extendPt(p3, dir, overCutLen);
        }

        // normal grid (neither first nor last)
        if (col != 0 && col != colSize - 1)
        {
            auto p1 = pts[0];
            auto p2 = pts[1];

            MxPoint dir;
            dir.setX(p2.x() - p1.x());
            dir.setY(p2.y() - p1.y());

            return GeoUtility::extendPt(p2, dir, overCutLen);
        }

        // current row last grid case 1 : even row, last col
        // current row last grid case 2 : odd row, first col
        {
            auto p2 = pts[1];
            auto p3 = pts[2];

            if (col == 0)
            {
                MxPoint dir;
                dir.setX(p3.x() - p2.x());
                dir.setY(p3.y() - p2.y());

                return GeoUtility::extendPt(p3, dir, overCutLen);
            }

            MxPoint dir;
            dir.setX(p2.x() - p3.x());
            dir.setY(p2.y() - p3.y());

            return GeoUtility::extendPt(p2, dir, overCutLen);
        }

        //return {};
    }

    // individual ladder
    std::optional<MxPoint> calcLadderOverCutPt(const std::vector<MxPoint>& pts, const CRectEx& rect,
        int overCutLen, int row, int col, int rowSize, int colSize)
    {
        if (row != 0 && row != rowSize - 1 && col != 0 && col != colSize - 1)
        {
            return std::nullopt;
        }

        if (row == 0 && col == 0)
        {
            auto p4 = pts[3];
            auto p5 = pts[4];

            MxPoint dir;
            dir.setX(p4.x() - p5.x());
            dir.setY(p4.y() - p5.y());

            return GeoUtility::extendPt(p4, dir, overCutLen);
        }

        int maxX = rect.Xmax;
        int minX = rect.Xmin;
        int maxY = rect.Ymax;
        int minY = rect.Ymin;

        //int s = pts.size();
        //int tol = 3;

        std::optional<MxPoint> maybeP1 = std::nullopt;
        std::optional<MxPoint> maybeP2 = std::nullopt;

        // rightmost (but not out of rect box) grid
        // leftmost (but not out of rect box) grid
        auto maybeLeftMostPtsPair = findLeftOrRightMostPtPair(pts, minX);
        if (maybeLeftMostPtsPair)
        {
            maybeP1 = maybeLeftMostPtsPair.value().first;
            maybeP2 = maybeLeftMostPtsPair.value().second;
        }
        else
        {
            auto maybeRightMostPtsPair = findLeftOrRightMostPtPair(pts, maxX);
            if (maybeRightMostPtsPair)
            {
                maybeP1 = maybeRightMostPtsPair.value().first;
                maybeP2 = maybeRightMostPtsPair.value().second;
            }
        }

        if (maybeP1 && maybeP2)
        {
            auto p1 = maybeP1.value();
            auto p2 = maybeP2.value();

            auto maybeExtPt = calcLeftOrRightMostExtPt(overCutLen, p1, p2, minY, maxY);
            if (maybeExtPt)
            {
                return maybeExtPt;
            }
            maybeP1 = std::nullopt;
            maybeP2 = std::nullopt;
        }

        // lowerest (but not out of rect box) grid
        // topmost (but not out of rect box) grid
        auto maybeBotMostPtsPair = findBotOrTopMostPtPair(pts, minY);
        if (maybeBotMostPtsPair)
        {
            maybeP1 = maybeBotMostPtsPair.value().first;
            maybeP2 = maybeBotMostPtsPair.value().second;
        }
        else
        {
            auto maybeTopMostPtsPair = findBotOrTopMostPtPair(pts, maxY);
            if (maybeTopMostPtsPair)
            {
                maybeP1 = maybeTopMostPtsPair.value().first;
                maybeP2 = maybeTopMostPtsPair.value().second;
            }
        }

        if (maybeP1 && maybeP2)
        {
            auto p1 = maybeP1.value();
            auto p2 = maybeP2.value();
            return calcBotOrTopMostExtPt(overCutLen, p1, p2, minX, maxX);
        }

        return std::nullopt;
    }

    std::vector<MxPoint> adjustIndividualSnakeByOverCut(const std::vector<MxPoint>& pts, MxPoint& lastOvercutPt,
        CE_StartPostion pos, int row, int col, int rowSize, int colSize,
        int overCutLen)
    {
        std::vector<MxPoint> newPts;

        // last grid : 3 pts
        if (row == rowSize - 1 && col == colSize - 1)
        {
            newPts.push_back(lastOvercutPt);
            for (size_t i = 1; i < pts.size(); i++)
            {
                newPts.push_back(pts[i]);
            }

            return newPts;
        }

        // last grid : 3 pts
        if (pts.size() < 3)
        {
            return newPts;
        }

        // first grid
        if (row == 0 && col == 0)
        {
            newPts.push_back(pts[0]);
            newPts.push_back(pts[1]);
            newPts.push_back(pts[2]);

            auto overcutPt = calcSnakeOverCutPt(pts, overCutLen, row, col, rowSize, colSize);
            newPts.push_back(overcutPt);
            newPts.push_back(pts[2]);

            newPts.push_back(pts[3]);
            newPts.push_back(pts[4]);

            lastOvercutPt.setX(overcutPt.x());
            lastOvercutPt.setY(overcutPt.y());

            return newPts;
        }

        // odd row, last col
        // even row, first col
        if ((row % 2 == 0 && col == colSize - 1) || (row % 2 == 1 && col == 0))
        {
            auto overcutPt = calcSnakeOverCutPt(pts, overCutLen, row, col, rowSize, colSize);

            newPts.push_back(lastOvercutPt);
            newPts.push_back(pts[1]);
            newPts.push_back(pts[2]);
            newPts.push_back(overcutPt);
            newPts.push_back(pts[2]);

            for (size_t i = 3; i < pts.size(); i++)
            {
                newPts.push_back(pts[i]);
            }

            lastOvercutPt.setX(overcutPt.x());
            lastOvercutPt.setY(overcutPt.y());
            return newPts;
        }

        // normal grid
        {
            auto overcutPt = calcSnakeOverCutPt(pts, overCutLen, row, col, rowSize, colSize);

            newPts.push_back(lastOvercutPt);
            newPts.push_back(pts[1]);
            newPts.push_back(overcutPt);
            newPts.push_back(pts[1]);
            for (size_t i = 2; i < pts.size(); i++)
            {
                newPts.push_back(pts[i]);
            }

            lastOvercutPt.setX(overcutPt.x());
            lastOvercutPt.setY(overcutPt.y());

            return newPts;
        }
    }

    void walkInSnake(MxComponents& components)
    {
        CE_StartPostion pos = getStartPos();
        auto type = getPathType();

        SrMatrix srMatrix;
        sortComponetsByCenter(components, srMatrix);

        if (srMatrix.empty() || srMatrix[0].empty())
        {
            return;
        }

        MxPoint lastOvercutPt;

        bool bNeedOverCut = getOverCut();
        int overCutLen = getOverCutLen();
        bNeedOverCut = bNeedOverCut && overCutLen > 0;

        int rowSize = static_cast<int>(srMatrix.size());
        int colSize = static_cast<int>(srMatrix[0].size());

        int curRow = 0;
        int curCol = 0;
        for (int i = 0; i < rowSize; i++)
        {
            curRow = i;
            auto& srArray = srMatrix[i];
            bool bReversed = false;
            if (i % 2 == 1)
            {
                std::reverse(srArray.begin(), srArray.end());
                bReversed = true;
            }

            for (size_t j = 0; j < srArray.size(); j++)
            {
                auto& sr = srArray[j];

                // 1. current inner chains
                auto& component = components[sr.index];
                MxChains innerChains{ component.begin() + 1, component.end() };

                walkInnerChains(innerChains);

                curCol = bReversed ? colSize - 1 - j : j;
                RectWalkSeq seq = getSnakeWalkSeq(pos, type, bReversed, curRow, curCol, rowSize, colSize);
                if (RECT_SEQ_NONE == seq)
                {
                    continue;
                }

                std::vector<MxPoint> pts;
                calcRectWalkPts(sr.rect, seq, pts);

                if (bNeedOverCut && type == CE_STYLE_INDIVIDUAL_SNAKE)
                {
                    pts = adjustIndividualSnakeByOverCut(pts, lastOvercutPt, pos, i, j, rowSize, colSize, overCutLen);
                    //int a = 1;
                }

                int nLayer = 6;
                if (component.size() > 0)
                {
                    auto chain = component[0];
                    if (chain.size() > 0)
                    {
                        nLayer = chain.at(0)->getLayer();
                    }
                }

                // 2. current out contour
                addToPath(pts, LIGHT_ON, nLayer);
            }

            MxEdges edges = getPath();
            global_printSnakeResults(pos, type, i, edges);
            //int a = 1;
        }
    }

    void walkInLadder(MxComponents& components)
    {
        SrMatrix srMatrix;
        sortComponetsByCenter(components, srMatrix);

        if (srMatrix.empty() || srMatrix[0].empty())
        {
            return;
        }

        CE_StartPostion pos = getStartPos();
        int rowSize = static_cast<int>(srMatrix.size());
        int colSize = static_cast<int>(srMatrix[0].size());
        int row = -1;
        int col = -1;
        int nextRow;
        int nextCol;
        int curObliqueRowIndex = 0;
        int maxObliqueRowIndex = rowSize + colSize - 1;

        int tol = 3;
        CRectEx bigRect = calcRect(srMatrix);
        bool bNeedOverCut = getOverCut();
        int overCutLen = getOverCutLen();
        bNeedOverCut = bNeedOverCut && overCutLen > 0;
        std::optional<MxPoint> maybeLastOvercutPt;

        int nGrid = 0;
        while (curObliqueRowIndex < maxObliqueRowIndex)
        {
            getNextGrid(pos, row, col, rowSize, colSize, nextRow, nextCol);
            row = nextRow;
            col = nextCol;

            bool atObliqueRowFirst = false;
            bool atObliqueRowLast = false;
            RectWalkSeq seq = getIndividualLadderWalkSeq(pos, row, col, rowSize, colSize,
                atObliqueRowFirst, atObliqueRowLast);

            if (RECT_SEQ_NONE == seq)
            {
                continue;
            }

            std::vector<MxPoint> pts;
            auto sr = srMatrix[row][col];

            bool needClone = true;
            int componentId = sr.index;
            auto& component = components[componentId];
            for (int i = 1; i < component.size(); i++)
            {
                auto chain = component[i];

                for (auto pEle : chain)
                {
                    auto pCloned = pEle->Clone();
                    addToPath(pCloned, LIGHT_ON);
                }
            }

            calcRectWalkPts(sr.rect, seq, pts);

            if (bNeedOverCut)
            {
                if (!(row == 0 && col == 0) || (row == 0 || row == rowSize - 1 || col == 0 || col == colSize - 1))
                {
                    if (maybeLastOvercutPt)
                    {
                        auto lastOverCutPt = maybeLastOvercutPt.value();
                        int x = lastOverCutPt.x();
                        int y = lastOverCutPt.y();

                        bool bValid = false;
                        for (auto& pt : pts)
                        {
                            if (abs(pt.x() - x) < tol || abs(pt.y() - y) < tol)
                            {
                                bValid = true;
                                break;
                            }
                        }

                        if (bValid)
                        {
                            pts.at(0) = maybeLastOvercutPt.value();
                        }
                    }
                }

                std::optional<MxPoint> maybeOverCutPt = std::nullopt;
                if (atObliqueRowLast)
                {
                    maybeOverCutPt = calcLadderOverCutPt(pts, bigRect, overCutLen, row, col, rowSize, colSize);
                }

                if (maybeOverCutPt.has_value())
                {
                    auto overCutPt = maybeOverCutPt.value();
                    insertOverCutPt(pts, overCutPt);

                    maybeLastOvercutPt = overCutPt;
                }
            }

            int nLayer = 6;
            if (component.size() > 0)
            {
                auto chain = component[0];
                if (chain.size() > 0)
                {
                    nLayer = chain.at(0)->getLayer();
                }
            }

            addToPath(pts, LIGHT_ON, nLayer);
            curObliqueRowIndex = row + col;

            if (row == rowSize - 1 && col == colSize - 1)
            {
                break;
            }

            nGrid++;
            if (nGrid >= colSize * rowSize)
            {
                break;
            }
        }
    }

    void generateOutterPts(SrMatrix& srMatrix, MxPoints& outPts)
    {
        if (srMatrix.empty() || srMatrix[0].empty())
        {
            return;
        }

        std::set<int> xSet;
        std::set<int> ySet;
        getXY(srMatrix, xSet, ySet);

        std::vector<int> xVec(xSet.begin(), xSet.end());
        std::vector<int> yVec(ySet.begin(), ySet.end());

        std::sort(xVec.begin(), xVec.end());
        std::sort(yVec.begin(), yVec.end());

        int minX = xVec.front();
        int maxX = xVec.back();

        int minY = yVec.front();
        int maxY = yVec.back();

        MxPoint p1{ minX, maxY };
        MxPoint p2{ minX, minY };
        MxPoint p3{ maxX, minY };
        MxPoint p4{ maxX, maxY };

        outPts.push_back(p1);
        outPts.push_back(p2);
        outPts.push_back(p3);
        outPts.push_back(p4);
    }

    void walkOutterPts(MxPoints& outPts, int nLayer = 6)
    {
        int index = -1;
        double minDist = 0;

        for (int i = 0; i < outPts.size(); i++)
        {
            MxPoint lastPt = getLastPt();
            double dist = GeoUtility::ptToPtDistSimple(outPts[i], lastPt);
            if (i == 0)
            {
                minDist = dist;
                index = i;
                continue;
            }

            if (dist < minDist)
            {
                minDist = dist;
                index = i;
            }
        }

        MxPoints sortedPts;
        for (int i = 0; i < outPts.size(); i++)
        {
            int index1 = (index + i) % 4;
            int index2 = (index + i + 1) % 4;

            if (i == 0)
            {
                MxPoint lastPt = getLastPt();
                addToPath(lastPt, outPts[index1], EMPTY_MOVE, nLayer);
            }

            auto p1 = outPts[index1];
            auto p2 = outPts[index2];
            //addToPath(p1, p2, LIGHT_ON);
            sortedPts.push_back(p1);
        }
        sortedPts.push_back(sortedPts[0]);

        addToPath(sortedPts, LIGHT_ON, nLayer);
    }

    void walkPts(MxPoints& pts)
    {
        addToPath(pts, LIGHT_ON);
    }

    void walkOneComponentInnerOnly(MxComponent& component)
    {
        for (int i = 1; i < component.size(); i++)
        {
            auto& chain = component[i];
            walkOneChain(chain);
        }
    }

private:
    CE_PATH_TYPE m_type = CE_STYLE_C_SNAKE;
    CE_StartPostion m_pos = CE_LEFT_TOP;
    bool m_bOverCut = false;
    double m_overCutLen = 0;

    MxEdges m_pathVec;
    std::vector<TECH_TYPE> m_techVec;

    int m_cEmptyMoveEdge = 0;
    int m_nLightOnEdge = 0;
    int m_nLightOnPoly = 0;
};

class FullMatrixCWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void FullMatrixCWalkStrategy::walk(MxComponents& components)
{
    walkInSnake(components);
}

class FullMatrixOrthogonalWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;

private:
    void walkAllComponentsInnerOnly(MxComponents& components, SrMatrix& srMatrix);

    void generateLongEdges(SrMatrix& srMatrix, MxPointSegs& horizontalSegs, MxPointSegs& verticalSegs,
        MxPoints& outPts);

    void walkLongEdges(MxPointSegs& horizontalSegs, MxPointSegs& verticalSegs, MxPoints& outPts, int nLayer = 6);
};

void FullMatrixOrthogonalWalkStrategy::walk(MxComponents& components)
{
    clearPath();

    CE_StartPostion pos = getStartPos();
    auto type = getPathType();

    SrMatrix srMatrix;
    sortComponetsByCenter(components, srMatrix);

    MxEdges edges0 = getPath();
    global_printOrthResults(pos, type, edges0, 0);

    // 1. walk inner parts of every components.
    walkAllComponentsInnerOnly(components, srMatrix);

    MxEdges edges1 = getPath();
    global_printOrthResults(pos, type, edges1, 1);

    // 2. make long straight segs
    MxPointSegs horizontalSegs;
    MxPointSegs verticalSegs;
    MxPoints outPts;
    generateLongEdges(srMatrix, horizontalSegs, verticalSegs, outPts);

    // 3. walk long straight segs (wallk inner edges, then outmost 4 edges)
    int nLayer = 6;
    if (srMatrix.size() > 0 && srMatrix.at(0).size() > 0 && srMatrix.at(0).at(0).pFirstPoly)
    {
        nLayer = srMatrix.at(0).at(0).pFirstPoly->getLayer();
    }
    walkLongEdges(horizontalSegs, verticalSegs, outPts, nLayer);
}

void FullMatrixOrthogonalWalkStrategy::walkAllComponentsInnerOnly(MxComponents& components, SrMatrix& srMatrix)
{
    int rowSize = static_cast<int>(srMatrix.size());
    //int colSize = static_cast<int>(srMatrix[0].size());

    for (int i = 0; i < rowSize; i++)
    {
        auto& srArray = srMatrix[i];
        if (i % 2 == 1)
        {
            std::reverse(srArray.begin(), srArray.end());
        }

        for (int j = 0; j < static_cast<int>(srArray.size()); j++)
        {
            auto& sr = srArray[j];
            auto& component = components[sr.index];

            walkOneComponentInnerOnly(component);
        }
    }
}

void FullMatrixOrthogonalWalkStrategy::generateLongEdges(SrMatrix& srMatrix, MxPointSegs& horizontalSegs,
    MxPointSegs& verticalSegs, MxPoints& outPts)
{
    if (srMatrix.empty() || srMatrix[0].empty())
    {
        return;
    }

    std::set<int> xSet;
    std::set<int> ySet;
    getXY(srMatrix, xSet, ySet);

    std::vector<int> xVec(xSet.begin(), xSet.end());
    std::vector<int> yVec(ySet.begin(), ySet.end());

    std::sort(xVec.begin(), xVec.end());
    std::sort(yVec.begin(), yVec.end());

    int minX = xVec.front();
    int maxX = xVec.back();

    int minY = yVec.front();
    int maxY = yVec.back();

    //for (auto x : xVec)
    for (int i = 1; i < xVec.size() - 1; i++)
    {
        int x = xVec[i];
        MxPoint p1;
        p1.setX(x);
        p1.setY(minY);

        MxPoint p2;
        p2.setX(x);
        p2.setY(maxY);

        MxPointSeg seg;
        seg.ps = p1;
        seg.pe = p2;

        verticalSegs.push_back(seg);
    }

    //for (auto y : yVec)
    for (size_t i = 1; i < yVec.size() - 1; i++)
    {
        int y = yVec[i];
        MxPoint p1;
        p1.setY(y);
        p1.setX(minX);

        MxPoint p2;
        p2.setY(y);
        p2.setX(maxX);

        MxPointSeg seg;
        seg.ps = p1;
        seg.pe = p2;

        horizontalSegs.push_back(seg);
    }

    /**********************************/
    MxPoint p1{ minX, maxY };
    MxPoint p2{ minX, minY };
    MxPoint p3{ maxX, minY };
    MxPoint p4{ maxX, maxY };

    outPts.push_back(p1);
    outPts.push_back(p2);
    outPts.push_back(p3);
    outPts.push_back(p4);
}

void FullMatrixOrthogonalWalkStrategy::walkLongEdges(MxPointSegs& horizontalSegs, MxPointSegs& verticalSegs,
    MxPoints& outPts, int nLayer)
{
    if (horizontalSegs.empty() || verticalSegs.empty())
    {
        return;
    }

    MxPoint lastPt = getLastPt();
    int y = lastPt.y();

    // 1. walk horizontal edges
    /************* horizontal segs *******************/
    auto hSeg1 = horizontalSegs.front();
    int y1 = hSeg1.ps.y();
    auto hSeg2 = horizontalSegs.back();
    int y2 = hSeg2.ps.y();

    if (abs(y1 - y) > abs(y2 - y))
    {
        reverse(horizontalSegs.begin(), horizontalSegs.end());
    }

    for (auto& seg : horizontalSegs)
    {
        auto ps = seg.ps;
        auto pe = seg.pe;
        double dist1 = GeoUtility::ptToPtDistSimple(ps, lastPt);
        double dist2 = GeoUtility::ptToPtDistSimple(pe, lastPt);
        if (dist1 < dist2)
        {
            addToPath(ps, pe, LIGHT_ON, nLayer);
            lastPt = pe;
        }
        else
        {
            addToPath(pe, ps, LIGHT_ON, nLayer);
            lastPt = ps;
        }
    }

    CE_StartPostion pos = getStartPos();
    auto type = getPathType();
    MxEdges edges2 = getPath();
    global_printOrthResults(pos, type, edges2, 2);

    /************* vertical segs *******************/
    // 2. walk vertical edges
    int x = lastPt.x();
    auto vSeg1 = verticalSegs.front();
    int x1 = vSeg1.ps.x();
    auto vSeg2 = verticalSegs.back();
    int x2 = vSeg2.ps.x();

    if (abs(x1 - x) > abs(x2 - x))
    {
        reverse(verticalSegs.begin(), verticalSegs.end());
    }

    for (auto& seg : verticalSegs)
    {
        auto ps = seg.ps;
        auto pe = seg.pe;
        double dist1 = GeoUtility::ptToPtDistSimple(ps, lastPt);
        double dist2 = GeoUtility::ptToPtDistSimple(pe, lastPt);
        if (dist1 < dist2)
        {
            addToPath(ps, pe, LIGHT_ON, nLayer);
            lastPt = pe;
        }
        else
        {
            addToPath(pe, ps, LIGHT_ON, nLayer);
            lastPt = ps;
        }
    }

    MxEdges edges3 = getPath();
    global_printOrthResults(pos, type, edges3, 3);

    // 3. walk outer edges
    walkOutterPts(outPts, nLayer);
    MxEdges edges4 = getPath();
    global_printOrthResults(pos, type, edges4, 4);
}

class FullMatrixOutFirstWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void FullMatrixOutFirstWalkStrategy::walk(MxComponents& components)
{
    SrMatrix srMatrix;
    sortComponetsByCenter(components, srMatrix);
    MxPoints outPts;
    generateOutterPts(srMatrix, outPts);

    int nLayer = 6;
    if (srMatrix.size() > 0 && srMatrix.at(0).size() > 0 && srMatrix.at(0).at(0).pFirstPoly)
    {
        nLayer = srMatrix.at(0).at(0).pFirstPoly->getLayer();
    }

    walkOutterPts(outPts, nLayer);

    walkInSnake(components);
}

class FullMatrixOutLastWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void FullMatrixOutLastWalkStrategy::walk(MxComponents& components)
{
    walkInSnake(components);

    SrMatrix srMatrix;
    sortComponetsByCenter(components, srMatrix);
    MxPoints outPts;
    generateOutterPts(srMatrix, outPts);

    int nLayer = 6;
    if (srMatrix.size() > 0 && srMatrix.at(0).size() > 0 && srMatrix.at(0).at(0).pFirstPoly)
    {
        nLayer = srMatrix.at(0).at(0).pFirstPoly->getLayer();
    }

    walkOutterPts(outPts, nLayer);
}

class FullMatrixIndividualSnakeWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void FullMatrixIndividualSnakeWalkStrategy::walk(MxComponents& components)
{
    walkInSnake(components);
}

class FullMatrixIndividualLadderWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void FullMatrixIndividualLadderWalkStrategy::walk(MxComponents& components)
{
    walkInLadder(components);
    //walkInSnake(components);
}

class CoEdgeComponentManager
{
public:
    CoEdgeComponentManager(MxComponents& components) : m_components(components)
    {
    };
    ~CoEdgeComponentManager();
    void makeCoEdgeComponents(MxComponents& components);
    CoEdgeComponents getCoEdgeComponents() { return m_ceComponents; };

private:
    void savePts();
    bool findPtsBetween(MxPoint ps, MxPoint pe, bool bHorizonal, MxPoints& pts);

    bool saveAsCoEdge(MxPoint ps, MxPoint pe, std::vector<RefCoEdge>& refCoEdges);

    CoEdgeRect makeCoEdgeRect(MxPoint p1, MxPoint p2, MxPoint p3, MxPoint p4);
    void getCoEdgeSet(bool bHorizonal, int val, std::set<CoEdge*>** edgeSet);

    bool isSegSaved(MxPoint p1, MxPoint p2, std::set<CoEdge*>& edgeSet, CoEdge** pSameCoEdge, SegRel& rel);
    void recordSeg(MxPoint ps, MxPoint pe, SegRel rel, CoEdge* pSameCoEdge, std::vector<RefCoEdge>& refCoEdges,
        std::set<CoEdge*>& edgeSet);

    // vertical
    MxPtMatrix m_verPtMatrix;
    // horizonal
    MxPtMatrix m_horPtMatrix;

    std::map<int, std::set<CoEdge*>> m_yToHorizonalEdgeMap;
    std::map<int, std::set<CoEdge*>> m_xToVerticalEdgeMap;

    MxComponents m_components;
    std::vector<CoEdgeComponent> m_ceComponents;
};

void CoEdgeComponentManager::savePts()
{
    int tol = 2;
    //std::set<MxPoint, compareMxPoint> ptSet;

    std::vector<MxPoint> ptVec;
    std::vector<int> xVec;
    std::vector<int> yVec;

    std::set<int> xSet;
    std::set<int> ySet;

    // get all x and y of all pts
    for (auto& component : m_components)
    {
        auto& chain = component[0];

        auto pPolyline = dynamic_cast<ElementPolyline*>(chain[0]);
        if (!pPolyline)
        {
            continue;
        }

        int nPt = pPolyline->GetPtListCount();

        for (int i = 0; i < nPt - 1; i++)
        {
            auto pt = pPolyline->GetPtListNode(i);

            //ptSet.insert(pt);
            //xSet.insert(pt.x());
            //ySet.insert(pt.y());

            int x1 = pt.x();
            int y1 = pt.y();
            bool foundSamePt = false;
            for (auto savedPt : ptVec)
            {
                int x2 = savedPt.x();
                int y2 = savedPt.y();
                if (abs(x1 - x2) < tol && abs(y1 - y2) < tol)
                {
                    foundSamePt = true;
                    break;
                }
            }

            if (!foundSamePt)
            {
                ptVec.push_back(pt);

                bool foundSameVal1 = false;
                for (auto val : xVec)
                {
                    if (abs(val - x1) < tol)
                    {
                        foundSameVal1 = true;
                        break;
                    }
                }
                if (!foundSameVal1)
                {
                    xVec.push_back(x1);
                }

                bool foundSameVal2 = false;
                for (auto val : yVec)
                {
                    if (abs(val - y1) < tol)
                    {
                        foundSameVal2 = true;
                        break;
                    }
                }
                if (!foundSameVal2)
                {
                    yVec.push_back(y1);
                }
            }
        }
    }

    //std::vector<int> xVec(xSet.begin(), xSet.end());
    //std::vector<int> yVec(ySet.begin(), ySet.end());
    std::sort(xVec.begin(), xVec.end());
    std::sort(yVec.begin(), yVec.end());

    //std::vector<MxPoint> ptVec(ptSet.begin(), ptSet.end());

    int colSize = static_cast<int>(xVec.size());
    int rowSize = static_cast<int>(yVec.size());
    // 行数固定，列数不固定
    vector<vector<MxPoint>> verPtMatrix(colSize);
    vector<vector<MxPoint>> horPtMatrix(rowSize);

    // add horizontal pts
    for (auto& pt : ptVec)
    {
        int rowIndex = -1;
        int y = pt.y();

        auto iter = find(yVec.begin(), yVec.end(), y);
        if (iter != yVec.end())
        {
            rowIndex = static_cast<int>(iter - yVec.begin());
        }

        horPtMatrix[rowIndex].push_back(pt);
    }
    for (auto& arr : horPtMatrix)
    {
        std::sort(arr.begin(), arr.end(), lessXOfMxPoint);
    }

    // add vertical pts
    for (auto& pt : ptVec)
    {
        int colIndex = -1;
        int x = pt.x();

        auto iter = find(xVec.begin(), xVec.end(), x);
        if (iter != xVec.end())
        {
            colIndex = static_cast<int>(iter - xVec.begin());
        }

        verPtMatrix[colIndex].push_back(pt);
    }
    for (auto& arr : verPtMatrix)
    {
        std::sort(arr.begin(), arr.end(), lessYOfMxPoint);
    }

    m_verPtMatrix.clear();
    m_verPtMatrix.swap(verPtMatrix);

    m_horPtMatrix.clear();
    m_horPtMatrix.swap(horPtMatrix);
}

bool CoEdgeComponentManager::findPtsBetween(MxPoint ps, MxPoint pe, bool bHorizonal, MxPoints& pts)
{
    LOG_INFO("CoEdgeComponentManager::findPtsBetween called");
    
    pts.clear();
    if (bHorizonal)
    {
        int y = ps.y();
        int tmpX1 = ps.x();
        int tmpX2 = pe.x();
        int x1 = std::min(tmpX1, tmpX2);
        int x2 = std::max(tmpX1, tmpX2);

        if (m_horPtMatrix.empty()) {
            LOG_WARNING("findPtsBetween: horizontal point matrix is empty");
            return false;
        }

        for (auto& arr : m_horPtMatrix)
        {
            if (arr.empty()) {
                LOG_ERROR("findPtsBetween: empty array in horizontal matrix");
                continue;
            }
            
            auto firstPt = arr[0];
            int firstY = firstPt.y();

            if (y != firstY)
            {
                continue;
            }

            for (auto localPt : arr)
            {
                int localX = localPt.x();
                if (localX >= x1 && localX <= x2)
                {
                    pts.push_back(localPt);
                }
            }
        }
    }
    // vertical
    else
    {
        int x = ps.x();
        int tmpY1 = ps.y();
        int tmpY2 = pe.y();
        int y1 = std::min(tmpY1, tmpY2);
        int y2 = std::max(tmpY1, tmpY2);

        for (auto& arr : m_verPtMatrix)
        {
            auto firstPt = arr[0];
            int firstX = firstPt.x();

            if (x != firstX)
            {
                continue;
            }

            for (auto localPt : arr)
            {
                int localY = localPt.y();
                if (localY >= y1 && localY <= y2)
                {
                    pts.push_back(localPt);
                }
            }
        }
    }

    return true;
}

bool CoEdgeComponentManager::saveAsCoEdge(MxPoint ps, MxPoint pe, std::vector<RefCoEdge>& refCoEdges)
{
    bool bHorizontal = (ps.y() == pe.y());

    MxPoints pts;
    findPtsBetween(ps, pe, bHorizontal, pts);

    std::set<CoEdge*>* edgeSet = nullptr;
    int val = bHorizontal ? ps.y() : ps.x();
    getCoEdgeSet(bHorizontal, val, &edgeSet);

    int nPts = static_cast<int>(pts.size());
    if (nPts <= 2)
    {
        SegRel rel = SEG_REL_DIFFERENT;
        CoEdge* pSameCoEdge;
        if (!isSegSaved(ps, pe, *edgeSet, &pSameCoEdge, rel))
        {
            recordSeg(ps, pe, rel, pSameCoEdge, refCoEdges, *edgeSet);
        }
    }
    // split
    else
    {
        double dist1 = GeoUtility::ptToPtDistSimple(ps, pts[0]);
        double dist2 = GeoUtility::ptToPtDistSimple(ps, pts[pts.size() - 1]);
        if (dist2 < dist1)
        {
            reverse(pts.begin(), pts.end());
        }

        MxPoint lastPt = ps;
        for (auto pt : pts)
        {
            if (GeoUtility::samePoint(lastPt, pt))
            {
                continue;
            }

            SegRel rel = SEG_REL_DIFFERENT;
            CoEdge* pSameCoEdge;
            if (!isSegSaved(lastPt, pt, *edgeSet, &pSameCoEdge, rel))
            {
                recordSeg(lastPt, pt, rel, pSameCoEdge, refCoEdges, *edgeSet);
                lastPt = pt;
            }
        }
    }

    return false;
}

CoEdgeRect CoEdgeComponentManager::makeCoEdgeRect(MxPoint p1, MxPoint p2, MxPoint p3, MxPoint p4)
{
    CoEdgeRect coEdgeRect;

    std::vector<RefCoEdge> refCoEdges1;
    std::vector<RefCoEdge> refCoEdges2;
    std::vector<RefCoEdge> refCoEdges3;
    std::vector<RefCoEdge> refCoEdges4;

    saveAsCoEdge(p1, p2, refCoEdges1);
    saveAsCoEdge(p2, p3, refCoEdges2);
    saveAsCoEdge(p3, p4, refCoEdges3);
    saveAsCoEdge(p4, p1, refCoEdges4);

    coEdgeRect.edges.insert(coEdgeRect.edges.end(), refCoEdges1.begin(), refCoEdges1.end());
    coEdgeRect.edges.insert(coEdgeRect.edges.end(), refCoEdges2.begin(), refCoEdges2.end());
    coEdgeRect.edges.insert(coEdgeRect.edges.end(), refCoEdges3.begin(), refCoEdges3.end());
    coEdgeRect.edges.insert(coEdgeRect.edges.end(), refCoEdges4.begin(), refCoEdges4.end());

    return coEdgeRect;
}

CoEdgeComponentManager::~CoEdgeComponentManager()
{
    //std::map<int, std::set<CoEdge*>> m_yToHorizonalEdgeMap;
    //std::map<int, std::set<CoEdge*>> m_xToVerticalEdgeMap;
    //std::vector<CoEdgeComponent> m_ceComponents;

    for (auto& item : m_yToHorizonalEdgeMap)
    {
        auto& edgeSet = item.second;

        for (auto& pEdge : edgeSet)
        {
            delete pEdge;
        }
    }

    for (auto& item : m_xToVerticalEdgeMap)
    {
        auto& edgeSet = item.second;

        for (auto& pEdge : edgeSet)
        {
            delete pEdge;
        }
    }
}

void CoEdgeComponentManager::makeCoEdgeComponents(MxComponents& components)
{
    savePts();

    for (auto& component : components)
    {
        auto compRect = component[0][0]->CalcRect();
        int minX = compRect.Xmin;
        int minY = compRect.Ymin;
        int maxX = compRect.Xmax;
        int maxY = compRect.Ymax;

        MxPoint p1{ minX, maxY };
        MxPoint p2{ minX, minY };
        MxPoint p3{ maxX, minY };
        MxPoint p4{ maxX, maxY };
        CoEdgeRect coRect = makeCoEdgeRect(p1, p2, p3, p4);
        coRect.rect = compRect;

        CoEdgeComponent coEdgeComponent;
        coEdgeComponent.chains.assign(component.begin() + 1, component.end());
        coEdgeComponent.coEdgeRect = coRect;
        m_ceComponents.push_back(coEdgeComponent);
    }
}

void CoEdgeComponentManager::getCoEdgeSet(bool bHorizonal, int val, std::set<CoEdge*>** edgeSet)
{
    if (bHorizonal)
    {
        *edgeSet = &m_yToHorizonalEdgeMap[val];
    }
    else
    {
        *edgeSet = &m_xToVerticalEdgeMap[val];
    }
}

bool CoEdgeComponentManager::isSegSaved(MxPoint p1, MxPoint p2, std::set<CoEdge*>& edgeSet, CoEdge** pSameCoEdge,
    SegRel& rel)
{
    SegRel localRel = SEG_REL_DIFFERENT;

    for (auto pSavedCoEdge : edgeSet)
    {
        localRel = GeoUtility::sameSeg(p1, p2, pSavedCoEdge->ps, pSavedCoEdge->pe);

        if (localRel == SEG_REL_SAME || localRel == SEG_REL_REVERSE)
        {
            *pSameCoEdge = pSavedCoEdge;
            rel = localRel;
            return true;
        }
    }

    return false;
}

void CoEdgeComponentManager::recordSeg(MxPoint ps, MxPoint pe, SegRel rel, CoEdge* pSameCoEdge,
    std::vector<RefCoEdge>& refCoEdges, std::set<CoEdge*>& edgeSet)
{
    if (rel == SEG_REL_SAME || rel == SEG_REL_REVERSE)
    {
        RefCoEdge refCoEdge;
        refCoEdge.pEdge = pSameCoEdge;
        refCoEdge.reversed = (rel == SEG_REL_REVERSE);

        refCoEdges.push_back(refCoEdge);
    }
    else
    {
        auto pNewCoEdge = new CoEdge();
        pNewCoEdge->ps = ps;
        pNewCoEdge->pe = pe;
        pNewCoEdge->walked = false;

        edgeSet.insert(pNewCoEdge);

        RefCoEdge refCoEdge;
        refCoEdge.pEdge = pNewCoEdge;
        refCoEdge.reversed = false;

        refCoEdges.push_back(refCoEdge);
    }
}

class RectsWalkStrategy : public WalkStrategyImpl<MxComponents>
{
public:
    void walk(MxComponents& components) override;
};

void RectsWalkStrategy::walk(MxComponents& components)
{
    CoEdgeComponentManager m(components);
    m.makeCoEdgeComponents(components);
    CoEdgeComponents coEdgeComponents = m.getCoEdgeComponents();

    for (auto& coEdgeComponent : coEdgeComponents)
    {
        // walk inner chains
        for (auto& chain : coEdgeComponent.chains)
        {
            MxChain clonedChain;
            for (auto edge : chain)
            {
                clonedChain.push_back(edge->Clone());
            }

            walkOneChain(clonedChain);
        }

        std::vector<RefCoEdge>& edges = coEdgeComponent.coEdgeRect.edges;
        MxPoint lastPt = getLastPt();
        for (size_t i = 0; i < edges.size(); i++)
        {
            auto& refCoEdge = edges[i];

            if (!refCoEdge.pEdge || refCoEdge.pEdge->walked)
            {
                continue;
            }

            auto ps = refCoEdge.pEdge->ps;
            auto pe = refCoEdge.pEdge->pe;
            refCoEdge.pEdge->walked = true;

            addToPath(ps, pe, LIGHT_ON);
            lastPt = pe;
        }
    }
}

class CoEdgeAlgoImpl
{
public:
    CoEdgeAlgoImpl()
    {
    };

    ~CoEdgeAlgoImpl()
    {
    };

    void setDrawList(DrawList& drawList);

    bool collectEdges();
    bool buildSearchTree();
    bool calcMinContour();
    void findRectChains(MxChains& rectChains, Rects& rects);
    void findBiggestTouchingRectChains(MxChains& rectChains, Rects& rects, MxChains& touchingChains);
    void findInnerChains(MxChain& rectChain, MxChains& innerChains);
    void makeRectComponents();
    bool isChainRect(const MxChain& chain);

    bool walk();

    void setStartPos(CE_StartPostion pos) { m_pos = pos; };
    CE_StartPostion getStartPos() { return m_pos; };

    void setPathType(CE_PATH_TYPE type) { m_type = type; };
    CE_PATH_TYPE getPathType() { return m_type; };

    MxEdges getPath() { return m_walkStrategy->getPath(); };
    std::vector<TECH_TYPE> getTechs() { return m_walkStrategy->getTechs(); };

    void setOverCut(bool bOverCut) { m_bOverCut = bOverCut; };
    bool getOverCut() { return m_bOverCut; };

    void setOverCutLen(int overCutLen) { m_overCutLen = overCutLen; }
    int getOverCutLen() { return m_overCutLen; }

    void printResults();

private:
    void makeStrategy();
    bool calcShadow(const CLineEx* pEdge1, const CLineEx* pEdge2, CLineEx* pShadowSeg);
    bool calcShadow(MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22, MxPoint& p1, MxPoint& p2);

    bool calcShadowOrthogonal(CLineEx* pEdge, MxPoint& pt, SegDir dir, MxPoint& shadowPt1, MxPoint& shadowPt2);

    bool calcShadowOrthogonal(SegDir dir, MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22, MxPoint& p1,
        MxPoint& p2);

    CoEdgeRel splitOverlapSegs(const CLineEx* pEdge1, const CLineEx* pEdge2, SegDir dir, vector<CLineEx*>& edges);

    CoEdgeRel splitOverlapSegs(SegDir dir, MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22, MxPoints& pts);

    bool tryAddSeg(MxPoint pt1, MxPoint pt2);
    bool tryAddSeg(CompEdge* pEdge);
    bool tryDelSeg(CompEdge* pEdge);

    void getMinMax(const CLineEx* pEdge, bool byX, int& minVal, int& maxVal);
    void getSegMinMax(CompEdge* pCompEdge, double minPt[2], double maxPt[2], double margin = 2.0);
    void getSegMinMax(CLineEx* pEdge, double minPt[2], double maxPt[2], double margin = 2.0);
    void getQPtMinMax(MxPoint pt, double minPt[2], double maxPt[2], double margin);
    void getTwoPtsMinMax(MxPoint pt1, MxPoint pt2, double minPt[2], double maxPt[2]);
    bool getPolyMinMax(ElementPolyline* pPolyline, double minPt[2], double maxPt[2]);

    CoEdgeRel calcRangeOverlap(int start1, int end1, int start2, int end2, std::vector<int>& vals);
    void curveToCompEdge(Curve* pCurve);
    void curveToChain(Curve* pCurve, MxChain& chain);

    bool findMaxAngleEdge(CompEdge* pCompdge, std::vector<CompEdge*>& nearEdges, CompEdge** ppNextEdge);

    bool findNextEdge(std::vector<CompEdge*>& contour, MxPoint& startPt, CompEdge* pCompEdge, double ptMargin = 1.0);
    bool selectNextEdge(CompEdge* pCompEdge, std::vector<CompEdge*>& nearEdges, int currentContourSize,
        CompEdge** ppNextEdge);

    SegDir getSegDir(CLineEx* pEdge, int tol = 1);

    ParalllelSegRel getParallelRel(CLineEx* pEdge1, CLineEx* pEdge2, int tol = 1);

    void addOneSegToTree(CompEdge* pCompEdge);

    void cleanData();

    void reverseEdge(CompEdge* pCompEdge);

    std::vector<CompEdge*> getNearEdges(CompEdge* pCompEdge, double minPt[2], double maxPt[2]);

    bool qPtOnLineRight(int x, int y, CompEdge* pCompEdge);

    void setWalked(std::vector<CompEdge*>& edges, bool bWalked = true);

    void findInnerChain(std::vector<CompEdge*>& contour, std::vector<std::vector<CompEdge*>>& chains);

    MxPoint findFarPt(CompEdge* pCompEdge1, CompEdge* pCompEdge2);

    bool getRectCenter(ElePolyPtr pPolyline, MxPoint& pt);

    bool isFullRectMatrix(MxPolylines& polylines);
    bool isFullRectMatrix(MxComponents& components);

    bool isFullMatrix(MxPoints& pts);
    bool getRectSize(ElePolyPtr pPolyline, int& w, int& h);

    bool getRectRect(ElePolyPtr pPolyline, CRectEx& rect);

    bool isRectPolyTouching(ElementPolyline* pPolyline1, ElementPolyline* pPolyline2);

    bool getRectCorners(CRectEx& rect, MxPoints& pts);

    bool isChainInRectSimple(CRectEx& rect, MxChain& chain);
    CRectEx calcChainRect(const MxChain& chain);
    bool floodFind(int seed, const multimap<int, int>& touchMap, set<int>& handledIds, set<int>& touchingIds);

    DrawList m_drawList;

    std::set<void*> m_edges;
    std::unordered_set<CompEdge*, std::hash<CompEdge*>, CompEdgeEqual> m_compEdgeSet;
    //RTree<CompEdge *, double, 2> m_edgeTree;

    //std::set<MxPoint> m_qPointSet;
    std::map<MxPoint, std::vector<MxPoint>> m_adjacentPtMap;

    MxChains m_chains;
    MxComponents m_components;

public:
    //std::unique_ptr<WalkStrategy<MxComponents>> m_walkStrategy;
    std::shared_ptr<WalkStrategy<MxComponents>> m_walkStrategy;

    CE_PATH_TYPE m_type = CE_STYLE_C_SNAKE;
    CE_StartPostion m_pos = CE_LEFT_TOP;
    bool m_bOverCut = false;
    int m_overCutLen = 0;
};

CoEdgeAlgo::CoEdgeAlgo() : m_pImpl(new CoEdgeAlgoImpl())
{
}

CoEdgeAlgo::~CoEdgeAlgo()
{
}

CoEdgeAlgo::CoEdgeAlgo(CoEdgeAlgo&&) noexcept = default;
CoEdgeAlgo& CoEdgeAlgo::operator=(CoEdgeAlgo&&) noexcept = default;

CoEdgeAlgo::CoEdgeAlgo(const CoEdgeAlgo& rhs)
    : m_pImpl(new CoEdgeAlgoImpl(*rhs.m_pImpl))
{
}

CoEdgeAlgo& CoEdgeAlgo::operator=(const CoEdgeAlgo& rhs)
{
    if (this != &rhs)
    {
        m_pImpl.reset(new CoEdgeAlgoImpl(*rhs.m_pImpl));
    }

    return *this;
}

void CoEdgeAlgo::setStartPos(CE_StartPostion pos)
{
    m_pImpl->setStartPos(pos);
}

CE_StartPostion CoEdgeAlgo::getStartPos()
{
    return m_pImpl->getStartPos();
}

void CoEdgeAlgo::setPathType(CE_PATH_TYPE type)
{
    m_pImpl->setPathType(type);
}

CE_PATH_TYPE CoEdgeAlgo::getPathType()
{
    return m_pImpl->getPathType();
}

void CoEdgeAlgo::setOverCut(bool bOverCut)
{
    m_pImpl->setOverCut(bOverCut);
}

bool CoEdgeAlgo::getOverCut()
{
    return m_pImpl->getOverCut();
}

void CoEdgeAlgo::setOverCutLen(int overCutLen)
{
    m_pImpl->setOverCutLen(overCutLen);
}

int CoEdgeAlgo::getOverCutLen()
{
    return m_pImpl->getOverCutLen();
}

bool CoEdgeAlgo::calcCoEdge(QList<CDraw*>& shapes, QList<CDraw*>& paths)
{
    if (!m_pImpl) {
        LOG_ERROR("m_pImpl is null in calcCoEdge");
        return false;
    }
    
    if (shapes.empty()) {
        LOG_WARNING("shapes is empty in calcCoEdge");
        return false;
    }

    short nLayer = 6;
    if (shapes.size() > 0)
    {
        if (!shapes[0]) {
            LOG_ERROR("shapes[0] is null");
            return false;
        }
        nLayer = shapes[0]->getLayer();
    }

    m_pImpl->setDrawList(shapes);
    m_pImpl->collectEdges();
    m_pImpl->makeRectComponents();

    // m_pImpl->calcMinContour();
    m_pImpl->walk();
    MxEdges edgesOfPath = m_pImpl->getPath();
    auto techs = m_pImpl->getTechs();
    if (techs.size() == edgesOfPath.size())
    {
        for (size_t i = 0; i < techs.size(); i++)
        {
            auto tech = techs[i];

            edgesOfPath[i]->m_cLaserOpen = 0;
            edgesOfPath[i]->m_cEmptyMove = 0;

            if (LIGHT_ON == tech)
            {
                edgesOfPath[i]->m_cLaserOpen = 1;
            }

            if (EMPTY_MOVE == tech)
            {
                edgesOfPath[i]->m_cEmptyMove = 1;
            }
        }
    }

    m_pImpl->printResults();

    QList<ElementBase*> offLightMoveList;

    auto pGroup = new CGroup();
    pGroup->setDrawType(DRAWTYPE_GROUP);
    pGroup->setLayer(nLayer);
    pGroup->setGroupType(GT_COEDGE);
    pGroup->setOrigList(shapes);
    pGroup->setGroupName("coedge");

    int nEmptyMove = 0;
    for (int i = 0; i < edgesOfPath.size(); i++)
    {
        auto pElement = edgesOfPath[i];

        auto pCurve = new Curve();

        short nLayer = pElement->getLayer();
        auto strColor = CDraw::GetCadColor(nLayer).name();
        BusinessUtility::setGraphLayer(pCurve, nLayer);
        pCurve->SetDrawPen(strColor, (short)nLayer);

        if (i > 0)
        {
            auto firstPt = pElement->GetFirstPoint();
            auto pLastElement = edgesOfPath[i - 1];
            MxPoint lastPt = pLastElement->GetLastPoint();

            if (firstPt != lastPt)
            {
                auto pNewPoly = new ElementPolyline();

                pNewPoly->m_cLaserOpen = 0;
                pNewPoly->AddPoint(lastPt);
                pNewPoly->AddPoint(firstPt);
                pCurve->m_FastMoveList.append(pNewPoly);
                nEmptyMove++;
            }
        }

        if (!pElement->m_cLaserOpen)
        {
            pCurve->m_FastMoveList = std::move(offLightMoveList);
            pCurve->m_cFastMoveHeadStd = 0;
        }

        if (pElement->getElementType() == ELEMENT_ARC)
        {
            auto pArc = dynamic_cast<ElementArc*>(pElement);
            if (pArc)
            {
                int pcx = pArc->getCenter().x();
                int pcy = pArc->getCenter().y();
                int r = pArc->getRadius();
                double startAng = pArc->m_dAngleStart;
                double endAng = pArc->m_dAngleEnd;

                QVector<MxPoint> pts = GeoUtility::arcToPoints(pcx, pcy, r, startAng, endAng, pArc->getCCW());
                pArc->setPoints(pts);
                pArc->m_cDrawStep = -2;
            }
        }

        if (!pElement->m_cLaserOpen)
        {
            offLightMoveList.push_back(pElement);
            continue;
        }

        pCurve->append(pElement);
        pCurve->CalcRect();

        pGroup->appendGroupItem(pCurve);
    }

    if (edgesOfPath.size() > 0)
    {
        paths.append(pGroup);
        return true;
    }
    return false;
}

// ============================================================================
// 通用共边算法实现 - 支持任意形状
// ============================================================================

// 边界段方向枚举
enum UniversalSegDir {
    USEG_DIR_HORIZONTAL,
    USEG_DIR_VERTICAL,
    USEG_DIR_OBLIQUE
};

// 边界段结构
struct BoundarySegment {
    int shapeIndex;           // 所属图形索引
    MxPoint ps, pe;           // 段起点和终点
    UniversalSegDir direction;// 段方向
    double length;            // 段长度
    bool isShared;            // 是否为共边段
    int pairedShapeIndex;     // 配对图形索引
    int segmentIndex;         // 段在图形中的索引
    int chainElementIndex;    // 对应chain中元素的索引
    bool isFromArc;           // 是否来自圆弧
    char laserOpen;           // 原始元素的激光开关状态（微连信息）
    ElementBase* pOrigElement;// 原始元素指针（用于克隆保留微连）
    int segInPolyIndex;       // 段在polyline中的索引（用于处理多段polyline）
    
    BoundarySegment() : shapeIndex(-1), direction(USEG_DIR_OBLIQUE), 
                        length(0), isShared(false), pairedShapeIndex(-1), 
                        segmentIndex(-1), chainElementIndex(-1), isFromArc(false), 
                        laserOpen(1), pOrigElement(nullptr), segInPolyIndex(-1) {}
};

// 图形节点
struct UniversalShapeNode {
    int index;
    CRectEx boundingBox;
    std::vector<BoundarySegment> segments;
    std::vector<int> adjacentShapes;
    bool visited;
    CDraw* pOrigShape;
    MxChain chain;
    
    UniversalShapeNode() : index(-1), visited(false), pOrigShape(nullptr) {}
};

// 获取段方向
static UniversalSegDir getUniversalSegDir(const MxPoint& ps, const MxPoint& pe, int tolerance = 10) {
    int dx = abs(pe.x() - ps.x());
    int dy = abs(pe.y() - ps.y());
    
    if (dy <= tolerance && dx > tolerance) {
        return USEG_DIR_HORIZONTAL;
    } else if (dx <= tolerance && dy > tolerance) {
        return USEG_DIR_VERTICAL;
    }
    return USEG_DIR_OBLIQUE;
}

// 计算段长度
static double calcSegmentLength(const MxPoint& ps, const MxPoint& pe) {
    double dx = pe.x() - ps.x();
    double dy = pe.y() - ps.y();
    return std::sqrt(dx * dx + dy * dy);
}

// 检查两点是否近似相等（使用容差）
static bool pointsNearEqual(const MxPoint& p1, const MxPoint& p2, int tolerance = 100) {
    int dx = abs(p1.x() - p2.x());
    int dy = abs(p1.y() - p2.y());
    return dx <= tolerance && dy <= tolerance;
}

// 检查两段是否共线重叠
static bool isCollinearOverlap(const BoundarySegment& seg1, const BoundarySegment& seg2, int tolerance) {
    // 圆弧段不参与共边检测
    if (seg1.isFromArc || seg2.isFromArc) {
        return false;
    }
    
    // 方向不同则不共线
    if (seg1.direction != seg2.direction) {
        return false;
    }
    
    // 斜向段不参与共边检测
    if (seg1.direction == USEG_DIR_OBLIQUE) {
        return false;
    }
    
    if (seg1.direction == USEG_DIR_HORIZONTAL) {
        // 水平段：检查 Y 坐标是否相近
        if (abs(seg1.ps.y() - seg2.ps.y()) > tolerance) {
            return false;
        }
        // 检查 X 范围是否重叠
        int min1 = std::min(seg1.ps.x(), seg1.pe.x());
        int max1 = std::max(seg1.ps.x(), seg1.pe.x());
        int min2 = std::min(seg2.ps.x(), seg2.pe.x());
        int max2 = std::max(seg2.ps.x(), seg2.pe.x());
        
        // 检查重叠（需要有足够的重叠长度）
        int overlapStart = std::max(min1, min2);
        int overlapEnd = std::min(max1, max2);
        int overlapLen = overlapEnd - overlapStart;
        
        // 重叠长度需要超过两段中较短段长度的一半
        int minLen = std::min(max1 - min1, max2 - min2);
        return overlapLen > minLen / 2 && overlapLen > tolerance;
    } 
    else if (seg1.direction == USEG_DIR_VERTICAL) {
        // 垂直段：检查 X 坐标是否相近
        if (abs(seg1.ps.x() - seg2.ps.x()) > tolerance) {
            return false;
        }
        // 检查 Y 范围是否重叠
        int min1 = std::min(seg1.ps.y(), seg1.pe.y());
        int max1 = std::max(seg1.ps.y(), seg1.pe.y());
        int min2 = std::min(seg2.ps.y(), seg2.pe.y());
        int max2 = std::max(seg2.ps.y(), seg2.pe.y());
        
        int overlapStart = std::max(min1, min2);
        int overlapEnd = std::min(max1, max2);
        int overlapLen = overlapEnd - overlapStart;
        
        int minLen = std::min(max1 - min1, max2 - min2);
        return overlapLen > minLen / 2 && overlapLen > tolerance;
    }
    
    return false;
}

// 将图形分解为边界段
static void decomposeToSegments(CDraw* pShape, std::vector<BoundarySegment>& segments, 
                                int shapeIndex, int arcSegmentCount) {
    if (!pShape) return;
    
    DCurves curves = GeoUtility::explode({pShape});
    
    int segIdx = 0;
    int chainEleIdx = 0;
    for (auto pCurve : curves) {
        if (!pCurve) continue;
        
        auto eleList = pCurve->GetEleList();
        for (auto pEle : eleList) {
            if (!pEle) continue;
            
            if (pEle->getElementType() == ELEMENT_POLYLINE) {
                auto pPoly = dynamic_cast<ElementPolyline*>(pEle);
                if (!pPoly) continue;
                
                int nPts = pPoly->GetPtListCount();
                if (nPts < 2) continue;
                
                // 为 polyline 的每个线段创建边界段
                for (int i = 0; i < nPts - 1; i++) {
                    MxPoint p1 = pPoly->GetPtListNode(i);
                    MxPoint p2 = pPoly->GetPtListNode(i + 1);
                    
                    // 跳过零长度段（闭合点）
                    if (pointsNearEqual(p1, p2, 10)) continue;
                    
                    BoundarySegment seg;
                    seg.shapeIndex = shapeIndex;
                    seg.ps = p1;
                    seg.pe = p2;
                    seg.direction = getUniversalSegDir(p1, p2);
                    seg.length = calcSegmentLength(p1, p2);
                    seg.isShared = false;
                    seg.pairedShapeIndex = -1;
                    seg.segmentIndex = segIdx++;
                    seg.chainElementIndex = chainEleIdx;
                    seg.isFromArc = false;
                    seg.laserOpen = pPoly->m_cLaserOpen;  // 保存原始微连信息
                    seg.pOrigElement = pEle;              // 保存原始元素指针
                    seg.segInPolyIndex = i;               // 保存段在polyline中的索引
                    segments.push_back(seg);
                }
                
                chainEleIdx++;
            } 
            else if (pEle->getElementType() == ELEMENT_ARC) {
                // 圆弧：只记录起点和终点，标记为圆弧段
                auto pArc = dynamic_cast<ElementArc*>(pEle);
                if (!pArc) continue;
                
                BoundarySegment seg;
                seg.shapeIndex = shapeIndex;
                seg.ps = pArc->GetFirstPoint();
                seg.pe = pArc->GetLastPoint();
                seg.direction = USEG_DIR_OBLIQUE;
                seg.length = pArc->getRadius() * std::abs(pArc->m_dAngleEnd - pArc->m_dAngleStart) * M_PI / 180.0;
                seg.isShared = false;
                seg.pairedShapeIndex = -1;
                seg.segmentIndex = segIdx++;
                seg.chainElementIndex = chainEleIdx;
                seg.isFromArc = true;
                seg.laserOpen = pArc->m_cLaserOpen;  // 保存原始微连信息
                seg.pOrigElement = pEle;             // 保存原始元素指针
                seg.segInPolyIndex = -1;             // 圆弧元素不需要polyline索引
                segments.push_back(seg);
                chainEleIdx++;
            }
        }
    }
}

// 检测共边关系
static void detectSharedEdges(std::vector<UniversalShapeNode>& nodes, int tolerance) {
    // 使用简单的双重循环检测共边（后续可优化为 R-tree）
    for (size_t i = 0; i < nodes.size(); i++) {
        for (auto& seg1 : nodes[i].segments) {
            if (seg1.isShared) continue;
            
            for (size_t j = i + 1; j < nodes.size(); j++) {
                for (auto& seg2 : nodes[j].segments) {
                    if (seg2.isShared) continue;
                    
                    if (isCollinearOverlap(seg1, seg2, tolerance)) {
                        seg1.isShared = true;
                        seg1.pairedShapeIndex = static_cast<int>(j);
                        seg2.isShared = true;
                        seg2.pairedShapeIndex = static_cast<int>(i);
                        
                        // 记录邻接关系
                        auto& adj1 = nodes[i].adjacentShapes;
                        auto& adj2 = nodes[j].adjacentShapes;
                        
                        if (std::find(adj1.begin(), adj1.end(), (int)j) == adj1.end()) {
                            adj1.push_back(static_cast<int>(j));
                        }
                        if (std::find(adj2.begin(), adj2.end(), (int)i) == adj2.end()) {
                            adj2.push_back(static_cast<int>(i));
                        }
                    }
                }
            }
        }
    }
}

// 生成C型蛇形路径
static void generateCSnakePath(std::vector<UniversalShapeNode>& nodes, std::vector<int>& pathOrder) {
    if (nodes.empty()) return;
    
    // 1. 按 Y 坐标分行
    std::map<int, std::vector<int>> rows;
    
    // 计算行容差（使用第一个图形的高度的一半）
    int rowTolerance = nodes[0].boundingBox.Height() / 2;
    if (rowTolerance < 1000) rowTolerance = 1000; // 至少 1mm
    
    for (size_t i = 0; i < nodes.size(); i++) {
        int cy = (nodes[i].boundingBox.Ymin + nodes[i].boundingBox.Ymax) / 2;
        int rowKey = cy / rowTolerance;
        rows[rowKey].push_back(static_cast<int>(i));
    }
    
    // 2. 收集行键并排序（从小到大，即从下到上或从上到下取决于坐标系）
    std::vector<int> rowKeys;
    for (const auto& kv : rows) {
        rowKeys.push_back(kv.first);
    }
    std::sort(rowKeys.begin(), rowKeys.end());
    
    // 3. 对每行内的元素按 X 排序
    for (int key : rowKeys) {
        std::sort(rows[key].begin(), rows[key].end(), 
            [&nodes](int a, int b) {
                return nodes[a].boundingBox.Xmin < nodes[b].boundingBox.Xmin;
            });
    }
    
    // 4. 生成蛇形路径
    for (size_t r = 0; r < rowKeys.size(); r++) {
        auto& row = rows[rowKeys[r]];
        if (r % 2 == 0) {
            // 偶数行：从左到右
            for (int idx : row) {
                pathOrder.push_back(idx);
            }
        } else {
            // 奇数行：从右到左
            for (int i = static_cast<int>(row.size()) - 1; i >= 0; i--) {
                pathOrder.push_back(row[i]);
            }
        }
    }
    
    LOG_INFO(QString("generateCSnakePath: %1 rows, %2 shapes")
        .arg(rowKeys.size()).arg(pathOrder.size()).toStdString());
}

// 将链转换为元素列表
static MxChain shapeToChain(CDraw* pShape) {
    MxChain chain;
    if (!pShape) return chain;
    
    DCurves curves = GeoUtility::explode({pShape});
    for (auto pCurve : curves) {
        if (!pCurve) continue;
        auto eleList = pCurve->GetEleList();
        for (auto pEle : eleList) {
            if (pEle) {
                chain.push_back(pEle);
            }
        }
    }
    return chain;
}

bool CoEdgeAlgo::calcUniversalCoEdge(QList<CDraw*>& shapes, QList<CDraw*>& paths, 
                                      const UniversalCoEdgeParam& param)
{
    LOG_INFO(QString("calcUniversalCoEdge: shapes.size = %1, tolerance = %2")
        .arg(shapes.size()).arg(param.tolerance).toStdString());
    
    if (shapes.empty()) {
        LOG_WARNING("shapes is empty in calcUniversalCoEdge");
        return false;
    }
    
    // 获取图层
    short nLayer = 6;
    if (shapes.size() > 0 && shapes[0]) {
        nLayer = shapes[0]->getLayer();
    }
    
    // 1. 构建图形节点
    std::vector<UniversalShapeNode> nodes;
    nodes.reserve(shapes.size());
    
    for (int i = 0; i < shapes.size(); i++) {
        CDraw* pShape = shapes[i];
        if (!pShape) continue;
        
        UniversalShapeNode node;
        node.index = i;
        node.pOrigShape = pShape;
        node.boundingBox = pShape->CalcRect();
        node.visited = false;
        node.chain = shapeToChain(pShape);
        
        // 分解为边界段（用于共边检测）
        decomposeToSegments(pShape, node.segments, i, param.arcSegmentCount);
        
        nodes.push_back(node);
    }
    
    if (nodes.empty()) {
        LOG_WARNING("No valid nodes created in calcUniversalCoEdge");
        return false;
    }
    
    LOG_INFO(QString("Created %1 shape nodes").arg(nodes.size()).toStdString());
    
    // 2. 检测共边关系
    detectSharedEdges(nodes, param.tolerance);
    
    // 统计共边信息
    int sharedCount = 0;
    for (const auto& node : nodes) {
        for (const auto& seg : node.segments) {
            if (seg.isShared) sharedCount++;
        }
    }
    LOG_INFO(QString("Detected %1 shared segments").arg(sharedCount).toStdString());
    
    // 如果没有检测到共边段，不创建共边群组
    if (sharedCount == 0) {
        LOG_WARNING("No shared edges detected, skipping co-edge group creation");
        return false;
    }
    
    // 3. 过滤出有共边关系的图形（只有与其他图形共边的才纳入共边组）
    std::vector<int> coEdgeShapeIndices;
    std::vector<int> nonCoEdgeShapeIndices;  // 没有共边关系的图形索引
    
    for (size_t i = 0; i < nodes.size(); i++) {
        // 检查该图形是否有至少一条共边段
        bool hasSharedEdge = !nodes[i].adjacentShapes.empty();
        if (hasSharedEdge) {
            coEdgeShapeIndices.push_back(static_cast<int>(i));
        } else {
            nonCoEdgeShapeIndices.push_back(static_cast<int>(i));
        }
    }
    
    LOG_INFO(QString("Filtered %1 shapes with shared edges, %2 shapes without shared edges")
        .arg(coEdgeShapeIndices.size()).arg(nonCoEdgeShapeIndices.size()).toStdString());
    
    // 如果没有图形有共边关系，返回失败
    if (coEdgeShapeIndices.empty()) {
        LOG_WARNING("No shapes with shared edges found, skipping co-edge group creation");
        return false;
    }
    
    // 3.5 检查非共边图形是否被某个具体的共边图形所包含
    // 一个图形只有在完全被某个具体的共边图形包围时才纳入共边组
    // 使用更严格的检查：中心点必须在共边图形内，并且有足够的边距
    std::vector<int> innerNonCoEdgeIndices;  // 被某个共边图形包含的非共边图形
    const int minMargin = 1000;  // 最小边距（1mm），用于排除边界情况
    
    for (int nonCoEdgeIdx : nonCoEdgeShapeIndices) {
        const CRectEx& shapeBox = nodes[nonCoEdgeIdx].boundingBox;
        bool isContainedByAnyCoEdgeShape = false;
        
        // 计算非共边图形的中心点
        int shapeCenterX = (shapeBox.Xmin + shapeBox.Xmax) / 2;
        int shapeCenterY = (shapeBox.Ymin + shapeBox.Ymax) / 2;
        
        // 检查是否被某个共边图形完全包含
        for (int coEdgeIdx : coEdgeShapeIndices) {
            const CRectEx& coEdgeBox = nodes[coEdgeIdx].boundingBox;
            
            // 严格检查：
            // 1. 非共边图形的中心点必须在共边图形的包围盒内
            // 2. 非共边图形必须完全在共边图形的包围盒内，并且有一定边距
            bool centerInside = (shapeCenterX > coEdgeBox.Xmin + minMargin && 
                                 shapeCenterX < coEdgeBox.Xmax - minMargin &&
                                 shapeCenterY > coEdgeBox.Ymin + minMargin && 
                                 shapeCenterY < coEdgeBox.Ymax - minMargin);
            
            bool fullyContained = (shapeBox.Xmin > coEdgeBox.Xmin + minMargin && 
                                   shapeBox.Xmax < coEdgeBox.Xmax - minMargin &&
                                   shapeBox.Ymin > coEdgeBox.Ymin + minMargin && 
                                   shapeBox.Ymax < coEdgeBox.Ymax - minMargin);
            
            if (centerInside && fullyContained) {
                // 这个非共边图形确实被某个具体的共边图形完全包含
                isContainedByAnyCoEdgeShape = true;
                LOG_INFO(QString("Non-coedge shape %1 (center: %2, %3) is contained by coedge shape %4, including in group")
                    .arg(nonCoEdgeIdx).arg(shapeCenterX).arg(shapeCenterY).arg(coEdgeIdx).toStdString());
                break;
            }
        }
        
        if (isContainedByAnyCoEdgeShape) {
            innerNonCoEdgeIndices.push_back(nonCoEdgeIdx);
        }
    }
    
    // 将在包围盒内的非共边图形添加到共边索引列表
    for (int idx : innerNonCoEdgeIndices) {
        coEdgeShapeIndices.push_back(idx);
        // 从非共边列表中移除
        auto it = std::find(nonCoEdgeShapeIndices.begin(), nonCoEdgeShapeIndices.end(), idx);
        if (it != nonCoEdgeShapeIndices.end()) {
            nonCoEdgeShapeIndices.erase(it);
        }
    }
    
    LOG_INFO(QString("After including inner shapes: %1 coedge shapes, %2 outer shapes")
        .arg(coEdgeShapeIndices.size()).arg(nonCoEdgeShapeIndices.size()).toStdString());
    
    // 4. 生成C型蛇形遍历路径（只针对有共边的图形）
    std::vector<int> pathOrder;
    if (param.useOptimizedPath) {
        // 创建一个只包含有共边图形的临时节点列表用于路径生成
        std::vector<UniversalShapeNode> filteredNodes;
        std::map<int, int> origToFiltered;  // 原始索引到过滤后索引的映射
        for (size_t i = 0; i < coEdgeShapeIndices.size(); i++) {
            int origIdx = coEdgeShapeIndices[i];
            filteredNodes.push_back(nodes[origIdx]);
            filteredNodes.back().index = static_cast<int>(i);  // 更新索引
            origToFiltered[origIdx] = static_cast<int>(i);
        }
        
        std::vector<int> filteredPathOrder;
        generateCSnakePath(filteredNodes, filteredPathOrder);
        
        // 将过滤后的路径索引转换回原始索引
        for (int filteredIdx : filteredPathOrder) {
            if (filteredIdx >= 0 && filteredIdx < static_cast<int>(coEdgeShapeIndices.size())) {
                pathOrder.push_back(coEdgeShapeIndices[filteredIdx]);
            }
        }
    } else {
        pathOrder = coEdgeShapeIndices;  // 直接使用过滤后的索引列表
    }
    
    LOG_INFO(QString("Path order generated with %1 items").arg(pathOrder.size()).toStdString());
    
    // 5. 跟踪已访问的形状
    std::set<int> visitedShapes;
    
    // 6. 生成切割路径组（包含共边图形和在共边区域内的图形）
    auto pGroup = new CGroup();
    pGroup->setDrawType(DRAWTYPE_GROUP);
    pGroup->setLayer(nLayer);
    pGroup->setGroupType(GT_COEDGE);
    
    // 将共边图形和内部图形加入原始列表
    QList<CDraw*> coEdgeOrigShapes;
    for (int idx : coEdgeShapeIndices) {
        if (idx >= 0 && idx < shapes.size()) {
            coEdgeOrigShapes.append(shapes[idx]);
        }
    }
    pGroup->setOrigList(coEdgeOrigShapes);
    pGroup->setGroupName("universal_coedge");
    
    MxPoint lastEndPt;
    bool hasLastPt = false;
    
    for (int idx : pathOrder) {
        if (idx < 0 || idx >= static_cast<int>(nodes.size())) continue;
        
        UniversalShapeNode& node = nodes[idx];
        if (node.chain.empty()) continue;
        
        // 构建需要跳过的线段索引集合（使用 segmentIndex）
        std::set<int> skipSegments;
        
        for (size_t s = 0; s < node.segments.size(); s++) {
            const auto& seg = node.segments[s];
            // 只跳过：1.是共边 2.配对图形已访问 3.不是圆弧段
            if (seg.isShared && seg.pairedShapeIndex >= 0 && !seg.isFromArc) {
                if (visitedShapes.count(seg.pairedShapeIndex) > 0) {
                    skipSegments.insert(seg.segmentIndex);
                }
            }
        }
        
        // 标记当前形状为已访问
        visitedShapes.insert(idx);
        
        auto pCurve = new Curve();
        short curLayer = node.pOrigShape ? node.pOrigShape->getLayer() : nLayer;
        auto strColor = CDraw::GetCadColor(curLayer).name();
        BusinessUtility::setGraphLayer(pCurve, curLayer);
        pCurve->SetDrawPen(strColor, curLayer);
        
        // 如果不需要跳过任何线段，直接使用原始图形
        if (skipSegments.empty()) {
            // 获取原始图形的起点用于空移
            MxPoint firstPt;
            if (node.chain[0]) {
                firstPt = node.chain[0]->GetFirstPoint();
            }
            
            // 添加空移路径
            if (hasLastPt && !pointsNearEqual(firstPt, lastEndPt, 100)) {
                auto pMovePoly = new ElementPolyline();
                pMovePoly->m_cLaserOpen = 0;
                pMovePoly->m_cEmptyMove = 1;
                pMovePoly->AddPoint(lastEndPt);
                pMovePoly->AddPoint(firstPt);
                pCurve->m_FastMoveList.append(pMovePoly);
            }
            
            // 直接复制原始元素到曲线，保留原始微连信息
            for (auto pEle : node.chain) {
                if (pEle) {
                    auto pClone = pEle->Clone();
                    if (pClone) {
                        // 保留原始元素的 m_cLaserOpen 值（微连信息）
                        // pClone->m_cLaserOpen 已经在 Clone() 中复制了原始值
                        pClone->m_cEmptyMove = 0;
                        pCurve->append(pClone);
                    }
                }
            }
            
            // 更新最后端点
            if (!node.chain.empty() && node.chain.back()) {
                lastEndPt = node.chain.back()->GetLastPoint();
                hasLastPt = true;
            }
        } else {
            // 需要跳过某些线段，按线段遍历
            // 找到第一个不需要跳过的线段作为起点
            int segCount = static_cast<int>(node.segments.size());
            int startSegIdx = 0;
            for (int s = 0; s < segCount; s++) {
                if (skipSegments.find(node.segments[s].segmentIndex) == skipSegments.end()) {
                    startSegIdx = s;
                    break;
                }
            }
            
            MxPoint firstPt = node.segments[startSegIdx].ps;
            
            // 添加空移路径到曲线开始前
            if (hasLastPt && !pointsNearEqual(firstPt, lastEndPt, 100)) {
                auto pMovePoly = new ElementPolyline();
                pMovePoly->m_cLaserOpen = 0;
                pMovePoly->m_cEmptyMove = 1;
                pMovePoly->AddPoint(lastEndPt);
                pMovePoly->AddPoint(firstPt);
                pCurve->m_FastMoveList.append(pMovePoly);
            }
            
            MxPoint prevEndPt;
            bool hasPrevPt = false;
            ElementPolyline* pCurrentPoly = nullptr;
            bool needNewCurve = false;  // 标记是否需要创建新的 Curve
            char currentPolyLaserOpen = 1;  // 追踪当前 polyline 的微连状态
            
            // 从startSegIdx开始遍历所有线段
            for (int offset = 0; offset < segCount; offset++) {
                int s = (startSegIdx + offset) % segCount;
                const auto& seg = node.segments[s];
                
                if (skipSegments.find(seg.segmentIndex) != skipSegments.end()) {
                    // 需要跳过此线段
                    // 如果当前有正在构建的 polyline，先保存它
                    if (pCurrentPoly && pCurrentPoly->GetPtListCount() > 1) {
                        pCurrentPoly->m_cLaserOpen = currentPolyLaserOpen;
                        pCurrentPoly->m_cEmptyMove = 0;
                        pCurve->append(pCurrentPoly);
                        pCurrentPoly = nullptr;
                        currentPolyLaserOpen = 1;  // 重置微连状态
                    }
                    needNewCurve = true;  // 下一个片段需要新的 Curve
                    continue;
                }
                
                // 检查是否需要创建新的 Curve（因为路径不连续）
                if (needNewCurve && hasPrevPt) {
                    // 保存当前 Curve
                    pCurve->CalcRect();
                    if (pCurve->GetEleList().size() > 0) {
                        pGroup->appendGroupItem(pCurve);
                        lastEndPt = prevEndPt;
                        hasLastPt = true;
                    } else {
                        delete pCurve;
                    }
                    
                    // 创建新的 Curve
                    pCurve = new Curve();
                    BusinessUtility::setGraphLayer(pCurve, curLayer);
                    pCurve->SetDrawPen(strColor, curLayer);
                    
                    // 添加空移到新 Curve
                    if (!pointsNearEqual(seg.ps, prevEndPt, 100)) {
                        auto pMovePoly = new ElementPolyline();
                        pMovePoly->m_cLaserOpen = 0;
                        pMovePoly->m_cEmptyMove = 1;
                        pMovePoly->AddPoint(prevEndPt);
                        pMovePoly->AddPoint(seg.ps);
                        pCurve->m_FastMoveList.append(pMovePoly);
                    }
                    
                    needNewCurve = false;
                }
                
                // 如果是圆弧段，需要从 chain 中找到对应的圆弧元素
                if (seg.isFromArc) {
                    // 先保存当前 polyline
                    if (pCurrentPoly && pCurrentPoly->GetPtListCount() > 1) {
                        pCurrentPoly->m_cLaserOpen = currentPolyLaserOpen;
                        pCurrentPoly->m_cEmptyMove = 0;
                        pCurve->append(pCurrentPoly);
                        pCurrentPoly = nullptr;
                        currentPolyLaserOpen = 1;  // 重置微连状态
                    }
                    
                    // 直接使用原始元素克隆，保留原始微连信息
                    if (seg.pOrigElement) {
                        auto pClone = seg.pOrigElement->Clone();
                        if (pClone) {
                            pClone->m_cEmptyMove = 0;
                            pCurve->append(pClone);
                        }
                    }
                    
                    prevEndPt = seg.pe;
                    hasPrevPt = true;
                } else {
                    // 直线段处理
                    // 检查是否可以直接克隆原始元素（单段polyline的情况）
                    bool canCloneOriginal = false;
                    if (seg.pOrigElement && seg.pOrigElement->getElementType() == ELEMENT_POLYLINE) {
                        auto pOrigPoly = dynamic_cast<ElementPolyline*>(seg.pOrigElement);
                        // 如果原始polyline只有2个点（单段），直接克隆
                        if (pOrigPoly && pOrigPoly->GetPtListCount() == 2) {
                            canCloneOriginal = true;
                        }
                    }
                    
                    if (canCloneOriginal) {
                        // 直接克隆原始单段polyline，保留所有属性包括微连
                        // 先保存当前正在构建的polyline
                        if (pCurrentPoly && pCurrentPoly->GetPtListCount() > 1) {
                            pCurrentPoly->m_cLaserOpen = currentPolyLaserOpen;
                            pCurrentPoly->m_cEmptyMove = 0;
                            pCurve->append(pCurrentPoly);
                            pCurrentPoly = nullptr;
                            currentPolyLaserOpen = 1;
                        } else if (pCurrentPoly) {
                            delete pCurrentPoly;
                            pCurrentPoly = nullptr;
                            currentPolyLaserOpen = 1;
                        }
                        
                        // 克隆原始元素
                        auto pClone = seg.pOrigElement->Clone();
                        if (pClone) {
                            pClone->m_cEmptyMove = 0;
                            pCurve->append(pClone);
                        }
                    } else {
                        // 多段polyline或无法克隆的情况，使用重建逻辑
                        // 添加到当前 polyline
                        if (!pCurrentPoly) {
                            pCurrentPoly = new ElementPolyline();
                            pCurrentPoly->AddPoint(seg.ps);
                            currentPolyLaserOpen = seg.laserOpen;  // 初始化微连状态
                        } else if (hasPrevPt && !pointsNearEqual(seg.ps, prevEndPt, 100)) {
                            // 与前一个点不连续，保存当前 polyline 并开始新的
                            if (pCurrentPoly->GetPtListCount() > 1) {
                                pCurrentPoly->m_cLaserOpen = currentPolyLaserOpen;
                                pCurrentPoly->m_cEmptyMove = 0;
                                pCurve->append(pCurrentPoly);
                            } else {
                                delete pCurrentPoly;
                            }
                            pCurrentPoly = new ElementPolyline();
                            pCurrentPoly->AddPoint(seg.ps);
                            currentPolyLaserOpen = seg.laserOpen;  // 重置微连状态
                        } else {
                            // 如果当前线段是微连的，则整个 polyline 保持微连状态
                            if (seg.laserOpen == 0) {
                                currentPolyLaserOpen = 0;
                            }
                        }
                        pCurrentPoly->AddPoint(seg.pe);
                    }
                    
                    prevEndPt = seg.pe;
                    hasPrevPt = true;
                }
            }
            
            // 保存最后的 polyline
            if (pCurrentPoly && pCurrentPoly->GetPtListCount() > 1) {
                pCurrentPoly->m_cLaserOpen = currentPolyLaserOpen;
                pCurrentPoly->m_cEmptyMove = 0;
                pCurve->append(pCurrentPoly);
            } else if (pCurrentPoly) {
                delete pCurrentPoly;
            }
            
            if (hasPrevPt) {
                lastEndPt = prevEndPt;
                hasLastPt = true;
            }
        }
        
        pCurve->CalcRect();
        if (pCurve->GetEleList().size() > 0) {
            pGroup->appendGroupItem(pCurve);
        } else {
            delete pCurve;
        }
    }
    
    // 7. 将外部的非共边图形添加到paths中（保留它们不被删除）
    // 只有在共边区域外部的图形才添加到paths中，内部的已经被纳入共边组
    for (int idx : nonCoEdgeShapeIndices) {
        if (idx >= 0 && idx < shapes.size()) {
            // 这个图形在共边区域外部，直接添加到paths中
            paths.append(shapes[idx]);
            LOG_INFO(QString("Added outer non-coedge shape %1 to paths").arg(idx).toStdString());
        }
    }
    
    if (pGroup->getGroupList().size() > 0) {
        paths.append(pGroup);
        LOG_INFO(QString("calcUniversalCoEdge completed, generated %1 curves, %2 shapes in group, %3 outer shapes preserved")
            .arg(pGroup->getGroupList().size())
            .arg(coEdgeShapeIndices.size())
            .arg(nonCoEdgeShapeIndices.size()).toStdString());
        return true;
    }
    
    delete pGroup;
    return false;
}

bool CoEdgeAlgo::clearCoEdge(CDraw* pShape)
{
    if (!pShape)
    {
        return false;
    }

    auto pGroup = dynamic_cast<CGroup*>(pShape);

    if (!pGroup)
    {
        return false;
    }

    if (pGroup->getGroupType() != GT_COEDGE)
    {
        return false;
    }

    auto origList = pGroup->getOrigList();
    if (origList.empty())
    {
        return false;
    }

    auto items = pGroup->getGroupList();
    for (auto item : items)
    {
        delete item;
        item = nullptr;
    }

    pGroup->setGroupList(pGroup->getOrigList());
    pGroup->clearOrigList();
    pGroup->setGroupType(GT_NONE);

    return true;
}

void CoEdgeAlgoImpl::setDrawList(DrawList& drawList)
{
    m_drawList = drawList;
}

bool CoEdgeAlgoImpl::collectEdges()
{
    // 1. explode to curves
    DCurves drawList = GeoUtility::explode(m_drawList);

    // 2. curve -> element edge -> component edge
    for (auto pDraw : drawList)
    {
        MxChain chain;
        curveToChain(pDraw, chain);

        m_chains.push_back(chain);
    }

#if 0
    buildSearchTree();

    qDebug() << "curve amount : " << drawList.size() << "--";
    qDebug() << "comp edge amount : " << m_compEdgeSet.size() << "--";

    // 3. break collinear edges; delete them; add split edges
    cleanData();
#endif

    return true;
}

bool CoEdgeAlgoImpl::buildSearchTree()
{
    for (const auto pCompEdge : m_compEdgeSet)
    {
        addOneSegToTree(pCompEdge);
    }

    //qDebug() << "tree size : " << m_edgeTree.Count() << "--";

    return true;
}

bool CoEdgeAlgoImpl::calcMinContour()
{
    ComponentVec componentVec;

    for (auto pCompEdge : m_compEdgeSet)
    {
        if (pCompEdge->bWalked && !pCompEdge->bCoEdge)
        {
            continue;
        }

        ComponentContour contour{ pCompEdge };

#if 0
        auto startPt = pCompEdge->pEdge->GetQpt1();
        bool ok = findNextEdge(contour, startPt, pCompEdge);

        {
            std::vector<std::vector<CompEdge*>> chains;
            findInnerChain(contour, chains);

            ComponentLoops component;
            component.push_back(contour);
            if (chains.size() > 0)
            {
                component.insert(component.end(), chains.begin(), chains.end());
            }

            componentVec.push_back(component);
        }
#endif
    }

    return true;
}

void CoEdgeAlgoImpl::findRectChains(MxChains& rectChains, Rects& rects)
{
    for (auto chain : m_chains)
    {
        if (chain.empty())
        {
            continue;
        }

        if (chain.size() == 1)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(chain[0]);
            if (!pPolyline)
            {
                continue;
            }

            int nPt = pPolyline->GetPtListCount();
            if (nPt != 5)
            {
                continue;
            }

            int w = 0;
            int h = 0;
            if (GeoUtility::isPolyRect(pPolyline, w, h))
            {
                double minPt[2] = { 0, 0 };
                double maxPt[2] = { 0, 0 };
                if (getPolyMinMax(pPolyline, minPt, maxPt))
                {
                    rectChains.push_back(chain);

                    CRectEx rect;
                    rect.Xmin = static_cast<int>(minPt[0]);
                    rect.Ymin = static_cast<int>(minPt[1]);
                    rect.Xmax = static_cast<int>(maxPt[0]);
                    rect.Ymax = static_cast<int>(maxPt[1]);

                    rects.push_back(rect);
                }
            }
        }
        else
        {
            if (isChainRect(chain))
            {
                CRectEx rect = calcChainRect(chain);

                rectChains.push_back(chain);
                rects.push_back(rect);
            }
        }
    }
}

void CoEdgeAlgoImpl::findBiggestTouchingRectChains(MxChains& rectChains, Rects& rects, MxChains& touchingChains)
{
    IdxChains idxChains;
    int index = 0;

    set<int> wSet;
    set<int> hSet;
    for (int i = 0; i < rectChains.size(); i++)
    {
        auto& chain = rectChains[i];
        auto& rect = rects[i];

        ChainWithIndex idxChain;
        idxChain.chain = chain;
        idxChain.rect = rect;
        idxChain.index = index;

        int w = rect.Width();
        int h = rect.Height();
        wSet.insert(w);
        hSet.insert(h);

        idxChains.push_back(idxChain);

        index++;
    }

    if (wSet.empty() || hSet.empty())
    {
        return;
    }

    std::vector<int> wVec = { wSet.begin(), wSet.end() };
    std::vector<int> hVec = { hSet.begin(), hSet.end() };
    auto minMaxWVal = std::minmax_element(begin(wVec), end(wVec));
    auto minMaxHVal = std::minmax_element(begin(hVec), end(hVec));
    int maxW = *minMaxWVal.second;
    int maxH = *minMaxHVal.second;

    MxChains biggestChains;

    int tol = 2;
    for (int i = 0; i < rectChains.size(); i++)
    {
        auto& rect = rects[i];
        int w = rect.Width();
        int h = rect.Height();
        if (abs(w - maxW) > tol || abs(h - maxH) > tol)
        {
            continue;
        }

        auto& chain = rectChains[i];

        biggestChains.push_back(chain);
    }

    if (!GeoUtility::isCoEdgeMatrix(biggestChains))
    {
        return;
    }

    touchingChains = biggestChains;
}

void CoEdgeAlgoImpl::findInnerChains(MxChain& rectChain, MxChains& innerChains)
{
    CRectEx contourBox = calcChainRect(rectChain);
    int s1 = static_cast<int>(rectChain.size());

    for (auto chain : m_chains)
    {
        if (chain.empty())
        {
            continue;
        }
        CRectEx innerBox = calcChainRect(chain);

        if (!GeoUtility::isStrictInclude(contourBox, innerBox))
        {
            continue;
        }

        // TODO filter rect chains

        if (isChainInRectSimple(contourBox, chain))
        {
            int s2 = static_cast<int>(chain.size());
            if (s1 == 1 && s1 == s2)
            {
                if (rectChain[0] == chain[0])
                {
                    continue;
                }
            }

            innerChains.push_back(chain);
        }
    }
}

void CoEdgeAlgoImpl::makeRectComponents()
{
    MxChains rectChains;
    Rects rects;
    findRectChains(rectChains, rects);

    MxChains touchingChains;
    findBiggestTouchingRectChains(rectChains, rects, touchingChains);

    for (auto rectChain : touchingChains)
    {
        MxChains innerChains;

        // don't check outer contour any more.

        // find inner chains / holes
        findInnerChains(rectChain, innerChains);

        MxComponent component;
        component.push_back(rectChain);
        component.insert(component.end(), innerChains.begin(), innerChains.end());
        m_components.push_back(component);
    }

    if (m_components.empty())
    {
        auto qVec = m_drawList.toVector();
        auto shapes = qVec.toStdVector();
        std::vector<ElePolyPtr> polys;

        if (GeoUtility::isCoEdgeMatrix(shapes, polys))
        {
            for (auto& poly : polys)
            {
                MxComponent component;
                MxChain rectChain;
                rectChain.push_back(poly);
                component.push_back(rectChain);

                m_components.push_back(component);
            }
        }
    }
}

bool CoEdgeAlgoImpl::isChainRect(const MxChain& chain)
{
    if (chain.empty())
    {
        return false;
    }

    auto fpOfChain = chain.at(0)->GetFirstPoint();
    auto lastPt = fpOfChain;

    for (auto edge : chain)
    {
        auto pPolyline = dynamic_cast<ElementPolyline*>(edge);
        if (!pPolyline)
        {
            return false;
        }

        auto fp = pPolyline->GetFirstPoint();

        if (!GeoUtility::samePoint(lastPt, fp))
        {
            return false;
        }

        lastPt = pPolyline->GetLastPoint();
    }

    CRectEx rect = calcChainRect(chain);

    int minX = rect.Xmin;
    int maxX = rect.Xmax;
    int minY = rect.Ymin;
    int maxY = rect.Ymax;

    int tol = g_tol_5;
    for (auto edge : chain)
    {
        auto pPolyline = dynamic_cast<ElementPolyline*>(edge);
        if (!pPolyline)
        {
            return false;
        }

        auto pts = pPolyline->GetPts();
        for (auto& pt : pts)
        {
            int x = pt.x();
            int y = pt.y();

            if (abs(x - minX) < tol || abs(x - maxX) < tol)
            {
                if (y >= minY && y <= maxY)
                {
                    continue;
                }
            }

            if (abs(y - minY) < tol || abs(y - maxY) < tol)
            {
                if (x >= minX && x <= maxX)
                {
                    continue;
                }
            }

            return false;
        }
    }

    return true;
}

void CoEdgeAlgoImpl::makeStrategy()
{
    auto type = getPathType();
    bool bFull = isFullRectMatrix(m_components);

    if (type == CE_STYLE_C_SNAKE || !bFull)
    {
        if (bFull)
        {
            m_walkStrategy = std::make_shared<FullMatrixCWalkStrategy>();
        }
        else
        {
            m_walkStrategy = std::make_shared<RectsWalkStrategy>();
        }
    }
    else if (type == CE_STYLE_ORTH)
    {
        m_walkStrategy = std::make_shared<FullMatrixOrthogonalWalkStrategy>();
    }
    else if (type == CE_STYLE_OUT_FIRST)
    {
        m_walkStrategy = std::make_shared<FullMatrixOutFirstWalkStrategy>();
    }
    else if (type == CE_STYLE_OUT_LAST)
    {
        m_walkStrategy = std::make_shared<FullMatrixOutLastWalkStrategy>();
    }
    else if (type == CE_STYLE_INDIVIDUAL_SNAKE)
    {
        m_walkStrategy = std::make_shared<FullMatrixIndividualSnakeWalkStrategy>();
    }
    else if (type == CE_STYLE_INDIVIDUAL_LADDER)
    {
        m_walkStrategy = std::make_shared<FullMatrixIndividualLadderWalkStrategy>();
    }

    if (m_walkStrategy)
    {
        m_walkStrategy->setOverCut(m_bOverCut);
        m_walkStrategy->setOverCutLen(m_overCutLen);
    }
}

bool CoEdgeAlgoImpl::walk()
{
    makeStrategy();

    if (!m_walkStrategy)
    {
        return false;
    }

    m_walkStrategy->setStartPos(m_pos);
    m_walkStrategy->setPathType(m_type);
    m_walkStrategy->walk(m_components);

    return true;
}

bool CoEdgeAlgoImpl::calcShadow(const CLineEx* const pEdge1,
    const CLineEx* const pEdge2,
    CLineEx* pShadowSeg)
{
    //int tol = 1;
    MxPoint shadowPt1;
    MxPoint shadowPt2;

#if 0
    auto ptOnLand = pEdge2->pt1;
    if (GeoUtility::isVertical(pEdge2, tol))
    {
        calcShadowOrthogonal(pEdge1, ptOnLand, SEG_DIR_VERTICAL, shadowPt1, shadowPt2);
        pShadowSeg->pt1 = shadowPt1;
        pShadowSeg->pt2 = shadowPt2;
        return true;
    }
    else if (GeoUtility::isHorizontal(pEdge2, tol))
    {
        calcShadowOrthogonal(pEdge1, ptOnLand, SEG_DIR_HORIZONTAL, shadowPt1,
            shadowPt2);
        pShadowSeg->pt1 = shadowPt1;
        pShadowSeg->pt2 = shadowPt2;
        return true;
    }
    else
    {
        // TODO
        //  SEG_DIR_OBLIQUE,
    }
#endif

    return false;
}

bool CoEdgeAlgoImpl::calcShadow(MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22, MxPoint& p1, MxPoint& p2)
{
    return true;
}

bool CoEdgeAlgoImpl::calcShadowOrthogonal(CLineEx* const pEdge,
    MxPoint& pt, SegDir dir,
    MxPoint& shadowPt1,
    MxPoint& shadowPt2)
{
    auto p1 = GeoUtility::getLinePs(pEdge);
    auto p2 = GeoUtility::getLinePe(pEdge);

    if (dir == SEG_DIR_VERTICAL)
    {
        shadowPt1.setX(pt.x());
        shadowPt1.setY(p1.y());

        shadowPt2.setX(pt.x());
        shadowPt2.setY(p2.y());
    }
    else if (dir == SEG_DIR_HORIZONTAL)
    {
        shadowPt1.setX(p1.x());
        shadowPt1.setY(pt.y());

        shadowPt2.setX(p2.x());
        shadowPt2.setY(pt.y());
    }

    return true;
}

bool CoEdgeAlgoImpl::calcShadowOrthogonal(SegDir dir, MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22,
    MxPoint& p1, MxPoint& p2)
{
    if (dir == SEG_DIR_VERTICAL)
    {
        //p1.x = pt.x;
        //p1.y = p1.y;

        //p2.x = pt.x;
        //p2.y = p2.y;
    }

    return true;
}

// precondition: pEdge1 & pEdge2 are on the same line
CoEdgeRel CoEdgeAlgoImpl::splitOverlapSegs(const CLineEx* const pEdge1,
    const CLineEx* const pEdge2, SegDir dir,
    vector<CLineEx*>& edges)
{
    CoEdgeRel rel = CO_EDGE_REL_SEPARATE;
    std::vector<int> vals;

    if (dir == SEG_DIR_VERTICAL)
    {
        int minY1;
        int maxY1;
        int minY2;
        int maxY2;
        getMinMax(pEdge1, false, minY1, maxY1);
        getMinMax(pEdge2, false, minY2, maxY2);

        if (CO_EDGE_REL_SEPARATE != calcRangeOverlap(minY1, maxY1, minY2, maxY2, vals))
        {
            // pEdge->pt1.x = pEdge1->pt1.x;
            // pEdge->pt2.x = pEdge1->pt1.x;

            // pEdge->pt1.y = start;
            // pEdge->pt2.y = end;
            return rel;
        }
    }
    else if (dir == SEG_DIR_HORIZONTAL)
    {
        int minX1;
        int maxX1;
        int minX2;
        int maxX2;
        getMinMax(pEdge1, true, minX1, maxX1);
        getMinMax(pEdge2, true, minX2, maxX2);

        if (CO_EDGE_REL_SEPARATE != calcRangeOverlap(minX1, maxX1, minX2, maxX2, vals))
        {
            // pEdge->pt1.y = pEdge1->pt1.y;
            // pEdge->pt2.y = pEdge1->pt1.y;

            // pEdge->pt1.x = start;
            // pEdge->pt2.x = end;
            return rel;
        }
    }
    else
    {
    }

    return rel;
}

CoEdgeRel CoEdgeAlgoImpl::splitOverlapSegs(SegDir dir, MxPoint& p11, MxPoint& p12, MxPoint& p21, MxPoint& p22,
    MxPoints& pts)
{
    CoEdgeRel rel = CO_EDGE_REL_SEPARATE;
    std::vector<int> vals;

    if (dir == SEG_DIR_VERTICAL)
    {
        //int x11 = p11.x();
        int y11 = p11.y();
        //int x12 = p12.x();
        int y12 = p12.y();

        //int x21 = p21.x();
        int y21 = p21.y();
        //int x22 = p22.x();
        int y22 = p22.y();

        int minY1 = std::min(y11, y12);
        int maxY1 = std::max(y11, y12);
        int minY2 = std::min(y21, y22);
        int maxY2 = std::max(y21, y22);

        if (CO_EDGE_REL_SEPARATE != calcRangeOverlap(minY1, maxY1, minY2, maxY2, vals))
        {
            // pEdge->pt1.x = pEdge1->pt1.x;
            // pEdge->pt2.x = pEdge1->pt1.x;

            // pEdge->pt1.y = start;
            // pEdge->pt2.y = end;
            return rel;
        }
    }

    return rel;
}

void CoEdgeAlgoImpl::getMinMax(const CLineEx* pEdge, bool byX, int& minVal, int& maxVal)
{
#if 0
    auto& p1 = pEdge->pt1;
    auto& p2 = pEdge->pt2;

    if (byX)
    {
        minVal = std::min(p1.x, p2.x);
        maxVal = std::max(p1.x, p2.x);
        return;
    }
    else
    {
        minVal = std::min(p1.y, p2.y);
        maxVal = std::max(p1.y, p2.y);
        return;
    }
#endif
}

CoEdgeRel CoEdgeAlgoImpl::calcRangeOverlap(int start1, int end1, int start2, int end2, std::vector<int>& vals)
{
    int start;
    int end;
    CoEdgeRel rel = CO_EDGE_REL_SEPARATE;

    if (start1 > end2 || start2 > end1)
    {
        return rel;
    }

    if (start1 >= start2 && start1 <= end2)
    {
        start = start1;
    }
    else if (start2 >= start1 && start2 <= end1)
    {
        start = start2;
    }
    else
    {
        return rel;
    }

    if (end1 >= start2 && end1 <= end2)
    {
        end = end1;
    }
    else if (end2 >= start1 && end2 <= end1)
    {
        end = end2;
    }
    else
    {
        return rel;
    }

    return rel;
}

void CoEdgeAlgoImpl::curveToCompEdge(Curve* pCurve)
{
    // ELEMENT_Ellipse
    // ELEMENT_CIRCLE
    // ELEMENT_ARC

    int nLen = pCurve->GetEleListCount();
    for (int i = 0; i < nLen; i++)
        //    for (auto pEleCurve : pCurve->m_ElementList)
    {
        auto pEleCurve = pCurve->GetEleListNode(i);
        if (pEleCurve->getElementType() == ELEMENT_POLYLINE)
        {
            auto pPolyline = dynamic_cast<ElementPolyline*>(pEleCurve);
            if (pPolyline)
            {
                int nCount = pPolyline->GetPtListCount();
                for (int j = 0; j < nCount - 1; j++)
                {
                    MxPoint p1 = pPolyline->GetPtListNode(j);
                    MxPoint p2 = pPolyline->GetPtListNode(j + 1);

                    auto pLine = new CLineEx(p1.toPoint(), p2.toPoint());

                    auto pCompEdge = new CompEdge();
                    pCompEdge->pEdge = pLine;
                    printCompEdge(pCompEdge);

                    m_edges.insert(pLine);

                    // Element is present in the set, so it is coedge
                    auto iter = m_compEdgeSet.find(pCompEdge);
                    if (iter != m_compEdgeSet.end())
                    {
                        m_compEdgeSet.erase(pCompEdge);
                        // TODO
                        // delete *iter;

                        pCompEdge->bCoEdge = true;
                    }

                    m_compEdgeSet.insert(pCompEdge);

                    tryAddSeg(p1, p2);
                }
            }
        }

#if 0
        // if(pEleCurve->getElementType() == ELEMENT_CIRCLE || pEleCurve->getElementType() == ELEMENT_ARC)
        if (0)
        {
            EleCirClePtr pCircle = dynamic_cast<EleCirClePtr>(pEleCurve);
            if (pCircle)
            {
                auto pCompEdge = new CompEdge();

                double r = pCircle->d / 2;
                SDPoint  center;
                center.x = r + pCircle->m_x;
                center.y = r + pCircle->m_y;
                SDPoint  start;
                start.x = center.x + r;
                start.y = center.y;
                SDPoint  end = start;
                bool ccw = true;

                auto pArc = new GArc(start, end, center, r, ccw);
                // pCompEdge ->pEdge = pArc;

                m_edges.insert(pArc);
                m_compEdgeSet.insert(pCompEdge);
            }

            continue;
        }
#endif

        // if(pEleCurve->getElementType() == ELEMENT_ARC)
        //{
        //     continue;
        // }
    }
}

void CoEdgeAlgoImpl::curveToChain(Curve* pCurve, MxChain& chain)
{
    int nLen = pCurve->GetEleListCount();
    for (int i = 0; i < nLen; i++)
    {
        auto pEle = pCurve->GetEleListNode(i);
        chain.push_back(pEle);
    }
}

bool CoEdgeAlgoImpl::findMaxAngleEdge(CompEdge* pCompEdge, std::vector<CompEdge*>& nearEdges, CompEdge** ppNextEdge)
{
    if (nearEdges.size() == 1)
    {
        *ppNextEdge = nearEdges[0];
        return true;
    }

#if 0
    auto ps1 = pCompEdge->pEdge->GetQpt1();
    auto pe1 = pCompEdge->pEdge->GetQpt2();
    int vec1X = pe1.x() - ps1.x();
    int vec1Y = pe1.y() - ps1.y();

    double maxAngle = 0;
    for (auto pNearEdge : nearEdges)
    {
        auto ps2 = pNearEdge->pEdge->GetQpt1();
        auto pe2 = pNearEdge->pEdge->GetQpt2();
        int vec2X;
        int vec2Y;

        bool bSame = GeoUtility::samePoint(pe1, ps2);
        if (bSame)
        {
            vec2X = pe2.x() - ps2.x();
            vec2Y = pe2.y() - ps2.y();
        }
        else
        {
            vec2X = ps2.x() - pe2.x();
            vec2Y = ps2.y() - pe2.y();
        }

        double angle = GeoUtility::calcVecAngle(vec1X, vec1Y, vec2X, vec2Y);
        if (angle > maxAngle)
        {
            maxAngle = angle;
            *ppNextEdge = pNearEdge;
        }
    }

    if (abs(maxAngle) > 0)
    {
        return true;
    }
#endif

    return false;
}

bool CoEdgeAlgoImpl::selectNextEdge(CompEdge* pCompEdge, std::vector<CompEdge*>& nearEdges, int currentContourSize,
    CompEdge** ppNextEdge)
{
    if (!pCompEdge || !pCompEdge->pEdge || nearEdges.empty())
    {
        return false;
    }

#if 0
    if (1)
    {
        qDebug() << "edge1: ";
        printCompEdge(pCompEdge);
        qDebug() << "edge2: ";
        printCompEdge(nearEdges[0]);
    }
#endif

    if (nearEdges.size() == 1 && currentContourSize > 1)
    {
        *ppNextEdge = nearEdges[0];
        return true;
    }

    std::vector<CompEdge*> leftEdges;
    std::vector<CompEdge*> rightEdges;

    for (auto pNearEdge : nearEdges)
    {
        MxPoint farPt = findFarPt(pCompEdge, pNearEdge);
        int x = farPt.x();
        int y = farPt.y();

        if (qPtOnLineRight(x, y, pCompEdge))
        {
            rightEdges.push_back(pNearEdge);
        }
        else
        {
            leftEdges.push_back(pNearEdge);
        }
    }

    //int nLeft = static_cast<int>(leftEdges.size());
    int nRight = static_cast<int>(rightEdges.size());

    if (currentContourSize == 1 && nRight == 0)
    {
        return false;
    }

    auto& candidateEdges = (nRight > 0) ? rightEdges : leftEdges;

    if (findMaxAngleEdge(pCompEdge, candidateEdges, ppNextEdge))
    {
        return true;
    }

    return false;
}

SegDir CoEdgeAlgoImpl::getSegDir(CLineEx* pEdge, int tol)
{
    SegDir segDir = SEG_DIR_OBLIQUE;

#if 0
    auto p1 = pEdge->GetQpt1();
    auto p2 = pEdge->GetQpt2();
    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();

    if (abs(x1 - x2) < tol)
    {
        segDir = SEG_DIR_VERTICAL;
    }
    else if (abs(y1 - y2) < tol)
    {
        segDir = SEG_DIR_HORIZONTAL;
    }
#endif

    return segDir;
}

ParalllelSegRel CoEdgeAlgoImpl::getParallelRel(CLineEx* pEdge1, CLineEx* pEdge2, int tol)
{
#if 0
    auto p11 = pEdge1->GetQpt1();
    auto p12 = pEdge1->GetQpt2();
    auto p21 = pEdge2->GetQpt1();
    auto p22 = pEdge2->GetQpt2();
    int x11 = p11.x();
    int x12 = p12.x();
    int x21 = p21.x();
    int x22 = p22.x();

    if (abs(x11 - x12) < tol && abs(x21 - x22) < tol)
    {
        if (abs(x11 - x22) < tol)
        {
            return REL_COLLLINEAR;
        }
        else
        {
            return REL_PARALLEL;
        }
    }

    int y11 = p11.y();
    int y12 = p12.y();
    int y21 = p21.y();
    int y22 = p22.y();
    if (abs(y11 - y12) < tol && abs(y21 - y22) < tol)
    {
        if (abs(y11 - y22) < tol)
        {
            return REL_COLLLINEAR;
        }
        else
        {
            return REL_PARALLEL;
        }
    }
#endif

    return REL_OTHER;
}

bool CoEdgeAlgoImpl::tryDelSeg(CompEdge* pEdge)
{
    double minVal[2] = { 0, 0 };
    double maxVal[2] = { 0, 0 };

#if 0
    m_edgeTree.Remove(minVal, maxVal, pEdge);
#endif

    m_compEdgeSet.erase(pEdge);
    m_edges.erase(pEdge->pEdge);
    return false;
}

bool CoEdgeAlgoImpl::tryAddSeg(CompEdge* pEdge)
{
    m_edges.insert(pEdge);
    // m_compEdgeSet.insert(pCompEdge);
    // m_edgeTree.Insert(minPt, maxPt, pCompEdge);
    return false;
}

bool CoEdgeAlgoImpl::tryAddSeg(MxPoint pt1, MxPoint pt2)
{
#if 0
    auto iter = m_qPointSet.find(pt1);
    if (iter != m_qPointSet.end())
    {
        m_qPointSet.insert(pt1);

        std::vector<MxPoint> adjPts{ pt2 };
        m_adjacentPtMap.insert({ pt1, adjPts });
    }
    else
    {
        m_adjacentPtMap[pt1].push_back(pt2);
    }
#endif
    return true;
}

void CoEdgeAlgoImpl::addOneSegToTree(CompEdge* pCompEdge)
{
    double margin = 2 * 1.0;

    double minPt[2] = { 0, 0 };
    double maxPt[2] = { 0, 0 };
    getSegMinMax(pCompEdge, minPt, maxPt, margin);

#if 0
    m_edgeTree.Insert(minPt, maxPt, pCompEdge);
#endif
}

// break collinear lines;
// extend near line to intersection;
void CoEdgeAlgoImpl::cleanData()
{
    double margin = 2.0;

    for (auto pCompEdge : m_compEdgeSet)
    {
        CLineEx* pEdge1 = pCompEdge->pEdge;
        SegDir dir1 = getSegDir(pEdge1);

        double minPt[2];
        double maxPt[2];
        getSegMinMax(pCompEdge, minPt, maxPt, margin);
        std::vector<CompEdge*> nearShapes = getNearEdges(pCompEdge, minPt, maxPt);

        for (auto pCompEdge2 : nearShapes)
        {
            CLineEx* pEdge2 = pCompEdge2->pEdge;
            SegDir dir2 = getSegDir(pEdge2);

            if ((dir1 == SEG_DIR_VERTICAL && dir2 != SEG_DIR_VERTICAL) || (dir1 == SEG_DIR_HORIZONTAL && dir2 !=
                SEG_DIR_HORIZONTAL))
            {
                continue;
            } // TODO

            if (REL_COLLLINEAR != getParallelRel(pEdge1, pEdge2))
            {
                continue;
            }

            vector<CLineEx*> splitEdges;
            CoEdgeRel coEdgeRel = splitOverlapSegs(pEdge1, pEdge2, dir1, splitEdges);

            if (coEdgeRel == CO_EDGE_REL_IN)
            {
                double oldMin[2] = { 0, 0 };
                double oldMax[2] = { 0, 0 };
                // Search CLineEx * and remove CompEdge* that contains it.
                // TODO
                CompEdge* e;
                // search

#if 0
                m_edgeTree.Remove(oldMin, oldMax, e);
#endif
                m_compEdgeSet.erase(e);
                m_edges.erase(pEdge2);

                for (auto pSplitEdge : splitEdges)
                {
                    m_edges.insert(pSplitEdge);
                    // m_compEdgeSet.insert(pCompEdge);
                    // m_edgeTree.Insert(minPt, maxPt, pCompEdge);
                }
            }
            else if (coEdgeRel == CO_EDGE_REL_CONTAIN)
            {
                m_edges.erase(pEdge1);
                for (auto pSplitEdge : splitEdges)
                {
                    m_edges.insert(pSplitEdge);
                }
            }
            // CO_EDGE_REL_OVERLAP,
            else if (coEdgeRel == CO_EDGE_REL_PARTIAL_OVERLAP)
            {
                m_edges.erase(pEdge1);
                m_edges.erase(pEdge2);
                for (auto pSplitEdge : splitEdges)
                {
                    m_edges.insert(pSplitEdge);
                }
            }
        }
    }
}

std::vector<CompEdge*> CoEdgeAlgoImpl::getNearEdges(CompEdge* pCompEdge, double minPt[2], double maxPt[2])
{
    std::vector<CompEdge*> nearShapes;

    auto visitor = [&nearShapes, pCompEdge](CompEdge* pEdgeStored)
        {
            if (pEdgeStored != pCompEdge) { nearShapes.push_back(pEdgeStored); }
            return true;
        };
#if 0
    m_edgeTree.Search(minPt, maxPt, visitor);
#endif

    return nearShapes;
}

void CoEdgeAlgoImpl::getSegMinMax(CompEdge* pCompEdge, double minPt[2], double maxPt[2], double margin)
{
    getSegMinMax(pCompEdge->pEdge, minPt, maxPt, margin);
}

void CoEdgeAlgoImpl::getSegMinMax(CLineEx* pEdge, double minPt[2], double maxPt[2], double margin)
{
#if 0
    auto p1 = pEdge->GetQpt1();
    auto p2 = pEdge->GetQpt2();
    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();
    double minX = std::min(x1, x2);
    double maxX = std::max(x1, x2);
    double minY = std::min(y1, y2);
    double maxY = std::max(y1, y2);

    minPt[0] = minX - margin;
    minPt[1] = minY - margin;
    maxPt[0] = maxX + margin;
    maxPt[1] = maxY + margin;
#endif
}

void CoEdgeAlgoImpl::getQPtMinMax(MxPoint pt, double minPt[2], double maxPt[2], double margin)
{
    int x = pt.x();
    int y = pt.y();
    double minX = x - margin;
    double maxX = x + margin;
    double minY = y - margin;
    double maxY = y + margin;

    minPt[0] = minX - margin;
    minPt[1] = minY - margin;
    maxPt[0] = maxX + margin;
    maxPt[1] = maxY + margin;
}

void CoEdgeAlgoImpl::getTwoPtsMinMax(MxPoint pt1, MxPoint pt2, double minPt[2], double maxPt[2])
{
    int p1x = pt1.x();
    int p1y = pt1.y();

    int p2x = pt2.x();
    int p2y = pt2.y();

    minPt[0] = std::min(p1x, p2x);
    minPt[1] = std::min(p1y, p2y);

    maxPt[0] = std::max(p1x, p2x);
    maxPt[1] = std::max(p1y, p2y);
}

bool CoEdgeAlgoImpl::getPolyMinMax(ElementPolyline* pPolyline, double minPt[2], double maxPt[2])
{
    int s = pPolyline->GetPtListCount();
    if (s != 5)
    {
        return false;
    }

    MxPoint p1 = pPolyline->GetPtListNode(0);
    MxPoint p3 = pPolyline->GetPtListNode(2);

    getTwoPtsMinMax(p1, p3, minPt, maxPt);
    return true;
}

void CoEdgeAlgoImpl::reverseEdge(CompEdge* pCompEdge)
{
    if (!pCompEdge || !pCompEdge->pEdge)
    {
        return;
    }

    auto temp = pCompEdge->pEdge->pt1;
    pCompEdge->pEdge->pt1 = pCompEdge->pEdge->pt2;
    pCompEdge->pEdge->pt2 = temp;
}

bool CoEdgeAlgoImpl::qPtOnLineRight(int x, int y, CompEdge* pCompEdge)
{
    if (!pCompEdge || !pCompEdge->pEdge)
    {
        return false;
    }

#if 0
    auto p1 = pCompEdge->pEdge->GetQpt1();
    auto p2 = pCompEdge->pEdge->GetQpt2();

    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();

    if (GeoUtility::ptOnLineRight(x, y, x1, y1, x2, y2))
    {
        return true;
    }
#endif

    return false;
}

void CoEdgeAlgoImpl::setWalked(std::vector<CompEdge*>& edges, bool bWalked)
{
    for (auto pEdge : edges)
    {
        pEdge->bWalked = bWalked;
    }
}

void CoEdgeAlgoImpl::findInnerChain(std::vector<CompEdge*>& contour, std::vector<std::vector<CompEdge*>>& chains)
{
}

bool CoEdgeAlgoImpl::findNextEdge(std::vector<CompEdge*>& contour, MxPoint& startPt, CompEdge* pCompEdge,
    double ptMargin)
{
#if 0
    //qDebug() << "current contour size : " << contour.size();
    //qDebug() << "current comp edge : " << pCompEdge->index;

    auto pe1 = pCompEdge->pEdge->GetQpt2();
    double minPt[2] = { 0, 0 };
    double maxPt[2] = { 0, 0 };
    getQPtMinMax(pe1, minPt, maxPt, ptMargin);

    std::vector<CompEdge*> nearEdges = getNearEdges(pCompEdge, minPt, maxPt);
    if (nearEdges.empty())
    {
        return false;
    }

    CompEdge* pNextEdge = nullptr;
    int s = contour.size();
    if (!selectNextEdge(pCompEdge, nearEdges, s, &pNextEdge))
    {
        // allow reversion only when it is the first edge.
        if (contour.size() == 1)
        {
            reverseEdge(pCompEdge);
            startPt = pCompEdge->pEdge->GetQpt1();

            auto localPe1 = pCompEdge->pEdge->GetQpt2();
            double minPt[2] = { 0, 0 };
            double maxPt[2] = { 0, 0 };
            getQPtMinMax(localPe1, minPt, maxPt, ptMargin);
            nearEdges = getNearEdges(pCompEdge, minPt, maxPt);

            if (!selectNextEdge(pCompEdge, nearEdges, s, &pNextEdge))
            {
                return false;
            }
        }
        else
        {
            return false;
        }
    }

    COEDGE_ASSERT(isNotNull(pNextEdge));

    auto ps2 = pNextEdge->pEdge->GetQpt1();
    bool bPe1SameToPs2 = GeoUtility::samePoint(pe1, ps2);
    if (!bPe1SameToPs2)
    {
        reverseEdge(pNextEdge);
    }

    contour.push_back(pNextEdge);

    auto pe2 = pNextEdge->pEdge->GetQpt2();
    if (GeoUtility::samePoint(startPt, pe2))
    {
        setWalked(contour);

        {
            return true;
        }
    }

    return findNextEdge(contour, startPt, pNextEdge);
#endif

    return true;
}

MxPoint CoEdgeAlgoImpl::findFarPt(CompEdge* pCompEdge1, CompEdge* pCompEdge2)
{
#if 0
    MxPoint ps1 = pCompEdge1->pEdge->GetQpt1();
    MxPoint pe1 = pCompEdge1->pEdge->GetQpt2();
    MxPoint ps2 = pCompEdge2->pEdge->GetQpt1();
    MxPoint pe2 = pCompEdge2->pEdge->GetQpt2();

    if (GeoUtility::samePoint(ps1, ps2))
    {
        return pe2;
    }

    if (GeoUtility::samePoint(ps1, pe2))
    {
        return ps2;
    }

    if (GeoUtility::samePoint(pe1, ps2))
    {
        return pe2;
    }

    if (GeoUtility::samePoint(pe1, pe2))
    {
        return ps2;
    }
#else
    return {};
#endif
}

bool CoEdgeAlgoImpl::getRectCenter(ElementPolyline* pPolyline, MxPoint& pt)
{
    int s = pPolyline->GetPtListCount();
    if (s != 5)
    {
        return false;
    }

    MxPoint p1 = pPolyline->GetPtListNode(0);
    MxPoint p2 = pPolyline->GetPtListNode(2);
    int x = (p1.x() + p2.x()) / 2;
    int y = (p1.y() + p2.y()) / 2;
    pt.setX(x);
    pt.setY(y);

    return true;
}

bool CoEdgeAlgoImpl::isFullRectMatrix(MxPolylines& polylines)
{
    std::vector<MxPoint> centers;

    std::set<int> widthSet;
    std::set<int> heightSet;

    bool bAllRect = true;
    for (auto pPolyline : polylines)
    {
        int w = 0;
        int h = 0;
        if (!GeoUtility::isPolyRect(pPolyline, w, h))
        {
            bAllRect = false;
            break;
        }

        //int w;
        //int h;
        //if (getRectSize(pPolyline, w, h))
        //{
        widthSet.insert(w);
        heightSet.insert(h);
        //}

        MxPoint center;
        if (getRectCenter(pPolyline, center))
        {
            centers.push_back(center);
        }
    }

    // shapes are all rect.
    if (!bAllRect)
    {
        return false;
    }

    //int nShape = static_cast<int>(polylines.size());

    // shapes are of the same size
    auto nWidth = widthSet.size();
    auto nHeight =heightSet.size();

    // they are of the same size
    if (nWidth == 1 && nHeight == 1)
    {
        return true;
    }

    if (nWidth == 0 && nHeight == 0)
    {
        return false;
    }

    // shapes are placed as matrix
    if (!isFullMatrix(centers))
    {
        return false;
    }

    return true;
}

bool CoEdgeAlgoImpl::isFullRectMatrix(MxComponents& components)
{
    MxPolylines polylines;

    for (auto& component : components)
    {
        if (component.size() > 0)
        {
            auto contour = component[0];
            auto pPolyline = dynamic_cast<ElementPolyline*>(contour[0]);
            if (!pPolyline)
            {
                continue;
            }

            polylines.push_back(pPolyline);
        }
    }

    return isFullRectMatrix(polylines);
}

bool CoEdgeAlgoImpl::isFullMatrix(MxPoints& pts)
{
    if (pts.empty())
    {
        return false;
    }

    int tol = 2;

    std::sort(pts.begin(), pts.end(), lessXOfMxPoint);
    std::vector<int> xVec{ pts[0].x() };
    for (auto pt : pts)
    {
        int lastX = xVec[xVec.size() - 1];
        int curX = pt.x();
        if (abs(lastX - curX) > tol)
        {
            xVec.push_back(curX);
        }
    }

    std::sort(pts.begin(), pts.end(), lessYOfMxPoint);
    std::vector<int> yVec{ pts[0].y() };
    for (auto pt : pts)
    {
        int lastY = yVec[yVec.size() - 1];
        int curY = pt.y();
        if (abs(lastY - curY) > tol)
        {
            yVec.push_back(curY);
        }
    }

    if (pts.size() != xVec.size() * yVec.size())
    {
        return false;
    }

    return true;
}

bool CoEdgeAlgoImpl::getRectSize(ElementPolyline* pPolyline, int& w, int& h)
{
    int s = pPolyline->GetPtListCount();
    if (s != 5)
    {
        return false;
    }

    MxPoint p1 = pPolyline->GetPtListNode(0);
    MxPoint p2 = pPolyline->GetPtListNode(1);
    MxPoint p3 = pPolyline->GetPtListNode(2);

    int x1 = p1.x();
    int y1 = p1.y();
    int x2 = p2.x();
    int y2 = p2.y();
    int x3 = p3.x();
    int y3 = p3.y();

    int minX = std::min(std::min(x1, x2), std::min(x2, x3));
    int maxX = std::max(std::max(x1, x2), std::max(x2, x3));
    int minY = std::min(std::min(y1, y2), std::min(y2, y3));
    int maxY = std::max(std::max(y1, y2), std::max(y2, y3));

    w = maxX - minX;
    h = maxY - minY;
    return true;
}

bool CoEdgeAlgoImpl::getRectRect(ElementPolyline* pPolyline, CRectEx& rect)
{
    rect = pPolyline->CalcRect();
    return true;
}

bool CoEdgeAlgoImpl::getRectCorners(CRectEx& rect, MxPoints& pts)
{
    int xMin = rect.Xmin;
    int yMin = rect.Xmin;
    int xMax = rect.Xmax;
    int yMax = rect.Ymax;

    // int w = rect.Width();
    // int h = rect.Height();

    MxPoint leftTopPt{ xMin, yMax };
    MxPoint leftBotPt{ xMin, yMin };
    MxPoint rightBotPt{ xMax, yMin };
    MxPoint rightTopPt{ xMax, yMax };
    pts = { leftTopPt, leftBotPt, rightBotPt, rightTopPt };
    return true;
}

// precondition : chain does't touch rect.
// it is good enough to check whether one pt on the chain is in the rect
bool CoEdgeAlgoImpl::isChainInRectSimple(CRectEx& rect, MxChain& chain)
{
    if (chain.empty())
    {
        return false;
    }

    MxPoint pt = GeoUtility::getEdgeFirstPt(chain[0]);
    int x = pt.x();
    int y = pt.y();
    if (x > rect.Xmin && x < rect.Xmax && y > rect.Ymin && y < rect.Ymax)
    {
        return true;
    }

    return false;
}

CRectEx CoEdgeAlgoImpl::calcChainRect(const MxChain& chain)
{
    if (chain.empty())
    {
        return {};
    }

    CRectEx rect = chain[0]->CalcRect();

    for (auto pEdge : chain)
    {
        if (pEdge)
        {
            auto localRect = pEdge->CalcRect();
            rect = rect.UnionRect(rect, localRect);
        }
    }

    return rect;
}

bool CoEdgeAlgoImpl::isRectPolyTouching(ElementPolyline* pPolyline1, ElementPolyline* pPolyline2)
{
    double minPt1[2] = { 0, 0 };
    double maxPt1[2] = { 0, 0 };
    bool ok1 = getPolyMinMax(pPolyline1, minPt1, maxPt1);

    double minPt2[2] = { 0, 0 };
    double maxPt2[2] = { 0, 0 };
    bool ok2 = getPolyMinMax(pPolyline2, minPt2, maxPt2);

    if (!ok1 || !ok2)
    {
        return false;
    }

    double minX1 = minPt1[0];
    double minY1 = minPt1[1];
    double maxX1 = maxPt1[0];
    double maxY1 = maxPt1[1];

    double minX2 = minPt2[0];
    double minY2 = minPt2[1];
    double maxX2 = maxPt2[0];
    double maxY2 = maxPt2[1];

    if (minX1 > maxX2 || minX2 > maxX1)
    {
        return false;
    }

    if (minY1 > maxY2 || minY2 > maxY1)
    {
        return false;
    }

    return true;
}

void CoEdgeAlgoImpl::printResults()
{
    auto edgesOfPath = m_walkStrategy->getPath();

    int move = 0;
    int lightOff = 0;
    int lightOn = 0;
    int lightOnExploded = 0;
    int nEdgeInPoly = 0;
    int nAllEdgeExploded = 0;

    for (auto edge : edgesOfPath)
    {
        auto pPolyline = dynamic_cast<ElePolyPtr>(edge);
        if (pPolyline)
        {
            int s = pPolyline->GetPtListCount();
            nAllEdgeExploded += s - 1;
        }
        else
        {
            nAllEdgeExploded++;
        }

        if (edge->m_cEmptyMove)
        {
            move++;
        }
        else if (edge->m_cLaserOpen == 0)
        {
            lightOff++;
        }
        else if (edge->m_cLaserOpen == 1)
        {
            lightOn++;

            if (pPolyline)
            {
                int s = pPolyline->GetPtListCount();
                lightOnExploded += s - 1;
            }
            else
            {
                lightOnExploded++;
            }
        }
    }

    int nInnerChain = 0;
    for (auto& comp : m_components)
    {
        int s = static_cast<int>(comp.size());
        if (s > 1)
        {
            nInnerChain += s - 1;
        }
    }

    if (false)
    {
        std::cout << "chain size:" << m_chains.size() << std::endl;

        std::cout << "component size:" << m_components.size() << std::endl;
        std::cout << "inner chain size:" << nInnerChain << std::endl;
        std::cout << "path edge (polyline unexploded) size:" << edgesOfPath.size() << std::endl;
        std::cout << "path edge (polyline exploded) size:" << nAllEdgeExploded << std::endl;

        std::cout << "empty move edge size:" << move << std::endl;
        std::cout << "light off edge size:" << lightOff << std::endl;
        std::cout << "light on edge size:" << lightOn << std::endl;
        std::cout << "light on (exploded) edge size:" << lightOnExploded << std::endl;
    }
    qDebug() << "";

    qDebug() << "chain size: " << m_chains.size();
    qDebug() << "component size:" << m_components.size();
    qDebug() << "inner chain size:" << nInnerChain;
    qDebug() << "path edge (polyline unexploded) size:" << edgesOfPath.size();
    qDebug() << "path edge (polyline exploded) size:" << nAllEdgeExploded;

    qDebug() << "";
    qDebug() << "empty move edge size:" << move;
    qDebug() << "light off edge size:" << lightOff;
    qDebug() << "light on edge size:" << lightOn;
    qDebug() << "light on (exploded) edge size:" << lightOnExploded;

    qDebug() << "";
}

bool CoEdgeAlgoImpl::floodFind(int seed, const multimap<int, int>& touchMap, set<int>& handledIds,
    set<int>& touchingIds)
{
    touchingIds.insert(seed);
    handledIds.insert(seed);

    set<int> curTouchingIds;
    auto beg = touchMap.lower_bound(seed);
    auto end = touchMap.upper_bound(seed);
    for (auto m = beg; m != end; ++m)
    {
        int touchingId = m->second;
        curTouchingIds.insert(touchingId);
    }
    if (curTouchingIds.empty())
    {
        return false;
    }

    set<int> oneLoopTouchingIds;
    for (auto itr = curTouchingIds.begin(); itr != curTouchingIds.end(); ++itr)
    {
        int id = *itr;

        int nValue = static_cast<int>(touchMap.count(id));
        if (nValue == 0)
        {
            return false;
        }

        auto beg0 = touchMap.lower_bound(id);
        auto end0 = touchMap.upper_bound(id);
        for (auto m = beg0; m != end0; ++m)
        {
            int touchingId = m->second;
            oneLoopTouchingIds.insert(touchingId);
        }
    }

    set<int> difference;

    for (auto id : curTouchingIds)
    {
        handledIds.insert(id);
    }

    // oneLoopTouchingIds - handledIds
    set_difference(handledIds.begin(), handledIds.end(), oneLoopTouchingIds.begin(), oneLoopTouchingIds.end(),
        inserter(difference, difference.begin()));

    if (difference.size() > 0)
    {
        //bool ok = floodFind(int seed, const multimap<int, int>& touchMap, set<int>& handledIds, set<int>& touchingIds);

        return true;
    }

    return false;
}