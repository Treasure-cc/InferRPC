#include "inferrpc/net/epoll_poller.h"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <sys/socket.h>
#include <system_error>

namespace {

using inferrpc::net::EpollPoller;
using inferrpc::net::UniqueFd;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void test_registration()
{
    EpollPoller poller;
    int descriptors[2];
    require(::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, descriptors) == 0,
            "Failed to open test socket pair");
    const UniqueFd watched(descriptors[0]);
    const UniqueFd peer(descriptors[1]);

    constexpr std::uint64_t read_token = 0x12345678ABCDEF00;
    poller.add(watched.get(), EPOLLIN, read_token);
    require(poller.wait(0).empty(), "An empty stream must not report readable");

    const char byte = 'a';
    require(::send(peer.get(), &byte, sizeof(byte), MSG_NOSIGNAL) == sizeof(byte),
            "Failed to send test byte");
    const auto readable = poller.wait(1000);
    require(readable.size() == 1 && readable[0].token == read_token &&
            (readable[0].events & EPOLLIN) != 0, "Expected the registered readable event");

    char received = 0;
    require(::recv(watched.get(), &received, sizeof(received), 0) == sizeof(received) &&
            received == byte, "Unexpected byte on the watched socket");

    constexpr std::uint64_t write_token = 42;
    poller.modify(watched.get(), EPOLLOUT, write_token);
    const auto writable = poller.wait(1000);
    require(writable.size() == 1 && writable[0].token == write_token &&
            (writable[0].events & EPOLLOUT) != 0, "Expected the updated writable event");

    try {
        poller.add(watched.get(), EPOLLIN, read_token);
        throw std::runtime_error("Duplicate registration succeeded");
    } catch (const std::system_error& error) {
        require(error.code() == std::errc::file_exists, "Expected EEXIST from duplicate registration");
    }

    poller.remove(watched.get());
    require(poller.wait(0).empty(), "Removed descriptors must stop producing events");
}

void test_timeout()
{
    EpollPoller poller;
    constexpr int timeout_ms = 20;
    const auto start = std::chrono::steady_clock::now();
    require(poller.wait(timeout_ms).empty(), "Expected an empty batch on timeout");
    require(std::chrono::steady_clock::now() - start >= std::chrono::milliseconds(timeout_ms),
            "Wait returned before its timeout");

    try {
        static_cast<void>(poller.wait(-2));
        throw std::runtime_error("Invalid negative timeout was accepted");
    } catch (const std::invalid_argument&) {
    }
}

} // namespace

int main()
{
    try {
        test_registration();
        test_timeout();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
