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
    expect(c.step()==4 && !c.active() && c.paused() && !c.duplicate());
    c.capture(v[3]);
    expect(c.active() && !c.paused());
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
    // Even all five (or four for an old model) staged samples can be canceled.
    c.toggle();
    for (int i=0;i<c.size();++i) c.capture(v[(i+1)%c.size()]);
    expect(c.complete());
    c.toggle();
    expect(c.active() && c.adjust(v[1],base)[1]>.99f);
    c.reset();
    expect(!c.active() && !c.paused() && c.adjust(v[1],base)==base);

    Calibration quick(4);
    Scores book{0,0,.02f,0,.98f}, sheet{0,0,.95f,.05f}, pen{0,1}, hidden{0,0,0,0,0,1};
    expect(quick.remember(v[0]));
    for (int i=0;i<12;++i) expect(!quick.remember(v[0]));
    expect(quick.notebooks()==1);
    expect(quick.adjust(v[0],book)[3]>.95f && quick.adjust(v[0],sheet)[3]>.95f);
    expect(quick.adjust(v[1],book)==book && quick.adjust(v[0],pen)==pen);
    expect(quick.adjust(v[0],hidden)==hidden);
    quick.remember(v[1]);
    quick.remember(v[2]);
    quick.remember(v[3]);
    expect(quick.notebooks()==3 && quick.adjust(v[0],book)==book);
    expect(quick.adjust(v[3],book)[3]>.95f);
    quick.reset();
    expect(quick.notebooks()==0 && quick.adjust(v[3],book)==book);
}
