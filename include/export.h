#pragma once
// Screenshot exporters used by the benchmarks.
#include "core.h"

void ExportAlgorithmImage(Point p0, Point p1, LineAlgorithm alg, const char* filename);
void ExportFillAlgorithmImage(FillAlgorithm fillAlgo, const std::vector<Point>& polyVertices, const char* filename, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0);
void ExportBezierAlgorithmImage(const std::vector<Point>& controlPoints, LineAlgorithm alg, const char* filename);
void ExportClipAlgorithmImage(const std::vector<Point>& originalPoly, ClipWindow win, const char* filename);
