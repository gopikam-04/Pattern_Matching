# vision_gm — API Schema Reference

> **Audience:** External developers integrating the Geometric Engine into their
> own applications (C++ library consumers, CLI/batch-script authors, or GUI
> contributors).

---

## 1 — Training Pipeline (Input → Blackbox → Output)

The training pipeline takes one reference image, learns the object's shape,
and produces an internal model that all subsequent matching calls use.
**Call once per object template.**

```
 ┌─────────────────────────────────────────────────────────┐
 │                         INPUTS                          │
 │                                                         │
 │  1. referenceImage ── grayscale image (cv::Mat, 8UC1)   │
 │  2. roi ───────────── region of interest                │
 │     ├── cx, cy ────── centre of the ROI (pixels)        │
 │     ├── w, h ──────── width and height (pixels)         │
 │     └── theta ─────── orientation angle (degrees)       │
 │  3. angleRange ────── search half-range (degrees)       │
 │  4. matchThreshold ── minimum acceptance score (0–1)    │
 └───────────────────────────┬─────────────────────────────┘
                             │
                             ▼
 ┌─────────────────────────────────────────────────────────┐
 │               BLACKBOX: TRAINING ENGINE                 │
 │                                                         │
 │  1. Extract upright patch from rotated ROI (affine warp)│
 │  2. Gaussian smoothing (5×5, σ auto)                    │
 │  3. Edge extraction (Canny, auto-thresholds)            │
 │  4. Gradient field computation (Sobel)                  │
 │  5. Spatially-stratified edge point sampling            │
 │  6. Multi-resolution pyramid construction               │
 │  7. Angle search table generation                       │
 └───────────────────────────┬─────────────────────────────┘
                             │
                             ▼
 ┌─────────────────────────────────────────────────────────┐
 │                        OUTPUTS                          │
 │                                                         │
 │  • success ─────── bool (true = model ready)            │
 │  • templateSize ── width × height of the learned ROI    │
 └─────────────────────────────────────────────────────────┘
```

### 1.1 Training Inputs — Detail

#### Region of Interest (ROI)

The ROI defines a rotatable rectangle on the reference image. It is **not**
an axis-aligned bounding box — the user can rotate it to tightly frame
arbitrarily-oriented parts without capturing excess background.

| Field   | Type     | Description                                                         |
|---------|----------|---------------------------------------------------------------------|
| `cx`    | `double` | X-coordinate of the ROI centre, in image pixels.                    |
| `cy`    | `double` | Y-coordinate of the ROI centre, in image pixels.                    |
| `w`     | `double` | Width of the ROI rectangle (pixels). Must be ≥ 10.                  |
| `h`     | `double` | Height of the ROI rectangle (pixels). Must be ≥ 10.                 |
| `theta` | `double` | Orientation of the ROI rectangle in degrees, measured from the positive X-axis. `0°` = horizontal (aligned with the image X-axis). |

> [!NOTE]
> The engine extracts an axis-aligned **upright patch** from this rotated
> rectangle via an affine warp — the output patch is always `w × h`
> regardless of `theta`. This means the crop size and edge detection are
> rotation-invariant; changing `theta` reframes the object, it does not
> change the patch dimensions.

#### Other Inputs

| Parameter          | Type       | Required | Default | Description                                                |
|--------------------|------------|----------|---------|------------------------------------------------------------|
| `referenceImage`   | `cv::Mat`  | **Yes**  | —       | Grayscale (8UC1) image containing the reference object.    |
| `angleRange`       | `float`    | No       | `180`   | Angle search half-range in degrees. `180` = full ±180° rotation search. Lower values speed up matching when the object's orientation is constrained. |
| `matchThreshold`   | `float`    | No       | `0.65`  | Minimum score (0–1) for a candidate to count as a hit. Raise to cut false positives; lower if real parts are being missed. |

#### Preprocessing Parameters

The engine provides live preprocessing probes in the GUI:

| Parameter        | Default Value   | What it does                                                          |
|------------------|-----------------|-----------------------------------------------------------------------|
| Blur kernel      | `5` (5×5)       | Gaussian smoothing before edge detection. Suppresses high-frequency noise. |
| Blur sigma       | `0.0` (auto)    | OpenCV derives σ ≈ 1.1 from the 5×5 kernel.                           |
| Canny mode       | auto-calibrate  | Low/high thresholds derived dynamically via Otsu on gradient magnitude with manual fallback option. |
| Edge fallback    | Sobel + Otsu    | If Canny finds too few edges (< 0.2% of ROI area), the engine automatically falls back to Sobel magnitude thresholding. |
| Point sampling   | stratified grid | Edge points are sampled on a spatial grid to ensure even coverage across all features. Budget: 50–2000 points. |

