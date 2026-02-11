#include "nfp_alg.h"
#include"global_math.h"
#include <CGAL/Exact_predicates_exact_constructions_kernel.h>
#include <CGAL/extrude_skeleton.h>
#include <CGAL/minkowski_sum_2.h>
#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>

NfpAlg::NfpAlg()
{
}

NfpAlg::~NfpAlg()
{
}

Clipper2Lib::Paths64 NfpAlg::Minkowski(const Clipper2Lib::Path64& pattern, const Clipper2Lib::Path64& path, bool isSum, bool isClosed)
{
    size_t delta = isClosed ? 0 : 1;
    size_t patLen = pattern.size(), pathLen = path.size();
    if (patLen == 0 || pathLen == 0)
    {
        return Clipper2Lib::Paths64();
    }
    Clipper2Lib::Paths64 tmp;
    tmp.reserve(pathLen);

    if (isSum)
    {
        for (const Clipper2Lib::Point64& p : path)
        {
            Clipper2Lib::Path64 path2(pattern.size());
            std::transform(pattern.cbegin(), pattern.cend(),
                path2.begin(), [p](const Clipper2Lib::Point64& pt2)
                {
                    return p + pt2;
                });
            tmp.push_back(path2);
        }
    }
    else
    {
        for (const Clipper2Lib::Point64& p : path)
        {
            Clipper2Lib::Path64 path2(pattern.size());
            std::transform(pattern.cbegin(), pattern.cend(),
                path2.begin(), [p](const Clipper2Lib::Point64& pt2)
                {
                    return p - pt2;
                });
            tmp.push_back(path2);
        }
    }

    Clipper2Lib::Paths64 result;
    result.reserve((pathLen - delta) * patLen);
    size_t g = isClosed ? pathLen - 1 : 0;
    for (size_t h = patLen - 1, i = delta; i < pathLen; ++i)
    {
        for (size_t j = 0; j < patLen; j++)
        {
            Clipper2Lib::Path64 quad;
            quad.reserve(4);
            {
                quad.push_back(tmp[g][h]);
                quad.push_back(tmp[i][h]);
                quad.push_back(tmp[i][j]);
                quad.push_back(tmp[g][j]);
            };
            if (!IsPositive(quad))
            {
                std::reverse(quad.begin(), quad.end());
            }
            result.push_back(quad);
            h = j;
        }
        g = i;
    }

    return result;
}

Clipper2Lib::Path64 NfpAlg::getNfp(Clipper2Lib::Paths64& paths, bool inside)
{
    Clipper2Lib::Path64 result;
    double largestArea = 0.0;

    if (inside)
    {
        if (paths.size() < 2)
        {
            return {};
        }
        for (const auto& path : paths)
        {
            double area = -GlobalMath::polygonArea(path);
            if (std::fabs(largestArea - 0.0) < 1e-9 || largestArea < area)
            {
                result = path;
                largestArea = area;
            }
        }
    }
    else {
        if (paths.size() == 1)
        {
            return paths[0];
        }
        for (const auto& path : paths)
        {
            double area = GlobalMath::polygonArea(path);

            if (std::fabs(largestArea - 0.0) < 1e-9 || largestArea < area)
            {
                result = path;
                largestArea = area;
            }
        }
    }
    return result;
}

Clipper2Lib::Paths64 NfpAlg::getInnerNfp(Clipper2Lib::Path64 sheet, Clipper2Lib::Path64 part)
{
    auto dx = part[0].x;
    auto dy = part[0].y;
    for (size_t i = 0; i < part.size(); i++)
    {
        part[i].x *= -1;
        part[i].y *= -1;
    }
    Clipper2Lib::Paths64 MinkowskiSum_Re = MinkowskiSum(sheet, part, true);
    Clipper2Lib::Path64 result = getNfp(MinkowskiSum_Re, true);

    Clipper2Lib::Paths64 re;
    re.push_back(GlobalMath::translate(result, dx, dy));
    return re;
}

