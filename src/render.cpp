#include "render.h"

void DrawVirtualPixel(int gridX, int gridY, Color color) {
    DrawRectangle(
        gridX * CELL_SIZE + 1,
        gridY * CELL_SIZE + 1,
        CELL_SIZE - 2,
        CELL_SIZE - 2,
        color
    );
}
