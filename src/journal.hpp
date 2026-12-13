// SPDX-License-Identifier: MIT
#pragma once
#include "sorter.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>

void csv_text(std::ostream &out, const std::string &value);
enum class Run { Demo, Webcam, Timer, Sensor };
enum class Result { Complete, Rejected, Blocked, NoDrop, Timeout, SerialError, Interrupted };

// One record per outcome, independent of the webcam frame rate.
// Only a matching DONE finishes a hardware cycle.
class Session {
  public:
    Session(const Routes &routes, Run run, float threshold, int stable, int empty,
            const std::filesystem::path &directory = {});
    Session(const Session &) = delete;
    Session &operator=(const Session &) = delete;
    int observe(Decision top);
    void done(int bin);
    void stop(Result reason = Result::Interrupted);
    const Gate &gate() const { return gate_; }
    const std::array<int, 4> &counts() const { return counts_; }
    const std::filesystem::path &file() const { return file_; }

  private:
    struct Item {
        Decision top;
        std::chrono::system_clock::time_point when = std::chrono::system_clock::now();
        std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    };
    const Routes &routes_;
    Run run_;
    float threshold_;
    int stable_, empty_;
    Gate gate_;
    std::array<int, 4> counts_{};
    int index_ = 0, uncertain_ = 0, clear_ = 0;
    std::optional<Item> pending_, rejected_;
    std::filesystem::path file_;
    std::ofstream log_;
    void record(const Item &item, Result result);
};
