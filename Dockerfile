# SPDX-License-Identifier: GPL-2.0-only
# Start from Ubuntu 24.04 LTS
FROM ubuntu:24.04

# Prevent prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
RUN apt-get update && apt-get upgrade -y && apt-get install -y \
    git \
    python3 \
    python3-venv \
    cmake \
    build-essential \
    ninja-build \
    libglib2.0-dev \
    curl \
    xterm \
    fontconfig \
    pkg-config \
    openssh-client \
    gcc-riscv64-linux-gnu \
    g++-riscv64-linux-gnu \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

# Create a non-root user
ARG USERNAME=tss
ARG USER_UID=1000
ARG USER_GID=1000
# Remove the default 'ubuntu' user (UID/GID 1000) to avoid conflicts
RUN userdel -r ubuntu \
    && groupadd -g ${USER_GID} ${USERNAME} \
    && useradd -m -s /bin/bash -u ${USER_UID} -g ${USER_GID} ${USERNAME}
USER ${USERNAME}
WORKDIR /home/${USERNAME}
