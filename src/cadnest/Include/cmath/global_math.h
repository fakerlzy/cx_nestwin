#ifndef GLOBAL_MATH_H
#define GLOBAL_MATH_H

#include "clipper2/clipper.h"
#include"result_unit.h"
#include"global.h"
class DLL_EXPORT GlobalMath
{
public:
    GlobalMath();
    ~GlobalMath();

    static Clipper2Lib::Path64 simplifyPolygon(Clipper2Lib::Path64 data, double epsilon);

    static double polygonArea(Clipper2Lib::Path64 points);

    static bool pointInPolygon(Clipper2Lib::Point64 point, Clipper2Lib::Path64 polygon);

    static Clipper2Lib::Path64 rotate(Clipper2Lib::Path64 data, double angle);

    static Clipper2Lib::Path64 translate(Clipper2Lib::Path64 data, int64_t dx, int64_t dy);

    static std::vector<int64_t> getPolygonBounds(Clipper2Lib::Path64 poly);

    static Clipper2Lib::Path64 polygonOffset(Clipper2Lib::Path64 data, int dFactor);

    static bool polygonInPolygon(const Clipper2Lib::Path64& A, const Clipper2Lib::Path64& B);

    static void shrinkPolygon(Clipper2Lib::Path64& A, double scalingFactor);

    static Clipper2Lib::Paths64 booleanUnion(Clipper2Lib::Paths64& data);

    static bool isCollision(const Clipper2Lib::Paths64& poly1, const Clipper2Lib::Path64& poly2);
    
    //===========================================打印函数(对接方式)======================================

    static void printfResultDataByIndex(std::vector<ResultUnit> re, int64_t index);

    static void printfResultData(ResultUnit re);

    static void printPath(const Clipper2Lib::Path64& path, bool isClose = true);

    static void printPaths(const Clipper2Lib::Paths64& paths, bool isClose = true);
   
};

#endif
