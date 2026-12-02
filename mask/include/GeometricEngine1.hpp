#pragma once
#define _USE_MATH_DEFINES

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// Optional CUDA acceleration. Define USE_CUDA at compile time (and link the
// OpenCV CUDA modules) to offload the per-pixel pipeline to the GPU. Without it,
// the engine is pure CPU and these headers are never included.
#ifdef USE_CUDA
#include <opencv2/core/cuda.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/cudafilters.hpp>
#include <opencv2/cudawarping.hpp>
#include <opencv2/cudaarithm.hpp>
#endif

// ─────────────────────────────────────────────────────────────────────────────
//  GeometricEngine (FIX) — multi-instance, full-feature, rotation-invariant
//  shape matcher, tuned for large (5–12 MP) fixed-camera frames.
//
//  Key fixes over the `var` engine:
//    * Hard cap on the model point budget (var was uncapped → cost blew up at
//      12 MP). Base level keeps full detail; coarse levels stay sparse.
//    * O(n) average pyramid dedup via unordered_set (var used O(n²) std::find
//      over a plain vector).
//    * Fixed-camera precompute: pyramid depth + coarse working resolution are
//      decided ONCE at configureCamera()/learnModel time, not per frame.
//    * Single base-level gradient pass reused for both scoring and the edge
//      mask (var ran two full 12 MP Sobel passes).
//    * Optional CUDA path for cvtColor / pyrDown / Sobel / magnitude.
//    * Batch API: processBatch() amortizes pyramid builds + scratch allocation
//      across N frames. processImage() is a backward-compatible shim.
// ─────────────────────────────────────────────────────────────────────────────

struct QualityCounts {
    int ng{0}, ny{0}, nr{0};
    int pct_g{0}, pct_y{0}, pct_r{0};
};

// ─────────────────────────────────────────────────────────────────────────────
//  Preprocessing pipeline: smooth -> extract edges (Canny primary, Sobel
//  fallback) -> gradient field. Every field here is a knob meant to be driven
//  by a GUI probe/slider, so keep this flat and 1:1 with a control.
// ─────────────────────────────────────────────────────────────────────────────
enum class EdgeMethod { Canny, SobelFallback };

struct PreprocessParams {
    // Stage 1 -- smoothing / noise removal.
    int    blurKernel{5};          // odd Gaussian kernel size
    double blurSigma{0.0};         // 0 = auto (OpenCV derives it from blurKernel)

    // Stage 2 -- edge extraction. Canny runs first; if its hysteresis output
    // has too few edge pixels to be usable, we fall back to Sobel.
    bool   autoCanny{true};        // default true: auto-calibrate Canny thresholds
    float  cannyFactor{1.0f};      // scale factor for gradient Otsu prominence
    int    cannyLow{80};           // used verbatim when autoCanny == false
    int    cannyHigh{180};         // used verbatim when autoCanny == false

    // Fraction of ROI-area edge pixels below which Canny is considered to
    // have failed to extract usable structure.
    float  minEdgeFraction{0.002f};

    // Sobel-fallback threshold on normalised (0-255) gradient magnitude.
    // <0 = auto (Otsu).
    float  sobelThreshold{-1.f};
};

// Read-only snapshot of the pipeline's intermediate stages for one ROI --
// what a GUI probe displays so a parameter change is visible immediately.
struct PreprocessPreview {
    cv::Mat smoothed;              // stage 1 output
    cv::Mat edges;                 // stage 2 output (post component-filter), 8U binary
    cv::Mat gradientMag;           // stage 3 |grad| magnitude, normalised 0-255 for display
    EdgeMethod          method{EdgeMethod::Canny};
    std::pair<int,int>  usedCanny{0, 0};
    int                 edgePixelCount{0};
};

struct FeaturePoints {
    std::vector<cv::Point2f> g, y, r;
};

struct PoseResult {
    float x{0}, y{0}, ang{0}, scale{1}, score{0};
    bool  validated{false};
    FeaturePoints points;
    QualityCounts quality;
    std::vector<std::vector<cv::Point>> contours;
};

struct Timings {
    double pyramid{0}, coarse{0}, refine{0}, subpix{0}, total{0};
    int    checks{0};
    int    candidates{0};
    int    instances{0};
};

struct MatchResult {
    bool       found{false};
    float      score{0};
    PoseResult raw;
    PoseResult refined;
};

struct ProcessResult {
    float                    score{0};
    MatchResult              match;
    std::vector<MatchResult> matches;
    Timings                  timing;
    std::string              file;
};

struct MatchSettings {
    float scale_min{0.95f};
    float scale_max{1.05f};
    float min_score{0.50f};
    bool  use_interpolation{true};

