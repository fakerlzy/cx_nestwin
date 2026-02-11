#include "SPLineSrc/tinysplinecxx.h"

#include <SPLineSrc/tinyspline.h>

#include <stdexcept>
#include <cstdio>
#include <sstream>
#include <malloc.h>
#include <iosfwd>
#include <string>
#include <vector>

/* Suppress some useless MSVC warnings. */
#ifdef _MSC_VER
#pragma warning(push)
/* address of dllimport */
#pragma warning(disable:4232)
/* binding rvalues to non-const references */
#pragma warning(disable:4350)
/* unreferenced inline function */
#pragma warning(disable:4514)
/* function not inlined */
#pragma warning(disable:4710)
/* byte padding */
#pragma warning(disable:4820)
/* meaningless deprecation */
#pragma warning(disable:4996)
/* Spectre mitigation */
#pragma warning(disable:5045)
#endif

#ifdef SWIG
#define std_real_vector_init new std::vector<tinyspline_1::real>
#define std_real_vector_read(var) var->
#else
#define std_real_vector_init std::vector<tinyspline_1::real>
#define std_real_vector_read(var) var.
#endif

/******************************************************************************
*                                                                             *
* DeBoorNet                                                                   *
*                                                                             *
******************************************************************************/
tinyspline_1::DeBoorNet::DeBoorNet(tsDeBoorNet& data)
    : net(ts_deboornet_init())
{
    ts_deboornet_move(&data, &net);
}

tinyspline_1::DeBoorNet::DeBoorNet(const tinyspline_1::DeBoorNet& other)
    : net(ts_deboornet_init())
{
    tsStatus status;
    if (ts_deboornet_copy(&other.net, &net, &status))
        throw std::runtime_error(status.message);
}

tinyspline_1::DeBoorNet::~DeBoorNet()
{
    ts_deboornet_free(&net);
}

tinyspline_1::DeBoorNet& tinyspline_1::DeBoorNet::operator=(
    const tinyspline_1::DeBoorNet& other)
{
    if (&other != this) {
        tsDeBoorNet data = ts_deboornet_init();
        tsStatus status;
        if (ts_deboornet_copy(&other.net, &data, &status))
            throw std::runtime_error(status.message);
        ts_deboornet_free(&net);
        ts_deboornet_move(&data, &net);
    }
    return *this;
}

tinyspline_1::real tinyspline_1::DeBoorNet::knot() const
{
    return ts_deboornet_knot(&net);
}

size_t tinyspline_1::DeBoorNet::index() const
{
    return ts_deboornet_index(&net);
}

size_t tinyspline_1::DeBoorNet::multiplicity() const
{
    return ts_deboornet_multiplicity(&net);
}

size_t tinyspline_1::DeBoorNet::numInsertions() const
{
    return ts_deboornet_num_insertions(&net);
}

size_t tinyspline_1::DeBoorNet::dimension() const
{
    return ts_deboornet_dimension(&net);
}

std::vector<tinyspline_1::real> tinyspline_1::DeBoorNet::points() const
{
    tsReal* points;
    tsStatus status;
    if (ts_deboornet_points(&net, &points, &status))
        throw std::runtime_error(status.message);
    size_t num_points = ts_deboornet_num_points(&net);
    tinyspline_1::real* begin = points;
    tinyspline_1::real* end = begin + num_points * dimension();
    std::vector<tinyspline_1::real> vec =
        std::vector<tinyspline_1::real>(begin, end);
    free(points);
    return vec;
}

std::vector<tinyspline_1::real> tinyspline_1::DeBoorNet::result() const
{
    tsReal* result;
    tsStatus status;
    if (ts_deboornet_result(&net, &result, &status))
        throw std::runtime_error(status.message);
    size_t num_result = ts_deboornet_num_result(&net);
    tinyspline_1::real* begin = result;
    tinyspline_1::real* end = begin + num_result * dimension();
    std::vector<tinyspline_1::real> vec =
        std::vector<tinyspline_1::real>(begin, end);
    free(result);
    return vec;
}

tsDeBoorNet* tinyspline_1::DeBoorNet::data()
{
    return &net;
}

std::string tinyspline_1::DeBoorNet::toString() const
{
    std::ostringstream oss;
    oss << "DeBoorNet{";
    oss << "knot: " << knot();
    oss << ", index: " << index();
    oss << ", multiplicity: " << multiplicity();
    oss << ", insertions: " << numInsertions();
    oss << ", dimension: " << dimension();
    oss << ", points: " << ts_deboornet_num_points(&net);
    oss << "}";
    return oss.str();
}

