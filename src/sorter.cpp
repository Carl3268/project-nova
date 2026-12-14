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

Scores Routes::reorder(const Scores &raw, float cover) const {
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
    // The secondary classifier only resolves a book/sheet versus notebook.
    // Preserve the hidden classes, pen and all custom label maps.
    const int top = strongest(sorted).bin;
    if (classes==8 && name[2]=="giay" && name[3]=="vo" && name[4]=="sach" &&
        (top==2 || top==4) && cover>0.f && cover<=1.f) {
        const float transfer = cover * (sorted[2]+sorted[4]);
        sorted[2] *= 1.f-cover;
        sorted[4] *= 1.f-cover;
        sorted[3] += transfer;
    }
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
    voting_ = false;
}

int Gate::required() const {
    if (!armed_) return empty_frames_;
    return adaptive_ && strong_ ? std::min(4,stable_frames_) : stable_frames_;
}

int Gate::observe(Decision top, bool snapshot) {
    if (snapshot && !armed_) return 0;
    bool eligible = top.score >= threshold_ && top.score <= 1.001f &&
                    (armed_ ? (top.bin >= 1 && top.bin <= objects_) : top.bin == 0);
    if (voting_ || snapshot || !eligible || previous_ != top.bin) reset_streak();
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

int Gate::vote(Scores &scores, float minimum) {
    const auto latest = strongest(scores);
    if (!armed_ || !adaptive_ || stable_frames_ != window)
        return observe(latest);
    if (!std::isfinite(minimum) || minimum <= .5f || minimum > 1.f)
        throw std::invalid_argument("Sai nguong trung binh.");
    // A background or rejected class is a scene boundary, never an outlier.
    if (latest.bin < 1 || latest.bin > objects_) {
        reset_streak();
        return 0;
    }
    if (!voting_) reset_streak();
    voting_ = true;
    if (count_ == window) {
        std::move(recent_.begin()+1, recent_.end(), recent_.begin());
        --count_;
    }
    recent_[count_++] = scores;
    const int id = latest.bin;
    strong_ = true;
    for (int i=std::max(0,count_-4); i<count_; ++i)
        strong_ = strong_ && recent_[i][id] >= std::max(.90f,minimum);
    const int n = std::min(count_,required());
    // Summing six equal floats in float can round the mean below the
    // inclusive cutoff and introduce variance in a perfectly steady scene.
    std::array<double,max_classes> totals{};
    int wins = 0;
    for (int i=count_-n; i<count_; ++i) {
        wins += strongest(recent_[i]).bin == id;
        for (int j=0; j<max_classes; ++j) totals[j] += recent_[i][j];
    }
    for (int j=0; j<max_classes; ++j)
        scores[j] = static_cast<float>(totals[j]/n);
    // One noisy prediction is tolerated. Never confirm an older object
    // while a different object is taking the lead.
    if (n < required() || scores[id] < minimum || wins < n-1 ||
        latest.score < .50f || strongest(recent_[count_-2]).bin != id) return 0;
    // Printed covers can alternate between book and sheet as the webcam moves.
    // For these two rivals, discount a volatile six-frame lead by one SD.
    if (!strong_ && objects_==4 && (id==2 || id==4)) {
        const double mean = totals[id]/n;
        double variance = 0.;
        for (int i=0; i<n; ++i) {
            const double deviation = recent_[i][id] - mean;
            variance += deviation * deviation;
        }
        if (mean - std::sqrt(variance/n) < minimum) return 0;
    }
    confirmed_ = {id, scores[id]};
    armed_ = false;
    reset_streak();
    return id;
}
