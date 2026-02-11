#pragma once

#ifndef POLYGON_SPLIT_H
#define POLYGON_SPLIT_H

#include "DataBasic/CDraw.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"

#include "GeoUtility.h"
#include "DataAlgorithm_global.h"
#include <vector>
#include <QList>

bool DATA_ALGORITHM_EXPORT cutPieces(QList<CDraw*>& polygons, MxPoint p1, MxPoint p2, std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toRemovPolygons, std::vector<CDraw*>& toKeepPolygons);

#endif // POLYGON_SPLIT_H
