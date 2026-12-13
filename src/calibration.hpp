// SPDX-License-Identifier: MIT
#pragma once
#include "model.hpp"
#include "sorter.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

// A profile contains only four unit vectors. Nothing is written to disk.
class Calibration {
  public:
    using Features = std::array<float, Model::feature_count>;
    bool active() const { return ready_; }
    bool paused() const { return step_ >= 0; }
    bool duplicate() const { return duplicate_; }
    int step() const { return step_; }
    void toggle() {
        pending_ = {};
        step_ = paused() ? -1 : 0;
        duplicate_ = false;
    }
    void reset() {
        step_ = -1;
        ready_ = duplicate_ = false;
        pending_ = {};
        samples_ = {};
    }
    // Steps 0..3 capture background, pen, paper, notebook in display order.
    // Step 4 waits for the user to remove the last sample before counting.
    void capture(const Features &features) {
        if (!paused()) return;
        if (step_ == 4) {
            toggle();
            return;
        }
        for (int i=0; i<step_; ++i) {
            if (similarity(features, pending_[i]) > .985f) {
                duplicate_ = true;
                return;
            }
        }
        duplicate_ = false;
        pending_[step_] = features;
        if (++step_ == 4) {
            samples_ = pending_;
            ready_ = true;
        }
    }
    Scores adjust(const Features &features, Scores scores) const {
        if (!ready_ || paused()) return scores;
        std::array<float,4> local{};
        for (int i=0; i<4; ++i) local[i] = similarity(features,samples_[i]);
        auto best = std::max_element(local.begin(),local.end());
        float peak = *best, second = -1.f;
        for (auto it=local.begin(); it!=local.end(); ++it)
            if (it!=best) second=std::max(second,*it);
        // A remote or ambiguous match cannot override the global classifier.
        // Require a closer match before suppressing an object as background.
        float floor = best == local.begin() ? .90f : .78f;
        float strength = std::clamp((peak-floor)/(.975f-floor),0.f,1.f)
                       * std::clamp((peak-second-.012f)/.045f,0.f,1.f);
        if (strength <= 0.f) return scores;
        float total=0;
        for (auto &p : local) {
            p=std::exp(65.f*(p-peak));
            total+=p;
        }
        for (auto &p : scores) p*=1.f-strength;
        for (int i=0; i<4; ++i) scores[i]+=strength*local[i]/total;
        return scores;
    }
  private:
    static float similarity(const Features &x, const Features &y) {
        return std::inner_product(x.begin(),x.end(),y.begin(),0.f);
    }
    std::array<Features,4> samples_{}, pending_{};
    int step_ = -1;
    bool ready_ = false, duplicate_ = false;
};
