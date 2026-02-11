#pragma once

#ifndef EDGE_COMBINE_H
#define EDGE_COMBINE_H

#include <vector>
#include <QList>

#include "DataAlgorithm_global.h"

#include "DataBasic/CDraw.h"
#include "DataBasic/CGroup.h"
#include "DataBasic/CCurve.h"

#include "GeoUtility.h"

std::vector<CDraw*> DATA_ALGORITHM_EXPORT combine(QList<CDraw*>& curves, MxPoint p1, MxPoint p2);

#endif // EDGE_COMBINE_H
