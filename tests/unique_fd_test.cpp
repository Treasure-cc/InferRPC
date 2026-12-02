#include "inferrpc/net/unique_fd.h"

#include <cerrno>
#include <fcntl.h>
#include <iostream>
#include <type_traits>
#include <utility>

using inferrpc::net::UniqueFd;

static_assert(!std::is_copy_constructible_v<UniqueFd>);
static_assert(!std::is_copy_assignable_v<UniqueFd>);
static_assert(std::is_nothrow_move_constructible_v<UniqueFd>);
static_assert(std::is_nothrow_move_assignable_v<UniqueFd>);

bool is_closed(int fd)
{
    return ::fcntl(fd, F_GETFD) == -1 && errno == EBADF;
}

int main()
{
    const UniqueFd empty;
    if (empty || empty.get() != -1) {
        std::cerr << "Default descriptor must be invalid\n";
        return 1;
    }

    int descriptors[2];
    if (::pipe(descriptors) == -1) {
        std::cerr << "Failed to open test pipe\n";
        return 1;
    }

    {
        UniqueFd reader(descriptors[0]);
        UniqueFd writer(descriptors[1]);
        UniqueFd moved(std::move(reader));
        if (reader || moved.get() != descriptors[0]) {
            std::cerr << "Move construction must transfer ownership\n";
            return 1;
        }

        writer = std::move(moved);
        if (moved || writer.get() != descriptors[0] || !is_closed(descriptors[1]) ||
            ::fcntl(descriptors[0], F_GETFD) == -1) {
            std::cerr << "Move assignment must close the old descriptor and transfer ownership\n";
            return 1;
        }
    }

    if (!is_closed(descriptors[0])) {
        std::cerr << "Destruction must close the owned descriptor\n";
        return 1;
    }
}
