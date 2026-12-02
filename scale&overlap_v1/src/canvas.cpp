#include "canvas.hpp"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QFileInfo>
#include <algorithm>
#include <cmath>

namespace {
bool isSupportedImageFile(const QString& path) {
    static const QStringList kExt = {"png", "jpg", "jpeg", "bmp", "tiff", "tif"};
    return kExt.contains(QFileInfo(path).suffix().toLower());
}
}

std::vector<cv::Point2d> InteractiveROI::rect_corners() const {
    double a = angle * CV_PI / 180.0;
    double cos_a = std::cos(a), sin_a = std::sin(a);
    double half_w = w / 2.0, half_h = h / 2.0;
    double dx[4] = { -half_w,  half_w, half_w, -half_w };
    double dy[4] = { -half_h, -half_h,  half_h,  half_h };

    std::vector<cv::Point2d> corners(4);
    for(int i = 0; i < 4; ++i) {
        corners[i].x = cx + dx[i] * cos_a - dy[i] * sin_a;
        corners[i].y = cy + dx[i] * sin_a + dy[i] * cos_a;
    }
    return corners;
}

std::vector<std::pair<std::string, cv::Point2d>> InteractiveROI::handles() const {
    std::vector<cv::Point2d> corners = rect_corners();
    std::vector<std::pair<std::string, cv::Point2d>> hpts = {
        {"tl", corners[0]}, {"tr", corners[1]}, {"br", corners[2]}, {"bl", corners[3]}
    };
    double a = angle * CV_PI / 180.0;
    hpts.push_back({"rot", cv::Point2d(cx + (w / 2.0 + 25.0) * std::cos(a), cy + (w / 2.0 + 25.0) * std::sin(a))});
    return hpts;
}

cv::Mat InteractiveROI::extract_patch(const cv::Mat& src) const {
    int ow = std::max(1, (int)std::lround(w));
    int oh = std::max(1, (int)std::lround(h));

    std::vector<cv::Point2d> corners = rect_corners(); // tl, tr, br, bl
    cv::Point2f srcTri[3] = {
        cv::Point2f((float)corners[0].x, (float)corners[0].y), // tl
        cv::Point2f((float)corners[1].x, (float)corners[1].y), // tr
        cv::Point2f((float)corners[3].x, (float)corners[3].y)  // bl
    };
    cv::Point2f dstTri[3] = {
        cv::Point2f(0.f, 0.f),
        cv::Point2f((float)ow, 0.f),
        cv::Point2f(0.f, (float)oh)
    };

    cv::Mat M = cv::getAffineTransform(srcTri, dstTri);
    cv::Mat patch;
    cv::warpAffine(src, patch, M, cv::Size(ow, oh), cv::INTER_LINEAR, cv::BORDER_REPLICATE);
    return patch;
}

void InteractiveROI::drag_handle(const std::string& name, double ix, double iy) {
    if (name == "rot") {
        angle = std::atan2(iy - cy, ix - cx) * 180.0 / CV_PI;
        return;
    }
    
    double sx = (name == "tr" || name == "br") ? 1.0 : -1.0;
    double sy = (name == "bl" || name == "br") ? 1.0 : -1.0;
    
    double a = angle * CV_PI / 180.0;
    double cos_a = std::cos(a), sin_a = std::sin(a);
    double anchor_dx = -sx * (w / 2.0), anchor_dy = -sy * (h / 2.0);
    double anchor_x = cx + anchor_dx * cos_a - anchor_dy * sin_a;
    double anchor_y = cy + anchor_dx * sin_a + anchor_dy * cos_a;

    cx = (anchor_x + ix) / 2.0;
    cy = (anchor_y + iy) / 2.0;

    double diff_x = ix - anchor_x, diff_y = iy - anchor_y;
    double local_dx =  diff_x * cos_a + diff_y * sin_a;
    double local_dy = -diff_x * sin_a + diff_y * cos_a;

    w = std::max(20.0, std::abs(local_dx));
    h = std::max(20.0, std::abs(local_dy));
    //cx = (cx + ix) / 2.0; cy = (cy + iy) / 2.0;
    //w = std::max(20.0, std::abs(ix - cx) * 2.0); h = std::max(20.0, std::abs(iy - cy) * 2.0);
}

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(720, 540);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAcceptDrops(true);
}

void Canvas::dragEnterEvent(QDragEnterEvent* e) {
    if (!e->mimeData()->hasUrls()) return;
    for (const auto& url : e->mimeData()->urls()) {
        if (isSupportedImageFile(url.toLocalFile())) { e->acceptProposedAction(); return; }
    }
}

void Canvas::dropEvent(QDropEvent* e) {
    if (!e->mimeData()->hasUrls()) return;
    for (const auto& url : e->mimeData()->urls()) {
        QString path = url.toLocalFile();
        if (isSupportedImageFile(path)) {
            emit imageFileDropped(path);
            e->acceptProposedAction();
            return;
        }
    }
}

