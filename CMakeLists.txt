cmake_minimum_required(VERSION 3.16)

project(InferRPC VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(infer_rpc src/main.cpp)

target_include_directories(infer_rpc PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(infer_rpc PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_library(infer_rpc_net
    src/net/epoll_poller.cpp
    src/net/tcp_socket.cpp
)
target_include_directories(infer_rpc_net PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_options(infer_rpc_net PRIVATE -Wall -Wextra -Wpedantic)

add_executable(tcp_echo_server examples/tcp_echo_server.cpp)
target_link_libraries(tcp_echo_server PRIVATE infer_rpc_net)

add_executable(tcp_echo_client examples/tcp_echo_client.cpp)
target_link_libraries(tcp_echo_client PRIVATE infer_rpc_net)

enable_testing()
add_test(NAME startup_test COMMAND infer_rpc)

add_executable(unique_fd_test tests/unique_fd_test.cpp)
target_link_libraries(unique_fd_test PRIVATE infer_rpc_net)
add_test(NAME unique_fd_test COMMAND unique_fd_test)

add_executable(tcp_socket_test tests/tcp_socket_test.cpp)
target_link_libraries(tcp_socket_test PRIVATE infer_rpc_net)
add_test(NAME tcp_socket_test COMMAND tcp_socket_test)
set_tests_properties(tcp_socket_test PROPERTIES TIMEOUT 10)

add_executable(epoll_poller_test tests/epoll_poller_test.cpp)
target_link_libraries(epoll_poller_test PRIVATE infer_rpc_net)
add_test(NAME epoll_poller_test COMMAND epoll_poller_test)
set_tests_properties(epoll_poller_test PROPERTIES TIMEOUT 10)
