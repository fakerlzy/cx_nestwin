#include "rect_math.h"
#include"cmath/global_math.h"
using namespace Clipper2Lib;

RectMath::RectMath(int64_t x, int64_t y, int64_t width, int64_t height) :m_x(x), m_y(y), m_width(width), m_height(height)
{
}

RectMath::RectMath() :m_x(0), m_y(0), m_width(0), m_height(0)
{
}

RectMath::~RectMath()
{
}

std::vector<int64_t> RectMath::getRect()
{
    std::vector<int64_t>re;
    re.push_back(m_x);
    re.push_back(m_y);
    re.push_back(m_width);
    re.push_back(m_height);
    return re;
}

int64_t RectMath::getWidth()
{
    return m_width;
}

int64_t RectMath::getX()
{
    return m_x;
}

int64_t RectMath::getY()
{
    return m_y;
}

int64_t RectMath::getHeight()
{
    return m_height;
}

Clipper2Lib::Point64 RectMath::getCenterPoint()
{
    Clipper2Lib::Point64 re;
    int64_t cx = m_x + m_width / 2;
    int64_t cy = m_y - m_height / 2;
    re.x = cx;
    re.y = cy;
    return re;
}
//从左上角逆时针开始
Clipper2Lib::Path64 RectMath::getSpatialData()
{
    Clipper2Lib::Path64 re;

    Clipper2Lib::Point64 re1;
    re1.x = m_x;
    re1.y = m_y;

    Clipper2Lib::Point64 re2;
    re2.x = m_x;
    re2.y = m_y - m_height;

    Clipper2Lib::Point64 re3;
    re3.x = m_x + m_width;
    re3.y = m_y - m_height;

    Clipper2Lib::Point64 re4;
    re4.x = m_x + m_width;
    re4.y = m_y;

    re.push_back(re1);
    re.push_back(re2);
    re.push_back(re3);
    re.push_back(re4);

    return re;
}

Clipper2Lib::Path64 RectMath::translateRect(int64_t dx, int64_t dy)
{
    Clipper2Lib::Path64 re = GlobalMath::translate(getSpatialData(), dx, dy);
    return re;
}

Clipper2Lib::Path64 RectMath::rotateRect(double angle)
{
    Clipper2Lib::Path64 re = GlobalMath::rotate(getSpatialData(), angle);
    return re;
}

int64_t RectMath::getArea()
{
    return m_width* m_height;
}

RectMath RectMath::getPolygonRect(Clipper2Lib::Paths64 polys)
{
    Clipper2Lib::Path64 poly;
    for (int i = 0; i < polys.size(); i++)
    {
        for (int j = 0; j < polys[i].size(); j++)
        {
            poly.push_back({ polys[i][j].x, polys[i][j].y });
        }
    }

    return getPolygonRect(poly);
}

RectMath RectMath::getPolygonRect(Clipper2Lib::Path64 poly)
{
    RectMath ret(0, 0, 0, 0);
    if (poly.size() < 3)
    {
        return  ret;
    }

    int64_t xMin = poly[0].x;
    int64_t xMax = poly[0].x;
    int64_t yMin = poly[0].y;
    int64_t yMax = poly[0].y;

    for (size_t i = 0; i < poly.size(); i++)
    {
        if (poly[i].x > xMax)
        {
            xMax = poly[i].x;
        }
        else if (poly[i].x < xMin)
        {
            xMin = poly[i].x;
        }

        if (poly[i].y > yMax)
        {
            yMax = poly[i].y;
        }
        else if (poly[i].y < yMin)
        {
            yMin = poly[i].y;
        }
    }
    return ret = { {xMin}, {yMin},{ xMax - xMin}, {yMax - yMin} };
}