#ifndef ConfigPara_H
#define ConfigPara_H
#include "global.h"
#include <cstdint>

enum class RotationAngle
{
    degrees45,
    degrees90,
    degrees180,
    degreesAny
};
/**
 * @brief 共边类型
 * collectivity 整体
 * part 部分
 */
enum class CommonEdgeType
{
    collectivity,
    part,
    any
};
enum class Direction
{
    level,
    vertical,
    any
};
/**
 * @brief   最基本排样规则
 * rect     最小矩形包围盒      当前状态：类似于“左底”但是不够严谨灵活      目前的参数主要用box最基本规则
 * gravity  重力方向           模拟重力的效果，零件自然往重力方向下沉
 * hull     凸包               基于凸包最小规则放置，会出现凸包可能最小，但是排样出来的东西不规律，导致余料利用率很差，最好不要直接使用
 */
enum class BasicNestRules
{
    rect,
    gravity,
    hull
};

class DLL_EXPORT ConfigPara
{
public:

public:
    ConfigPara();
    ~ConfigPara();
    ConfigPara(const ConfigPara& other);

    ConfigPara& operator=(ConfigPara& other);

    bool getNestting() const;
    void setNestting(bool data);

    bool getMirror() const;
    void setMirror(bool data);

    bool getMinResults() const;
    void setMinResults(bool data);

    bool getCombination() const;
    void setCombination(bool data);

    bool getTimeLimitState() const;
    void setTimeLimitState(bool data);

    bool getOnlyCommonSameEdge() const;
    void setOnlyCommonSameEdge(bool data);

    bool getUsePartPriority() const;
    void setUsePartPriority(bool data);

    int64_t getTacticsProportion() const;
    void setTacticsProportion(int64_t data);

    int64_t getTimeLimit() const;
    void setTimeLimit(int64_t data);

    int64_t getMinCommonEdgeLength() const;
    void setMinCommonEdgeLength(int64_t data);

    int64_t getMaxCommonEdgeQuantity() const;
    void setMaxCommonEdgeQuantity(int64_t data);

    RotationAngle getRotationAngle();
    void setRotationAngle(RotationAngle data);

    CommonEdgeType getCommonEdgeType();
    void setCommonEdgeType(CommonEdgeType data);

    Direction getDirection();
    void setDirection(Direction data);

    BasicNestRules getBasicNestRules();
    void setBasicNestRules(BasicNestRules data);

    void setSpacing(int64_t m_data);
    int64_t& getSpacing();
private:
    // nest setting para
    bool isNestting = false;
    bool isMirror = false;
    bool isMinResults = false;
    bool isCombination = false;
    bool isTimeLimit = false;
    bool isOnlyCommonSameEdge = false;
    bool isUsePartPriority = false;

    int64_t tacticsProportion = -1;
    int64_t timeLimit = -1;
    int64_t minCommonEdgeLength = -1;
    int64_t maxCommonEdgeQuantity = -1;
    int64_t spacing = 0;

    RotationAngle curRotationAnglePara = RotationAngle::degrees90;
    CommonEdgeType curCommonEdgeTypePara = CommonEdgeType::any;
    Direction curDirectionPara = Direction::level;
    BasicNestRules curBasicNestRulesPara = BasicNestRules::rect;
};
#endif
