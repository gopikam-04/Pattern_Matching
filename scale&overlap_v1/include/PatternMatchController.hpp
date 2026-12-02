#pragma once

#include <QString>
#include <QStringList>
#include <opencv2/opencv.hpp>
#include "GeometricEngine1.hpp"

// Owns the GeometricEngine instance and every piece of non-GUI state needed
// to load images, train a template, run detection, and batch-test a folder.
// MainWindow talks to this class only through this API and never touches
// GeometricEngine directly -- MainWindow's job is building widgets, reading
// their values, calling into here, and displaying whatever ProcessResult
// comes back.
class PatternMatchController {
public:
    // ── Image loading ─────────────────────────────────────────────────────
    bool loadImage(const QString& path);              // single reference image
    bool loadCurrentTargetImage();                     // current folder-batch image
    const cv::Mat& image() const { return gray_; }

    // ── Training ───────────────────────────────────────────────────────────
    // `roiPatch` is an already-extracted, upright patch (see
    // InteractiveROI::extract_patch) so training is agnostic to the ROI's
    // on-screen rotation -- the crop size never depends on angle.
    bool trainFromROI(const cv::Mat& roiPatch, bool excludeShadows, int darknessCutoff,
                      float angleRangeDeg, const PreprocessParams& pp = PreprocessParams());
    bool isTrained() const { return trained_; }
    bool readyForDetection() const { return trained_ && !gray_.empty(); }
    std::pair<int,int> learnedCanny() const { return engine_.learnedCanny(); }

    // ── Preprocessing preview ─────────────────────────────────────────────
    //  Read-only: runs smooth -> edge-extract -> gradient over `roiPatch`
    //  so a GUI probe can show the effect of `pp` live, without requiring
    //  (or disturbing) a trained model.
    PreprocessPreview previewPreprocessing(const cv::Mat& roiPatch, const PreprocessParams& pp) const;

    // ── Detection ──────────────────────────────────────────────────────────
    ProcessResult runDetection(const MatchSettings& settings);

    // ── Folder batch-testing ──────────────────────────────────────────────
    struct FolderLoadOutcome { bool ok; bool empty; int count; };
    FolderLoadOutcome loadTargetFolder(const QString& dirPath);
    bool advanceToNextTarget();
    QString currentTargetPath() const;
    void saveAnnotatedResult(const ProcessResult& results) const;

private:
    GeometricEngine engine_;
    bool trained_{false};
    cv::Mat gray_;

    QStringList target_images_;
    int current_index_{-1};
    QString output_dir_;

    // Running terminal statistics per training / folder-test session
    void resetStats();
    int    stat_runs_{0};
    int    stat_matched_runs_{0};
    int    stat_total_instances_{0};
    double stat_total_time_ms_{0.0};
    double stat_total_score_{0.0};
};
