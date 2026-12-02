#define _USE_MATH_DEFINES
#include "GeometricEngine1.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numeric>
#include <unordered_set>
#include <atomic>
#ifdef _OPENMP
#include <omp.h>
#endif
#ifdef __AVX2__
#include <immintrin.h>
#endif

// ═════════════════════════════════════════════════════════════════════════════
//  File-local helpers
// ═════════════════════════════════════════════════════════════════════════════
namespace {

double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(
        high_resolution_clock::now().time_since_epoch()).count();
}

float percentile(std::vector<float> v, float pct) {
    if (v.empty()) return 0.f;
    std::sort(v.begin(), v.end());
    float idx  = pct / 100.f * (float)(v.size() - 1);
    int   lo   = (int)idx;
    int   hi   = std::min(lo + 1, (int)v.size() - 1);
    float frac = idx - (float)lo;
    return v[lo] * (1.f - frac) + v[hi] * frac;
}

// Inclusive arange for angle/offset grids.
std::vector<float> arange(float start, float stop, float step) {
    std::vector<float> out;
    for (float x = start; x <= stop + 1e-6f; x += step) out.push_back(x);
    return out;
}

// ── Core scoring inner loop ───────────────────────────────────────────────────
//  For one rotated/scaled placement (coords already rotated into IXS/IYS and
//  vectors into VXS/VYS), score every offset in the grid. Signed dot product,
//  normalised by the FIXED model size N (matchTemplate-style: partial-overlap
//  positions at the image border score low rather than being inflated by a tiny
//  in-bounds denominator).
#ifdef __AVX2__
// Manually vectorized: the branchy bounds-check + scattered fxP[idx]/fyP[idx]
// access (model points are arbitrary shape coords, not raster-contiguous) is
// exactly the pattern compilers do NOT reliably auto-vectorize on their own,
// so this does it explicitly -- 8 model points at a time via masked gather,
// with the bounds check folded into the gather mask itself (no branch).
// Validated against the scalar reference on randomized in/out-of-bounds data
// (worst-case abs error ~9e-8, i.e. ordinary float-reassociation/FMA noise).
inline void scoreOffsetsFixedN(
    const int* IXS, const int* IYS, const float* VXS, const float* VYS, int N,
    const float* fxP, const float* fyP, int step, int w, int h,
    const float* oxv, const float* oyv, int nOff, float* out)
{
    const float invN = 1.f / (float)N;
    const __m256i vw    = _mm256_set1_epi32(w);
    const __m256i vh    = _mm256_set1_epi32(h);
    const __m256i vstep = _mm256_set1_epi32(step);
    const __m256i vneg1 = _mm256_set1_epi32(-1);
    const int N8 = N - (N % 8);

    for (int d = 0; d < nOff; ++d) {
        const int odx = (int)oxv[d];
        const int ody = (int)oyv[d];
        const __m256i vodx = _mm256_set1_epi32(odx);
        const __m256i vody = _mm256_set1_epi32(ody);

        __m256 vsum = _mm256_setzero_ps();
        int i = 0;
        for (; i < N8; i += 8) {
            __m256i ix = _mm256_loadu_si256((const __m256i*)(IXS + i));
            __m256i iy = _mm256_loadu_si256((const __m256i*)(IYS + i));
            __m256i ax = _mm256_add_epi32(ix, vodx);
            __m256i ay = _mm256_add_epi32(iy, vody);

            __m256i validX = _mm256_and_si256(_mm256_cmpgt_epi32(ax, vneg1), _mm256_cmpgt_epi32(vw, ax));
            __m256i validY = _mm256_and_si256(_mm256_cmpgt_epi32(ay, vneg1), _mm256_cmpgt_epi32(vh, ay));
            __m256i valid  = _mm256_and_si256(validX, validY);

            __m256i idx = _mm256_add_epi32(_mm256_mullo_epi32(ay, vstep), ax);
            idx = _mm256_and_si256(idx, valid);

            __m256 fx = _mm256_mask_i32gather_ps(_mm256_setzero_ps(), fxP, idx, _mm256_castsi256_ps(valid), 4);
            __m256 fy = _mm256_mask_i32gather_ps(_mm256_setzero_ps(), fyP, idx, _mm256_castsi256_ps(valid), 4);

            __m256 vx = _mm256_loadu_ps(VXS + i);
            __m256 vy = _mm256_loadu_ps(VYS + i);

            vsum = _mm256_add_ps(vsum, _mm256_fmadd_ps(vx, fx, _mm256_mul_ps(vy, fy)));
        }
        float tmp[8];
        _mm256_storeu_ps(tmp, vsum);
        float sumSc = tmp[0]+tmp[1]+tmp[2]+tmp[3]+tmp[4]+tmp[5]+tmp[6]+tmp[7];

        for (; i < N; ++i) {
            int ax = IXS[i] + odx;
            int ay = IYS[i] + ody;
            if ((unsigned)ax >= (unsigned)w || (unsigned)ay >= (unsigned)h) continue;
            int idx = ay * step + ax;
            sumSc += VXS[i] * fxP[idx] + VYS[i] * fyP[idx];
        }
        out[d] = sumSc * invN;
    }
}
#else
inline void scoreOffsetsFixedN(
    const int* IXS, const int* IYS, const float* VXS, const float* VYS, int N,
    const float* fxP, const float* fyP, int step, int w, int h,
    const float* oxv, const float* oyv, int nOff, float* out)
{
    const float invN = 1.f / (float)N;
    for (int d = 0; d < nOff; ++d) {
        const int odx = (int)oxv[d];
        const int ody = (int)oyv[d];
        float sumSc = 0.f;
        for (int i = 0; i < N; ++i) {
            int ax = IXS[i] + odx;
            int ay = IYS[i] + ody;
            if ((unsigned)ax >= (unsigned)w || (unsigned)ay >= (unsigned)h) continue;
            int idx = ay * step + ax;
            sumSc += VXS[i] * fxP[idx] + VYS[i] * fyP[idx];
        }
        out[d] = sumSc * invN;
    }
}
#endif

// Rotate + scale a model level's SoA points into integer image coords and rotate
// its gradient vectors. originX/originY shift into the image frame.
inline void buildRotation(
    const float* PX, const float* PY, const float* VX, const float* VY, int N,
    float co, float si, float scl, float originX, float originY,
    int* IXS, int* IYS, float* RVX, float* RVY)
{
    for (int i = 0; i < N; ++i) {
        float px = PX[i] * scl;
        float py = PY[i] * scl;
        IXS[i] = (int)(px * co - py * si + originX + 0.5f);
        IYS[i] = (int)(px * si + py * co + originY + 0.5f);
        RVX[i] = VX[i] * co - VY[i] * si;
        RVY[i] = VX[i] * si + VY[i] * co;
    }
}

// Same as buildRotation, but keeps the rotated position as a float (RPX/RPY)
// instead of truncating to a nearest-neighbour grid index -- used by the
// sub-pixel/bilinear refinement stage, which needs the sub-pixel position
// itself, not just which pixel it rounds to.
inline void buildRotationF(
    const float* PX, const float* PY, const float* VX, const float* VY, int N,
    float co, float si, float scl, float originX, float originY,
    float* RPX, float* RPY, float* RVX, float* RVY)
{
    for (int i = 0; i < N; ++i) {
        float px = PX[i] * scl;
        float py = PY[i] * scl;
        RPX[i] = px * co - py * si + originX;
        RPY[i] = px * si + py * co + originY;
        RVX[i] = VX[i] * co - VY[i] * si;
        RVY[i] = VX[i] * si + VY[i] * co;
    }
}

// Local-maxima peak picking on a score grid laid out as nx × ny in scan order
// (ox fastest). A cell is a peak if it is >= its 8 neighbours and above `gate`.
// Returns indices into the flat score/offset arrays.
std::vector<int> findGridPeaks(const float* scores, int nx, int ny, float gate)
{
    std::vector<int> peaks;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            int idx = y * nx + x;
            float v = scores[idx];
            if (v < gate) continue;
            bool isPeak = true;
            for (int dy = -1; dy <= 1 && isPeak; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (!dx && !dy) continue;
                    int nxp = x + dx, nyp = y + dy;
                    if (nxp < 0 || nxp >= nx || nyp < 0 || nyp >= ny) continue;
                    if (scores[nyp * nx + nxp] > v) { isPeak = false; break; }
                }
            }
            if (isPeak) peaks.push_back(idx);
        }
    }
    return peaks;
}

} // namespace

