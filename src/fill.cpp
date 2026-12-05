#include "fill.h"
#include <cmath>
#include <algorithm>
using namespace std;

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

void ScanlineFill(const vector<Point>& polyVertices, Color fillColor, bool isCircle, Point center, int radius) {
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

vector<Point> CaptureFillPixels(FillAlgorithm fillAlgo, const vector<Point>& polyVertices, bool isCircle, Point circleCenter, int radius) {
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