void Canvas::set_image(const cv::Mat& gray, bool fit) {
    img_w = gray.cols; img_h = gray.rows;
    gray_img = gray.clone();   
    QImage qimg((const uchar*)gray.data, img_w, img_h, (int)gray.step, QImage::Format_Grayscale8);
    pixmap = QPixmap::fromImage(qimg.copy());
    hasImage = true;
    if (fit) fit_to_view();
    update();
}

void Canvas::fit_to_view() {
    if (!img_w) return;
    const double m = 20;
    scale = std::max(0.05, std::min((width() - 2 * m) / img_w, (height() - 2 * m) / img_h));
    ox = (width() - img_w * scale) / 2; oy = (height() - img_h * scale) / 2;
}

void Canvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), QColor(25, 25, 25));
    if(!hasImage) {
        p.setPen(QColor(150, 150, 150));
        // ADD THIS LINE:
        p.drawText(rect(), Qt::AlignCenter, "Load Source Image to Run Inspection Pipeline");
        return;
    }
    p.setRenderHint(QPainter::SmoothPixmapTransform, scale < 6.0);
    p.drawPixmap(QRectF(ox - 0.5 * scale, oy - 0.5 * scale, img_w * scale, img_h * scale), pixmap, QRectF(pixmap.rect()));

    draw_pixel_values(p);
    draw_grid(p);
    if (show_roi_editor) draw_template_roi(p);
    draw_match_results(p);
}

void Canvas::draw_pixel_values(QPainter& p) {
    const double cell = scale;          
    if (gray_img.empty() || cell < 22.0) return;

    auto [fx0, fy0] = w2i(0, 0); auto [fx1, fy1] = w2i(width(), height());
    const int x0 = std::max(0, (int)std::floor(fx0)), y0 = std::max(0, (int)std::floor(fy0));
    const int x1 = std::min(img_w, (int)std::ceil(fx1)), y1 = std::min(img_h, (int)std::ceil(fy1));
    if (x0 >= x1 || y0 >= y1) return;

    p.setPen(QPen(QColor(128, 128, 128, 60), 1));
    for (int x = x0; x <= x1; ++x) p.drawLine(i2w(x - 0.5, y0 - 0.5), i2w(x - 0.5, y1 - 0.5));
    for (int y = y0; y <= y1; ++y) p.drawLine(i2w(x0 - 0.5, y - 0.5), i2w(x1 - 0.5, y - 0.5));

    QFont f; f.setPixelSize(std::max(8, std::min(14, (int)(cell * 0.4)))); p.setFont(f);
    for (int y = y0; y < y1; ++y) {
        const uchar* row = gray_img.ptr<uchar>(y);
        for (int x = x0; x < x1; ++x) {
            QPointF tl = i2w(x - 0.5, y - 0.5);   
            p.setPen(row[x] < 128 ? QColor(240, 240, 240) : QColor(15, 15, 15));
            p.drawText(QRectF(tl.x(), tl.y(), cell, cell), Qt::AlignCenter, QString::number(row[x]));
        }
    }
}

void Canvas::draw_grid(QPainter& p) {
    p.setPen(QPen(QColor(0, 180, 180, 70), 1));
    QFont f; f.setPointSize(8); p.setFont(f);
    for (int gx = 0; gx <= img_w; gx += grid_step) { p.drawLine(i2w(gx, 0), i2w(gx, img_h)); p.drawText(i2w(gx, 0) + QPointF(3, 11), QString::number(gx)); }
    for (int gy = 0; gy <= img_h; gy += grid_step) { p.drawLine(i2w(0, gy), i2w(img_w, gy)); p.drawText(i2w(0, gy) + QPointF(3, 11), QString::number(gy)); }
}

void Canvas::draw_template_roi(QPainter& p) {
    p.setPen(QPen(model_learned ? QColor(0, 210, 255, 180) : QColor(255, 0, 255, 200), 2, Qt::DashLine));
    QPolygonF poly;
    for (const auto& c : template_roi.rect_corners()) poly << i2w(c.x, c.y);
    p.drawPolygon(poly);

    double a = template_roi.angle * CV_PI / 180.0;
    QPointF center = i2w(template_roi.cx, template_roi.cy);
    QPointF tip = i2w(template_roi.cx + (template_roi.w / 2.0) * std::cos(a), template_roi.cy + (template_roi.w / 2.0) * std::sin(a));
    p.setPen(QPen(QColor(0, 255, 120), 2)); p.drawLine(center, tip);

    for (const auto& [name, pt] : template_roi.handles()) {
        p.setPen(QPen(Qt::black, 1)); p.setBrush(QBrush(name == "rot" ? QColor(0, 255, 127) : QColor(0, 180, 255)));
        p.drawEllipse(i2w(pt.x, pt.y), InteractiveROI::HANDLE_R, InteractiveROI::HANDLE_R);
    }
}

