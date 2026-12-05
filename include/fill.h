#pragma once
// Polygon / region filling (Aula 08): Flood Fill and Scanline (edge tables).
#include "core.h"

bool IsEnclosed(int seedX, int seedY);
std::vector<Point> FindParitySeeds();
void FloodFill(int x, int y, Color targetColor, Color newColor);
void ScanlineFill(const std::vector<Point>& polyVertices, Color fillColor, bool isCircle = false, Point center = {-1, -1}, int radius = 0);
std::vector<Point> CaptureFillPixels(FillAlgorithm fillAlgo, const std::vector<Point>& polyVertices, bool isCircle = false, Point circleCenter = {-1, -1}, int radius = 0);
