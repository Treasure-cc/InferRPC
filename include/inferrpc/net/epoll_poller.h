#ifndef INFERRPC_NET_EPOLL_POLLER_H
#define INFERRPC_NET_EPOLL_POLLER_H

#include "inferrpc/net/unique_fd.h"

#include <cstdint>
#include <sys/epoll.h>
#include <vector>

namespace inferrpc::net {

struct EpollEvent
{
    std::uint64_t token;
    std::uint32_t events;
};

class EpollPoller
{
public:
    EpollPoller();

    // The caller owns fd and assigns a token to identify the registration.
    // The interest mask uses Linux EPOLL* flags.
    void add(int fd, std::uint32_t events, std::uint64_t token);
    void modify(int fd, std::uint32_t events, std::uint64_t token);
    void remove(int fd);

    // Returns one batch of ready events, or an empty vector on timeout.
    // Pass -1 to wait indefinitely or 0 to check readiness without blocking.
    // System call failures throw std::system_error.
    [[nodiscard]] std::vector<EpollEvent> wait(int timeout_ms);

private:
    UniqueFd fd_;
};

} // namespace inferrpc::net

#endif
