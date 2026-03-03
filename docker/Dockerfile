# ==============================================================================
# Pulmonary A133 (aarch64) 交叉编译镜像
# 工具链: gcc-linaro-5.3.1 + Qt 5.12.12 ARM
# ==============================================================================
FROM ubuntu:24.04

LABEL maintainer="Pulmonary Build"
LABEL description="A133 aarch64 cross-compile environment for Pulmonary Qt project"

# 禁用交互
ENV DEBIAN_FRONTEND=noninteractive

# 安装依赖
RUN apt-get update && apt-get install -y \
    make \
    tar \
    xz-utils \
    bzip2 \
    gzip \
    file \
    && rm -rf /var/lib/apt/lists/*

# ==============================================================================
# 解压工具链（gcc-linaro-5.3.1，内含 Qt 5.12.12 ARM 库）
# toolchain 文件 (tar 归档) → /opt/
# ==============================================================================
COPY toolchain.tar.gz /tmp/toolchain.tar.gz
RUN tar xzf /tmp/toolchain.tar.gz -C /opt/ && rm /tmp/toolchain.tar.gz

# ==============================================================================
# 环境变量
# ==============================================================================
ENV CROSS_TOOLS=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu
ENV QMAKE_ARM=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new/bin/qmake
ENV PATH=/opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/bin:$PATH
ENV CROSS_COMPILE=aarch64-linux-gnu-

# 验证工具链
RUN aarch64-linux-gnu-gcc --version && echo "toolchain OK"

# 解决 qmake 硬编码路径问题：在 qmake 所在目录创建 qt.conf
RUN echo "[Paths]\nPrefix = /opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc/opt/qt5-cross/qt5.12.12-aarch64-new\nSysroot = /opt/gcc-linaro-5.3.1-2016.05-x86_64_aarch64-linux-gnu/aarch64-linux-gnu/libc\nHeaders = include\nLibraries = lib\nBinaries = bin\nMkspecs = mkspecs" > ${QMAKE_ARM%/*}/qt.conf && \
    cat ${QMAKE_ARM%/*}/qt.conf

# 工作目录
WORKDIR /src

# 编译入口脚本
COPY build-entrypoint.sh /usr/local/bin/build-entrypoint.sh
RUN chmod +x /usr/local/bin/build-entrypoint.sh

ENTRYPOINT ["/usr/local/bin/build-entrypoint.sh"]
