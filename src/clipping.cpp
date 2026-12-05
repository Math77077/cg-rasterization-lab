#include "clipping.h"
#include <cmath>
using namespace std;

Point GetIntersection(Point p1, Point p2, ClipEdge edge, ClipWindow win) {
    Point inter;

    if (edge == EDGE_LEFT || edge == EDGE_RIGHT) {
        int xEdge = (edge == EDGE_LEFT) ? win.xMin : win.xMax;
        inter.x = xEdge;

        if (p2.x != p1.x) {
            float m = (float)(p2.y - p1.y) / (p2.x - p1.x);
            inter.y = (int)round(p1.y + (xEdge - p1.x) * m);
        } else {
            inter.y = p1.y;
        }
    } else {
        int yEdge = (edge == EDGE_TOP) ? win.yMin : win.yMax;
        inter.y = yEdge;

        if (p2.y != p1.y) {
            float invM = (float)(p2.x - p1.x) / (p2.y - p1.y);
            inter.x = (int)round(p1.x + (yEdge - p1.y) * invM);
        } else {
            inter.x = p1.x;
        }
    }

    return inter;
}

bool IsInside(Point p, ClipEdge edge, ClipWindow win) {
    switch (edge) {
        case EDGE_LEFT:   return p.x >= win.xMin;
        case EDGE_RIGHT:  return p.x <= win.xMax;
        case EDGE_TOP:    return p.y >= win.yMin;
        case EDGE_BOTTOM: return p.y <= win.yMax;
    }
    return false;
}

vector<Point> SutherlandHodgmanClip(const vector<Point> &poly, ClipWindow win) {
    vector<Point> outputList = poly;
    ClipEdge edges[] = { EDGE_LEFT, EDGE_RIGHT, EDGE_BOTTOM, EDGE_TOP };

    for (int i = 0; i < 4; ++i) {
        ClipEdge edge = edges[i];

        if (outputList.empty()) break;

        vector<Point> inputList = outputList;
        outputList.clear();

        Point v1 = inputList.back();

        for (const Point &v2 : inputList) {
            bool v1_inside = IsInside(v1, edge, win);
            bool v2_inside = IsInside(v2, edge, win);

            if (v1_inside && v2_inside) { 
                // I -> I
                outputList.push_back(v2);
            }
            else if (v1_inside && !v2_inside) {
                // I -> O
                Point inter = GetIntersection(v1, v2, edge, win);
                outputList.push_back(inter);
            }
            else if (!v1_inside && !v2_inside) {
                // O -> O
            }
            else if (!v1_inside && v2_inside) {
                // O -> I
                Point inter = GetIntersection(v1, v2, edge, win);
                outputList.push_back(inter);
                outputList.push_back(v2);
            }
            v1 = v2;
        }
    }

    return outputList;
}
