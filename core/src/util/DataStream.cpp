// File: DataStream.cpp
// Role: Big-endian binary serialization matching Java DataInputStream/DataOutputStream.
#include "b166/util/DataStream.hpp"

#include <cstring>
#include <stdexcept>

namespace b166 {

namespace {
// Decode next UTF-8 codepoint from [idx, s.size()); falls back to U+FFFD on invalid bytes.
u32 nextUtf8Codepoint(std::string_view s, std::size_t& idx) {
    u8 c0 = static_cast<u8>(s[idx++]);
    if (c0 < 0x80) return c0;
    if ((c0 & 0xE0) == 0xC0 && idx < s.size()) {
        u8 c1 = static_cast<u8>(s[idx++]);
        return ((c0 & 0x1FU) << 6) | (c1 & 0x3FU);
    }
    if ((c0 & 0xF0) == 0xE0 && idx + 1 < s.size()) {
        u8 c1 = static_cast<u8>(s[idx++]);
        u8 c2 = static_cast<u8>(s[idx++]);
        return ((c0 & 0x0FU) << 12) | ((c1 & 0x3FU) << 6) | (c2 & 0x3FU);
    }
    if ((c0 & 0xF8) == 0xF0 && idx + 2 < s.size()) {
        u8 c1 = static_cast<u8>(s[idx++]);
        u8 c2 = static_cast<u8>(s[idx++]);
        u8 c3 = static_cast<u8>(s[idx++]);
        return ((c0 & 0x07U) << 18) | ((c1 & 0x3FU) << 12) | ((c2 & 0x3FU) << 6) | (c3 & 0x3FU);
    }
    return 0xFFFD;
}

void appendUtf8(std::string& out, u32 cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}
} // namespace

// --- DataInput ---

u8 DataInput::readUnsignedByte() {
    if (pos_ >= size_) {
        throw std::runtime_error("DataInput EOF");
    }
    return data_[pos_++];
}

i8 DataInput::readByte() {
    return static_cast<i8>(readUnsignedByte());
}

bool DataInput::readBoolean() {
    return readUnsignedByte() != 0;
}

u16 DataInput::readUnsignedShort() {
    u16 b0 = readUnsignedByte();
    u16 b1 = readUnsignedByte();
    return static_cast<u16>((b0 << 8) | b1);
}

i16 DataInput::readShort() {
    return static_cast<i16>(readUnsignedShort());
}

i32 DataInput::readInt() {
    u32 b0 = readUnsignedByte();
    u32 b1 = readUnsignedByte();
    u32 b2 = readUnsignedByte();
    u32 b3 = readUnsignedByte();
    return static_cast<i32>((b0 << 24) | (b1 << 16) | (b2 << 8) | b3);
}

i64 DataInput::readLong() {
    u64 hi = static_cast<u32>(readInt());
    u64 lo = static_cast<u32>(readInt());
    return static_cast<i64>((hi << 32) | lo);
}

float DataInput::readFloat() {
    i32 bits = readInt();
    float out = 0.0f;
    std::memcpy(&out, &bits, sizeof(out));
    return out;
}

double DataInput::readDouble() {
    i64 bits = readLong();
    double out = 0.0;
    std::memcpy(&out, &bits, sizeof(out));
    return out;
}

void DataInput::readFully(u8* dst, std::size_t len) {
    if (remaining() < len) {
        throw std::runtime_error("DataInput readFully EOF");
    }
    std::memcpy(dst, data_ + pos_, len);
    pos_ += len;
}

std::string DataInput::readUTF() {
    u16 byteLen = readUnsignedShort();
    if (remaining() < byteLen) {
        throw std::runtime_error("DataInput readUTF EOF");
    }
    const u8* start = data_ + pos_;
    pos_ += byteLen;

    std::string out;
    out.reserve(byteLen);
    std::size_t i = 0;
    while (i < byteLen) {
        u8 c = start[i++];
        if (c < 0x80) {
            out.push_back(static_cast<char>(c));
        } else if ((c & 0xE0) == 0xC0) {
            if (i >= byteLen) throw std::runtime_error("Malformed Modified UTF-8");
            u8 c2 = start[i++];
            u32 cp = ((c & 0x1FU) << 6) | (c2 & 0x3FU);
            appendUtf8(out, cp);
        } else if ((c & 0xF0) == 0xE0) {
            if (i + 1 >= byteLen) throw std::runtime_error("Malformed Modified UTF-8");
            u8 c2 = start[i++];
            u8 c3 = start[i++];
            u32 cp = ((c & 0x0FU) << 12) | ((c2 & 0x3FU) << 6) | (c3 & 0x3FU);
            appendUtf8(out, cp);
        } else {
            throw std::runtime_error("Malformed Modified UTF-8");
        }
    }
    return out;
}

std::string DataInput::readPacketString(i32 maxLen) {
    i16 len = readShort();
    if (len > maxLen) {
        throw std::runtime_error("Packet string exceeds max length");
    }
    if (len < 0) {
        throw std::runtime_error("Packet string negative length");
    }
    std::string out;
    out.reserve(static_cast<std::size_t>(len));
    for (i32 i = 0; i < len; ++i) {
        u16 ch = readUnsignedShort();
        appendUtf8(out, ch);
    }
    return out;
}

// --- DataOutput ---

void DataOutput::writeUnsignedByte(u8 v) {
    buf_.push_back(v);
}

void DataOutput::writeByte(i8 v) {
    buf_.push_back(static_cast<u8>(v));
}

void DataOutput::writeBoolean(bool v) {
    buf_.push_back(v ? 1 : 0);
}

void DataOutput::writeShort(i16 v) {
    u16 u = static_cast<u16>(v);
    buf_.push_back(static_cast<u8>((u >> 8) & 0xFF));
    buf_.push_back(static_cast<u8>(u & 0xFF));
}

void DataOutput::writeInt(i32 v) {
    u32 u = static_cast<u32>(v);
    buf_.push_back(static_cast<u8>((u >> 24) & 0xFF));
    buf_.push_back(static_cast<u8>((u >> 16) & 0xFF));
    buf_.push_back(static_cast<u8>((u >> 8) & 0xFF));
    buf_.push_back(static_cast<u8>(u & 0xFF));
}

void DataOutput::writeLong(i64 v) {
    u64 u = static_cast<u64>(v);
    for (int shift = 56; shift >= 0; shift -= 8) {
        buf_.push_back(static_cast<u8>((u >> shift) & 0xFF));
    }
}

void DataOutput::writeFloat(float v) {
    i32 bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    writeInt(bits);
}

void DataOutput::writeDouble(double v) {
    i64 bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    writeLong(bits);
}

void DataOutput::writeBytes(const u8* src, std::size_t len) {
    buf_.insert(buf_.end(), src, src + len);
}

void DataOutput::writeUTF(std::string_view s) {
    std::vector<u8> encoded;
    encoded.reserve(s.size());

    std::size_t idx = 0;
    while (idx < s.size()) {
        u32 cp = nextUtf8Codepoint(s, idx);
        auto writeUnit = [&](u16 c) {
            if (c >= 0x0001 && c <= 0x007F) {
                encoded.push_back(static_cast<u8>(c));
            } else if (c <= 0x07FF) {
                encoded.push_back(static_cast<u8>(0xC0 | ((c >> 6) & 0x1F)));
                encoded.push_back(static_cast<u8>(0x80 | (c & 0x3F)));
            } else {
                encoded.push_back(static_cast<u8>(0xE0 | ((c >> 12) & 0x0F)));
                encoded.push_back(static_cast<u8>(0x80 | ((c >> 6) & 0x3F)));
                encoded.push_back(static_cast<u8>(0x80 | (c & 0x3F)));
            }
        };

        if (cp <= 0xFFFF) {
            writeUnit(static_cast<u16>(cp));
        } else {
            // Surrogate pair encoded in Modified UTF-8.
            u32 adj = cp - 0x10000;
            writeUnit(static_cast<u16>(0xD800 | (adj >> 10)));
            writeUnit(static_cast<u16>(0xDC00 | (adj & 0x3FF)));
        }
    }

    if (encoded.size() > 65535) {
        throw std::runtime_error("DataOutput writeUTF exceeds 65535 bytes");
    }
    writeShort(static_cast<i16>(encoded.size()));
    writeBytes(encoded.data(), encoded.size());
}

void DataOutput::writePacketString(std::string_view s) {
    std::vector<u16> units;
    units.reserve(s.size());
    std::size_t idx = 0;
    while (idx < s.size()) {
        u32 cp = nextUtf8Codepoint(s, idx);
        if (cp <= 0xFFFF) {
            units.push_back(static_cast<u16>(cp));
        } else {
            u32 adj = cp - 0x10000;
            units.push_back(static_cast<u16>(0xD800 | (adj >> 10)));
            units.push_back(static_cast<u16>(0xDC00 | (adj & 0x3FF)));
        }
    }
    if (units.size() > 32767) {
        throw std::runtime_error("Packet string exceeds 32767 UTF-16 code units");
    }
    writeShort(static_cast<i16>(units.size()));
    for (u16 u : units) {
        writeShort(static_cast<i16>(u));
    }
}

} // namespace b166
