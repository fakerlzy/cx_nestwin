#include "process_geo_shapes_alg.h"

ProcessGenmetricShapesAlg::ProcessGenmetricShapesAlg()
{
}

ProcessGenmetricShapesAlg::~ProcessGenmetricShapesAlg()
{
}

double ProcessGenmetricShapesAlg::getSqDist(Clipper2Lib::Point64 p1, Clipper2Lib::Point64 p2)
{
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    return dx * dx + dy * dy;
}

double ProcessGenmetricShapesAlg::getSqSegDist(Clipper2Lib::Point64 p, Clipper2Lib::Point64 p1, Clipper2Lib::Point64 p2)
{
    double x = p1.x;
    double y = p1.y;
    double dx = p2.x - x;
    double dy = p2.y - y;

    if (!(std::fabs(dx - 0.0) < 1e-9) || !(std::fabs(dy - 0.0) < 1e-9))
    {
        double t = ((p.x - x) * dx + (p.y - y) * dy) / (dx * dx + dy * dy);//t表示点p在线段p1p2上的位置

        if (t > 1)//说明在p2的右侧
        {
            x = p2.x;
            y = p2.y;
        }
        else if (t > 0)//说明在线段上
        {
            x += dx * t;
            y += dy * t;
        }
    }
    dx = p.x - x;
    dy = p.y - y;

    return dx * dx + dy * dy;
}

Clipper2Lib::Path64 ProcessGenmetricShapesAlg::simplifyRadialDist(Clipper2Lib::Path64 points, double& sqTolerance)
{
    Clipper2Lib::Point64 prevPoint = points[0];
    Clipper2Lib::Path64 newpoints = { prevPoint };
    Clipper2Lib::Point64 point;
    for (size_t i = 1, len = points.size(); i < len; i++)
    {
        point = points[i];
        if (getSqDist(point, prevPoint) > sqTolerance)
        {
            newpoints.push_back(point);
            prevPoint = point;
        }
    }

    if (!(prevPoint == point))
    {
        newpoints.push_back(point);
    }
    return newpoints;
}

void ProcessGenmetricShapesAlg::simplifyDPStep(Clipper2Lib::Path64 points, size_t first, size_t last, double& sqTolerance, Clipper2Lib::Path64& simplified)
{
    double maxSqDist = sqTolerance;
    int index = -1;
    for (size_t i = first + 1; i < last; i++)
    {
        double sqDist = getSqSegDist(points[i], points[first], points[last]);

        if (sqDist > maxSqDist)
        {
            index = i;
            maxSqDist = sqDist;
        }
    }

    if (maxSqDist > sqTolerance)
    {
        if (index - first > 1)
        {
            simplifyDPStep(points, first, index, sqTolerance, simplified);
        }
        simplified.push_back(points[index]);
        if (last - index > 1)
        {
            simplifyDPStep(points, index, last, sqTolerance, simplified);
        }
    }
}

Clipper2Lib::Path64 ProcessGenmetricShapesAlg::simplifyDouglasPeucker(Clipper2Lib::Path64 points, double& sqTolerance)
{
    size_t last = points.size() - 1;
    Clipper2Lib::Path64 simplified = { points[0] };
    simplifyDPStep(points, 0, last, sqTolerance, simplified);
    simplified.push_back(points[last]);

    return simplified;
}

void ProcessGenmetricShapesAlg::simplifyPolygon(Clipper2Lib::Path64& points, double& tolerance, bool highestQuality)
{
    if (points.size() > 2)
    {
        double sqTolerance = ((std::fabs(tolerance - 0.0) < 1e-9) ? tolerance * tolerance : 1.0);
        points = highestQuality ? points : simplifyRadialDist(points, sqTolerance);
        points = this->simplifyDouglasPeucker(points, sqTolerance);
    }
}