// SPDX-License-Identifier: MIT
#include "sorter.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <vector>

namespace {
std::vector<std::string> lines(std::istream &in) {
    std::vector<std::string> result;
    std::string s;
    while (std::getline(in, s)) {
        if (result.empty() && s.compare(0, 3, "\xEF\xBB\xBF") == 0)
            s.erase(0, 3);
        auto start = s.find_first_not_of(" \t\r");
        if (start != std::string::npos)
            result.push_back(s.substr(start, s.find_last_not_of(" \t\r") - start + 1));
    }
    if (in.bad() || (result.size() != 4 && result.size() != 5 && result.size() != 7 && result.size() != 8))
        throw std::runtime_error("labels.txt va bins.txt phai co 4, 5, 7 hoac 8 dong nhan.");
    return result;
}
bool numbered(const std::string &s) {
    return s.size() > 1 && s[0] >= '0' && s[0] <= '9' && (s[1] == ' ' || s[1] == '\t');
}
std::string after_number(const std::string &line) {
    auto p = line.find_first_not_of(" \t", 1);
    if (p == std::string::npos)
        throw std::runtime_error("Thieu ten nhan.");
    return line.substr(p);
}
} // namespace

Routes Routes::read(std::istream &labels, std::istream &bin_map) {
    Routes r{};
    std::set<std::string> unique;
    auto bins = lines(bin_map);
    r.classes = static_cast<int>(bins.size());
    for (const auto &line : bins) {
        if (!numbered(line) || line[0] >= '0' + r.classes)
            throw std::runtime_error("Ma lop vuot qua so nhan.");
        int id = line[0] - '0';
        auto name = after_number(line);
        if (!r.name[id].empty() || !unique.insert(name).second)
            throw std::runtime_error("Trung ma lop hoac trung ten trong bins.txt.");
        r.name[id] = name;
    }
    auto list = lines(labels);
    if (list.size() != bins.size())
        throw std::runtime_error("So nhan va so ma khac nhau.");
    bool indexed = numbered(list.front());
    for (int i = 0; i < r.classes; ++i) {
        if (indexed != numbered(list[i]) || (indexed && list[i][0] != '0' + i))
            throw std::runtime_error("Chi so trong labels.txt phai dung thu tu tu 0.");
        auto name = indexed ? after_number(list[i]) : list[i];
        if (unique.erase(name) != 1)
            throw std::runtime_error("Nhan trung hoac khong co trong bins.txt: " + name);
        r.output_to_bin[i] =
            static_cast<int>(std::find(r.name.begin(), r.name.end(), name) - r.name.begin());
    }
    return r;
}

Scores Routes::reorder(const Scores &raw) const {
    Scores sorted{};
    float sum = 0;
    for (int i = 0; i < classes; ++i) {
        if (!std::isfinite(raw[i]) || raw[i] < 0 || raw[i] > 1.001f)
            throw std::runtime_error("Dau ra khong phai diem softmax hop le.");
        sorted[output_to_bin[i]] = raw[i];
        sum += raw[i];
    }
    if (std::abs(sum - 1.0f) > 0.02f)
        throw std::runtime_error("Tong diem khac 1. Hay xuat model voi dau ra softmax.");
    return sorted;
}

Decision strongest(const Scores &scores) {
    auto best = std::max_element(scores.begin(), scores.end());
    return {static_cast<int>(best - scores.begin()), *best};
}

Gate::Gate(float threshold, int stable_frames, int empty_frames, bool adaptive, int objects)
    : threshold_(threshold), stable_frames_(stable_frames), empty_frames_(empty_frames),
      objects_(objects), adaptive_(adaptive) {
    if (objects < 1 || objects > max_objects) throw std::invalid_argument("Sai so nhom hien thi.");
    if (!std::isfinite(threshold) || threshold <= 0.5f || threshold > 1 || stable_frames < 1 ||
        empty_frames < 1)
        throw std::invalid_argument("Can 0.5 < threshold <= 1 va so khung >= 1.");
}

void Gate::reset_streak() {
    previous_ = -1;
    count_ = 0;
    sum_ = 0;
    strong_ = true;
}

int Gate::required() const {
    if (!armed_) return empty_frames_;
    return adaptive_ && strong_ ? std::min(4,stable_frames_) : stable_frames_;
}

int Gate::observe(Decision top, bool snapshot) {
    if (snapshot && !armed_) return 0;
    bool eligible = top.score >= threshold_ && top.score <= 1.001f &&
                    (armed_ ? (top.bin >= 1 && top.bin <= objects_) : top.bin == 0);
    if (snapshot || !eligible || previous_ != top.bin) reset_streak();
    if (!eligible) return 0;
    previous_ = top.bin;
    ++count_;
    sum_ += top.score;
    strong_ = strong_ && top.score >= .95f;
    if (!snapshot && count_ < required()) return 0;

    // Clearing the scene re-arms the gate but leaves the last result visible.
    // Only the next accepted item or an explicit reset changes that result.
    const int accepted = armed_ ? top.bin : 0;
    if (accepted) confirmed_ = {accepted, static_cast<float>(sum_/count_)};
    armed_ = !armed_;
    reset_streak();
    return accepted;
}
