# Beta166-PlusPlus

A faithful 1:1 **C++20** rewrite of **Minecraft Beta 1.6.6**—both the **client** and **dedicated server**—sharing a common core library with exact **Protocol v13** wire compatibility, McRegion/NBT parity, and full preservation of authentic Beta 1.6.6 quirks and bugs.

> **Note:** This repository contains **no copyrighted Mojang assets, JARs, or decompiled Java source**. The client is designed to load assets at runtime from your own legitimate `client-b1.6.6.jar`.

## Architecture

- `core/` (`libb166_core.a`) — Java-compatible RNG, `MathHelper`, big-endian `DataStream` (Modified UTF-8 + UTF-16BE), Perlin/Simplex noise, geometry (`Vec3D`, `AxisAlignedBB`), and upcoming NBT/McRegion, registries, worldgen, entities, and Protocol v13 packets.
- `client/` (`b166_client`) — SDL2 + OpenGL 3.3 Core Profile client, OpenAL Soft + `stb_vorbis` audio.
- `server/` (`b166_server`) — Headless dedicated server targeting Protocol v13 interoperability with vanilla Java Beta 1.6.6.
- `tests/` (`b166_tests`) — GTest unit and Java differential parity suite.

## Build & Test

### Requirements
- CMake 3.20+, Ninja, C++20 compiler (GCC/Clang)
- `zlib`, `SDL2`, `OpenGL`, `OpenAL`, `GTest`

```bash
cmake -S . -B build -G Ninja -DB166_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Optional sanitizer build:
```bash
cmake -S . -B build-asan -G Ninja -DB166_ASAN=ON -DB166_BUILD_TESTS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## Status

- [x] **Phase 0**: CMake build skeleton, `JavaRandom`, `MathHelper`, `DataStream`, Perlin/Simplex noise, `Vec3D`, `AxisAlignedBB`, bootable client/server stubs, GTest suite (9/9 passing)
- [ ] **Phase 1**: NBT, compression & McRegion (`.mcr`) world storage
- [ ] **Phase 2**: Materials, blocks (`0..96`), items, recipes, stats & achievements
- [ ] **Phase 3**: Chunks, lighting, biomes & Overworld/Nether/Sky worldgen
- [ ] **Phase 4**: Entities, mobs, vehicles, tile entities, inventories & AI
- [ ] **Phase 5**: Full Protocol v13 networking layer (all 57 registered packets)
- [ ] **Phase 6**: Asset loading (`client-b1.6.6.jar`), GL 3.3 rendering & OpenAL audio
- [ ] **Phase 7**: Client GUIs, gameplay loops & full dedicated server
- [ ] **Phase 8**: Beta 1.6.6 quirks & bugs parity audit
- [ ] **Phase 9**: Differential verification & vanilla Java interop testing

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**. See [LICENSE](LICENSE).
