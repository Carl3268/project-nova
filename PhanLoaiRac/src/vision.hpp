// SPDX-License-Identifier: MIT
#pragma once

#include "model.hpp"
#include "sorter.hpp"
#include <opencv2/core.hpp>
#include <string>

Scores classify(Model &model, const Routes &routes, const cv::Mat &input);
cv::Mat camera_view(const cv::Mat &frame, const Routes &routes, const Scores &scores,
                    const std::string &status, bool hardware, const std::array<int, 4> &counts);
