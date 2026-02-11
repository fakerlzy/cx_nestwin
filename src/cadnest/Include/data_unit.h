#ifndef DATA_UNIT_H
#define DATA_UNIT_H

#include "global.h"

#include <vector>
#include <string>

#include "clipper2/clipper.h"
#include <map>
#include"config_para.h"


class DLL_EXPORT DataUnit
{
public:
    DataUnit();

    DataUnit(int id);

    DataUnit(int id, Clipper2Lib::Path64 newOutLine);

    DataUnit(Clipper2Lib::Path64 newOutLine);

    DataUnit(Clipper2Lib::Paths64 m_data);

    DataUnit(const DataUnit& other);

    DataUnit& operator=(const DataUnit& other);
    
    ~DataUnit();

    bool operator==(DataUnit& other);

    const int getId() const;
    void setId(const int& newId);

    Clipper2Lib::Path64& getOutline();

    void setOutline(const Clipper2Lib::Path64& newOutline);

    Clipper2Lib::Path64& getSource();
    void setSource(const Clipper2Lib::Path64& newOutline);

    void setPartNumber(const int newPartNumber);
    int& getPartNumber();

    bool getIsSheet() const;
    void setIsSheet(bool newIsSheet);


    double getArea() const;
    void setArea(double data);

    void addOneVector(std::vector<int64_t> oneVector);

    std::vector<std::vector<int64_t>> getrVectors();

    std::vector<DataUnit>& getChildrenRef();
    std::vector<DataUnit> getChildren() const;

    const DataUnit& getOneChildren(size_t index) const;

    void setChildren(const std::vector<DataUnit>& newChildren);

    void addOneChildren(DataUnit& DU);

    void addChildren(std::vector<DataUnit> m_data);

    const std::vector<double>& getVectorInfo() const;

    void setVectorInfo(const std::vector<double>& newVectorInfo);

    void setAngle(double a);

    void rotateDataUnint(RotationAngle data);

    void OffsetDataUnint(int64_t data);

    static std::vector<int64_t> getVectorInfoByConfig(int64_t curIndex, RotationAngle data, bool isMirr=false);

    void mirrorData(bool isMirr);

    Clipper2Lib::Paths64 getRotatedOutlines();

    void setHoles(Clipper2Lib::Paths64 data);
    void addHole(Clipper2Lib::Path64 data);
    Clipper2Lib::Paths64 getHoles();

    Clipper2Lib::Paths64 getAllOutline();
    
    int getUnusedNumber();
    void addUnusedNumber(int m_num=1);
    void setUnusedNumber(int m_num);

    

private:
    Clipper2Lib::Path64 outline = {};                     // 外轮廓
    Clipper2Lib::Paths64 holes = {};                      // 孔洞 内轮廓
    std::vector<DataUnit> children = {};                  // 子数据
    bool isSheet = false;                                 // 是否为板材
    std::vector<double> vectorInfo = { 0, 0, 0 };         // 向量信息
    int typeId = -1;                                      // 唯一标识符
    std::vector<std::vector<int64_t>> rVectors = {};      // 结果向量列表
    Clipper2Lib::Path64 source = {};                      // 源数据
    int partNumber = -1;                                  // 零件个数
    int unusedNumber = -1;                                // 未使用的零件个数
    int priority = -1;                                    // 优先级参数
    double area = -1;                                     // 面积--默认优先


    Clipper2Lib::Paths64 rotatedOutlines = {};          // 旋转后外轮廓基本数据;排列顺序 0 90 180 270 （镜像  0` 90` 180` 270`）


};

#endif
