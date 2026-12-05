#include "core.h"
#include <algorithm>
using namespace std;

Color canvas[GRID_COLS][GRID_ROWS];

void ClearCanvas() {
    for (int x = 0; x < GRID_COLS; ++x) {
        for (int y = 0; y < GRID_ROWS; ++y) {
            canvas[x][y] = BLACK;
        }
    }
}

bool ColorEquals(Color c1, Color c2) {
    return (c1.r == c2.r && c1.g == c2.g && c1.b == c2.b && c1.a == c2.a);
}

bool ArePointVectorsEqual(vector<Point> v1, vector<Point> v2) {
    if (v1.size() != v2.size()) return false;

    auto comp = [](const Point& a, const Point& b) {
        if (a.x != b.x) return a.x < b.x;
        return a.y < b.y;
    };

    sort(v1.begin(), v1.end(), comp);
    sort(v2.begin(), v2.end(), comp);

    return v1 == v2;
}
