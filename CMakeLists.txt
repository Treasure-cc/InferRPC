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

enable_testing()
add_test(NAME startup_test COMMAND infer_rpc)
