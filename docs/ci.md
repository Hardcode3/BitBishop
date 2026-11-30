# Continuous Integration (CI)

This repository uses GitHub Actions to validate pull requests and publish
coverage after changes land on `main`.

Default runner images are used for CI (most of the softwares needed for configuration and compilation is
already installed).
See the [official GitHub runner images](https://github.com/actions/runner-images) for more information.

The exception is LLVM: the Ubuntu images only provide LLVM 16 to 18, so the Linux jobs install the version
from `cmake/llvm_major_version.txt` (LLVM 23) from [apt.llvm.org](https://apt.llvm.org) and put it first in
the `PATH`, with the [`_install_llvm_linux`](../.github/actions/_install_llvm_linux/action.yaml) action (its
script also sets up the [dev container](./dev_environment.md#dev-container)). The Linux runners are the only ones that run the LLVM tools (clang-tidy, coverage), so they are
the reference: developers install the same version to get the same results, see
[Development environment and tool versions](./dev_environment.md). The macOS and Windows jobs only
configure, build and test, with the compilers of their images.

vcpkg is the other exception: every job checks it out at the `builtin-baseline` of `vcpkg.json` with the
[`_setup_vcpkg`](../.github/actions/_setup_vcpkg/action.yaml) action, instead of using the checkout of its image,
whose age depends on the image. Dependabot opens a pull request when a newer vcpkg release is out, see
[Dependencies](./dev_environment.md#dependencies).

## Quick PR Checks (default)

When a pull request targets `main`, the baseline checks run automatically.

- Linux build and tests on `ubuntu-24.04-arm` using `clang_debug` with
  `quick-validation-clang-debug`.
- `clang-tidy` linting on `ubuntu-24.04-arm` when the PR is updated.

These fast checks are the minimum expectation before review.

## Full Pre-Merge Checks (label-triggered)

When the change is ready for broader validation, add the label
`run-pre-merge-checks` to the pull request. This triggers the full
cross-platform matrix. The first labeled run focuses on release builds, and
subsequent pushes with the label present also include the Linux `clang_debug`
job.

Linux:

- `ubuntu-24.04` x64, `clang_release`, `quick-validation-clang-release`
- `ubuntu-24.04-arm` arm64, `clang_release`, `quick-validation-clang-release`
- `ubuntu-24.04-arm` arm64, `clang_debug`, `quick-validation-clang-debug`
  (runs on pushes while the label is present)

macOS:

- `macos-26-intel` intel, `clang_release`, `quick-validation-clang-release`
- `macos-26` arm64, `clang_release`, `quick-validation-clang-release`

Windows:

- `windows-2025` x64, `msvc_release`, `quick-validation-msvc-release`
- `windows-11-arm` arm64, `msvc_release_arm64`, `quick-validation-msvc-release-arm64`

To stop the extra runs, remove the label.

## After Merge (main branch)

On every push (PR merge) to `main`, the coverage workflow runs on `ubuntu-24.04-arm` using
`clang_debug` and `quick-validation-clang-debug`. It publishes the HTML report
and shields badges to GitHub Pages, which feed the README coverage badges.

## Where to Look

- Workflow definitions live in `.github/workflows/`.
- The Actions tab in GitHub shows logs and artifacts for each run.