/******************************************************************************
*                                                                             *
* Domain                                                                      *
*                                                                             *
******************************************************************************/
tinyspline_1::Domain::Domain(tinyspline_1::real min, tinyspline_1::real max)
{
    _min = min;
    _max = max;
}

tinyspline_1::Domain::Domain(const tinyspline_1::Domain& other)
{
    _min = other._min;
    _max = other._max;
}

tinyspline_1::Domain& tinyspline_1::Domain::operator=(
    const tinyspline_1::Domain& other)
{
    if (&other != this) {
        _min = other.dmin();
        _max = other.dmax();
    }
    return *this;
}

tinyspline_1::real tinyspline_1::Domain::dmin() const
{
    return _min;
}

tinyspline_1::real tinyspline_1::Domain::dmax() const
{
    return _max;
}

std::string tinyspline_1::Domain::toString() const
{
    std::ostringstream oss;
    oss << "Domain{min: " << _min << ", max: " << _max << "}";
    return oss.str();
}

/******************************************************************************
*                                                                             *
* BSpline_1                                                                     *
*                                                                             *
******************************************************************************/
tinyspline_1::BSpline_1::BSpline_1(tsBSpline_1& data)
    : spline(ts_bspline_init())
{
    ts_bspline_move(&data, &spline);
}

tinyspline_1::BSpline_1::BSpline_1()
    : spline(ts_bspline_init())
{
    tsReal ctrlp[3] = { 0, 0, 0 };
    tsStatus status;
    if (ts_bspline_new(1, 3, 0, TS_CLAMPED, &spline, &status))
        throw std::runtime_error(status.message);
    if (ts_bspline_set_control_points(&spline, ctrlp, &status))
        throw std::runtime_error(status.message);
}

tinyspline_1::BSpline_1::BSpline_1(const tinyspline_1::BSpline_1& other)
    : spline(ts_bspline_init())
{
    tsStatus status;
    if (ts_bspline_copy(&other.spline, &spline, &status))
        throw std::runtime_error(status.message);
}

tinyspline_1::BSpline_1::BSpline_1(size_t numControlPoints, size_t dimension,
    size_t degree, tinyspline_1::BSpline_1::type type)
    : spline(ts_bspline_init())
{
    tsStatus status;
    if (ts_bspline_new(numControlPoints, dimension, degree, type, &spline,
        &status))
        throw std::runtime_error(status.message);
}

