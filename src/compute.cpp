#include "compute.h"
#include "lines.h"
#include "circles.h"
#include "bezier.h"
using namespace std;

vector<Point> ComputeLine(Point p0, Point p1, LineAlgorithm alg) {
    switch (alg) {
        case ALG_ANALYTIC: return AnalyticLine(p0, p1);
        case ALG_DDA:      return DDALine(p0, p1);
        case ALG_BRESENHAM: return BresenhamLine(p0, p1);
        case ALG_PARAMETRIC_CIRC: return ParametricCircle(p0, p1);
        case ALG_SYMMETRICAL_INC_CIRC: return SymmetricalIncrementCircle(p0, p1);
        case ALG_BRESENHAM_CIRC: return BresenhamCircle(p0, p1);
        case ALG_BEZIER_PARAMETRIC: return ParametricBezierCurve({p0, p1});    
        case ALG_DE_CASTELJAU_BEZIER: return DeCasteljauBezierCurve({p0, p1});      
        default:           return AnalyticLine(p0, p1);
    }
}
