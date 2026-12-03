#include "inferrpc/net/epoll_poller.h"

#include <array>
#include <cerrno>
#include <chrono>
#include <stdexcept>
#include <system_error>

namespace inferrpc::net {
namespace {

void update_interest(int epoll_fd, int operation, int fd, std::uint32_t events,
                     std::uint64_t token, const char* operation_name)
{
    epoll_event event{};
    event.events = events;
    event.data.u64 = token;
    if (::epoll_ctl(epoll_fd, operation, fd, &event) < 0) {
        throw std::system_error(errno, std::generic_category(), operation_name);
    }
}

} // namespace

EpollPoller::EpollPoller() : fd_(::epoll_create1(EPOLL_CLOEXEC))
{
    if (!fd_) {
        throw std::system_error(errno, std::generic_category(), "epoll_create1");
    }
}

void EpollPoller::add(int fd, std::uint32_t events, std::uint64_t token)
{
    update_interest(fd_.get(), EPOLL_CTL_ADD, fd, events, token, "epoll_ctl(ADD)");
}

void EpollPoller::modify(int fd, std::uint32_t events, std::uint64_t token)
{
    update_interest(fd_.get(), EPOLL_CTL_MOD, fd, events, token, "epoll_ctl(MOD)");
}

void EpollPoller::remove(int fd)
{
    if (::epoll_ctl(fd_.get(), EPOLL_CTL_DEL, fd, nullptr) < 0) {
        throw std::system_error(errno, std::generic_category(), "epoll_ctl(DEL)");
    }
}

std::vector<EpollEvent> EpollPoller::wait(int timeout_ms)
{
    if (timeout_ms < -1) {
        throw std::invalid_argument("Epoll timeout must be -1 or nonnegative");
    }

    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::milliseconds;
    const auto deadline = Clock::now() + Milliseconds(timeout_ms);

    std::array<epoll_event, 64> ready;
    int count;
    while ((count = ::epoll_wait(fd_.get(), ready.data(),
                                 static_cast<int>(ready.size()), timeout_ms)) < 0) {
        if (errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "epoll_wait");
        }
        if (timeout_ms >= 0) {
            const auto remaining = deadline - Clock::now();
            if (remaining <= Clock::duration::zero()) {
                return {};
            }
            timeout_ms = static_cast<int>(std::chrono::ceil<Milliseconds>(remaining).count());
        }
    }

    std::vector<EpollEvent> result;
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        result.push_back({ready[i].data.u64, ready[i].events});
    }
    return result;
}

} // namespace inferrpc::net
