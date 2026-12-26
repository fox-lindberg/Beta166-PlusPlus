// File: Packet.hpp
// Role: Beta 1.6.6 Protocol v13 packet base and wire-exact packet definitions.
#pragma once

#include "b166/util/DataStream.hpp"
#include "b166/util/Types.hpp"

#include <memory>
#include <string>
#include <vector>

namespace b166::net {

class Packet {
public:
    virtual ~Packet() = default;
    virtual u8 packetId() const noexcept = 0;
    virtual void read(DataInput& in) = 0;
    virtual void write(DataOutput& out) const = 0;

    static std::unique_ptr<Packet> createById(u8 id);
    static void writeFramed(const Packet& p, DataOutput& out);
    static std::unique_ptr<Packet> readFramed(DataInput& in);
};

struct Packet0KeepAlive final : Packet {
    u8 packetId() const noexcept override { return 0; }
    void read(DataInput&) override {}
    void write(DataOutput&) const override {}
};

struct Packet1Login final : Packet {
    i32 protocolVersion = kProtocolVersion;
    std::string username;
    i64 mapSeed = 0;
    i8 dimension = 0;

    u8 packetId() const noexcept override { return 1; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet2Handshake final : Packet {
    std::string username;

    u8 packetId() const noexcept override { return 2; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet3Chat final : Packet {
    std::string message;

    u8 packetId() const noexcept override { return 3; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet4UpdateTime final : Packet {
    i64 time = 0;

    u8 packetId() const noexcept override { return 4; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet6SpawnPosition final : Packet {
    i32 x = 0, y = 0, z = 0;

    u8 packetId() const noexcept override { return 6; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet10Flying final : Packet {
    bool onGround = false;

    u8 packetId() const noexcept override { return 10; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet13PlayerLookMove final : Packet {
    double x = 0.0, y = 0.0, stance = 0.0, z = 0.0;
    float yaw = 0.0f, pitch = 0.0f;
    bool onGround = false;

    u8 packetId() const noexcept override { return 13; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet50PreChunk final : Packet {
    i32 x = 0, z = 0;
    bool mode = false; // true = init/load, false = unload

    u8 packetId() const noexcept override { return 50; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet51MapChunk final : Packet {
    i32 xPosition = 0;
    i16 yPosition = 0;
    i32 zPosition = 0;
    i32 xSize = 16;
    i32 ySize = 128;
    i32 zSize = 16;
    std::vector<u8> chunkData; // Uncompressed bytes (size = x*y*z*5/2)

    u8 packetId() const noexcept override { return 51; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet53BlockChange final : Packet {
    i32 x = 0;
    i8 y = 0;
    i32 z = 0;
    i8 type = 0;
    i8 metadata = 0;

    u8 packetId() const noexcept override { return 53; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

struct Packet255KickDisconnect final : Packet {
    std::string reason;

    u8 packetId() const noexcept override { return 255; }
    void read(DataInput& in) override;
    void write(DataOutput& out) const override;
};

} // namespace b166::net
