#pragma once

#include <QMainWindow>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QDir>
#include <QStringList>
#include <opencv2/opencv.hpp>
#include "PatternMatchController.hpp"
#include "canvas.hpp"

// GUI shell only: builds widgets, reads their values, calls into
// PatternMatchController to do the actual image loading / training /
// detection / batch-testing, and displays whatever ProcessResult comes back
// on the Canvas. No GeometricEngine calls happen in this class directly.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();

private slots:
    void on_open_image();
    void on_image_dropped(const QString& path);
    void learn_template_from_roi();
    void reuse_last_roi();
    void run_detection();

    void on_load_target_folder();
    void on_next_image();

    // Recomputes the preprocessing preview (smoothed / edges / gradient) for
    // the current ROI and repaints lbl_preview + lbl_preview_status. Wired to
    // every probe control so a value change is visible immediately.
    void update_preprocess_preview();

private:
    Canvas* canvas = nullptr;
    PatternMatchController controller;

    // New UI Elements
    QPushButton* btn_load_folder;
    QPushButton* btn_next_image;

    // Helper functions
    void load_current_target();
    void load_reference_image(const QString& fpath);
    PreprocessParams current_preprocess_params() const;

    QDoubleSpinBox* sp_min_score;
    QPushButton* btn_learn_model;
    QPushButton* btn_reuse_roi;

    // Preprocessing probes — each maps 1:1 to a PreprocessParams field.
    QCheckBox*      chk_auto_canny;
    QSpinBox*       sp_canny_low;
    QSpinBox*       sp_canny_high;
    QComboBox*      cmb_preview_stage;
    QLabel*         lbl_preview;
    QLabel*         lbl_preview_status;

    QWidget* build_panel();
};
