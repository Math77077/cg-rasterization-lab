#pragma once
// Circle rasterization (Aula 07): Parametric, Incremental w/ symmetry, Bresenham.
#include "core.h"

std::vector<Point> ParametricCircle(Point p0, Point p1);
std::vector<Point> SymmetricalIncrementCircle(Point p0, Point p1);
std::vector<Point> BresenhamCircle(Point p0, Point p1);
