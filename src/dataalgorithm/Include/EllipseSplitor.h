#ifndef  _ELLIPSE_SPLITOTR_
#define  _ELLIPSE_SPLITOTR_

#include <vector>

#include "DataAlgorithm_global.h"

#include <DataBasic/ElementEllipse.h>
#include <DataBasic/ElementBase.h>

class DATA_ALGORITHM_EXPORT EllipseSplitor
{
public:
    void splitEllipseArc(ElementEllipse* pEllipseArc, double tol, std::vector<ElementBase*>& edges);
};

#endif
