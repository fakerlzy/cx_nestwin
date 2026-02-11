#pragma once
//Eigen
#include <ThirdParty/eigen-3.4.0/Eigen/Dense>
#include <vector>

using namespace Eigen;

//typedef Eigen::Vector3d Vector3d;

class CBSpline_1
{
public:
    static CBSpline_1 CubicInterpolate(const std::vector<Vector3d>& vecFitVec3ds);

    static CBSpline_1 CubicApproximate(const std::vector<Vector3d>& vecFitPoints, double alpha, double beta);

    static void WMatrix(Eigen::MatrixXd& W, int n, int p, const std::vector<double>& u);

    static void _SecondDerivativeCoefficient(int i, const std::vector<double>& u, std::vector<std::pair<double, double>>& a_b_array);

    static double PolynomialIntegral(double quad, double linear, double con, double start, double end);

    void BasisFunc(const double vecKnotsI, const int i, std::vector<double>& basis_func);

    void Subdeviding(double u, CBSpline_1& sub_left, CBSpline_1& sub_right);

    void _subdeviding(double u, int k, const std::vector<double>& knots, const std::vector<Vector3d>& cv, std::vector<Vector3d>& cv_left, std::vector<Vector3d>& cv_right);

    Vector3d Evaluate(double u);

    void Tesselation(double tolerance, std::vector<Vector3d>& points);

    void _tesselation(std::vector<Vector3d>& cv, std::vector<double>& knots, std::vector<Vector3d>& points, double tolerance, int k_s, int k_e, int c_s, int c_e);

    void InsertKnot(double u);

    void generateKnots(const std::vector<Vector3d>& vecFitPoints);

public:

    int m_nDegree = 3;
    std::vector<double> m_vecKnots;

    std::vector<Vector3d> m_vecCVs;
};

double Vec3dDistance(Vector3d p1, Vector3d p2);

double PointLineDistance(Vector3d p0, Vector3d ps, Vector3d pe);

void BesselTanget(const Vector3d& p0, const Vector3d& p1, const Vector3d& p2, Vector3d& p0deriv, Vector3d& p1deriv, Vector3d& p2deriv);
