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

- [x] **Phase 0**: CMake build skeleton, `JavaRandom`, `MathHelper`, `DataStream`, Perlin/Simplex noise, `Vec3D`, `AxisAlignedBB`
- [x] **Phase 1**: NBT (`0..10` + empty-list quirk), zlib/gzip compression, McRegion (`.mcr`) `RegionFile`, `WorldInfo` (`level.dat`)
- [x] **Phase 2**: `Material`/`MapColor`, `Block` (`0..96`, no pistons, `lavaMoving` quirk, `lockedChest`, `trapdoor`), `Item` (`itemsList[32000]`), `FurnaceRecipes` (all 10)
- [x] **Phase 3 (core)**: `NibbleArray`, `Chunk`, `BiomeGenBase` (all 13), `WorldChunkManager`, `ChunkProviderGenerate`, `WorldGenMinable`, `WorldGenClay` (diagonal X-for-Z bug) — *remaining: Nether/Sky/caves/trees*
- [x] **Phase 4 (core)**: `DataWatcher`, `Entity` + `EntityList` (24 IDs), `TileEntity`, `InventoryPlayer` — *remaining: mob AI & containers*
- [x] **Phase 5 (core)**: Wire-exact Protocol v13 packets (`0, 1, 2, 3, 4, 6, 10, 13, 50, 51 zlib, 53, 255`) + `TcpSocket` — *remaining: ~45 packets*
- [ ] **Phase 6**: `JarReader`, GL 3.3 Core `ShaderProgram` & `Tessellator` done — *remaining: `RenderBlocks`, `Model*`, `TextureFX`, OpenAL audio*
- [ ] **Phase 7**: Headless Protocol v13 `b166_server` login+chunk loop done — *remaining: full simulation loop, commands & client GUIs*
- [ ] **Phase 8**: Beta 1.6.6 quirks & bugs parity audit
- [x] **Phase 9 (differential harness)**: Bit-exact parity verified against OpenJDK 8 + `deobfuscated.jar` (`28/28` GTest passing, ASan/UBSan clean)

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**. See [LICENSE](LICENSE).
