// SPDX-License-Identifier: MIT
#include "sorter.hpp"
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
void check(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F> void rejected(F f) {
    bool failed = false;
    try {
        f();
    } catch (const std::exception &) {
        failed = true;
    }
    check(failed, "Expected rejection");
}
Routes parse(const char *labels, const char *bins = "0 empty\n1 can\n2 paper\n3 bag\n") {
    std::istringstream l(labels), b(bins);
    return Routes::read(l, b);
}
} // namespace

int main() {
    try {
        auto r = parse("\xEF\xBB\xBF"
                       "0 bag\r\n1 empty\r\n2 paper\r\n3 can\r\n");
        auto s = r.reorder({.9f, .05f, .03f, .02f});
        check(strongest(s).bin == 3, "Map by name even if label order changes");
        check(parse("bag\npaper\ncan\nempty").output_to_bin[0] == 3, "Plain text labels");
        rejected([] { parse("0 bag\n2 empty\n1 paper\n3 can"); });
        rejected([] { parse("bag\nbag\npaper\ncan"); });
        rejected([] { parse("bag\npaper\ncan\nother"); });
        rejected([] { parse("bag\npaper\ncan\nempty", "0 empty\n1 can\n1 paper\n3 bag"); });
        rejected([&] { r.reorder({0, 1, 0, std::numeric_limits<float>::quiet_NaN()}); });
        rejected([&] { r.reorder({.1f, .1f, .1f, .1f}); });
        rejected([] { Gate invalid(.5f, 2, 2); });
        auto five = parse("other\nbag\nempty\ncan\npaper", "0 empty\n1 can\n2 paper\n3 bag\n4 other");
        auto unknown = strongest(five.reorder({1,0,0,0,0}));
        Gate reject(.85f, 2, 1);
        reject.observe({0,1});
        reject.observe({1,1});
        for (int i = 0; i < 12; ++i)
            check(!reject.observe(unknown), "Never sort an unknown object");
        check(reject.armed() && !reject.observe({1,1}), "Unknown breaks a streak");
        check(reject.observe({1,1}) == 1, "Accept after new stable frames");
        auto eight = parse("can\nsheet\nbag\nempty\nother\npen\nnotebook\nbook",
            "0 empty\n1 pen\n2 sheet\n3 notebook\n4 book\n5 other\n6 can\n7 bag");
        check(eight.objects()==4 && eight.demo_frames()==9, "Four school objects");
        check(strongest(eight.reorder({0,0,0,0,0,0,0,1})).bin==4, "Book output");
        check(!five.visible(4) && !eight.visible(5) && eight.visible(4), "Hidden class range");
        auto school=parse("but\ngiay\nvo\nsach\nempty\nother\ncan\nbag",
            "0 empty\n1 but\n2 giay\n3 vo\n4 sach\n5 other\n6 can\n7 bag");
        auto corrected=school.reorder({0,.2f,0,.75f,0,.05f},.9f);
        check(strongest(corrected).bin==3 && corrected[5]==.05f,"cover preserves rejection");
        check(school.reorder({1,0,0,0},1)[1]==1 && school.reorder({0,0,0,0,0,1},1)[5]==1,
              "cover cannot override pen or hidden class");
        check(eight.reorder({0,0,0,0,0,0,0,1},1)[4]==1,"custom mapping unchanged");
        Gate books(.85f,6,4,true,eight.objects());
        books.next();
        for (int id : {5,6,7}) check(!books.observe({id,1},true), "Never show hidden classes");
        for (int i=0;i<3;++i) check(!books.observe({3,.99f}), "Wait for notebook");
        for (int i=0;i<3;++i) check(!books.observe({4,.99f}), "Book resets notebook streak");
        check(books.observe({4,.99f})==4 && !books.armed(), "Book confirmed once");
        Gate gate(.85f, 3, 2);
        for (int i = 0; i < 5; ++i)
            check(!gate.observe({1, .99f}), "Start with clear tray");
        gate.observe({0, .9f});
        gate.observe({0, .82f});
        gate.observe({0, .92f});
        check(!gate.armed(), "Weak empty frame resets streak");
        gate.observe({0, .91f});
        check(gate.armed(), "Armed after two good empty frames");
        gate.observe({2, .99f});
        gate.observe({2, .99f});
        gate.observe({3, .99f});
        gate.observe({3, .8f});
        check(!gate.observe({3, .85f}) && !gate.observe({3, .90f}), "Object needs complete streak");
        check(gate.observe({3, .99f}) == 3, "Third confident frame sends bin 3");
        for (int i = 0; i < 12; ++i)
            check(!gate.observe({3, .99f}), "Same item sent repeatedly");
        gate.observe({0, .99f});
        gate.observe({1, .99f});
        gate.observe({0, .99f});
        check(!gate.armed(), "Interrupted empty streak");
        gate.observe({0, .99f});
        gate.observe({1, .9f});
        gate.observe({1, .9f});
        check(gate.observe({1, .9f}) == 1, "New item after clearing");
        std::cout << "Routing, score validation and debounce passed.\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
