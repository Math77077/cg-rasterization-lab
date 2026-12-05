#pragma once
// Line rasterization (Aula 06): Analytic, DDA, Bresenham.
#include "core.h"

std::vector<Point> AnalyticLine(Point p0, Point p1);
std::vector<Point> DDALine(Point p0, Point p1);
std::vector<Point> BresenhamLine(Point p0, Point p1);
