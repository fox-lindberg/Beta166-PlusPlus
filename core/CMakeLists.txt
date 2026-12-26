# Shared Beta 1.6.6 simulation, storage, worldgen, and Protocol v13 core library.
add_library(b166_core STATIC
    src/util/JavaRandom.cpp
    src/util/MathHelper.cpp
    src/util/DataStream.cpp
    src/util/Compression.cpp
    src/util/Noise.cpp
    src/util/Vec3D.cpp
    src/util/AxisAlignedBB.cpp
    src/nbt/NBT.cpp
    src/world/save/RegionFile.cpp
    src/world/save/WorldInfo.cpp
    src/world/Material.cpp
    src/block/Block.cpp
    src/item/Item.cpp
    src/recipe/FurnaceRecipes.cpp
    src/world/chunk/Chunk.cpp
    src/world/biome/BiomeGenBase.cpp
    src/world/biome/WorldChunkManager.cpp
    src/world/gen/ChunkProviderGenerate.cpp
    src/world/gen/WorldGenFeatures.cpp
    src/entity/DataWatcher.cpp
    src/entity/Entity.cpp
    src/tileentity/TileEntity.cpp
    src/inventory/InventoryPlayer.cpp
    src/net/Packet.cpp
    src/net/TcpSocket.cpp
)

add_library(b166::core ALIAS b166_core)

target_include_directories(b166_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(b166_core
    PUBLIC
        ZLIB::ZLIB
        Threads::Threads
)

b166_set_warnings(b166_core)
