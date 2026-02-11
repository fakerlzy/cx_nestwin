#ifndef RESULT_UNIT_H
#define RESULT_UNIT_H
#include"global.h"
#include<string>
#include<vector>
#include"data_unit.h"
/**
 * @brief 用于填充结果和外部结果显示
 */
class DLL_EXPORT ResultUnit {
public:
    ResultUnit();

    ResultUnit(int m_id);

    ~ResultUnit();

    ResultUnit(const ResultUnit& other);

    ResultUnit& operator=(ResultUnit& other);

    void setOutline(Clipper2Lib::Path64 newoutline);

    Clipper2Lib::Path64 getOutline();

    void setHoles(Clipper2Lib::Paths64 newholes);

    void addOneHole(Clipper2Lib::Path64 onehole);

    Clipper2Lib::Paths64 getHoles();

    void setAmount(int newamount);
    int& getAmount();
    void addAmount();

    void calUseRate();

    double getUseRate();

    void addOnePart(DataUnit newparts);

    std::vector<DataUnit>& getParts();

    double polygonArea(Clipper2Lib::Path64 points);

    int& getPartsNum();

    void setPartsNum(int mPartsNum);

    void updateParts(DataUnit& m_data);
    void addParts(DataUnit m_data);
    
    void setSheet(DataUnit& data);
    DataUnit getSheet();

private:
    Clipper2Lib::Path64 outline;       //自身外轮廓
    Clipper2Lib::Paths64 holes;        //孔洞
    int amount = -1;                   //数量
    double useRate = -1;               //利用率
    std::vector<DataUnit> parts;       //零件
    DataUnit sheet;                    //板材
    int partsNum = -1;
    int typeId = -1;


};

#endif // !RESULTUNIT_H
