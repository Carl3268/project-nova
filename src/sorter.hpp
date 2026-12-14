// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <istream>
#include <string>

constexpr int max_classes = 8;
constexpr int max_objects = 4;
using Scores = std::array<float, max_classes>;
using Counts = std::array<int, max_objects + 1>;

struct Routes {
    std::array<std::string, max_classes> name; // 0 empty, visible objects, hidden classes.
    int classes = 4;
    std::array<int, max_classes> output_to_bin;
    // Older models reserve bin 4 for rejection, not books.
    int objects() const { return classes == 8 ? 4 : 3; }
    bool visible(int id) const { return id >= 1 && id <= objects(); }
    int demo_frames() const { return 2 * objects() + 1; }
    static Routes read(std::istream &labels, std::istream &bin_map);
    Scores reorder(const Scores &model_scores, float cover = 0.f) const;
};

struct Decision {
    int bin;
    float score;
};

Decision strongest(const Scores &scores);

class Gate {
  public:
    Gate(float threshold, int stable_frames, int empty_frames, bool adaptive = false, int objects = 3);
    // A snapshot is a deliberate single-frame decision. It never bypasses
    // the threshold or reopens a locked item.
    int observe(Decision top, bool snapshot = false);
    // Webcam only. Replace the display scores with the evidence used to vote.
    int vote(Scores &scores, float minimum);
    bool verifying() const { return count_ > 0 && (!voting_ || count_ < window); }
    bool averaging() const { return voting_; }
    void next() { armed_ = true; confirmed_ = {}; reset_streak(); }
    float single_threshold() const { return threshold_; }
    bool armed() const { return armed_; }
    int progress() const { return count_; }
    int required() const;
    Decision confirmed() const { return confirmed_; }

  private:
    void reset_streak();
    static constexpr int window = 6;
    std::array<Scores, window> recent_{};
    bool voting_ = false;
    float threshold_;
    int stable_frames_, empty_frames_, objects_;
    bool adaptive_, armed_ = false, strong_ = true;
    int previous_ = -1, count_ = 0;
    double sum_ = 0;
    Decision confirmed_{};
};
