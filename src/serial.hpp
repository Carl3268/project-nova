// SPDX-License-Identifier: MIT
#pragma once
#include <chrono>
#include <memory>
#include <string>
#include <stdexcept>

struct BoardFault : std::runtime_error {
    enum Code { Blocked, NoDrop, Timeout };
    Code code;
    BoardFault(Code reason, const char *message) : std::runtime_error(message), code(reason) {}
};

class Board {
  public:
    explicit Board(const std::string &port);
    ~Board();
    Board(const Board &) = delete;
    Board &operator=(const Board &) = delete;
    bool sensor() const { return sensor_; }
    bool busy() const { return pending_ != 0; }
    void start(int bin);
    int poll(); // Completed bin, or zero. A disconnection or timeout throws.
  private:
    struct Port;
    std::unique_ptr<Port> port_;
    std::string partial_;
    bool sensor_ = false;
    int pending_ = 0;
    std::chrono::steady_clock::time_point deadline_;
    bool next_line(std::string &line);
};
