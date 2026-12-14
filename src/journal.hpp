// SPDX-License-Identifier: MIT
#pragma once
#include "sorter.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>

void csv_text(std::ostream &out, const std::string &value);
enum class Run { Demo, Webcam, Image };

// One record per outcome, independent of the webcam frame rate.
class Session {
  public:
    Session(const Routes &routes, Run run, float threshold, int stable, int empty,
            const std::filesystem::path &directory = {}, bool adaptive = false, float mean_threshold = 0.f);
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;
    int observe(Decision top, bool snapshot = false);
    int observe_camera(Scores &scores, bool snapshot);
    float camera_threshold() const { return mean_ > 0 ? mean_ : threshold_; }
    void next();
    void stop();
    const Gate &gate() const { return gate_; }
    const Counts &counts() const { return counts_; }
    const std::filesystem::path &file() const { return file_; }

  private:
    struct Item {
        Decision top;
        std::chrono::system_clock::time_point when = std::chrono::system_clock::now();
    };
    const Routes &routes_;
    Run run_;
    float threshold_, mean_;
    int stable_, empty_;
    Gate gate_;
    Counts counts_{};
    int index_ = 0, uncertain_ = 0, clear_ = 0;
    std::optional<Item> rejected_;
    std::filesystem::path file_;
    std::ofstream log_;
    int finish(Decision top, bool snapshot, bool ready, int bin);
    void record(const Item &item, const char *result, float limit);
};
