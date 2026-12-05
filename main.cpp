#include "raylib.h"
#include <vector>
#include <iostream>
#include <cmath>
#include <chrono>
#include <random>
#include <algorithm>
#include <string>
using namespace std;
#define _USE_MATH_DEFINES

const int SCREEN_WIDTH = 1920;
const int SCREEN_HEIGHT = 1080;
const int CELL_SIZE = 20;

const int GRID_COLS = SCREEN_WIDTH / CELL_SIZE;
const int GRID_ROWS = SCREEN_HEIGHT / CELL_SIZE;

Color canvas[GRID_COLS][GRID_ROWS];

void ClearCanvas() {
    for (int x = 0; x < GRID_COLS; ++x) {
        for (int y = 0; y < GRID_ROWS; ++y) {
            canvas[x][y] = BLACK;
        }
    }
}

struct Point {
    int x;
    int y;

    bool operator == (const Point& other) const {
        return x == other.x && y == other.y;
    }
};

struct Edge {
    int yMin;
    int yMax;
    float xCurrent;
    float invAngCoef;

    bool operator < (const Edge& other) const {
        return xCurrent < other.xCurrent;
    }
};

struct ClipWindow {
    int xMin;
    int yMin;
    int xMax;
    int yMax;
};

enum LineAlgorithm {
    ALG_ANALYTIC = 0,
    ALG_DDA = 1,
    ALG_BRESENHAM = 2,
    ALG_PARAMETRIC_CIRC = 3,
    ALG_SYMMETRICAL_INC_CIRC = 4,
    ALG_BRESENHAM_CIRC = 5,
    ALG_BEZIER_PARAMETRIC = 6,
    ALG_DE_CASTELJAU_BEZIER = 7
};

enum AppMode {
    MODE_SINGLE_STEP = 0,
    MODE_FREE_DRAW = 1,
    MODE_FILL = 2,
    MODE_CLIP = 3
};

enum FillAlgorithm {
    FILL_FLOOD_FILL = 0,
    FILL_SCANLINE = 1
};

enum ClipEdge {
    EDGE_LEFT = 0,
    EDGE_RIGHT = 1,
    EDGE_BOTTOM = 2,
    EDGE_TOP = 3
};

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

bool ColorEquals(Color c1, Color c2) {
    return (c1.r == c2.r && c1.g == c2.g && c1.b == c2.b && c1.a == c2.a);
}

bool IsEnclosed(int seedX, int seedY) {
    bool left = false, right = false, up = false, down = false;

    for (int x = seedX; x >= 0; --x) if (!ColorEquals(canvas[x][seedY], BLACK)) { left = true; break; }
    for (int x = seedX; x < GRID_COLS; ++x) if (!ColorEquals(canvas[x][seedY], BLACK)) { right = true; break; }
    for (int y = seedY; y >= 0; --y) if (!ColorEquals(canvas[seedX][y], BLACK)) { up = true; break; }
    for (int y = seedY; y < GRID_ROWS; ++y) if (!ColorEquals(canvas[seedX][y], BLACK)) { down = true; break; }

    return (left && right && up && down);
}

vector<Point> FindParitySeeds() {
    vector<Point> seeds;

    for (int y = 0; y < GRID_ROWS; ++y) {
        vector<int> borderX;

        for (int x = 0; x < GRID_COLS; ++x) {
            if (!ColorEquals(canvas[x][y], BLACK)) {
                if (borderX.empty() || x > borderX.back() + 1) {
                    borderX.push_back(x);
                }
            }
        }

        if (borderX.size() >= 2 && borderX.size() % 2 == 0) {
            for (size_t i = 0; i + 1 < borderX.size(); i += 2) {
                int xMin = borderX[i];
                int xMax = borderX[i + 1];
                int xSeed = (xMin + xMax) / 2;

                if (ColorEquals(canvas[xSeed][y], BLACK)) {
                    if (IsEnclosed(xSeed, y)) {
                        seeds.push_back({xSeed, y});
                    }
                }
            }
        }
    }
    return seeds;
}

void FloodFill(int x, int y, Color targetColor, Color newColor) {
    if (x < 0 || x >= GRID_COLS || y < 0 || y >= GRID_ROWS) return;
    if (ColorEquals(targetColor, newColor)) return;
    // GetPixelColor and SetPixelColor dont work on virtual grids

    if (ColorEquals(canvas[x][y], targetColor)) {
        canvas[x][y] = newColor;

        FloodFill(x + 1, y, targetColor, newColor);
        FloodFill(x, y + 1, targetColor, newColor);
        FloodFill(x - 1, y, targetColor, newColor);
        FloodFill(x, y - 1, targetColor, newColor);
    }
}

