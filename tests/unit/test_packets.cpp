// File: test_packets.cpp
// Role: Wire-exact round-trip tests for Phase 5 Beta 1.6.6 Protocol v13 packets.
#include "b166/net/Packet.hpp"

#include <gtest/gtest.h>

using namespace b166;
using namespace b166::net;

TEST(PacketTest, HandshakeAndLoginRoundTrip) {
    Packet2Handshake hs;
    hs.username = "Freeman";

    DataOutput out;
    Packet::writeFramed(hs, out);

    Packet1Login login;
    login.protocolVersion = kProtocolVersion;
    login.username = "Freeman";
    login.mapSeed = 404LL;
    login.dimension = 0;
    Packet::writeFramed(login, out);

    DataInput in(out.buffer());
    auto p1 = Packet::readFramed(in);
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(p1->packetId(), 2);
    EXPECT_EQ(dynamic_cast<Packet2Handshake&>(*p1).username, "Freeman");

    auto p2 = Packet::readFramed(in);
    ASSERT_NE(p2, nullptr);
    EXPECT_EQ(p2->packetId(), 1);
    auto& l = dynamic_cast<Packet1Login&>(*p2);
    EXPECT_EQ(l.protocolVersion, 13);
    EXPECT_EQ(l.username, "Freeman");
    EXPECT_EQ(l.mapSeed, 404LL);
    EXPECT_EQ(l.dimension, 0);
    EXPECT_EQ(in.remaining(), 0U);
}

TEST(PacketTest, MapChunkZlibRoundTrip) {
    Packet51MapChunk mc;
    mc.xPosition = 0;
    mc.yPosition = 0;
    mc.zPosition = 0;
    mc.xSize = 16;
    mc.ySize = 128;
    mc.zSize = 16;
    mc.chunkData.assign(16 * 128 * 16 * 5 / 2, 1);

    DataOutput out;
    Packet::writeFramed(mc, out);

    DataInput in(out.buffer());
    auto decoded = Packet::readFramed(in);
    ASSERT_NE(decoded, nullptr);
    EXPECT_EQ(decoded->packetId(), 51);
    auto& r = dynamic_cast<Packet51MapChunk&>(*decoded);
    EXPECT_EQ(r.xSize, 16);
    EXPECT_EQ(r.ySize, 128);
    EXPECT_EQ(r.zSize, 16);
    EXPECT_EQ(r.chunkData, mc.chunkData);
    EXPECT_EQ(in.remaining(), 0U);
}

TEST(PacketTest, ChatSpawnMoveBlockChangeKick) {
    DataOutput out;

    Packet3Chat chat; chat.message = "Rise and shine";
    Packet::writeFramed(chat, out);

    Packet6SpawnPosition sp; sp.x = 12; sp.y = 70; sp.z = -4;
    Packet::writeFramed(sp, out);

    Packet13PlayerLookMove mv;
    mv.x = 1.5; mv.y = 64.0; mv.stance = 65.62; mv.z = -2.5;
    mv.yaw = 90.0f; mv.pitch = -10.0f; mv.onGround = true;
    Packet::writeFramed(mv, out);

    Packet53BlockChange bc;
    bc.x = 4; bc.y = 63; bc.z = 9; bc.type = 1; bc.metadata = 0;
    Packet::writeFramed(bc, out);

    Packet255KickDisconnect kick; kick.reason = "Goodbye";
    Packet::writeFramed(kick, out);

    DataInput in(out.buffer());
    EXPECT_EQ(dynamic_cast<Packet3Chat&>(*Packet::readFramed(in)).message, "Rise and shine");
    auto spR = Packet::readFramed(in);
    EXPECT_EQ(dynamic_cast<Packet6SpawnPosition&>(*spR).y, 70);
    auto mvR = Packet::readFramed(in);
    EXPECT_DOUBLE_EQ(dynamic_cast<Packet13PlayerLookMove&>(*mvR).stance, 65.62);
    auto bcR = Packet::readFramed(in);
    EXPECT_EQ(dynamic_cast<Packet53BlockChange&>(*bcR).type, 1);
    EXPECT_EQ(dynamic_cast<Packet255KickDisconnect&>(*Packet::readFramed(in)).reason, "Goodbye");
    EXPECT_EQ(in.remaining(), 0U);
}
