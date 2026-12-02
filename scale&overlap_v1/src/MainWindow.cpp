#include "MainWindow.hpp"
#include <QScrollArea>
#include <QSplitter>
#include <QStatusBar>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QApplication>
#include <QFileInfo>
#include <QSettings>
#include <iostream>

namespace {
// Fixed defaults for the Geometric Engine / training knobs the GUI no longer
// exposes -- these were never touched in practice, so they're hardcoded here
// instead of surfaced as controls. Values match what the spinboxes used to
// default to.
constexpr float kScaleMin         = 0.50f;
constexpr float kScaleMax         = 2.00f;
constexpr int   kMaxInstances     = 10;
constexpr float kMaxOverlap       = 0.35f;
constexpr bool  kUseInterpolation = true;
constexpr float kAngleRangeDeg    = 180.f;
constexpr int   kDarknessCutoff   = 80;
constexpr bool  kExcludeShadows   = false;
constexpr float kMinEdgeFraction  = 0.0020f;
constexpr float kSobelThreshold   = -1.f;
constexpr int   kBlurKernel       = 5;       // 5×5 Gaussian — standard pre-smooth for edge-based matching
constexpr double kBlurSigma       = 0.0;     // 0 = OpenCV auto (σ≈1.1 for k=5)
}

MainWindow::MainWindow() {
    setWindowTitle("Geometric Engine V1 Execution Platform — Multi-Instance Sub-Pixel Alignment");
    resize(1600, 980);

    canvas = new Canvas();
    connect(canvas, &Canvas::roiChanged, this, &MainWindow::update_preprocess_preview);
    connect(canvas, &Canvas::imageFileDropped, this, &MainWindow::on_image_dropped);

    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setWidget(build_panel());
    scroll->setFixedWidth(460);

    auto* split = new QSplitter(Qt::Horizontal);
    split->addWidget(canvas); split->addWidget(scroll);
    split->setStretchFactor(0, 1);
    setCentralWidget(split);
}

