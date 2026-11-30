# Development Environment and Tool Versions

This page lists the tools needed to work on BitBishop, the versions the project uses, and why.
Some tools behave differently from one version to the next: clang-tidy reports other diagnostics,
clang-format produces another layout, and generators appear in specific CMake versions.

**The reference is the Linux CI.** It runs every LLVM tool (clang-tidy, coverage...) with the LLVM version
of [`cmake/llvm_major_version.txt`](../cmake/llvm_major_version.txt), currently **LLVM 23**. The other CI
runners only configure, build and test. To get the same results as the CI, install the same LLVM version, or
use the [dev container](#dev-container), which provides the toolchain of the Linux CI without installing
anything on your machine.

## Dev Container

The [`.devcontainer/`](../.devcontainer/) folder defines a [dev container](https://containers.dev): a Docker
image with the toolchain of the Linux CI, for developers who prefer not to install it on their machine. It
needs Docker, and an editor that supports dev containers, such as VS Code with the Dev Containers extension.

- **Toolchain**: Ubuntu 24.04 with the compilers of the runner images (GCC 13 and 14), CMake and Ninja from
  Ubuntu, vcpkg, and LLVM 23 installed by the script of the Linux CI
  ([`install_llvm.sh`](../.github/actions/_install_llvm_linux/install_llvm.sh)), plus clangd and lldb.
  As in the CI, the unversioned names (`clang++`, `clang-tidy`, `llvm-cov`...) are LLVM 23: the presets
  need no extra option.
- **VS Code extensions**: clangd (code navigation, clang-tidy diagnostics and clang-format formatting, with
  the compile commands of the `clang_debug` preset), CMake Tools, CodeLLDB, GitHub Actions and a Mermaid
  preview for the readmes. The C/C++ extension is only there for the **Debug** button of CMake Tools, which
  needs it to show up: its IntelliSense is disabled, and the **Debug** actions of CMake Tools (status bar,
  CMake panel, tests) use CodeLLDB.
- **VS Code settings**: C++ files are formatted on save, with a ruler at the column limit of `.clang-format`,
  and the CMake status bar is compact (icon-only actions, no items for kits, variants, packaging or
  workflows). Your own user settings (theme, font...) still apply in the container.
- **`build/`** is a Docker volume, not the `build/` of your checkout: builds are faster than on a bind
  mount on macOS and Windows, and the build directories of the host, configured for another system, do not
  get in the way. The volume outlives the container; delete it (`bitbishop-build-<id>`) to start from
  scratch.

To use it, open the repository in VS Code and run **Dev Containers: Reopen in Container**. The commands of
the README then work as they are:

```bash
cmake --preset clang_debug
cmake --build --preset clang_debug
ctest --preset quick-validation-clang-debug
```

The image is built on your machine from [`.devcontainer/Dockerfile`](../.devcontainer/Dockerfile). After
a change of the Dockerfile or of the LLVM version, or when the [vcpkg baseline](#dependencies) is newer than
the image, run **Dev Containers: Rebuild Container**.

## Versions at a Glance

| Tool                     | Version                                    | Used on        | Used for                                   |
|--------------------------|--------------------------------------------|----------------|--------------------------------------------|
| Clang                    | **LLVM 23**                                | Linux, macOS   | Compiler of the `clang_*` presets          |
| clang-tidy, clang-format | **LLVM 23**                                | All            | `clang-tidy` and `clang-format` targets    |
| llvm-cov, llvm-profdata  | **LLVM 23**, same version as the compiler  | Linux, macOS   | Coverage targets                           |
| Ninja                    | Any recent version                         | Linux, macOS   | Build tool of the `clang_*` presets        |
| Visual Studio 2026       | 18.x, with the MSVC v145 toolset           | Windows        | Compiler and build tool (`msvc_*` presets) |
| CMake                    | 3.27 or newer                              | Linux, macOS   | Configure, build and test (presets v6)     |
| CMake                    | **4.2 or newer**                           | Windows        | `Visual Studio 18 2026` generator          |
| vcpkg                    | At the baseline or newer, `VCPKG_ROOT` set | All            | Dependencies (GoogleTest)                  |

On Windows, the code is compiled by MSVC: LLVM 23 is only needed for clang-tidy and clang-format.

## LLVM

### Why a Single Major Version

- **clang-tidy** gains checks and changes existing ones with every major version. Code that is clean with
  one version can fail with another, and `.clang-tidy` turns every diagnostic into an error.
- **clang-format** lays out code differently between versions, and `.clang-format` uses options added in
  clang-format 19 (`AlignCaseArrows`, for example): older versions refuse the file.
- **Compiler warnings** (`-Wall -Wextra -Wpedantic`) change between Clang versions too, and clang-tidy
  reports them as errors.
- **llvm-cov and llvm-profdata** must match the compiler that produced the coverage profiles.
- **On Windows**, clang-tidy parses the standard library of the installed Visual Studio. The Visual Studio
  2026 standard library requires Clang 20 or newer: an older clang-tidy reports hundreds of errors in
  `yvals_core.h` and `type_traits`, outside of the project code.

LLVM 23 is the latest LLVM release. It is available on every platform used by the project: apt.llvm.org
packages for Ubuntu, the Homebrew `llvm` formula, and official Windows installers.

### What CMake Checks

When configuring, CMake prints each LLVM tool it found with its version:

```text
-- clang-format found: /usr/lib/llvm-23/bin/clang-format (LLVM 23)
-- clang-tidy found: /usr/lib/llvm-23/bin/clang-tidy (LLVM 23)
```

It emits a warning when clang-tidy, clang-format or the Clang compiler has another major version.
Apple Clang uses its own version numbers and is not checked. The targets stay available, but their results
may differ from the CI.

clang-tidy and clang-format are searched in this order:

1. the versioned name, as installed by Linux packages (`clang-tidy-23`);
2. Homebrew's keg-only formulas, which are not in the `PATH` (`llvm@23`, then `llvm`);
3. the unversioned name in the `PATH` (`clang-tidy`);
4. `C:\Program Files\LLVM\bin`, the default directory of the Windows installer.

To use another binary, pass its path when configuring:

```bash
cmake --preset <preset> -DCLANG_TIDY_BIN=<path/to/clang-tidy> -DCLANG_FORMAT_BIN=<path/to/clang-format>
```

CMake caches the paths it found. After installing another LLVM version in another directory, either pass
these variables or configure a fresh build directory.

The coverage targets look for the `llvm-cov` and `llvm-profdata` that match the compiler version.

### Installing LLVM 23

**Ubuntu / Debian**, with the [apt.llvm.org](https://apt.llvm.org) packages:

```bash
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 23
sudo apt install clang-tidy-23 clang-format-23
```

The `clang_*` presets use the `clang++` of the `PATH`. To build with Clang 23, put `/usr/lib/llvm-23/bin`
first in the `PATH` (as the CI does), or override the compiler:

```bash
cmake --preset clang_debug -DCMAKE_CXX_COMPILER=clang++-23
```

**macOS**, with Homebrew:

```bash
brew install llvm
```

The `llvm` formula is the latest LLVM version (check it with `brew info llvm`), and `llvm@23` remains
available once a newer version is released. The formula is keg-only: it does not replace Apple Clang, and
CMake finds its clang-tidy and clang-format on its own. The `clang++` of the `PATH` is still Apple Clang, so
pass the compiler to build with LLVM 23:

```bash
cmake --preset clang_debug -DCMAKE_CXX_COMPILER="$(brew --prefix llvm)/bin/clang++"
```

If the link fails, follow the linker flags given by `brew info llvm` to use its libc++.

**Windows**: install LLVM 23 with the official installer (`LLVM-23.x.y-win64.msi`, or `woa64` for ARM64)
from the [LLVM releases](https://github.com/llvm/llvm-project/releases). The installer can add LLVM to the
`PATH`; CMake also finds it in its default directory. Visual Studio 2026 also ships an LLVM (in
`VC\Tools\Llvm`), but its version follows Visual Studio updates, so the project relies on a standalone
installation.

With Visual Studio generators, the `clang-tidy` target passes the compile flags itself, as these generators
cannot export `compile_commands.json` (see [`cmake/clang_tidy.cmake`](../cmake/clang_tidy.cmake)).

## CMake

- **Linux and macOS**: CMake 3.27 or newer, the minimum of `CMakeLists.txt` and `CMakePresets.json`.
- **Windows**: CMake 4.2 or newer. The `msvc_*` presets use the `Visual Studio 18 2026` generator, added in
  CMake 4.2 (4.2.1 fixes its use on ARM64 hosts). An older CMake fails with
  `Could not create named generator Visual Studio 18 2026`. The CMake shipped with Visual Studio 2026 is
  recent enough.

## Dependencies

vcpkg installs GoogleTest, the only dependency, for the tests. The `builtin-baseline` of
[`vcpkg.json`](../vcpkg.json) is the commit of the vcpkg release `2025.12.12`. It pins GoogleTest to
**1.17.0**, whatever the vcpkg checkout: on developer machines, on the CI runners and in the dev container.

vcpkg reads the baseline from the git history of the checkout of `VCPKG_ROOT`, and does not download it: the
checkout must be at the baseline commit or newer. With an older checkout, configuring fails with:

```text
error: while checking out baseline from commit '84bab45d415d22042bd0b9081aea57f362da3f35', failed to
`git show` versions/baseline.json. This may be fixed by fetching commits with `git fetch`.
```

When the checkout has the baseline commit in its history but its files are older, as on a runner image whose
vcpkg predates the baseline, configuring fails with:

```text
error: no version database entry for gtest at 1.17.0.
```

Update the checkout, then rebuild the vcpkg executable:

```bash
git -C "$VCPKG_ROOT" pull
"$VCPKG_ROOT/bootstrap-vcpkg.sh"     # bootstrap-vcpkg.bat on Windows
```

The CI uses the vcpkg preinstalled on the GitHub runner images. Each image has its own checkout, and some are
much older than others: in November 2026, the vcpkg of `windows-11-arm` dated from December 2025, while the
others dated from August to November 2026. The dev container clones the latest vcpkg when its image is built.

### Changing the Baseline

1. Pick a [vcpkg release](https://github.com/microsoft/vcpkg/releases) that every runner image of the CI
   already includes, so older than the oldest vcpkg among them: the images do not download a newer baseline
   either. The software list of each image gives the commit of its vcpkg:
   [actions/runner-images](https://github.com/actions/runner-images/tree/main/images) for `ubuntu-24.04`,
   `windows-2025`, `macos-26` and `macos-26-intel`, and
   [actions/partner-runner-images](https://github.com/actions/partner-runner-images/tree/main/images) for
   `ubuntu-24.04-arm` and `windows-11-arm`.
2. Update your checkout, then get the commit of the release. The release tags are annotated: the commit is
   `<tag>^{commit}`, not the tag itself.

   ```bash
   git -C "$VCPKG_ROOT" pull
   git -C "$VCPKG_ROOT" rev-parse "2025.12.12^{commit}"
   ```

3. Set it as `builtin-baseline` in [`vcpkg.json`](../vcpkg.json), and update the release and the GoogleTest
   version given on this page (`ports/gtest/vcpkg.json` of the release).
4. Configure from scratch, then build and run the tests. Rebuild the dev container if its image is older than
   the new baseline.

## Checking Your Environment

```bash
cmake --version
ninja --version          # Linux and macOS
clang++ --version        # Linux and macOS
clang-tidy --version
clang-format --version
```

The configure output also shows the LLVM tools found and their versions, and warns about mismatches.

## In the CI

The CI uses the GitHub runner images, see [CI](./ci.md).

- **Linux**: the Ubuntu images only provide LLVM 16 to 18, so the Linux jobs install the version from
  `cmake/llvm_major_version.txt` from apt.llvm.org and put it first in the `PATH`, with the
  [`_install_llvm_linux`](../.github/actions/_install_llvm_linux/action.yaml) action. The dev container
  runs the same installation script. These jobs build, test,
  measure the coverage and run clang-tidy.
- **macOS and Windows**: these jobs only configure, build and test, with the compilers of the images (Apple
  Clang from Xcode, MSVC from Visual Studio). They do not install LLVM.

## Changing the LLVM Version

1. Check that the new version is available on apt.llvm.org for the Ubuntu version of the runners and of
   the dev container, on Homebrew, and as a Windows installer.
2. Update [`cmake/llvm_major_version.txt`](../cmake/llvm_major_version.txt).
3. Install the new version, or rebuild the dev container, which installs it.
4. Build with the new Clang and fix the new warnings.
5. Run the `clang-tidy` target and fix the new diagnostics.
6. Run the `clang-format` target and commit the changes on their own.
7. Update the versions in this page, in the README and in `CONTRIBUTING.md`.
