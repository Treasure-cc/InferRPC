#include "inferrpc/net/tcp_socket.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <system_error>

int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Usage: tcp_echo_client <port> <message>\n";
        return 1;
    }

    const std::string_view port_arg(argv[1]);
    std::uint16_t port = 0;
    const auto* port_end = port_arg.data() + port_arg.size();
    const auto parsed = std::from_chars(port_arg.data(), port_end, port);
    if (parsed.ec != std::errc{} || parsed.ptr != port_end || port == 0) {
        std::cerr << "Expected a TCP port between 1 and 65535\n";
        return 1;
    }

    try {
        const auto server = inferrpc::net::TcpSocket::connect("127.0.0.1", port);
        std::string_view remaining(argv[2]);
        std::array<char, 4096> buffer{};
        while (!remaining.empty()) {
            const auto size = std::min(remaining.size(), buffer.size());
            server.send_all(remaining.data(), size);
            std::size_t echoed = 0;
            while (echoed < size) {
                const auto received = server.receive(buffer.data() + echoed, size - echoed);
                if (received == 0) {
                    throw std::runtime_error("Server closed before echoing the message");
                }
                echoed += received;
            }
            std::cout.write(buffer.data(), static_cast<std::streamsize>(echoed));
            remaining.remove_prefix(size);
        }
        server.shutdown_write();
        if (server.receive(buffer.data(), buffer.size()) != 0) {
            throw std::runtime_error("Server sent unexpected trailing data");
        }
        std::cout << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