QWidget* MainWindow::build_panel() {
    auto* panel = new QWidget();
    auto* main_lay = new QVBoxLayout(panel);

    auto* grp_io = new QGroupBox("Asset File Management");
    auto* io_lay = new QVBoxLayout(grp_io); // Changed to VBox

    auto* btn_open = new QPushButton("1. Load Reference Image");
    io_lay->addWidget(btn_open);
    connect(btn_open, &QPushButton::clicked, this, &MainWindow::on_open_image);

    auto* test_lay = new QHBoxLayout();
    btn_load_folder = new QPushButton("2. Select Test Folder");
    btn_next_image = new QPushButton("Next Image >>");
    btn_next_image->setEnabled(false); // Disabled until a folder is loaded

    test_lay->addWidget(btn_load_folder);
    test_lay->addWidget(btn_next_image);
    io_lay->addLayout(test_lay);

    connect(btn_load_folder, &QPushButton::clicked, this, &MainWindow::on_load_target_folder);
    connect(btn_next_image, &QPushButton::clicked, this, &MainWindow::on_next_image);

    main_lay->addWidget(grp_io);

    auto* grp_engine = new QGroupBox("Geometric Engine Parameters");
    auto* form = new QFormLayout(grp_engine);

    sp_min_score = new QDoubleSpinBox(); sp_min_score->setRange(0.1, 1.0); sp_min_score->setValue(0.65);
    sp_min_score->setToolTip(
        "How close a candidate must match the trained template to count as a hit,\n"
        "on a 0-1 scale (1 = perfect match). Raise it to cut false positives;\n"
        "lower it if real parts are being missed.");
    form->addRow("Match Accept Threshold:", sp_min_score);

    btn_reuse_roi = new QPushButton("Reuse Last Trained ROI");
    btn_reuse_roi->setEnabled(QSettings("VisionGM", "GeometricEngine").contains("last_roi/w"));
    btn_reuse_roi->setToolTip("Restore the exact ROI coordinates saved from the last trained template.");
    form->addRow(btn_reuse_roi);

    btn_learn_model = new QPushButton("TRAIN TEMPLATE FROM BOUNDING ROI");
    btn_learn_model->setStyleSheet("background-color: #00557f; color: white; font-weight: bold; padding: 6px;");
    form->addRow(btn_learn_model);
    main_lay->addWidget(grp_engine);

    // ── Preprocessing Probes ──────────────────────────────────────────────
    //  Live-tunable knobs for the smooth -> edge-extract -> gradient
    //  pipeline (see PreprocessParams). lbl_preview shows whichever stage is
    //  selected, for the current training ROI, updated on every change.
    auto* grp_pre = new QGroupBox("Preprocessing Probes (Training ROI)");
    auto* pre_form = new QFormLayout(grp_pre);



    chk_auto_canny = new QCheckBox("Auto-calibrate Canny thresholds");
    chk_auto_canny->setChecked(true);
    chk_auto_canny->setToolTip(
        "Canny edge detection needs a low/high sensitivity threshold. When\n"
        "checked, the engine picks both automatically from this ROI's own\n"
        "contrast. Uncheck to set Canny Low/High manually below.");
    pre_form->addRow(chk_auto_canny);

    sp_canny_low = new QSpinBox(); sp_canny_low->setRange(0, 255); sp_canny_low->setValue(80);
    sp_canny_low->setEnabled(false);
    sp_canny_low->setToolTip(
        "Weak-edge threshold (0-255). A pixel above this but below Canny High\n"
        "is only kept as an edge if it connects to a strong edge. Only used\n"
        "when auto-calibrate is off.");
    pre_form->addRow("Canny Low:", sp_canny_low);

    sp_canny_high = new QSpinBox(); sp_canny_high->setRange(0, 255); sp_canny_high->setValue(180);
    sp_canny_high->setEnabled(false);
    sp_canny_high->setToolTip(
        "Strong-edge threshold (0-255). A pixel above this gradient magnitude\n"
        "is always kept as an edge. Only used when auto-calibrate is off.");
    pre_form->addRow("Canny High:", sp_canny_high);

    cmb_preview_stage = new QComboBox();
    cmb_preview_stage->addItems({"Original", "Smoothed", "Edge Mask", "Gradient Magnitude"});
    cmb_preview_stage->setCurrentIndex(2);
    cmb_preview_stage->setToolTip(
        "Which stage of the pipeline to show in the preview below:\n"
        "Original = raw ROI patch.\n"
        "Smoothed = after the Gaussian blur.\n"
        "Edge Mask = the binary edges the model will be built from.\n"
        "Gradient Magnitude = edge strength at every pixel (brighter = stronger edge).");
    pre_form->addRow("Preview Stage:", cmb_preview_stage);

    lbl_preview = new QLabel();
    lbl_preview->setMinimumSize(340, 220);
    lbl_preview->setAlignment(Qt::AlignCenter);
    lbl_preview->setFrameStyle(QFrame::Box | QFrame::Sunken);
    lbl_preview->setStyleSheet("background-color: #111;");
    lbl_preview->setText("Load an image and position the ROI to preview.");
    lbl_preview->setWordWrap(true);
    pre_form->addRow(lbl_preview);

    lbl_preview_status = new QLabel("—");
    lbl_preview_status->setWordWrap(true);
    pre_form->addRow(lbl_preview_status);

    main_lay->addWidget(grp_pre);

    auto trigger = [this]() {
        if (!canvas->latest_results.matches.empty()) {
            run_detection();
        }
    };
    connect(sp_min_score, &QDoubleSpinBox::valueChanged, this, trigger);
    connect(btn_reuse_roi, &QPushButton::clicked, this, &MainWindow::reuse_last_roi);
    connect(btn_learn_model, &QPushButton::clicked, this, &MainWindow::learn_template_from_roi);

    auto preview_trigger = [this]() { update_preprocess_preview(); };

    connect(chk_auto_canny, &QCheckBox::stateChanged, this, [this](int state) {
        bool manual = (state != Qt::Checked);
        sp_canny_low->setEnabled(manual);
        sp_canny_high->setEnabled(manual);
        update_preprocess_preview();
    });

    connect(sp_canny_low, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
        if (sp_canny_high->value() < val) {
            sp_canny_high->setValue(val);
        }
        update_preprocess_preview();
    });

    connect(sp_canny_high, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int val) {
        if (sp_canny_low->value() > val) {
            sp_canny_low->setValue(val);
        }
        update_preprocess_preview();
    });

    connect(cmb_preview_stage, &QComboBox::currentIndexChanged, this, preview_trigger);

    main_lay->addStretch();
    return panel;
}