tinyspline_1::BSpline_1::~BSpline_1()
{
    ts_bspline_free(&spline);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::interpolateCubicNatural(
    const std_real_vector_in points, size_t dimension)
{
    if (dimension == 0)
        throw std::runtime_error("unsupported dimension: 0");
    if (std_real_vector_read(points)size() % dimension != 0)
        throw std::runtime_error("#points % dimension != 0");
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_interpolate_cubic_natural(
        std_real_vector_read(points)data(),
        std_real_vector_read(points)size() / dimension,
        dimension, &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::interpolateCatmullRom(
    const std_real_vector_in points, size_t dimension, tsReal alpha,
    std::vector<tinyspline_1::real>* first,
    std::vector<tinyspline_1::real>* last, tsReal epsilon)
{
    if (dimension == 0)
        throw std::runtime_error("unsupported dimension: 0");
    if (std_real_vector_read(points)size() % dimension != 0)
        throw std::runtime_error("#points % dimension != 0");
    tsReal* fst = NULL;
    if (first && first->size() >= dimension)
        fst = first->data();
    tsReal* lst = NULL;
    if (last && last->size() >= dimension)
        lst = last->data();
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_interpolate_catmull_rom(
        std_real_vector_read(points)data(),
        std_real_vector_read(points)size() / dimension,
        dimension, alpha, fst, lst, epsilon, &data,
        &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::parseJson(std::string json)
{
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_parse_json(json.c_str(), &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::load(std::string path)
{
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_load(path.c_str(), &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1& tinyspline_1::BSpline_1::operator=(
    const tinyspline_1::BSpline_1& other)
{
    if (&other != this) {
        tsBSpline_1 data = ts_bspline_init();
        tsStatus status;
        if (ts_bspline_copy(&other.spline, &data, &status))
            throw std::runtime_error(status.message);
        ts_bspline_free(&spline);
        ts_bspline_move(&data, &spline);
    }
    return *this;
}

tinyspline_1::DeBoorNet tinyspline_1::BSpline_1::operator()(tinyspline_1::real u) const
{
    return eval(u);
}

size_t tinyspline_1::BSpline_1::degree() const
{
    return ts_bspline_degree(&spline);
}

size_t tinyspline_1::BSpline_1::order() const
{
    return ts_bspline_order(&spline);
}

size_t tinyspline_1::BSpline_1::dimension() const
{
    return ts_bspline_dimension(&spline);
}

std::vector<tinyspline_1::real> tinyspline_1::BSpline_1::controlPoints() const
{
    tsReal* ctrlp;
    tsStatus status;
    if (ts_bspline_control_points(&spline, &ctrlp, &status))
        throw std::runtime_error(status.message);
    size_t num_ctrlp = ts_bspline_num_control_points(&spline);
    tinyspline_1::real* begin = ctrlp;
    tinyspline_1::real* end = begin + num_ctrlp * dimension();
    std::vector<tinyspline_1::real> vec =
        std::vector<tinyspline_1::real>(begin, end);
    free(ctrlp);
    return vec;
}

std_real_vector_out tinyspline_1::BSpline_1::controlPointAt(size_t index) const
{
    tsReal* ctrlp;
    tsStatus status;
    if (ts_bspline_control_point_at(&spline, index, &ctrlp, &status))
        throw std::runtime_error(status.message);
    tinyspline_1::real* begin = ctrlp;
    tinyspline_1::real* end = begin + dimension();
    std_real_vector_out vec = std_real_vector_init(begin, end);
    free(ctrlp);
    return vec;
}

std::vector<tinyspline_1::real> tinyspline_1::BSpline_1::knots() const
{
    tsReal* knots;
    tsStatus status;
    if (ts_bspline_knots(&spline, &knots, &status))
        throw std::runtime_error(status.message);
    size_t num_knots = ts_bspline_num_knots(&spline);
    tinyspline_1::real* begin = knots;
    tinyspline_1::real* end = begin + num_knots;
    std::vector<tinyspline_1::real> vec =
        std::vector<tinyspline_1::real>(begin, end);
    free(knots);
    return vec;
}

tinyspline_1::real tinyspline_1::BSpline_1::knotAt(size_t index) const
{
    tsReal knot;
    tsStatus status;
    if (ts_bspline_knot_at(&spline, index, &knot, &status))
        throw std::runtime_error(status.message);
    return knot;
}

size_t tinyspline_1::BSpline_1::numControlPoints() const
{
    return ts_bspline_num_control_points(&spline);
}

tinyspline_1::DeBoorNet tinyspline_1::BSpline_1::eval(tinyspline_1::real u) const
{
    tsDeBoorNet net = ts_deboornet_init();
    tsStatus status;
    if (ts_bspline_eval(&spline, u, &net, &status))
        throw std::runtime_error(status.message);
    return tinyspline_1::DeBoorNet(net);
}

std_real_vector_out tinyspline_1::BSpline_1::evalAll(
    const std_real_vector_in us) const
{
    tinyspline_1::real* points;
    tsStatus status;
    if (ts_bspline_eval_all(&spline, std_real_vector_read(us)data(),
        std_real_vector_read(us)size(), &points, &status)) {
        throw std::runtime_error(status.message);
    }
    tinyspline_1::real* begin = points;
    tinyspline_1::real* end = begin +
        std_real_vector_read(us)size() * dimension();
    std_real_vector_out vec = std_real_vector_init(begin, end);
    free(points);
    return vec;
}

std_real_vector_out tinyspline_1::BSpline_1::sample(size_t num) const
{
    tinyspline_1::real* points;
    size_t actualNum;
    tsStatus status;
    if (ts_bspline_sample(&spline, num, &points, &actualNum, &status)) {
        throw std::runtime_error(status.message);
    }
    tinyspline_1::real* begin = points;
    tinyspline_1::real* end = begin + actualNum * dimension();
    std_real_vector_out vec = std_real_vector_init(begin, end);
    free(points);
    return vec;
}

tinyspline_1::DeBoorNet tinyspline_1::BSpline_1::bisect(tinyspline_1::real value,
    tinyspline_1::real epsilon, bool persnickety, size_t index,
    bool ascending, size_t maxIter) const
{
    tsDeBoorNet net = ts_deboornet_init();
    tsStatus status;
    if (ts_bspline_bisect(&spline, value, epsilon, persnickety, index,
        ascending, maxIter, &net, &status))
        throw std::runtime_error(status.message);
    return DeBoorNet(net);
}

tinyspline_1::Domain tinyspline_1::BSpline_1::domain() const
{
    real min, max;
    ts_bspline_domain(&spline, &min, &max);
    return Domain(min, max);
}

bool tinyspline_1::BSpline_1::isClosed(tinyspline_1::real epsilon) const
{
    int closed = 0;
    tsStatus status;
    if (ts_bspline_is_closed(&spline, epsilon, &closed, &status))
        throw std::runtime_error(status.message);
    return closed == 1;
}

std::string tinyspline_1::BSpline_1::toJson() const
{
    char* json;
    tsStatus status;
    if (ts_bspline_to_json(&spline, &json, &status))
        throw std::runtime_error(status.message);
    std::string string(json);
    free(json);
    return string;
}

void tinyspline_1::BSpline_1::save(std::string path) const
{
    tsStatus status;
    if (ts_bspline_save(&spline, path.c_str(), &status))
        throw std::runtime_error(status.message);
}

void tinyspline_1::BSpline_1::setControlPoints(
    const std::vector<tinyspline_1::real>& ctrlp)
{
    size_t expected = ts_bspline_len_control_points(&spline);
    size_t actual = ctrlp.size();
    if (expected != actual) {
        char expected_str[32];
        char actual_str[32];
        //		sprintf(expected_str, "%lu", (unsigned long) expected);
        //		sprintf(actual_str, "%lu", (unsigned long) actual);
        throw std::runtime_error(
            "Expected size: " + std::string(expected_str) +
            ", Actual size: " + std::string(actual_str));
    }
    tsStatus status;
    if (ts_bspline_set_control_points(&spline, ctrlp.data(), &status))
        throw std::runtime_error(status.message);
}

void tinyspline_1::BSpline_1::setControlPointAt(size_t index,
    const std_real_vector_in ctrlp)
{
    size_t actual = std_real_vector_read(ctrlp)size();
    size_t expected = dimension();
    if (expected != actual) {
        char expected_str[32];
        char actual_str[32];
        sprintf(expected_str, "%lu", (unsigned long)expected);
        sprintf(actual_str, "%lu", (unsigned long)actual);
        throw std::runtime_error(
            "Expected size: " + std::string(expected_str) +
            ", Actual size: " + std::string(actual_str));
    }
    tsStatus status;
    tsError err = ts_bspline_set_control_point_at(
        &spline, index, std_real_vector_read(ctrlp)data(), &status);
    if (err < 0)
        throw std::runtime_error(status.message);
}

void tinyspline_1::BSpline_1::setKnots(const std::vector<tinyspline_1::real>& knots)
{
    size_t expected = ts_bspline_num_knots(&spline);
    size_t actual = knots.size();
    if (expected != actual) {
        char expected_str[32];
        char actual_str[32];
        sprintf(expected_str, "%lu", (unsigned long)expected);
        sprintf(actual_str, "%lu", (unsigned long)actual);
        throw std::runtime_error(
            "Expected size: " + std::string(expected_str) +
            ", Actual size: " + std::string(actual_str));
    }
    tsStatus status;
    if (ts_bspline_set_knots(&spline, knots.data(), &status))
        throw std::runtime_error(status.message);
}

void tinyspline_1::BSpline_1::setKnotAt(size_t index, tinyspline_1::real knot)
{
    tsStatus status;
    if (ts_bspline_set_knot_at(&spline, index, knot, &status))
        throw std::runtime_error(status.message);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::insertKnot(tinyspline_1::real u,
    size_t n) const
{
    tsBSpline_1 data = ts_bspline_init();
    size_t k;
    tsStatus status;
    if (ts_bspline_insert_knot(&spline, u, n, &data, &k, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::split(tinyspline_1::real u) const
{
    tsBSpline_1 data = ts_bspline_init();
    size_t k;
    tsStatus status;
    if (ts_bspline_split(&spline, u, &data, &k, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::tension(
    tinyspline_1::real tension) const
{
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_tension(&spline, tension, &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::toBeziers() const
{
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_to_beziers(&spline, &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

tinyspline_1::BSpline_1 tinyspline_1::BSpline_1::derive(size_t n, real epsilon) const
{
    tsBSpline_1 data = ts_bspline_init();
    tsStatus status;
    if (ts_bspline_derive(&spline, n, epsilon, &data, &status))
        throw std::runtime_error(status.message);
    return BSpline_1(data);
}

std::string tinyspline_1::BSpline_1::toString() const
{
    Domain d = domain();
    std::ostringstream oss;
    oss << "BSpline_1{";
    oss << "dimension: " << dimension();
    oss << ", degree: " << degree();
    oss << ", domain: [" << d.dmin() << ", " << d.dmax() << "]";
    oss << ", control points: " << numControlPoints();
    oss << ", knots: " << ts_bspline_num_knots(&spline);
    oss << "}";
    return oss.str();
}

/******************************************************************************
*                                                                             *
* Utils                                                                       *
*                                                                             *
******************************************************************************/
bool tinyspline_1::Utils::knotsEqual(tinyspline_1::real x, tinyspline_1::real y)
{
    return ts_knots_equal(x, y) == 1;
}

#ifdef _MSC_VER
#pragma warning(pop)
#endif