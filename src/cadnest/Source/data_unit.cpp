#include "data_unit.h"
#include "data_unit.h"
#include "data_unit.h"
#include"global_math.h"

constexpr int64_t SCALENFP = 100000000;

using namespace Clipper2Lib;

DataUnit::DataUnit() {}

DataUnit::DataUnit(int id) :typeId(id)
{
}

DataUnit::DataUnit(int id, Clipper2Lib::Path64 newOutLine) :typeId(id), outline(newOutLine),source(newOutLine)
{
    setArea(GlobalMath::polygonArea(newOutLine));
}

DataUnit::DataUnit(Path64 newOutLine) :outline(newOutLine)
{
    //初始化面积-优先级
    setArea(GlobalMath::polygonArea(newOutLine));
}

DataUnit::DataUnit(Clipper2Lib::Paths64 m_data)
{
    for (int i=0;i<m_data.size();i++)
    {
        if (i == 0) { setOutline(m_data[i]); }
        addHole(m_data[i]);
    }
}

// 析构函数
DataUnit::~DataUnit() {
 
}



// 拷贝构造函数
DataUnit::DataUnit(const DataUnit& other)
    : outline(other.outline),
    holes(other.holes),
    children(other.children),
    isSheet(other.isSheet),
    vectorInfo(other.vectorInfo),
    typeId(other.typeId),
    partNumber(other.partNumber),
    source(other.source),
    rotatedOutlines(other.rotatedOutlines),
    rVectors(other.rVectors),
    area(other.area),
    unusedNumber(other.unusedNumber)
{
  
    
}


// 赋值运算符重载可能存在问题
DataUnit& DataUnit::operator=(const DataUnit& other)
{
    rVectors.clear();
    if (this != &other) { // 防止自赋值
        outline = other.outline;

        for (size_t i = 0; i < other.rVectors.size(); i++)
        {
            
            rVectors.push_back(other.rVectors[i]);
        }
        isSheet = other.isSheet;
        vectorInfo = other.vectorInfo;
        typeId = other.typeId;
        partNumber = other.partNumber;
        source = other.source;
        area=other.area;
        unusedNumber = other.unusedNumber;
        holes = other.holes;
    }

    return *this;
}


bool DataUnit::operator==(DataUnit& other)
{
    // 首先比较holes数组


    // 然后比较children数组
    if (children.size() != other.getChildren().size()) return false;

    for (size_t i = 0; i < children.size(); ++i) {
        if (!(children[i] == other.getChildren()[i])) return false;
    }

    return outline == other.getOutline() &&
        isSheet == other.getIsSheet() &&
        vectorInfo == other.getVectorInfo() &&
        typeId == other.getId() &&
        partNumber == other.getPartNumber() &&
        area == other.area &&
        unusedNumber == other.unusedNumber;
       
}

// 获取ID
const int DataUnit::getId() const
{
    return typeId;
}

// 设置ID
void DataUnit::setId(const int& newId)
{
    typeId = newId;
}

// 获取外轮廓点坐标
Path64& DataUnit::getOutline()
{
    return outline;
}

void DataUnit::setPartNumber(const int newPartNumber)
{
    partNumber = newPartNumber;
}

int& DataUnit::getPartNumber()
{
    return partNumber;
}

// 设置外轮廓
void DataUnit::setOutline(const Path64& newOutline) {
    outline = newOutline;
    //自动计算零件类型面积
    setArea(GlobalMath::polygonArea(newOutline));
    //自动将数据拷贝至source作为原始数据
    if (source.size() == 0) { source = newOutline; }
}

Path64& DataUnit::getSource()
{
    return source;
}

void DataUnit::setSource(const Path64& newOutline)
{
    source = newOutline;
}

// 获取子数据
std::vector<DataUnit>& DataUnit::getChildrenRef() {
    return children;
}

std::vector<DataUnit> DataUnit::getChildren() const
{
    return children;
}

