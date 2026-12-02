#include "PatternMatchController.hpp"
#include <QDir>
#include <QFileInfo>
#include <cstdio>
#include <iostream>

bool PatternMatchController::loadImage(const QString& path) {
    cv::Mat src = cv::imread(path.toStdString(), cv::IMREAD_GRAYSCALE);
    if (src.empty()) return false;
    gray_ = src;
    return true;
}

bool PatternMatchController::loadCurrentTargetImage() {
    if (current_index_ < 0 || current_index_ >= target_images_.size()) return false;
    cv::Mat src = cv::imread(target_images_[current_index_].toStdString(), cv::IMREAD_GRAYSCALE);
    if (src.empty()) return false;
    gray_ = src;
    return true;
}

bool PatternMatchController::trainFromROI(const cv::Mat& roiPatch, bool excludeShadows,
                                          int darknessCutoff, float angleRangeDeg,
                                          const PreprocessParams& pp) {
    cv::Mat mask;
    if (excludeShadows) {
        cv::Mat objBlob;
        cv::threshold(roiPatch, objBlob, darknessCutoff, 255, cv::THRESH_BINARY_INV); // object -> white

        cv::Mat labels, stats, centroids;
        int n = cv::connectedComponentsWithStats(objBlob, labels, stats, centroids, 8);
        int best = 1, bestArea = 0;
        for (int i = 1; i < n; ++i) {
            int area = stats.at<int>(i, cv::CC_STAT_AREA);
            if (area > bestArea) { bestArea = area; best = i; }
        }

        // If nothing in the ROI fell under the darkness cutoff, there is no
        // blob to mask to. Leaving `mask` empty here (rather than building an
        // all-zero mask from a nonexistent label) means learnModel proceeds
        // without shadow exclusion instead of silently wiping out every edge.
        if (bestArea > 0) {
            cv::Mat blobMask = (labels == best);
            blobMask.convertTo(blobMask, CV_8U, 255);

            cv::Mat k = cv::getStructuringElement(cv::MORPH_ELLIPSE, {7, 7});
            cv::dilate(blobMask, mask, k);
        } else {
            std::cout << "[ShadowMask] No blob found under darkness cutoff="
                      << darknessCutoff << " -- proceeding without a shadow mask.\n";
        }
    }

    cv::Rect roiRect(0, 0, roiPatch.cols, roiPatch.rows);
    // Base-level point budget: refine/subpix cost scales ~linearly with this,
    // and it dominates per-frame match time (see [TIME] Refine/Subpix logs).
    // 2000 well-distributed edge points is ample to constrain a rigid 2D pose;
    // raise it only if match quality measurably regresses.
    if (!engine_.learnModel(roiPatch, roiRect, mask, 3.0f, 3, pp)) return false;

    engine_.precomputeAngles(static_cast<int>(angleRangeDeg));
    trained_ = true;
    resetStats();
    return true;
}

void PatternMatchController::resetStats() {
    stat_runs_ = 0;
    stat_matched_runs_ = 0;
    stat_total_instances_ = 0;
    stat_total_time_ms_ = 0.0;
    stat_total_score_ = 0.0;
}

PreprocessPreview PatternMatchController::previewPreprocessing(
    const cv::Mat& roiPatch, const PreprocessParams& pp) const {
    if (roiPatch.empty()) return {};
    return engine_.previewPreprocess(roiPatch, pp);
}

