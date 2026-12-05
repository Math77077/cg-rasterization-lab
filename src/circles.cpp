#define _USE_MATH_DEFINES  // must come before <cmath> for M_PI on MSVC
#include "circles.h"
#include <cmath>
using namespace std;

vector<Point> ParametricCircle(Point p0, Point p1) {
    vector<Point> points;

    float radius = hypot(abs(p1.x - p0.x) , abs(p1.y - p0.y));
    for (int angle = 1; angle <= 360; ++angle) {
        float radian = (M_PI*angle) / 180.0f;
        int x = (int)round(p0.x + radius*cos(radian));
        int y = (int)round(p0.y + radius*sin(radian));
        points.push_back({x, y});
    }
    return points;
}

vector<Point> SymmetricalIncrementCircle(Point p0, Point p1) {
    vector<Point> points;

    float radius = hypot(abs(p1.x - p0.x) , abs(p1.y - p0.y));
    float x = radius;
    float y = 0;

    if (radius == 0) {
        points.push_back(p0);
        return points;
    }

    float teta = 1.0f / radius;
    float c = cos(teta); float s = sin(teta);
    float temp;

    while (y <= x) {
        points.push_back({(int)round(p0.x + x), (int)round(p0.y + y)});
        points.push_back({(int)round(p0.x + y), (int)round(p0.y + x)});
        points.push_back({(int)round(p0.x - x), (int)round(p0.y + y)});
        points.push_back({(int)round(p0.x - y), (int)round(p0.y + x)});
        points.push_back({(int)round(p0.x + x), (int)round(p0.y - y)});
        points.push_back({(int)round(p0.x + y), (int)round(p0.y - x)});
        points.push_back({(int)round(p0.x - x), (int)round(p0.y - y)});
        points.push_back({(int)round(p0.x - y), (int)round(p0.y - x)});

        temp = x;
        x = x*c - y*s;
        y = y*c + temp*s;
    }
    return points;
}

vector<Point> BresenhamCircle(Point p0, Point p1) {
    vector<Point> points;

    int radius = (int)round(hypot(abs(p1.x - p0.x) , abs(p1.y - p0.y)));
    int param = 1 - radius;

    if (radius == 0) {
        points.push_back(p0);
        return points;
    }

    int y = radius;

    for (int x = 0; x <= y; ++x) {
        points.push_back({p0.x + x, p0.y + y});
        points.push_back({p0.x + y, p0.y + x});
        points.push_back({p0.x - x, p0.y + y});
        points.push_back({p0.x - y, p0.y + x});
        points.push_back({p0.x + x, p0.y - y});
        points.push_back({p0.x + y, p0.y - x});
        points.push_back({p0.x - x, p0.y - y});
        points.push_back({p0.x - y, p0.y - x});

        if (param < 0) {
            param += 2*x + 3;
        } else {
            param += 2*x - 2*y + 5;
            y -= 1;
        }
    }
    return points;
}
