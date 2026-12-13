// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <istream>
#include <string>

using Scores = std::array<float, 5>;

struct Routes {
    std::array<std::string, 5> name; // 0 empty, 1..3 object classes, 4 reject.
    int classes = 4;
    std::array<int, 5> output_to_bin;
    static Routes read(std::istream &labels, std::istream &bin_map);
    Scores reorder(const Scores &model_scores) const;
};

struct Decision {
    int bin;
    float score;
};

Decision strongest(const Scores &scores);

class Gate {
  public:
    Gate(float threshold, int stable_frames, int empty_frames);
    int observe(Decision top); // Returns 1..3 only on the frame that accepts one item.
    void next() { armed_ = true; previous_ = -1; count_ = 0; }
    bool armed() const { return armed_; }
    int progress() const { return count_; }

  private:
    float threshold_;
    int stable_frames_, empty_frames_;
    bool armed_ = false;
    int previous_ = -1, count_ = 0;
};
