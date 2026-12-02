# Geometric Pattern Matching (`scale&overlap_v1`)

Multi-instance, rotation- and scale-invariant 2D geometric pattern matching engine in C++17 (OpenCV + Qt6), using normalized edge gradients, AVX2-accelerated scoring, and coarse-to-fine pyramid search.

## Features

- **Scale & Rotation Invariance**: Searches across `0.5x – 2.0x` scale and `±180°` rotation using a coarse-to-fine model/image pyramid with parabolic sub-pixel, sub-angle, and sub-scale refinement.
- **Dynamic Edge Extraction**: Gaussian smoothing + Sobel gradients + Canny edge detection with Otsu-based automatic threshold calibration (plus manual override and Sobel magnitude fallback).
- **Multi-Instance & Overlap Control**: Greedy rotated-box IoU Non-Maximum Suppression (`max_overlap = 0.35`, `max_instances = 10`).
- **Interactive Qt6 GUI**:
  - Click-and-drag anywhere on the canvas to draw a template ROI, or drag corner/rotation handles to adjust.
  - **Reuse Last Trained ROI** button (persisted via `QSettings`) for repeatable testing.
  - Live preprocessing preview (`Original`, `Smoothed`, `Edge Mask`, `Gradient Magnitude`).
  - Batch folder testing with annotated result export and terminal `[Folder Summary]` statistics (match percentage, total instances, average time, and average score).

## Project Structure

```text
scale&overlap_v1/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── include/
│   ├── GeometricEngine1.hpp
│   ├── MainWindow.hpp
│   ├── PatternMatchController.hpp
│   └── canvas.hpp
└── src/
    ├── GeometricEngine1.cpp
    ├── MainWindow.cpp
    ├── PatternMatchController.cpp
    ├── canvas.cpp
    └── main1.cpp
```

## Build Instructions

### Prerequisites
- C++17 compiler (MSVC 2022+ / GCC / Clang) with AVX2 and OpenMP support
- CMake 3.16+
- OpenCV (`core`, `imgproc`, `imgcodecs`)
- Qt6 (`Widgets`)

### CMake Build (Windows / MSVC)
```powershell
cmake -B build -S . -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/msvc2022_64" -DOpenCV_DIR="C:/path/to/opencv/build"
cmake --build build --config Release
```
The executable is generated at `build/Release/geometric_gui.exe`.
