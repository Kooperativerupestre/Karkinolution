# Development Commands

Run from the repository root. Builds are configured through [`CMakePresets.json`](../CMakePresets.json).
Use `--parallel 2` for local builds so only one build runs with bounded concurrency.

## Presets

Every preset is named `<toolchain>-<variant>`. The prefix says which compiler and standard library the preset uses.
Each toolchain belongs to one operating system, and CMake hides the presets of the other systems from
`cmake --list-presets`.

| Prefix | Compiler and standard library | System | Conan host profile |
|---|---|---|---|
| `clang-` | `clang-21` + libstdc++ (everyday development) | Linux | default (`conan profile detect`) |
| `clang-libcxx-` | `clang-21` + libc++ with `-fexperimental-library` | Linux | `conan/profiles/clang-libcxx` |
| `gcc-` | `gcc-16` + libstdc++ | Linux | `conan/profiles/gcc` |
| `msvc-` | MSVC | Windows | `conan/profiles/msvc` |
| `appleclang-` | Apple Clang from Xcode + libc++ with `-fexperimental-library` | macOS | default |

| Variant | Build type | Purpose |
|---|---|---|
| `debug` | Debug | Development and unit tests |
| `release` | Release | Optimized build |
| `sanitizers` | Debug | AddressSanitizer and UBSan (AddressSanitizer only on MSVC) |
| `tsan` | Debug | ThreadSanitizer (not available on MSVC) |
| `release-tsan` | Release | ThreadSanitizer on optimized code (not available on MSVC) |

`clang-libcxx-` and `gcc-` have all five variants. `msvc-` has `debug`, `release` and `sanitizers`. `appleclang-` has
`debug`, `release`, `tsan` and `release-tsan`. The `clang-` toolchain has these presets in addition to its variants:

| Preset | Build directory | Purpose |
|---|---|---|
| `clang-debug` | `build` | Everyday development |
| `clang-app-debug` | `build-app` | Debug with `karkinolution_app` and raylib |
| `clang-release` | `build-release` | Optimized build (includes `karkinolution_server`, `karkinolution_client`, and `karkinolution_app`) |
| `clang-native` | `build-native` | Optimized with `-march=native` (same targets as `clang-release`). Benchmarking only, not portable. |
| `clang-sanitizers` | `build-sanitizers` | Debug with AddressSanitizer and UBSan |
| `clang-tsan` | `build-tsan` | Debug with ThreadSanitizer |
| `clang-ci-tidy` | `build-tidy` | Debug build with the app, used by clang-tidy in CI |

**CI variants.** Linux toolchains also have `<toolchain>-ci-<variant>` presets (for example `gcc-ci-tsan`). They are the
same builds with ccache enabled and a separate build directory, so a container never reuses the build directory of
the host. They build the test targets plus `karkinolution_server` and `karkinolution_client`. For `clang-` only
`clang-ci-debug`, `clang-ci-sanitizers` and `clang-ci-tsan` exist, in `build-ci`, `build-ci-sanitizers` and
`build-ci-tsan`. `msvc-` and `appleclang-` presets are used by CI as they are and build only the test targets.

**Build directories.** The presets above with a listed directory keep it. Every other preset builds into
`build-<preset name>`, for example `build-gcc-ci-tsan`.

**Single-component presets.** `clang-core-<variant>`, `clang-shared-<variant>` and `clang-opsiamethystos-<variant>` build
only that component (`karkinolution_core` with the executables, `kshared`, or `opsiamethystos`, each with its tests).
The variants are `debug`, `sanitizers`, `tsan`, `ci-debug`, `ci-sanitizers` and `ci-tsan`, and each one uses the
build directory of the matching `clang-` configure preset.

List them with `cmake --list-presets`. Every configure preset has a matching build preset. Every preset except
`clang-app-debug`, `clang-native` and `clang-ci-tidy` also has a test preset.

### Conan before configuring

The dependencies must be built with the same standard library as the preset. Install them with the profile of the
toolchain, using the build type of the variant:

```bash
conan profile detect --force
conan install . --build=missing -s build_type=Debug                                  # clang-*, appleclang-*
conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/clang-libcxx  # clang-libcxx-*
conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/gcc           # gcc-*
conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/msvc          # msvc-*
```

