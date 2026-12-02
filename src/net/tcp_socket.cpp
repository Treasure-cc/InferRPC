#include "inferrpc/net/tcp_socket.h"

#include <arpa/inet.h>
#include <cerrno>
#include <poll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <system_error>
#include <utility>

namespace inferrpc::net {
namespace {

[[noreturn]] void throw_system_error(const char* operation, int error = errno)
{
    throw std::system_error(error, std::generic_category(), operation);
}

sockaddr_in ipv4_address(const std::string& ip, std::uint16_t port)
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    if (ip.find('\0') != std::string::npos ||
        ::inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
        throw std::invalid_argument("Expected a numeric IPv4 address: " + ip);
    }
    return address;
}

UniqueFd open_socket()
{
    UniqueFd fd(::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, IPPROTO_TCP));
    if (!fd) {
        throw_system_error("socket");
    }
    return fd;
}

void finish_interrupted_connect(int fd)
{
    pollfd event{fd, POLLOUT, 0};
    int result;
    do {
        result = ::poll(&event, 1, -1);
    } while (result < 0 && errno == EINTR);
    if (result < 0) {
        throw_system_error("poll");
    }

    int error = 0;
    socklen_t size = sizeof(error);
    if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) < 0) {
        throw_system_error("getsockopt(SO_ERROR)");
    }
    if (error != 0) {
        throw_system_error("connect", error);
    }
}

} // namespace

TcpSocket::TcpSocket(UniqueFd fd) noexcept : fd_(std::move(fd)) {}

TcpSocket TcpSocket::connect(const std::string& ip, std::uint16_t port)
{
    const auto address = ipv4_address(ip, port);
    auto fd = open_socket();
    if (::connect(fd.get(), reinterpret_cast<const sockaddr*>(&address),
                  sizeof(address)) < 0) {
        if (errno != EINTR) {
            throw_system_error("connect");
        }
        finish_interrupted_connect(fd.get());
    }
    return TcpSocket(std::move(fd));
}

std::size_t TcpSocket::receive(void* buffer, std::size_t size) const
{
    if (size == 0) {
        return 0;
    }

    ssize_t received;
    do {
        received = ::recv(fd_.get(), buffer, size, 0);
    } while (received < 0 && errno == EINTR);
    if (received < 0) {
        throw_system_error("recv");
    }
    return static_cast<std::size_t>(received);
}

void TcpSocket::send_all(const void* buffer, std::size_t size) const
{
    const auto* next = static_cast<const char*>(buffer);
    while (size > 0) {
        const auto sent = ::send(fd_.get(), next, size, MSG_NOSIGNAL);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw_system_error("send");
        }
        if (sent == 0) {
            throw_system_error("send made no progress", EIO);
        }
        next += sent;
        size -= static_cast<std::size_t>(sent);
    }
}

void TcpSocket::shutdown_write() const
{
    if (::shutdown(fd_.get(), SHUT_WR) < 0) {
        throw_system_error("shutdown");
    }
}

TcpListener::TcpListener(UniqueFd fd) noexcept : fd_(std::move(fd)) {}

TcpListener TcpListener::listen(const std::string& ip, std::uint16_t port,
                                int backlog)
{
    const auto address = ipv4_address(ip, port);
    auto fd = open_socket();
    const int reuse = 1;
    if (::setsockopt(fd.get(), SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        throw_system_error("setsockopt(SO_REUSEADDR)");
    }
    if (::bind(fd.get(), reinterpret_cast<const sockaddr*>(&address),
               sizeof(address)) < 0) {
        throw_system_error("bind");
    }
    if (::listen(fd.get(), backlog) < 0) {
        throw_system_error("listen");
    }
    return TcpListener(std::move(fd));
}

std::uint16_t TcpListener::local_port() const
{
    sockaddr_in address{};
    socklen_t size = sizeof(address);
    if (::getsockname(fd_.get(), reinterpret_cast<sockaddr*>(&address), &size) < 0) {
        throw_system_error("getsockname");
    }
    return ntohs(address.sin_port);
}

TcpSocket TcpListener::accept() const
{
    int fd;
    do {
        fd = ::accept4(fd_.get(), nullptr, nullptr, SOCK_CLOEXEC);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0) {
        throw_system_error("accept4");
    }
    return TcpSocket(UniqueFd(fd));
}

} // namespace inferrpc::net
