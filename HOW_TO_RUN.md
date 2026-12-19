# How to Run Karkinolution

## For users

### Download and run the standalone app

Download a published [GitHub Release or pre-release](https://github.com/Kooperativerupestre/Karkinolution/releases).
The [latest stable release](https://github.com/Kooperativerupestre/Karkinolution/releases/latest) is also available
directly. Choose the archive for your operating system and 64-bit architecture. There is no 32-bit x86 build.

| Operating system | Release archive |
|---|---|
| Linux x86_64 | `karkinolution-linux-x64.tar.gz` |
| Windows x64 | `karkinolution-windows-x64.zip` |
| macOS 14 or newer | `karkinolution-macos-<architecture>.tar.gz` |

The macOS archive name includes the architecture used by its build runner, such as `x86_64` or `arm64`. Download the
matching build for your Mac.

The standalone program starts the graphical application and its local server together. You do not need to install
Conan, build the source, or start a separate server. Each archive contains the `assets` directory required by the app;
extract the complete archive and keep that directory beside the executable.

**Linux**

```bash
mkdir -p Karkinolution
tar -xzf karkinolution-linux-x64.tar.gz -C Karkinolution
cd Karkinolution
./karkinolution_standalone
```

**Windows**

1. In File Explorer, right-click `karkinolution-windows-x64.zip` and choose **Extract All**.
2. Open the extracted folder and run `karkinolution_standalone.exe`.

**macOS**

```bash
mkdir -p Karkinolution
archive="karkinolution-macos-x86_64.tar.gz" # replace with the exact macOS archive name
tar -xzf "$archive" -C Karkinolution
cd Karkinolution
./karkinolution_standalone
```

Use the architecture suffix shown in the downloaded archive name.

### Common problems

* **A release or pre-release has no archives yet:** the build workflow runs when it is published. Archives appear only
  after all platform builds succeed; check the repository's Actions page if they are missing.
* **“Permission denied” on Linux or macOS:** run the command from the extracted folder. If needed, make the binary
  executable with `chmod +x karkinolution_standalone`.
* **An asset or font error:** the app resolves `assets` relative to the executable, and CMake copies the directory
  beside both app executables. A complete build or release archive should therefore include it and work regardless of
  the current working directory. When using a release, extract the whole archive and keep `assets` beside the
  executable; if it is missing from a complete archive, report a packaging issue.
* **A missing shared-library error on Linux:** the release is built on Ubuntu 24.04 x86_64. It still uses the host
  system's C library and graphics libraries; use a compatible 64-bit Linux distribution with its X11/OpenGL runtime
  packages installed. The missing library's name in the error message identifies what the system is lacking.
* **The standalone server cannot start because port 9000 is already in use:** close the other application using that
  port, then start Karkinolution again.
* **“This app can't run on your PC” or an architecture error:** confirm that you downloaded the archive for your
  operating system and a 64-bit machine. 32-bit x86 is not supported.
* **Windows SmartScreen or macOS Gatekeeper warns about the download:** release binaries are currently not
  code-signed or notarized. Verify that the archive came from the official Releases page. Do not disable system
  protections to run an untrusted binary.
* **macOS reports an unsupported system version:** release builds target macOS 14.0 or newer.

## For developers

Run commands from the repository root unless a command says otherwise. CMake presets are defined in
[`CMakePresets.json`](CMakePresets.json); use `cmake --list-presets` to see the presets available on the current
operating system.

### Required tools

**Linux**

* Git, CMake 3.28+, Ninja, Python 3, and Conan 2.x (2.34+).
* A C++23 toolchain: GCC/G++ 16 for the `gcc-` presets; Clang 21 and GCC 16's libstdc++ headers and libraries for the
  `clang-` presets. The `clang-libcxx-` presets use libc++ instead.
* X11/OpenGL development libraries for building the graphical app with raylib/GLFW.

**Windows**

* Windows 10 22H2 (build 19045) or newer.
* Visual Studio 2022 or Build Tools with the **Desktop development with C++** workload and a Windows SDK.
* CMake 3.28+, Ninja, Python 3, Git, and Conan 2.x (2.34+).
* A Visual Studio Developer PowerShell so MSVC is available to Conan and CMake.

**macOS**

* macOS 14 or newer for the release build.
* Xcode or the Xcode Command Line Tools (Apple Clang and the macOS SDK), plus Homebrew.
* CMake 3.28+, Ninja, Python 3, Git, and Conan 2.x (2.34+).

All platforms need network access the first time Conan downloads dependencies. The project targets 64-bit systems and
requires C++23; 32-bit x86 is not supported.

### Install platform tools

The compiler version matters: an older compiler can be installed and still fail to build this C++23 project.

**Ubuntu and Debian Linux**

Install the base tools and raylib's native graphics development libraries:

```bash
sudo apt update
sudo apt install git cmake ninja-build python3 python3-venv python3-pip \
  libgl-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

Check `cmake --version`; CMake must be 3.28 or newer. Some older Ubuntu/Debian releases provide an older version in
their default repositories.

The `gcc-` presets require GCC/G++ 16. On Ubuntu, the official Linux release image obtains them from the toolchain PPA:

```bash
sudo apt install software-properties-common
sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
sudo apt update
sudo apt install gcc-16 g++-16
```

The PPA is Ubuntu-specific. On Debian or another distribution, install the required compiler versions from a source
supported by that distribution.

The `clang-` presets require Clang 21 and GCC 16's libstdc++ development files; the `clang-libcxx-` presets use
libc++ instead. Install the compiler packages from the repositories supported by your distribution. The complete
native dependency list used by the Ubuntu release image is maintained in [`Dockerfile.release`](Dockerfile.release).

**Windows**

Install [Visual Studio 2022 or Build Tools](https://visualstudio.microsoft.com/downloads/) and select **Desktop
development with C++** and a Windows SDK. Install [CMake 3.28 or newer](https://cmake.org/download/), Ninja, Python 3,
and Git if they are not included in your environment. Check `cmake --version` after installing it. Open
**Developer PowerShell for VS 2022** before using Conan or CMake; `cl.exe` must be on `PATH`.

**macOS**

Install Xcode or the Command Line Tools, then Homebrew tools:

```bash
xcode-select --install
brew install cmake ninja python
```

If Homebrew is not installed, follow its instructions at [brew.sh](https://brew.sh/). Use the Xcode-provided Apple
Clang and SDK. The release preset sets the app's minimum deployment target to macOS 14.0.

### Install Conan and prepare the checkout

Clone the repository and enter its root:

```bash
git clone https://github.com/Kooperativerupestre/Karkinolution.git
cd Karkinolution
```

Install Conan in a Python virtual environment. On Linux and macOS:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "conan>=2.34"
```

On Windows, from PowerShell:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install "conan>=2.34"
```

Detect the host profile, then export the project's local recipes for FastNoise2 and raylib:

```bash
conan profile detect --force
conan export conan/recipes/fastnoise2 --version=1.1.1
conan export conan/recipes/raylib --version=6.2
```

Export the recipes again after changing them. Install dependencies with the profile that matches the selected
compiler: `conan/profiles/gcc` for GCC 16, `conan/profiles/msvc` for regular MSVC development, and
`conan/profiles/clang-libcxx` for Clang 21 with libc++. Apple Clang uses the detected default profile. Conan must install
the same build type as the CMake preset (`Debug` or `Release`).

### Build, test, and run in development

**Linux with GCC 16**

```bash
conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/gcc
cmake --preset gcc-debug
cmake --build --preset gcc-debug --parallel 2
ctest --preset gcc-debug
./build-gcc-debug/karkinolution_server
```

**Windows with MSVC**

Run these commands in a Visual Studio Developer PowerShell:

```powershell
conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/msvc
cmake --preset msvc-debug
cmake --build --preset msvc-debug --parallel 2
ctest --preset msvc-debug
cmake --build build-msvc-debug --target karkinolution_server --parallel 2
.\build-msvc-debug\karkinolution_server.exe
```

**macOS with Apple Clang**

```bash
conan install . --build=missing -s build_type=Debug
cmake --preset appleclang-debug
cmake --build --preset appleclang-debug --parallel 2
ctest --preset appleclang-debug
cmake --build build-appleclang-debug --target karkinolution_server --parallel 2
./build-appleclang-debug/karkinolution_server
```

The Windows and macOS debug build presets build the test targets. The explicit `--target` commands above build the
server executable for running it locally. To build the graphical standalone target during development, enable the app
in the configure preset, then build `karkinolution_standalone`. For example, on Linux:

```bash
conan install . --build=missing -s build_type=Debug
cmake --preset clang-app-debug
cmake --build build-app --target karkinolution_standalone --parallel 2
./build-app/karkinolution_standalone
```

For `msvc-debug` or `appleclang-debug`, add `-DKARKINOLUTION_BUILD_APP=ON` when configuring, then build the target
from the corresponding build directory. For example, on Windows:

```powershell
cmake --preset msvc-debug -DKARKINOLUTION_BUILD_APP=ON
cmake --build build-msvc-debug --target karkinolution_standalone --parallel 2
.\build-msvc-debug\karkinolution_standalone.exe
```

On macOS:

```bash
cmake --preset appleclang-debug -DKARKINOLUTION_BUILD_APP=ON
cmake --build build-appleclang-debug --target karkinolution_standalone --parallel 2
./build-appleclang-debug/karkinolution_standalone
```

The release presets below already enable the app.

### Build the standalone release target

The release presets build `karkinolution_standalone` and copy its required assets into the build directory.

**Linux:** the published Linux binary is built with GCC 16 in [`Dockerfile.release`](Dockerfile.release). To build the
same target natively, install the Release dependencies and use:

```bash
conan install . --build=missing -s build_type=Release -pr:h conan/profiles/gcc
cmake --preset gcc-release
cmake --build --preset gcc-release --parallel 2
```

The Linux release preset links libstdc++ and libgcc statically, but does not statically include glibc or the system
graphics libraries.

**Windows:** the release uses the static MSVC runtime profile so the executable does not depend on the dynamically
linked MSVC C++ runtime:

```powershell
conan install . --build=missing -s build_type=Release -pr:h conan/profiles/msvc-release
cmake --preset msvc-release
cmake --build --preset msvc-release --parallel 2
```

**macOS:** the release and Conan-built dependencies target macOS 14.0:

```bash
conan install . --build=missing -s build_type=Release -c tools.apple:deployment_target=14.0
cmake --preset appleclang-release
cmake --build --preset appleclang-release --parallel 2
```

The release workflow runs when a GitHub Release or pre-release for a tag is published. It builds Linux in Docker,
Windows with MSVC, and macOS with Apple Clang, then attaches the three standalone archives to that release only when
all builds succeed. Pushing a tag without publishing a release does not trigger these builds. The Windows release must
use `conan/profiles/msvc-release`; the regular `msvc` profile is for development and tests.

### Tests, CLI, and code quality

Run the configured test suite with:

```bash
ctest --preset gcc-debug
```

Use `msvc-debug` on Windows or `appleclang-debug` on macOS.

The optional Python CLI can check tools, configure a preset, and run the server:

```bash
uv sync
uv run karkinolution setup
uv run karkinolution run
```

`setup` checks the environment and configures the preset; it does not install compilers, Conan, or system packages.
See [`CLI.md`](CLI.md) for CLI options and [`docs/commands.md`](docs/commands.md) for the full preset and command list.

Run formatting and static analysis with:

```bash
karkinolution style check karkinolution app shared opsiamethystos
karkinolution tidy check karkinolution app shared opsiamethystos --build-dir build
```

`tidy check` needs a configured build with `compile_commands.json`. Use `--changed-since <git-ref>` to limit the tidy
check to changed files.

### Troubleshooting developer builds

* **CMake cannot find `conan_toolchain.cmake`:** run `conan install` first, with the same build type and host profile
  as the configure preset. On Windows, use the MSVC Developer PowerShell and the `msvc` profile for Debug builds.
* **Conan reports an incompatible compiler, standard library, or runtime:** select the matching profile listed above.
  The `msvc-release` profile is specifically for Release builds using the static MSVC runtime; do not use it for the
  regular Debug test build.
* **`karkinolution_standalone` is not a CMake target:** configure with an app/release preset that sets
  `KARKINOLUTION_BUILD_APP=ON`. The ordinary debug presets omit graphical app targets by default.
* **Raylib/GLFW fails to find X11 or OpenGL on Linux:** install the development packages for those system libraries,
  not just the runtime libraries. Conan supplies the C++ dependencies but does not replace Linux's native graphics
  development headers.
* **Apple release dependencies target a different macOS version:** include
  `-c tools.apple:deployment_target=14.0` in the Conan Release install and use the `appleclang-release` preset, which
  sets `CMAKE_OSX_DEPLOYMENT_TARGET=14.0`.
* **ThreadSanitizer fails before tests start with an incompatible memory layout:** this is a Linux ASLR/container
  limitation, not a test assertion or evidence of a data race. CI configures the required ASLR entropy before running
  TSan. See the `Configure ASLR for ThreadSanitizer` step in
  [`.github/workflows/build-test.yaml`](.github/workflows/build-test.yaml).

For the CI Docker image and Valgrind commands, see [`docs/commands.md`](docs/commands.md) and
[`.github/workflows/Nightly.yaml`](.github/workflows/Nightly.yaml).
