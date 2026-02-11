#ifndef NFP_ALG_H
#define NFP_ALG_H
#include "clipper2/clipper.h"
#include"global.h"
class DLL_EXPORT NfpAlg
{
public:
    NfpAlg();
    ~NfpAlg();

    static Clipper2Lib::Paths64 Minkowski(const Clipper2Lib::Path64& pattern, const Clipper2Lib::Path64& path, bool isSum, bool isClosed);

    static Clipper2Lib::Path64 getNfp(Clipper2Lib::Paths64& paths, bool inside);

    static Clipper2Lib::Paths64 getInnerNfp(Clipper2Lib::Path64 sheet, Clipper2Lib::Path64 part);

    static Clipper2Lib::Path64 getOuterNfp(Clipper2Lib::Path64& partA, Clipper2Lib::Path64& partB);

    static bool booleanDifference(Clipper2Lib::Paths64 InnerNfp, Clipper2Lib::Paths64 unionre, Clipper2Lib::Path64 sheet, Clipper2Lib::PolyTree64& finalNfp);

    static Clipper2Lib::Paths64 translatePolygonOnResult(Clipper2Lib::Paths64 placed, std::vector<std::vector<double>> result);

    static Clipper2Lib::Paths64 getAllOuterNfp(Clipper2Lib::Paths64& placed, std::vector<std::vector<double>>& rVector, Clipper2Lib::Path64& part);

    static Clipper2Lib::Path64 polytreeToPoints(Clipper2Lib::PolyTree64& paths);
private:
};
#endif // !1
