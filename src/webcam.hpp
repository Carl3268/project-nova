// SPDX-License-Identifier: MIT
#pragma once
#include "frame_worker.hpp"
#include "journal.hpp"

// Only the camera thread touches the session, profile and display state.
class Webcam {
  public:
    using Clock = WebcamSampler::Clock;
    Webcam(Model &model, const Routes &routes, Session &session, Calibration &profile)
        : session_(session), profile_(profile), worker_(model,routes) {
        view_.gate=&session_.gate();
    }
    const ResultView &view() const { return view_; }
    const Scores &scores() const { return scores_; }

    // Present the latest frame. A finished prediction contributes just one vote.
    bool update(const cv::Mat &region, Clock::time_point now) {
        submitted_=false;
        if (profile_.paused() || view_.learning) return false;
        auto ready=worker_.take();
        if (ready) apply(*ready,false);
        if (worker_.idle() && sampler_.due(region,session_.gate().verifying(),now))
            submitted_=worker_.submit(region);
        if (view_.declined && now>=noticeEnd_) {
            view_.declined=false;
            return true;
        }
        return ready.has_value();
    }

    void snapshot(const cv::Mat &region) {
        if (profile_.paused() || view_.learning || !session_.gate().armed()) return;
        // If the outstanding job belongs to an older preview, discard it.
        // The frame visible at the keypress is the only one allowed to vote.
        if (!submitted_) {
            worker_.take(true);
            worker_.submit(region);
        }
        auto shot=worker_.take(true);
        if (shot) apply(*shot,true);
        sampler_.reset();
        submitted_=false;
    }

    void calibrate(const cv::Mat &region) {
        if (!profile_.paused()) return;
        if (profile_.complete()) {
            profile_.capture({});
        } else {
            worker_.submit(region);
            profile_.capture(worker_.take(true).value().features);
        }
    }

    // V learns a view without adding a vote. Wait for Space so the sample
    // used to teach the profile is not immediately counted as a new item.
    void learn_notebook(const cv::Mat &region) {
        if (profile_.paused()) return;
        next();
        worker_.submit(region);
        auto shot=worker_.take(true).value();
        const int id=strongest(shot.scores).bin;
        view_.learning=true;
        view_.sample_failed=id<2 || id>4;
        if (!view_.sample_failed) view_.repeated=!profile_.remember(shot.features);
    }

    void next() {
        worker_.take(true);
        session_.next();
        sampler_.reset();
        scores_={};
        view_.thumbnail.release();
        view_.learning=view_.sample_failed=view_.repeated=false;
        view_.declined=false;
        submitted_=false;
    }

  private:
    void apply(const FrameWorker::Reading &frame, bool snapshot) {
        scores_=profile_.adjust(frame.features,frame.scores);
        if (session_.observe_camera(scores_,snapshot)) {
            cv::resize(frame.image,view_.thumbnail,{80,80},0,0,cv::INTER_AREA);
            view_.declined=false;
        } else if (snapshot) {
            view_.declined=true;
            noticeEnd_=Clock::now()+std::chrono::milliseconds(1200);
        }
    }
    Session &session_;
    Calibration &profile_;
    FrameWorker worker_;
    WebcamSampler sampler_;
    Clock::time_point noticeEnd_{};
    bool submitted_=false;
    ResultView view_;
    Scores scores_{};
};
