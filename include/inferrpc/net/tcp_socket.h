#ifndef INFERRPC_NET_TCP_SOCKET_H
#define INFERRPC_NET_TCP_SOCKET_H

#include "inferrpc/net/unique_fd.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace inferrpc::net {

class TcpListener;

// A blocking IPv4 byte stream. System call failures throw std::system_error.
class TcpSocket
{
public:
    static TcpSocket connect(const std::string& ip, std::uint16_t port);

    // Reads up to size bytes. For nonzero size, zero indicates peer EOF.
    std::size_t receive(void* buffer, std::size_t size) const;

    // Sends all bytes or throws. On failure, a prefix may have been sent.
    void send_all(const void* buffer, std::size_t size) const;
    void shutdown_write() const;

private:
    friend class TcpListener;
    explicit TcpSocket(UniqueFd fd) noexcept;
    UniqueFd fd_;
};

// Accepts blocking connections on a numeric IPv4 address.
class TcpListener
{
public:
    static TcpListener listen(const std::string& ip, std::uint16_t port,
                              int backlog = 128);
    std::uint16_t local_port() const;
    TcpSocket accept() const;

private:
    explicit TcpListener(UniqueFd fd) noexcept;
    UniqueFd fd_;
};

} // namespace inferrpc::net

#endif
