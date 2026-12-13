// SPDX-License-Identifier: MIT
#include "serial.hpp"
#include <algorithm>
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <thread>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

namespace {
[[noreturn]] void io_error(const char *action) {
#ifdef _WIN32
    throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), action);
#else
    throw std::system_error(errno, std::generic_category(), action);
#endif
}
} // namespace

struct Board::Port {
#ifdef _WIN32
    HANDLE fd = INVALID_HANDLE_VALUE;
    ~Port() {
        if (fd != INVALID_HANDLE_VALUE)
            CloseHandle(fd);
    }
    void open(const std::string &name) {
        auto path = name.rfind("\\\\.\\", 0) == 0 ? name : "\\\\.\\" + name;
        fd = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0,
                         nullptr);
        if (fd == INVALID_HANDLE_VALUE)
            io_error("Mo cong COM");
        DCB dcb{};
        dcb.DCBlength = sizeof(dcb);
        if (!GetCommState(fd, &dcb))
            io_error("Doc cau hinh COM");
        dcb.BaudRate = CBR_115200;
        dcb.ByteSize = 8;
        dcb.Parity = NOPARITY;
        dcb.StopBits = ONESTOPBIT;
        dcb.fBinary = TRUE;
        dcb.fParity = dcb.fOutxCtsFlow = dcb.fOutxDsrFlow = FALSE;
        dcb.fOutX = dcb.fInX = dcb.fDsrSensitivity = dcb.fAbortOnError = FALSE;
        dcb.fDtrControl = DTR_CONTROL_ENABLE;
        dcb.fRtsControl = RTS_CONTROL_DISABLE;
        if (!SetCommState(fd, &dcb))
            io_error("Dat 115200 8N1");
        COMMTIMEOUTS t{};
        t.ReadIntervalTimeout = MAXDWORD; // Return immediately with available bytes.
        t.WriteTotalTimeoutConstant = 200;
        if (!SetCommTimeouts(fd, &t))
            io_error("Dat timeout COM");
        if (!PurgeComm(fd, PURGE_RXCLEAR | PURGE_TXCLEAR))
            io_error("Xoa du lieu COM cu");
    }
    int read_some(char *buf, int length) {
        DWORD received = 0;
        if (!ReadFile(fd, buf, length, &received, nullptr))
            io_error("Doc COM");
        return static_cast<int>(received);
    }
    void send(const std::string &line) {
        DWORD n = 0;
        if (!WriteFile(fd, line.data(), static_cast<DWORD>(line.size()), &n, nullptr))
            io_error("Gui COM");
        if (n != line.size())
            throw std::runtime_error("Gui COM khong tron ven. Kiem tra khay.");
    }
#else
    int fd = -1;
    ~Port() {
        if (fd >= 0)
            ::close(fd);
    }
    void open(const std::string &path) {
        fd = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd < 0)
            io_error("Mo cong serial");
        termios t{};
        if (tcgetattr(fd, &t) < 0)
            io_error("Doc termios");
        cfmakeraw(&t);
        cfsetispeed(&t, B115200);
        cfsetospeed(&t, B115200);
        t.c_cflag |= CLOCAL | CREAD;
#ifdef CRTSCTS
        t.c_cflag &= ~CRTSCTS;
#endif
        if (tcsetattr(fd, TCSANOW, &t) < 0 || tcflush(fd, TCIOFLUSH) < 0)
            io_error("Dat termios");
    }
    int read_some(char *buf, int length) {
        pollfd p{fd, POLLIN, 0};
        int ready = ::poll(&p, 1, 0);
        if (ready < 0 && errno == EINTR)
            return 0;
        if (ready < 0)
            io_error("Tham do serial");
        if (p.revents & (POLLERR | POLLHUP | POLLNVAL))
            throw std::runtime_error("Mat ket noi Arduino.");
        if (!(p.revents & POLLIN))
            return 0;
        auto n = ::read(fd, buf, length);
        if (n < 0 && (errno == EAGAIN || errno == EINTR))
            return 0;
        if (n < 0)
            io_error("Doc serial");
        return static_cast<int>(n);
    }
    void send(const std::string &line) {
        auto n = ::write(fd, line.data(), line.size());
        if (n < 0)
            io_error("Gui serial");
        if (static_cast<size_t>(n) != line.size())
            throw std::runtime_error("Gui serial khong tron ven. Kiem tra khay.");
    }
#endif
};

bool Board::next_line(std::string &line) {
    auto end = partial_.find('\n');
    if (end == std::string::npos) {
        char buf[96];
        int count = port_->read_some(buf, sizeof(buf));
        partial_.append(buf, static_cast<size_t>(count));
        end = partial_.find('\n');
    }
    if ((end == std::string::npos ? partial_.size() : end) > 80)
        throw std::runtime_error("Phan hoi serial qua dai. Kiem tra dung firmware.");
    if (end == std::string::npos)
        return false;
    line = partial_.substr(0, end);
    partial_.erase(0, end + 1);
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return true;
}

Board::Board(const std::string &port) : port_(std::make_unique<Port>()) {
    port_->open(port);
    auto until = Clock::now() + 6s;
    auto next_ping = Clock::now();
    while (Clock::now() < until) {
        if (Clock::now() >= next_ping) {
            port_->send("HELLO\n");
            next_ping = Clock::now() + 300ms;
        }
        std::string line;
        while (next_line(line)) {
            if (line == "RAC1 READY" || line == "RAC1 SENSOR") {
                sensor_ = line == "RAC1 SENSOR";
                return;
            }
            if (line == "ERR RESET")
                throw std::runtime_error("Kiem tra khay va cam bien, sau do reset bo.");
        }
        std::this_thread::sleep_for(15ms);
    }
    throw std::runtime_error(
        "Khong nhan RAC1 READY. Kiem tra cong, firmware, nguon va Serial Monitor.");
}
Board::~Board() = default;

void Board::start(int bin) {
    if (busy() || bin < 1 || bin > 3)
        throw std::logic_error("Lenh gat sai trang thai.");
    port_->send("SORT " + std::to_string(bin) + "\n");
    pending_ = bin;
    deadline_ = Clock::now() + 4s;
}

int Board::poll() {
    int completed = 0;
    std::string line;
    while (next_line(line)) {
        if (line == (sensor_ ? "RAC1 SENSOR" : "RAC1 READY"))
            continue; // An extra HELLO may already be in flight.
        if (line == "ERR BLOCKED")
            throw BoardFault(BoardFault::Blocked, "Tia bi chan. Kiem tra mang va cam bien, sau do reset bo.");
        if (line == "ERR NO_DROP")
            throw BoardFault(BoardFault::NoDrop, "Chua xac nhan vat roi. Kiem tra khay va cam bien, sau do reset bo.");
        if (busy() && line == "DONE " + std::to_string(pending_)) {
            completed = pending_;
            pending_ = 0;
        } else {
            throw std::runtime_error("Arduino tra loi ngoai du kien: " + line + ". Kiem tra khay.");
        }
    }
    if (busy() && Clock::now() >= deadline_)
        throw BoardFault(BoardFault::Timeout, "Het 4 giay cho DONE. Dung gui lenh, kiem tra vat va nguon servo.");
    return completed;
}
