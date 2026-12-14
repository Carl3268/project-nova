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
            const std::filesystem::path &directory = {}, bool adaptive = false);
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;
    int observe(Decision top, bool snapshot = false);
    void next();
    void stop();
    const Gate &gate() const { return gate_; }
    const std::array<int, 4> &counts() const { return counts_; }
    const std::filesystem::path &file() const { return file_; }

  private:
    struct Item {
        Decision top;
        std::chrono::system_clock::time_point when = std::chrono::system_clock::now();
    };
    const Routes &routes_;
    Run run_;
    float threshold_;
    int stable_, empty_;
    Gate gate_;
    std::array<int, 4> counts_{};
    int index_ = 0, uncertain_ = 0, clear_ = 0;
    std::optional<Item> rejected_;
    std::filesystem::path file_;
    std::ofstream log_;
    void record(const Item &item, const char *result);
};
