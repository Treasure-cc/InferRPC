# InferRPC

A lightweight C++17 RPC framework for
high-performance networking and AI inference.

## 项目介绍

InferRPC 是一个基于 C++17 和 Linux 的
高性能 RPC 通信框架与 AI 推理服务项目。

项目旨在实现高并发网络通信、远程过程调用、
异步任务调度以及 AI 模型推理服务。

## Technology Stack

- C++17
- Linux
- CMake
- Linux TCP sockets
- Linux Epoll readiness polling
- Reactor (Planned)
- Protobuf (Planned)
- ONNX Runtime / TensorRT (Planned)

## Roadmap

- [x] Stage 00: Basic CMake project
- [x] Stage 01: TCP Socket
- [ ] Stage 02: Epoll Event Loop
  - [x] Epoll descriptor registration and readiness polling
  - [ ] Event loop and callback dispatch
- [ ] Stage 03: Multi-Reactor
- [ ] Stage 04: Thread Pool and Buffer
- [ ] Stage 05: Protobuf RPC
- [ ] Stage 06: Timer and Async Logging
- [ ] Stage 07: Service Discovery
- [ ] Stage 08: AI Inference
- [ ] Stage 09: Performance Optimization
- [ ] Stage 10: v1.0.0 Release

## Build

    cmake -S . -B build
    cmake --build build -j2

## Run

    ./build/infer_rpc

## TCP Echo Example

In one terminal, start the server:

    ./build/tcp_echo_server

The server prints its assigned loopback port and serves one connection.
In a second terminal, set `PORT` to the port printed by the server and run:

    ./build/tcp_echo_client "$PORT" "hello InferRPC"

The client prints the echoed message. The server exits when the client
finishes sending and closes its write side.

## Test

    ctest --test-dir build --output-on-failure

## Development Status

Current version: v0.0.1 (development)

The blocking IPv4 TCP library and its echo example have been verified on
Ubuntu 22.04. CTest covers startup, descriptor ownership, loopback I/O,
and connection errors.