ProcessResult PatternMatchController::runDetection(const MatchSettings& settings) {
    ProcessResult result = engine_.processImage(gray_, settings);

    std::cout << "[Match Run] Found " << result.matches.size() << " instances.\n";
    for (size_t i = 0; i < result.matches.size(); ++i) {
        const auto& ref = result.matches[i].refined;
        std::cout << "  Inst #" << i << " score=" << ref.score
                  << " pos=(" << ref.x << ", " << ref.y << ")"
                  << " ang=" << ref.ang << "deg"
                  << " scale=" << ref.scale << "\n";
    }

    ++stat_runs_;
    stat_total_time_ms_ += result.timing.total;
    if (!result.matches.empty()) {
        ++stat_matched_runs_;
        stat_total_instances_ += static_cast<int>(result.matches.size());
        for (const auto& m : result.matches) {
            stat_total_score_ += m.score;
        }
    }

    if (!target_images_.isEmpty() && stat_runs_ == target_images_.size()) {
        double avgTime  = stat_total_time_ms_ / stat_runs_;
        double avgScore = (stat_total_instances_ > 0) ? (stat_total_score_ / stat_total_instances_) : 0.0;
        double matchPct = 100.0 * stat_matched_runs_ / stat_runs_;
        std::cout << "\n[Folder Summary] Matched: " << stat_matched_runs_ << "/" << stat_runs_
                  << " (" << matchPct << "%)"
                  << " | Total instances: " << stat_total_instances_
                  << " | Avg time: " << avgTime << "ms"
                  << " | Avg score: " << avgScore << "\n\n";
    }
    return result;
}

PatternMatchController::FolderLoadOutcome PatternMatchController::loadTargetFolder(const QString& dirPath) {
    QDir dir(dirPath);
    QStringList filters;
    filters << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp" << "*.tiff";
    target_images_ = dir.entryList(filters, QDir::Files);
    output_dir_ = dirPath + "/annotated_results";
    QDir().mkpath(output_dir_);

    if (target_images_.isEmpty()) return {true, true, 0};

    for (int i = 0; i < target_images_.size(); ++i)
        target_images_[i] = dir.absoluteFilePath(target_images_[i]);

    current_index_ = 0;
    resetStats();
    return {true, false, static_cast<int>(target_images_.size())};
}

bool PatternMatchController::advanceToNextTarget() {
    if (target_images_.isEmpty()) return false;
    current_index_ = (current_index_ + 1) % target_images_.size();
    if (current_index_ == 0) resetStats();
    return true;
}

QString PatternMatchController::currentTargetPath() const {
    if (current_index_ < 0 || current_index_ >= target_images_.size()) return {};
    return target_images_[current_index_];
}

void PatternMatchController::saveAnnotatedResult(const ProcessResult& results) const {
    static const cv::Scalar palette[] = {
        {255,255,0},{0,128,255},{255,0,255},{128,255,0},
        {255,0,128},{255,128,0},{0,255,255},{80,80,255}
    };

    cv::Mat colorOut;
    cv::cvtColor(gray_, colorOut, cv::COLOR_GRAY2BGR);

    const auto& matches = results.matches;
    for (size_t i = 0; i < matches.size(); ++i) {
        const auto& ref = matches[i].refined;
        cv::Scalar color = palette[i % 8];

        for (const auto& contour : ref.contours) {
            std::vector<cv::Point> pts;
            for (const auto& pt : contour) pts.emplace_back(cvRound(pt.x), cvRound(pt.y));
            cv::polylines(colorOut, pts, false, color, 2);
        }
        for (const auto& pt : ref.points.g) cv::circle(colorOut, {cvRound(pt.x), cvRound(pt.y)}, 2, {0,255,0}, -1);
        for (const auto& pt : ref.points.y) cv::circle(colorOut, {cvRound(pt.x), cvRound(pt.y)}, 2, {0,255,255}, -1);
        for (const auto& pt : ref.points.r) cv::circle(colorOut, {cvRound(pt.x), cvRound(pt.y)}, 2, {0,0,255}, -1);

        cv::Point center(cvRound(ref.x), cvRound(ref.y));
        cv::drawMarker(colorOut, center, color, cv::MARKER_CROSS, 20, 2);

        char buf[128];
        snprintf(buf, sizeof(buf), "Inst#%zu Score:%.2f @%.1fdeg", i, ref.score, ref.ang);
        cv::putText(colorOut, buf, center + cv::Point(15,-15), cv::FONT_HERSHEY_SIMPLEX, 0.5, color, 1);
    }
    if (matches.empty())
        cv::putText(colorOut, "NO MATCH", {30,30}, cv::FONT_HERSHEY_SIMPLEX, 1.0, {0,0,255}, 2);

    QFileInfo fi(currentTargetPath());
    QString outPath = output_dir_ + "/" + fi.baseName() + "_annotated.png";
    cv::imwrite(outPath.toStdString(), colorOut);
}