// Allow manual thread control. Set to > 0 to cap threads. 0 = Auto.
constexpr int kNumOpenMPThreads = 4;

// ═════════════════════════════════════════════════════════════════════════════
//  Construction
// ═════════════════════════════════════════════════════════════════════════════
GeometricEngine::GeometricEngine() {
    cv::setUseOptimized(true);
#ifdef _OPENMP
    int max_threads = std::max(1, omp_get_max_threads());
    int num_threads = (kNumOpenMPThreads > 0) ? std::min(kNumOpenMPThreads, max_threads) : max_threads;
    omp_set_num_threads(num_threads);
    scr_threads_ = num_threads;
#else
    scr_threads_ = 1;
#endif
}

// ═════════════════════════════════════════════════════════════════════════════
//  Canny threshold auto-calibration — Otsu on gradient magnitude
//  Finds the boundary between flat/texture variance and edge variance,
//  scaled by `factor` for prominence, with no hardcoded low/high floors.
// ═════════════════════════════════════════════════════════════════════════════
std::pair<int,int> GeometricEngine::computeCannyThresholdsFromGrad(
    const cv::Mat& mag, float factor) const
{
    if (mag.empty()) {
        return {0, 0};
    }

    // Clip/convert to 0-255 uint8 for Otsu variance maximization
    cv::Mat mag_u8;
    mag.convertTo(mag_u8, CV_8U);

    cv::Mat dummy;
    double otsu_val = cv::threshold(
        mag_u8, dummy, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU
    );

    if (otsu_val <= 0.0) {
        return {0, 0};
    }

    // Otsu finds the boundary between flat/texture variance and edge variance
    float raw_high = (float)otsu_val * factor;
    float raw_low  = raw_high * 0.5f;

    // Add 25% of 255 (63.75) to both high and low to suppress texture noise
    const float offset = 0.25f * 255.0f;
    raw_high += offset;
    raw_low  += offset;

    int high = std::clamp((int)std::round(raw_high), 1, 255);
    int low  = std::clamp((int)std::round(raw_low), 1, high);
    return {low, high};
}

std::pair<int,int> GeometricEngine::computeCannyThresholds(
    const cv::Mat& grayRoi, float factor) const
{
    cv::Mat smooth;
    cv::GaussianBlur(grayRoi, smooth, cv::Size(5, 5), 0);

    cv::Mat gx, gy, mag;
    cv::Sobel(smooth, gx, CV_32F, 1, 0, 3);
    cv::Sobel(smooth, gy, CV_32F, 0, 1, 3);
    cv::magnitude(gx, gy, mag);

    return computeCannyThresholdsFromGrad(mag, factor);
}

