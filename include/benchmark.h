#pragma once
// Side-by-side comparison of the algorithms (timing, pixel counts, equality, PNG export).
#include "core.h"

void RunCleanBenchmark(Point p0, Point p1, bool isCircle);
void RunCleanFillBenchmark(const std::vector<Point>& polyVertices, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0);
void RunCleanBezierBenchmark(const std::vector<Point>& controlPoints);
void RunCleanClipBenchmark(const std::vector<Point>& originalPoly, ClipWindow win);
