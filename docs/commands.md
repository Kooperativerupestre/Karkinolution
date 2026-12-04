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

## CI

### Matrix

The CI jobs come from one file, [`.github/ci-matrix.json`](../.github/ci-matrix.json). Each entry names a preset, the
Conan profile, the build type and the suites it belongs to. `CI.yaml` runs the `push` suite on every push and pull
request, and `Nightly.yaml` runs the `nightly` suite every day at 21:00 (America/Sao_Paulo) or by hand from the Actions
tab. To add or remove a job, edit the matrix file; no workflow changes are needed.

| Toolchain | On every push | Nightly (adds) |
|---|---|---|
| Clang + libc++ (Linux) | Unit, ASan + UBSan, TSan, Release TSan | Release Unit |
| GCC + libstdc++ (Linux) | Unit | ASan + UBSan, TSan, Release Unit, Release TSan, Valgrind |
| MSVC (Windows) | Unit | ASan, Release Unit |
| Apple Clang (macOS) | Unit | TSan, Release Unit, Release TSan |

CLI tests, style and clang-tidy run on every push as before. The Windows and macOS jobs build only the test targets.

### Build image

```bash
docker build -f Dockerfile.ci -t karkinolution-ci .
```

### Configure, build, test

The project toolchain is C++23. It is the portable baseline because the code does not require C++26-only facilities
and the MSVC toolchain used by the Windows CI cannot enable the C++26 dialect through the CMake version used there.
The Linux presets use `clang-21`, `gcc-16` and ccache, all installed in the image.

Run the same steps as a CI job with the preset and the Conan profile of its matrix entry. This example runs
`clang-libcxx-ci-tsan`:

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci bash -e -c '
  conan profile detect --force
  conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/clang-libcxx
  cmake --preset clang-libcxx-ci-tsan
  cmake --build --preset clang-libcxx-ci-tsan
  ctest --preset clang-libcxx-ci-tsan
'
```

The sanitizer options are part of the preset, so no extra environment variables are needed. ThreadSanitizer needs a
lower address-space randomization on the host (the container shares the host kernel):

```bash
sudo sysctl -w vm.mmap_rnd_bits=28
```

### Valgrind

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace karkinolution-ci bash -e -c '
  conan profile detect --force
  conan install . --build=missing -s build_type=Debug -pr:h conan/profiles/gcc
  cmake --preset gcc-ci-debug
  cmake --build --preset gcc-ci-debug --target karkinolution_core_tests kshared_tests
  for suite in karkinolution_core_tests kshared_tests; do
    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 \
      "build-gcc-ci-debug/tests/$suite"
  done
'
```
