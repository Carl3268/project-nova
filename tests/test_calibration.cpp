// SPDX-License-Identifier: MIT
#include "calibration.hpp"
#include <cmath>
#include <stdexcept>

void expect(bool value) {
    if (!value) throw std::runtime_error("Webcam calibration regression");
}
int main() {
    Calibration c;
    std::array<Calibration::Features,5> v{};
    for (int i=0;i<5;++i) v[i][i]=1;
    const Scores base{0,0,0,.95f,.05f,0,0};
    expect(c.adjust(v[1],base)==base);
    c.toggle();
    c.capture(v[0]);
    c.capture(v[0]);
    expect(c.duplicate() && c.step()==1);
    for (int i=1;i<4;++i) c.capture(v[i]);
    expect(c.step()==4 && c.active() && c.paused() && !c.duplicate());
    c.capture(v[3]);
    expect(!c.paused());
    for (int i=0;i<4;++i) {
        auto s=c.adjust(v[i],base);
        expect(s[i]>.99f && std::abs(std::accumulate(s.begin(),s.end(),0.f)-1.f)<1e-5f);
    }
    expect(c.adjust(v[4],base)==base);
    v[4]={}; v[4][1]=v[4][2]=std::sqrt(.5f);
    expect(c.adjust(v[4],base)==base);
    c.toggle();
    c.capture(v[1]);
    c.toggle();
    expect(c.active() && !c.paused() && c.adjust(v[1],base)[1]>.99f);
    c.reset();
    expect(!c.active() && !c.paused() && c.adjust(v[1],base)==base);
}
