# How to Run - Karkinolution

Run every command from the repository root. This page covers the first run. The full list of commands and presets is in
[`docs/commands.md`](docs/commands.md).

## Requirements

* CMake 3.28 or newer
* Ninja
* Windows 10 22H2 (build 19045) or newer (when building on Windows with MSVC)
* Clang 21 with GCC 16's libstdc++ headers and libraries. The presets select
  `clang-21` and configure `-stdlib=libstdc++ --gcc-toolchain=/usr`.
  The `clang-libcxx-` and `appleclang-` presets use `-stdlib=libc++ -fexperimental-library` (Apple Clang:
  `-fexperimental-library`); libc++ needs `-fexperimental-library` to enable `std::osyncstream`. The `gcc-`
  presets need GCC 16 and the `msvc-` presets MSVC. See [`docs/commands.md`](docs/commands.md) for the naming scheme.
* Git
* [Conan 2.x](https://conan.io/) (`conan>=2.34.0`, available via `pip`, system packages, or `uv`)
* [`uv`](https://docs.astral.sh/uv/) (optional, if using uv for Python/Conan tooling)
* Network access on the first install/configure to fetch Conan packages
* Pass this requirements file [requirements.hpp](src/karkinolution/core/requirements.hpp)

## 1. Get the code

The official project toolchain is C++23, Clang 21, and libstdc++ 16. C++23 is
used because the project does not depend on C++26-only facilities and the MSVC
toolchain available on Windows does not currently support the C++26 dialect in
the CMake version used by CI. Verify
that Clang selects GCC 16 before configuring:

```bash
clang++-21 -std=c++23 -E -x c++ /dev/null -v
printf '#include <expected>\nint main() { std::expected<int, int> value = 1; }\n' | \
  clang++-21 --gcc-toolchain=/usr -stdlib=libstdc++ -std=c++23 -x c++ -fsyntax-only -
```

For a manual build using libc++, pass `-fexperimental-library` along with
`-stdlib=libc++` in the C++ compiler flags. The `clang-libcxx-` presets, including
their sanitizer variants, set both flags automatically.

Clone the repository:

```bash
git clone https://github.com/Kooperativerupestre/karkinolution.git
cd karkinolution
```

## 2. Initialize dependencies with Conan

The project manages external C++ dependencies using [Conan 2](conanfile.py).

Detect your default Conan profile (first time only) and install the packages:

```bash
# Detect default profile if not done yet
conan profile detect --force

# Install dependencies for Debug (used by clang-debug, clang-sanitizers, clang-tsan, clang-app-debug presets)
conan install . --build=missing -s build_type=Debug

# Or for Release (used by clang-release, clang-native presets)
conan install . --build=missing -s build_type=Release
```

The other toolchains need their own host profile so that the packages match the compiler and standard library:
`-pr:h conan/profiles/clang-libcxx` for the `clang-libcxx-` presets, `-pr:h conan/profiles/gcc` for `gcc-` and
`-pr:h conan/profiles/msvc` for `msvc-`. The `appleclang-` presets use the default profile.

> **Using `uv`:**
> If you run Conan in a virtual environment via `uv`:
> ```bash
> uv run conan profile detect --force
> uv run conan install . --build=missing -s build_type=Debug
> ```

Conan generates the toolchain and dependencies files under `build/Debug/generators/conan_toolchain.cmake` (or `build/Release/generators/conan_toolchain.cmake`), which are automatically referenced by `CMakePresets.json`.

## 3. Configure and build

Pick one. Both use the `clang-debug` preset from [`CMakePresets.json`](CMakePresets.json).

**With the CLI** ([`CLI.md`](CLI.md) explains how to activate it):

```bash
karkinolution setup
```

`setup` checks the tools, then configures. If something is missing, it reports the problem and the
exact command to fix it.

**With CMake directly:**

```bash
cmake --preset clang-debug
cmake --build --preset clang-debug
```

Configure once. After that, `cmake --build --preset clang-debug` is enough: `.cpp` files are collected with
`CONFIGURE_DEPENDS`, so new source files are picked up on the next build.

## 4. Run the server

```bash
karkinolution run
```

`run` builds `karkinolution_server` and starts it. It is the same as:

```bash
cmake --build build --target karkinolution_server
./build/karkinolution_server
```

* The server listens on port `9000` ([`port.hpp`](karkinolution/networking/port.hpp)).
* More networking questions: [`help.md`](karkinolution/networking/help.md).

The starter client executable initializes the client and connects to the local server:

```bash
cmake --build build --target karkinolution_client
./build/karkinolution_client
```

## 5. Run the view

**With the CLI:**

```bash
karkinolution setup --preset clang-app-debug
karkinolution run --preset clang-app-debug
```

**With CMake directly:**

```bash
cmake --preset clang-app-debug
cmake --build --preset clang-app-debug
./build-app/karkinolution_app
```

Or, if you want to run it in standalone mode, with the client and server in the same executable:

```bash
cmake --preset clang-app-debug
cmake --build --preset clang-app-debug
./build-app/karkinolution_standalone
```

When building with the `clang-release` preset, the server, client, core library, shared library, app and standalone are built:

```bash
cmake --preset clang-release
cmake --build --preset clang-release
./build-release/karkinolution_app
```

Or, if you want standalone

```bash
cmake --preset clang-rlease
cmake --build --preset clang-release
./build-release/karkinolution_standalone
```

## 6. Run the tests

```bash
ctest --preset clang-debug
```

### Local Docker and ThreadSanitizer compatibility

The project's CI image provides the Clang, libc++, and sanitizer toolchain used by the Linux libc++ jobs. It does not, by itself, provide an equivalent kernel security and virtual-memory environment.

ThreadSanitizer reserves a large shadow-memory region at process startup. The reservation depends on a compatible virtual-address layout. Linux address-space layout randomization (ASLR), including the configured `vm.mmap_rnd_bits` value, can place mappings where the ThreadSanitizer runtime cannot establish its shadow memory. The runtime then attempts to reduce or disable ASLR. An unprivileged process inside a Docker container may be unable to change that kernel-level setting or its process personality, producing an error such as:

```text
FATAL: ThreadSanitizer: encountered an incompatible memory layout but was unable to disable ASLR
```

This failure occurs before `main()` and before the test code runs. It is therefore an execution-environment failure, not evidence that libc++ failed to compile and not evidence of a data race in the tested code. It can also occur during CMake's `gtest_discover_tests()` step because discovery executes each instrumented test binary.

The Linux CI workflow configures a lower ASLR entropy setting before running the TSan jobs. A local container started from the same image may still lack the required host-kernel permission or layout. Consequently, a successful libc++ compiler probe or dependency build does not prove that local libc++ TSan execution is available. Treat the CI TSan job as the authoritative validation when the local container reports this startup failure.

## Dependencies (Conan)

External dependencies are managed through [Conan 2](conanfile.py):

| Dependency | Version | Purpose |
|---|---|---|
| FastNoise2 | `1.1.1` | Noise generation |
| asio | `1.38.2` | Networking and asynchronous I/O |
| GoogleTest | `1.18.0` | Unit and integration testing |
| magic_enum | `0.9.8` | Enum reflection utilities |
| raylib | `6.2` | Graphical view / windowing |

Running `conan install . --build=missing -s build_type=Debug` generates the toolchain files in `build/Debug/generators/` required before running `cmake --preset ...` (on Windows the toolchain is `build/generators/conan_toolchain.cmake`).

## Style and tidy checks

```bash
karkinolution style check karkinolution app
karkinolution tidy check karkinolution app --build-dir build
```

Check only the files changed since a Git ref (compared against the merge base):

```bash
karkinolution tidy check karkinolution app --build-dir build --changed-since origin/main
```

`tidy check` needs `build/compile_commands.json`, which is regenerated on every configure.

## About CLI and Running

The CLI can be used to run the server and client (`karkinolution run --preset clang-debug` and `karkinolution run --preset clang-app-debug`). However, if you need more control over which executables are built and run, avoid using `run` directly. Instead, select the specific target you want to build and execute.