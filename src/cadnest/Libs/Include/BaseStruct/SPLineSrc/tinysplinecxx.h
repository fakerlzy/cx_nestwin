#pragma once

#include "tinyspline.h"
#include <vector>
#include <string>

#ifndef TINYSPLINECXX_API
#define  TINYSPLINECXX_API TINYSPLINE_API
#endif

#ifdef SWIG
#define std_real_vector_in std::vector<tinyspline_1::real> *
#define std_real_vector_out std::vector<tinyspline_1::real> *
#else
#define std_real_vector_in std::vector<tinyspline_1::real> &
#define std_real_vector_out std::vector<tinyspline_1::real>
#endif

#ifdef tinyspline_1_EMSCRIPTEN
#include <stdexcept>
void inline cannotWrite() {
    throw std::runtime_error("cannot write read-only property");
}

std::string exceptionMessage(int ptr) {
    return std::string(reinterpret_cast<std::exception*>(ptr)->what());
}
#endif

namespace tinyspline_1 {
    typedef tsReal real;
    class BSpline_1;

    class TINYSPLINECXX_API DeBoorNet {
    public:
        /* Constructors & Destructors */
        DeBoorNet(const DeBoorNet& other);
        ~DeBoorNet();

        /* Operators */
        DeBoorNet& operator=(const DeBoorNet& other);

        /* Accessors */
        real knot() const;
        size_t index() const;
        size_t multiplicity() const;
        size_t numInsertions() const;
        size_t dimension() const;
        std::vector<real> points() const;
        std::vector<real> result() const;
        tsDeBoorNet* data();

        /* Debug */
        std::string toString() const;

    private:
        tsDeBoorNet net;

        /* Constructors & Destructors */
        explicit DeBoorNet(tsDeBoorNet& data);

        friend class BSpline_1;

#ifdef tinyspline_1_EMSCRIPTEN
    public:
        DeBoorNet() : net(ts_deboornet_init()) {}
        void setKnot(real) { cannotWrite(); }
        void setIndex(size_t) { cannotWrite(); }
        void setMultiplicity(size_t) { cannotWrite(); }
        void setNumInsertions(size_t) { cannotWrite(); }
        void setDimension(size_t) { cannotWrite(); }
        void setPoints(std::vector<real>) { cannotWrite(); }
        void setResult(std::vector<real>) { cannotWrite(); }
#endif
    };

    class TINYSPLINECXX_API Domain {
    public:
        /* Constructors & Destructors */
        Domain(tsReal min, tsReal max);
        Domain(const Domain& other);

        /* Operators */
        Domain& operator=(const Domain& other);

        /* Accessors */
        real dmin() const;
        real dmax() const;

        /* Debug */
        std::string toString() const;

    private:
        real _min;
        real _max;

#ifdef tinyspline_1_EMSCRIPTEN
    public:
        Domain() : _min(TS_DOMAIN_DEFAULT_MIN), _max(TS_DOMAIN_DEFAULT_MAX) {}
        void setMin(real) { cannotWrite(); }
        void setMax(real) { cannotWrite(); }
#endif
    };

    class TINYSPLINECXX_API BSpline_1 {
    public:
        typedef tsBSpline_1Type type;

        /* Constructors & Destructors */
        BSpline_1();
        BSpline_1(const BSpline_1& other);
        explicit BSpline_1(size_t numControlPoints, size_t dimension = 2,
            size_t degree = 3,
            tinyspline_1::BSpline_1::type type = TS_CLAMPED);
        ~BSpline_1();

        /* Create from static method */
        static BSpline_1 interpolateCubicNatural(const std_real_vector_in points,
            size_t dimension);
        static BSpline_1 interpolateCatmullRom(const std_real_vector_in points,
            size_t dimension, tsReal alpha = (tsReal)0.5f,
            std::vector<tinyspline_1::real>* first = NULL,
            std::vector<tinyspline_1::real>* last = NULL,
            tsReal epsilon = TS_CONTROL_POINT_EPSILON);
        static BSpline_1 parseJson(std::string json);
        static BSpline_1 load(std::string path);

