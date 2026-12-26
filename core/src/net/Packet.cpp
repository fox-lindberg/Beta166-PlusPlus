// File: Packet.cpp
// Role: Wire-exact Beta 1.6.6 Protocol v13 packet serialization/deserialization.
#include "b166/net/Packet.hpp"
#include "b166/util/Compression.hpp"

#include <stdexcept>

namespace b166::net {

std::unique_ptr<Packet> Packet::createById(u8 id) {
    switch (id) {
        case 0:   return std::make_unique<Packet0KeepAlive>();
        case 1:   return std::make_unique<Packet1Login>();
        case 2:   return std::make_unique<Packet2Handshake>();
        case 3:   return std::make_unique<Packet3Chat>();
        case 4:   return std::make_unique<Packet4UpdateTime>();
        case 6:   return std::make_unique<Packet6SpawnPosition>();
        case 10:  return std::make_unique<Packet10Flying>();
        case 13:  return std::make_unique<Packet13PlayerLookMove>();
        case 50:  return std::make_unique<Packet50PreChunk>();
        case 51:  return std::make_unique<Packet51MapChunk>();
        case 53:  return std::make_unique<Packet53BlockChange>();
        case 255: return std::make_unique<Packet255KickDisconnect>();
        default:  return nullptr;
    }
}

void Packet::writeFramed(const Packet& p, DataOutput& out) {
    out.writeUnsignedByte(p.packetId());
    p.write(out);
}

std::unique_ptr<Packet> Packet::readFramed(DataInput& in) {
    u8 id = in.readUnsignedByte();
    auto p = createById(id);
    if (!p) {
        throw std::runtime_error("Unsupported or unknown packet ID: " + std::to_string(id));
    }
    p->read(in);
    return p;
}

void Packet1Login::read(DataInput& in) {
    protocolVersion = in.readInt();
    username = in.readPacketString(16);
    mapSeed = in.readLong();
    dimension = in.readByte();
}

void Packet1Login::write(DataOutput& out) const {
    out.writeInt(protocolVersion);
    out.writePacketString(username);
    out.writeLong(mapSeed);
    out.writeByte(dimension);
}

void Packet2Handshake::read(DataInput& in) {
    username = in.readPacketString(32);
}

void Packet2Handshake::write(DataOutput& out) const {
    out.writePacketString(username);
}

void Packet3Chat::read(DataInput& in) {
    message = in.readPacketString(119);
}

void Packet3Chat::write(DataOutput& out) const {
    out.writePacketString(message);
}

void Packet4UpdateTime::read(DataInput& in) {
    time = in.readLong();
}

void Packet4UpdateTime::write(DataOutput& out) const {
    out.writeLong(time);
}

void Packet6SpawnPosition::read(DataInput& in) {
    x = in.readInt();
    y = in.readInt();
    z = in.readInt();
}

void Packet6SpawnPosition::write(DataOutput& out) const {
    out.writeInt(x);
    out.writeInt(y);
    out.writeInt(z);
}

void Packet10Flying::read(DataInput& in) {
    onGround = in.readBoolean();
}

void Packet10Flying::write(DataOutput& out) const {
    out.writeBoolean(onGround);
}

void Packet13PlayerLookMove::read(DataInput& in) {
    x = in.readDouble();
    y = in.readDouble();
    stance = in.readDouble();
    z = in.readDouble();
    yaw = in.readFloat();
    pitch = in.readFloat();
    onGround = in.readBoolean();
}

void Packet13PlayerLookMove::write(DataOutput& out) const {
    out.writeDouble(x);
    out.writeDouble(y);
    out.writeDouble(stance);
    out.writeDouble(z);
    out.writeFloat(yaw);
    out.writeFloat(pitch);
    out.writeBoolean(onGround);
}

void Packet50PreChunk::read(DataInput& in) {
    x = in.readInt();
    z = in.readInt();
    mode = in.readBoolean();
}

void Packet50PreChunk::write(DataOutput& out) const {
    out.writeInt(x);
    out.writeInt(z);
    out.writeBoolean(mode);
}

void Packet51MapChunk::read(DataInput& in) {
    xPosition = in.readInt();
    yPosition = in.readShort();
    zPosition = in.readInt();
    xSize = in.readUnsignedByte() + 1;
    ySize = in.readUnsignedByte() + 1;
    zSize = in.readUnsignedByte() + 1;
    i32 compSize = in.readInt();
    if (compSize < 0) {
        throw std::runtime_error("Negative Packet51MapChunk size");
    }
    std::vector<u8> compressed(static_cast<std::size_t>(compSize));
    if (compSize > 0) {
        in.readFully(compressed.data(), compressed.size());
    }
    chunkData = Compression::zlibDecompress(compressed);
}

void Packet51MapChunk::write(DataOutput& out) const {
    std::vector<u8> compressed = Compression::zlibCompress(chunkData);
    out.writeInt(xPosition);
    out.writeShort(yPosition);
    out.writeInt(zPosition);
    out.writeUnsignedByte(static_cast<u8>(xSize - 1));
    out.writeUnsignedByte(static_cast<u8>(ySize - 1));
    out.writeUnsignedByte(static_cast<u8>(zSize - 1));
    out.writeInt(static_cast<i32>(compressed.size()));
    if (!compressed.empty()) {
        out.writeBytes(compressed.data(), compressed.size());
    }
}

void Packet53BlockChange::read(DataInput& in) {
    x = in.readInt();
    y = in.readByte();
    z = in.readInt();
    type = in.readByte();
    metadata = in.readByte();
}

void Packet53BlockChange::write(DataOutput& out) const {
    out.writeInt(x);
    out.writeByte(y);
    out.writeInt(z);
    out.writeByte(type);
    out.writeByte(metadata);
}

void Packet255KickDisconnect::read(DataInput& in) {
    reason = in.readPacketString(100);
}

void Packet255KickDisconnect::write(DataOutput& out) const {
    out.writePacketString(reason);
}

} // namespace b166::net
