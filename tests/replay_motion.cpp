// SPDX-License-Identifier: MIT
// Offline comparison on short perturbations of labeled images. This deliberately
// bypasses the camera clock: both gates see the same eight new predictions.
#include "vision.hpp"
#include "journal.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace fs = std::filesystem;

static cv::Mat jitter(const cv::Mat &square, int i) {
    constexpr double angle[] = {0,-3,-2,1,2,3,1,0,-1};
    auto matrix=cv::getRotationMatrix2D({111.5f,111.5f},angle[i],1.+.02*(i%3));
    matrix.at<double>(0,2)+=(i*5)%9-4;
    matrix.at<double>(1,2)+=(i*3)%7-3;
    cv::Mat frame;
    cv::warpAffine(square,frame,matrix,{224,224},cv::INTER_LINEAR,cv::BORDER_REFLECT_101);
    frame.convertTo(frame,-1,1.,4*((i%3)-1));
    return frame;
}

int main(int argc, char **argv) {
    cv::setNumThreads(1);
    std::ifstream labels("model/labels.txt"), bins("model/bins.txt");
    const auto routes=Routes::read(labels,bins);
    if (argc<2 || routes.classes!=8 || !fs::exists("model/cover.bin")) return 1;
    Model model("model/model_unquant.tflite",routes.classes);
    std::cout<<"bo,tep,nhan_that,chot_1.10,khung_1.10,chot_1.11,khung_1.11\n";
    for (int arg=1; arg<argc; ++arg) {
        const fs::path dir=argv[arg];
        if (!fs::is_directory(dir)) return 2;
        for (int id=0; id<routes.classes; ++id) {
            auto folder=dir/routes.name[id];
            if (!fs::is_directory(folder)) continue;
            std::vector<fs::path> paths;
            for (auto &entry : fs::directory_iterator(folder))
                if (entry.is_regular_file()) paths.push_back(entry.path());
            std::sort(paths.begin(),paths.end());
            for (const auto &path : paths) {
                auto original=cv::imread(path.string());
                if (original.empty()) return 3;
                cv::Mat square;
                cv::resize(webcam_crop(original,0),square,{224,224});
                Gate old(.85f,6,4,true,4), current(.85f,6,4,true,4);
                old.next();
                current.next();
                int old_at=0, now_at=0;
                for (int i=1; i<=8 && (!old_at || !now_at); ++i) {
                    cv::Mat rgb, input;
                    cv::cvtColor(jitter(square,i),rgb,cv::COLOR_BGR2RGB);
                    rgb.convertTo(input,CV_32FC3,1./127.5,-1.);
                    Scores raw{};
                    const float weight=model.predict(input.ptr<float>(),raw.data());
                    auto scores=routes.reorder(raw,weight);
                    if (!old_at && old.observe(strongest(routes.reorder(raw)))) old_at=i;
                    if (!now_at && current.vote(scores,.75f)) now_at=i;
                }
                csv_text(std::cout,dir.filename().string());
                std::cout<<',';
                csv_text(std::cout,path.lexically_relative(dir).generic_string());
                std::cout<<','<<routes.name[id]<<','
                         <<(old_at?routes.name[old.confirmed().bin]:"bo_qua")<<','<<old_at<<','
                         <<(now_at?routes.name[current.confirmed().bin]:"bo_qua")<<','<<now_at<<'\n';
            }
        }
    }
}