    int   max_instances{0}; // 0 = unlimited (detect all instances above min_score)
    float max_overlap{0.30f};
    float coarse_gate{0.40f};
    float coarse_gate_margin{0.15f};
    int   max_candidates{500};
};

constexpr int kMinModelPoints = 50;
constexpr int kMaxModelPoints = 2000;

// ─────────────────────────────────────────────────────────────────────────────
class GeometricEngine {
public:
    GeometricEngine();

    // Optional: tell the engine the fixed frame size up front so it can size the
    // pyramid and coarse working resolution once. Safe to skip — learnModel and
    // processImage both fall back to deriving this from the first image.
    void configureCamera(int frameWidth, int frameHeight);

    // Learn a model from the ROI. `pointBudget` is the HARD CAP on base-level
    // model points (var had none). `groupSize` controls the contour-stride
    // averaging granularity used to generate candidate points before capping.
    // `pp` drives the whole smooth -> edge-extract -> gradient pipeline; pass
    // a modified PreprocessParams to retune it (e.g. from GUI probes).
    bool learnModel(const cv::Mat& grayImg,
                    cv::Rect       roiRect,
                    const cv::Mat& mask         = cv::Mat(),
                    float          pointSpacingPx = 3.0f,
                    int            groupSize    = 3,
                    const PreprocessParams& pp  = PreprocessParams());

    void precomputeAngles(int angleRange, float angleStepDeg = 0.0f);

    // ── Single-frame entry point (backward-compatible) ────────────────────────
    //  Delegates to processBatch({imgBgr}, settings). Zero behavioral change
    //  for existing callers — identical results, same timing profile for B=1.
    ProcessResult processImage(const cv::Mat& imgBgr,
                               const MatchSettings& settings);

    // ── Batch entry point ─────────────────────────────────────────────────────
    //  Process N frames in one call. Savings over N × processImage():
    //    1. Gray pyramid builds parallelised across frames (OMP parallel for).
    //    2. Coarse grid offsets (ox_top / oy_top) allocated ONCE, shared by all.
    //    3. Score scratch buffer allocated ONCE, reused across all frames.
    //  Results are returned in the same order as `frames`. All logic, scoring
    //  math, NMS, and sub-pixel refinement are identical to processImage.
    std::vector<ProcessResult> processBatch(const std::vector<cv::Mat>& frames,
                                            const MatchSettings& settings);

    cv::Size2i modelSize() const { return model_size_; }
    std::pair<int,int> learnedCanny() const { return learned_canny_; }

    std::pair<int,int> computeCannyThresholds(const cv::Mat& grayRoi,
                                              float factor = 1.0f) const;

    // Cheap, read-only run of stage 1 (smooth) + stage 2 (edge extract) +
    // stage 3 (gradient magnitude) over a single ROI, for GUI live-preview
    // probes. Mirrors learnModel's own component-area heuristic, so what's
    // shown here is exactly what training would consume. Does not require
    // (or affect) a learned model.
    PreprocessPreview previewPreprocess(const cv::Mat& grayRoi,
                                        const PreprocessParams& pp) const;

private:
    // ── Model representation ──────────────────────────────────────────────────
    struct ModelLevel {
        std::vector<float> px, py;
        std::vector<float> vx, vy;
        int   n{0};
        float maxRadius{0};
    };

    struct EdgeField {
        cv::Mat    smooth;                      // stage 1 output
        cv::Mat    edges;
        cv::Mat    gx, gy;
        EdgeMethod method{EdgeMethod::Canny};   // which stage-2 path produced `edges`
    };

    // ── Per-frame data bundle ─────────────────────────────────────────────────
    //  Holds all pyramid-derived data for one frame. processSingleImage takes
    //  fxPyr/fyPyr as mutable so it can lazily fill intermediate gradient levels
    //  during the descent without rebuilding the gray pyramid.
    struct FrameData {
        std::vector<cv::Mat> imgPyr;          // gray pyramid [0 = full res]
        std::vector<cv::Mat> fxPyr;           // normalised x-gradient (lazy fill)
        std::vector<cv::Mat> fyPyr;           // normalised y-gradient (lazy fill)
        cv::Mat              baseMag;         // base magnitude (CPU: left empty)
        double               t_pyr_done{0.0};// wall-clock when pyramid is ready
    };

    // ── Private methods ───────────────────────────────────────────────────────

    // Stage 1+2 of the preprocessing pipeline: Gaussian smoothing, one Sobel
    // gradient pass, then Canny fed with that precomputed gx/gy (the
    // dx/dy overload) instead of re-deriving gradients internally. If
    // Canny's hysteresis leaves fewer than pp.minEdgeFraction of the ROI as
    // edge pixels, it's treated as a failed extraction and the edge mask is
    // rebuilt from the same gradient magnitude, thresholded (sobelEdgeMask).
    EdgeField extractFeatureField(const cv::Mat& gray,
                                  std::pair<int,int> canny,
                                  const cv::Mat& mask,
                                  int minComponentArea,
                                  const PreprocessParams& pp = PreprocessParams(),
                                  std::pair<int,int>* usedCanny = nullptr) const;

