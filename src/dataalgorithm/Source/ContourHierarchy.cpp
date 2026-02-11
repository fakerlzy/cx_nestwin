#include "ContourHierarchy.h"

#include "ContourHierarchyImpl.h"
#include "DataBasic/BaseGeoUtil.h"
#include "enhanced_logging.h"

#include <set>

/*****************************ContourHierarchy***************************************/
ContourHierarchy::ContourHierarchy()
    : m_pImpl(new ContourHierarchyImpl())
{
}

ContourHierarchy::~ContourHierarchy()
{
    //m_pImpl->clearInfos();
}

ContourHierarchy::ContourHierarchy(ContourHierarchy&&) noexcept = default;
ContourHierarchy& ContourHierarchy::operator=(ContourHierarchy&&) noexcept = default;

ContourHierarchy::ContourHierarchy(const ContourHierarchy& rhs)
    : m_pImpl(new ContourHierarchyImpl(*rhs.m_pImpl))
{
}

ContourHierarchy& ContourHierarchy::operator=(const ContourHierarchy& rhs)
{
    if (this != &rhs)
    {
        m_pImpl.reset(new ContourHierarchyImpl(*rhs.m_pImpl));
    }

    return *this;
}

void ContourHierarchy::sort(QList<CDraw*>& shapes)
{
    LOG_INFO("ContourHierarchy::sort called with " << shapes.size() << " shapes");
    
    // explode to curves
    DCurves drawList = GeoUtility::explode(shapes);
    
    if (drawList.empty()) {
        LOG_WARNING("drawList is empty after explode");
        return;
    }
    
    LOG_INFO("Exploded to " << drawList.size() << " curves");
    m_pImpl->sort(drawList);
    
    LOG_INFO("ContourHierarchy::sort completed");
}

void ContourHierarchy::sort(std::vector<CDraw*>& shapes)
{
    LOG_INFO("ContourHierarchy::sort called with " << shapes.size() << " shapes");
    
    DCurves drawList = GeoUtility::explode(shapes);
    
    if (drawList.empty()) {
        LOG_WARNING("drawList is empty after explode");
        return;
    }
    
    m_pImpl->sort(drawList);
    LOG_INFO("ContourHierarchy::sort completed");
}

void ContourHierarchy::sort(std::vector<Curve*>& curves)
{
    LOG_INFO("ContourHierarchy::sort called with " << curves.size() << " curves");
    
    if (curves.empty()) {
        LOG_WARNING("curves is empty");
        return;
    }
    
    m_pImpl->sort(curves);
    LOG_INFO("ContourHierarchy::sort completed");
}

CPiece* ContourHierarchy::setPiece(Curve* pCurve, int level)
{
    CDraw* pPiece = setPieceRecursive(pCurve, level);
    return static_cast<CPiece*>(pPiece);
}

CDraw* ContourHierarchy::setPieceRecursive(Curve* pCurve, int level)
{
    CDraw* pDraw = nullptr;

    std::vector<Curve*> sons = m_pImpl->getSons(pCurve);

    // 偶数，为外轮廓
    if (level % 2 == 0)
    {
        pDraw = new CPiece();
        auto pPiece = dynamic_cast<CPiece*>(pDraw);

        pPiece->m_CurveList.push_back(pCurve);
        pCurve->m_bTemplate = true;
        pPiece->m_pTmDraw = pCurve;

        for (auto son : sons)
        {
            CDraw* p = setPieceRecursive(son, level + 1);
            pPiece->m_CurveList.push_back(son);
        }

        return pPiece;
    }
    // 奇数，为内轮廓(洞）
    for (auto son : sons)
    {
        CDraw* pDrawLocal = setPieceRecursive(son, level + 1);
        auto pPieceLocal = static_cast<CPiece*>(pDrawLocal);

        pCurve->m_PieceList.push_back(pPieceLocal);
    }

    return pDraw;
}

void ContourHierarchy::toPieces(QList<CDraw*>& pShapes, std::vector<CPiece*>& pieces, std::vector<CDraw*>& residue)
{
    if (pShapes.size() == 0)
    {
        return;
    }
    auto nLayer = pShapes[0]->getLayer();

    DCurves drawList = GeoUtility::explode(pShapes);

    std::vector<std::set<Curve*>> byLevelshapes = m_pImpl->sortToLayers(drawList);

    if (byLevelshapes.size() > 0)
    {
        auto& shapesOneLevel = byLevelshapes[0];

        for (auto pDraw : shapesOneLevel)
        {
            if (pDraw->IsClosed())
            {
                auto pPiece = setPiece(pDraw, 0);
                pPiece->setLayer(nLayer);
                pieces.push_back(pPiece);
            }
        }
    }

    DCurves drawList2 = GeoUtility::explode(pieces);
    std::set<CDraw*> usedCurves{ drawList2.begin(), drawList2.end() };

    std::set<CDraw*> unusedCurves;
    std::set<CDraw*> origCurves{ drawList.begin(), drawList.end() };
    std::set_difference(origCurves.begin(), origCurves.end(), usedCurves.begin(), usedCurves.end(),
        std::inserter(unusedCurves, unusedCurves.begin()));
    std::vector<CDraw*> tmpResidue{ unusedCurves.begin(), unusedCurves.end() };
    residue = std::move(tmpResidue);
}

void ContourHierarchy::toPieces(std::vector<CDraw*>& pShapes, std::vector<CPiece*>& pieces,
    std::vector<CDraw*>& residue)
{
    DCurves drawList = GeoUtility::explode(pShapes);

    std::vector<std::set<Curve*>> byLevelshapes = m_pImpl->sortToLayers(drawList);

    if (byLevelshapes.size() > 0)
    {
        auto& shapesOneLevel = byLevelshapes[0];

        for (auto pDraw : shapesOneLevel)
        {
            if (pDraw->IsClosed())
            {
                auto pPiece = setPiece(pDraw, 0);
                pieces.push_back(pPiece);
            }
        }
    }

    DCurves drawList2 = GeoUtility::explode(pieces);
    std::set<CDraw*> usedCurves{ drawList2.begin(), drawList2.end() };

    std::set<CDraw*> unusedCurves;
    std::set<CDraw*> origCurves{ drawList.begin(), drawList.end() };
    std::set_difference(origCurves.begin(), origCurves.end(), usedCurves.begin(), usedCurves.end(),
        std::inserter(unusedCurves, unusedCurves.begin()));
    std::vector<CDraw*> tmpResidue{ unusedCurves.begin(), unusedCurves.end() };
    residue = std::move(tmpResidue);
}

std::vector<std::set<Curve*>> ContourHierarchy::getLayers()
{
    return m_pImpl->getLayers();
}

std::vector<std::map<Curve*, std::vector<Curve*>>> ContourHierarchy::getFatherToSonsMapByLayer()
{
    return m_pImpl->getFatherToSonsMapByLayer();
}

std::map<Curve*, std::vector<Curve*>> ContourHierarchy::getFatherMap()
{
    return m_pImpl->getFatherMap();
}

std::map<Curve*, std::vector<Curve*>> ContourHierarchy::getSonMap()
{
    return m_pImpl->getSonMap();
}

//RTree<Curve*, double, 2> ContourHierarchy::getTree()
//{
//    return m_pImpl->getTree();
//}

/*****************************ContourHierarchy***************************************/

void ShapeFullInfo::saveToShapeRel(Curve* id, ShapeRel& rel)
{
    toOtherShapeRelMap[id] = rel;
}