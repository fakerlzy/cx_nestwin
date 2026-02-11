#include "result_unit.h"
#include "result_unit.h"
#include "result_unit.h"
#include "result_unit.h"
#include "result_unit.h"
#include"global_math.h"


using namespace Clipper2Lib;

ResultUnit::ResultUnit() :amount(-1), useRate(-1), partsNum(-1), typeId(-1)
{
}

ResultUnit::ResultUnit(int m_id) :typeId(m_id)
{
}

ResultUnit::~ResultUnit()
{
 
}

// 拷贝构造函数
ResultUnit::ResultUnit(const ResultUnit& other)
{
    if (this != &other)
    {
        outline = other.outline;
        holes = other.holes;
        amount = other.amount;
        useRate = other.useRate;
        for (size_t i = 0; i < other.parts.size(); i++)
        {
            parts.push_back(other.parts[i]);
        }
        partsNum = other.partsNum;
        sheet = other.sheet;
    }
}

// 拷贝赋值运算符
ResultUnit& ResultUnit::operator=(ResultUnit& other)
{
    if (this != &other)
    {
        outline = other.outline;
        holes = other.holes;
        amount = other.amount;
        useRate = other.useRate;
        for (size_t i = 0; i < other.parts.size(); i++)
        {
            parts.push_back(other.parts[i]);
        }
        partsNum = other.partsNum;
        sheet = other.sheet;
        
    }
    return *this;
}


void ResultUnit::setOutline(Clipper2Lib::Path64 newoutline)
{
    outline = newoutline;
}

Clipper2Lib::Path64 ResultUnit::getOutline()
{
    return outline;
}

void ResultUnit::setHoles(Clipper2Lib::Paths64 newholes)
{
    for (auto& poly : newholes)
    {
        holes.push_back(poly);
    }
}

void ResultUnit::addOneHole(Clipper2Lib::Path64 onehole)
{
    holes.push_back(onehole);
}

Clipper2Lib::Paths64 ResultUnit::getHoles()
{
    return holes;
}

void ResultUnit::setAmount(int newamount)
{
    amount = newamount;
}

int& ResultUnit::getAmount()
{
    return amount;
}

void ResultUnit::addAmount()
{
}




void ResultUnit::calUseRate()
{
    //计算当前状态利用率
    auto sheetArea = GlobalMath::polygonArea(outline);
    auto partsArea = 0;
    for (DataUnit part : parts) {
        auto partNumber = part.getrVectors().size();
        auto partArea = part.getArea();
        partsArea += partNumber * partArea;
    }
     useRate = partsArea / sheetArea;
   
}

double ResultUnit::getUseRate()
{
    return useRate;
}

void ResultUnit::addOnePart(DataUnit newparts)
{
    parts.push_back(newparts);
}

std::vector<DataUnit>& ResultUnit::getParts()
{
    return parts;
}

double ResultUnit::polygonArea(Path64 points)
{
    double area = 0.0;
    std::vector<Point64>::size_type n = points.size();
    std::vector<Point64>::size_type i, j;

    for (i = 0; i < n; i++)
    {
        j = (i + 1) % n;
        area += points[i].x * points[j].y - points[j].x * points[i].y;
    }
    return area / 2.0;
}

int& ResultUnit::getPartsNum()
{
    return partsNum;
}

void ResultUnit::setPartsNum(int mPartsNum)
{
    partsNum = mPartsNum;
}

void ResultUnit::updateParts(DataUnit& m_data)
{
    bool found = false;
    for (auto& part : parts) {
        if (part.getId() == m_data.getId()) {
            part = m_data;
            found = true;
        }
    }
    if (!found) {
        parts.push_back(m_data);
    }

}

void ResultUnit::addParts(DataUnit m_data)
{
    parts.push_back(m_data);
}

void ResultUnit::setSheet(DataUnit& data)
{
    sheet = data;
}

DataUnit ResultUnit::getSheet()
{
    return sheet;
}