    // Sobel-fallback edge mask: thresholds a gradient magnitude that the
    // caller already computed (Otsu, or pp.sobelThreshold if set). Takes
    // `mag` directly rather than re-deriving it -- extractFeatureField's
    // single Sobel pass is the only gradient computation per call.
    cv::Mat sobelEdgeMask(const cv::Mat& mag, const PreprocessParams& pp) const;

    // Percentile-only half of computeCannyThresholds -- takes an
    // already-computed gradient magnitude instead of a raw image, so a
    // caller that already has gx/gy (e.g. extractFeatureField) doesn't have
    // to re-blur and re-Sobel just to pick thresholds.
    std::pair<int,int> computeCannyThresholdsFromGrad(const cv::Mat& mag,
                                                       float factor = 1.0f) const;
    // representative point per `groupSize` run of contour pixels, then if the
    // total exceeds `budget`, uniformly decimates to fit.
    void sampleModelPoints(const EdgeField& ef,
                           int groupSize, float spacingPx,
                           std::vector<cv::Point2f>& outPts,
                           std::vector<cv::Point2f>& outVecs) const;

    void buildModelPyramid(const std::vector<cv::Point2f>& basePts,
                           const std::vector<cv::Point2f>& baseVecs);

    // Writes into caller-supplied gx/gy (in place of returning a fresh pair)
    // so a caller passing an already-correctly-sized Mat lets Sobel reuse its
    // buffer instead of allocating -- see scr_imgPyr_/scr_fxPyr_/scr_fyPyr_.
    void fastNormGrad(const cv::Mat& gray, cv::Mat& gx, cv::Mat& gy,
                      cv::Mat* magOut = nullptr) const;

    // Per-frame pyramid construction (CPU or CUDA). Fills imgPyr[0..num_levels_-1]
    // and the top-level gradient fields. Base-level gradient is left empty on
    // the CPU path and computed lazily per candidate crop in processSingleImage.
    void buildSearchPyramid(const cv::Mat& imgBgr,
                            std::vector<cv::Mat>& imgPyr,
                            std::vector<cv::Mat>& fxPyr,
                            std::vector<cv::Mat>& fyPyr,
                            cv::Mat& baseMag) const;

    void scoreLevel(const ModelLevel& lvl,
                    float angleDeg, float scale,
                    const float* fx, const float* fy, int step, int w, int h,
                    const float* offX, const float* offY, int nOff,
                    float originX, float originY,
                    float* outScores,
                    int* ixBuf, int* iyBuf, float* rvxBuf, float* rvyBuf) const;

    // Bilinear sub-pixel score at a dx/dy shift from an ALREADY-rotated point
    // set (rpx/rpy/rvx/rvy, from buildRotationF in the .cpp) -- several
    // dx/dy probes at the sub-pixel refinement stage share the same angle,
    // so the caller rotates once and reuses it across those probes instead
    // of every probe redoing cos/sin/scale itself.
    float scorePoseBilinearRotated(const ModelLevel& lvl,
                                   const cv::Mat& fx, const cv::Mat& fy,
                                   const float* rpx, const float* rpy,
                                   const float* rvx, const float* rvy,
                                   float dx, float dy) const;

    float parabolic(float c, float l, float r) const;

    std::vector<std::vector<cv::Point>> contoursAtPose(
        float cx, float cy, float angleDeg, float scale) const;

    FeaturePoints analyzeQuality(const cv::Mat& fx, const cv::Mat& fy,
                                 const cv::Mat& edgeMask,
                                 float cx, float cy, float angleDeg, float scale,
                                 int w, int h) const;

    static QualityCounts countQuality(const FeaturePoints& fp);

    // ── Core single-frame processor ───────────────────────────────────────────
    //  Runs the coarse scan → descent → sub-pixel pipeline on one frame whose
    //  pyramid has already been built. Called by processBatch after the parallel
    //  pyramid-build phase.
    //
    //  Parameters shared across the whole batch (allocated once by processBatch):
    //    ox_top / oy_top   — flat coarse grid offsets at coarse_top_ resolution
    //    scrScores         — score scratch buffer, stride nOffPerThread per thread
    //    nOffPerThread     — elements per thread in scrScores
    //    t_pyr_done        — wall-clock when this frame's pyramid was ready
    //                        (used to split pyramid vs coarse timing correctly)
    ProcessResult processSingleImage(
        const std::vector<cv::Mat>& imgPyr,
        std::vector<cv::Mat>&       fxPyr,
        std::vector<cv::Mat>&       fyPyr,
        const std::vector<float>&   ox_top,
        const std::vector<float>&   oy_top,
        const MatchSettings&        settings,
        std::vector<float>&         scrScores,
        int                         nOffPerThread,
        double                      t_pyr_done);

