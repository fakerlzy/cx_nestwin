#ifndef RING_CUT_H
#define RING_CUT_H

#include <vector>
#include <QList>

#include <DataBasic/CDraw.h>

#include "DataAlgorithm_global.h"
#include "TechParams.h"

bool DATA_ALGORITHM_EXPORT ringCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, RingCutParam parameter);
bool DATA_ALGORITHM_EXPORT clearRingCut(QList<CDraw*>& shapes);
bool DATA_ALGORITHM_EXPORT clearRingCut(std::vector<CDraw*>& shapes);

#endif // RING_CUT_H
