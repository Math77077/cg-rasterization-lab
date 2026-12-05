#include "benchmark.h"
#include "export.h"
#include "lines.h"
#include "circles.h"
#include "bezier.h"
#include "fill.h"
#include "clipping.h"
#include <iostream>
#include <chrono>
using namespace std;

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

void RunCleanFillBenchmark(const vector<Point>& polyVertices, bool isCircle, Point circleCenter, int radius) {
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
