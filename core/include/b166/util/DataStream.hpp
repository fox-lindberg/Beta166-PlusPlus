// File: DataStream.hpp
// Role: Big-endian DataInput/DataOutput matching Java DataInputStream, DataOutputStream,
//       Modified UTF-8 (NBT), and Beta 1.6.6 UTF-16BE packet strings.
#pragma once

#include "b166/util/Types.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace b166 {

class DataInput {
public:
    DataInput(const u8* data, std::size_t size) noexcept : data_(data), size_(size) {}
    explicit DataInput(const std::vector<u8>& buf) noexcept : data_(buf.data()), size_(buf.size()) {}

    std::size_t pos() const noexcept { return pos_; }
    std::size_t size() const noexcept { return size_; }
    std::size_t remaining() const noexcept { return size_ - pos_; }

    u8 readUnsignedByte();
    i8 readByte();
    bool readBoolean();
    u16 readUnsignedShort();
    i16 readShort();
    i32 readInt();
    i64 readLong();
    float readFloat();
    double readDouble();
    void readFully(u8* dst, std::size_t len);

    // Java DataInputStream.readUTF() (Modified UTF-8, u16 byte length prefix).
    std::string readUTF();

    // Beta 1.6.6 Packet.readString() (UTF-16BE, i16 code-unit length prefix).
    std::string readPacketString(i32 maxLen);

private:
    const u8* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t pos_ = 0;
};

class DataOutput {
public:
    DataOutput() = default;

    void writeByte(i8 v);
    void writeUnsignedByte(u8 v);
    void writeBoolean(bool v);
    void writeShort(i16 v);
    void writeInt(i32 v);
    void writeLong(i64 v);
    void writeFloat(float v);
    void writeDouble(double v);
    void writeBytes(const u8* src, std::size_t len);

    // Java DataOutputStream.writeUTF() (Modified UTF-8, u16 byte length prefix).
    void writeUTF(std::string_view s);

    // Beta 1.6.6 Packet.writeString() (UTF-16BE, i16 code-unit length prefix).
    void writePacketString(std::string_view s);

    const std::vector<u8>& buffer() const noexcept { return buf_; }
    std::vector<u8> takeBuffer() noexcept { return std::move(buf_); }
    void clear() noexcept { buf_.clear(); }

private:
    std::vector<u8> buf_;
};

} // namespace b166
