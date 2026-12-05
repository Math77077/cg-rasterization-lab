#include "lines.h"
#include <cmath>
#include <algorithm>
using namespace std;

vector<Point> AnalyticLine(Point p0, Point p1) {
    vector<Point> points;

    int dy = p1.y - p0.y;
    int dx = p1.x - p0.x;

    if (dx == 0) {
        int vertStart = min(p0.y, p1.y);
        int vertEnd = max(p0.y, p1.y);
        for (int y = vertStart; y <= vertEnd; ++y) {
            points.push_back({p0.x, y});
        }
        return points;
    }

    if (p0.x > p1.x) {
        swap(p0, p1);
    }

    float ang_coef = (float)dy / dx;
    float lin_coef = p0.y - (ang_coef * p0.x);

    for (int x = p0.x; x <= p1.x; ++x) {
        int y = round(ang_coef * x + lin_coef);
        points.push_back({x, y});
    }
    return points;
}

vector<Point> DDALine(Point p0, Point p1) {
    vector<Point> points;

    int dy = p1.y - p0.y;
    int dx = p1.x - p0.x;

    if (p0.x == p1.x && p0.y == p1.y) {
        points.push_back({p0.x, p0.y});
        return points;
    }

    if (abs(dx) > abs(dy)) {
        if (p0.x > p1.x) {
            swap(p0, p1);
            dy = p1.y - p0.y;
            dx = p1.x - p0.x;
        }

        float ang_coef = (float)dy / dx;
        float y = p0.y;
        for (int x = p0.x; x <= p1.x; ++x) {
            points.push_back({x, (int)round(y)});
            y += ang_coef;
        }
    } else if (abs(dy) >= abs(dx)) {
        if (p0.y > p1.y) {
            swap(p0, p1);
            dy = p1.y - p0.y;
            dx = p1.x - p0.x;
        }

        float ang_coef = (float)dx / dy;
        float x = p0.x;
        for (int y = p0.y; y <= p1.y; ++y) {
            points.push_back({(int)round(x), y});
            x += ang_coef;
        }
    }
    return points;
}

vector<Point> BresenhamLine(Point p0, Point p1) {
    vector<Point> points;

    int dy = abs(p1.y - p0.y);
    int dx = abs(p1.x - p0.x);
    int y = p0.y;
    int x = p0.x;
    int stepX = (p0.x < p1.x) ? 1 : -1;
    int stepY = (p0.y < p1.y) ? 1 : -1;

    if (dx >= dy) {
        int param = 2*dy - dx;
        for (int i = 0; i <= dx; ++i) {
            points.push_back({x, y});
            if (param >= 0) {
                y += stepY;
                param += 2*(dy - dx);
            } else {
                param += 2*dy;
            }
            x += stepX;
        }
    } else {
        int param = 2*dx - dy;
        for (int i = 0; i <= dy; ++i) {
            points.push_back({x, y});
            if (param >= 0) {
                x += stepX;
                param += 2*(dx - dy);
            } else {
                param += 2*dx;
            }
            y += stepY;
        }
    }

    return points;
}
