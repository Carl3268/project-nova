// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <istream>
#include <string>

using Scores = std::array<float, 7>;

struct Routes {
    std::array<std::string, 7> name; // 0 empty, 1..3 object classes, 4..6 hidden.
    int classes = 4;
    std::array<int, 7> output_to_bin;
    static Routes read(std::istream &labels, std::istream &bin_map);
    Scores reorder(const Scores &model_scores) const;
};

struct Decision {
    int bin;
    float score;
};

inline bool visible_class(int id) { return id >= 1 && id <= 3; }
Decision strongest(const Scores &scores);

class Gate {
  public:
    Gate(float threshold, int stable_frames, int empty_frames, bool adaptive = false);
    // A snapshot is a deliberate single-frame decision. It never bypasses
    // the threshold or reopens a locked item.
    int observe(Decision top, bool snapshot = false);
    void next() { armed_ = true; confirmed_ = {}; reset_streak(); }
    bool armed() const { return armed_; }
    int progress() const { return count_; }
    int required() const;
    Decision confirmed() const { return confirmed_; }

  private:
    void reset_streak();
    float threshold_;
    int stable_frames_, empty_frames_;
    bool adaptive_, armed_ = false, strong_ = true;
    int previous_ = -1, count_ = 0;
    double sum_ = 0;
    Decision confirmed_{};
};
