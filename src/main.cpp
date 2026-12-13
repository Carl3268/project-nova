// SPDX-License-Identifier: MIT
#include "vision.hpp"
#include "serial.hpp"
#include "journal.hpp"
#include "log_path.hpp"
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;
enum class Mode { Camera, Image, Demo, Evaluate };
struct Options {
    Mode mode = Mode::Camera;
    fs::path model_dir = "model", input, log_dir;
    std::string port;
    int camera = 0, stable = 8, empty = 6;
    float threshold = .85f;
    bool show = false, csv = false;
};

void help() {
    std::cout << "phanloairac --collect DIR [camera_index]\n"
                 "phanloairac [--camera N] [--port COM3] [--model DIR]\n"
                 "phanloairac --image FILE | --demo [--show] | --eval DIR [--csv]\n"
                 "  --log          save demo/webcam cycles to Documents/NOVA/Nhat-ky (Windows) or nhat-ky\n"
                 "  --log-dir DIR  use a custom parent directory for each new session instead\n"
                 "  --csv          one row for each evaluated image, written to stdout\n"
                 "  --threshold P  confidence in (0.5,1], default 0.85\n"
                 "  --stable N     consecutive object frames, default 8\n"
                 "  --empty N      consecutive empty frames, default 6\n"
                 "  Default: webcam + simulated bins. Q/Esc closes the camera window.\n";
}

int integer(const std::string &s) {
    size_t used = 0;
    int v = std::stoi(s, &used);
    if (used != s.size() || v < 0 || v > 10000)
        throw std::invalid_argument("So nguyen nam ngoai 0..10000.");
    return v;
}

Options options(int argc, char **argv) {
    Options o;
    bool source = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto value = [&]() -> std::string {
            if (i + 1 >= argc)
                throw std::invalid_argument("Thieu gia tri cho " + arg);
            return argv[++i];
        };
        if (arg == "--camera" || arg == "--image" || arg == "--eval" || arg == "--demo") {
            if (source)
                throw std::invalid_argument("Chi chon mot nguon hinh anh.");
            source = true;
            if (arg == "--camera")
                o.camera = integer(value());
            else if (arg == "--demo")
                o.mode = Mode::Demo;
            else {
                o.mode = arg == "--image" ? Mode::Image : Mode::Evaluate;
                o.input = value();
            }
        } else if (arg == "--show")
            o.show = true;
        else if (arg == "--csv")
            o.csv = true;
        else if (arg == "--log" || arg == "--log-dir") {
            if (!o.log_dir.empty())
                throw std::invalid_argument("Chi chon mot noi ghi CSV.");
            o.log_dir = arg == "--log" ? default_log_dir() : fs::path(value());
            if (o.log_dir.empty()) throw std::invalid_argument("Thieu thu muc ghi CSV.");
        } else if (arg == "--port") {
            o.port = value();
            if (o.port.empty())
                throw std::invalid_argument("Cong serial trong.");
        } else if (arg == "--model")
            o.model_dir = value();
        else if (arg == "--stable")
            o.stable = integer(value());
        else if (arg == "--empty")
            o.empty = integer(value());
        else if (arg == "--threshold") {
            auto s = value();
            size_t used = 0;
            o.threshold = std::stof(s, &used);
            if (used != s.size())
                throw std::invalid_argument("threshold khong hop le.");
        } else
            throw std::invalid_argument("Tuy chon khong hop le: " + arg);
    }
    if (!o.log_dir.empty() && o.mode != Mode::Camera && o.mode != Mode::Demo)
        throw std::invalid_argument("--log / --log-dir chi dung voi webcam hoac demo.");
    if (o.show && o.mode != Mode::Demo)
        throw std::invalid_argument("--show dung cung --demo.");
    if (o.csv && o.mode != Mode::Evaluate)
        throw std::invalid_argument("--csv dung cung --eval DIR.");
    if (!o.port.empty() && o.mode != Mode::Camera)
        throw std::invalid_argument("Chi che do webcam truc tiep moi chap nhan --port.");
    return o;
}

