# Development Environment and Tool Versions

This page lists the tools needed to work on BitBishop, the versions the project expects, and why.
Some tools behave differently from one version to the next: clang-tidy reports other diagnostics,
clang-format produces another layout, and generators appear in specific CMake versions.
Using the versions below gives the same results on every machine and in the CI.

## Versions at a Glance

| Tool                     | Version                                    | Used on      | Used for                                   |
|--------------------------|--------------------------------------------|--------------|--------------------------------------------|
| CMake                    | 3.27 or newer                              | Linux, macOS | Configure, build and test (presets v6)     |
| CMake                    | **4.2 or newer**                           | Windows      | `Visual Studio 18 2026` generator          |
| Ninja                    | Any recent version                         | Linux, macOS | Build tool of the `clang_*` presets        |
| Visual Studio 2026       | 18.x, with the MSVC v145 toolset           | Windows      | Compiler and build tool (`msvc_*` presets) |
| Clang                    | **LLVM 22**                                | Linux        | Compiler of the `clang_*` presets          |
| Apple Clang              | The Xcode installed on the system          | macOS        | Compiler of the `clang_*` presets          |
| clang-tidy, clang-format | **LLVM 22**                                | All          | `clang-tidy` and `clang-format` targets    |
| llvm-cov, llvm-profdata  | **LLVM 22**, same version as the compiler  | Linux        | Coverage targets                           |
| vcpkg                    | Any recent checkout, with `VCPKG_ROOT` set | All          | Dependencies (GoogleTest)                  |

The LLVM major version is defined once, in [`cmake/llvm_major_version.txt`](../cmake/llvm_major_version.txt).
CMake and the CI both read it.

## LLVM

### Why a Single Major Version

- **clang-tidy** gains checks and changes existing ones with every major version. Code that is clean with
  one version can fail with another, and `.clang-tidy` turns every diagnostic into an error.
- **clang-format** lays out code differently between versions, and `.clang-format` uses options added in
  clang-format 19 (`AlignCaseArrows`, for example): older versions refuse the file.
- **On Windows**, clang-tidy parses the standard library of the installed Visual Studio. The Visual Studio
  2026 standard library requires Clang 20 or newer: an older clang-tidy reports hundreds of errors in
  `yvals_core.h` and `type_traits`, outside of the project code.
- **llvm-cov and llvm-profdata** must match the compiler that produced the coverage profiles.

LLVM 22 is the version shipped with Visual Studio 2026, and it is available on every platform used by the
project: apt.llvm.org packages for Ubuntu, a Homebrew formula (`llvm@22`) and official Windows installers.

### What CMake Checks

When configuring, CMake prints each LLVM tool it found with its version:

```text
-- clang-format found: /usr/lib/llvm-22/bin/clang-format (LLVM 22)
-- clang-tidy found: /usr/lib/llvm-22/bin/clang-tidy (LLVM 22)
```

It emits a warning when clang-tidy, clang-format or the Clang compiler has another major version.
Apple Clang uses its own version numbers and is not checked. The targets stay available, but their results
may differ from the CI.

clang-tidy and clang-format are searched in this order:

1. the versioned name, as installed by Linux packages (`clang-tidy-22`);
2. Homebrew's `llvm@22` formula, which is not in the `PATH`;
3. the unversioned name in the `PATH` (`clang-tidy`);
4. `C:\Program Files\LLVM\bin`, the default directory of the Windows installer.

To use another binary, pass its path when configuring:

```bash
cmake --preset <preset> -DCLANG_TIDY_BIN=<path/to/clang-tidy> -DCLANG_FORMAT_BIN=<path/to/clang-format>
```

CMake caches the paths it found. After installing another LLVM version in another directory, either pass
these variables or configure a fresh build directory.

The coverage targets look for the `llvm-cov` and `llvm-profdata` that match the compiler version.

### Installing LLVM 22

**Ubuntu / Debian**, with the [apt.llvm.org](https://apt.llvm.org) packages:

```bash
wget https://apt.llvm.org/llvm.sh
chmod +x llvm.sh
sudo ./llvm.sh 22
sudo apt install clang-tidy-22 clang-format-22
```

The `clang_*` presets use the `clang++` of the `PATH`. To build with Clang 22, put `/usr/lib/llvm-22/bin`
first in the `PATH` (as the CI does), or override the compiler:

```bash
cmake --preset clang_debug -DCMAKE_CXX_COMPILER=clang++-22
```

**macOS**, with Homebrew:

```bash
brew install llvm@22
```

The formula is keg-only: it does not replace Apple Clang, and CMake finds its clang-tidy and clang-format
on its own. Builds keep using Apple Clang.

**Windows**: install LLVM 22 with the official installer (`LLVM-22.x.y-win64.exe`, or `woa64` for ARM64)
from the [LLVM releases](https://github.com/llvm/llvm-project/releases). The installer can add LLVM to the
`PATH`; CMake also finds it in its default directory.
Visual Studio 2026 also ships an LLVM (in `VC\Tools\Llvm`), but its version follows Visual Studio updates,
so the project relies on a standalone installation.

With Visual Studio generators, the `clang-tidy` target passes the compile flags itself, as these generators
cannot export `compile_commands.json` (see [`cmake/clang_tidy.cmake`](../cmake/clang_tidy.cmake)).

## CMake

- **Linux and macOS**: CMake 3.27 or newer, the minimum of `CMakeLists.txt` and `CMakePresets.json`.
- **Windows**: CMake 4.2 or newer. The `msvc_*` presets use the `Visual Studio 18 2026` generator, added in
  CMake 4.2 (4.2.1 fixes its use on ARM64 hosts). An older CMake fails with
  `Could not create named generator Visual Studio 18 2026`. The CMake shipped with Visual Studio 2026 is
  recent enough.

## Compilers

- **Linux**: Clang 22, see [Installing LLVM 22](#installing-llvm-22).
- **macOS**: Apple Clang, from the Xcode installed on the system.
- **Windows**: MSVC from Visual Studio 2026.

The code is compiled with `-Wall -Wextra -Wpedantic` (Clang) or `/W4` (MSVC). Each new compiler version
can report new warnings.

## Dependencies

vcpkg installs GoogleTest, the only dependency, for the tests. `vcpkg.json` has no `builtin-baseline`
yet: the GoogleTest version is the one of your vcpkg checkout.

## Checking Your Environment

```bash
cmake --version
ninja --version          # Linux and macOS
clang++ --version        # Linux
clang-tidy --version
clang-format --version
```

The configure output also shows the LLVM tools found and their versions, and warns about mismatches.

## In the CI

The CI uses the GitHub runner images, see [CI](./ci.md). The Ubuntu images only provide LLVM 16 to 18, so
the Linux jobs install the version from `cmake/llvm_major_version.txt` from apt.llvm.org and put it first in
the `PATH`. The clang-tidy and coverage jobs run on Linux. The macOS jobs build with the Xcode of the image,
and the Windows jobs with its Visual Studio.

## Changing the LLVM Version

1. Check that the new version is available on apt.llvm.org for the Ubuntu version of the runners, as a
   Homebrew formula, and as a Windows installer.
2. Update [`cmake/llvm_major_version.txt`](../cmake/llvm_major_version.txt).
3. Run the `clang-tidy` target and fix the new diagnostics.
4. Run the `clang-format` target and commit the changes on their own.
5. Update the versions in this page.
