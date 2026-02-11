#ifndef  _FLY_CUT_
#define  _FLY_CUT_

#include "GeoUtility.h"
#include "DataAlgorithm_global.h"
enum CUT_TYPE
{
    FLY_RECT,
    FLY_CIRCLE,
};

enum START_POS
{
    POS_NONE,
    POS_LEFT_TOP,
    POS_RIGHT_TOP,
    POS_LEFT_BOT,
    POS_RIGHT_BOT,
};

enum CIRCLE_ORDER
{
    C_ORDER_NONE,
    C_ORDER_MIN_DIST,
    C_ORDER_IN_TO_OUT,
    C_ORDER_LEFT_TO_RIGHT,
    C_ORDER_RIGHT_TO_LEFT,
    C_ORDER_TOP_TO_BOT,
    C_ORDER_BOT_TO_TOP,
    C_ORDER_CW,
    C_ORDER_CCW
};

class DATA_ALGORITHM_EXPORT FlyCutParam
{
public:
    FlyCutParam();
    virtual ~FlyCutParam();

    virtual CUT_TYPE getType() = 0;
};

class DATA_ALGORITHM_EXPORT FlyCutRectParam : public FlyCutParam
{
public:
    FlyCutRectParam();
    virtual ~FlyCutRectParam();

    bool bSmooth;
    START_POS startPosition;
    double maxParallelDist;//tol for take edges as on the same line
    double maxFlyDist; //

    // for smooth connection:
    double maxSmoothDist;// max dist for change parallel edge groups smoothly
    double smoothRadius;
    double segLen;

    bool keepMicroConnection = false;

    CUT_TYPE getType() override;
};

class DATA_ALGORITHM_EXPORT FlyCutCircleParam : public FlyCutParam
{
public:
    FlyCutCircleParam();
    virtual ~FlyCutCircleParam();

    int startPosition;
    double smoothRadius;

    double circleMaxDist = 50 * DATA_UNIT;
    bool bSortBeforeCut = false;
    CIRCLE_ORDER order = C_ORDER_NONE;
    bool bByComponent = false;
    bool allowBreachInCircle = false;
    double circleBreachLen = 0.01 * DATA_UNIT;
    bool safeCut = false;
    bool keepMicroConnection = false;
    int sinkingHeight = 0;

    CUT_TYPE getType() override;
};

/*
* startPosition : 起刀位置。 1:右上； 2：左上；3：左下；4：右下
*/
DATA_ALGORITHM_EXPORT bool CInterface_FlyCut(QList<CDraw*>& selList, std::shared_ptr<FlyCutParam> pParam, QList<CDraw*>& paths);
DATA_ALGORITHM_EXPORT QList<CDraw*> CInterface_ClearFlyCut(QList<CDraw*>& selList);
DATA_ALGORITHM_EXPORT uint64_t CInterface_FlyCutProgress();
DATA_ALGORITHM_EXPORT QList<CDraw*> CInterface_getResult();
// used original shapes
DATA_ALGORITHM_EXPORT QList<CDraw*> CInterface_getOrigShapes();
#endif
