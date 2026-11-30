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
