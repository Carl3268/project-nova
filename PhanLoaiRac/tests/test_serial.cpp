// SPDX-License-Identifier: MIT
#include "serial.hpp"
#include <chrono>
#include <cstdlib>
#include <fcntl.h>
#include <future>
#include <iostream>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
namespace {
struct Pty {
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK);
    ~Pty() {
        if (master >= 0)
            close(master);
    }
};
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
std::string read_line(int fd) {
    std::string s;
    auto deadline = Clock::now() + 5s;
    while (Clock::now() < deadline) {
        pollfd p{fd, POLLIN, 0};
        if (::poll(&p, 1, 30) > 0) {
            char c;
            if (::read(fd, &c, 1) == 1) {
                if (c == '\n')
                    return s;
                s += c;
            } else
                std::this_thread::sleep_for(5ms);
        }
    }
    throw std::runtime_error("Peer did not receive a complete line");
}
void send(int fd, const std::string &s) {
    check(write(fd, s.data(), s.size()) == static_cast<ssize_t>(s.size()), "PTY write");
}
} // namespace
int main() {
    try {
        Pty p;
        check(p.master >= 0 && grantpt(p.master) == 0 && unlockpt(p.master) == 0, "PTY setup");
        std::string name = ptsname(p.master);
        auto peer = std::async(std::launch::async, [&] {
            check(read_line(p.master) == "HELLO", "Handshake");
            send(p.master, "RAC1 RE");
            std::this_thread::sleep_for(20ms);
            send(p.master, "ADY\r\n");
            check(read_line(p.master) == "SORT 2", "Wire mapping");
            send(p.master, "DONE ");
            std::this_thread::sleep_for(20ms);
            send(p.master, "2\r\n");
            check(read_line(p.master) == "SORT 3", "Second command");
        });
        Board board(name);
        board.start(2);
        int done = 0;
        while (!done) {
            done = board.poll();
            std::this_thread::sleep_for(5ms);
        }
        check(done == 2 && !board.busy(), "Matching completion");
        board.start(3);
        peer.get();
        bool timeout = false;
        try {
            while (board.busy()) {
                board.poll();
                std::this_thread::sleep_for(10ms);
            }
        } catch (const std::runtime_error &e) {
            timeout = std::string(e.what()).find("DONE") != std::string::npos;
        }
        check(timeout, "Missing DONE must stop");
        pollfd extra{p.master, POLLIN, 0};
        check(::poll(&extra, 1, 50) == 0, "No automatic second SORT after timeout");
        std::cout << "USB protocol passed on pseudo-terminal.\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
