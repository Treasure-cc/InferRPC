#ifndef INFERRPC_NET_UNIQUE_FD_H
#define INFERRPC_NET_UNIQUE_FD_H

#include <cerrno>
#include <unistd.h>
#include <utility>

namespace inferrpc::net {

class UniqueFd
{
public:
    explicit UniqueFd(int fd = -1) noexcept : fd_(fd) {}

    ~UniqueFd() { close(); }

    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;

    UniqueFd(UniqueFd&& other) noexcept
        : fd_(std::exchange(other.fd_, -1)) {}

    UniqueFd& operator=(UniqueFd&& other) noexcept
    {
        if (this != &other) {
            close();
            fd_ = std::exchange(other.fd_, -1);
        }
        return *this;
    }

    int get() const noexcept { return fd_; }
    explicit operator bool() const noexcept { return fd_ >= 0; }

private:
    void close() noexcept
    {
        if (fd_ >= 0) {
            const int saved_errno = errno;
            // Linux releases the descriptor even when close reports EINTR.
            ::close(fd_);
            errno = saved_errno;
        }
    }

    int fd_;
};

} // namespace inferrpc::net

#endif
