#pragma once
// Bezier curves (Aula 12): parametric (Bernstein) and De Casteljau subdivision.
#include "core.h"

long long Factorial(int n);
float BinomialCoefficient(int n, int i);
float BernsteinPolynomial(int i, int n, float t);
float EstimateControlPolygonLength(const std::vector<Point> &pts);
Point EvaluateBezierParametric(const std::vector<Point> &controlPoints, float t);
std::vector<Point> ParametricBezierCurve(const std::vector<Point> &controlPoints);
void DeCasteljauRecursive(const std::vector<Point>& controlPoints, std::vector<Point>& curvePoints, int depth = 0);
std::vector<Point> DeCasteljauBezierCurve(const std::vector<Point> &controlPoints);
