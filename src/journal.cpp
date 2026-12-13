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
    case Run::Timer: return "arduino_timer";
    case Run::Sensor: return "arduino_sensor";
    }
    throw std::logic_error("Invalid mode");
}

const char *outcome(Run run, Result result) {
    switch (result) {
    case Result::Complete:
        if (run == Run::Sensor) return "qua_tia";
        if (run == Run::Timer) return "het_chu_ky";
        return "mo_phong";
    case Result::Rejected: return "tu_choi";
    case Result::Blocked: return "ERR_BLOCKED";
    case Result::NoDrop: return "ERR_NO_DROP";
    case Result::Timeout: return "TIMEOUT";
    case Result::SerialError: return "loi_serial";
    case Result::Interrupted: return "gian_doan";
    }
    throw std::logic_error("Invalid outcome");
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
    log_ << "\xEF\xBB\xBF" "luot,thoi_gian_utc,che_do,du_doan,diem,nguong,thung_chon,ket_qua,"
            "thoi_gian_ms,tong_1,tong_2,tong_3,nhan_thuc_te,thung_thuc_te\r\n";
    log_.flush();
    if (!log_) throw std::runtime_error("Khong tao duoc nhat ky CSV. Kiem tra quyen ghi.");
    std::cout << "CSV: " << file_.u8string() << std::endl;
}

int Session::observe(Decision top) {
    if (pending_) return 0;
    const bool ready = gate_.armed();
    int bin = gate_.observe(top);
    if (bin) {
        // A later confident decision supersedes an uncertain view of the same item.
        rejected_.reset();
        uncertain_ = clear_ = 0;
        pending_ = Item{top};
        if (run_ == Run::Demo || run_ == Run::Webcam) done(bin);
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

void Session::done(int bin) {
    if (!pending_ || bin != pending_->top.bin)
        throw std::logic_error("DONE khong khop lenh.");
    auto item = *pending_;
    pending_.reset();
    ++counts_[bin];
    record(item, Result::Complete);
}

void Session::stop(Result reason) {
    if (pending_) {
        if (reason == Result::Complete || reason == Result::Rejected)
            throw std::logic_error("Can DONE cho luot dang cho.");
        auto item = *pending_;
        pending_.reset();
        record(item, reason);
    }
    if (rejected_) {
        auto item = *rejected_;
        rejected_.reset();
        record(item, Result::Rejected);
    }
    uncertain_ = clear_ = 0;
}

void Session::record(const Item &item, Result result) {
    if (!log_.is_open()) return;
    using namespace std::chrono;
    auto ms = duration_cast<milliseconds>(steady_clock::now() - item.start).count();
    log_ << ++index_ << ',' << utc(item.when, "%Y-%m-%dT%H:%M:%SZ") << ',' << mode(run_) << ',';
    csv_text(log_, routes_.name.at(item.top.bin));
    log_ << ',' << std::fixed << std::setprecision(6) << item.top.score << ',' << threshold_ << ',';
    if (result != Result::Rejected) log_ << item.top.bin;
    log_ << ',' << outcome(run_, result) << ',' << ms;
    for (int bin = 1; bin <= 3; ++bin) log_ << ',' << counts_[bin];
    log_ << ",,\r\n";
    log_.flush();
    if (!log_) throw std::runtime_error("Khong ghi duoc luot vao CSV. Kiem tra dung luong dia.");
}
