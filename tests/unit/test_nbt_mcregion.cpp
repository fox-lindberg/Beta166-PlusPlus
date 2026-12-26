// File: test_nbt_mcregion.cpp
// Role: Unit tests for gzip/zlib compression, NBT round-trips, empty list quirk,
//       WorldInfo, and McRegion (.mcr) sector allocation/overwrite.
#include "b166/nbt/NBT.hpp"
#include "b166/util/Compression.hpp"
#include "b166/world/save/RegionFile.hpp"
#include "b166/world/save/WorldInfo.hpp"

#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

using namespace b166;
using namespace b166::nbt;

TEST(CompressionTest, GzipAndZlibRoundTrip) {
    std::vector<u8> input;
    for (int i = 0; i < 4096; ++i) {
        input.push_back(static_cast<u8>((i * 31) & 0xFF));
    }

    auto gz = Compression::gzipCompress(input);
    EXPECT_EQ(Compression::gzipDecompress(gz), input);

    auto zl = Compression::zlibCompress(input);
    EXPECT_EQ(Compression::zlibDecompress(zl), input);
}

TEST(NBTTest, AllTagTypesRoundTripGzipped) {
    NBTTagCompound root;
    root.setKey("Data");
    root.setByte("b", -7);
    root.setShort("s", -12345);
    root.setInteger("i", 19132);
    root.setLong("l", 404999999999LL);
    root.setFloat("f", 2.5f);
    root.setDouble("d", -99.125);
    root.setString("str", "Beta 1.6.6");
    root.setBoolean("flag", true);
    root.setByteArray("arr", {1, 2, 3, 255});

    NBTTagList list;
    list.setTag(std::make_unique<NBTTagInt>(10));
    list.setTag(std::make_unique<NBTTagInt>(20));
    root.setTagList("ints", list);

    // Beta 1.6.6 quirk: empty list writes element type TAG_Byte (1).
    NBTTagList emptyList;
    root.setTagList("empty", emptyList);

    NBTTagCompound nested;
    nested.setString("inner", "ok");
    root.setCompoundTag("sub", nested);

    auto gz = CompressedStreamTools::writeGzipped(root);
    auto decoded = CompressedStreamTools::readGzipped(gz);

    EXPECT_EQ(decoded.getKey(), "Data");
    EXPECT_EQ(decoded.getByte("b"), -7);
    EXPECT_EQ(decoded.getShort("s"), -12345);
    EXPECT_EQ(decoded.getInteger("i"), 19132);
    EXPECT_EQ(decoded.getLong("l"), 404999999999LL);
    EXPECT_FLOAT_EQ(decoded.getFloat("f"), 2.5f);
    EXPECT_DOUBLE_EQ(decoded.getDouble("d"), -99.125);
    EXPECT_EQ(decoded.getString("str"), "Beta 1.6.6");
    EXPECT_TRUE(decoded.getBoolean("flag"));
    EXPECT_EQ(decoded.getByteArray("arr"), (std::vector<u8>{1, 2, 3, 255}));

    auto decodedList = decoded.getTagList("ints");
    ASSERT_EQ(decodedList.tagCount(), 2U);
    EXPECT_EQ(dynamic_cast<NBTTagInt*>(decodedList.tagAt(0))->intValue, 10);
    EXPECT_EQ(dynamic_cast<NBTTagInt*>(decodedList.tagAt(1))->intValue, 20);

    auto decodedEmpty = decoded.getTagList("empty");
    EXPECT_EQ(decodedEmpty.tagCount(), 0U);
    EXPECT_EQ(decodedEmpty.elementType(), TagType::Byte);

    EXPECT_EQ(decoded.getCompoundTag("sub").getString("inner"), "ok");
}

TEST(WorldInfoTest, RoundTripMetadata) {
    save::WorldInfo info(404LL, "TestWorld");
    info.spawnX = 12;
    info.spawnY = 70;
    info.spawnZ = -8;
    info.worldTime = 6000;
    info.raining = true;
    info.rainTime = 1200;

    NBTTagCompound player;
    player.setInteger("Dimension", -1);
    info.playerTag = player;

    auto tag = info.toNBTTagCompound();
    save::WorldInfo restored(tag);

    EXPECT_EQ(restored.randomSeed, 404LL);
    EXPECT_EQ(restored.levelName, "TestWorld");
    EXPECT_EQ(restored.spawnX, 12);
    EXPECT_EQ(restored.spawnY, 70);
    EXPECT_EQ(restored.spawnZ, -8);
    EXPECT_EQ(restored.worldTime, 6000);
    EXPECT_TRUE(restored.raining);
    EXPECT_EQ(restored.rainTime, 1200);
    EXPECT_EQ(restored.saveVersion, 19132);
    EXPECT_EQ(restored.dimension, -1);
}

TEST(RegionFileTest, WriteReadOverwriteAndReopen) {
    auto tempPath = std::filesystem::temp_directory_path() / "b166_test_r.0.0.mcr";
    std::filesystem::remove(tempPath);

    {
        save::RegionFile region(tempPath);
        EXPECT_FALSE(region.isChunkSaved(0, 0));

        NBTTagCompound c0;
        NBTTagCompound level;
        level.setInteger("xPos", 0);
        level.setInteger("zPos", 0);
        level.setByteArray("Blocks", std::vector<u8>(32768, 1));
        c0.setCompoundTag("Level", level);

        ASSERT_TRUE(region.writeChunkNBT(0, 0, c0));
        EXPECT_TRUE(region.isChunkSaved(0, 0));

        // Overwrite with larger uncompressible-ish payload to exercise sector reallocation.
        std::vector<u8> big(32768);
        for (std::size_t i = 0; i < big.size(); ++i) {
            big[i] = static_cast<u8>((i * 73 + 19) ^ (i >> 5));
        }
        level.setByteArray("Blocks", big);
        c0.setCompoundTag("Level", level);
        ASSERT_TRUE(region.writeChunkNBT(0, 0, c0));

        // Write a second chunk in the same region.
        NBTTagCompound c1;
        NBTTagCompound l1;
        l1.setInteger("xPos", 5);
        l1.setInteger("zPos", 7);
        c1.setCompoundTag("Level", l1);
        ASSERT_TRUE(region.writeChunkNBT(5, 7, c1));
    }

    // Reopen from disk and verify persistence.
    {
        save::RegionFile region(tempPath);
        EXPECT_TRUE(region.isChunkSaved(0, 0));
        EXPECT_TRUE(region.isChunkSaved(5, 7));
        EXPECT_FALSE(region.isChunkSaved(1, 1));

        auto c0 = region.readChunkNBT(0, 0);
        ASSERT_TRUE(c0.has_value());
        EXPECT_EQ(c0->getCompoundTag("Level").getInteger("xPos"), 0);
        EXPECT_EQ(c0->getCompoundTag("Level").getByteArray("Blocks").size(), 32768U);

        auto c1 = region.readChunkNBT(5, 7);
        ASSERT_TRUE(c1.has_value());
        EXPECT_EQ(c1->getCompoundTag("Level").getInteger("xPos"), 5);
        EXPECT_EQ(c1->getCompoundTag("Level").getInteger("zPos"), 7);
    }

    std::filesystem::remove(tempPath);
}