void ScanlineFill(const vector<Point>& polyVertices, Color fillColor, bool isCircle = false, Point center = {-1, -1}, int radius = 0) {
    if (isCircle && radius > 0) {
        int xc = center.x;
        int yc = center.y;

        for (int y = yc - radius; y <= yc + radius; ++y) {
            int dy = y - yc;
            float radik = (float)(radius * radius - dy * dy);

            if (radik >= 0) {
                float dx = sqrtf(radik);
                int x1 = (int)round(xc - dx);
                int x2 = (int)round(xc + dx);

                for (int x = x1; x <= x2; ++x) {
                    if (x >= 0 && x < GRID_COLS && y >= 0 && y < GRID_ROWS) {
                        canvas[x][y] = fillColor;
                    }
                }
            }
        }
        return;
    }

    if (polyVertices.size() < 3) return;

    vector<Edge> globalEdgeTable;

    int numVertices = (int)polyVertices.size();
    for (int i = 0; i < numVertices; ++i) {
        Point p1 = polyVertices[i];
        Point p2 = polyVertices[(i + 1) % numVertices];

        if (p1.y == p2.y) continue;

        Edge edge;
        edge.yMin = min(p1.y, p2.y);
        edge.yMax = max(p1.y, p2.y);
        edge.xCurrent = (p1.y < p2.y) ? p1.x : p2.x;

        float dx = (float)(p2.x - p1.x);
        float dy = (float)(p2.y - p1.y);
        edge.invAngCoef = dx / dy;

        globalEdgeTable.push_back(edge);
    }

    if (globalEdgeTable.empty()) return;

    int minY = polyVertices[0].y;
    int maxY = polyVertices[0].y;
    for (const auto& pt : polyVertices) {
        minY = min(minY, pt.y);
        maxY = max(maxY, pt.y);
    }

    vector<Edge> activeEdgeTable;

    for (int currentY = minY; currentY <= maxY; ++currentY) {
        for (const auto& edge : globalEdgeTable) {
            if (edge.yMin == currentY) {
                activeEdgeTable.push_back(edge);
            }
        }

        auto removeIt = remove_if(activeEdgeTable.begin(), activeEdgeTable.end(),
            [currentY](const Edge& e) { return e.yMax == currentY; });
        activeEdgeTable.erase(removeIt, activeEdgeTable.end());

        sort(activeEdgeTable.begin(), activeEdgeTable.end());

        for (size_t i = 0; i + 1 < activeEdgeTable.size(); i += 2) {
            int xStart = (int)ceil(activeEdgeTable[i].xCurrent);
            int xEnd   = (int)floor(activeEdgeTable[i + 1].xCurrent);

            for (int x = xStart; x <= xEnd; ++x) {
                if (x >= 0 && x < GRID_COLS && currentY >= 0 && currentY < GRID_ROWS) {
                    canvas[x][currentY] = fillColor;
                }
            }
        }

        for (auto& edge : activeEdgeTable) {
            edge.xCurrent += edge.invAngCoef;
        }
    }
}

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
void DeCasteljauRecursive(const vector<Point>& controlPoints, vector<Point>& curvePoints, int depth = 0) {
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

void DrawVirtualPixel(int gridX, int gridY, Color color) {
    DrawRectangle(
        gridX * CELL_SIZE + 1,
        gridY * CELL_SIZE + 1,
        CELL_SIZE - 2,
        CELL_SIZE - 2,
        color
    );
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

vector<Point> CaptureFillPixels(FillAlgorithm fillAlgo, const vector<Point>& polyVertices, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0) {
    Color canvasBackup[GRID_COLS][GRID_ROWS];
    for (int x = 0; x < GRID_COLS; ++x) {
        for (int y = 0; y < GRID_ROWS; ++y) {
            canvasBackup[x][y] = canvas[x][y];
        }
    }

    if (fillAlgo == FILL_FLOOD_FILL) {
        vector<Point> seeds = FindParitySeeds();
        for (const Point& seed : seeds) {
            if (ColorEquals(canvas[seed.x][seed.y], BLACK)) {
                FloodFill(seed.x, seed.y, BLACK, RED);
            }
        }
    } else if (fillAlgo == FILL_SCANLINE) {
        ScanlineFill(polyVertices, RED, isCircle, circleCenter, radius);
    }

    vector<Point> pixelsToFill;
    for (int y = 0; y < GRID_ROWS; ++y) {
        for (int x = 0; x < GRID_COLS; ++x) {
            if (ColorEquals(canvas[x][y], RED) && ColorEquals(canvasBackup[x][y], BLACK)) {
                pixelsToFill.push_back({x, y});
            }
        }
    }

    for (int x = 0; x < GRID_COLS; ++x) {
        for (int y = 0; y < GRID_ROWS; ++y) {
            canvas[x][y] = canvasBackup[x][y];
        }
    }

    return pixelsToFill;
}

void ExportAlgorithmImage(Point p0, Point p1, LineAlgorithm alg, const char* filename) {
    ClearCanvas();
    vector<Point> pts = ComputeLine(p0, p1, alg);

    for (const auto& pt : pts) {
        if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS) {
            canvas[pt.x][pt.y] = RED;
        }
    }

    BeginDrawing();
        ClearBackground(BLACK);
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                if (canvas[x][y].r != 0 || canvas[x][y].g != 0 || canvas[x][y].b != 0) {
                    DrawVirtualPixel(x, y, canvas[x][y]);
                }
            }
        }
        for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE) DrawLine(x, 0, x, SCREEN_HEIGHT, DARKGRAY);
        for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE) DrawLine(0, y, SCREEN_WIDTH, y, DARKGRAY);

        DrawVirtualPixel(p0.x, p0.y, GREEN);
        DrawVirtualPixel(p1.x, p1.y, BLUE);

        DrawRectangle(0, 0, SCREEN_WIDTH, 40, Fade(BLACK, 0.85f));
        DrawText(TextFormat("Captura Exportada: %s", filename), 10, 10, 20, YELLOW);
    EndDrawing();

    TakeScreenshot(filename);
}

void ExportFillAlgorithmImage(FillAlgorithm fillAlgo, const vector<Point>& polyVertices, const char* filename, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0) {
    vector<Point> pixelsToFill = CaptureFillPixels(fillAlgo, polyVertices, isCircle, circleCenter, radius);

    for (const Point& pt : pixelsToFill) {
        canvas[pt.x][pt.y] = RED;
    }

    BeginDrawing();
        ClearBackground(BLACK);
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                if (canvas[x][y].r != 0 || canvas[x][y].g != 0 || canvas[x][y].b != 0) {
                    DrawVirtualPixel(x, y, canvas[x][y]);
                }
            }
        }
        for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE) DrawLine(x, 0, x, SCREEN_HEIGHT, DARKGRAY);
        for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE) DrawLine(0, y, SCREEN_WIDTH, y, DARKGRAY);

        DrawRectangle(0, 0, SCREEN_WIDTH, 40, Fade(BLACK, 0.85f));
        DrawText(TextFormat("Captura Exportada: %s", filename), 10, 10, 20, YELLOW);
    EndDrawing();

    TakeScreenshot(filename);

    for (const Point& pt : pixelsToFill) {
        canvas[pt.x][pt.y] = BLACK;
    }
}

