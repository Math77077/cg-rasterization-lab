# Contributing Guide

Thank you for your interest in contributing to **raster-lab**! This repository is an interactive C++17/raylib playground for classic 2D computer graphics algorithms (line and circle rasterization, polygon fill, Bézier curves and polygon clipping), originally built for a Computer Graphics course.

By participating, you agree to follow our [Code of Conduct](CODE_OF_CONDUCT.md).

## What's in this repository?
- **`src/` and `include/`**: one module per topic (`lines`, `circles`, `fill`, `bezier`, `clipping`, ...) plus `main.cpp`, the interactive shell.
- **`CMakeLists.txt`**: builds the project and downloads raylib 5.0 automatically (`FetchContent`).
- **`docs/`**: technical reports comparing the algorithms.

## Requirements
Before contributing, make sure you have:
- A C++17 compiler (GCC, Clang or MSVC)
- CMake 3.14+
- Git
- A machine able to open an OpenGL window (the app is 1920×1080). On Linux you may need the raylib system dependencies; see the [raylib wiki](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux).

## Branching model
This project follows **git flow**:

| Branch | Purpose |
|---|---|
| `main` | Stable, released code only |
| `dev` | Integration branch; **all pull requests target `dev`** |
| `feature/*` | New features and refactors, branched from `dev` |
| `bugfix/*` | Bug fixes, branched from `dev` |
| `docs/*` | Documentation-only changes, branched from `dev` |
| `release/*` | Release preparation, merged into `main` and `dev` |

## How to contribute

1. **Fork the repository** (GitHub UI).
2. **Clone your fork**
   ```bash
   git clone https://github.com/<your-user>/raster-lab.git
   cd raster-lab
   git checkout dev
   ```
3. **Create a new branch from `dev`**
   Use a descriptive name and prefix:
   ```bash
   git checkout -b feature/add-midpoint-ellipse
   # or
   git checkout -b bugfix/fix-flood-fill-stack-overflow
   # or
   git checkout -b docs/update-readme
   ```
4. **Build and test your changes**
   ```bash
   cmake -S . -B build
   cmake --build build
   ./build/rasterizador
   ```
5. **Commit your changes**
   Write clear commit messages using [Conventional Commits](https://www.conventionalcommits.org/):
   ```bash
   git commit -m "feat(circles): add midpoint ellipse algorithm"
   ```
6. **Push your branch and open a Pull Request against `dev`** (not `main`). Describe what changed, why, and how you tested it.

## Best practices

* **One module, one topic:** put each algorithm in the module it belongs to and declare it in the matching header. Add a new module (`.cpp` + `.h`) for a new family of algorithms and list it in `CMakeLists.txt`.
* **Keep algorithms faithful and readable:** this is a teaching project, so prefer clear code that follows the textbook algorithm over clever optimizations. Comment any deliberate deviation.
* **Compare, don't just add:** a new algorithm should plug into the benchmark (`[B]`) so it can be compared with its alternatives (pixel count, time, and whether outputs are identical).
* **Respect the virtual grid:** always bounds-check against `GRID_COLS` / `GRID_ROWS` before writing to `canvas`. Do not change `SCREEN_WIDTH`, `SCREEN_HEIGHT` or `CELL_SIZE` without opening a discussion first.
* **Do not commit generated files:** build directories, binaries, and PNGs exported by the benchmark stay out of the repository (see `.gitignore`). Curated screenshots go in `docs/images/`.
* **Keep PRs focused:** one change per pull request; avoid mixing refactors with new features.

## Good contribution ideas

* Replace the recursive `FloodFill` with an iterative (stack/queue-based) version to avoid stack overflow on large regions.
* Fix the integer overflow in `Factorial` for Bézier curves with many control points (e.g., compute the binomial coefficient iteratively).
* Add line clipping algorithms (Cohen-Sutherland, Liang-Barsky).
* Add Wu's antialiased line algorithm.
* Add a midpoint ellipse algorithm.
* Add automated tests for the algorithm modules (they have no raylib dependency in their logic).
* Add a Portuguese translation of the documentation.

## Reporting bugs and suggesting features
Open an issue describing the problem or idea. For bugs, include your OS, compiler, steps to reproduce, and what you expected to happen. For security problems, **do not open a public issue**; see [SECURITY.md](SECURITY.md).