        /* Operators */
        BSpline_1& operator=(const BSpline_1& other);
        DeBoorNet operator()(real u) const;

        /* Accessors */
        size_t degree() const;
        size_t order() const;
        size_t dimension() const;
        std::vector<real> controlPoints() const;
        std_real_vector_out controlPointAt(size_t index) const;
        std::vector<real> knots() const;
        real knotAt(size_t index) const;

        /* Query */
        size_t numControlPoints() const;
        DeBoorNet eval(real u) const;
        std_real_vector_out evalAll(const std_real_vector_in us) const;
        std_real_vector_out sample(size_t num = 0) const;
        DeBoorNet bisect(real value, real epsilon = TS_CONTROL_POINT_EPSILON,
            bool persnickety = false, size_t index = 0,
            bool ascending = true, size_t maxIter = 30) const;
        Domain domain() const;
        bool isClosed(real epsilon = TS_CONTROL_POINT_EPSILON) const;

        /* Serialization */
        std::string toJson() const;
        void save(std::string path) const;

        /* Modifications */
        void setControlPoints(const std::vector<real>& ctrlp);
        void setControlPointAt(size_t index, const std_real_vector_in ctrlp);
        void setKnots(const std::vector<real>& knots);
        void setKnotAt(size_t index, real knot);

        /* Transformations */
        BSpline_1 insertKnot(real u, size_t n) const;
        BSpline_1 split(real u) const;
        BSpline_1 tension(real tension) const;
        BSpline_1 toBeziers() const;
        BSpline_1 derive(size_t n = 1,
            real epsilon = TS_CONTROL_POINT_EPSILON) const;

        /* Debug */
        std::string toString() const;

    private:
        tsBSpline_1 spline;

        /* Constructors & Destructors */
        explicit BSpline_1(tsBSpline_1& data);

#ifdef tinyspline_1_EMSCRIPTEN
    public:
        std_real_vector_out sample0() const { return sample(); }
        std_real_vector_out sample1(size_t num) const { return sample(num); }
        BSpline_1 derive0() const { return derive(); }
        BSpline_1 derive1(size_t n) const { return derive(n); }
        BSpline_1 derive2(size_t n, real eps) const { return derive(n, eps); }
#endif
    };

    class TINYSPLINECXX_API Utils {
    public:
        static bool knotsEqual(real x, real y);

    private:
        Utils() {}
    };
};

