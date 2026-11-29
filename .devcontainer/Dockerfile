# Development environment matching the Linux CI: Ubuntu 24.04 with the LLVM version of
# cmake/llvm_major_version.txt, CMake, Ninja and vcpkg. See docs/dev_environment.md.
#
# Built by the dev container (devcontainer.json), with the repository root as build context.

FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

ARG DEBIAN_FRONTEND=noninteractive

# Same compilers as the ubuntu-24.04 runner images: build-essential provides GCC 13, the default
# compiler that vcpkg uses to build the dependencies, and Clang takes the standard library of the newest
# GCC installed, GCC 14.
RUN apt-get update -q \
    && apt-get install -y -q --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        curl \
        g++-14 \
        git \
        ninja-build \
        pkg-config \
        tar \
        unzip \
        wget \
        zip \
    && rm -rf /var/lib/apt/lists/*

# vcpkg, writable by any user: the dev container may change the UID of its user to the one of the host
# user. The system tools (CMake, Ninja...) are used as vcpkg does not download them on every architecture.
ENV VCPKG_ROOT=/opt/vcpkg
ENV VCPKG_FORCE_SYSTEM_BINARIES=1
ENV PATH="${VCPKG_ROOT}:${PATH}"
RUN git clone https://github.com/microsoft/vcpkg.git "${VCPKG_ROOT}" \
    && "${VCPKG_ROOT}/bootstrap-vcpkg.sh" -disableMetrics \
    && chmod -R a+rwX "${VCPKG_ROOT}" \
    && git config --system --add safe.directory "${VCPKG_ROOT}"

# LLVM, installed by the script of the Linux CI, plus the tools used for development
COPY cmake/llvm_major_version.txt .github/actions/_install_llvm_linux/install_llvm.sh /tmp/llvm/
RUN LLVM_MAJOR=$(grep -E '^[0-9]+' /tmp/llvm/llvm_major_version.txt | tr -d '\r') \
    && bash /tmp/llvm/install_llvm.sh "${LLVM_MAJOR}" clangd lldb \
    && ln -s "/usr/lib/llvm-${LLVM_MAJOR}" /opt/llvm \
    && rm -rf /var/lib/apt/lists/* /tmp/llvm

# As in the CI, the unversioned names (clang++, clang-tidy, llvm-cov...) resolve to this LLVM version
ENV PATH="/opt/llvm/bin:${PATH}"
