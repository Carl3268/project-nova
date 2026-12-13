// SPDX-License-Identifier: MIT
#include "vision.hpp"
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
#if defined(__GLIBC__) || defined(_MSC_VER)
#include <malloc.h>
#endif

namespace fs = std::filesystem;
enum class Mode { Camera, Image, Demo, Evaluate, Suite };
struct Options {
    Mode mode = Mode::Camera;
    fs::path model_dir = "model", input, log_dir;
    int camera = 0, stable = 8, empty = 6;
    float threshold = .85f;
    bool show = false, csv = false;
};

void help() {
    std::cout << "phanloairac --collect DIR [camera_index]\n"
                 "phanloairac [--camera N] [--model DIR]\n"
                 "phanloairac --image FILE [--show] | --demo [--show] | --eval DIR [--csv]\n"
                 "  --log          save demo/webcam/photo results to Documents/NOVA/Nhat-ky (Windows) or nhat-ky\n"
                 "  --log-dir DIR  use a custom parent directory for each new session instead\n"
                 "  --eval-all     run the three bundled sets with one model load\n"
                 "  --csv          one row for each evaluated image, written to stdout\n"
                 "  --threshold P  confidence in (0.5,1], default 0.85\n"
                 "  --stable N     consecutive object frames, default 8\n"
                 "  --empty N      consecutive empty frames, default 6\n"
                 "  Webcam: Z zoom, C calibrate, R reset, Space next, Q/Esc quit.\n";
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
        if (arg == "--camera" || arg == "--image" || arg == "--eval" || arg == "--eval-all" || arg == "--demo") {
            if (source)
                throw std::invalid_argument("Chi chon mot nguon hinh anh.");
            source = true;
            if (arg == "--camera")
                o.camera = integer(value());
            else if (arg == "--eval-all")
                o.mode = Mode::Suite;
            else if (arg == "--demo")
                o.mode = Mode::Demo;
            else {
                o.mode = arg == "--image" ? Mode::Image : Mode::Evaluate;
                o.input = value();
#ifdef _WIN32
                // Keep Unicode paths intact, even if the active console code page is ASCII.
                int n = 0;
                auto wide = CommandLineToArgvW(GetCommandLineW(), &n);
                if (wide && i < n) o.input = wide[i];
                if (wide) LocalFree(wide);
#endif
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
    if (!o.log_dir.empty() && (o.mode == Mode::Evaluate || o.mode == Mode::Suite))
        throw std::invalid_argument("--log / --log-dir khong dung voi --eval.");
    if (o.show && o.mode != Mode::Demo && o.mode != Mode::Image)
        throw std::invalid_argument("--show dung cung --demo hoac --image.");
    if (o.csv && o.mode != Mode::Evaluate)
        throw std::invalid_argument("--csv dung cung --eval DIR.");
    return o;
}

cv::Mat read_image(const fs::path &file) {
    std::ifstream input(file, std::ios::binary | std::ios::ate);
    auto length = input.tellg();
    if (!input || length <= 0 || length > 100 * 1024 * 1024)
        throw std::runtime_error("Anh khong doc duoc hoac lon hon 100 MB.");
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char *>(bytes.data()), length))
        throw std::runtime_error("Loi khi doc tep anh.");
    auto image = cv::imdecode(bytes, cv::IMREAD_COLOR);
    if (image.empty()) throw std::runtime_error("Anh hong hoac khong dung dinh dang.");
    return image;
}

bool closed(const std::string &title, int key) {
    return key == 'q' || key == 'Q' || key == 27 ||
           cv::getWindowProperty(title, cv::WND_PROP_VISIBLE) < 1;
}

