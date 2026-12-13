// SPDX-License-Identifier: MIT
#pragma once

#include "calibration.hpp"
#include "sorter.hpp"
#include <opencv2/core.hpp>
#include <string>

Scores classify(Model &model, const Routes &routes, const cv::Mat &input,
                float *features = nullptr);
cv::Mat webcam_crop(const cv::Mat &frame, int zoom);
enum class View { Live, Demo, Photo };
cv::Mat camera_view(const cv::Mat &frame, const Routes &routes, const Scores &scores,
                    float threshold, View view, const std::array<int, 4> &counts, int step = 0,
                    const Calibration *profile = nullptr, int zoom = 0);
