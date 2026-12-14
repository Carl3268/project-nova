// SPDX-License-Identifier: MIT
#pragma once

#include "calibration.hpp"
#include "sorter.hpp"
#include <opencv2/core.hpp>
#include <string>
#include <chrono>

Scores classify(Model &model, const Routes &routes, const cv::Mat &input,
                float *features = nullptr);
cv::Mat webcam_crop(const cv::Mat &frame, int zoom);
enum class View { Live, Demo, Photo };
struct ResultView {
    const Gate *gate = nullptr;
    cv::Mat thumbnail;
    bool declined = false;
    bool learning = false, sample_failed = false, repeated = false;
};
cv::Mat camera_view(const cv::Mat &frame, const Routes &routes, const Scores &scores,
                    float threshold, View view, const Counts &counts, int step = 0,
                    const Calibration *profile = nullptr, int zoom = 0,
                    cv::Mat ui = {}, const ResultView &result = {});
void draw_preview(cv::Mat &ui, const cv::Mat &frame);

class WebcamSampler {
  public:
    using Clock = std::chrono::steady_clock;
    bool due(const cv::Mat &region, bool confirming, Clock::time_point now);
    void reset() { reference_.release(); }
  private:
    Clock::time_point last_{};
    cv::Mat reference_, thumbnail_;
};