### 1.2 Training Output — Detail

| Output             | Type          | Description                                                     |
|--------------------|---------------|-----------------------------------------------------------------|
| `success`          | `bool`        | `true` = model learned successfully. `false` = too few edge points extracted (< 50 usable features in the ROI). |
| `templateSize`     | `cv::Size2i`  | Pixel dimensions (W × H) of the learned template.               |

---

## 2 — Matching Pipeline (Input → Blackbox → Output)

The matching pipeline takes a test frame and returns every detected instance
of the trained object — position, angle, scale, score, and quality diagnostics.
**Requires a trained model (§1).**

```
 ┌─────────────────────────────────────────────────────────┐
 │                         INPUTS                          │
 │                                                         │
 │  1. testImage ──── cv::Mat (test frame, BGR or gray)    │
 │  2. matchThreshold ── float (minimum acceptance score)  │
 └───────────────────────────┬─────────────────────────────┘
                             │
                             ▼
 ┌─────────────────────────────────────────────────────────┐
 │               BLACKBOX: MATCHING ENGINE                 │
 │                                                         │
 │  1. Convert to grayscale + build image pyramid          │
 │  2. Coarse grid scan (all angles × all positions)       │
 │  3. Pyramid descent refinement (top-N candidates)       │
 │  4. Sub-pixel interpolation (parabolic fitting)         │
 │  5. Non-maximum suppression (overlap-based)             │
 │  6. Per-instance quality analysis (G / Y / R)           │
 └───────────────────────────┬─────────────────────────────┘
                             │
                             ▼
 ┌─────────────────────────────────────────────────────────┐
 │                        OUTPUTS                          │
 │                                                         │
 │  ProcessResult                                          │
 │  ├── instances[] ── every detected object instance      │
 │  │   └── per instance:                                  │
 │  │       ├── x, y ──── sub-pixel centre (float)         │
 │  │       ├── angle ─── rotation in degrees (float)      │
 │  │       ├── scale ─── detected scale factor (float)    │
 │  │       ├── score ─── match confidence 0–1 (float)     │
 │  │       ├── contour   model outline at detected pose   │
 │  │       └── quality   green / yellow / red breakdown   │
 │  └── timing ──────── per-stage wall-clock breakdown     │
 └─────────────────────────────────────────────────────────┘
```

### 2.1 Matching Inputs — Detail

| Parameter        | Type       | Required | Default | Description                                         |
|------------------|------------|----------|---------|-----------------------------------------------------|
| `testImage`      | `cv::Mat`  | **Yes**  | —       | Test frame (BGR colour or grayscale). Any resolution.|
| `matchThreshold` | `float`    | No       | `0.65`  | Minimum score (0–1) for a candidate to be accepted. Same knob as training — set once, used everywhere. |



#### Search Parameters (engine-internal, not user-tunable)

These govern the internal search strategy. They are hardcoded at values
validated across production workloads and are documented for reference only.

| Parameter          | Hardcoded Value | What it does                                                       |
|--------------------|-----------------|---------------------------------------------------------------------|
| Scale range        | `0.90 – 1.10`  | Object-size search range: the engine looks for the object between 90% and 110% of the trained template size. This compensates for slight real-world size variation (distance, zoom). This is **not** the image pyramid scale — the pyramid is an internal acceleration structure. |
| Max instances      | `0` (All)       | All instances clearing matchThreshold are detected (unlimited). |
| Overlap threshold  | `0.35`          | Instances whose bounding areas overlap more than 35% are merged (NMS). |
| Sub-pixel refine   | enabled         | Parabolic interpolation refines position, angle, and scale to sub-pixel precision. Always on. |

### 2.2 Matching Output — Detail

#### Top-Level: `ProcessResult`

| Field      | Type                  | Description                                              |
|------------|-----------------------|----------------------------------------------------------|
| `instances`| `vector<MatchResult>` | All accepted detections, ranked by score (best first).   |
| `timing`   | `Timings`             | Per-stage wall-clock breakdown (see below).              |

#### Per-Instance: `MatchResult`

| Field     | Type         | Description                                             |
|-----------|--------------|---------------------------------------------------------|
| `found`   | `bool`       | `true` if this slot holds a valid detection.            |
| `score`   | `float`      | Normalised match confidence (0–1). Higher = better.     |
| `refined` | `PoseResult` | **Final pose — use this for all downstream work.**      |