Clipper2Lib::Path64 NfpAlg::getOuterNfp(Clipper2Lib::Path64& sheet, Clipper2Lib::Path64& part)
{
    auto dx = part[0].x;
    auto dy = part[0].y;

    Clipper2Lib::Path64 tempA = sheet;
    Clipper2Lib::Path64 tempB = part;

    for (size_t i = 0; i < tempB.size(); i++)
    {
        tempB[i].x *= -1;
        tempB[i].y *= -1;
    }
    // 通过 CGAL 计算外 NFP
    CGAL::Polygon_2<CGAL::Exact_predicates_exact_constructions_kernel> polyA, polyB;
    for (size_t i = 0; i < tempA.size(); i++)
    {
        polyA.push_back(CGAL::Exact_predicates_exact_constructions_kernel::Point_2(tempA[i].x, tempA[i].y));
    }
    for (size_t i = 0; i < tempB.size(); i++)
    {
        polyB.push_back(CGAL::Exact_predicates_exact_constructions_kernel::Point_2(tempB[i].x, tempB[i].y));
    }
    if (polyA.orientation() != 1)
    {
        polyA.reverse_orientation();// 需要保持逆时针存储
    }
    if (polyB.orientation() != 1)
    {
        polyB.reverse_orientation();
    }
    CGAL::Polygon_with_holes_2<CGAL::Exact_predicates_exact_constructions_kernel> sum = CGAL::minkowski_sum_2(polyA, polyB);// 闵可夫斯基矢量和

    Clipper2Lib::Path64 result;
    for (size_t i = 0; i < sum.outer_boundary().vertices().size(); i++)
    {
        int64_t x = static_cast<int64_t>(CGAL::to_double(sum.outer_boundary()[i].x()));
        int64_t y = static_cast<int64_t>(CGAL::to_double(sum.outer_boundary()[i].y()));
        result.push_back({ x,y });
    }

    return GlobalMath::translate(result, dx, dy);
}

bool NfpAlg::booleanDifference(Clipper2Lib::Paths64 InnerNfp, Clipper2Lib::Paths64 unionre, Clipper2Lib::Path64 sheet, Clipper2Lib::PolyTree64& finalNfp)
{
    if (unionre.size() == 0)
    {
        for (size_t j = 0; j < InnerNfp.size(); j++)
        {
            finalNfp.AddChild(InnerNfp[j]);
            //孔洞问题暂不处理
        }
        return true;
    }
    Clipper2Lib::Clipper64* clipper = new Clipper2Lib::Clipper64();
    Clipper2Lib::Paths64 combcli, combclison;
    for (size_t m = 0; m < unionre.size(); m++)
    {
        combcli.push_back(unionre[m]);
    }

    clipper->AddClip(combcli);
    Clipper2Lib::Paths64 clipperSheetNfp = InnerNfp;
    clipper->AddSubject(clipperSheetNfp);
    if (!clipper->Execute(Clipper2Lib::ClipType::Difference, Clipper2Lib::FillRule::EvenOdd, finalNfp))
    {
        delete clipper;
        return false;
    }
    if (combclison.size() > 0)
    {
        for (size_t j = 0; j < combclison.size(); j++)
        {
            if (GlobalMath::polygonInPolygon(combclison[j], sheet)) //可以更加完善一点
            {
                finalNfp.AddChild(combclison[j]);
            }
        }
    }
    delete clipper;
    return true;

}

Clipper2Lib::Paths64 NfpAlg::translatePolygonOnResult(Clipper2Lib::Paths64 placed, std::vector<std::vector<double>> result)
{
    Clipper2Lib::Paths64 shiftPlaced;
    for (size_t i = 0; i < placed.size(); i++)//将已排版部件位移到排样区域
    {
        shiftPlaced.push_back(GlobalMath::translate(placed[i], result[i][0], result[i][1]));
    }
    return shiftPlaced;
}

Clipper2Lib::Paths64 NfpAlg::getAllOuterNfp(Clipper2Lib::Paths64& placed, std::vector<std::vector<double>>& rVector, Clipper2Lib::Path64& part)
{
    if (placed.size() == 0)
    {
        return {};
    }
    size_t startindex = 0;
    Clipper2Lib::Path64 nfp = {};
    Clipper2Lib::Paths64 nfps = {};
    for (size_t j = startindex; j < placed.size(); j++)
    {
        nfp = getOuterNfp(placed[j], part); //获取和已排放部件的NFP
        if (nfp.size() == 0)
        {
            return {};
        }
        nfps.push_back(GlobalMath::translate(nfp, rVector[j][0], rVector[j][1]));
    }
    return nfps;
}

Clipper2Lib::Path64 NfpAlg::polytreeToPoints(Clipper2Lib::PolyTree64& paths)
{
    auto finalNfp_Parths = Clipper2Lib::PolyTreeToPaths64(paths);
    Clipper2Lib::Path64 re;
    for (Clipper2Lib::Path64 nfp : finalNfp_Parths)
    {
        for (Clipper2Lib::Point64 point : nfp)
        {
            re.push_back(point);
        }
    }

     return re;

}
