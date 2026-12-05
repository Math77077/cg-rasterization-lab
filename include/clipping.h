#pragma once
// Polygon clipping: Sutherland-Hodgman against a rectangular window.
#include "core.h"

Point GetIntersection(Point p1, Point p2, ClipEdge edge, ClipWindow win);
bool IsInside(Point p, ClipEdge edge, ClipWindow win);
std::vector<Point> SutherlandHodgmanClip(const std::vector<Point> &poly, ClipWindow win);