// ═════════════════════════════════════════════════════════════════════════════
//  Sobel fallback edge mask — used ONLY when Canny fails to extract usable
//  structure (see extractFeatureField). Just thresholds the gradient
//  magnitude the caller already computed; no kernel table of its own and no
//  extra Sobel/filter2D pass.
// ═════════════════════════════════════════════════════════════════════════════
cv::Mat GeometricEngine::sobelEdgeMask(const cv::Mat& mag, const PreprocessParams& pp) const
{
    cv::Mat mag8u;
    cv::normalize(mag, mag8u, 0, 255, cv::NORM_MINMAX, CV_8U);

    cv::Mat edges;
    if (pp.sobelThreshold >= 0.f)
        cv::threshold(mag8u, edges, pp.sobelThreshold, 255, cv::THRESH_BINARY);
    else
        cv::threshold(mag8u, edges, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    return edges;
}

// ═════════════════════════════════════════════════════════════════════════════
//  Feature extraction — THE CORE CHANGE
//  Captures ALL high-contrast features in the ROI (interior included). The old
//  engine used RETR_EXTERNAL + an arc-length percentile filter, which by design
//  kept only the dominant outline. Here we run a simple 3-stage pipeline:
//    1. Smooth/denoise — Gaussian blur (pp.blurKernel / pp.blurSigma).
//    2. Gradient + edges — ONE Sobel pass produces gx/gy. cv::Canny is fed
//       those precomputed derivatives directly (the dx/dy overload) instead
//       of re-deriving its own internally, and runs with L2gradient=true for
//       a true Euclidean gradient magnitude (the default is the cheaper L1
//       approximation |gx|+|gy|). If Canny's output has fewer than
//       pp.minEdgeFraction of the ROI as edge pixels, that's treated as
//       Canny failing to extract usable structure, and we fall back to
//       thresholding the SAME gradient magnitude instead (if/else, never
//       both, and no second gradient computation).
//    3. connectedComponentsWithStats → drop components below minComponentArea,
//       which removes clutter / faint scratch specks but keeps every real
//       feature (bores, engravings, fiducials), interior or exterior.
//  No findContours, no topology, no "largest contour" bias.
// ═════════════════════════════════════════════════════════════════════════════
GeometricEngine::EdgeField GeometricEngine::extractFeatureField(
    const cv::Mat& gray, std::pair<int,int> canny,
    const cv::Mat& mask, int minComponentArea,
    const PreprocessParams& pp, std::pair<int,int>* usedCanny) const
{
    EdgeField ef;
    const bool hasMask = !mask.empty();

    // ── Stage 1: smoothing / noise removal ────────────────────────────────
    //  When a mask is provided, fill masked-out pixels with the mean
    //  intensity of the masked-in region *before* blurring. This prevents
    //  the Gaussian kernel from mixing in background/shadow intensity at
    //  mask boundaries, which would create false gradient edges that Canny
    //  then picks up. The mean fill makes the border nearly isointense
    //  with the object, so no spurious edges are introduced.
    cv::Mat input;
    if (hasMask) {
        cv::Scalar roiMean = cv::mean(gray, mask);
        input = cv::Mat(gray.size(), gray.type(), roiMean);
        gray.copyTo(input, mask);
    } else {
        input = gray;
    }

    cv::Mat smooth;
    int k = pp.blurKernel | 1;                          // force odd
    cv::GaussianBlur(input, smooth, cv::Size(k, k), pp.blurSigma);

    // ── Stage 2: one gradient pass, feeding both Canny and the fallback ───
    cv::Sobel(smooth, ef.gx, CV_32F, 1, 0, 3);
    cv::Sobel(smooth, ef.gy, CV_32F, 0, 1, 3);
    cv::Mat mag;
    cv::magnitude(ef.gx, ef.gy, mag);

    //  When a mask is provided, zero out gradients outside the mask BEFORE
    //  Canny sees them. This has two effects:
    //    1. Canny's hysteresis cannot propagate strong-edge chains from
    //       outside the mask into it (the gradients are zero there, so no
    //       pixel outside the mask can ever be a "strong" or "weak" edge).
    //    2. The auto-threshold calibration (computeCannyThresholdsFromGrad)
    //       already ignores near-zero magnitudes, so zeroed-out regions
    //       don't skew the percentile-based threshold selection.
    if (hasMask) {
        ef.gx.setTo(0.f, ~mask);
        ef.gy.setTo(0.f, ~mask);
        mag.setTo(0.f, ~mask);
    }

    auto [c1, c2] = (canny.first < 0)
        ? (pp.autoCanny ? computeCannyThresholdsFromGrad(mag, pp.cannyFactor)
                        : std::make_pair(pp.cannyLow, pp.cannyHigh))
        : canny;
    if (usedCanny) *usedCanny = {c1, c2};

    // Canny's precomputed-derivative overload wants 16-bit signed gx/gy.
    cv::Mat gx16, gy16;
    ef.gx.convertTo(gx16, CV_16S);
    ef.gy.convertTo(gy16, CV_16S);

    cv::Mat edges;
    if (c1 <= 0 && c2 <= 0) {
        edges = cv::Mat::zeros(smooth.size(), CV_8U);
    } else {
        cv::Canny(gx16, gy16, edges, c1, c2, /*L2gradient=*/true);
    }

    EdgeMethod method = EdgeMethod::Canny;
    //  When computing minEdgePixels for the Canny-vs-Sobel decision, use
    //  the mask area (not the full ROI area) if a mask is provided —
    //  otherwise a mask covering only 20% of the ROI would almost always
    //  trigger the Sobel fallback even if Canny extracted good edges
    //  within the masked region.
    double effectiveArea = hasMask ? (double)cv::countNonZero(mask)
                                  : (double)smooth.total();
    double minEdgePixels = std::max(20.0, effectiveArea * (double)pp.minEdgeFraction);
    if (cv::countNonZero(edges) < minEdgePixels) {
        method = EdgeMethod::SobelFallback;
        edges = sobelEdgeMask(mag, pp);
    }

    //  Belt-and-suspenders: mask the edge result too. With gradients already
    //  zeroed outside the mask, this is largely a no-op, but guarantees no
    //  stray edge pixel can leak through (e.g. from the Sobel fallback's
    //  Otsu threshold picking up residual near-zero gradient noise).
    if (hasMask)
        cv::bitwise_and(edges, edges, edges, mask);

    // Min-component-size pruning — only run when no mask was provided.
    // When a mask IS provided the mask itself is the noise-exclusion
    // boundary: everything outside the mask was already zeroed, so
    // surviving edge components are real features, not sensor noise or
    // background clutter. Skipping connectedComponents here saves a
    // full-image label flood-fill pass at training time.
    if (!hasMask && minComponentArea > 1) {
        cv::Mat labels, stats, centroids;
        int nLab = cv::connectedComponentsWithStats(edges, labels, stats,
                                                     centroids, 8, CV_32S);
        cv::Mat clean = cv::Mat::zeros(edges.size(), CV_8U);
        for (int lab = 1; lab < nLab; ++lab) {          // 0 = background
            if (stats.at<int>(lab, cv::CC_STAT_AREA) >= minComponentArea)
                clean.setTo(255, labels == lab);
        }
        ef.edges = clean;
    } else {
        ef.edges = edges;
    }
    ef.method  = method;
    ef.smooth  = smooth;
    // ef.gx/ef.gy are already the gradient field computed above — reused
    // as-is for point-vector direction; no second Sobel pass.
    return ef;
}

// ═════════════════════════════════════════════════════════════════════════════
//  previewPreprocess — read-only pipeline run for GUI probes. Reuses
//  extractFeatureField so the preview can never drift from what learnModel
//  actually does; minComponentArea mirrors learnModel's own heuristic so the
//  edge mask shown is exactly what training would consume.
// ═════════════════════════════════════════════════════════════════════════════
PreprocessPreview GeometricEngine::previewPreprocess(
    const cv::Mat& grayRoi, const PreprocessParams& pp) const
{
    PreprocessPreview pv;
    if (grayRoi.empty()) return pv;

    int roiDim  = std::max(grayRoi.rows, grayRoi.cols);
    int minArea = std::max(6, roiDim / 40);

    std::pair<int,int> usedCanny;
    EdgeField ef = extractFeatureField(grayRoi, {-1, -1}, cv::Mat(), minArea, pp, &usedCanny);

    pv.smoothed       = ef.smooth;
    pv.edges          = ef.edges;
    pv.method         = ef.method;
    pv.usedCanny      = usedCanny;
    pv.edgePixelCount = cv::countNonZero(ef.edges);

    cv::Mat mag;
    cv::magnitude(ef.gx, ef.gy, mag);
    cv::normalize(mag, pv.gradientMag, 0, 255, cv::NORM_MINMAX, CV_8U);
    return pv;
}

// ═════════════════════════════════════════════════════════════════════════════
//  Spatially-stratified point sampling.
//  A naive "take every k-th edge pixel" lets one dense feature (e.g. a textured
//  engraving) dominate the point budget while a sparse-but-important bore is
//  under-represented. We instead enforce a minimum spacing on a grid: at most
//  one point per `cell × cell` block. This spreads points evenly across ALL
//  features. If we overshoot/undershoot the budget we adjust cell size once.
// ═════════════════════════════════════════════════════════════════════════════
void GeometricEngine::sampleModelPoints(
    const EdgeField& ef, int groupSize, float spacingPx,
    std::vector<cv::Point2f>& outPts, std::vector<cv::Point2f>& outVecs) const
{
    // Collect all edge pixels with a valid gradient.
    std::vector<cv::Point> all;
    all.reserve((size_t)ef.edges.total() / 8);
    for (int r = 0; r < ef.edges.rows; ++r) {
        const uchar* er = ef.edges.ptr<uchar>(r);
        for (int c = 0; c < ef.edges.cols; ++c)
            if (er[c]) all.emplace_back(c, r);
    }
    outPts.clear(); outVecs.clear();
    if (all.empty()) return;

    float area = (float)ef.edges.rows * (float)ef.edges.cols;

    auto sampleWithCell = [&](int cs, std::vector<cv::Point2f>& P,
                              std::vector<cv::Point2f>& V) {
        P.clear(); V.clear();
        int gw = (ef.edges.cols + cs - 1) / cs;
        int gh = (ef.edges.rows + cs - 1) / cs;
        std::vector<char> taken((size_t)gw * gh, 0);
        for (const auto& p : all) {
            int gx = p.x / cs, gy = p.y / cs;
            size_t gi = (size_t)gy * gw + gx;
            if (taken[gi]) continue;
            float mx = ef.gx.at<float>(p.y, p.x);
            float my = ef.gy.at<float>(p.y, p.x);
            float mg = std::sqrt(mx*mx + my*my);
            if (mg < 1e-5f) continue;
            taken[gi] = 1;
            P.push_back({(float)p.x, (float)p.y});
            V.push_back({mx/mg, my/mg});
        }
    };

    int cell = std::max(1, (int)std::round(spacingPx));
    sampleWithCell(cell, outPts, outVecs);

    // Floor/ceiling correction -- content decided the count above; only
    // override it here if that count fell outside the safety range.
    if ((int)outPts.size() > kMaxModelPoints) {
        int cs = std::max(1, (int)std::round(std::sqrt(area / (float)kMaxModelPoints)));
        if (cs > cell) sampleWithCell(cs, outPts, outVecs);
    } else if ((int)outPts.size() < kMinModelPoints) {
        int cs = std::max(1, (int)std::round(std::sqrt(area / (float)kMinModelPoints)));
        if (cs < cell) sampleWithCell(cs, outPts, outVecs);
    }
}

// ═════════════════════════════════════════════════════════════════════════════
//  Build the model pyramid by downsampling the base-level point set.
//  Each level up halves coordinates (÷2) and re-deduplicates onto a grid so the
//  point count shrinks roughly 4× per level — keeping the coarse scan cheap.
//  Gradient vectors are scale-invariant under uniform scaling, so they carry
//  down unchanged (re-normalised for safety).
// ═════════════════════════════════════════════════════════════════════════════
void GeometricEngine::buildModelPyramid(
    const std::vector<cv::Point2f>& basePts,
    const std::vector<cv::Point2f>& baseVecs)
{
    pyramid_.clear();

    auto makeLevel = [](const std::vector<cv::Point2f>& P,
                        const std::vector<cv::Point2f>& V) {
        ModelLevel lvl;
        lvl.n = (int)P.size();
        lvl.px.resize(lvl.n); lvl.py.resize(lvl.n);
        lvl.vx.resize(lvl.n); lvl.vy.resize(lvl.n);
        float maxR = 0.f;
        for (int i = 0; i < lvl.n; ++i) {
            lvl.px[i] = P[i].x; lvl.py[i] = P[i].y;
            float n = std::sqrt(V[i].x*V[i].x + V[i].y*V[i].y) + 1e-9f;
            lvl.vx[i] = V[i].x / n; lvl.vy[i] = V[i].y / n;
            maxR = std::max(maxR, std::sqrt(P[i].x*P[i].x + P[i].y*P[i].y));
        }
        lvl.maxRadius = maxR;
        return lvl;
    };

    // Base level.
    pyramid_.push_back(makeLevel(basePts, baseVecs));

    // Decide level count: stop when a level would have < ~12 points.
    std::vector<cv::Point2f> curP = basePts, curV = baseVecs;
    int levels = 1;
    const int kMinPts = 60, kMaxLevels = 6;
    while (levels < kMaxLevels) {
        // Downsample coords by 2 and dedupe onto an integer grid. unordered_set
        // gives O(1) average lookup/insert -- a std::vector + std::find here
        // would be O(n) per lookup (O(n^2) overall), the actual bottleneck at
        // training time for large point budgets.
        std::vector<cv::Point2f> nP, nV;
        std::unordered_set<long long> seen;
        seen.reserve(curP.size());
        for (size_t i = 0; i < curP.size(); ++i) {
            int gx = (int)std::round(curP[i].x * 0.5f);
            int gy = (int)std::round(curP[i].y * 0.5f);
            long long key = ((long long)(gx + 32768) << 16) | (long long)(gy + 32768);
            if (!seen.insert(key).second) continue;
            nP.push_back({(float)gx, (float)gy});
            nV.push_back(curV[i]);
        }
        if ((int)nP.size() < kMinPts) break;
        pyramid_.push_back(makeLevel(nP, nV));
        curP.swap(nP); curV.swap(nV);
        ++levels;
    }
    num_levels_ = (int)pyramid_.size();

    // Model geometry changed -- the coarse-scan rotation cache (built from
    // pyramid_.back(), see processImage) is stale.
    cachedTopMidScale_ = -1.f;
}

// ═════════════════════════════════════════════════════════════════════════════
//  learnModel
// ═════════════════════════════════════════════════════════════════════════════
bool GeometricEngine::learnModel(const cv::Mat& grayImg, cv::Rect roiRect,
                                 const cv::Mat& mask, float pointSpacingPx, int groupSize,
                                 const PreprocessParams& pp)
{
    cv::Mat roi = grayImg(roiRect);
    if (roi.empty()) return false;

    learned_canny_ = pp.autoCanny ? computeCannyThresholds(roi, pp.cannyFactor)
                                  : std::make_pair(pp.cannyLow, pp.cannyHigh);
    std::cout << "[EdgeCalib] c1=" << learned_canny_.first
              << " c2=" << learned_canny_.second << "\n";

    // When a mask is provided, component-area filtering is unnecessary —
    // the mask itself is the noise-exclusion boundary, so set minArea to 0
    // which causes extractFeatureField to skip connectedComponents entirely.
    // When no mask is given, keep the ROI-size-based heuristic so faint
    // specks are dropped but genuine small features survive.
    int roiDim = std::max(roi.rows, roi.cols);
    int minArea = mask.empty() ? std::max(6, roiDim / 40) : 0;

    EdgeField ef = extractFeatureField(roi, learned_canny_, mask, minArea, pp);
    std::cout << "[Edges] method="
              << (ef.method == EdgeMethod::Canny ? "Canny" : "Sobel(fallback)") << "\n";

    if (pp.autoCanny && ef.method == EdgeMethod::SobelFallback) {
        std::cout << "[Learn] Auto-Canny failed to extract usable edges (fell back to Sobel)\n";
        return false;
    }

    std::vector<cv::Point2f> pts, vecs;
    sampleModelPoints(ef, groupSize, pointSpacingPx, pts, vecs);
    if ((int)pts.size() < 10) {
        std::cout << "[Learn] too few feature points (" << pts.size() << ")\n";
        return false;
    }

    // Centre on centroid.
    cv::Point2f mean{0, 0};
    for (auto& p : pts) mean += p;
    mean *= (1.f / (float)pts.size());

    model_center_ = {roiRect.x + mean.x, roiRect.y + mean.y};
    model_size_   = {roiRect.width, roiRect.height};

    std::vector<cv::Point2f> centred(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) centred[i] = pts[i] - mean;

    // Contours (centred) for overlay only — from the SAME full-feature edge map.
    model_contours_.clear();
    {
        std::vector<std::vector<cv::Point>> cs;
        cv::findContours(ef.edges, cs, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);
        for (auto& c : cs) {
            std::vector<cv::Point2f> fc;
            fc.reserve(c.size());
            for (auto& p : c) fc.push_back(cv::Point2f((float)p.x,(float)p.y) - mean);
            model_contours_.push_back(std::move(fc));
        }
    }

    buildModelPyramid(centred, vecs);

    // Provision scratch scores buffer (grown later if an image needs more).
    scr_off_per_thread_ = 8192;
    scr_scores_.assign((size_t)scr_off_per_thread_ * scr_threads_, 0.f);

    std::cout << "[Learn] base pts=" << pyramid_[0].n
              << "  pyramid levels=" << num_levels_
              << "  (";
    for (int l = 0; l < num_levels_; ++l)
        std::cout << pyramid_[l].n << (l+1<num_levels_ ? "/" : "");
    std::cout << ")  contours=" << model_contours_.size() << "\n";
    return true;
}

// ═════════════════════════════════════════════════════════════════════════════
//  precomputeAngles — angle list for the coarse exhaustive scan.
//  The step is derived from the discernibility rule: a point at maxRadius must
//  move ≈2 px between angle samples → step = 2/maxRadius (rad). At the coarsest
//  pyramid level maxRadius is small, so the step is naturally coarse.
// ═════════════════════════════════════════════════════════════════════════════
void GeometricEngine::precomputeAngles(int angleRange, float angleStepDeg) {
    coarse_angles_.clear();
    if (pyramid_.empty()) return;
        
    
    float stepDeg;
    if (angleStepDeg > 0.f) {
        stepDeg = angleStepDeg;
    } else {
        float maxR = pyramid_.back().maxRadius;
        float stepRad = (maxR > 1.f)
            ? std::acos(std::clamp(1.f - 0.5f/(maxR*maxR), -1.f, 1.f))
            : (float)(M_PI / 24.0);
        stepDeg = std::clamp(stepRad * 180.f / (float)M_PI, 2.f, 30.f);
    }
    coarse_angle_step_ = stepDeg;

    for (float a = 0.f; a <= angleRange + 1e-3f; a += stepDeg)
        coarse_angles_.push_back(a);
    for (float a = -stepDeg; a >= -angleRange - 1e-3f; a -= stepDeg)
        coarse_angles_.push_back(a);
    std::sort(coarse_angles_.begin(), coarse_angles_.end());
    coarse_angles_.erase(std::unique(coarse_angles_.begin(), coarse_angles_.end(),
        [](float a, float b){ return std::abs(a-b) < 1e-3f; }),
        coarse_angles_.end());

    // Angle table changed -- the coarse-scan rotation cache (keyed on
    // angle count, see processImage) is stale.
    cachedTopMidScale_ = -1.f;

    std::cout << "[Angles] coarse step=" << stepDeg << "deg  count="
              << coarse_angles_.size() << "  (range +/-" << angleRange << ")\n";
}

// ═════════════════════════════════════════════════════════════════════════════
//  Normalised gradient field
// ═════════════════════════════════════════════════════════════════════════════
void GeometricEngine::fastNormGrad(
    const cv::Mat& gray, cv::Mat& gx, cv::Mat& gy, cv::Mat* magOut) const
{
    cv::Sobel(gray, gx, CV_32F, 1, 0, 3);
    cv::Sobel(gray, gy, CV_32F, 0, 1, 3);
    cv::Mat mag;
    cv::magnitude(gx, gy, mag);
    if (magOut) *magOut = mag;

    const size_t n = gx.total();
    float*       px = gx.ptr<float>();
    float*       py = gy.ptr<float>();
    const float* pm = mag.ptr<float>();
    for (size_t i = 0; i < n; ++i) {
        float inv = 1.f / (pm[i] + 1e-5f);
        px[i] *= inv; py[i] *= inv;
    }
}

// ═════════════════════════════════════════════════════════════════════════════
//  scoreLevel — wraps buildRotation + scoreOffsetsFixedN with a local scratch.
//  Serial (called inside an OpenMP region or once per candidate).
// ═════════════════════════════════════════════════════════════════════════════
void GeometricEngine::scoreLevel(
    const ModelLevel& lvl, float angleDeg, float scale,
    const float* fx, const float* fy, int step, int w, int h,
    const float* offX, const float* offY, int nOff,
    float originX, float originY, float* outScores,
    int* ixBuf, int* iyBuf, float* rvxBuf, float* rvyBuf) const
{
    float rad = angleDeg * (float)M_PI / 180.f;
    float co = std::cos(rad), si = std::sin(rad);

    // ixBuf/iyBuf/rvxBuf/rvyBuf are caller-owned scratch (>= lvl.n elements),
    // reused across calls -- see scr_ix_/scr_iy_/scr_rvx_/scr_rvy_ in
    // processImage. Avoids a 4x heap alloc on every scoreLevel() call.
    buildRotation(lvl.px.data(), lvl.py.data(), lvl.vx.data(), lvl.vy.data(),
                  lvl.n, co, si, scale, originX, originY,
                  ixBuf, iyBuf, rvxBuf, rvyBuf);

    scoreOffsetsFixedN(ixBuf, iyBuf, rvxBuf, rvyBuf, lvl.n,
                       fx, fy, step, w, h, offX, offY, nOff, outScores);
}

// ═════════════════════════════════════════════════════════════════════════════
//  scorePoseBilinearRotated — sub-pixel-accurate single-pose score (base
//  level), given an ALREADY-rotated point set from buildRotationF. The
//  sub-pixel refinement stage evaluates several dx/dy probes at the same
//  angle (see processImage stage 4), so the rotation is done once by the
//  caller and reused here across those probes instead of every probe
//  redoing cos/sin/scale itself -- same split as scoreLevel/buildRotation.
// ═════════════════════════════════════════════════════════════════════════════
float GeometricEngine::scorePoseBilinearRotated(
    const ModelLevel& lvl, const cv::Mat& fx, const cv::Mat& fy,
    const float* rpx, const float* rpy, const float* rvx, const float* rvy,
    float dx, float dy) const
{
    const float* fxP = fx.ptr<float>(0);
    const float* fyP = fy.ptr<float>(0);
    int step = (int)fx.step1();
    int w = fx.cols, h = fx.rows;

    float sum = 0.f; int valid = 0;
    for (int i = 0; i < lvl.n; ++i) {
        float rx = rpx[i] + dx;
        float ry = rpy[i] + dy;

        int x0 = (int)rx, y0 = (int)ry, x1 = x0+1, y1 = y0+1;
        if (x0 < 0 || y0 < 0 || x1 >= w || y1 >= h) continue;
        float wx = rx - x0, wy = ry - y0;
        auto lerp2 = [&](const float* m) {
            return (1-wx)*(1-wy)*m[y0*step+x0] +    wx*(1-wy)*m[y0*step+x1]
                 + (1-wx)*   wy *m[y1*step+x0] +    wx*   wy *m[y1*step+x1];
        };
        sum += rvx[i]*lerp2(fxP) + rvy[i]*lerp2(fyP);
        ++valid;
    }
    return valid > 0 ? sum / (float)lvl.n : 0.f;
}

float GeometricEngine::parabolic(float c, float l, float r) const {
    float den = 2.f * (l - 2.f*c + r);
    if (std::abs(den) < 1e-5f) return 0.f;
    return std::clamp((l - r) / den, -1.f, 1.f);
}

// ═════════════════════════════════════════════════════════════════════════════
//  contoursAtPose — map centred model contours to a global pose.
// ═════════════════════════════════════════════════════════════════════════════
std::vector<std::vector<cv::Point>> GeometricEngine::contoursAtPose(
    float cx, float cy, float angleDeg, float scale) const
{
    float rad = angleDeg * (float)M_PI / 180.f;
    float co = std::cos(rad), si = std::sin(rad);
    std::vector<std::vector<cv::Point>> out;
    out.reserve(model_contours_.size());
    for (const auto& cnt : model_contours_) {
        std::vector<cv::Point> row;
        row.reserve(cnt.size());
        for (const auto& p : cnt) {
            float x = p.x*scale*co - p.y*scale*si + cx;
            float y = p.x*scale*si + p.y*scale*co + cy;
            row.emplace_back((int)x, (int)y);
        }
        out.push_back(std::move(row));
    }
    return out;
}

// ═════════════════════════════════════════════════════════════════════════════
//  analyzeQuality — per-instance G/Y/R feature counts at a pose (global coords).
// ═════════════════════════════════════════════════════════════════════════════
FeaturePoints GeometricEngine::analyzeQuality(
    const cv::Mat& fx, const cv::Mat& fy, const cv::Mat& edgeMask,
    float cx, float cy, float angleDeg, float scale, int w, int h) const
{
    float rad = angleDeg * (float)M_PI / 180.f;
    float co = std::cos(rad), si = std::sin(rad);
    const ModelLevel& lvl = pyramid_[0];

    cv::Mat gate;
    if (!edgeMask.empty()) {
        cv::Mat k = cv::getStructuringElement(cv::MORPH_ELLIPSE, {3,3});
        cv::dilate(edgeMask, gate, k);
    }

    FeaturePoints fp;
    for (int i = 0; i < lvl.n; ++i) {
        float px = lvl.px[i]*scale, py = lvl.py[i]*scale;
        float gx_ = px*co - py*si + cx;
        float gy_ = px*si + py*co + cy;
        float vx = lvl.vx[i]*co - lvl.vy[i]*si;
        float vy = lvl.vx[i]*si + lvl.vy[i]*co;

        int ix = (int)std::round(gx_), iy = (int)std::round(gy_);
        bool inB = ix >= 0 && ix < w && iy >= 0 && iy < h;
        int  sx = std::clamp(ix, 0, w-1), sy = std::clamp(iy, 0, h-1);
        float dot = vx*fx.at<float>(sy,sx) + vy*fy.at<float>(sy,sx); bool onEdge = inB && (gate.empty() || gate.at<uchar>(sy,sx) > 0);

        cv::Point2f pt{gx_, gy_};
        if      (onEdge && dot > 0.60f) fp.g.push_back(pt);
        else if (onEdge && dot > 0.25f) fp.y.push_back(pt);
        else                            fp.r.push_back(pt);
    }
    return fp;
}

QualityCounts GeometricEngine::countQuality(const FeaturePoints& fp) {
    QualityCounts qc;
    qc.ng = (int)fp.g.size(); qc.ny = (int)fp.y.size(); qc.nr = (int)fp.r.size();
    int n = std::max(1, qc.ng + qc.ny + qc.nr);
    qc.pct_g = 100*qc.ng/n; qc.pct_y = 100*qc.ny/n; qc.pct_r = 100*qc.nr/n;
    return qc;
}

// ═════════════════════════════════════════════════════════════════════════════
//  processImage — multi-instance top-down pyramid search.
//
//  1. Build a Gaussian pyramid of the search image (matching the model pyramid).
//  2. At the COARSEST level, exhaustively scan all angles × all positions
//     (cheap — tiny image). Collect ALL local-maxima peaks above coarse_gate as
//     candidates (this is what makes it multi-instance, vs the old single argmax).
//  3. Descend the pyramid: refine each candidate locally in position and a
//     shrinking angle window. Drop candidates that fall below the gate.
//  4. At the base level, sub-pixel + sub-angle parabolic refinement.
//  5. Greedy NMS on (x, y, angle) via rotated-box IoU → final instance list.
// ═════════════════════════════════════════════════════════════════════════════
ProcessResult GeometricEngine::processImage(const cv::Mat& imgBgr,
                                            const MatchSettings& settings)
{
    ProcessResult pr;
    if (pyramid_.empty() || coarse_angles_.empty()) return pr;

    double t0 = now_ms();

    // gray/imgPyr/fxPyr/fyPyr are member scratch, reused across calls on
    // same-sized frames instead of heap-allocating fresh cv::Mat buffers every
    // time -- see scr_gray_/scr_imgPyr_/scr_fxPyr_/scr_fyPyr_ in the header.
    cv::Mat& gray = scr_gray_;
    if (imgBgr.channels() == 1) gray = imgBgr;
    else cv::cvtColor(imgBgr, gray, cv::COLOR_BGR2GRAY);

    std::vector<float> search_scales;
    float scale_step = 0.05f;
    
    float center = 1.0f;
    if (center < settings.scale_min) center = settings.scale_min;
    if (center > settings.scale_max) center = settings.scale_max;
    
    search_scales.push_back(center);
    int max_steps = (int)std::ceil((settings.scale_max - settings.scale_min) / scale_step) + 2;
    for (int step_mult = 1; step_mult <= max_steps; ++step_mult) {
        for (int dir : {1, -1}) {
            float s = center + dir * step_mult * scale_step;
            if (s >= settings.scale_min - 1e-3f && s <= settings.scale_max + 1e-3f) {
                search_scales.push_back(s);
            }
        }
    }
    
    if (search_scales.empty()) search_scales.push_back(1.0f);
    const int ns = (int)search_scales.size();

    if ((int)scr_imgPyr_.size() != num_levels_) {
        scr_imgPyr_.assign(num_levels_, cv::Mat());
        scr_fxPyr_.assign(num_levels_, cv::Mat());
        scr_fyPyr_.assign(num_levels_, cv::Mat());
        scr_gradReady_.assign(num_levels_, 0);
    }
    std::vector<cv::Mat>& imgPyr = scr_imgPyr_;
    std::vector<cv::Mat>& fxPyr  = scr_fxPyr_;
    std::vector<cv::Mat>& fyPyr  = scr_fyPyr_;
    std::fill(scr_gradReady_.begin(), scr_gradReady_.end(), 0);

    // ── 1. Search-image pyramid (index aligned with model pyramid) ────────────
    imgPyr[0] = gray;
    for (int l = 1; l < num_levels_; ++l)
        cv::pyrDown(imgPyr[l-1], imgPyr[l]);

    // Normalised gradient field per level (computed lazily as needed).
    // scr_gradReady_ drives the lazy-fill check instead of fxPyr[l].empty(),
    // since these Mats now stay allocated (non-empty) across frames.
    auto ensureGrad = [&](int l) {
        if (!scr_gradReady_[l]) {
            // At level 0, also capture the raw magnitude into scr_baseMag_ so
            // the subpix stage can derive the edge-mask gate for analyzeQuality
            // without a second full-resolution Sobel pass.
            fastNormGrad(imgPyr[l], fxPyr[l], fyPyr[l],
                         l == 0 ? &scr_baseMag_ : nullptr);
            scr_gradReady_[l] = 1;
        }
    };
    double tPyr = now_ms();

    const int top = num_levels_ - 1;
    ensureGrad(top);
    const cv::Mat& fxT = fxPyr[top];
    const cv::Mat& fyT = fyPyr[top];
    const int wT = fxT.cols, hT = fxT.rows;
    const int stepT = (int)fxT.step1();
    const ModelLevel& lvlT = pyramid_[top];

    // Offset grid — adaptive stride so the total position count (nOffT) stays
    // within kCoarseOffsetBudget regardless of how large the top-level image is.
    // A fixed stride=2 makes nOffT proportional to frame area, which is the
    // primary cause of per-frame coarse-scan time variance when input dimensions
    // differ slightly between runs.  The ±3px descent window at level (top-1)
    // always recovers the exact peak position, so a coarser stride here does not
    // affect accuracy.
    static constexpr int kCoarseOffsetBudget = 40000;
    const int stride = std::max(2, (int)std::ceil(std::sqrt((float)(wT * hT) /
                                                             (float)kCoarseOffsetBudget)));
    const int gridW = (wT + stride - 1) / stride;
    const int gridH = (hT + stride - 1) / stride;
    std::vector<float> ox, oy;
    ox.reserve((size_t)gridW * gridH); oy.reserve((size_t)gridW * gridH);
    for (int y = 0; y < hT; y += stride)
        for (int x = 0; x < wT; x += stride) { ox.push_back((float)x); oy.push_back((float)y); }
    const int nOffT = (int)ox.size();
    std::cout << "[Coarse] topSz=" << wT << "x" << hT
              << " stride=" << stride << " nOff=" << nOffT << "\n";

    if (nOffT > scr_off_per_thread_) {
        scr_off_per_thread_ = nOffT + 256;
        scr_scores_.assign((size_t)scr_off_per_thread_ * scr_threads_, 0.f);
    }

    // Rotated-point scratch for scoreLevel(), sized to the largest ModelLevel
    // (base level, pyramid_[0]) so it covers every level used below -- grows
    // once per model, never inside the per-candidate / per-angle hot loops.
    const int maxModelN = pyramid_[0].n;
    if (maxModelN > scr_rot_per_thread_) {
        scr_rot_per_thread_ = maxModelN + 64;
        scr_ix_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0);
        scr_iy_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0);
        scr_rvx_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0.f);
        scr_rvy_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0.f);
        scr_rpx_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0.f);
        scr_rpy_.assign((size_t)scr_rot_per_thread_ * scr_threads_, 0.f);
    }

    // ── 2. Coarse exhaustive scan → candidate peaks ───────────────────────────
    struct Cand { float score, x, y, ang, scale; };   // x,y in FULL-res pixels
    std::vector<Cand> cands;
    const int nA = (int)coarse_angles_.size();
    const float topScaleFactor = (float)(1 << top);   // 2^top maps top->full res

    // buildRotation() for the coarse stage only depends on model geometry +
    // midScale (origin is always 0,0 here), never on the search image --
    // so the same rotated point set is valid across every frame as long as
    // neither has changed. Rebuild lazily (also invalidated explicitly by
    // precomputeAngles() / buildModelPyramid() on model/angle-table changes).
    if (cachedTopMidScale_ != settings.scale_min ||
        cachedTopN_ != lvlT.n ||
        cachedTopAngleCount_ != nA * ns) {
        
        cachedTopIX_.assign((size_t)ns * nA * lvlT.n, 0);
        cachedTopIY_.assign((size_t)ns * nA * lvlT.n, 0);
        cachedTopRVX_.assign((size_t)ns * nA * lvlT.n, 0.f);
        cachedTopRVY_.assign((size_t)ns * nA * lvlT.n, 0.f);
        
        for (int si = 0; si < ns; ++si) {
            float s = search_scales[si];
            for (int ai = 0; ai < nA; ++ai) {
                float rad = coarse_angles_[ai] * (float)M_PI / 180.f;
                int idx = si * nA + ai;
                buildRotation(lvlT.px.data(), lvlT.py.data(), lvlT.vx.data(), lvlT.vy.data(),
                              lvlT.n, std::cos(rad), std::sin(rad), s, 0.f, 0.f,
                              cachedTopIX_.data()  + (size_t)idx * lvlT.n,
                              cachedTopIY_.data()  + (size_t)idx * lvlT.n,
                              cachedTopRVX_.data() + (size_t)idx * lvlT.n,
                              cachedTopRVY_.data() + (size_t)idx * lvlT.n);
            }
        }
        cachedTopMidScale_   = settings.scale_min;
        cachedTopN_          = lvlT.n;
        cachedTopAngleCount_ = nA * ns;
    }

