// SPDX-License-Identifier: MIT
#include "webcam.hpp"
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
    int camera = 0, stable = 6, empty = 4;
    bool adaptive = true;
    float threshold = .85f, mean = .75f;
    bool show = false, csv = false;
};

void help() {
    std::cout << "N.O.V.A. " NOVA_VERSION " Final\n"
                 "phanloairac --version\n"
                 "phanloairac --collect DIR [camera_index]\n"
                 "phanloairac [--camera N] [--model DIR]\n"
                 "phanloairac --image FILE [--show] | --demo [--show] | --eval DIR [--csv]\n"
                 "  --log          save demo/webcam/photo results to Documents/NOVA/Nhat-ky (Windows) or nhat-ky\n"
                 "  --log-dir DIR  use a custom parent directory for each new session instead\n"
                 "  --eval-all     run the three bundled sets with one model load\n"
                 "  --csv          one row for each evaluated image, written to stdout\n"
                 "  --threshold P  set all thresholds in (0.5,1], default webcam mean 0.75, single 0.85\n"
                 "  --stable N     require N consecutive votes (webcam default: 4 at 90%, else 5 of 6)\n"
                 "  --empty N      consecutive empty frames, default 4\n"
                 "  Webcam: Enter confirm current frame, Z zoom, V learn notebook, C calibrate, R reset, Space next, Q/Esc quit.\n";
}

int integer(const std::string &s) {
    size_t used = 0;
    int v = std::stoi(s, &used);
    if (used != s.size() || v < 0 || v > 10000)
        throw std::invalid_argument("So nguyen nam ngoai 0..10000.");
    return v;
}

// The narrow Windows argv can lose characters in Vietnamese paths.
fs::path path_argument(int index, const char *fallback) {
#ifdef _WIN32
    int count = 0;
    auto args = CommandLineToArgvW(GetCommandLineW(),&count);
    if (args) {
        fs::path result = index<count ? fs::path(args[index]) : fs::path(fallback);
        LocalFree(args);
        return result;
    }
#else
    (void)index;
#endif
    return fs::path(fallback);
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
                auto arg_path = value();
                o.input = path_argument(i,arg_path.c_str());
            }
        } else if (arg == "--show")
            o.show = true;
        else if (arg == "--csv")
            o.csv = true;
        else if (arg == "--log" || arg == "--log-dir") {
            if (!o.log_dir.empty())
                throw std::invalid_argument("Chi chon mot noi ghi CSV.");
            if (arg == "--log") o.log_dir = default_log_dir();
            else {
                auto arg_path = value();
                o.log_dir = path_argument(i,arg_path.c_str());
            }
            if (o.log_dir.empty()) throw std::invalid_argument("Thieu thu muc ghi CSV.");
        } else if (arg == "--model")
            o.model_dir = value();
        else if (arg == "--stable") {
            o.stable = integer(value());
            o.adaptive = false;
        } else if (arg == "--empty")
            o.empty = integer(value());
        else if (arg == "--threshold") {
            auto s = value();
            size_t used = 0;
            o.mean = o.threshold = std::stof(s, &used);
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
    if (key=='q' || key=='Q' || key==27) return true;
    try {
        return cv::getWindowProperty(title,cv::WND_PROP_VISIBLE) < 1;
    } catch (const cv::Exception &error) {
        // Some native backends remove the window immediately on clicking X.
        if (error.code==cv::Error::StsNullPtr || error.code==cv::Error::StsBadArg)
            return true;
        throw;
    }
}

