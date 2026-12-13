// SPDX-License-Identifier: MIT
#include "journal.hpp"
#include <ctime>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
std::string utc(std::chrono::system_clock::time_point t, const char *format) {
    auto time = std::chrono::system_clock::to_time_t(t);
    std::tm tm{};
#ifdef _WIN32
    if (gmtime_s(&tm, &time) != 0)
#else
    if (!gmtime_r(&time, &tm))
#endif
        throw std::runtime_error("Khong doc duoc dong ho.");
    std::ostringstream text;
    text << std::put_time(&tm, format);
    return text.str();
}

const char *mode(Run run) {
    switch (run) {
    case Run::Demo: return "demo";
    case Run::Webcam: return "webcam";
    case Run::Image: return "image";
    }
    throw std::logic_error("Invalid mode");
}

} // namespace

void csv_text(std::ostream &out, const std::string &value) {
    out << '"';
    // Excel may interpret user-chosen filenames or labels as formulas.
    auto first = value.find_first_not_of(' ');
    if (first != std::string::npos && std::string("=+-@\t\r\n").find(value[first]) != std::string::npos)
        out << '\'';
    for (char c : value) {
        if (c == '"')
            out << '"';
        out << c;
    }
    out << '"';
}

Session::Session(const Routes &routes, Run run, float threshold, int stable, int empty,
                 const fs::path &directory)
    : routes_(routes), run_(run), threshold_(threshold), stable_(stable), empty_(empty),
      gate_(threshold, stable, empty) {
    if (run == Run::Webcam) gate_.next();
    if (directory.empty()) return;
    fs::create_directories(directory);
    const auto prefix = utc(std::chrono::system_clock::now(), "%Y%m%d-%H%M%SZ-") + mode(run);
    // Reserve a fresh directory atomically, including for concurrent launches.
    for (int n = 1; ; ++n) {
        auto dir = directory / (prefix + "-" + std::to_string(n));
        if (fs::create_directory(dir)) {
            file_ = dir / "luot.csv";
            break;
        }
    }
    log_.imbue(std::locale::classic());
    log_.open(file_, std::ios::binary);
    log_ << "\xEF\xBB\xBF" "luot,thoi_gian_utc,che_do,du_doan,diem,nguong,ma_lop,ket_qua,"
            "tong_1,tong_2,tong_3,nhan_thuc_te\r\n";
    log_.flush();
    if (!log_) throw std::runtime_error("Khong tao duoc nhat ky CSV. Kiem tra quyen ghi.");
    std::cout << "CSV: " << file_.u8string() << std::endl;
}

int Session::observe(Decision top) {
    if (run_ == Run::Image) {
        bool accepted = top.score >= threshold_ && top.bin >= 1 && top.bin <= 3;
        if (accepted) ++counts_[top.bin];
        record(Item{top}, accepted ? "da_nhan_dien" :
               (top.bin == 0 && top.score >= threshold_ ? "nen_trong" : "tu_choi"));
        return accepted ? top.bin : 0;
    }
    const bool ready = gate_.armed();
    int bin = gate_.observe(top);
    if (bin) {
        // A later confident decision supersedes an uncertain view of the same item.
        rejected_.reset();
        uncertain_ = clear_ = 0;
        ++counts_[bin];
        record(Item{top}, "da_nhan_dien");
    } else if (ready && log_.is_open()) {
        const bool uncertain = top.bin == 4 || top.score < threshold_;
        if (!uncertain) uncertain_ = 0;
        else if (!rejected_ && ++uncertain_ >= stable_) rejected_ = Item{top};
        if (rejected_ && top.bin == 0 && top.score >= threshold_) {
            if (++clear_ >= empty_) stop();
        } else clear_ = 0;
    }
    return bin;
}

void Session::next() {
    stop();
    gate_.next();
}

void Session::stop() {
    if (rejected_) {
        auto item = *rejected_;
        rejected_.reset();
        record(item, "tu_choi");
    }
    uncertain_ = clear_ = 0;
}

void Session::record(const Item &item, const char *result) {
    if (!log_.is_open()) return;
    log_ << ++index_ << ',' << utc(item.when, "%Y-%m-%dT%H:%M:%SZ") << ',' << mode(run_) << ',';
    csv_text(log_, routes_.name.at(item.top.bin));
    log_ << ',' << std::fixed << std::setprecision(6) << item.top.score << ',' << threshold_ << ',';
    if (item.top.score >= threshold_ && item.top.bin >= 1 && item.top.bin <= 3)
        log_ << item.top.bin;
    log_ << ',' << result;
    for (int bin = 1; bin <= 3; ++bin) log_ << ',' << counts_[bin];
    log_ << ",\r\n";
    log_.flush();
    if (!log_) throw std::runtime_error("Khong ghi duoc luot vao CSV. Kiem tra dung luong dia.");
}