    // ── Model state ───────────────────────────────────────────────────────────
    std::vector<ModelLevel>               pyramid_;
    std::vector<std::vector<cv::Point2f>> model_contours_;
    cv::Point2f model_center_{0, 0};
    cv::Size2i  model_size_{0, 0};

    std::vector<float> coarse_angles_;
    int   num_levels_{4};
    int   coarse_top_{0};          // deepest pyramid level for coarse scan
    float coarse_angle_step_{0};
    std::pair<int,int> learned_canny_{30, 90};

    // Position-only NMS radius applied to coarse-scan candidates before the
    // pyramid descent (see processImage stage 2b), as a fraction of the
    // top-level model's maxRadius -- collapses near-duplicate peaks (the
    // same physical instance picked up by adjacent coarse angles / grid
    // cells) down to one candidate before each independently pays for a
    // full pyramid descent. Deliberately smaller than expected
    // inter-instance spacing so distinct instances are never merged.
    static constexpr float kCoarseDedupRadiusFrac = 0.5f;

    // Fixed-camera config (0 ⇒ not configured; derive from first frame).
    int cam_w_{0}, cam_h_{0};

    mutable std::vector<float> scr_scores_;
    mutable int scr_off_per_thread_{0};
    int scr_threads_{1};

    // Per-thread scratch for scoreLevel's rotated-point buffers, reused across
    // every scoreLevel() call instead of heap-allocating on each one. Sized to
    // the largest ModelLevel::n in the pyramid (base level), grow-only, same
    // pattern as scr_scores_ above.
    mutable std::vector<int>   scr_ix_, scr_iy_;
    mutable std::vector<float> scr_rvx_, scr_rvy_;
    mutable int scr_rot_per_thread_{0};

    // Per-thread scratch for the sub-pixel stage's rotated (float, not
    // truncated-to-int) point positions -- same sizing/reuse pattern as
    // scr_ix_/scr_iy_ above, just float precision since bilinear sampling
    // needs the sub-pixel position, not a nearest-neighbour grid index.
    mutable std::vector<float> scr_rpx_, scr_rpy_;

    // Cached rotation tables for the COARSE-SCAN stage only (top pyramid
    // level, origin always 0,0). buildRotation() there depends only on
    // model geometry + midScale, never on the search image, so the same
    // rotated point set is valid across every frame until the model or
    // midScale changes -- unlike the per-level descent stage, whose origin
    // is the candidate position and so differs every call. Flattened
    // [coarse_angles_.size()][pyramid_.back().n], rebuilt lazily in
    // processImage() (and invalidated explicitly by precomputeAngles() /
    // buildModelPyramid()) whenever midScale, the angle table, or the
    // model no longer match what's cached.
    mutable std::vector<int>   cachedTopIX_, cachedTopIY_;
    mutable std::vector<float> cachedTopRVX_, cachedTopRVY_;
    mutable float cachedTopMidScale_{-1.f};
    mutable int   cachedTopN_{-1};
    mutable int   cachedTopAngleCount_{-1};

    // Per-frame search pyramid + gradient scratch, reused across processImage()
    // calls instead of heap-allocating fresh cv::Mat buffers every frame --
    // cv::Mat::create() (called internally by cvtColor/pyrDown/Sobel) is a
    // no-op when the requested size/type already matches what's currently
    // allocated, so same-sized frames back-to-back (folder navigation, ROI
    // re-runs) skip the realloc entirely. scr_gradReady_ replaces the old
    // "fxPyr[l].empty()" lazy-fill check, since these Mats now stay allocated
    // (non-empty) across frames. Assumes processImage isn't called
    // concurrently on the same engine instance, same as scr_scores_ etc. above.
    cv::Mat              scr_gray_;
    std::vector<cv::Mat> scr_imgPyr_, scr_fxPyr_, scr_fyPyr_;
    std::vector<char>    scr_gradReady_;
    // Gradient magnitude at the base level (level 0), cached alongside
    // fxPyr[0]/fyPyr[0] during ensureGrad(0) so the subpix stage can build
    // the edge-mask gate for analyzeQuality without a second full-res Sobel.
    cv::Mat              scr_baseMag_;

#ifdef USE_CUDA
    mutable cv::Ptr<cv::cuda::Filter> cuda_sobel_x_, cuda_sobel_y_;
    mutable bool cuda_ready_{false};
#endif
};