Use `-s build_type=Release` for `release` and `release-tsan`. The toolchain file is
`build/<build type>/generators/conan_toolchain.cmake`, except on Windows, where it is
`build/generators/conan_toolchain.cmake`.

## Local Development

### Configure and build (Debug)

```bash
cmake --preset clang-debug
cmake --build --preset clang-debug
```

FastNoise2, asio, GoogleTest, magic_enum, and raylib are submodules. Raylib is enabled for view presets. See [`HOW_TO_RUN.md`](../HOW_TO_RUN.md).

### Run

```bash
./build/karkinolution_server
ctest --preset clang-debug
ctest --preset clang-debug -R '<regex>'
```

`karkinolution run` builds and starts the server in one step ([`CLI.md`](../CLI.md)).

### Build a single target

```bash
cmake --build build --target karkinolution_server
cmake --build build --target karkinolution_client
cmake --build build --target karkinolution_tests
```

### Rebuild from scratch

```bash
rm -rf build && cmake --preset clang-debug && cmake --build --preset clang-debug
```

### `compile_commands.json`

Regenerated on every reconfigure. Re-run `cmake --preset clang-debug` when stale.

## Release Build

```bash
cmake --preset clang-release
cmake --build --preset clang-release
ctest --preset clang-release
```

### Native-optimized (benchmarking only - not portable)

```bash
cmake --preset clang-native
cmake --build --preset clang-native
```

### Sanitizers (AddressSanitizer and UBSan)

```bash
cmake --preset clang-sanitizers
cmake --build --preset clang-sanitizers
ctest --preset clang-sanitizers
```

## Docker Compose

### Development container

```bash
docker compose build development
docker compose run --rm development
```

Inside the container (`/workspace` is the source root):

```bash
cmake --build /workspace/build
ctest --test-dir /workspace/build --output-on-failure
```

Build artifacts and ccache live in named Docker volumes.

### Test image

```bash
docker compose build test
docker compose run --rm test
```

Rebuild after source changes:

```bash
docker compose build --no-cache test && docker compose run --rm test
```

### Other

```bash
docker compose run --rm development bash   # shell
docker compose down                        # stop services
docker compose down -v                     # stop + delete volumes
```

## CI (Docker)

### Build image

```bash
docker build -f Dockerfile.ci -t karkinolution-ci .
```

### Configure, build, test

The project toolchain is C++23 with Clang 21 and GCC 16's libstdc++. C++23 is
the portable project baseline because the code does not require C++26-only
facilities and the MSVC toolchain used by the Windows CI cannot enable the
C++26 dialect through the CMake version used there. The CI presets use
`clang-21` and ccache, which are installed in the image; the presets explicitly
select libstdc++ through `-stdlib=libstdc++ --gcc-toolchain=/usr`.

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci cmake --preset clang-ci-debug
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci cmake --build --preset clang-ci-debug
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci ctest --preset clang-ci-debug
```

### Sanitizers

The sanitizer options are part of the preset, so no extra environment variables are needed.

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci cmake --preset clang-ci-sanitizers
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci cmake --build --preset clang-ci-sanitizers
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci ctest --preset clang-ci-sanitizers
```

### Valgrind

```bash
docker run --rm -v "$PWD:/workspace" karkinolution-ci \
  cmake -S /workspace -B /workspace/build-valgrind -G Ninja \
  -DCMAKE_C_COMPILER=clang-21 -DCMAKE_CXX_COMPILER=clang++-21 \
  -DCMAKE_CXX_FLAGS="-stdlib=libstdc++ --gcc-toolchain=/usr" \
  -DCMAKE_BUILD_TYPE=Debug

docker run --rm -v "$PWD:/workspace" karkinolution-ci \
  cmake --build /workspace/build-valgrind

docker run --rm -v "$PWD:/workspace" karkinolution-ci \
  valgrind --leak-check=full --show-leak-kinds=all \
  --track-origins=yes --error-exitcode=1 \
  /workspace/build-valgrind/tests/karkinolution_tests
```