int demo(Model &model, const Routes &routes, const Options &o) {
    auto file = o.model_dir / "demo.txt";
    std::ifstream list(file);
    if (!list)
        throw std::runtime_error("Khong tim thay " + file.string());
    std::cout << "Demo dung diem AI tu anh tinh; moi anh duoc giu qua nhieu khung.\n";
    int total = 0;
    Session session(routes, Run::Demo, o.threshold, o.stable, o.empty, o.log_dir, o.adaptive);
    ResultView result{&session.gate(),{},false};
    const std::string title = "N.O.V.A. - Demo";
    if (o.show)
        cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
    for (int i = 0; i < routes.demo_frames(); ++i) {
        const int expected = i % 2 == 0 ? 0 : (i + 1) / 2;
        std::string relative;
        if (!std::getline(list, relative))
            throw std::runtime_error("demo.txt thieu anh.");
        if (!relative.empty() && relative.back() == '\r')
            relative.pop_back();
        auto path = o.model_dir / relative;
        auto frame = read_image(path);
        auto scores = classify(model, routes, frame);
        auto best = strongest(scores);
        std::cout << (routes.visible(best.bin) ? routes.name[best.bin] : "Chua nhan dien");
        int actions = 0;
        for (int j = 0; j < std::max(o.empty, o.stable) + 3; ++j) {
            int bin = session.observe(best);
            if (bin) {
                cv::resize(frame,result.thumbnail,{80,80},0,0,cv::INTER_AREA);
                ++actions;
                ++total;
                std::cout << " -> nhom " << bin;
            }
            if (o.show) {
                cv::imshow(title, camera_view(frame, routes, scores, o.threshold, View::Demo,
                                               session.counts(), i+1,nullptr,0,{},result));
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
    int matrix[max_classes][max_classes]{}, total = 0;
    const std::set<std::string> formats = {".jpg", ".jpeg", ".png", ".bmp", ".ppm", ".webp"};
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
            const bool passes = d.score >= o.threshold;
            const int output = passes && routes.visible(d.bin) ? d.bin : 0;
            const int expected = routes.visible(real) ? real : 0;
            ++matrix[real][output];
            ++total;
            if (o.csv) {
                csv_text(std::cout, file.lexically_relative(o.input).generic_u8string());
                std::cout << ',';
                csv_text(std::cout, routes.name[real]);
                std::cout << ',';
                csv_text(std::cout, routes.name[d.bin]);
                std::cout << ',' << std::fixed << std::setprecision(8) << d.score << ','
                          << passes << ',' << (expected == output) << '\n';
            }
        }
    }
    if (!total)
        throw std::runtime_error("Khong co anh kiem tra.");
    if (o.csv)
        return std::cout ? 0 : 1;
    std::cout << "Ket qua theo nhan dung (diem dat nguong):\n";
    int hits=0, count=0, skipped=0, falseHits=0;
    for (int i=1; i<=routes.objects(); ++i) {
        int n=0;
        for (int j=0;j<routes.classes;++j) n+=matrix[i][j];
        if (n) std::cout << routes.name[i] << " " << matrix[i][i] << "/" << n << "\n";
        hits+=matrix[i][i]; count+=n;
    }
    for (int i=0;i<routes.classes;++i) if (!routes.visible(i))
        for (int j=0;j<routes.classes;++j) {
            skipped+=matrix[i][j];
            if (routes.visible(j)) falseHits+=matrix[i][j];
        }
    if (count) std::cout << "Nhan dung: " << hits << "/" << count << "\n";
    if (skipped) std::cout << "Bo qua dung: " << skipped-falseHits << "/" << skipped << "\n";
    return 0;
}

void print_result(const Routes &routes, Decision d) {
    if (!routes.visible(d.bin)) {
        std::cout << "Chưa đủ tin cậy để chốt." << std::endl;
        return;
    }
    auto name=routes.name[d.bin];
    if (name=="but") name="Bút";
    else if (name=="giay") name="Giấy";
    else if (name=="vo") name="Vở";
    else if (name=="sach") name="Sách";
    std::cout << "Đã chốt  " << name << "  (" << std::fixed << std::setprecision(1)
              << std::min(d.score,1.f)*100 << "%)" << std::endl;
}

int live(Model &model, const Routes &routes, const Options &o) {
    cv::VideoCapture camera(o.camera);
    if (!camera.isOpened())
        throw std::runtime_error(
            "Khong mo duoc webcam. Kiem tra quyen Camera, dong Meet/TM, thu --camera 1.");
    Session session(routes, Run::Webcam, o.threshold, o.stable, o.empty, o.log_dir, o.adaptive, o.mean);
    const std::string title = "N.O.V.A. - Webcam";
    cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
    Calibration profile(routes.objects());
    Webcam stream(model,routes,session,profile);
    int zoom = 1;
    cv::Mat frame, ui;
    bool redraw = true;
    for (;;) {
        using Clock = Webcam::Clock;
        const auto start = Clock::now();
        if (!camera.read(frame) || frame.empty()) {
            session.stop();
            throw std::runtime_error("Mat hinh webcam. Thu lai hoac chon anh tu may.");
        }
        auto region = webcam_crop(frame,zoom);
        bool armed = session.gate().armed();
        if (stream.update(region,Clock::now())) redraw=true;
        if (armed && !session.gate().armed()) print_result(routes,session.gate().confirmed());
        if (redraw) {
            ui = camera_view(region,routes,stream.scores(),session.camera_threshold(),View::Live,session.counts(),
                             0,model.has_features()?&profile:nullptr,zoom,ui,stream.view());
            redraw = false;
        } else draw_preview(ui,region);
        cv::imshow(title,ui);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start);
        const int interval = session.gate().verifying() ? 32 : 50;
        int key = cv::waitKey(elapsed.count()>=interval ? 1 : interval-static_cast<int>(elapsed.count())) & 255;
        if (closed(title,key)) break;
        if ((key==13 || key==10) && !profile.paused() && !stream.view().learning && session.gate().armed()) {
            stream.snapshot(region);
            print_result(routes,session.gate().armed()?Decision{}:session.gate().confirmed());
        } else if ((key=='v' || key=='V') && !profile.paused() && model.has_features() &&
                   routes.classes==8 && routes.name[3]=="vo") {
            stream.learn_notebook(region);
        } else if (key==' ') {
            if (profile.paused()) stream.calibrate(region);
            else stream.next();
        } else if ((key=='c' || key=='C') && model.has_features()) {
            stream.next();
            profile.toggle();
        } else if (key=='r' || key=='R' ||
                   (!profile.paused() && (key=='z' || key=='Z'))) {
            if (key=='z' || key=='Z') zoom = (zoom+1)%3;
            stream.next();
            profile.reset();
        } else continue;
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
    const char *names[] = {"", "but", "giay", "vo", "sach"};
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
        cv::putText(view, "1 But       2 Giay       3 Vo       4 Sach",
                    {10,26}, cv::FONT_HERSHEY_SIMPLEX, .6, {255,255,255}, 1);
        cv::putText(view, feedback, {10,55}, cv::FONT_HERSHEY_SIMPLEX, .6, {120,255,170}, 1);
        cv::imshow(title,view);
        int key = cv::waitKey(20) & 255;
        if (key == 27 || key == 'q' || key == 'Q' || cv::getWindowProperty(title,cv::WND_PROP_VISIBLE)<1)
            return 0;
        if (key < '1' || key > '4')
            continue;
        auto dir = folder / names[key-'0'];
        fs::create_directories(dir);
        auto file = dir / (std::to_string(++count) + ".jpg");
        cv::Mat sample;
        cv::resize(roi, sample, {224,224});
        std::vector<unsigned char> data;
        if (!cv::imencode(".jpg",sample,data))
            throw std::runtime_error("Khong ma hoa duoc anh.");
        std::ofstream output(file,std::ios::binary);
        output.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
        output.close();
        if (!output) throw std::runtime_error("Khong luu duoc anh.");
        feedback = "Da luu " + std::to_string(count) + " / " + names[key-'0'];
    }
    throw std::runtime_error("Mat hinh webcam.");
}

int main(int argc, char **argv) {
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "N.O.V.A. " NOVA_VERSION " Final\n";
        return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--help") {
        help();
        return 0;
    }
    try {
        cv::setNumThreads(1);
        if ((argc == 3 || argc == 4) && std::string(argv[1]) == "--collect")
            return collect(path_argument(2,argv[2]), argc == 4 ? integer(argv[3]) : 0);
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
            print_result(routes,session.gate().confirmed());
            if (o.show) {
                const std::string title = "N.O.V.A. - Photo";
                cv::imshow(title, camera_view(image, routes, scores, o.threshold, View::Photo,
                    session.counts(),0,nullptr,0,{},ResultView{&session.gate(),{},false}));
                while (!closed(title, cv::waitKey(30) & 255)) {}
            }
            for (int i = 1; i <= routes.objects(); ++i)
                std::cout << routes.name[i] << "  " << std::fixed << std::setprecision(2)
                          << 100 * scores[i] << "%\n";
            auto best = strongest(scores);
            std::cout << (!routes.visible(best.bin) || best.score < o.threshold ? "Chua nhan dien" : routes.name[best.bin]) << "\n";
            return 0;
        }
        return live(model, routes, o);
    } catch (const std::exception &e) {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