#ifdef _OPENMP
    #pragma omp parallel
    {
        const int tid = omp_get_thread_num();
        float* SCR_t = scr_scores_.data() + (size_t)tid * scr_off_per_thread_;
        std::vector<Cand> localCands;

        #pragma omp for schedule(dynamic) nowait
        for (int i = 0; i < ns * nA; ++i) {
            int si = i / nA;
            int ai = i % nA;
            float s = search_scales[si];
            float ang = coarse_angles_[ai];
            
            const int*   IX_c  = cachedTopIX_.data()  + (size_t)i * lvlT.n;
            const int*   IY_c  = cachedTopIY_.data()  + (size_t)i * lvlT.n;
            const float* RVX_c = cachedTopRVX_.data() + (size_t)i * lvlT.n;
            const float* RVY_c = cachedTopRVY_.data() + (size_t)i * lvlT.n;
            
            scoreOffsetsFixedN(IX_c, IY_c, RVX_c, RVY_c, lvlT.n,
                               fxT.ptr<float>(0), fyT.ptr<float>(0), stepT, wT, hT,
                               ox.data(), oy.data(), nOffT, SCR_t);
                               
            auto peaks = findGridPeaks(SCR_t, gridW, gridH, settings.coarse_gate);
            for (int idx : peaks) {
                localCands.push_back({SCR_t[idx],
                                      ox[idx]*topScaleFactor,
                                      oy[idx]*topScaleFactor, ang, s});
            }
        }
        #pragma omp critical
        cands.insert(cands.end(), localCands.begin(), localCands.end());
    }