void DataUnit::addOneVector(std::vector<int64_t> oneVector)
{
    rVectors.push_back(oneVector);
}

std::vector<std::vector<int64_t>> DataUnit::getrVectors()
{
    return rVectors;
}

const DataUnit& DataUnit::getOneChildren(size_t index) const
{
    if (index + 1 > children.size())
    {
        return DataUnit();
    }
    return children[index];
}

// 设置子数据集合
void DataUnit::setChildren(const std::vector<DataUnit>& newChildren) {
    children = newChildren;
}

// 添加一个子数据单元
void DataUnit::addOneChildren(DataUnit& DU) {
    children.push_back(DU);
}

void DataUnit::addChildren(std::vector<DataUnit > m_data)
{
    for(DataUnit  data: m_data)
    {
        children.push_back(data);
    }
}

bool DataUnit::getIsSheet() const
{
    return isSheet;
}

// 设置板材标识
void DataUnit::setIsSheet(bool newIsSheet) {
    isSheet = newIsSheet;
}

const std::vector<double>& DataUnit::getVectorInfo() const
{
    return vectorInfo;
}

void DataUnit::setVectorInfo(const std::vector<double>& newVectorInfo)
{
    vectorInfo = newVectorInfo;
}

void DataUnit::setAngle(double a)
{
    vectorInfo[2] = a;
}


void DataUnit::rotateDataUnint(RotationAngle data)
{
    if (data == RotationAngle::degrees90)
    {
        for (int i = 0; i < 360; i += 90) {
            rotatedOutlines.push_back(GlobalMath::rotate(getOutline(), i));
        }
    }
}

void DataUnit::OffsetDataUnint(int64_t data)
{
    
   setOutline(GlobalMath::polygonOffset(getOutline(), data));

}

/**
 * @brief          根据指数获取实际对应的，角度和镜像
 * @param curIndex 基于rotatedOutlines的下标
 * @param data     旋转的角度
 * @param isMirr   是否镜像
 * @return         <angle,isMirr>
 */
std::vector<int64_t> DataUnit::getVectorInfoByConfig(int64_t curIndex, RotationAngle data, bool isMirr)
{
     std::vector<int64_t> re;
  
    int64_t angle = 0;
    switch (data)
    {
    case RotationAngle::degrees45:
        angle = std::fmod(curIndex * 45, 360);
        break;
    case RotationAngle::degrees90:
        angle = std::fmod(curIndex * 90, 360);
        break;
    case RotationAngle::degrees180:
        angle = std::fmod(curIndex * 180, 360);
        break;
    case RotationAngle::degreesAny:
        break;
  
    }
    re.push_back(angle);
    int64_t resultMirr = isMirr ? 1 : 0;
    re.push_back(resultMirr);
    
    return re;
}





void DataUnit::mirrorData(bool isMirr)
{

}

Clipper2Lib::Paths64 DataUnit::getRotatedOutlines()
{
    return rotatedOutlines;
}

void DataUnit::setHoles(Clipper2Lib::Paths64 data)
{
    holes = data;
}

void DataUnit::addHole(Clipper2Lib::Path64 data)
{
    holes.push_back(data);
}

Clipper2Lib::Paths64 DataUnit::getHoles()
{
    return holes;
}

Clipper2Lib::Paths64 DataUnit::getAllOutline()
{
    Clipper2Lib::Paths64 re;
    re.push_back(getOutline());
    for (Clipper2Lib::Path64 data : getHoles())
    {
        re.push_back(data);
    }
    return re;
}

int DataUnit::getUnusedNumber()
{
    return unusedNumber;
}

void DataUnit::addUnusedNumber(int m_num)
{
    unusedNumber += m_num;
}

void DataUnit::setUnusedNumber(int m_num)
{
    unusedNumber = m_num;
}




double DataUnit::getArea() const
{
    return area;
}

void DataUnit::setArea(double data)
{
    area = data;
}
