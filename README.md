# Beta166-PlusPlus

A faithful 1:1 **C++20** rewrite of **Minecraft Beta 1.6.6**—both the **client** (`b166_client`) and **dedicated server** (`b166_server`)—sharing a common core library with exact **Protocol v13** wire compatibility, NBT/McRegion world save parity, and authentic preservation of Beta 1.6.6's quirks and bugs.

> **Note:** This repository contains **no copyrighted Mojang assets, JARs, or decompiled Java source**. When full asset rendering is wired up, the client reads textures/fonts/lang directly from your own `client-b1.6.6.jar`.

---

## How to Build & Run

### 1. Install dependencies
You need a **C++20 compiler** (GCC or Clang), **CMake 3.20+**, **Ninja**, and development libraries for `zlib`, `SDL2`, `OpenGL`, `OpenAL`, and `GTest`.

- **Arch Linux:**
  ```bash
  sudo pacman -S cmake ninja gcc zlib sdl2 openal mesa gtest
  ```
- **Ubuntu / Debian:**
  ```bash
  sudo apt install cmake ninja-build g++ zlib1g-dev libsdl2-dev libopenal-dev libgl1-mesa-dev libgtest-dev
  ```
- **Fedora:**
  ```bash
  sudo dnf install cmake ninja-build gcc-c++ zlib-devel SDL2-devel openal-soft-devel mesa-libGL-devel gtest-devel
  ```

### 2. Clone & build
```bash
git clone https://github.com/fox-lindberg/Beta166-PlusPlus.git
cd Beta166-PlusPlus
cmake -S . -B build -G Ninja -DB166_BUILD_TESTS=ON
cmake --build build
```

*(Optional)* Build with AddressSanitizer + UndefinedBehaviorSanitizer:
```bash
cmake -S . -B build-asan -G Ninja -DB166_ASAN=ON -DB166_BUILD_TESTS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

### 3. Run the automated test suite
```bash
ctest --test-dir build --output-on-failure
```
This runs all **31 unit, quirks & Java differential parity tests** (RNG, `MathHelper`, `DataStream`, Perlin/Simplex noise, NBT, McRegion `.mcr`, block/item/furnace registries, chunk/biome/worldgen, `DataWatcher`, entities, tile entities, inventory, Protocol v13 packets, and Beta 1.6.6 quirks).

### 4. Run the dedicated server (`b166_server`)
Quick sanity check (prints protocol version and exits):
```bash
./build/server/b166_server --check
```

Start the headless TCP server (offline-mode, generates chunk `(0, 0)` on login):
```bash
./build/server/b166_server --port 25565 --seed 404
```

| Flag | Default | Description |
| :--- | :--- | :--- |
| `--check` | off | Print version/protocol info and exit immediately |
| `--port <num>` | `25565` | TCP port to listen on |
| `--seed <num>` | `404` | 64-bit world generation seed |

### 5. Run the client (`b166_client`)
Quick sanity check (no window opened):
```bash
./build/client/b166_client --check
```

Open the interactive 3D SDL2 + OpenGL 3.3 Core viewer (generates a 5×5 grid of real Beta 1.6.6 Overworld chunks with WASD + mouse-look, **Space**/**Shift** up/down, **Esc** to quit):
```bash
./build/client/b166_client --seed 404
```

> **Current state:** `b166_client` renders real generated Beta 1.6.6 terrain in 3D with directional face shading and linear fog (textures from `client-b1.6.6.jar`, GUIs, and OpenAL audio are next). `b166_server` reads/writes `server.properties` and handles Protocol v13 `Packet2Handshake` → `Packet1Login` → `Packet6SpawnPosition` → `Packet50PreChunk` → `Packet51MapChunk`.

---

## Project Layout

- `core/` (`libb166_core.a`) — Java-compatible `JavaRandom`, `MathHelper`, big-endian `DataStream`, Perlin/Simplex noise, `Vec3D`, `AxisAlignedBB`, zlib/gzip, NBT (`0..10`), McRegion `.mcr`, `WorldInfo`, `Material`, `Block` (`0..96`), `Item`, `FurnaceRecipes`, `Chunk`, `BiomeGenBase`, `WorldChunkManager`, `ChunkProviderGenerate`, `WorldGenMinable`/`WorldGenClay`, `DataWatcher`, `Entity`, `TileEntity`, `InventoryPlayer`, Protocol v13 `Packet`s, `TcpSocket`.
- `client/` (`b166_client`) — SDL2 + OpenGL 3.3 Core client (`JarReader`, `ShaderProgram`, `Tessellator`).
- `server/` (`b166_server`) — Headless Protocol v13 dedicated server.
- `tests/` (`b166_tests`) — GTest unit tests and bit-exact Java differential parity checks against OpenJDK 8 + Beta 1.6.6 `deobfuscated.jar`.

---

## Status

- [x] **Phase 0**: CMake build skeleton, `JavaRandom`, `MathHelper`, `DataStream`, Perlin/Simplex noise, `Vec3D`, `AxisAlignedBB`
- [x] **Phase 1**: NBT (`0..10` + empty-list quirk), zlib/gzip compression, McRegion (`.mcr`) `RegionFile`, `WorldInfo` (`level.dat`)
- [x] **Phase 2**: `Material`/`MapColor`, `Block` (`0..96`, no pistons, `lavaMoving` quirk, `lockedChest`, `trapdoor`), `Item` (`itemsList[32000]`), `FurnaceRecipes` (all 10)
- [x] **Phase 3 (core)**: `NibbleArray`, `Chunk`, `BiomeGenBase` (all 13), `WorldChunkManager`, `ChunkProviderGenerate`, `WorldGenMinable`, `WorldGenClay` (diagonal X-for-Z bug) — *remaining: Nether/Sky/caves/trees*
- [x] **Phase 4 (core)**: `DataWatcher`, `Entity` + `EntityList` (24 IDs), `TileEntity`, `InventoryPlayer` — *remaining: mob AI & containers*
- [x] **Phase 5 (core)**: Wire-exact Protocol v13 packets (`0, 1, 2, 3, 4, 6, 10, 13, 50, 51 zlib, 53, 255`) + `TcpSocket` — *remaining: ~45 packets*
- [x] **Phase 6 (3D terrain viewer)**: `JarReader`, GL 3.3 Core `ShaderProgram`, `Tessellator`, `ChunkMesher`, live 5×5 3D Overworld viewer w/ WASD + mouse-look — *remaining: texture atlas, `Model*`, `TextureFX`, OpenAL audio*
- [x] **Phase 7 (server foundation)**: Headless Protocol v13 `b166_server` w/ `PropertyManager` (`server.properties`), login + real chunk stream — *remaining: full simulation loop, commands & client GUIs*
- [x] **Phase 8 (quirks audit suite)**: `test_b166_quirks.cpp` regression suite verifying authentic Beta 1.6.6 bugs & remnants (`lavaMoving`, no pistons, `lockedChest`, `item.emerald`, food stacks, empty `NBTTagList`, `Vec3D::subtract`, `iceDesert`/`sky`, `WorldGenClay` X-for-Z bug)
- [x] **Phase 9 (differential harness)**: Bit-exact parity verified against OpenJDK 8 + `deobfuscated.jar` (`31/31` GTest passing, ASan/UBSan clean)

## License

Licensed under the **GNU General Public License v3.0 (GPL-3.0-only)**. See [LICENSE](LICENSE).
