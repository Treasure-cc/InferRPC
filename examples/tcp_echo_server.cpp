#include "inferrpc/net/tcp_socket.h"

#include <array>
#include <exception>
#include <iostream>

int main()
{
    try {
        const auto listener = inferrpc::net::TcpListener::listen("127.0.0.1", 0);
        std::cout << "Listening on 127.0.0.1:" << listener.local_port() << std::endl;

        const auto client = listener.accept();
        std::array<char, 4096> buffer{};
        while (const auto received = client.receive(buffer.data(), buffer.size())) {
            client.send_all(buffer.data(), received);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