#### Per-Instance Pose: `PoseResult`

| Field      | Type                       | Description                                      |
|------------|----------------------------|--------------------------------------------------|
| `x`        | `float`                    | Object centre X (pixels, sub-pixel precision).   |
| `y`        | `float`                    | Object centre Y (pixels, sub-pixel precision).   |
| `angle`    | `float`                    | Rotation angle (degrees).                        |
| `scale`    | `float`                    | Detected scale factor relative to the template.  |
| `score`    | `float`                    | Match confidence (0–1).                          |
| `contour`  | `vector<vector<Point>>`    | Model outline projected onto the detected pose.  |
| `quality`  | `QualityCounts`            | Aggregate quality breakdown (see below).         |

#### Quality Diagnostics

Each model edge point is classified by how well it aligns with the
corresponding gradient in the test image:

| Colour       | Meaning                                         | Interpretation                  |
|-------------|--------------------------------------------------|---------------------------------|
| 🟢 **Green**  | Strong alignment (high dot product)             | Feature matches well.           |
| 🟡 **Yellow** | Marginal alignment                               | Minor deviation — acceptable.   |
| 🔴 **Red**    | Poor alignment (low dot product)                 | Feature missing or deformed.    |

**`QualityCounts`** — aggregate summary per instance:

| Field                     | Type  | Description                |
|---------------------------|-------|----------------------------|
| `ng`, `ny`, `nr`          | `int` | Raw point counts per colour.|
| `pct_g`, `pct_y`, `pct_r` | `int` | Percentages per colour.    |

#### `Timings` — performance breakdown

| Field       | Type         | Description                          |
|-------------|--------------|--------------------------------------|
| `pyramid`   | `double` (ms)| Image pyramid construction.          |
| `coarse`    | `double` (ms)| Coarse grid scan.                    |
| `refine`    | `double` (ms)| Pyramid descent refinement.          |
| `subpix`    | `double` (ms)| Sub-pixel interpolation pass.        |
| `total`     | `double` (ms)| End-to-end wall-clock.               |
| `checks`    | `int`        | Total score evaluations performed.   |
| `candidates`| `int`        | Coarse candidates entering descent.  |
| `instances` | `int`        | Final accepted instance count.       |

---

## 3 — Architecture

### Layer Dependency Rules

```
 ┌──────────────────────────────────────────────────────────────┐
 │  GeometricEngine1.hpp         depends on → OpenCV only      │
 │    Pure CV engine. No Qt. Can be linked standalone.         │
 ├──────────────────────────────────────────────────────────────┤
 │  PatternMatchController.hpp   depends on → Engine + Qt I/O  │
 │    Workflow orchestration (load, train, detect, batch).     │
 ├──────────────────────────────────────────────────────────────┤
 │  MainWindow.hpp / canvas.hpp  depends on → Controller + Qt  │
 │    GUI shell. Builds widgets, reads values, paints results. │
 │    Replaceable — no engine calls happen in this layer.      │
 └──────────────────────────────────────────────────────────────┘
```

- ✅ CLI tools and external libraries can link `GeometricEngine` alone — zero Qt dependency.
- ✅ The controller adds workflow orchestration with minimal Qt types (`QString`, `QDir`).
- ✅ The GUI layer is a separate, replaceable display shell.

### Build Configuration

| CMake Option | Default | Effect                                                     |
|--------------|---------|------------------------------------------------------------|
| `USE_CUDA`   | `OFF`   | CUDA-accelerated per-pixel pipeline (requires OpenCV CUDA).|
| `USE_AVX2`   | `ON`    | AVX2 SIMD for the scoring inner loop (significant speedup).|

---

## 4 — End-to-End Workflow Summary

```
 ┌─────────────────┐     ┌────────────────┐     ┌──────────────────┐
 │  1. LOAD IMAGE   │ ──→ │  2. DRAW ROI    │ ──→ │  3. TRAIN MODEL  │
 │  (reference)     │     │  (cx,cy,w,h,θ)  │     │  (one-time)      │
 └─────────────────┘     └────────────────┘     └────────┬─────────┘
                                                          │
                          ┌───────────────────────────────┘
                          ▼
 ┌────────────────────────────────────────────────────────────────────┐
 │  4. DETECT (per frame or batch)                                   │
 │                                                                    │
 │  For each test image:                                              │
 │    → Engine returns instances[] with x, y, angle, scale, score    │
 │    → Each instance includes quality diagnostics (G/Y/R)           │
 │    → Timing breakdown available for performance profiling         │
 └────────────────────────────────────────────────────────────────────┘
```
