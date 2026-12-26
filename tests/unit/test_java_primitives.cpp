// File: test_java_primitives.cpp
// Role: Unit tests for JavaRandom, MathHelper, DataStream, Noise, Vec3D, and AxisAlignedBB.
#include "b166/util/AxisAlignedBB.hpp"
#include "b166/util/DataStream.hpp"
#include "b166/util/JavaRandom.hpp"
#include "b166/util/MathHelper.hpp"
#include "b166/util/Noise.hpp"
#include "b166/util/Vec3D.hpp"

#include <gtest/gtest.h>
#include <cmath>
#include <vector>

using namespace b166;

TEST(JavaRandomTest, SeedZeroFirstOutputs) {
    // Verified against OpenJDK java.util.Random(0L).
    JavaRandom rng(0LL);
    EXPECT_EQ(rng.nextInt(), -1155484576);
    EXPECT_EQ(rng.nextInt(), -723955400);
    EXPECT_EQ(rng.nextInt(100), 29);
}

TEST(JavaRandomTest, PowerOfTwoAndBounds) {
    JavaRandom rng(123456789LL);
    for (int i = 0; i < 1000; ++i) {
        i32 v = rng.nextInt(16);
        EXPECT_GE(v, 0);
        EXPECT_LT(v, 16);
    }
    EXPECT_EQ(rng.nextInt(0), 0);
}

TEST(JavaRandomTest, NextGaussianProducesFiniteValues) {
    JavaRandom rng(42LL);
    double sum = 0.0;
    constexpr int N = 2000;
    for (int i = 0; i < N; ++i) {
        double g = rng.nextGaussian();
        EXPECT_TRUE(std::isfinite(g));
        sum += g;
    }
    EXPECT_NEAR(sum / N, 0.0, 0.1);
}

TEST(MathHelperTest, SinCosAndFloor) {
    EXPECT_FLOAT_EQ(MathHelper::sin(0.0f), 0.0f);
    EXPECT_NEAR(MathHelper::cos(0.0f), 1.0f, 1e-5f);
    EXPECT_EQ(MathHelper::floor_double(3.9), 3);
    EXPECT_EQ(MathHelper::floor_double(-0.1), -1);
    EXPECT_EQ(MathHelper::floor_double(-2.0), -2);
    EXPECT_EQ(MathHelper::bucketInt(-1, 16), -1);
    EXPECT_EQ(MathHelper::bucketInt(-16, 16), -1);
    EXPECT_EQ(MathHelper::bucketInt(-17, 16), -2);
    EXPECT_EQ(MathHelper::bucketInt(16, 16), 1);
}

TEST(DataStreamTest, RoundTripPrimitivesAndStrings) {
    DataOutput out;
    out.writeByte(-42);
    out.writeShort(-1234);
    out.writeInt(0x12345678);
    out.writeLong(-987654321012345LL);
    out.writeFloat(3.5f);
    out.writeDouble(-123.456789);
    out.writeUTF("Hello Beta 1.6.6!");
    out.writePacketString("§aEmerald§f");

    DataInput in(out.buffer());
    EXPECT_EQ(in.readByte(), -42);
    EXPECT_EQ(in.readShort(), -1234);
    EXPECT_EQ(in.readInt(), 0x12345678);
    EXPECT_EQ(in.readLong(), -987654321012345LL);
    EXPECT_FLOAT_EQ(in.readFloat(), 3.5f);
    EXPECT_DOUBLE_EQ(in.readDouble(), -123.456789);
    EXPECT_EQ(in.readUTF(), "Hello Beta 1.6.6!");
    EXPECT_EQ(in.readPacketString(64), "§aEmerald§f");
    EXPECT_EQ(in.remaining(), 0U);
}

TEST(NoiseTest, PerlinAndOctavesDeterministic) {
    JavaRandom r1(404LL);
    NoiseGeneratorOctaves o1(r1, 8);
    std::vector<double> a1;
    o1.generateNoiseOctaves(a1, 0, 0, 0, 5, 17, 5, 1.0 / 684.412, 1.0 / 684.412, 1.0 / 684.412);

    JavaRandom r2(404LL);
    NoiseGeneratorOctaves o2(r2, 8);
    std::vector<double> a2;
    o2.generateNoiseOctaves(a2, 0, 0, 0, 5, 17, 5, 1.0 / 684.412, 1.0 / 684.412, 1.0 / 684.412);

    ASSERT_EQ(a1.size(), 5U * 17U * 5U);
    EXPECT_EQ(a1, a2);
}

TEST(NoiseTest, Simplex2DDeterministic) {
    JavaRandom r1(404LL);
    NoiseGeneratorOctaves2 s1(r1, 4);
    std::vector<double> a1;
    s1.generateNoise(a1, 0.0, 0.0, 16, 16, 0.025, 0.025, 0.25);

    ASSERT_EQ(a1.size(), 256U);
    for (double v : a1) {
        EXPECT_TRUE(std::isfinite(v));
    }
}

TEST(GeometryTest, Vec3DSubtractOrderMatchesBeta) {
    Vec3D a(1.0, 2.0, 3.0);
    Vec3D b(4.0, 6.0, 8.0);
    Vec3D c = a.subtract(b); // Beta returns (other - this)
    EXPECT_DOUBLE_EQ(c.xCoord, 3.0);
    EXPECT_DOUBLE_EQ(c.yCoord, 4.0);
    EXPECT_DOUBLE_EQ(c.zCoord, 5.0);
}

TEST(GeometryTest, AABBInterceptAndOffsets) {
    AxisAlignedBB box(0.0, 0.0, 0.0, 1.0, 1.0, 1.0);
    auto hit = box.calculateIntercept(Vec3D(-2.0, 0.5, 0.5), Vec3D(2.0, 0.5, 0.5));
    ASSERT_TRUE(hit.has_value());
    EXPECT_EQ(hit->sideHit, 4); // -X face
    EXPECT_DOUBLE_EQ(hit->hitVec.xCoord, 0.0);

    AxisAlignedBB mover(-1.5, 0.2, 0.2, -0.5, 0.8, 0.8);
    EXPECT_DOUBLE_EQ(box.calculateXOffset(mover, 1.0), 0.5);
}
