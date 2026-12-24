# Karkinolution

Karkinolution is a creature simulator written in C++. It focuses on modeling how an organism evolves within an ecosystem.

It is **not** a world-sandbox project: it does not aim to simulate realistic terrain or highly accurate physics, nor to scale to thousands of creatures. See [Vision](docs/VISION.md) for details.

## Platform Support

The project is currently developed by Koöperative Rüpestrën on Kubuntu, so Linux is the most reliably supported platform: every change is tested there directly. Windows 10 22H2 (build 19045) or newer (MSVC) and macOS (AppleClang; released binaries target macOS 14 or newer) are also supported. The test suite runs across all three, combining tools where available (sanitizers, ThreadSanitizer, Valgrind).

Known limitations:

- **x64 only.** The binary layer makes assumptions about the sizes of non-fixed-width types such as `int` and `long`. This can be resolved in a future version by replacing them with fixed-width types.
- **C++23 only.** Earlier standards are not supported.
- No web support.
- No mobile support.
- Local execution of libc++ ThreadSanitizer binaries inside the CI Docker image may fail before program startup when the container cannot provide the virtual-memory layout required by ThreadSanitizer. See [`HOW_TO_RUN.md`](HOW_TO_RUN.md) for the limitation and its CI implications.

## Dependencies

- Raylib
- FastNoise2
- Asio (standalone)
- Magic Enum

All dependencies are managed with Conan. Docker is also used. Third-party licenses are listed in [NOTICE](NOTICE.md).

## Architecture

Karkinolution is split into four modules:

| Module | Directory | Responsibility |
|---|---|---|
| **KShared** | `shared/` | Reusable infrastructure: types, algorithms, math, binary primitives (e.g. `OptionalReference`, `UniqueGift`, `unreachable_or_throw()`) |
| **Core** | `karkinolution/` | Simulation models (`Creature`, `Corpse`, `World`), domain APIs, protocol frames, server, client networking, R*-tree |
| **Opsiamethystos** | `opsiamethystos/` | Visual engine: shape drawing (squares, triangles, circles), components, panels, font manager |
| **App** | `app/` | The runnable application; integrates Core and Opsiamethystos |

Tests live in `tests/` (unit, invariant, protocol, networking, and integration) and documentation in `docs/`.

Architectural boundaries:

- `shared/` has no dependency on simulation or protocol models.
- `karkinolution/api/` is the domain boundary used by external consumers and networking adapters.
- `karkinolution/networking/` transports typed system and world requests through binary frames.
- `opsiamethystos/` and `app/` depend on client-facing APIs and presentation state, never the other way around.

## Creatures

Four species are currently implemented: Hippopotamus, Crab, Fish, and Crocodile. Their behaviors and state flows are still under development.

| Species | Sprite |
|---|---|
| Hippopotamus | <img src="assets/sprites/hippopotamus_large.png" width="96" alt="Hippopotamus sprite"> |
| Crab | <img src="assets/sprites/crab-large.png" width="96" alt="Crab sprite"> |
| Fish | <img src="assets/sprites/fish_large.png" width="96" alt="Fish sprite"> |
| Crocodile | <img src="assets/sprites/crocodile_large.png" width="96" alt="Crocodile sprite"> |

## Networking Overview

A typical request follows this path:

```text
client interpreter
    -> request frame and scope
    -> client transport
    -> server connection and session manager
    -> frame processor and domain API
    -> authoritative world
    -> response frame
    -> client response correlation and deserializer
```

The transport defines two scopes:

- `SERVER`: system operations, such as world acquisition.
- `WORLD`: operations on an already acquired world.

Responses are correlated with requests via request IDs. Because the client and server use asynchronous I/O and synchronized shared state, networking changes **must** be validated with ThreadSanitizer.

## Getting Started

Want to try the application without compiling the source?

1. Download the archive for your operating system from [GitHub Releases](https://github.com/Kooperativerupestre/Karkinolution/releases).
   The [latest stable release](https://github.com/Kooperativerupestre/Karkinolution/releases/latest) is also available directly.
2. Extract the complete archive.
3. Run `karkinolution_standalone` (`karkinolution_standalone.exe` on Windows).

The standalone executable opens the graphical application and starts its local server automatically; you do not need
to run a separate server. The archive includes the required assets, so keep its `assets` folder beside the executable.
For platform-specific download, installation, and troubleshooting steps, see [`HOW_TO_RUN.md`](HOW_TO_RUN.md).

Developers: [`HOW_TO_RUN.md`](HOW_TO_RUN.md) has the detailed Linux, Windows, and macOS toolchains, dependency setup,
build, test, and run instructions. [`docs/commands.md`](docs/commands.md) is the quick reference for presets and
development commands.

## Documentation

- [`docs/VISION.md`](docs/VISION.md): project scope and goals
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md): module responsibilities and the complete request/response flow
- [`HOW_TO_RUN.md`](HOW_TO_RUN.md): prerequisites, setup, build, run, tests, sanitizers, Docker, and CI
- [`docs/CLIENT.md`](docs/CLIENT.md): public C++ client API and lifecycle
- [`PROTOCOL.md`](PROTOCOL.md): protocol overview
- [`shared/binary/BINARY_CONVENTIONS.md`](shared/binary/BINARY_CONVENTIONS.md): SRI/DSI, layouts, offsets, and frame buffering
- [`karkinolution/networking/frame/README.md`](karkinolution/networking/frame/README.md): frame architecture and request flow
- [`karkinolution/networking/frame/FRAME_CONVENTIONS.md`](karkinolution/networking/frame/FRAME_CONVENTIONS.md): frame-specific protocol and layout rules
- [`docs/commands.md`](docs/commands.md): development commands and CMake presets
- [`CLI.md`](CLI.md): the `karkinolution` command-line tool
- [`docs/rules.md`](docs/rules.md): architectural and coding rules
- [`CONTRIBUTING.md`](CONTRIBUTING.md): contribution and commit conventions
- [`docs/anniversary/ANNIVERSARY.md`](docs/anniversary/ANNIVERSARY.md): project anniversary notes

## Contributing

Read [`CONTRIBUTING.md`](CONTRIBUTING.md) and the relevant architecture and testing guides before changing the project. Tests should protect meaningful invariants or exercise real integration flows; see [`tests/HOW_TO_CREATE_TESTS.md`](tests/HOW_TO_CREATE_TESTS.md) for the conventions.]]

## What You See

![Karkinolution application](docs/showcase.png)

The application connects to a running server and renders the authoritative world.

**Map (center).** The world spans coordinates -50 to 50 on both axes.

- **Circles** are soil tiles:
  - Blue: water
  - Brown: dirt
  - Beige: sand
  - Gray: stone


The image has Crab, Crocodile and Hippopotamus.

**Controls (left).** Set a name, sex, species, and X/Y position, then press **Make creature** to spawn it. **Tick world** advances the simulation by one step.

**Connection (top right).** Shows the connection state and lets you disconnect from the server.