Scores photo(Model &model, const Routes &routes, const fs::path &file) {
    auto mat = cv::imread(file.string(), cv::IMREAD_COLOR);
    if (mat.empty())
        throw std::runtime_error("Khong doc duoc anh: " + file.string());
    return classify(model, routes, mat);
}

int demo(Model &model, const Routes &routes, const Options &o) {
    auto file = o.model_dir / "demo.txt";
    std::ifstream list(file);
    if (!list)
        throw std::runtime_error("Khong tim thay " + file.string());
    std::cout << "Demo dung diem AI tu anh tinh; moi anh duoc giu qua nhieu khung.\n";
    int total = 0;
    Session session(routes, Run::Demo, o.threshold, o.stable, o.empty, o.log_dir);
    const std::string title = "Phan loai rac - Demo";
    if (o.show)
        cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
    for (int i = 0; i < 7; ++i) {
        const int expected = i % 2 == 0 ? 0 : (i + 1) / 2;
        std::string relative;
        if (!std::getline(list, relative))
            throw std::runtime_error("demo.txt can dung 7 duong dan.");
        if (!relative.empty() && relative.back() == '\r')
            relative.pop_back();
        auto path = o.model_dir / relative;
        auto frame = cv::imread(path.string(), cv::IMREAD_COLOR);
        if (frame.empty())
            throw std::runtime_error("Khong doc duoc anh demo: " + path.string());
        auto scores = classify(model, routes, frame);
        auto best = strongest(scores);
        std::cout << routes.name[best.bin] << " " << std::fixed << std::setprecision(1)
                  << best.score * 100 << "%";
        int actions = 0;
        for (int j = 0; j < std::max(o.empty, o.stable) + 3; ++j) {
            int bin = session.observe(best);
            if (bin) {
                ++actions;
                ++total;
                std::cout << " -> thung " << bin;
            }
            if (o.show) {
                std::string status = "Anh mau / ";
                if (actions)
                    status += "Da chon thung " + std::to_string(best.bin);
                else
                    status += session.gate().armed() ? "San sang nhan vat" : "Cho khay trong";
                cv::imshow(title, camera_view(frame, routes, scores, status, false, session.counts()));
                int key = cv::waitKey(105) & 255;
                if (key == 'q' || key == 'Q' || key == 27 ||
                    cv::getWindowProperty(title, cv::WND_PROP_VISIBLE) < 1)
                    return 0;
            }
        }
        std::cout << "\n";
        if (best.bin != expected || best.score < o.threshold || actions != (expected != 0))
            throw std::runtime_error("Anh demo khong dat nhan/nguong mong doi hoac sai so lenh.");
    }
    std::string extra;
    if (std::getline(list, extra) && !extra.empty())
        throw std::runtime_error("Du duong dan trong demo.txt.");
    std::cout << total << " chu ky mo phong.\n";
    return 0;
}