int demo(Model &model, const Routes &routes, const Options &o) {
    auto file = o.model_dir / "demo.txt";
    std::ifstream list(file);
    if (!list)
        throw std::runtime_error("Khong tim thay " + file.string());
    std::cout << "Demo dung diem AI tu anh tinh; moi anh duoc giu qua nhieu khung.\n";
    int total = 0;
    Session session(routes, Run::Demo, o.threshold, o.stable, o.empty, o.log_dir);
    const std::string title = "N.O.V.A. - Demo";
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
        std::cout << (visible_class(best.bin) ? routes.name[best.bin] : "Chua nhan dien");
        int actions = 0;
        for (int j = 0; j < std::max(o.empty, o.stable) + 3; ++j) {
            int bin = session.observe(best);
            if (bin) {
                ++actions;
                ++total;
                std::cout << " -> nhom " << bin;
            }
            if (o.show) {
                cv::imshow(title, camera_view(frame, routes, scores, o.threshold, View::Demo,
                                               session.counts(), i+1));
                if (closed(title, cv::waitKey(145) & 255))
                    return 0;
            }
        }
        std::cout << "\n";
        if (best.bin != expected || best.score < o.threshold || actions != (expected != 0))
            throw std::runtime_error("Anh demo khong dat nhan/nguong mong doi hoac sai so luot.");
    }
    std::string extra;
    if (std::getline(list, extra) && !extra.empty())
        throw std::runtime_error("Du duong dan trong demo.txt.");
    std::cout << total << " luot nhan dien.\n";
    return 0;
}

int evaluate(Model &model, const Routes &routes, const Options &o) {
    int matrix[7][7]{}, total = 0;
    const std::set<std::string> formats = {".jpg", ".jpeg", ".png", ".bmp", ".ppm"};
    if (o.csv)
        std::cout << "tep,nhan_that,du_doan,diem,dat_nguong,dung\n";
    for (int real = 0; real < routes.classes; ++real) {
        if (!fs::exists(o.input / routes.name[real]))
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
            auto d = strongest(classify(model, routes, read_image(file)));
            ++matrix[real][d.score >= o.threshold ? d.bin : 0];
            ++total;
            bool passes = d.score >= o.threshold;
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
    std::cout << "Ket qua theo nhan dung (diem dat nguong):\n";
    int hits=0, count=0, skipped=0, falseHits=0;
    for (int i=1; i<=3; ++i) {
        int n=0;
        for (int j=0;j<routes.classes;++j) n+=matrix[i][j];
        if (n) std::cout << routes.name[i] << " " << matrix[i][i] << "/" << n << "\n";
        hits+=matrix[i][i]; count+=n;
    }
    for (int i=0;i<routes.classes;++i) if (!visible_class(i))
        for (int j=0;j<routes.classes;++j) {
            skipped+=matrix[i][j];
            if (visible_class(j)) falseHits+=matrix[i][j];
        }
    if (count) std::cout << "Nhan dung: " << hits << "/" << count << "\n";
    if (skipped) std::cout << "Bo qua dung: " << skipped-falseHits << "/" << skipped << "\n";
    return 0;
}

int live(Model &model, const Routes &routes, const Options &o) {
    cv::VideoCapture camera(o.camera);
    if (!camera.isOpened())
        throw std::runtime_error(
            "Khong mo duoc webcam. Kiem tra quyen Camera, dong Meet/TM, thu --camera 1.");
    Session session(routes, Run::Webcam, o.threshold, o.stable, o.empty, o.log_dir);
    const std::string title = "N.O.V.A. - Webcam";
    cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
    Calibration profile;
    Calibration::Features features{};
    int zoom = 1;
    WebcamSampler sampler;
    cv::Mat frame, ui;
    Scores scores{};
    bool redraw = true;
    for (;;) {
        using Clock = WebcamSampler::Clock;
        auto start = Clock::now();
        if (!camera.read(frame) || frame.empty()) {
            session.stop();
            throw std::runtime_error("Mat hinh webcam. Thu lai hoac chon anh tu may.");
        }
        auto region = webcam_crop(frame,zoom);
        if (!profile.paused() && sampler.due(region,session.gate().progress()>0,Clock::now())) {
            scores = classify(model,routes,region,features.data());
            scores = profile.adjust(features,scores);
            int group = session.observe(strongest(scores));
            if (group) std::cout << "Da ghi nhan " << routes.name[group] << std::endl;
            redraw = true;
        }
        if (redraw) {
            ui = camera_view(region,routes,scores,o.threshold,View::Live,session.counts(),
                             session.gate().armed()?1:0,model.has_features()?&profile:nullptr,zoom,ui);
            redraw = false;
        } else {
            draw_preview(ui,region);
        }
        cv::imshow(title,ui);
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start);
        const int delay = elapsed.count() >= 45 ? 5 : 50-static_cast<int>(elapsed.count());
        int key = cv::waitKey(delay) & 255;
        if (closed(title,key)) break;
        if (key == ' ') {
            if (profile.paused()) {
                // Capture the image on screen, never a cached prediction.
                if (profile.step()<4) classify(model,routes,region,features.data());
                profile.capture(features);
            } else session.next();
        } else if ((key=='c' || key=='C') && model.has_features()) {
            session.next();
            profile.toggle();
        } else if (key=='r' || key=='R' ||
                   (!profile.paused() && (key=='z' || key=='Z'))) {
            if (key=='z' || key=='Z') zoom = (zoom+1)%3;
            profile.reset();
            session.next();
        } else continue;
        sampler.reset();
        redraw = true;
    }
    session.stop();
    return 0;
}

