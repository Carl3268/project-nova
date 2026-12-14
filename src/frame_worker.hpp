// SPDX-License-Identifier: MIT
#pragma once
#include "vision.hpp"
#include <opencv2/imgproc.hpp>
#include <condition_variable>
#include <exception>
#include <mutex>
#include <optional>
#include <thread>

// Exactly one image in flight. The camera keeps refreshing, never queues
// stale images, and owns all decisions, calibration and journal writes.
class FrameWorker {
  public:
    struct Reading {
        cv::Mat image;
        Scores scores{};
        Calibration::Features features{};
    };

    FrameWorker(Model &model, const Routes &routes)
        : model_(model), routes_(routes), thread_(&FrameWorker::run,this) {}
    ~FrameWorker() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_=true;
        }
        changed_.notify_one();
        thread_.join();
    }

    bool idle() {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_==State::Idle;
    }
    bool submit(const cv::Mat &square) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (state_!=State::Idle) return false;
        // Own a copy of precisely the square seen by the model, not the
        // capture driver's buffer which may be reused on the next read.
        cv::resize(square,reading_.image,{224,224},0,0,cv::INTER_LINEAR);
        state_=State::Running;
        changed_.notify_one();
        return true;
    }
    std::optional<Reading> take(bool wait=false) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (wait) changed_.wait(lock,[this]{ return state_!=State::Running; });
        if (state_!=State::Ready) return {};
        if (error_) std::rethrow_exception(error_);
        state_=State::Idle;
        return std::move(reading_);
    }

  private:
    enum class State { Idle, Running, Ready };
    void run() {
        std::unique_lock<std::mutex> lock(mutex_);
        while (true) {
            changed_.wait(lock,[this]{ return stop_ || state_==State::Running; });
            if (stop_) return;
            lock.unlock();
            try {
                reading_.scores=classify(model_,routes_,reading_.image,reading_.features.data());
            } catch (...) {
                error_=std::current_exception();
            }
            lock.lock();
            state_=State::Ready;
            changed_.notify_one();
        }
    }
    Model &model_;
    const Routes &routes_;
    std::mutex mutex_;
    std::condition_variable changed_;
    State state_=State::Idle;
    bool stop_=false;
    Reading reading_;
    std::exception_ptr error_;
    std::thread thread_;
};