void ExportBezierAlgorithmImage(const vector<Point>& controlPoints, LineAlgorithm alg, const char* filename) {
    ClearCanvas();
    vector<Point> pts = (alg == ALG_BEZIER_PARAMETRIC) 
                         ? ParametricBezierCurve(controlPoints)
                         : DeCasteljauBezierCurve(controlPoints);

    for (const auto& pt : pts) {
        if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS) {
            canvas[pt.x][pt.y] = SKYBLUE;
        }
    }

    BeginDrawing();
        ClearBackground(BLACK);
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                if (canvas[x][y].r != 0 || canvas[x][y].g != 0 || canvas[x][y].b != 0) {
                    DrawVirtualPixel(x, y, canvas[x][y]);
                }
            }
        }
        for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE) DrawLine(x, 0, x, SCREEN_HEIGHT, DARKGRAY);
        for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE) DrawLine(0, y, SCREEN_WIDTH, y, DARKGRAY);

        for (size_t i = 0; i < controlPoints.size(); ++i) {
            DrawVirtualPixel(controlPoints[i].x, controlPoints[i].y, YELLOW);
        }

        DrawRectangle(0, 0, SCREEN_WIDTH, 40, Fade(BLACK, 0.85f));
        DrawText(TextFormat("Captura Exportada: %s", filename), 10, 10, 20, YELLOW);
    EndDrawing();

    TakeScreenshot(filename);
}

void ExportClipAlgorithmImage(const vector<Point>& originalPoly, ClipWindow win, const char* filename) {
    ClearCanvas();
    vector<Point> clippedPoly = SutherlandHodgmanClip(originalPoly, win);

    // 1. Preenche e desenha o polígono recortado se for válido
    if (clippedPoly.size() >= 3) {
        ScanlineFill(clippedPoly, RED, false);

        for (size_t i = 0; i < clippedPoly.size(); ++i) {
            Point pA = clippedPoly[i];
            Point pB = clippedPoly[(i + 1) % clippedPoly.size()];
            vector<Point> edgePoints = BresenhamLine(pA, pB);

            for (const auto& pt : edgePoints) {
                if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS) {
                    canvas[pt.x][pt.y] = WHITE;
                }
            }
        }
    }

    BeginDrawing();
        ClearBackground(BLACK);

        // Desenha a matriz virtual
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                if (canvas[x][y].r != 0 || canvas[x][y].g != 0 || canvas[x][y].b != 0) {
                    DrawVirtualPixel(x, y, canvas[x][y]);
                }
            }
        }

        // Desenha a grade
        for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE) DrawLine(x, 0, x, SCREEN_HEIGHT, DARKGRAY);
        for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE) DrawLine(0, y, SCREEN_WIDTH, y, DARKGRAY);

        // Desenha os contornos da Janela de Recorte (Clip Window) em AMARELO/LARANJA
        Point wTL = {win.xMin, win.yMin};
        Point wTR = {win.xMax, win.yMin};
        Point wBR = {win.xMax, win.yMax};
        Point wBL = {win.xMin, win.yMax};

        vector<Point> winEdges[] = {
            BresenhamLine(wTL, wTR),
            BresenhamLine(wTR, wBR),
            BresenhamLine(wBR, wBL),
            BresenhamLine(wBL, wTL)
        };

        for (const auto& edge : winEdges) {
            for (const auto& pt : edge) {
                DrawVirtualPixel(pt.x, pt.y, ORANGE);
            }
        }

        DrawRectangle(0, 0, SCREEN_WIDTH, 40, Fade(BLACK, 0.85f));
        DrawText(TextFormat("Captura Recorte: %s", filename), 10, 10, 20, YELLOW);
    EndDrawing();

    TakeScreenshot(filename);
}

void RunCleanBenchmark(Point p0, Point p1, bool isCircle) {
    const int RUNS = 100;

    vector<Point> pts1, pts2, pts3;
    double time1 = 0, time2 = 0, time3 = 0;

    if (!isCircle) {
        pts1 = AnalyticLine(p0, p1);
        pts2 = DDALine(p0, p1);
        pts3 = BresenhamLine(p0, p1);

        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = AnalyticLine(p0, p1); }
        auto t2 = chrono::high_resolution_clock::now();
        time1 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = DDALine(p0, p1); }
        t2 = chrono::high_resolution_clock::now();
        time2 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = BresenhamLine(p0, p1); }
        t2 = chrono::high_resolution_clock::now();
        time3 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        double mpx1 = (time1 > 0) ? (pts1.size() / time1) : 0;
        double mpx2 = (time2 > 0) ? (pts2.size() / time2) : 0;
        double mpx3 = (time3 > 0) ? (pts3.size() / time3) : 0;

        cout << "\n=== BENCHMARK (LINHAS) ===" << endl;
        cout << "Pixels Gerados - Analitico : " << pts1.size() << endl;
        cout << "Pixels Gerados - DDA       : " << pts2.size() << endl;
        cout << "Pixels Gerados - Bresenham : " << pts3.size() << endl;
        cout << "AnalyticLine               : " << time1 << " us | " << mpx1 << " Mpx/s" << endl;
        cout << "DDALine                     : " << time2 << " us | " << mpx2 << " Mpx/s" << endl;
        cout << "BresenhamLine               : " << time3 << " us | " << mpx3 << " Mpx/s" << endl;
        cout << "AnalyticLine == DDALine    : " << (ArePointVectorsEqual(pts1, pts2) ? "Identicos" : "Divergentes") << endl;
        cout << "AnalyticLine == Bresenham  : " << (ArePointVectorsEqual(pts1, pts3) ? "Identicos" : "Divergentes") << endl;
        cout << "DDALine      == Bresenham  : " << (ArePointVectorsEqual(pts2, pts3) ? "Identicos" : "Divergentes") << endl;

        ExportAlgorithmImage(p0, p1, ALG_ANALYTIC, "linha_analitico.png");
        ExportAlgorithmImage(p0, p1, ALG_DDA, "linha_dda.png");
        ExportAlgorithmImage(p0, p1, ALG_BRESENHAM, "linha_bresenham.png");
        cout << "-> Imagens geradas com sucesso: linha_analitico.png, linha_dda.png, linha_bresenham.png\n" << endl;

    } else {
        pts1 = ParametricCircle(p0, p1);
        pts2 = SymmetricalIncrementCircle(p0, p1);
        pts3 = BresenhamCircle(p0, p1);

        auto t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = ParametricCircle(p0, p1); }
        auto t2 = chrono::high_resolution_clock::now();
        time1 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = SymmetricalIncrementCircle(p0, p1); }
        t2 = chrono::high_resolution_clock::now();
        time2 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        t1 = chrono::high_resolution_clock::now();
        for (int i = 0; i < RUNS; ++i) { volatile auto res = BresenhamCircle(p0, p1); }
        t2 = chrono::high_resolution_clock::now();
        time3 = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

        double mpx1 = (time1 > 0) ? (pts1.size() / time1) : 0;
        double mpx2 = (time2 > 0) ? (pts2.size() / time2) : 0;
        double mpx3 = (time3 > 0) ? (pts3.size() / time3) : 0;

        cout << "\n=== BENCHMARK (CIRCULOS) ===" << endl;
        cout << "ParametricCircle           : " << pts1.size() << " pts | " << time1 << " us | " << mpx1 << " Mpx/s" << endl;
        cout << "SymmetricalIncrementCircle : " << pts2.size() << " pts | " << time2 << " us | " << mpx2 << " Mpx/s" << endl;
        cout << "BresenhamCircle            : " << pts3.size() << " pts | " << time3 << " us | " << mpx3 << " Mpx/s" << endl;

        ExportAlgorithmImage(p0, p1, ALG_PARAMETRIC_CIRC, "circulo_parametrico.png");
        ExportAlgorithmImage(p0, p1, ALG_SYMMETRICAL_INC_CIRC, "circulo_simetrico.png");
        ExportAlgorithmImage(p0, p1, ALG_BRESENHAM_CIRC, "circulo_bresenham.png");
        cout << "-> Imagens geradas com sucesso: circulo_parametrico.png, circulo_simetrico.png, circulo_bresenham.png\n" << endl;
    }
}