// Capture is a separate mode. Only a deliberate key press writes a frame.
int collect(const fs::path &base, int index) {
    cv::VideoCapture camera(index);
    if (!camera.isOpened())
        throw std::runtime_error("Khong mo duoc webcam.");
    const char *names[] = {"", "but", "giay", "vo"};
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
        cv::putText(view, "1 But       2 Giay       3 Vo",
                    {10,26}, cv::FONT_HERSHEY_SIMPLEX, .6, {255,255,255}, 1);
        cv::putText(view, feedback, {10,55}, cv::FONT_HERSHEY_SIMPLEX, .6, {120,255,170}, 1);
        cv::imshow(title,view);
        int key = cv::waitKey(20) & 255;
        if (key == 27 || key == 'q' || key == 'Q' || cv::getWindowProperty(title,cv::WND_PROP_VISIBLE)<1)
            return 0;
        if (key < '1' || key > '3')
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
        cv::setNumThreads(1);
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
        // Give unused compilation buffers back once, outside the frame loop.
#if defined(__GLIBC__)
        malloc_trim(0);
#elif defined(_MSC_VER)
        _heapmin();
#endif
        if (o.mode == Mode::Demo)
            return demo(model, routes, o);
        if (o.mode == Mode::Suite) {
            for (const char *set : {"test","test-moi","test-la"}) {
                o.input = fs::path("du-lieu")/set;
                std::cout << "\n" << set << "\n";
                if (evaluate(model,routes,o)) return 1;
            }
            return 0;
        }
        if (o.mode == Mode::Evaluate)
            return evaluate(model, routes, o);
        if (o.mode == Mode::Image) {
            auto image = read_image(o.input);
            auto scores = classify(model, routes, image);
            Session session(routes, Run::Image, o.threshold, o.stable, o.empty, o.log_dir);
            session.observe(strongest(scores));
            if (o.show) {
                const std::string title = "N.O.V.A. - Photo";
                cv::imshow(title, camera_view(image, routes, scores, o.threshold, View::Photo, session.counts()));
                while (!closed(title, cv::waitKey(30) & 255)) {}
            }
            for (int i = 1; i <= 3; ++i)
                std::cout << routes.name[i] << "  " << std::fixed << std::setprecision(2)
                          << 100 * scores[i] << "%\n";
            auto best = strongest(scores);
            std::cout << (!visible_class(best.bin) || best.score < o.threshold ? "Chua nhan dien" : routes.name[best.bin]) << "\n";
            return 0;
        }
        return live(model, routes, o);
    } catch (const std::exception &e) {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