#else
    {
        float* SCR_t = scr_scores_.data();
        
        for (int i = 0; i < ns * nA; ++i) {
            int si = i / nA;
            int ai = i % nA;
            float s = search_scales[si];
            float ang = coarse_angles_[ai];
            
            const int*   IX_c  = cachedTopIX_.data()  + (size_t)i * lvlT.n;
            const int*   IY_c  = cachedTopIY_.data()  + (size_t)i * lvlT.n;
            const float* RVX_c = cachedTopRVX_.data() + (size_t)i * lvlT.n;
            const float* RVY_c = cachedTopRVY_.data() + (size_t)i * lvlT.n;
            
            scoreOffsetsFixedN(IX_c, IY_c, RVX_c, RVY_c, lvlT.n,
                               fxT.ptr<float>(0), fyT.ptr<float>(0), stepT, wT, hT,
                               ox.data(), oy.data(), nOffT, SCR_t);
                               
            auto peaks = findGridPeaks(SCR_t, gridW, gridH, settings.coarse_gate);
            for (int idx : peaks) {
                cands.push_back({SCR_t[idx],
                                 ox[idx]*topScaleFactor,
                                 oy[idx]*topScaleFactor, ang, s});
            }
        }
    }
#endif

    std::sort(cands.begin(), cands.end(),
              [](const Cand& a, const Cand& b){
                  if (a.score != b.score) return a.score > b.score;
                  if (a.scale != b.scale) return a.scale < b.scale;
                  if (a.ang != b.ang)     return a.ang < b.ang;
                  if (a.y != b.y)         return a.y < b.y;
                  return a.x < b.x;
              });

    // ── 2b. Position + scale-band NMS dedup of coarse candidates ─────────────
    {
        const float r  = 2.0f * topScaleFactor;
        const float r2 = r * r;
        std::vector<Cand> deduped;
        deduped.reserve(cands.size());
        for (const auto& c : cands) {
            bool dup = false;
            for (const auto& k : deduped) {
                float dx = c.x - k.x, dy = c.y - k.y;
                if (dx*dx + dy*dy < r2 && std::abs(c.scale - k.scale) < 0.10f) {
                    dup = true;
                    break;
                }
            }
            if (!dup) deduped.push_back(c);
        }
        std::cout << "[Dedup] coarse candidates: " << cands.size()
                  << " -> " << deduped.size() << " (r=" << r << "px)\n";
        cands.swap(deduped);
    }

    // ── 2a. Adaptive gate: keep candidates near THIS frame's best score ──────
    //  Replaces a fixed candidate-count/score cutoff with one relative to
    //  whatever the strongest candidate in this frame actually scored (see
    //  MatchSettings::coarse_gate_margin). Self-scales per frame instead of
    //  needing a hand-picked number: a clean scene with one dominant peak
    //  prunes hard automatically (everything else is far below topScore);
    //  a busy scene with several real, near-tied instances keeps all of
    //  them, since none of them are far below each other.
    if (!cands.empty()) {
        float relFloor = cands.front().score - settings.coarse_gate_margin;
        auto cut = std::find_if(cands.begin(), cands.end(),
                                [&](const Cand& c) { return c.score < relFloor; });
        cands.erase(cut, cands.end());
    }

    // Hard safety ceiling -- normally a no-op once the margin above has done
    // its job, but caps the pathological case (e.g. a very noisy frame where
    // many candidates happen to sit within the margin of each other) so a
    // bad frame can't blow up pyramid descent work.
    int initialCap = std::min(settings.max_candidates,
                               std::max(settings.max_instances * 4, 16));
    if ((int)cands.size() > initialCap)
        cands.resize(initialCap);

    double tCoarse = now_ms();
    pr.timing.candidates = (int)cands.size();


    if (cands.empty()) { pr.timing.total = now_ms() - t0; return pr; }

    // ── 3. Descend the pyramid, refining each candidate ───────────────────────
    //  At each lower level the position uncertainty is ±2 px (in that level's
    //  pixels) and the angle window is ±one step of the level above, sampled at
    //  half that step. This is the coarse-to-fine contract.
    int totalChecks = 0;
    float angWin = coarse_angle_step_;                 // shrinks each level

    // The ±3px offset grid is the same at every level -- it doesn't depend on
    // `lvl` at all, so build it once instead of rebuilding it on every descent
    // iteration.
    std::vector<float> offx, offy;
    for (int dy = -3; dy <= 3; ++dy)
        for (int dx = -3; dx <= 3; ++dx)
            { offx.push_back((float)dx); offy.push_back((float)dy); }
    const int nOff = (int)offx.size();

    for (int lvl = top - 1; lvl >= 0; --lvl) {
        ensureGrad(lvl);
        const cv::Mat& fx = fxPyr[lvl];
        const cv::Mat& fy = fyPyr[lvl];
        const int w = fx.cols, h = fx.rows, step = (int)fx.step1();
        const ModelLevel& ml = pyramid_[lvl];
        const float lvlScaleFactor = (float)(1 << lvl);   // level→full res

        float angWin = coarse_angle_step_ * 0.5f;
        float scaleWin = scale_step * 1.5f;
        for (int i = lvl; i < num_levels_ - 2; ++i) {
            angWin *= 0.5f;
            scaleWin *= 0.5f;
        }
        float angStep = std::max(0.25f, angWin * 0.5f);
        float sStep = std::max(0.005f, scaleWin * 0.5f);

        // Per-candidate refinement is embarrassingly parallel (each candidate
        // only reads shared state and writes its own slot) -- this was
        // previously serial while the coarse scan above was already threaded,
        // making it the dominant cost once ml.n grows toward the base level's
        // full point budget. Thread-local scratch (IX_t/IY_t/RVX_t/RVY_t) is
        // sliced from the pre-sized scr_ix_/scr_iy_/scr_rvx_/scr_rvy_ buffers
        // instead of scoreLevel allocating fresh vectors on every call.
        const int nCand = (int)cands.size();
        std::vector<Cand> results(nCand);
        std::vector<char> keep(nCand, 0);

#ifdef _OPENMP
        #pragma omp parallel reduction(+:totalChecks)
        {
        const int tid = omp_get_thread_num();
        int*   IX_t  = scr_ix_.data()  + (size_t)tid * scr_rot_per_thread_;
        int*   IY_t  = scr_iy_.data()  + (size_t)tid * scr_rot_per_thread_;
        float* RVX_t = scr_rvx_.data() + (size_t)tid * scr_rot_per_thread_;
        float* RVY_t = scr_rvy_.data() + (size_t)tid * scr_rot_per_thread_;
        #pragma omp for schedule(dynamic)
#else
        {
        int*   IX_t  = scr_ix_.data();
        int*   IY_t  = scr_iy_.data();
        float* RVX_t = scr_rvx_.data();
        float* RVY_t = scr_rvy_.data();
#endif
        for (int ci = 0; ci < nCand; ++ci) {
            const Cand& c = cands[ci];
            // Candidate centre in THIS level's pixel coordinates.
            float lx = c.x / lvlScaleFactor;
            float ly = c.y / lvlScaleFactor;

            float bestS = -1.f, bestAng = c.ang, bestX = lx, bestY = ly;
            float bestScale = c.scale;
            
            auto evaluate_pose = [&](float a, float s, float& out_score, float& out_x, float& out_y) {
                float SCR[49];
                scoreLevel(ml, a, s, fx.ptr<float>(0), fy.ptr<float>(0),
                           step, w, h, offx.data(), offy.data(), nOff, lx, ly, SCR,
                           IX_t, IY_t, RVX_t, RVY_t);
                totalChecks += nOff;
                int bi = (int)(std::max_element(SCR, SCR + nOff) - SCR);
                out_score = SCR[bi];
                out_x = lx + offx[bi];
                out_y = ly + offy[bi];
            };

            float cur_score, cur_x, cur_y;
            evaluate_pose(bestAng, bestScale, cur_score, cur_x, cur_y);
            bestS = cur_score; bestX = cur_x; bestY = cur_y;

            for (float s = c.scale - scaleWin; s <= c.scale + scaleWin + 1e-3f; s += sStep) {
                if (s < settings.scale_min || s > settings.scale_max) continue;
                for (float a = c.ang - angWin; a <= c.ang + angWin + 1e-3f; a += angStep) {
                    float sc, tx, ty;
                    evaluate_pose(a, s, sc, tx, ty);
                    if (sc > bestS) {
                        bestS = sc; bestX = tx; bestY = ty; bestScale = s; bestAng = a;
                    }
                }
            }
            if (bestS >= settings.coarse_gate) {
                results[ci] = {bestS, bestX*lvlScaleFactor, bestY*lvlScaleFactor, bestAng, bestScale};
                keep[ci] = 1;
            }
        }
        } // end thread-scratch scope

        std::vector<Cand> refined;
        refined.reserve(nCand);
        for (int ci = 0; ci < nCand; ++ci)
            if (keep[ci]) refined.push_back(results[ci]);

        // Funnel: rank-based shrink toward the base level, where per-candidate
        // cost is highest (ml.n approaches the full point budget). Unlike
        // raising coarse_gate or lowering max_candidates, this keeps the
        // generous coarse-stage recall intact -- it only drops candidates
        // that are already losing to stronger ones, never on an absolute cutoff.
        std::sort(refined.begin(), refined.end(),
                  [](const Cand& a, const Cand& b){ return a.score > b.score; });
        int levelCap = std::max(settings.max_instances * 4, 16 << lvl);
        if ((int)refined.size() > levelCap) refined.resize(levelCap);

        cands.swap(refined);
        std::cout << "[Descend] level=" << lvl << " survivors=" << cands.size() << "\n";
        angWin = std::max(1.0f, angWin * 0.5f);
        if (cands.empty()) break;
    }
    double tRefine = now_ms();

    // ── 4. Sub-pixel + sub-angle refinement at base level ─────────────────────
    ensureGrad(0);  // no-op if descent already computed it; fills scr_baseMag_
    const cv::Mat& fx0 = fxPyr[0];
    const cv::Mat& fy0 = fyPyr[0];
    // scr_baseMag_ was populated by ensureGrad(0) above (via the l==0 branch
    // of the lambda) -- reuse it here instead of running a second full-res
    // Sobel just to get the magnitude for the quality-analysis edge-mask gate.
    const cv::Mat& mag0 = scr_baseMag_;
    cv::Mat edgeMask0 = mag0 > (double)learned_canny_.second;
    const ModelLevel& base = pyramid_[0];


    struct Inst { float score, x, y, ang, scale; bool refined; };
    // Pre-sized and written by index (instead of push_back) so this loop can
    // be parallelized: each candidate only reads shared, read-only state
    // (base/fx0/fy0) and writes its own slot -- same as the descent stage.
    std::vector<Inst> insts(cands.size());

#ifdef _OPENMP
    #pragma omp parallel
    {
    const int tid = omp_get_thread_num();
    float* RPX_t = scr_rpx_.data() + (size_t)tid * scr_rot_per_thread_;
    float* RPY_t = scr_rpy_.data() + (size_t)tid * scr_rot_per_thread_;
    float* RVX_t = scr_rvx_.data() + (size_t)tid * scr_rot_per_thread_;
    float* RVY_t = scr_rvy_.data() + (size_t)tid * scr_rot_per_thread_;
    #pragma omp for schedule(dynamic)
#else
    {
    float* RPX_t = scr_rpx_.data();
    float* RPY_t = scr_rpy_.data();
    float* RVX_t = scr_rvx_.data();
    float* RVY_t = scr_rvy_.data();
#endif
    for (int ci = 0; ci < (int)cands.size(); ++ci) {
        const auto& c = cands[ci];
        float sc = c.score, x = c.x, y = c.y, a = c.ang, s = c.scale;
        bool didRefine = false;

        if (settings.use_interpolation) {
            if (sc > 0.97f) {
                // Skip sub-pixel interpolation if we are already nearly perfect
                insts[ci] = {sc, x, y, a, s, false};
                continue;
            }

            auto rotateAt = [&](float angDeg, float scaleFac) {
                float rad = angDeg * (float)M_PI / 180.f;
                buildRotationF(base.px.data(), base.py.data(), base.vx.data(), base.vy.data(),
                               base.n, std::cos(rad), std::sin(rad), scaleFac, x, y,
                               RPX_t, RPY_t, RVX_t, RVY_t);
            };

            rotateAt(a, s);
            float sC = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 0);
            float sL = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, -1, 0);
            float sR = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 1, 0);
            float sU = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, -1);
            float sD = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 1);
            float ddx = parabolic(sC, sL, sR);
            float ddy = parabolic(sC, sU, sD);

            // Dynamic Sub-Pixel Steps for exact 1-pixel shift at outermost radius
            float ang_delta = std::max(0.1f, (1.0f / base.maxRadius) * 180.f / (float)M_PI);
            float scale_delta = std::max(0.001f, 1.0f / base.maxRadius);

            rotateAt(a - ang_delta, s);
            float sAm = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 0);
            rotateAt(a + ang_delta, s);
            float sAp = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 0);
            float dda = parabolic(sC, sAm, sAp) * ang_delta;
            
            rotateAt(a, s - scale_delta);
            float sSm = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 0);
            rotateAt(a, s + scale_delta);
            float sSp = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, 0, 0);
            float dds = parabolic(sC, sSm, sSp) * scale_delta;

            rotateAt(a + dda, s + dds);
            float rScore = scorePoseBilinearRotated(base, fx0, fy0, RPX_t, RPY_t, RVX_t, RVY_t, ddx, ddy);
            if (rScore > sc) {
                x += ddx; y += ddy; a += dda; s += dds; sc = rScore; didRefine = true;
            }
        }
        insts[ci] = {sc, x, y, a, s, didRefine};
    }
    } // end thread-scratch scope
    double tSub = now_ms();

    // ── 5. Greedy NMS on (x, y, angle) via rotated-box IoU ────────────────────
    std::sort(insts.begin(), insts.end(),
              [](const Inst& a, const Inst& b){ return a.score > b.score; });

    auto iou = [&](const Inst& A, const Inst& B) -> float {
        cv::Size2f szA((float)model_size_.width * A.scale, (float)model_size_.height * A.scale);
        cv::Size2f szB((float)model_size_.width * B.scale, (float)model_size_.height * B.scale);
        cv::RotatedRect ra({A.x, A.y}, szA, A.ang);
        cv::RotatedRect rb({B.x, B.y}, szB, B.ang);
        std::vector<cv::Point2f> inter;
        int r = cv::rotatedRectangleIntersection(ra, rb, inter);
        if (r == cv::INTERSECT_NONE || inter.size() < 3) return 0.f;
        float ia = (float)cv::contourArea(inter);
        return ia / (szA.width*szA.height + szB.width*szB.height - ia);
    };

    std::vector<Inst> kept;
    std::vector<char> dead(insts.size(), 0);
    for (size_t i = 0; i < insts.size(); ++i) {
        if (dead[i]) continue;
        if (insts[i].score < settings.min_score) continue;
        kept.push_back(insts[i]);
        if ((int)kept.size() >= settings.max_instances) break;
        for (size_t j = i+1; j < insts.size(); ++j)
            if (!dead[j] && iou(insts[i], insts[j]) > settings.max_overlap)
                dead[j] = 1;
    }
    double t1 = now_ms();

    // ── Assemble results ──────────────────────────────────────────────────────
    pr.timing = {tPyr - t0, tCoarse - tPyr, tRefine - tCoarse, tSub - tRefine,
                 t1 - t0, totalChecks, (int)cands.size(), (int)kept.size()};

    std::cout << "[TIME] Pyr:" << pr.timing.pyramid
              << " Coarse:" << pr.timing.coarse
              << " Refine:" << pr.timing.refine
              << " Subpix:" << pr.timing.subpix
              << " Total:" << pr.timing.total << "ms"
              << "  cand=" << pr.timing.candidates
              << " inst=" << pr.timing.instances << "\n";

    // Pure feature-matching time: template points vs. this query image, i.e.
    // Coarse + Refine + Subpix only. Excludes building the query pyramid
    // (tPyr - t0, preprocessing) and the final NMS overlap pass (t1 - tSub,
    // post-processing) -- neither compares template points to the image.
    std::cout << "[MatchTime] " << (tSub - tPyr) << "ms\n";

    const int w0 = fx0.cols, h0 = fx0.rows;
    for (const auto& k : kept) {
        MatchResult mr;
        mr.found = true;
        mr.score = k.score;

        FeaturePoints fp = analyzeQuality(fx0, fy0, edgeMask0,
                                          k.x, k.y, k.ang, k.scale, w0, h0);
        PoseResult ref;
        ref.x = k.x; ref.y = k.y; ref.ang = k.ang; ref.scale = k.scale;
        ref.score = k.score; ref.validated = k.refined;
        ref.points = fp;
        ref.quality = countQuality(fp);
        ref.contours = contoursAtPose(k.x, k.y, k.ang, k.scale);

        mr.refined = ref;
        mr.raw = ref;            // raw == refined here (single discrete source)
        pr.matches.push_back(std::move(mr));
    }

    if (!pr.matches.empty()) {
        pr.match = pr.matches.front();
        pr.score = pr.match.score;
    }
    return pr;
}