int evaluate(Model &model, const Routes &routes, const Options &o) {
    int matrix[5][5]{}, total = 0, correct = 0, accepted = 0, accepted_correct = 0;
    const std::set<std::string> formats = {".jpg", ".jpeg", ".png", ".bmp", ".ppm"};
    if (o.csv)
        std::cout << "tep,nhan_that,du_doan,diem,dat_nguong,dung\n";
    for (int real = 0; real < routes.classes; ++real) {
        if (!fs::exists(o.input / routes.name[real]) &&
            (real == 4 || (fs::is_directory(o.input / "vat_la") && !fs::exists(o.input / routes.name[0]))))
            continue;
        std::vector<fs::path> files;
        for (const auto &entry : fs::directory_iterator(o.input / routes.name[real])) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (entry.is_regular_file() && formats.count(ext))
                files.push_back(entry.path());
        }
        if (files.empty())
            throw std::runtime_error("Thu muc kiem tra trong: " + routes.name[real]);
        std::sort(files.begin(), files.end());
        for (const auto &file : files) {
            auto d = strongest(photo(model, routes, file));
            ++matrix[real][d.bin];
            ++total;
            correct += real == d.bin;
            bool passes = d.score >= o.threshold;
            if (passes) {
                ++accepted;
                accepted_correct += real == d.bin;
            }
            if (o.csv) {
                csv_text(std::cout, file.lexically_relative(o.input).generic_u8string());
                std::cout << ',';
                csv_text(std::cout, routes.name[real]);
                std::cout << ',';
                csv_text(std::cout, routes.name[d.bin]);
                std::cout << ',' << std::fixed << std::setprecision(8) << d.score << ','
                          << passes << ',' << (real == d.bin) << '\n';
            }
        }
    }
    if (!total)
        throw std::runtime_error("Khong co anh kiem tra.");
    if (o.csv)
        return std::cout ? 0 : 1;
    std::cout << "Hang = nhan that; cot = du doan. Thu tu:";
    for (int i = 0; i < routes.classes; ++i)
        std::cout << " " << routes.name[i];
    std::cout << "\n";
    for (int i = 0; i < routes.classes; ++i) {
        for (int j = 0; j < routes.classes; ++j)
            std::cout << std::setw(5) << matrix[i][j];
        std::cout << "\n";
    }
    std::cout << "Top-1: " << correct << "/" << total << "\nDat nguong: " << accepted << "/" << total
              << "\nDung trong nhom dat nguong: " << accepted_correct << "/" << accepted << "\n";
    return 0;
}

int live(Model &model, const Routes &routes, const Options &o) {
    cv::VideoCapture camera(o.camera);
    if (!camera.isOpened())
        throw std::runtime_error(
            "Khong mo duoc webcam. Kiem tra quyen Camera, dong Meet/TM, thu --camera 1.");
    std::unique_ptr<Board> board;
    if (!o.port.empty())
        board = std::make_unique<Board>(o.port);
    const auto run = !board ? Run::Webcam : board->sensor() ? Run::Sensor : Run::Timer;
    Session session(routes, run, o.threshold, o.stable, o.empty, o.log_dir);
    const auto &gate = session.gate();
    const std::string title = !board ? "NOVA - Mo phong" :
        (board->sensor() ? "NOVA - Xac nhan bang cam bien" : "NOVA - Chi dem chu ky servo");
    cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
    std::cout << (board ? "Arduino da san sang." : "Mo phong: khong gui USB.")
              << " Bat dau voi khay trong. Q/Esc de thoat.\n";
    bool serial_io = false;
    try {
        for (;;) {
            cv::Mat frame;
            if (!camera.read(frame) || frame.empty())
                throw std::runtime_error("Mat hinh webcam. Kiem tra khay truoc khi chay lai.");
            if (board) {
                serial_io = true;
                int done = board->poll();
                serial_io = false;
                if (done) {
                    session.done(done);
                    std::cout << "DONE " << done << std::endl;
                }
            }
            Scores scores = classify(model, routes, frame);
            auto top = strongest(scores);
            if (!board || !board->busy()) {
                int action = session.observe(top);
                if (action) {
                    if (board) {
                        serial_io = true;
                        board->start(action);
                        serial_io = false;
                    }
                    std::cout << (board ? "SORT " : "MO PHONG ") << action << " / " << routes.name[action]
                              << std::endl;
                }
            }
            std::string status;
            if (board && board->busy())
                status = "Dang chay chu ky servo...";
            else if (top.bin == 4 || top.score < o.threshold)
                status = "Chua nhan dien - lay vat ra";
            else if (gate.armed())
                status = "Dat mot vat vao khay   " + std::to_string(gate.progress()) + "/" +
                         std::to_string(o.stable);
            else
                status =
                    "De khay trong   " + std::to_string(gate.progress()) + "/" + std::to_string(o.empty);
            cv::imshow(title, camera_view(frame, routes, scores, status, static_cast<bool>(board), session.counts()));
            int key = cv::waitKey(1) & 255;
            if (key == 'q' || key == 'Q' || key == 27 ||
                cv::getWindowProperty(title, cv::WND_PROP_VISIBLE) < 1)
                break;
        }
    } catch (const BoardFault &fault) {
        session.stop(fault.code == BoardFault::Blocked ? Result::Blocked :
                     fault.code == BoardFault::NoDrop ? Result::NoDrop : Result::Timeout);
        throw;
    } catch (...) {
        session.stop(serial_io ? Result::SerialError : Result::Interrupted);
        throw;
    }
    session.stop();
    return 0;
}

