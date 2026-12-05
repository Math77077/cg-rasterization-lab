# raster-lab

An interactive, grid-based playground for classic **2D computer graphics algorithms**, built with C++17 and [raylib](https://www.raylib.com/). Each algorithm draws on a *virtual pixel grid* (20×20 px cells), so you can step through it pixel by pixel and compare it against its alternatives.

Developed for the Computer Graphics course (DCC703) at UFRR. The four course assignments, plus a clipping extra, live in one program:

| # | Topic | Algorithms |
|---|-------|------------|
| 1 | Line rasterization | Analytic, DDA, Bresenham |
| 2 | Circle rasterization | Parametric equation, Incremental with symmetry, Bresenham (midpoint) |
| 3 | Polygon / region filling | Flood Fill, Scanline (edge tables) |
| 4 | Bézier curves | Parametric (Bernstein), De Casteljau |
| + | Extra | Sutherland-Hodgman polygon clipping |

## Features

- **Step-by-step mode** – watch each algorithm place its pixels one at a time.
- **Free-draw mode** – draw polygons, circles and Bézier curves with any algorithm; drag Bézier control points live.
- **Fill mode** – fill the last drawn shape with Flood Fill or Scanline, stepwise or all at once.
- **Clip mode** – define a clip window and clip a polygon with Sutherland-Hodgman.
- **Benchmark (`B`)** – times the algorithms, counts the pixels each generates, checks whether their outputs are identical, and exports a PNG per algorithm.

## Controls

| Key / Mouse | Action |
|---|---|
| `M` | Switch mode (Step-by-step → Free draw → Fill → Clip) |
| `C` | Clear canvas |
| `1` `2` `3` | Line: Analytic / DDA / Bresenham |
| `4` `5` `6` | Circle: Parametric / Symmetric incremental / Bresenham |
| `7` `8` | Bézier: Parametric / De Casteljau (in Fill mode: Flood Fill / Scanline) |
| Left click | Place points / select |
| Right click or `Enter` | Close polygon · finish Bézier curve |
| `Space` | Advance one step · confirm clip |
| `F` | Finish step-by-step (Fill mode: toggle algorithm) |
| `A` | Fill mode: fill everything |
| `B` | Run benchmark for the current mode |

## Build

Developed and tested on **Linux (Pop!_OS, Ubuntu-based)**. Requires CMake ≥ 3.14, a C++17 compiler and Git. raylib 5.0 is downloaded and compiled automatically via `FetchContent`, so you only need its system dependencies.

### Linux (Debian / Ubuntu / Pop!_OS)

```bash
sudo apt update
sudo apt install build-essential git cmake \
    libasound2-dev libx11-dev libxrandr-dev libxi-dev \
    libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev \
    libwayland-dev libxkbcommon-dev
```

Other distributions: see the [raylib wiki](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux) for the equivalent packages.

### Build and run

```bash
git clone https://github.com/Math77077/cg-rasterization-lab
cd cg-rasterization-lab
cmake -S . -B build
cmake --build build
./build/rasterizador
```

The first configure step takes a while because it downloads and builds raylib.

### Windows / macOS

Not tested. In principle the same CMake commands should work with a C++17 toolchain (on Windows/MSVC the executable ends up in `build\Debug\rasterizador.exe`). Reports are welcome.

> The window is 1920×1080. Run it on a Full HD display or adjust `SCREEN_WIDTH` / `SCREEN_HEIGHT` in `include/core.h`.

## Project structure

```
include/            headers (one per module)
src/
├── main.cpp        interactive shell: input handling, UI
├── core.cpp        canvas, helpers
├── lines.cpp       Analytic, DDA, Bresenham lines
├── circles.cpp     Parametric, symmetric incremental, Bresenham circles
├── fill.cpp        Flood Fill, Scanline fill
├── bezier.cpp      Parametric and De Casteljau curves
├── clipping.cpp    Sutherland-Hodgman
├── compute.cpp     algorithm dispatcher
├── render.cpp      virtual pixel drawing
├── export.cpp      PNG exporters
└── benchmark.cpp   timing / comparison reports
docs/reports/       technical reports (PDF)
```

## Reports

Technical-comparative reports written for the course (in Portuguese):

| # | Topic | Report |
|---|-------|--------|
| 1 | Line rasterization | [01-line-rasterization.pdf](docs/reports/01-line-rasterization.pdf) |
| 2 | Circle rasterization | [02-circle-rasterization.pdf](docs/reports/02-circle-rasterization.pdf) |
| 3 | Polygon fill | [03-polygon-fill.pdf](docs/reports/03-polygon-fill.pdf) |
| 4 | Bézier curves | [04-bezier-curves.pdf](docs/reports/04-bezier-curves.pdf) |
| 5 | Sutherland-Hodgman clipping | [05-sutherland-hodgman-clipping.pdf](docs/reports/05-sutherland-hodgman-clipping.pdf) |

## Notes

- Console output of the benchmarks is in Portuguese (original course language); the UI is in English.
- `FloodFill` is recursive, so very large regions can exhaust the stack.

## Contributing

Contributions are welcome! Please read the [Contributing Guide](CONTRIBUTING.md) and the [Code of Conduct](CODE_OF_CONDUCT.md). To report a vulnerability, see the [Security Policy](SECURITY.md).

## License

[MIT](LICENSE)