#include "config_para.h"
#include <iostream>

ConfigPara::ConfigPara()
{

}

ConfigPara::~ConfigPara()
{
   
}

ConfigPara::ConfigPara(const ConfigPara& other)
{
    if (this != &other)
    {
        isNestting = other.isNestting;
        isMirror = other.isMirror;
        isMinResults = other.isMinResults;
        isCombination = other.isCombination;
        isTimeLimit = other.isTimeLimit;
        isOnlyCommonSameEdge = other.isOnlyCommonSameEdge;
        isUsePartPriority = other.isUsePartPriority;
        tacticsProportion = other.tacticsProportion;
        timeLimit = other.timeLimit;
        minCommonEdgeLength = other.minCommonEdgeLength;
        maxCommonEdgeQuantity = other.maxCommonEdgeQuantity;
        spacing = other.spacing;
    }
}

ConfigPara& ConfigPara::operator=(ConfigPara& other)
{
    if (this != &other)
    {
        isNestting = other.isNestting;
        isMirror = other.isMirror;
        isMinResults = other.isMinResults;
        isCombination = other.isCombination;
        isTimeLimit = other.isTimeLimit;
        isOnlyCommonSameEdge = other.isOnlyCommonSameEdge;
        isUsePartPriority = other.isUsePartPriority;
        tacticsProportion = other.tacticsProportion;
        timeLimit = other.timeLimit;
        minCommonEdgeLength = other.minCommonEdgeLength;
        maxCommonEdgeQuantity = other.maxCommonEdgeQuantity;
        spacing = other.spacing;
    }
    return *this;
}

bool ConfigPara::getNestting()const
{
    return isNestting;
}

void ConfigPara::setNestting(bool data)
{
    isNestting = data;
}

bool ConfigPara::getMirror()const
{
    return isMirror;
}

void ConfigPara::setMirror(bool data)
{
    isMirror = data;
}

bool ConfigPara::getMinResults()const
{
    return false;
}

void ConfigPara::setMinResults(bool data)
{
    isMinResults = data;
}

bool ConfigPara::getCombination()const
{
    return isCombination;
}

void ConfigPara::setCombination(bool data)
{
    isCombination = data;
}

bool ConfigPara::getTimeLimitState()const
{
    return isTimeLimit;
}

void ConfigPara::setTimeLimitState(bool data)
{
    isTimeLimit = data;
}

bool ConfigPara::getOnlyCommonSameEdge()const
{
    return false;
}

void ConfigPara::setOnlyCommonSameEdge(bool data)
{
    isOnlyCommonSameEdge = data;
}

bool ConfigPara::getUsePartPriority()const
{
    return isUsePartPriority;
}

void ConfigPara::setUsePartPriority(bool data)
{
    isUsePartPriority = data;
}

int64_t ConfigPara::getTacticsProportion()const
{
    return tacticsProportion;
}

void ConfigPara::setTacticsProportion(int64_t data)
{
    tacticsProportion = data;
}

int64_t ConfigPara::getTimeLimit()const
{
    return timeLimit;
}

void ConfigPara::setTimeLimit(int64_t data)
{
    timeLimit = data;
}

int64_t ConfigPara::getMinCommonEdgeLength()const
{
    return minCommonEdgeLength;
}

void ConfigPara::setMinCommonEdgeLength(int64_t data)
{
    minCommonEdgeLength = data;
}

int64_t ConfigPara::getMaxCommonEdgeQuantity()const
{
    return maxCommonEdgeQuantity;
}

void ConfigPara::setMaxCommonEdgeQuantity(int64_t mMaxCommonEdgeQuantity)
{
    maxCommonEdgeQuantity = mMaxCommonEdgeQuantity;
}

RotationAngle ConfigPara::getRotationAngle()
{
    return curRotationAnglePara;
}

void ConfigPara::setRotationAngle(RotationAngle data)
{
    curRotationAnglePara = data;
}

CommonEdgeType ConfigPara::getCommonEdgeType()
{
    return curCommonEdgeTypePara;
}

void ConfigPara::setCommonEdgeType(CommonEdgeType data)
{
    curCommonEdgeTypePara = data;
}

Direction ConfigPara::getDirection()
{
    return curDirectionPara;
}

void ConfigPara::setDirection(Direction data)
{
    curDirectionPara = data;
}

BasicNestRules ConfigPara::getBasicNestRules()
{
    return curBasicNestRulesPara;
}

void ConfigPara::setBasicNestRules(BasicNestRules data)
{
    curBasicNestRulesPara = data;
}

void ConfigPara::setSpacing(int64_t m_data)
{
    spacing = m_data;
}

int64_t& ConfigPara::getSpacing()
{
    return spacing;
}
