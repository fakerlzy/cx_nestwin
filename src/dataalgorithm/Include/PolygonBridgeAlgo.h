#pragma once

#ifndef POLYGON_BRIDGE_H
#define POLYGON_BRIDGE_H

#include <vector>

#include "DataAlgorithm_global.h"

#include "DataBasic/CDraw.h"

#include "GeoUtility.h"

bool DATA_ALGORITHM_EXPORT bridgePieces(std::vector<CDraw*>& drawings, MxPoint p1, MxPoint p2, int width,
    std::vector<CDraw*>& newPolygons, std::vector<CDraw*>& toKeepCurves, std::vector<CDraw*>& toRemovePieceOrGroups);

bool DATA_ALGORITHM_EXPORT clearBridge(CDraw* pDrawing);

#endif // POLYGON_BRIDGE_H
