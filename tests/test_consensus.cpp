// SPDX-License-Identifier: MIT
#include "sorter.hpp"
#include <cmath>
#include <stdexcept>

namespace {
void check(bool passed) {
    if (!passed) throw std::runtime_error("Webcam vote regression");
}
}
int main() {
    Gate g(.85f,6,4,true,4);
    g.next();
    auto vote=[&](int id, float point, float minimum=.75f) {
        Scores s{};
        s[id]=point;
        s[id==3?4:3]=1.f-point;
        return g.vote(s,minimum);
    };
    for (int i=0;i<14;++i) check(!vote(i%2?2:4,.93f));
    check(g.armed() && g.progress()==6 && !g.verifying());
    g.next();
    // One wrong frame and a brief dip need not discard the whole item.
    check(!vote(3,.88f) && !vote(3,.84f) && !vote(4,.56f));
    check(!vote(3,.80f) && !vote(3,.87f));
    check(vote(3,.85f)==3 && std::abs(g.confirmed().score-.78f)<1e-5f);
    check(!g.armed() && !vote(3,1.f));
    for (int i=0;i<4;++i) check(!vote(0,.76f));
    check(!g.armed());
    for (int i=0;i<4;++i) check(!vote(0,.90f));
    check(g.armed() && g.confirmed().bin==3);
    // The last two votes must actually support the candidate.
    for (int i=0;i<5;++i) check(!vote(3,.89f));
    check(!vote(2,.55f) && !vote(3,.89f));
    check(vote(3,.89f)==3);
    g.next();
    for (int i=0;i<5;++i) check(!vote(3,.85f));
    check(!vote(5,.61f) && !g.progress());
    for (int i=0;i<3;++i) check(!vote(4,.90f));
    check(vote(4,.90f)==4);
    for (int id : {2,4}) {
        g.next();
        for (int i=0;i<5;++i) check(!vote(id,.88f));
        check(!vote(id,.52f)); // volatile book/paper, despite a high mean
        for (int i=0;i<5;++i) check(!vote(id,.78f));
        check(vote(id,.78f)==id);
    }
    g.next();
    for (int i=0;i<8;++i) check(!vote(1,.92f,.96f));
    g.next();
    for (int i=0;i<5;++i) check(!vote(3,.75f));
    check(vote(3,.75f)==3);
    // Inclusive custom limits, including those not exactly representable in float.
    for (int percent=51; percent<=100; ++percent) {
        const float threshold=percent/100.f;
        for (int id=1; id<=4; ++id) {
            g.next();
            const int frames=threshold>=.9f ? 4 : 6;
            for (int i=1; i<frames; ++i) check(!vote(id,threshold,threshold));
            check(vote(id,threshold,threshold)==id && g.confirmed().score==threshold);
            g.next();
            for (int i=0;i<8;++i) check(!vote(id,threshold-.005f,threshold));
        }
    }
}
