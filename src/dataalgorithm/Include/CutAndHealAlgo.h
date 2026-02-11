#pragma once

#ifndef CUT_HEAL_H
#define CUT_HEAL_H

#include <QList>
#include <vector>

#include "DataAlgorithm_global.h"

#include "DataBasic/CDraw.h"

struct CutHealParameter
{
    int overCutLen = -1;
    int underCutLen = -1;
    int contourType = -1;
};

enum CutHealContourType
{
    CHC_ALL,
    CHC_OUT,
    CHC_IN,
    CHC_NONE
};

// revert the effect of undercut / overcut
QList<CDraw*> DATA_ALGORITHM_EXPORT seal(QList<CDraw*>& curves);
QList<CDraw*> DATA_ALGORITHM_EXPORT seal(std::vector<CDraw*>& curves);

// continue cut after reach the end for specific length.
QList<CDraw*> DATA_ALGORITHM_EXPORT underCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, CutHealParameter parameter);

// cut stops before the end for specific length.
QList<CDraw*> DATA_ALGORITHM_EXPORT overCut(QList<CDraw*>& allShapes, QList<CDraw*>& selectedShapes, CutHealParameter parameter);

#endif // CUT_HEAL_H