void RunCleanFillBenchmark(const vector<Point>& polyVertices, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0) {
    const int RUNS = 50;

    vector<Point> ptsFlood = CaptureFillPixels(FILL_FLOOD_FILL, polyVertices, isCircle, circleCenter, radius);
    vector<Point> ptsScan = CaptureFillPixels(FILL_SCANLINE, polyVertices, isCircle, circleCenter, radius);

    vector<Point> seeds = FindParitySeeds();

    Color canvasBackup[GRID_COLS][GRID_ROWS];
    for (int x = 0; x < GRID_COLS; ++x) {
        for (int y = 0; y < GRID_ROWS; ++y) {
            canvasBackup[x][y] = canvas[x][y];
        }
    }

    auto t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < RUNS; ++i) {
        for (const Point& seed : seeds) {
            if (ColorEquals(canvas[seed.x][seed.y], BLACK)) {
                FloodFill(seed.x, seed.y, BLACK, RED);
            }
        }
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                canvas[x][y] = canvasBackup[x][y];
            }
        }
    }
    auto t2 = chrono::high_resolution_clock::now();
    double timeFlood = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

    t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < RUNS; ++i) {
        ScanlineFill(polyVertices, RED, isCircle, circleCenter, radius);
        for (int x = 0; x < GRID_COLS; ++x) {
            for (int y = 0; y < GRID_ROWS; ++y) {
                canvas[x][y] = canvasBackup[x][y];
            }
        }
    }
    t2 = chrono::high_resolution_clock::now();
    double timeScan = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

    double mpxFlood = (timeFlood > 0) ? (ptsFlood.size() / timeFlood) : 0;
    double mpxScan = (timeScan > 0) ? (ptsScan.size() / timeScan) : 0;

    cout << "\n=== BENCHMARK (PREENCHIMENTO) ===" << endl;
    cout << "Pixels Preenchidos - FloodFill : " << ptsFlood.size() << endl;
    cout << "Pixels Preenchidos - Scanline  : " << ptsScan.size() << endl;
    cout << "FloodFill                      : " << timeFlood << " us | " << mpxFlood << " Mpx/s" << endl;
    cout << "Scanline                       : " << timeScan << " us | " << mpxScan << " Mpx/s" << endl;
    cout << "FloodFill == Scanline          : " << (ArePointVectorsEqual(ptsFlood, ptsScan) ? "Identicos" : "Divergentes") << endl;

    ExportFillAlgorithmImage(FILL_FLOOD_FILL, polyVertices, "preenchimento_floodfill.png", isCircle, circleCenter, radius);
ExportFillAlgorithmImage(FILL_SCANLINE, polyVertices, "preenchimento_scanline.png", isCircle, circleCenter, radius);
    cout << "-> Imagens geradas com sucesso: preenchimento_floodfill.png, preenchimento_scanline.png\n" << endl;
}

void RunCleanBezierBenchmark(const vector<Point>& controlPoints) {
    if (controlPoints.size() < 2) {
        cout << "\n[BENCHMARK BEZIER] Necessario pelo menos 2 pontos de controle para executar o benchmark." << endl;
        return;
    }

    const int RUNS = 100;

    vector<Point> ptsParametric = ParametricBezierCurve(controlPoints);
    vector<Point> ptsDeCasteljau = DeCasteljauBezierCurve(controlPoints);

    auto t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < RUNS; ++i) { 
        volatile auto res = ParametricBezierCurve(controlPoints); 
    }
    auto t2 = chrono::high_resolution_clock::now();
    double timeParametric = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

    t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < RUNS; ++i) { 
        volatile auto res = DeCasteljauBezierCurve(controlPoints); 
    }
    t2 = chrono::high_resolution_clock::now();
    double timeDeCasteljau = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

    double mpxParametric = (timeParametric > 0) ? (ptsParametric.size() / timeParametric) : 0;
    double mpxDeCasteljau = (timeDeCasteljau > 0) ? (ptsDeCasteljau.size() / timeDeCasteljau) : 0;

    cout << "\n=== BENCHMARK (CURVAS DE BEZIER - " << controlPoints.size() << " PONTOS) ===" << endl;
    cout << "Pixels Gerados - Parametrico (Bernstein) : " << ptsParametric.size() << endl;
    cout << "Pixels Gerados - De Casteljau            : " << ptsDeCasteljau.size() << endl;
    cout << "ParametricBezierCurve                    : " << timeParametric << " us | " << mpxParametric << " Mpx/s" << endl;
    cout << "DeCasteljauBezierCurve                   : " << timeDeCasteljau << " us | " << mpxDeCasteljau << " Mpx/s" << endl;
    cout << "Parametrico == De Casteljau              : " << (ArePointVectorsEqual(ptsParametric, ptsDeCasteljau) ? "Identicos" : "Divergentes") << endl;

    ExportBezierAlgorithmImage(controlPoints, ALG_BEZIER_PARAMETRIC, "bezier_parametrico.png");
    ExportBezierAlgorithmImage(controlPoints, ALG_DE_CASTELJAU_BEZIER, "bezier_de_casteljau.png");
    cout << "-> Imagens geradas com sucesso: bezier_parametrico.png, bezier_de_casteljau.png\n" << endl;
}

