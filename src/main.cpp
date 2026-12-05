#include "core.h"
#include "compute.h"
#include "lines.h"
#include "circles.h"
#include "bezier.h"
#include "fill.h"
#include "clipping.h"
#include "render.h"
#include "benchmark.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <string>
using namespace std;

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