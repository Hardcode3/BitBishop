#!/usr/bin/env bash
# Installs an LLVM major version from apt.llvm.org, the official LLVM packages, on Ubuntu or Debian.
# The tools are installed in /usr/lib/llvm-<major>/bin. Must run as root.
#
# Used by the Linux CI (action.yaml, next to this script) and by the dev container (.devcontainer/Dockerfile),
# so that both get the same packages.
#
# Usage: install_llvm.sh <major> [extra LLVM tool...]
# Extra tools are installed from their versioned package: "install_llvm.sh 23 clangd" also installs clangd-23.

set -euo pipefail

LLVM_MAJOR=$1
shift
EXTRA_PACKAGES=("${@/%/-${LLVM_MAJOR}}")

# shellcheck source=/dev/null
source /etc/os-release

wget -qO- https://apt.llvm.org/llvm-snapshot.gpg.key > /etc/apt/trusted.gpg.d/apt.llvm.org.asc
echo "deb http://apt.llvm.org/${VERSION_CODENAME}/ llvm-toolchain-${VERSION_CODENAME}-${LLVM_MAJOR} main" \
  > /etc/apt/sources.list.d/llvm.list
apt-get update -q
apt-get install -y -q --no-install-recommends \
  "clang-${LLVM_MAJOR}" "libclang-rt-${LLVM_MAJOR}-dev" "llvm-${LLVM_MAJOR}" \
  "clang-tidy-${LLVM_MAJOR}" "clang-format-${LLVM_MAJOR}" \
  "${EXTRA_PACKAGES[@]}"

LLVM_BIN_DIR="/usr/lib/llvm-${LLVM_MAJOR}/bin"
for tool in clang++ clang-tidy clang-format llvm-cov llvm-profdata; do
  version_output=$("$LLVM_BIN_DIR/$tool" --version)
  echo "$tool: $(grep -i -m 1 'version' <<< "$version_output")"
done
