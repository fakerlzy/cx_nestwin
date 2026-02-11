#pragma once

#ifndef	EDGE_EXTENSION_H
#define EDGE_EXTENSION_H

#include <vector>
#include <QList>

#include "GeoUtility.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"
#include "DataAlgorithm_global.h"

DATA_ALGORITHM_EXPORT ElementBase* extendEdge(ElementBase* pEdge);

#endif // EDGE_EXTENSION_H
