#pragma once

#include <QWidget>
#include <QPixmap>
#include <QPointF>
#include <opencv2/opencv.hpp>
#include "GeometricEngine1.hpp"

struct InteractiveROI {
    double cx = 320.0, cy = 240.0;
    double w = 200.0, h = 150.0;
    double angle = 0.0;
    static constexpr double HANDLE_R = 6.0;

    std::vector<cv::Point2d> rect_corners() const;
    std::vector<std::pair<std::string, cv::Point2d>> handles() const;
    void drag_handle(const std::string& name, double ix, double iy);

    // Straightens the (possibly rotated) rectangle into a fixed w x h upright
    // patch via an affine warp. Unlike cropping the rotated rect's axis-aligned
    // bounding box, the output size never changes with angle.
    cv::Mat extract_patch(const cv::Mat& src) const;
};

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget* parent = nullptr);

    QPixmap pixmap;
    cv::Mat gray_img;            
    bool hasImage = false;
    int img_w = 0, img_h = 0;
    double scale = 1.0, ox = 0, oy = 0;
    int grid_step = 100;

    InteractiveROI template_roi;
    ProcessResult latest_results;
    bool model_learned = false;
    bool show_roi_editor = true;

    void set_image(const cv::Mat& gray, bool fit = true);
    void fit_to_view();

signals:
    void roiChanged();
    void imageFileDropped(const QString& path);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private:
    bool dragging = false, panning = false, drawing_roi = false;
    std::string drag_handle;
    double draw_start_x = 0.0, draw_start_y = 0.0;
    QPointF pan_last;

    void draw_pixel_values(QPainter& p);
    void draw_grid(QPainter& p);
    void draw_template_roi(QPainter& p);
    void draw_match_results(QPainter& p);
    QColor get_instance_color(int i);

    QPointF i2w(double x, double y) const { return QPointF(x * scale + ox, y * scale + oy); }
    std::pair<double, double> w2i(double x, double y) const { return {(x - ox) / scale, (y - oy) / scale}; }
};