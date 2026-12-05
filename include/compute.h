#pragma once
// Dispatcher: runs the selected algorithm for a two-point shape.
#include "core.h"

std::vector<Point> ComputeLine(Point p0, Point p1, LineAlgorithm alg);
