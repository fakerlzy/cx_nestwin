#pragma once

#ifndef	EDGE_CUT_H
#define EDGE_CUT_H

#include <vector>
#include <QList>

#include "GeoUtility.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"
#include "DataAlgorithm_global.h"

std::vector<ElementBase*> DATA_ALGORITHM_EXPORT cutEdge(ElementBase* pEdge, MxPoint pt);

#endif // EDGE_CUT_H
