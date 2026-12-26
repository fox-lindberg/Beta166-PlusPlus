// File: TcpSocket.hpp
// Role: Thin POSIX TCP socket wrapper for Beta 1.6.6 Protocol v13 networking.
#pragma once

#include "b166/util/Types.hpp"

#include <cstddef>
#include <string>

namespace b166::net {

class TcpSocket {
public:
    TcpSocket() noexcept = default;
    explicit TcpSocket(int fd) noexcept : fd_(fd) {}
    ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    bool isValid() const noexcept { return fd_ >= 0; }
    bool connect(const std::string& host, u16 port);
    bool listen(u16 port, int backlog = 16);
    TcpSocket accept();

    std::size_t sendAll(const u8* data, std::size_t size);
    std::size_t recvSome(u8* dst, std::size_t maxSize);
    void close() noexcept;

private:
    int fd_ = -1;
};

} // namespace b166::net
