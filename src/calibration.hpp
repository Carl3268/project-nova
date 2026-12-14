// SPDX-License-Identifier: MIT
#pragma once
#include "model.hpp"
#include "sorter.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <stdexcept>

// Room calibration and up to three recent notebook views stay in RAM.
class Calibration {
  public:
    using Features = std::array<float, Model::feature_count>;
    explicit Calibration(int objects = 3) : size_(objects+1) {
        if (objects < 1 || objects > max_objects)
            throw std::invalid_argument("Sai so mau hieu chinh.");
    }
    int size() const { return size_; }
    bool complete() const { return step_ == size_; }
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
        notebook_ = {};
        used_ = cursor_ = 0;
    }
    // Capture background and each visible class in display order, then
    // wait for the user to remove the last sample before counting.
    void capture(const Features &features) {
        if (!paused()) return;
        if (complete()) {
            // Space commits the five samples. Until then C can still cancel.
            samples_ = pending_;
            ready_ = true;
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
        pending_[step_++] = features;
    }
    int notebooks() const { return used_; }
    bool remember(const Features &features) {
        // Key repeat must not evict distinct views of the same notebook.
        for (int i=0; i<used_; ++i)
            if (similarity(features,notebook_[i]) > .985f) return false;
        notebook_[cursor_] = features;
        cursor_ = (cursor_+1) % capacity;
        used_ = std::min(capacity,used_+1);
        return true;
    }
    Scores adjust(const Features &features, Scores scores) const {
        scores = adjust_room(features,scores);
        if (!used_ || paused()) return scores;
        int id = static_cast<int>(std::max_element(scores.begin(),scores.end())-scores.begin());
        if (size_!=5 || id<2 || id>4) return scores;
        float match=0.f;
        for (int i=0; i<used_; ++i)
            match=std::max(match,similarity(features,notebook_[i]));
        if (match <= .80f) return scores;
        if (ready_ && id!=3 && similarity(features,samples_[id]) >= match-.015f) return scores;
        const float weight = std::clamp((match-.80f)/.10f,0.f,.97f);
        scores[3] += weight*(scores[2]+scores[4]);
        scores[2] *= 1.f-weight;
        scores[4] *= 1.f-weight;
        return scores;
    }
  private:
    Scores adjust_room(const Features &features, Scores scores) const {
        if (!ready_ || paused()) return scores;
        std::array<float,max_objects+1> local{};
        auto end = local.begin() + size_;
        for (int i=0; i<size_; ++i) local[i] = similarity(features,samples_[i]);
        auto best = std::max_element(local.begin(),end);
        float peak = *best, second = -1.f;
        for (auto it=local.begin(); it!=end; ++it)
            if (it!=best) second=std::max(second,*it);
        // A remote or ambiguous match cannot override the global classifier.
        // Require a closer match before suppressing an object as background.
        float floor = best == local.begin() ? .90f : .78f;
        float strength = std::clamp((peak-floor)/(.975f-floor),0.f,1.f)
                       * std::clamp((peak-second-.012f)/.045f,0.f,1.f);
        if (strength <= 0.f) return scores;
        float total=0;
        for (int i=0; i<size_; ++i) {
            auto &p = local[i];
            p=std::exp(65.f*(p-peak));
            total+=p;
        }
        for (auto &p : scores) p*=1.f-strength;
        for (int i=0; i<size_; ++i) scores[i]+=strength*local[i]/total;
        return scores;
    }
    static float similarity(const Features &x, const Features &y) {
        return std::inner_product(x.begin(),x.end(),y.begin(),0.f);
    }
    std::array<Features,max_objects+1> samples_{}, pending_{};
    static constexpr int capacity=3;
    std::array<Features,capacity> notebook_{};
    int used_=0, cursor_=0;
    int size_;
    int step_ = -1;
    bool ready_ = false, duplicate_ = false;
};
