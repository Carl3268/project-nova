// SPDX-License-Identifier: MIT
#include "vision.hpp"
#include <opencv2/imgcodecs.hpp>
#include <fstream>
#include <stdexcept>

namespace {
void check(bool value) {
    if (!value) throw std::runtime_error("Webcam replay failed");
}
}

int main() {
    std::ifstream labels("model/labels.txt"), bins("model/bins.txt");
    auto routes = Routes::read(labels,bins);
    Model model("model/model_unquant.tflite",routes.classes);
    check(model.has_features());
    const char *paths[] = {"nen_trong/fond-75.jpg", "but/commons-34.jpg",
                           "giay/trashnet-paper83.jpg", "vo/commons-206.jpg"};
    Calibration profile;
    profile.toggle();
    cv::Mat full(336,480,CV_8UC3,cv::Scalar(75,110,180));
    WebcamSampler sampler;
    const auto now = WebcamSampler::Clock::time_point{};
    using namespace std::chrono_literals;
    check(sampler.due(full,false,now));
    check(!sampler.due(full,true,now+90ms));
    check(!sampler.due(full,false,now+100ms));
    check(sampler.due(full,false,now+300ms));
    check(sampler.due(full,true,now+400ms));
    full.setTo(cv::Scalar(20,30,40));
    check(sampler.due(full,false,now+500ms));
    sampler.reset();
    check(sampler.due(full,false,now+510ms));
    check(webcam_crop(full,0).size()==cv::Size(336,336));
    check(webcam_crop(full,2).size()==cv::Size(168,168));
    for (int pass=0; pass<2; ++pass) {
        for (int i=0; i<4; ++i) {
            auto photo=cv::imread(std::string("du-lieu/test/")+paths[i]);
            auto region=webcam_crop(full,1);
            check(region.size()==cv::Size(224,224) && region.size()==photo.size());
            photo.copyTo(region);
            Calibration::Features f{};
            auto base=classify(model,routes,region,f.data());
            check(strongest(base).bin==i);
            auto scores=profile.adjust(f,base);
            auto ui=camera_view(region,routes,scores,.85f,View::Live,{},1,&profile,1);
            check(ui.size()==cv::Size(1000,610));
            if (!pass) {
                check(profile.step()==i);
                profile.capture(f);
            } else {
                check(scores[i]>.95f);
            }
        }
        if (!pass) {
            check(profile.paused() && profile.active());
            profile.capture({});
            check(!profile.paused());
        }
    }
}
