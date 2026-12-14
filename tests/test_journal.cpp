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
        {
            Session s(r,Run::Webcam,.85f,6,4,root,true);
            frames(s,1,3,.99f);
            check(!s.gate().confirmed().bin && s.gate().progress()==3,"too soon");
            frames(s,2,1,.96f);
            frames(s,2,3,1.f);
            check(s.gate().confirmed().bin==2 && s.counts()[2]==1,"fast confirmation");
            check(rows(s).at(0).find(",0.990000,")!=std::string::npos,"mean in CSV");
            frames(s,1,10);
            check(!s.observe({3,1.f},true) && s.gate().confirmed().bin==2,"lock protects against Enter");
            frames(s,0,4);
            check(s.gate().armed() && s.gate().confirmed().bin==2,"retain decision on clear");
            frames(s,3,2,.99f);
            frames(s,3,1,.89f);
            frames(s,3,2,.99f);
            check(s.gate().required()==6 && s.gate().confirmed().bin==2,"weak frame needs six");
            check(s.observe({3,.98f})==3 && s.gate().confirmed().bin==3,"second result");
            s.next();
            check(!s.gate().confirmed().bin,"clear decision on manual next");
            check(!s.observe({4,.999f},true) && !s.observe({1,.84f},true),"no forced guess");
            check(s.gate().armed() && !s.gate().confirmed().bin,"ready after failed snapshot");
            check(s.observe({1,.85f},true)==1 && s.gate().confirmed().bin==1,"inclusive snapshot");
            check(rows(s).size()==5 && s.counts()[1]==1,"one log per decision");
            Session fixed(r,Run::Webcam,.85f,8,6);
            frames(fixed,1,7,.99f);
            check(!fixed.counts()[1] && fixed.observe({1,.99f})==1,"honor explicit stable count");
            Session strict(r,Run::Webcam,.98f,6,4,{},true);
            frames(strict,3,3,.99f);
            frames(strict,3,1,.97f);
            frames(strict,3,3,.99f);
            check(!strict.counts()[3],"respect custom threshold and interrupted streaks");
        }
        {
            Routes r8{};
            r8.classes=8;
            r8.name={"empty","but","giay","vo","sach","hidden5","hidden6","hidden7"};
            Session s(r8,Run::Webcam,.85f,6,4,root,true);
            for (int id : {5,6,7}) {
                frames(s,id,6);
                frames(s,0,4);
            }
            frames(s,4,12);
            auto log=rows(s);
            check(log.size()==4 && s.counts()[4]==1, "only one book counted");
            check(log.back().find("\"sach\",")!=std::string::npos &&
                  log.back().find(",4,da_nhan_dien,0,0,0,1,")!=std::string::npos, "book CSV");
            for (const auto &line:log)
                check(line.find("hidden")==std::string::npos,"no hidden names");
        }
        {
            Routes routes{};
            routes.classes=8;
            routes.name={"empty","but","giay","vo","sach","other","can","bag"};
            Session s(routes,Run::Webcam,.85f,6,4,root,true,.75f);
            Scores mid{0,0,.22f,.78f};
            check(!s.observe_camera(mid,true),"Enter needs 85 percent");
            for (int i=1;i<=6;++i) {
                auto vote=mid;
                check(s.observe_camera(vote,false)==(i==6?3:0),"rolling notebook");
            }
            auto log=rows(s);
            check(log.size()==2 && log[0].find(",0.850000,,tu_choi")!=std::string::npos &&
                  log[1].find(",0.750000,3,da_nhan_dien")!=std::string::npos,"different CSV limits");
            check(!s.observe_camera(mid,true) && rows(s).size()==2,"snapshot respects lock");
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
