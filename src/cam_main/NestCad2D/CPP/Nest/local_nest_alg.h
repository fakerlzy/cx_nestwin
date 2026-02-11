#ifndef LOCAL_NEST_ALG_H
#define LOCAL_NEST_ALG_H

#include <vector>

#include"global.h"
#include <result_unit.h>
#include <config_para.h>
#include <cmath/appr_rect_math.h>

/**
 * @brief 基本本地完整排样流程，将板材和零件导入作为数据成员，
 */
class DLL_EXPORT LocalNestAlg
{
public:
    LocalNestAlg();
    LocalNestAlg(std::vector<DataUnit> data, ConfigPara m_configData);
    ~LocalNestAlg();

    void setConfigData(ConfigPara data);
    ConfigPara getConfigData();

    void setSourceData(std::vector<DataUnit> data);
    std::vector<DataUnit> getSourceData();

    void setResultData(std::vector<ResultUnit> data);
    std::vector<ResultUnit> getResultData();

    void setPartsData(std::vector<DataUnit> data);
    std::vector<DataUnit> getPartsData();

    void setPriorityPartsOnArea();

    std::vector<DataUnit> subProcessByPath(Clipper2Lib::Path64& m_path);

    void start();

private:
    std::vector<Clipper2Lib::Point64> calAppropriateDisplacementData(Clipper2Lib::Path64 finalNfp, Clipper2Lib::Path64& sheet, Clipper2Lib::Path64& part, Clipper2Lib::Paths64 cur);

    //基于结果构造当前NFP状态
    Clipper2Lib::Paths64  constructCurNfp(ResultUnit result, Clipper2Lib::Path64& part);

    Clipper2Lib::Paths64  constructCurNest(ResultUnit result);

    ApprRectMath selectionBias(Clipper2Lib::Paths64& nestCondition, std::vector<Clipper2Lib::Point64> positions, Clipper2Lib::Path64& sheet, Clipper2Lib::Path64& part, ConfigPara mConfig);

    ConfigPara configData;
    //所有的source数据只能用于get()，第一次set()初始化
    std::vector<DataUnit>   sourceData = {};

    std::vector<ResultUnit> resultData = {};

    std::vector<DataUnit>   partsData = {};

    std::vector<DataUnit>   sheetsData = {};
};

#endif