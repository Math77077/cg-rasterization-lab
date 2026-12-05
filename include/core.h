#pragma once
// Shared types, constants and the virtual pixel grid used by every module.
#include "raylib.h"
#include <vector>

const int SCREEN_WIDTH = 1920;
const int SCREEN_HEIGHT = 1080;
const int CELL_SIZE = 20;

const int GRID_COLS = SCREEN_WIDTH / CELL_SIZE;
const int GRID_ROWS = SCREEN_HEIGHT / CELL_SIZE;

extern Color canvas[GRID_COLS][GRID_ROWS];

void ClearCanvas();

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

bool ColorEquals(Color c1, Color c2);
bool ArePointVectorsEqual(std::vector<Point> v1, std::vector<Point> v2);
