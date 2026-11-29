# Development environment with the toolchain of the Linux CI: Ubuntu 24.04 (as the ubuntu-24.04 runners), CMake,
# Ninja, vcpkg, and the LLVM version of cmake/llvm_major_version.txt. See docs/dev_environment.md.
#
# Built by devcontainer.json, with the repository root as build context (see .dockerignore).

FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

ARG DEBIAN_FRONTEND=noninteractive

# Compilers as on the runners: GCC 13 (build-essential) is the default compiler, which vcpkg uses to build the
# dependencies, and Clang uses the standard library of the newest GCC installed, GCC 14. The other packages are the
# build tools and the tools vcpkg needs.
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

# vcpkg. It uses the CMake and Ninja installed above, as it cannot download them on every architecture (arm64).
# Writable by any user, as the dev container may change the UID of its user to the one of the host user.
ENV VCPKG_ROOT=/opt/vcpkg
ENV VCPKG_FORCE_SYSTEM_BINARIES=1
ENV PATH="${VCPKG_ROOT}:${PATH}"
RUN git clone https://github.com/microsoft/vcpkg.git "${VCPKG_ROOT}" \
    && "${VCPKG_ROOT}/bootstrap-vcpkg.sh" -disableMetrics \
    && chmod -R a+rwX "${VCPKG_ROOT}" \
    && git config --system --add safe.directory "${VCPKG_ROOT}"

# LLVM, installed by the script of the Linux CI, plus clangd and lldb for development. /opt/llvm points to it, so
# that the PATH below does not depend on the version.
COPY cmake/llvm_major_version.txt .github/actions/_install_llvm_linux/install_llvm.sh /tmp/llvm/
RUN LLVM_MAJOR=$(grep -E '^[0-9]+' /tmp/llvm/llvm_major_version.txt | tr -d '\r') \
    && bash /tmp/llvm/install_llvm.sh "${LLVM_MAJOR}" clangd lldb \
    && ln -s "/usr/lib/llvm-${LLVM_MAJOR}" /opt/llvm \
    && rm -rf /var/lib/apt/lists/* /tmp/llvm

# As in the CI, the unversioned names (clang++, clang-tidy, llvm-cov...) are the tools of this LLVM version
ENV PATH="/opt/llvm/bin:${PATH}"
