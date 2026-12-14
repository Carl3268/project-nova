// SPDX-License-Identifier: MIT
#include "webcam.hpp"
#include <opencv2/imgcodecs.hpp>
#include <fstream>
#include <stdexcept>
#include <vector>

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
    std::vector<unsigned char> webp;
    const auto source=cv::imread("du-lieu/test/vo/commons-206.jpg");
    check(cv::imencode(".webp",source,webp,{cv::IMWRITE_WEBP_QUALITY,101}));
    auto decoded=cv::imdecode(webp,cv::IMREAD_COLOR);
    check(!decoded.empty() && cv::norm(decoded,source)==0);
    const char *paths[] = {"nen_trong/fond-75.jpg", "but/commons-34.jpg",
                           "giay/trashnet-paper83.jpg", "vo/commons-206.jpg", "sach/book-0.jpg"};
    check(routes.objects()==4 && routes.name[4]=="sach");
    Calibration profile(routes.objects());
    profile.toggle();
    cv::Mat full(336,480,CV_8UC3,cv::Scalar(75,110,180));
    WebcamSampler sampler;
    const auto now = WebcamSampler::Clock::time_point{};
    using namespace std::chrono_literals;
    check(sampler.due(full,false,now));
    check(!sampler.due(full,true,now+59ms));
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
        for (int i=0; i<profile.size(); ++i) {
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
            check(profile.paused() && !profile.active());
            profile.capture({});
            check(!profile.paused() && profile.active());
        }
    }

    cv::Mat pen=cv::imread(std::string("du-lieu/test/")+paths[1]);
    cv::Mat sheet=cv::imread(std::string("du-lieu/test/")+paths[2]);
    cv::Mat blank=cv::imread(std::string("du-lieu/test/")+paths[0]);
    {
        FrameWorker worker(model,routes);
        auto buffer=pen.clone();
        check(worker.submit(buffer));
        sheet.copyTo(buffer);
        check(!worker.submit(sheet)); // neither queue nor overwrite the first image
        auto sample=worker.take(true);
        check(sample && strongest(sample->scores).bin==1 && cv::norm(sample->image,pen)==0);
        check(worker.idle() && !worker.take());
    }
    profile.reset();
    Session session(routes,Run::Webcam,.85f,6,4,{},true,.75f);
    Webcam stream(model,routes,session,profile);
    stream.update(pen,now);
    stream.update(sheet,now+1ms);
    stream.snapshot(sheet); // Enter must not accept a pending pen prediction.
    check(session.gate().confirmed().bin==2 && session.counts()[2]==1);
    check(stream.view().thumbnail.size()==cv::Size(80,80));
    stream.snapshot(pen);
    check(!session.counts()[1] && session.counts()[2]==1);
    stream.next();
    check(stream.view().thumbnail.empty());
    stream.snapshot(blank);
    check(stream.view().declined && session.gate().armed());
    stream.update(pen,now+1s);
    stream.next(); // discard an outstanding prediction before a scene change
    check(!session.gate().progress() && !session.gate().confirmed().bin);
    for (int i=0;i<8;++i) {
        auto time=now+(i+2)*1s;
        const auto &sample=(i<4)?pen:blank;
        stream.update(sample,time);
        auto deadline=Webcam::Clock::now()+15s;
        while (!stream.update(sample,time)) {
            check(Webcam::Clock::now()<deadline);
            std::this_thread::sleep_for(2ms);
        }
        check(session.gate().confirmed().bin==(i<3?0:1));
        check(session.gate().armed()==(i<3 || i==7));
    }
    check(session.counts()[1]==1 && !stream.view().thumbnail.empty());
    auto ui=camera_view(blank,routes,stream.scores(),.85f,View::Live,session.counts(),
                        0,&profile,1,{},stream.view());
    check(cv::norm(ui(cv::Rect(546,104,80,80)),stream.view().thumbnail)==0);
    stream.next();
    profile.toggle();
    stream.calibrate(blank);
    check(profile.step()==1 && !session.gate().progress());
    for (int i=1;i<profile.size();++i)
        stream.calibrate(cv::imread(std::string("du-lieu/test/")+paths[i]));
    check(profile.complete() && !profile.active());
    auto done=camera_view(blank,routes,stream.scores(),.85f,View::Live,session.counts(),
                          0,&profile,1,{},stream.view());
    check(done.size()==ui.size());
    stream.calibrate(blank);
    check(!profile.paused() && profile.active());
    auto book=cv::imread(std::string("du-lieu/test/")+paths[4]);
    stream.update(pen,now+12s);
    stream.update(book,now+12001ms);
    stream.snapshot(book);
    check(session.gate().confirmed().bin==4 && session.counts()[4]==1);
    stream.snapshot(book);
    check(session.counts()[4]==1 && !session.counts()[3]);

    profile.reset();
    stream.learn_notebook(blank);
    check(stream.view().learning && stream.view().sample_failed && !profile.notebooks());
    stream.learn_notebook(cv::imread(std::string("du-lieu/test/")+paths[3]));
    check(stream.view().learning && !stream.view().sample_failed && profile.notebooks()==1);
    const auto notebook=cv::imread(std::string("du-lieu/test/")+paths[3]);
    stream.learn_notebook(notebook);
    check(stream.view().repeated && profile.notebooks()==1);
    check(!stream.update(book,now+15s));
    stream.snapshot(book);
    check(!session.gate().confirmed().bin && !session.counts()[3]);
    auto learn=camera_view(book,routes,stream.scores(),.75f,View::Live,session.counts(),
                           0,&profile,1,{},stream.view());
    check(learn.size()==ui.size());
    stream.next();
    check(!stream.view().learning && !stream.view().repeated && session.gate().armed());
    stream.snapshot(book);
    check(session.gate().confirmed().bin==4 && session.counts()[4]==2);
}
