// SPDX-License-Identifier: MIT
#include "vision.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
cv::Rect center_square(const cv::Mat &frame) {
    int side = std::min(frame.cols, frame.rows);
    return {(frame.cols - side) / 2, (frame.rows - side) / 2, side, side};
}
void label(cv::Mat &canvas, const std::string &s, int x, int y, double size, cv::Scalar color,
           int weight = 1) {
    cv::putText(canvas, s, {x, y}, cv::FONT_HERSHEY_SIMPLEX, size, color, weight, cv::LINE_AA);
}
} // namespace

Scores classify(Model &model, const Routes &routes, const cv::Mat &input) {
    if (input.empty() || input.type() != CV_8UC3)
        throw std::runtime_error("Can anh mau BGR 8-bit.");
    cv::Mat square, rgb;
    cv::resize(input(center_square(input)), square, {224, 224}, 0, 0, cv::INTER_LINEAR);
    cv::cvtColor(square, rgb, cv::COLOR_BGR2RGB);
    cv::Mat normalized;
    rgb.convertTo(normalized, CV_32FC3, 1.0 / 127.5, -1.0);
    Scores raw{};
    model.predict(normalized.ptr<float>(), raw.data());
    return routes.reorder(raw);
}

cv::Mat camera_view(const cv::Mat &frame, const Routes &routes, const Scores &scores,
                    const std::string &status, bool hardware, const std::array<int, 4> &counts) {
    cv::Mat view(540, 980, CV_8UC3, cv::Scalar(242, 245, 244));
    const cv::Scalar ink(44, 47, 31), green(91, 118, 23), muted(95, 100, 89);
    label(view, "Phan loai rac", 22, 42, 1.03, ink, 2);
    label(view, hardware ? "Arduino / USB" : "Mo phong", 662, 39, .62, green, 2);
    double scale = std::min(610.0 / frame.cols, 405.0 / frame.rows);
    cv::Mat small;
    cv::resize(frame, small, {}, scale, scale);
    int left = 22 + (610 - small.cols) / 2, top = 63 + (405 - small.rows) / 2;
    cv::rectangle(view, {22, 63, 610, 405}, ink, cv::FILLED);
    small.copyTo(view(cv::Rect(left, top, small.cols, small.rows)));
    const auto roi = center_square(frame);
    int side = std::max(1, static_cast<int>(std::round(roi.width * scale)) - 2);
    cv::rectangle(view,
                  {left + static_cast<int>(roi.x * scale) + 1,
                   top + static_cast<int>(roi.y * scale) + 1, side, side},
                  cv::Scalar(133, 234, 179), 2);
    label(view, "Diem cua mo hinh", 655, 96, .62, ink, 2);
    for (int i = 0; i < routes.classes; ++i) {
        int bin = i == 4 ? 4 : (i + 1) % 4, y = 140 + i * 60;
        auto name = routes.name[bin];
        std::replace(name.begin(), name.end(), '_', ' ');
        if (name.size() > 23)
            name = name.substr(0, 20) + "...";
        label(view, name, 655, y, .53, ink);
        std::ostringstream percent;
        percent << std::fixed << std::setprecision(1) << scores[bin] * 100 << "%";
        label(view, percent.str(), 902, y, .45, muted);
        cv::rectangle(view, {655, y + 12, 289, 8}, cv::Scalar(215, 222, 216), cv::FILLED);
        int width = std::clamp(static_cast<int>(scores[bin] * 289), 0, 289);
        if (width > 0)
            cv::rectangle(view, {655, y + 12, width, 8}, green, cv::FILLED);
    }
    label(view, "So chu ky / thung 1 - 2 - 3", 655, 422, .48, muted);
    label(view,
          std::to_string(counts[1]) + "  /  " + std::to_string(counts[2]) + "  /  " +
              std::to_string(counts[3]),
          655, 458, .8, ink, 2);
    label(view, status, 22, 508, .62, ink, 2);
    label(view, "Q / Esc  Thoat", 790, 508, .52, muted);
    return view;
}
