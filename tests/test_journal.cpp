// SPDX-License-Identifier: MIT
#include "journal.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;
namespace {
void check(bool value, const char *why) {
    if (!value) throw std::runtime_error(why);
}
std::vector<std::string> rows(const Session &s) {
    std::ifstream f(s.file());
    std::string line;
    std::vector<std::string> data;
    check(std::getline(f, line) && line.find("thung_thuc_te") != std::string::npos, "header");
    while (std::getline(f, line)) data.push_back(line);
    return data;
}
void frames(Session &s, int bin, int n, float score = .95f) {
    while (n-- > 0) s.observe({bin, score});
}
} // namespace

int main() {
    auto root = fs::temp_directory_path() /
        ("nova-test-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        check(fs::create_directory(root), "new directory");
        Routes r{};
        r.name = {"empty", "can", "paper", "bag", "other"};
        {
            Session s(r, Run::Webcam, .85f, 3, 2, root);
            Session other(r, Run::Webcam, .85f, 3, 2, root);
            check(s.file() != other.file(), "collision");
            frames(s, 1, 10); frames(s, 0, 4); frames(s, 4, 40);
            frames(s, 0, 1); frames(s, 4, 4); frames(s, 0, 3);
            auto v = rows(s);
            check(v.size() == 1 && v[0].find(",,tu_choi,") != std::string::npos, "one reject");
            frames(s, 1, 4, .52f); frames(s, 2, 12); frames(s, 0, 2);
            frames(s, 2, 3); frames(s, 0, 3); frames(s, 3, 6, .61f);
            s.stop(); s.stop();
            v = rows(s);
            check(v.size() == 4 && s.counts()[2] == 2 && v[1].find(",2,mo_phong,") != std::string::npos &&
                  v[3].find(",0,2,0,,") != std::string::npos, "streak, correction, final reject");
        }
        for (auto run : {Run::Sensor, Run::Timer}) {
            Session s(r, run, .85f, 3, 2, root);
            frames(s, 0, 2); frames(s, 3, 3); frames(s, 0, 4);
            check(rows(s).empty() && !s.gate().armed(), "do not confirm before DONE");
            try { s.done(2); check(false, "wrong DONE accepted"); } catch (const std::logic_error &) {}
            s.done(3);
            auto v = rows(s);
            check(v.size() == 1 && v[0].find(run == Run::Sensor ? ",qua_tia," : ",het_chu_ky,")
                  != std::string::npos && s.counts()[3] == 1, "mode-specific confirmation");
        }
        for (auto result : {Result::Timeout, Result::Blocked, Result::NoDrop, Result::SerialError,
                            Result::Interrupted}) {
            Session s(r, Run::Sensor, .85f, 1, 1, root);
            frames(s, 0, 1); frames(s, 1, 1); s.stop(result); s.stop();
            check(rows(s).size() == 1 && s.counts()[1] == 0, "error must not increment counts");
        }
        std::ostringstream cell;
        csv_text(cell, " =a,\"b\"");
        check(cell.str() == "\"' =a,\"\"b\"\"\"", "quote and neutralize formulas");
        Session no_csv(r, Run::Webcam, .85f, 1, 1);
        frames(no_csv, 0, 1); frames(no_csv, 1, 3);
        check(no_csv.file().empty() && no_csv.counts()[1] == 1, "opt out");
        fs::remove_all(root);
        std::cout << "Session journal tests passed.\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