#ifdef tinyspline_1_EMSCRIPTEN
// https://emscripten.org/docs/porting/connecting_cpp_and_javascript/embind.html
// https://emscripten.org/docs/api_reference/bind.h.html
#include <emscripten/bind.h>
using namespace emscripten;
using namespace tinyspline_1;
EMSCRIPTEN_BINDINGS(tinyspline_1) {
    function("exceptionMessage", &exceptionMessage);

    value_object<DeBoorNet>("DeBoorNet")
        .field("knot", &DeBoorNet::knot, &DeBoorNet::setKnot)
        .field("index", &DeBoorNet::index, &DeBoorNet::setIndex)
        .field("multiplicity", &DeBoorNet::multiplicity,
            &DeBoorNet::setMultiplicity)
        .field("numInsertions", &DeBoorNet::numInsertions,
            &DeBoorNet::setNumInsertions)
        .field("dimension", &DeBoorNet::dimension,
            &DeBoorNet::setDimension)
        .field("points", &DeBoorNet::points, &DeBoorNet::setPoints)
        .field("result", &DeBoorNet::result, &DeBoorNet::setResult)
        ;

    value_object<Domain>("Domain")
        .field("min", &Domain::min, &Domain::setMin)
        .field("max", &Domain::max, &Domain::setMax)
        ;

    class_<BSpline_1>("BSpline_1")
        .constructor<>()
        //.constructor<BSpline_1>()
        .constructor<size_t>()
        .constructor<size_t, size_t>()
        .constructor<size_t, size_t, size_t>()
        .constructor<size_t, size_t, size_t, BSpline_1::type>()

        .class_function("interpolateCubicNatural",
            &BSpline_1::interpolateCubicNatural)
        .class_function("interpolateCatmullRom",
            &BSpline_1::interpolateCatmullRom,
            allow_raw_pointers())
        .class_function("parseJson", &BSpline_1::parseJson)

        .property("degree", &BSpline_1::degree)
        .property("order", &BSpline_1::order)
        .property("dimension", &BSpline_1::dimension)
        .property("controlPoints", &BSpline_1::controlPoints,
            &BSpline_1::setControlPoints)
        .property("knots", &BSpline_1::knots, &BSpline_1::setKnots)
        .property("domain", &BSpline_1::domain)

        /* Property by index */
        .function("controlPointAt", &BSpline_1::controlPointAt)
        .function("setControlPointAt", &BSpline_1::setControlPointAt)
        .function("knotAt", &BSpline_1::knotAt)
        .function("setKnotAt", &BSpline_1::setKnotAt)

        /* Query */
        .function("numControlPoints", &BSpline_1::numControlPoints)
        .function("eval", &BSpline_1::eval)
        .function("evalAll", &BSpline_1::evalAll)
        .function("sample",
            select_overload<std_real_vector_out() const>
            (&BSpline_1::sample0))
        .function("sample",
            select_overload<std_real_vector_out(size_t) const>
            (&BSpline_1::sample1))
        .function("sample", &BSpline_1::sample)
        .function("bisect", &BSpline_1::bisect)
        .function("isClosed", &BSpline_1::isClosed)

        /* Serialization */
        .function("toJson", &BSpline_1::toJson)

        /* Transformations */
        .function("insertKnot", &BSpline_1::insertKnot)
        .function("split", &BSpline_1::split)
        .function("tension", &BSpline_1::tension)
        .function("toBeziers", &BSpline_1::toBeziers)
        .function("derive",
            select_overload<BSpline_1() const>
            (&BSpline_1::derive0))
        .function("derive",
            select_overload<BSpline_1(size_t) const>
            (&BSpline_1::derive1))
        .function("derive",
            select_overload<BSpline_1(size_t, real) const>
            (&BSpline_1::derive2))

        /* Debug */
        .function("toString", &BSpline_1::toString)
        ;

    enum_<BSpline_1::type>("BSpline_1Type")
        .value("OPENED", BSpline_1::type::TS_OPENED)
        .value("CLAMPED", BSpline_1::type::TS_CLAMPED)
        .value("BEZIERS", BSpline_1::type::TS_BEZIERS)
        ;
}

// Map: std::vector <--> JS array
// https://github.com/emscripten-core/emscripten/issues/11070#issuecomment-717675128
namespace emscripten {
    namespace internal {
        template <typename T, typename Allocator>
        struct BindingType<std::vector<T, Allocator>> {
            using ValBinding = BindingType<val>;
            using WireType = ValBinding::WireType;

            static WireType toWireType(
                const std::vector<T, Allocator>& vec) {
                return ValBinding::toWireType(val::array(vec));
            }

            static std::vector<T, Allocator> fromWireType(WireType value) {
                return vecFromJSArray<T>(
                    ValBinding::fromWireType(value));
            }
        };

        template <typename T>
        struct TypeID<T,
            typename std::enable_if_t<std::is_same<
            typename Canonicalized<T>::type,
            std::vector<typename Canonicalized<T>::type::value_type,
            typename Canonicalized<T>::type::allocator_type>>::value>> {
            static constexpr TYPEID get() {
                return TypeID<val>::get();
            }
        };
    }  // namespace internal
}  // namespace emscripten
#endif
