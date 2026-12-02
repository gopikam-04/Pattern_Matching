# vision_gm — Geometric Engine

A Qt6 + OpenCV desktop application implementing a **rotation-invariant,
multi-instance, sub-pixel geometric (shape-based) template matcher**, tuned
for large (5–12 MP) fixed-camera industrial inspection frames.

Given a single training image and a hand-drawn Region of Interest (ROI), the
engine learns a sparse edge-gradient model of the object and then locates
every occurrence of that object in subsequent frames — reporting position,
rotation angle, scale, and a per-instance match-quality score — without any
machine learning or per-part retraining.

For the full algorithm walkthrough (why each stage exists, step-by-step
data flow, flowcharts, and a worked numeric example), see
**[docs/GEOMETRIC_ENGINE_ALGORITHM.md](docs/GEOMETRIC_ENGINE_ALGORITHM.md)**.

## Project layout

```
.
├── CMakeLists.txt          Build configuration (OpenCV + Qt6, CUDA/AVX2/OpenMP toggles)
├── include/                Public headers
│   ├── GeometricEngine1.hpp
│   ├── MainWindow.hpp
│   └── canvas.hpp
├── src/                    Implementation
│   ├── GeometricEngine1.cpp   The matching algorithm (no Qt dependency)
│   ├── MainWindow.cpp         Application shell / controller
│   ├── canvas.cpp              Image view + ROI editor + result overlay
│   ├── main1.cpp               geometric_gui entry point
│   └── main_cli.cpp            geometric_engine1 entry point (CLI stub)
└── docs/
    └── GEOMETRIC_ENGINE_ALGORITHM.md   Full algorithm & architecture reference
```

## Build

Requires OpenCV and Qt6 (paths configured in `CMakeLists.txt` for the
author's machine — update `OpenCV_DIR` and `Qt6_DIR` for your setup).

```
cmake -B build -S .
cmake --build build --config Release
```

This produces two targets:

| Target | Description |
|---|---|
| `geometric_gui` | Interactive desktop app — load an image, draw an ROI, train, and inspect a live/folder feed. |
| `geometric_engine1` | CLI entry point — currently a stub; the engine's `processBatch()` API is ready for scripted/batch use but not yet wired up here. |

## Usage

1. **Load Reference Image** — pick a representative photo of the part.
2. Drag/rotate the ROI box over the object.
3. **Train Template from Bounding ROI** — learns the shape model.
4. Tune scale range, angle range, score threshold, and instance/overlap
   limits from the parameter panel; detection re-runs live as you adjust them.
5. **Select Test Folder** + **Next Image** to batch-run detection across a
   folder of images, saving annotated results to `<folder>/annotated_results/`.
