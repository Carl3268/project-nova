// SPDX-License-Identifier: MIT
#pragma once
#include <memory>

class Model {
  public:
    explicit Model(const char *path, int classes = 4);
    ~Model();
    Model(const Model &) = delete;
    Model &operator=(const Model &) = delete;
    static constexpr int feature_count=2432;
    bool has_features() const;
    // Returns the optional exercise-cover weight, independently of label order.
    float predict(const float *rgb, float *scores, float *features=nullptr);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
