// SPDX-License-Identifier: MIT
#pragma once
#include <memory>

class Model {
  public:
    explicit Model(const char *path, int classes = 4);
    ~Model();
    Model(const Model &) = delete;
    Model &operator=(const Model &) = delete;
    void predict(const float *rgb, float *scores);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
