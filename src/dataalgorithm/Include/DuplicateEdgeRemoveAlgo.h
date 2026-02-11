#pragma once

#ifndef	EDGE_REMOVE_H
#define EDGE_REMOVE_H

#include <vector>
#include <QList>

#include "GeoUtility.h"

#include "DataAlgorithm_global.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"

void DATA_ALGORITHM_EXPORT removeDuplicateEdges(std::vector<ElementBase*>& edges, std::vector<ElementBase*>& keptEdges, std::vector<ElementBase*>& removedEdges);

#endif // EDGE_REMOVE_H