void Canvas::draw_match_results(QPainter& p) {
    if (latest_results.matches.empty()) return;
    QFont label_font; label_font.setPointSize(9); label_font.setBold(true); p.setFont(label_font);

    for (size_t i = 0; i < latest_results.matches.size(); ++i) {
        const auto& ref = latest_results.matches[i].refined;
        QColor trace_color = get_instance_color(static_cast<int>(i));

        p.setPen(QPen(trace_color, 2)); p.setBrush(Qt::NoBrush);
        for (const auto& contour : ref.contours) {
            QPolygonF trace_poly;
            for (const auto& pt : contour) trace_poly << i2w(pt.x, pt.y);
            p.drawPolyline(trace_poly);
        }

        p.setPen(Qt::NoPen);
        p.setBrush(QBrush(QColor(0, 255, 0, 220))); for (const auto& pt : ref.points.g) p.drawEllipse(i2w(pt.x, pt.y), 2.0, 2.0);
        p.setBrush(QBrush(QColor(255, 255, 0, 220))); for (const auto& pt : ref.points.y) p.drawEllipse(i2w(pt.x, pt.y), 2.0, 2.0);
        p.setBrush(QBrush(QColor(255, 0, 0, 220))); for (const auto& pt : ref.points.r) p.drawEllipse(i2w(pt.x, pt.y), 2.0, 2.0);

        QPointF center_anchor = i2w(ref.x, ref.y);
        p.setPen(QPen(trace_color, 2));
        p.drawLine(center_anchor + QPointF(-12, 0), center_anchor + QPointF(12, 0));
        p.drawLine(center_anchor + QPointF(0, -12), center_anchor + QPointF(0, 12));

        p.setPen(trace_color);
        QString report = QString("Inst #%1 [Score: %2] (%3, %4) @ %5°").arg(i).arg(ref.score, 0, 'f', 2).arg(ref.x, 0, 'f', 1).arg(ref.y, 0, 'f', 1).arg(ref.ang, 0, 'f', 1);
        p.drawText(center_anchor + QPointF(15, -15), report);
    }
}

QColor Canvas::get_instance_color(int i) {
    static const QColor palette[] = { QColor(0, 255, 255), QColor(255, 128, 0), QColor(255, 0, 255), QColor(0, 255, 128), QColor(128, 0, 255), QColor(0, 128, 255), QColor(255, 255, 0), QColor(255, 80, 80) };
    return palette[i % 8];
}

void Canvas::mousePressEvent(QMouseEvent* e) {
    if (!hasImage) return;
    if (e->button() == Qt::RightButton) { panning = true; pan_last = e->position(); return; }
    if (e->button() != Qt::LeftButton || !show_roi_editor) return;

    auto [ix, iy] = w2i(e->position().x(), e->position().y());
    const double tol = (InteractiveROI::HANDLE_R + 5.0) / scale;
    for (const auto& [name, pt] : template_roi.handles()) {
        if (std::hypot(ix - pt.x, iy - pt.y) <= tol) { drag_handle = name; dragging = true; return; }
    }

    // Click anywhere else on the canvas to draw a new rectangle ROI there
    drawing_roi = true;
    draw_start_x = std::clamp(ix, 0.0, (double)img_w);
    draw_start_y = std::clamp(iy, 0.0, (double)img_h);
    template_roi.cx = draw_start_x;
    template_roi.cy = draw_start_y;
    template_roi.w = 2.0;
    template_roi.h = 2.0;
    template_roi.angle = 0.0;
    update();
}

void Canvas::mouseMoveEvent(QMouseEvent* e) {
    if (panning) { QPointF d = e->position() - pan_last; ox += d.x(); oy += d.y(); pan_last = e->position(); update(); return; }
    if (dragging) {
        auto [ix, iy] = w2i(e->position().x(), e->position().y());
        template_roi.drag_handle(drag_handle, ix, iy);
        emit roiChanged(); update();
    } else if (drawing_roi) {
        auto [ix, iy] = w2i(e->position().x(), e->position().y());
        double cx_end = std::clamp(ix, 0.0, (double)img_w);
        double cy_end = std::clamp(iy, 0.0, (double)img_h);
        double x0 = std::min(draw_start_x, cx_end), x1 = std::max(draw_start_x, cx_end);
        double y0 = std::min(draw_start_y, cy_end), y1 = std::max(draw_start_y, cy_end);
        template_roi.cx = 0.5 * (x0 + x1);
        template_roi.cy = 0.5 * (y0 + y1);
        template_roi.w = std::max(2.0, x1 - x0);
        template_roi.h = std::max(2.0, y1 - y0);
        template_roi.angle = 0.0;
        update();
    }
}

void Canvas::mouseReleaseEvent(QMouseEvent*) {
    panning = false;
    if (dragging) { dragging = false; emit roiChanged(); }
    if (drawing_roi) {
        drawing_roi = false;
        template_roi.w = std::max(10.0, template_roi.w);
        template_roi.h = std::max(10.0, template_roi.h);
        emit roiChanged();
        update();
    }
}
void Canvas::wheelEvent(QWheelEvent* e) {
    if (!hasImage) return;
    const double factor = (e->angleDelta().y() > 0) ? 1.15 : 1.0 / 1.15;
    const double mx = e->position().x(), my = e->position().y();
    auto [ix, iy] = w2i(mx, my);
    scale = std::max(0.02, std::min(50.0, scale * factor));
    ox = mx - ix * scale; oy = my - iy * scale; update();
}