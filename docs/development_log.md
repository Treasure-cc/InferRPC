# InferRPC 开发日志

## 2026-11-30 - Stage 00

### 已完成

- Ubuntu 22.04 开发环境配置
- GitHub SSH 身份认证
- 创建 develop 开发分支
- 初始化 C++17 工程
- 配置 CMake 构建系统
- 添加 CTest 基础启动测试

### 开发环境

- GCC: 11.4.0
- CMake: 3.22.1
- Git: 2.34.1
- GDB: 12.1
- Protobuf: 3.12.4 (/usr/bin/protoc)

### 实际测试结果

- CMake 配置：成功
- C++ 编译：成功
- 程序启动：成功
- CTest：1/1 Passed
- 测试总耗时：0.01 sec

### 下一阶段

实现 Linux TCP Socket 的 RAII 封装，
并开发 TCP 服务端和客户端。

## 2026-12-02 - Stage 01

### 已完成

- 新增仅可移动的 `UniqueFd`，由对象负责关闭 Linux 文件描述符。
- 实现阻塞式 IPv4 的 `TcpListener` 和 `TcpSocket`，支持绑定、监听、接收连接、建立连接与查询实际监听端口。
- 实现 TCP 字节流收发和写半关闭，处理短写、信号中断和对端 EOF，并通过 `MSG_NOSIGNAL` 抑制发送失败时的 `SIGPIPE`。
- 新增回环 Echo 服务端和客户端，并更新 README 的运行说明与路线图。
- 新增文件描述符所有权测试和 TCP 回环测试，覆盖二进制数据、分段读取、半关闭、端口占用、连接被拒绝和写入失败。

### 实际测试结果

- 在 Ubuntu 22.04 上使用 GCC 11.4.0 和 CMake 3.22.1，将 Debug 和 Release 配置分别构建到独立临时目录。
- 两种配置的 `cmake --build` 均成功，`ctest --output-on-failure` 各通过 3/3。
- 两种配置均实际运行 Echo 服务端和客户端，11,500 字节回显与输入完全一致，两个进程均以状态 0 退出。

### 下一阶段

实现 Linux Epoll 事件循环。

## 2026-12-03 - Stage 02（Epoll 轮询器）

### 已完成

- 新增 `EpollPoller`，复用 `UniqueFd` 管理 Epoll 描述符，支持添加、修改和删除监听。
- 就绪事件携带调用方提供的标识和 Linux 事件掩码。等待支持立即检查、有限超时和无限等待，有限等待在信号中断后按原截止时间计算剩余时长。
- 新增 `epoll_poller_test`，验证可读和可写事件、标识更新、重复注册错误、删除监听及超时。

### 实际测试结果

- 使用 GCC 11.4.0 在独立临时目录构建 C++17 Debug 和 Release 配置，`ctest --output-on-failure` 各通过 4/4。
- 两种配置均运行了原有 TCP Echo 服务端与客户端，14,500 字节回显与输入完全一致，两个进程均以状态 0 退出。

### 下一步

基于 `EpollPoller` 实现单线程 `EventLoop` 和事件回调分发，并补齐集成测试。
