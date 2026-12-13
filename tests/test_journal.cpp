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
    check(std::getline(f, line) && line.find("nhan_thuc_te") != std::string::npos, "header");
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
            frames(s, 0, 4); frames(s, 4, 40);
            frames(s, 0, 1); frames(s, 4, 4); frames(s, 0, 3);
            auto v = rows(s);
            check(v.size() == 1 && v[0].find(",,tu_choi,") != std::string::npos, "one reject");
            frames(s, 1, 4, .52f); frames(s, 2, 12); frames(s, 0, 2);
            frames(s, 2, 3); frames(s, 0, 3); frames(s, 3, 6, .61f);
            s.stop(); s.stop();
            v = rows(s);
            check(v.size() == 4 && s.counts()[2] == 2 && v[1].find(",2,da_nhan_dien,") != std::string::npos &&
                  v[3].find(",0,2,0,") != std::string::npos, "streak, correction, final reject");
        }
        {
            Session still(r, Run::Image, .85f, 8, 6, root);
            check(still.observe({1,.95f}) == 1, "image needs no blank frame");
            still.observe({2,.65f}); still.observe({4,.97f}); still.observe({0,.92f});
            auto v = rows(still);
            check(v.size() == 4 && v[1].find(",,tu_choi,") != std::string::npos &&
                  v[2].find(",,tu_choi,") != std::string::npos &&
                  v[3].find(",,tu_choi,") != std::string::npos, "photo outcomes");
            Session live(r, Run::Webcam, .85f, 3, 2, root);
            frames(live, 1, 9);
            check(live.counts()[1] == 1, "webcam accepts first item once");
            live.next();
            frames(live, 2, 2);
            check(!live.counts()[2], "manual rearm still requires stable frames");
            frames(live, 2, 8);
            check(live.counts()[2] == 1 && rows(live).size() == 2, "manual next item");
        }
        {
            Routes seven{};
            seven.classes = 7;
            seven.name = {"blank", "but", "giay", "vo", "hidden4", "hidden5", "hidden6"};
            Session s(seven, Run::Webcam, .85f, 3, 2, root);
            for (int id : {4,5,6}) {
                frames(s,id,9);
                frames(s,0,2);
            }
            auto v=rows(s);
            check(v.size()==3, "all hidden objects rejected");
            for (const auto &line:v)
                check(line.find("hidden")==std::string::npos && line.find(",tu_choi,0,0,0,")!=std::string::npos,
                      "do not expose hidden labels");
            frames(s,3,4);
            check(s.counts()[3]==1, "can count a notebook after rejection");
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
