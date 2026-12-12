// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <istream>
#include <string>

using Scores = std::array<float, 4>;

struct Routes {
    std::array<std::string, 4> name; // Indexed by physical bin. Bin 0 means empty.
    std::array<int, 4> output_to_bin;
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
    int observe(Decision top); // Returns 1..3 only on the frame that requests one cycle.
    bool armed() const { return armed_; }
    int progress() const { return count_; }

  private:
    float threshold_;
    int stable_frames_, empty_frames_;
    bool armed_ = false;
    int previous_ = -1, count_ = 0;
};