void RunCleanClipBenchmark(const vector<Point>& originalPoly, ClipWindow win) {
    if (originalPoly.size() < 3) {
        cout << "\n[BENCHMARK RECORTE] Necessario um poligono de pelo menos 3 vertices." << endl;
        return;
    }

    const int RUNS = 100;

    // Executa uma vez para extrair o resultado e contagens
    vector<Point> clippedPoly = SutherlandHodgmanClip(originalPoly, win);

    auto t1 = chrono::high_resolution_clock::now();
    for (int i = 0; i < RUNS; ++i) { 
        volatile auto res = SutherlandHodgmanClip(originalPoly, win); 
    }
    auto t2 = chrono::high_resolution_clock::now();
    double timeClip = chrono::duration<double, micro>(t2 - t1).count() / RUNS;

    double mpxClip = (timeClip > 0) ? (clippedPoly.size() / timeClip) : 0;

    cout << "\n=== BENCHMARK (RECORTE - SUTHERLAND-HODGMAN) ===" << endl;
    cout << "Janela de Recorte (Window) : [" << win.xMin << ", " << win.yMin << "] ate [" << win.xMax << ", " << win.yMax << "]" << endl;
    cout << "Vertices Poligono Original : " << originalPoly.size() << endl;
    cout << "Vertices Poligono Recortado: " << clippedPoly.size() << endl;
    cout << "Tempo Medio de Recorte     : " << timeClip << " us | " << mpxClip << " Mvert/s" << endl;
    cout << "Status de Visibilidade     : ";
    if (clippedPoly.empty()) {
        cout << "Totalmente Fora (Descartado)" << endl;
    } else if (clippedPoly.size() == originalPoly.size() && ArePointVectorsEqual(originalPoly, clippedPoly)) {
        cout << "Totalmente Dentro (Sem alteracoes)" << endl;
    } else {
        cout << "Parcialmente Visivel (Recortado com sucesso)" << endl;
    }

    ExportClipAlgorithmImage(originalPoly, win, "recorte_sutherland_hodgman.png");
    cout << "-> Imagem gerada com sucesso: recorte_sutherland_hodgman.png\n" << endl;
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Rasterization & Fill - Interactive Shell");
    SetTargetFPS(60);

    ClearCanvas();

    Point startPoint = {-1, -1};
    Point endPoint = {-1, -1};
    bool startSelected = false;
    bool endSelected = false;

    Point firstPolyVertex = {-1, -1};
    Point lastVertex = {-1, -1};
    bool polyStarted = false;
    vector<Point> currentPolyVertices;
    vector<Point> originalPolyForClip;

    vector<Point> bezierControlPoints;
    int draggedPointIdx = -1;

    Point circleCenter = {-1, -1};
    bool circleCenterSelected = false;

    bool isLastShapeCircle = false;
    Point lastCircleCenter = {-1, -1};
    int lastCircleRadius = 0;

    ClipWindow clipWin = {0, 0, 0, 0};
    Point clipP0 = {-1, -1};
    Point clipP1 = {-1, -1};
    bool clipP0Selected = false;
    bool clipP1Selected = false;

    LineAlgorithm currentAlgo = ALG_BRESENHAM;
    AppMode currentMode = MODE_SINGLE_STEP;
    FillAlgorithm currentFillAlgo = FILL_FLOOD_FILL;

    vector<Point> linePoints;
    size_t currentStep = 0;

    vector<Point> fillPixels;
    size_t fillStep = 0;

    while (!WindowShouldClose()) {
        Vector2 mousePos = GetMousePosition();
        int gridX = mousePos.x / CELL_SIZE;
        int gridY = mousePos.y / CELL_SIZE;

        bool enterPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
        bool spacePressed = IsKeyPressed(KEY_SPACE);
        bool confirmAction = enterPressed || spacePressed;

        if (IsKeyPressed(KEY_M)) {
            currentMode = (AppMode)((currentMode + 1) % 4);
            startSelected = endSelected = polyStarted = circleCenterSelected = false;
            clipP0Selected = clipP1Selected = false;
            linePoints.clear();
            fillPixels.clear();
            bezierControlPoints.clear();
            draggedPointIdx = -1;
            fillStep = 0;

            if (currentMode == MODE_FILL) {
                fillPixels = CaptureFillPixels(currentFillAlgo, currentPolyVertices, isLastShapeCircle, lastCircleCenter, lastCircleRadius);
            }
        }

        if (IsKeyPressed(KEY_C)) {
            ClearCanvas();
            currentPolyVertices.clear();
            bezierControlPoints.clear();
            draggedPointIdx = -1;
            fillPixels.clear();
            fillStep = 0;
            polyStarted = false;
            isLastShapeCircle = false;
            lastCircleRadius = 0;
            clipP0Selected = clipP1Selected = false;
        }

        if (IsKeyPressed(KEY_ONE)) currentAlgo = ALG_ANALYTIC;
        if (IsKeyPressed(KEY_TWO)) currentAlgo = ALG_DDA;
        if (IsKeyPressed(KEY_THREE)) currentAlgo = ALG_BRESENHAM;
        if (IsKeyPressed(KEY_FOUR)) currentAlgo = ALG_PARAMETRIC_CIRC;
        if (IsKeyPressed(KEY_FIVE)) currentAlgo = ALG_SYMMETRICAL_INC_CIRC;
        if (IsKeyPressed(KEY_SIX)) currentAlgo = ALG_BRESENHAM_CIRC;

        if (currentMode == MODE_FILL) {
            bool fillAlgoChanged = false;

            if (IsKeyPressed(KEY_F)) {
                currentFillAlgo = (FillAlgorithm)((currentFillAlgo + 1) % 2);
                fillAlgoChanged = true;
            }
            if (IsKeyPressed(KEY_SEVEN) && currentFillAlgo != FILL_FLOOD_FILL) {
                currentFillAlgo = FILL_FLOOD_FILL;
                fillAlgoChanged = true;
            }
            if (IsKeyPressed(KEY_EIGHT) && currentFillAlgo != FILL_SCANLINE) {
                currentFillAlgo = FILL_SCANLINE;
                fillAlgoChanged = true;
            }

            if (fillAlgoChanged) {
                fillPixels = CaptureFillPixels(currentFillAlgo, currentPolyVertices, isLastShapeCircle, lastCircleCenter, lastCircleRadius);
                fillStep = 0;
            }
        }

        if (currentMode == MODE_CLIP) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (!clipP0Selected) {
                    clipP0 = {gridX, gridY};
                    clipP0Selected = true;
                    clipP1Selected = false;
                } else if (!clipP1Selected) {
                    clipP1 = {gridX, gridY};
                    clipP1Selected = true;
                    
                    clipWin.xMin = min(clipP0.x, clipP1.x);
                    clipWin.yMin = min(clipP0.y, clipP1.y);
                    clipWin.xMax = max(clipP0.x, clipP1.x);
                    clipWin.yMax = max(clipP0.y, clipP1.y);
                } else {
                    clipP0 = {gridX, gridY};
                    clipP0Selected = true;
                    clipP1Selected = false;
                }
            }

            if (confirmAction && clipP1Selected) {
                if (!currentPolyVertices.empty()) {
                    vector<Point> clippedPoly = SutherlandHodgmanClip(currentPolyVertices, clipWin);
                    
                    ClearCanvas();
                    currentPolyVertices = clippedPoly; 

                    if (currentPolyVertices.size() >= 3) {
                        ScanlineFill(currentPolyVertices, RED, false);

                        for (size_t i = 0; i < currentPolyVertices.size(); ++i) {
                            Point pA = currentPolyVertices[i];
                            Point pB = currentPolyVertices[(i + 1) % currentPolyVertices.size()];

                            vector<Point> edgePoints = BresenhamLine(pA, pB);

                            for (const auto& pt : edgePoints) {
                                if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS) {
                                    canvas[pt.x][pt.y] = WHITE;
                                }
                            }
                        }
                    }
                } else {
                    for (int x = 0; x < GRID_COLS; ++x) {
                        for (int y = 0; y < GRID_ROWS; ++y) {
                            if (x < clipWin.xMin || x > clipWin.xMax || y < clipWin.yMin || y > clipWin.yMax) {
                                canvas[x][y] = BLACK;
                            }
                        }
                    }
                }
            }
        }

        if (IsKeyPressed(KEY_SEVEN) && currentMode != MODE_FILL && currentMode != MODE_CLIP) currentAlgo = ALG_BEZIER_PARAMETRIC;
        if (IsKeyPressed(KEY_EIGHT) && currentMode != MODE_FILL && currentMode != MODE_CLIP) currentAlgo = ALG_DE_CASTELJAU_BEZIER;

        bool isBezierAlgo = (currentAlgo == ALG_BEZIER_PARAMETRIC || currentAlgo == ALG_DE_CASTELJAU_BEZIER);
        bool isCircleAlgo = (currentAlgo >= ALG_PARAMETRIC_CIRC && !isBezierAlgo);

        if (IsKeyPressed(KEY_B)) {
            if (currentMode == MODE_CLIP) {
                const vector<Point>& polyToUse = !originalPolyForClip.empty() ? originalPolyForClip : currentPolyVertices;

                if (polyToUse.size() >= 3 && clipP1Selected) {
                    RunCleanClipBenchmark(polyToUse, clipWin);
                } else {
                    cout << "\n[BENCHMARK RECORTE] Desenhe um poligono (minimo 3 vertices) no modo FREE DRAW e defina a janela (2 cliques) no modo CLIP antes de apertar B." << endl;
                }
            }
            else if (currentMode == MODE_FILL) {
                RunCleanFillBenchmark(currentPolyVertices, isLastShapeCircle, lastCircleCenter, lastCircleRadius);
            }
            else if (isBezierAlgo) {
                RunCleanBezierBenchmark(bezierControlPoints);
            }
            else if (isCircleAlgo) {
                if (startSelected && endSelected) {
                    RunCleanBenchmark(startPoint, endPoint, true);
                }
                else if (circleCenterSelected) {
                    Point edgePoint = {GetMouseX() / CELL_SIZE, GetMouseY() / CELL_SIZE};
                    RunCleanBenchmark(circleCenter, edgePoint, true);
                }
            }
            else if (!isCircleAlgo && !isBezierAlgo && startSelected && endSelected) {
                RunCleanBenchmark(startPoint, endPoint, false);
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && currentMode != MODE_CLIP) {
            if (currentMode == MODE_SINGLE_STEP) {
                if (!startSelected) {
                    startPoint = {gridX, gridY};
                    startSelected = true;
                    endSelected = false;
                    linePoints.clear();
                    currentStep = 0;
                } else if (!endSelected) {
                    endPoint = {gridX, gridY};
                    endSelected = true;
                    linePoints = ComputeLine(startPoint, endPoint, currentAlgo);
                    currentStep = 0;
                } else {
                    startSelected = endSelected = false;
                    linePoints.clear();
                }
            }
            else if (currentMode == MODE_FREE_DRAW) {
                if (isBezierAlgo) {
                    bool clickedExisting = false;
                    for (size_t i = 0; i < bezierControlPoints.size(); ++i) {
                        if (bezierControlPoints[i].x == gridX && bezierControlPoints[i].y == gridY) {
                            draggedPointIdx = (int)i;
                            clickedExisting = true;
                            break;
                        }
                    }
                    if (!clickedExisting) {
                        bezierControlPoints.push_back({gridX, gridY});
                    }
                }
                else if (isCircleAlgo) {
                    if (!circleCenterSelected) {
                        circleCenter = {gridX, gridY};
                        circleCenterSelected = true;
                    } else {
                        Point edgePoint = {gridX, gridY};
                        vector<Point> circlePoints = ComputeLine(circleCenter, edgePoint, currentAlgo);
                        for (auto &pt : circlePoints) {
                            if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS)
                                canvas[pt.x][pt.y] = WHITE;
                        }

                        isLastShapeCircle = true;
                        lastCircleCenter = circleCenter;
                        lastCircleRadius = (int)round(hypot(abs(edgePoint.x - circleCenter.x), abs(edgePoint.y - circleCenter.y)));

                        circleCenterSelected = false;
                    }
                } else {
                    isLastShapeCircle = false;
                    if (!polyStarted) {
                        currentPolyVertices.clear();
                        firstPolyVertex = {gridX, gridY};
                        lastVertex = {gridX, gridY};
                        canvas[gridX][gridY] = WHITE;
                        polyStarted = true;
                        currentPolyVertices.push_back(firstPolyVertex);
                    } else {
                        Point nextVertex = {gridX, gridY};
                        vector<Point> edge = ComputeLine(lastVertex, nextVertex, currentAlgo);
                        for (auto &pt : edge) {
                            if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS)
                                canvas[pt.x][pt.y] = WHITE;
                        }
                        lastVertex = nextVertex;
                        currentPolyVertices.push_back(nextVertex);
                    }
                }
            }
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && draggedPointIdx != -1) {
            bezierControlPoints[draggedPointIdx] = {gridX, gridY};
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            draggedPointIdx = -1;
        }

        if (currentMode == MODE_FREE_DRAW && isBezierAlgo && bezierControlPoints.size() >= 2) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || confirmAction) {
                vector<Point> curvePts = (currentAlgo == ALG_BEZIER_PARAMETRIC) 
                                         ? ParametricBezierCurve(bezierControlPoints)
                                         : DeCasteljauBezierCurve(bezierControlPoints);

                for (const auto& pt : curvePts) {
                    if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS) {
                        canvas[pt.x][pt.y] = WHITE;
                    }
                }
                bezierControlPoints.clear();
            }
        }

        if (currentMode == MODE_FREE_DRAW && !isCircleAlgo && !isBezierAlgo && polyStarted) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || confirmAction) {
                vector<Point> closingEdge = ComputeLine(lastVertex, firstPolyVertex, currentAlgo);
                for (auto &pt : closingEdge) {
                    if (pt.x >= 0 && pt.x < GRID_COLS && pt.y >= 0 && pt.y < GRID_ROWS)
                        canvas[pt.x][pt.y] = WHITE;
                }
                polyStarted = false;
                originalPolyForClip = currentPolyVertices;
            }
        }

        if (currentMode == MODE_FILL) {
            if (spacePressed && fillStep < fillPixels.size()) {
                for (int i = 0; i < 15 && fillStep < fillPixels.size(); ++i) {
                    Point pt = fillPixels[fillStep++];
                    canvas[pt.x][pt.y] = RED;
                }
            }
            if (IsKeyPressed(KEY_A)) {
                while (fillStep < fillPixels.size()) {
                    Point pt = fillPixels[fillStep++];
                    canvas[pt.x][pt.y] = RED;
                }
            }
        }

        if (currentMode == MODE_SINGLE_STEP) {
            if (spacePressed && endSelected && currentStep < linePoints.size()) {
                currentStep++;
            }
            if (IsKeyPressed(KEY_F) && endSelected) {
                currentStep = linePoints.size();
            }
        }

        BeginDrawing();
            ClearBackground(BLACK);

            for (int x = 0; x < GRID_COLS; ++x) {
                for (int y = 0; y < GRID_ROWS; ++y) {
                    if (canvas[x][y].r != 0 || canvas[x][y].g != 0 || canvas[x][y].b != 0) {
                        DrawVirtualPixel(x, y, canvas[x][y]);
                    }
                }
            }

            for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE) DrawLine(x, 0, x, SCREEN_HEIGHT, DARKGRAY);
            for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE) DrawLine(0, y, SCREEN_WIDTH, y, DARKGRAY);

            if (currentMode == MODE_FREE_DRAW && isBezierAlgo) {
                if (bezierControlPoints.size() > 1) {
                    for (size_t i = 0; i + 1 < bezierControlPoints.size(); ++i) {
                        vector<Point> ctrlLine = BresenhamLine(bezierControlPoints[i], bezierControlPoints[i+1]);
                        for (const auto& pt : ctrlLine) {
                            DrawVirtualPixel(pt.x, pt.y, DARKGRAY);
                        }
                    }
                }

                if (bezierControlPoints.size() >= 2) {
                    vector<Point> liveCurve = (currentAlgo == ALG_BEZIER_PARAMETRIC) 
                                              ? ParametricBezierCurve(bezierControlPoints)
                                              : DeCasteljauBezierCurve(bezierControlPoints);

                    for (const auto& pt : liveCurve) {
                        DrawVirtualPixel(pt.x, pt.y, SKYBLUE);
                    }
                }

                for (size_t i = 0; i < bezierControlPoints.size(); ++i) {
                    Color pColor = (draggedPointIdx == (int)i) ? GREEN : YELLOW;
                    DrawVirtualPixel(bezierControlPoints[i].x, bezierControlPoints[i].y, pColor);
                    
                    string label = "P" + to_string(i);
                    DrawText(label.c_str(), 
                             bezierControlPoints[i].x * CELL_SIZE + 2, 
                             bezierControlPoints[i].y * CELL_SIZE + 2, 
                             14, BLACK);
                }
            }

            if (currentMode == MODE_SINGLE_STEP) {
                if (startSelected) DrawVirtualPixel(startPoint.x, startPoint.y, GREEN);
                if (endSelected) DrawVirtualPixel(endPoint.x, endPoint.y, BLUE);

                for (size_t i = 0; i < currentStep; ++i) {
                    Color color = (i == currentStep - 1) ? YELLOW : RED;
                    DrawVirtualPixel(linePoints[i].x, linePoints[i].y, color);
                }
            }

            if (currentMode == MODE_FREE_DRAW) {
                if (isCircleAlgo && circleCenterSelected) {
                    DrawVirtualPixel(circleCenter.x, circleCenter.y, GREEN);
                } else if (!isCircleAlgo && currentAlgo != ALG_BEZIER_PARAMETRIC && polyStarted) {
                    DrawVirtualPixel(lastVertex.x, lastVertex.y, YELLOW);
                    DrawVirtualPixel(firstPolyVertex.x, firstPolyVertex.y, GREEN);
                }
            }

            if (currentMode == MODE_CLIP) {
                if (clipP0Selected && !clipP1Selected) {
                    DrawVirtualPixel(clipP0.x, clipP0.y, ORANGE);
                } else if (clipP0Selected && clipP1Selected) {
                    Point wTL = {clipWin.xMin, clipWin.yMin};
                    Point wTR = {clipWin.xMax, clipWin.yMin};
                    Point wBR = {clipWin.xMax, clipWin.yMax};
                    Point wBL = {clipWin.xMin, clipWin.yMax};

                    vector<Point> winEdges[] = {
                        BresenhamLine(wTL, wTR),
                        BresenhamLine(wTR, wBR),
                        BresenhamLine(wBR, wBL),
                        BresenhamLine(wBL, wTL)
                    };

                    for (const auto& edge : winEdges) {
                        for (const auto& pt : edge) {
                            DrawVirtualPixel(pt.x, pt.y, WHITE);
                        }
                    }
                }
            }

            DrawRectangle(0, 0, SCREEN_WIDTH, 90, Fade(BLACK, 0.85f));
            DrawText("[M] Switch Mode | [C] Clear Screen | [B] Benchmark", 10, 10, 16, RAYWHITE);

            const char* modeText = (currentMode == MODE_SINGLE_STEP) ? "Mode: 1. STEP-BY-STEP" :
                                   (currentMode == MODE_FREE_DRAW)   ? "Mode: 2. FREE DRAW" :
                                   (currentMode == MODE_FILL)        ? "Mode: 3. FILL" :
                                                                    "Mode: 4. CLIP (Sutherland-Hodgman)";
            DrawText(modeText, 480, 10, 16, YELLOW);

            if (currentMode == MODE_FREE_DRAW) {
                if (isBezierAlgo) {
                    if (bezierControlPoints.size() < 2) {
                        DrawText(TextFormat("Click on grid to add control points (%d points)", (int)bezierControlPoints.size()), 780, 10, 15, SKYBLUE);
                    } else {
                        DrawText(TextFormat("Points: %d | Drag yellow points | Left-Click grid: add point | Press ENTER: Lock", (int)bezierControlPoints.size()), 780, 10, 15, GREEN);
                    }
                }
                else if (isCircleAlgo) {
                    DrawText(circleCenterSelected ? "Click 2: Set Radius & Draw Circle" : "Click 1: Set Circle Center Point", 780, 10, 15, SKYBLUE);
                } else {
                    DrawText(polyStarted ? "[SHAPE IN PROGRESS] Right-Click / ENTER to Close Shape" : "[NEW SHAPE] Left-Click to place first point", 780, 10, 15, SKYBLUE);
                }
            } else if (currentMode == MODE_FILL) {
                DrawText(TextFormat("Step: %d / %d  (SPACE: Step | A: Fill All)", (int)fillStep, (int)fillPixels.size()),
                         620, 10, 16, GREEN);
            } else if (currentMode == MODE_CLIP) {
                if (!clipP0Selected) {
                    DrawText("Click 1: Set Top-Left of Clip Window", 780, 10, 15, SKYBLUE);
                } else if (!clipP1Selected) {
                    DrawText("Click 2: Set Bottom-Right of Clip Window", 780, 10, 15, SKYBLUE);
                } else {
                    DrawText("Press ENTER / SPACE to perform Sutherland-Hodgman Clip", 780, 10, 15, GREEN);
                }
            }

            if (currentMode == MODE_FILL) {
                DrawText("Active Fill Algorithm:", 10, 40, 14, RAYWHITE);
                DrawText("[7] Flood Fill",  200, 40, 14, (currentFillAlgo == FILL_FLOOD_FILL) ? GREEN : GRAY);
                DrawText("[8] Scanline",    360, 40, 14, (currentFillAlgo == FILL_SCANLINE) ? GREEN : GRAY);
                DrawText("([F] also toggles between them)", 500, 40, 14, GRAY);
            } else if (currentMode != MODE_CLIP) {
                DrawText("Active Algorithm:", 10, 40, 14, RAYWHITE);
                DrawText("[1] Analytic",            140, 40, 14, (currentAlgo == ALG_ANALYTIC) ? GREEN : GRAY);
                DrawText("[2] DDA",                 260, 40, 14, (currentAlgo == ALG_DDA) ? GREEN : GRAY);
                DrawText("[3] Bresenham",           340, 40, 14, (currentAlgo == ALG_BRESENHAM) ? GREEN : GRAY);
                DrawText("[4] Parametric Circ",     470, 40, 14, (currentAlgo == ALG_PARAMETRIC_CIRC) ? GREEN : GRAY);
                DrawText("[5] Symm Circ",           640, 40, 14, (currentAlgo == ALG_SYMMETRICAL_INC_CIRC) ? GREEN : GRAY);
                DrawText("[6] Bresenham Circ",      750, 40, 14, (currentAlgo == ALG_BRESENHAM_CIRC) ? GREEN : GRAY);
                DrawText("[7] Bezier Param",        920, 40, 14, (currentAlgo == ALG_BEZIER_PARAMETRIC) ? GREEN : GRAY);
                DrawText("[8] Bezier DeCasteljau", 1080, 40, 14, (currentAlgo == ALG_DE_CASTELJAU_BEZIER) ? GREEN : GRAY);
            }

            if (currentMode == MODE_SINGLE_STEP && endSelected) {
                DrawText(TextFormat("Step: %d / %d  (SPACE: Step Forward | F: Finish)",
                         (int)currentStep, (int)linePoints.size()),
                         10, 65, 16, YELLOW);
            }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}