void MainWindow::on_open_image() {
    QString fpath = QFileDialog::getOpenFileName(this, "Select Raw Inspection Asset Target", "", "Images (*.png *.jpg *.bmp *.tiff)");
    if (fpath.isEmpty()) return;
    load_reference_image(fpath);
}

void MainWindow::on_image_dropped(const QString& path) {
    load_reference_image(path);
}

void MainWindow::load_reference_image(const QString& fpath) {
    if (!controller.loadImage(fpath)) {
        QMessageBox::critical(this, "Data Error", "Selected file format could not be decoded.");
        return;
    }
    canvas->show_roi_editor = true;
    canvas->set_image(controller.image(), true);
    canvas->latest_results.matches.clear();
    update_preprocess_preview();
}

PreprocessParams MainWindow::current_preprocess_params() const {
    PreprocessParams pp;
    pp.blurKernel      = kBlurKernel;
    pp.blurSigma        = kBlurSigma;
    pp.autoCanny        = chk_auto_canny->isChecked();
    pp.cannyLow         = sp_canny_low->value();
    pp.cannyHigh        = sp_canny_high->value();
    pp.minEdgeFraction  = kMinEdgeFraction;
    pp.sobelThreshold   = kSobelThreshold;
    return pp;
}

void MainWindow::learn_template_from_roi() {
    if (controller.image().empty()) {
        QMessageBox::warning(this, "Acquisition Fault", "Train process requires a valid base frame.");
        return;
    }

    const InteractiveROI& roi = canvas->template_roi;
    if (roi.w < 10 || roi.h < 10) return;
    std::cout << "[ROI] cx=" << roi.cx << " cy=" << roi.cy
              << " w=" << roi.w << " h=" << roi.h
              << " angle=" << roi.angle
              << " (tl_x=" << (roi.cx - roi.w * 0.5)
              << " tl_y=" << (roi.cy - roi.h * 0.5) << ")\n";
    cv::Mat patch = roi.extract_patch(controller.image());

    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool ok = controller.trainFromROI(patch, kExcludeShadows,
                                      kDarknessCutoff, kAngleRangeDeg,
                                      current_preprocess_params());
    QApplication::restoreOverrideCursor();

    if (ok) {
        QSettings settings("VisionGM", "GeometricEngine");
        settings.setValue("last_roi/cx", roi.cx);
        settings.setValue("last_roi/cy", roi.cy);
        settings.setValue("last_roi/w", roi.w);
        settings.setValue("last_roi/h", roi.h);
        settings.setValue("last_roi/angle", roi.angle);
        btn_reuse_roi->setEnabled(true);

        canvas->model_learned = true;
        // Do NOT run matching or scoring during model learning
        canvas->latest_results.matches.clear();
        canvas->update();

        auto canny = controller.learnedCanny();
        lbl_preview_status->setText(
            QString("Model trained! Canny thresholds: %1 / %2 (Ready for matching)")
            .arg(canny.first).arg(canny.second));
    } else {
        if (chk_auto_canny->isChecked()) {
            auto reply = QMessageBox::question(
                this,
                "Auto Canny Failed",
                "Auto Canny failed to extract usable edges for the template ROI.\n\n"
                "Would you like to switch to manual Canny thresholding?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::Yes);
            if (reply == QMessageBox::Yes) {
                chk_auto_canny->setChecked(false);
            }
        } else {
            QMessageBox::warning(this, "Hysteresis Rejection", "Engine failed to extract high-contrast edges in the ROI.");
        }
    }
}

void MainWindow::reuse_last_roi() {
    if (controller.image().empty()) {
        QMessageBox::warning(this, "No Image", "Load a reference image first.");
        return;
    }
    QSettings settings("VisionGM", "GeometricEngine");
    if (!settings.contains("last_roi/w")) return;

    canvas->template_roi.cx    = settings.value("last_roi/cx").toDouble();
    canvas->template_roi.cy    = settings.value("last_roi/cy").toDouble();
    canvas->template_roi.w     = settings.value("last_roi/w").toDouble();
    canvas->template_roi.h     = settings.value("last_roi/h").toDouble();
    canvas->template_roi.angle = settings.value("last_roi/angle").toDouble();
    canvas->show_roi_editor = true;
    canvas->update();
    update_preprocess_preview();
}

void MainWindow::update_preprocess_preview() {
    sp_canny_low->setEnabled(!chk_auto_canny->isChecked());
    sp_canny_high->setEnabled(!chk_auto_canny->isChecked());

    if (controller.image().empty()) return;
    const InteractiveROI& roi = canvas->template_roi;
    if (roi.w < 10 || roi.h < 10) {
        lbl_preview->setText("ROI too small to preview.");
        lbl_preview_status->setText("—");
        return;
    }
    cv::Mat patch = roi.extract_patch(controller.image());

    PreprocessParams pp = current_preprocess_params();
    PreprocessPreview pv = controller.previewPreprocessing(patch, pp);
    if (pv.edges.empty()) return;

    cv::Mat stageImg;
    switch (cmb_preview_stage->currentIndex()) {
        case 0:  stageImg = patch;                      break;   // Original
        case 1:  stageImg = pv.smoothed;                break;   // Stage 1
        case 2:  stageImg = pv.edges;                   break;   // Stage 2
        default: stageImg = pv.gradientMag;             break;   // Stage 3
    }

    QImage qimg((const uchar*)stageImg.data, stageImg.cols, stageImg.rows,
               (int)stageImg.step, QImage::Format_Grayscale8);
    lbl_preview->setPixmap(QPixmap::fromImage(qimg.copy())
        .scaled(lbl_preview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QString methodStr = (pv.method == EdgeMethod::Canny)
        ? "Canny"
        : (pp.autoCanny ? "Auto-Canny failed (Sobel fallback)" : "Sobel (fallback)");
    QString modeStr = pp.autoCanny ? "auto" : "manual";
    double pctEdge = 100.0 * pv.edgePixelCount / std::max(1, patch.cols * patch.rows);
    lbl_preview_status->setText(QString(
        "Method: %1 (%2)  |  Canny thresholds used: %3 / %4  |  edge px: %5 (%6%% of ROI)")
        .arg(methodStr)
        .arg(modeStr)
        .arg(pv.usedCanny.first).arg(pv.usedCanny.second)
        .arg(pv.edgePixelCount)
        .arg(pctEdge, 0, 'f', 2));
}

void MainWindow::run_detection() {
    if (!controller.readyForDetection()) return;

    MatchSettings config;
    config.scale_min = kScaleMin;
    config.scale_max = kScaleMax;
    config.min_score = static_cast<float>(sp_min_score->value());
    config.coarse_gate = 0.20f;
    config.coarse_gate_margin = 0.40f;
    config.max_candidates = 48;
    config.max_instances = kMaxInstances;
    config.max_overlap = kMaxOverlap;
    config.use_interpolation = kUseInterpolation;

    canvas->latest_results = controller.runDetection(config);
    canvas->update();
}

void MainWindow::on_load_target_folder() {
    if (!controller.isTrained()) {
        QMessageBox::warning(this, "Wait!", "Please TRAIN the template on your reference image first.");
        return;
    }

    QString dirPath = QFileDialog::getExistingDirectory(this, "Select Folder with Target Images");
    if (dirPath.isEmpty()) return;

    auto outcome = controller.loadTargetFolder(dirPath);
    if (outcome.empty) {
        QMessageBox::information(this, "Empty Folder", "No images found in the selected folder.");
        return;
    }

    btn_next_image->setEnabled(true);
    btn_learn_model->setEnabled(false);
    canvas->show_roi_editor = false;
    load_current_target();
}

void MainWindow::on_next_image() {
    if (!controller.advanceToNextTarget()) return;
    load_current_target();
}

void MainWindow::load_current_target() {
    if (!controller.loadCurrentTargetImage()) return;

    // Set to 'false' so it doesn't reset your zoom level every time you click next
    canvas->set_image(controller.image(), false);

    // Update window title so you know which file you are looking at
    setWindowTitle(QString("Testing: %1").arg(QFileInfo(controller.currentTargetPath()).fileName()));

    // Run the engine!
    run_detection();
    controller.saveAnnotatedResult(canvas->latest_results);
}