// Capture is a separate mode. Only a deliberate key press writes a frame.
int collect(const fs::path &base, int index) {
    cv::VideoCapture camera(index);
    if (!camera.isOpened())
        throw std::runtime_error("Khong mo duoc webcam.");
    const char *names[] = {"nen_trong", "lon_nuoc_ngot", "giay", "vo_bim_bim", "vat_la"};
    auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
    auto folder = base / ("session-" + std::to_string(stamp));
    if (!fs::create_directories(folder))
        throw std::runtime_error("Can thu muc moi.");
    const std::string title = "NOVA - Thu mau";
    cv::Mat frame;
    int count = 0;
    std::string feedback = "Q: thoat";
    while (camera.read(frame) && !frame.empty()) {
        int side = std::min(frame.cols, frame.rows);
        auto roi = frame(cv::Rect((frame.cols-side)/2, (frame.rows-side)/2, side, side));
        cv::Mat view;
        cv::resize(roi, view, {640,640});
        cv::rectangle(view, {0,0,640,70}, cv::Scalar(25,25,25), cv::FILLED);
        cv::putText(view, "0 Trong   1 Lon   2 Giay   3 Vo bim bim   4 Vat la",
                    {10,26}, cv::FONT_HERSHEY_SIMPLEX, .6, {255,255,255}, 1);
        cv::putText(view, feedback, {10,55}, cv::FONT_HERSHEY_SIMPLEX, .6, {120,255,170}, 1);
        cv::imshow(title,view);
        int key = cv::waitKey(20) & 255;
        if (key == 27 || key == 'q' || key == 'Q' || cv::getWindowProperty(title,cv::WND_PROP_VISIBLE)<1)
            return 0;
        if (key < '0' || key > '4')
            continue;
        auto dir = folder / names[key-'0'];
        fs::create_directories(dir);
        auto file = dir / (std::to_string(++count) + ".jpg");
        cv::Mat sample;
        cv::resize(roi, sample, {224,224});
        if (!cv::imwrite(file.string(),sample))
            throw std::runtime_error("Khong luu duoc anh.");
        feedback = "Da luu " + std::to_string(count) + " / " + names[key-'0'];
    }
    throw std::runtime_error("Mat hinh webcam.");
}

int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        help();
        return 0;
    }
    try {
        if ((argc == 3 || argc == 4) && std::string(argv[1]) == "--collect")
            return collect(argv[2], argc == 4 ? integer(argv[3]) : 0);
        auto o = options(argc, argv);
        Gate(o.threshold, o.stable, o.empty); // Validate before opening any device.
        std::ifstream labels(o.model_dir / "labels.txt"), map(o.model_dir / "bins.txt");
        if (!labels || !map)
            throw std::runtime_error(
                "Thieu labels.txt/bins.txt. Hay chay tu thu muc goc hoac dung --model DIR.");
        auto routes = Routes::read(labels, map);
        auto path = (o.model_dir / "model_unquant.tflite").string();
        if (!fs::is_regular_file(path))
            throw std::runtime_error("Thieu " + path);
        Model model(path.c_str(), routes.classes);
        if (o.mode == Mode::Demo)
            return demo(model, routes, o);
        if (o.mode == Mode::Evaluate)
            return evaluate(model, routes, o);
        if (o.mode == Mode::Image) {
            auto scores = photo(model, routes, o.input);
            for (int i = 0; i < routes.classes; ++i)
                std::cout << routes.name[i] << "  " << std::fixed << std::setprecision(2)
                          << 100 * scores[i] << "%\n";
            auto best = strongest(scores);
            std::cout << (best.score < o.threshold ? "Chua chac" : routes.name[best.bin]) << "\n";
            return 0;
        }
        return live(model, routes, o);
    } catch (const std::exception &e) {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
