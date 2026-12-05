#include "export.h"
#include "render.h"
#include "compute.h"
#include "lines.h"
#include "bezier.h"
#include "fill.h"
#include "clipping.h"
using namespace std;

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

void ExportFillAlgorithmImage(FillAlgorithm fillAlgo, const vector<Point>& polyVertices, const char* filename, bool isCircle, Point circleCenter, int radius) {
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
