#ifndef  _CONTOUR_HIERARCHY_
#define  _CONTOUR_HIERARCHY_

#include <vector>
#include <memory>
#include <map>
#include <set>

#include "DataAlgorithm_global.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CCurve.h"

#pragma once

//namespace MXContourHierarchy
//{
class ContourHierarchyImpl;

class DATA_ALGORITHM_EXPORT ContourHierarchy
{
public:
    explicit ContourHierarchy();
    ~ContourHierarchy();

    // movable:
    ContourHierarchy(ContourHierarchy&& rhs) noexcept;
    ContourHierarchy& operator=(ContourHierarchy&& rhs) noexcept;

    // and copyable
    ContourHierarchy(const ContourHierarchy& rhs);
    ContourHierarchy& operator=(const ContourHierarchy& rhs);

    void sort(QList<CDraw*>& shapes);
    void sort(std::vector<CDraw*>& shapes);
    void sort(std::vector<Curve*>& curves);

    //CPiece* setPieceRecursive(Curve* pCurve, int level);
    CPiece* setPiece(Curve* pCurve, int level);
    CDraw* setPieceRecursive(Curve* pCurve, int level);

    //  pShapes : input. pieces: generated pieces. residue：unused shapes
    void toPieces(QList<CDraw*>& pShapes, std::vector<CPiece*>& pieces, std::vector<CDraw*>& residue);
    void toPieces(std::vector<CDraw*>& pShapes, std::vector<CPiece*>& pieces, std::vector<CDraw*>& residue);

    std::vector<std::set<Curve*>> getLayers();
    std::vector<std::map<Curve*, std::vector<Curve*>>> getFatherToSonsMapByLayer();

    std::map<Curve*, std::vector<Curve*>> getFatherMap();
    std::map<Curve*, std::vector<Curve*>> getSonMap();
    //RTree<Curve*, double, 2> getTree();

private:
    std::unique_ptr<ContourHierarchyImpl> m_pImpl;
};
//}

#endif
