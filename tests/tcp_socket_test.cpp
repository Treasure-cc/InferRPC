#include "inferrpc/net/tcp_socket.h"

#include <array>
#include <cerrno>
#include <csignal>
#include <iostream>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <system_error>

namespace {

using inferrpc::net::TcpListener;
using inferrpc::net::TcpSocket;
using inferrpc::net::UniqueFd;

constexpr char loopback[] = "127.0.0.1";

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Operation>
void expect_error(int expected, Operation operation)
{
    try {
        operation();
    } catch (const std::system_error& error) {
        if (error.code() == std::error_code(expected, std::generic_category())) {
            return;
        }
        throw;
    }
    throw std::runtime_error("Expected socket error " + std::to_string(expected));
}

std::string read_to_eof(const TcpSocket& socket)
{
    std::string bytes;
    std::array<char, 2> buffer{};
    while (const auto size = socket.receive(buffer.data(), buffer.size())) {
        bytes.append(buffer.data(), size);
    }
    return bytes;
}

void test_echo_and_half_close()
{
    const auto listener = TcpListener::listen(loopback, 0);
    const auto port = listener.local_port();
    require(port != 0, "Kernel must assign a listening port");
    const auto client = TcpSocket::connect(loopback, port);
    const auto server = listener.accept();

    const std::string message("ab\0cd\xff", 6);
    client.send_all(nullptr, 0);
    client.send_all(message.data(), 2);
    client.send_all(message.data() + 2, message.size() - 2);
    client.shutdown_write();

    require(server.receive(nullptr, 0) == 0, "Zero-length read must return zero");
    const auto request = read_to_eof(server);
    require(request == message, "Server must receive the entire binary message");
    server.send_all(request.data(), request.size());
    server.shutdown_write();
    require(read_to_eof(client) == message, "Client must receive the echoed bytes");

    expect_error(EPIPE, [&] { client.send_all(message.data(), message.size()); });
}

void test_address_errors()
{
    try {
        TcpSocket::connect("256.1.2.3", 12345);
        throw std::runtime_error("Invalid IPv4 address was accepted");
    } catch (const std::invalid_argument&) {
    }

    const auto listener = TcpListener::listen(loopback, 0);
    expect_error(EADDRINUSE, [&] { TcpListener::listen(loopback, listener.local_port()); });
}

void test_connection_refused()
{
    // Keep the port reserved with a bound TCP socket that does not listen.
    const UniqueFd socket(::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, IPPROTO_TCP));
    require(static_cast<bool>(socket), "Failed to open test socket");
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    auto* endpoint = reinterpret_cast<sockaddr*>(&address);
    socklen_t size = sizeof(address);
    require(::bind(socket.get(), endpoint, size) == 0, "Failed to reserve loopback port");
    require(::getsockname(socket.get(), endpoint, &size) == 0, "Failed to read loopback port");
    expect_error(ECONNREFUSED, [&] { TcpSocket::connect(loopback, ntohs(address.sin_port)); });
}

} // namespace

int main()
{
    try {
        require(std::signal(SIGPIPE, SIG_DFL) != SIG_ERR, "Failed to set default SIGPIPE handler");
        test_echo_and_half_close();
        test_address_errors();
        test_connection_refused();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
