#include "bezier.h"
#include <cmath>
using namespace std;

long long Factorial(int n) {
    if (n <= 1) return 1;
    long long result = 1;
    for (int i = 2; i <= n; ++i) {
        result = result * i;
    }
    return result;
}

float BinomialCoefficient(int n, int i) {
    return (float)Factorial(n) / (Factorial(i) * Factorial(n - i));
}

float BernsteinPolynomial(int i, int n, float t) { //influence
    float coef = BinomialCoefficient(n, i);
    return coef * powf(t, i) * powf(1.0f - t, n - i);
}

float EstimateControlPolygonLength(const vector<Point> &pts) {
    float len = 0.0f;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        len += hypot((float)(pts[i+1].x - pts[i].x), (float)(pts[i+1].y - pts[i].y));
    }
    return len;
}

Point EvaluateBezierParametric(const vector<Point> &controlPoints, float t) {
    int n = controlPoints.size() - 1;
    float x = 0.0f;
    float y = 0.0f;

    for (int i = 0; i <= n; ++i) {
        float weight = BernsteinPolynomial(i, n, t);
        x += controlPoints[i].x * weight;
        y += controlPoints[i].y * weight;
    }

    return { (int)roundf(x), (int)roundf(y) };
}

vector<Point> ParametricBezierCurve(const vector<Point> &controlPoints) {
    vector<Point> curvePoints;
    if ( controlPoints.empty() ) return curvePoints;

    float length = EstimateControlPolygonLength(controlPoints);
    float step = 1.0f / (length * 2.0f);
    if (step > 0.05f) step = 0.05f;

    for (float t = 0.0f; t <= 1.0f; t += step) {
        curvePoints.push_back(EvaluateBezierParametric(controlPoints, t));
    }
    curvePoints.push_back(EvaluateBezierParametric(controlPoints, 1.0f));

    return curvePoints;
}
/*
Point EvaluateDeCasteljau(const vector<Point> &controlPoints, float t) {
    if (controlPoints.empty()) return {0, 0};

    struct PointF {
        float x;
        float y;
    };

    PointF temp[64]; 
    size_t n = controlPoints.size();
    if (n > 64) n = 64; 

    for (size_t i = 0; i < n; ++i) {
        temp[i] = { (float)controlPoints[i].x, (float)controlPoints[i].y };
    }

    for (size_t level = 1; level < n; ++level) {
        for (size_t i = 0; i < n - level; ++i) {
            temp[i].x = (1.0f - t) * temp[i].x + t * temp[i + 1].x;
            temp[i].y = (1.0f - t) * temp[i].y + t * temp[i + 1].y;
        }
    }

    return { (int)roundf(temp[0].x), (int)roundf(temp[0].y) };
}

vector<Point> DeCasteljauBezierCurve(const vector<Point> &controlPoints) {
    vector<Point> curvePoints;
    if (controlPoints.empty()) return curvePoints;

    float length = EstimateControlPolygonLength(controlPoints);
    float step = 1.0f / (length * 2.0f);
    if (step > 0.05f) step = 0.05f;

    for (float t = 0.0f; t <= 1.0f; t += step) {
        curvePoints.push_back(EvaluateDeCasteljau(controlPoints, t));
    }
    curvePoints.push_back(EvaluateDeCasteljau(controlPoints, 1.0f));

    return curvePoints;
}
*/
void DeCasteljauRecursive(const vector<Point>& controlPoints, vector<Point>& curvePoints, int depth) {
    if (controlPoints.empty() || depth > 8) return;

    size_t n = controlPoints.size();
    if (n > 64) n = 64;

    struct PointF { float x, y; };
    PointF table[64][64];

    for (size_t i = 0; i < n; ++i) {
        table[0][i] = { (float)controlPoints[i].x, (float)controlPoints[i].y };
    }

    if (abs(controlPoints.front().x - controlPoints.back().x) <= 1 && 
        abs(controlPoints.front().y - controlPoints.back().y) <= 1) {
        return;
    }

    for (size_t j = 1; j < n; ++j) {
        for (size_t i = 0; i < n - j; ++i) {
            table[j][i].x = 0.5f * (table[j - 1][i].x + table[j - 1][i + 1].x);
            table[j][i].y = 0.5f * (table[j - 1][i].y + table[j - 1][i + 1].y);
        }
    }

    Point pointOnCurve = { (int)roundf(table[n - 1][0].x), (int)roundf(table[n - 1][0].y) };
    curvePoints.push_back(pointOnCurve);

    vector<Point> leftChild(n);
    vector<Point> rightChild(n);

    for (size_t i = 0; i < n; ++i) {
        leftChild[i] = { (int)roundf(table[i][0].x), (int)roundf(table[i][0].y) };
        rightChild[i] = { (int)roundf(table[n - 1 - i][i].x), (int)roundf(table[n - 1 - i][i].y) };
    }

    DeCasteljauRecursive(leftChild, curvePoints, depth + 1);
    DeCasteljauRecursive(rightChild, curvePoints, depth + 1);
}

vector<Point> DeCasteljauBezierCurve(const vector<Point> &controlPoints) {
    vector<Point> curvePoints;
    if (controlPoints.size() < 2) return curvePoints;

    curvePoints.push_back(controlPoints.front());
    DeCasteljauRecursive(controlPoints, curvePoints, 0);
    curvePoints.push_back(controlPoints.back());

    return curvePoints;
}
