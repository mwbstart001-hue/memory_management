# 第一阶段：构建阶段 (使用本地已有的 gcc 镜像)
FROM gcc:latest AS builder

WORKDIR /app

# 拷贝源代码和 Makefile
COPY memory_manager.c Makefile ./

# 执行静态构建，解决 GLIBC 版本不匹配问题
RUN gcc -static -Wall -g memory_manager.c -o mem_sim

# 第二阶段：运行阶段 (使用本地已有的 debian-slim 镜像)
FROM debian:bookworm-slim

WORKDIR /app

# 拷贝静态链接的二进制文件
COPY --from=builder /app/mem_sim .

ENTRYPOINT ["./mem_sim"]
