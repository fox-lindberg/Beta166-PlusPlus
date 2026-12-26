// File: NBT.hpp
// Role: Beta 1.6.6 NBT tag hierarchy (IDs 0..10) and CompressedStreamTools I/O.
#pragma once

#include "b166/util/DataStream.hpp"
#include "b166/util/Types.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace b166::nbt {

enum class TagType : i8 {
    End       = 0,
    Byte      = 1,
    Short     = 2,
    Int       = 3,
    Long      = 4,
    Float     = 5,
    Double    = 6,
    ByteArray = 7,
    String    = 8,
    List      = 9,
    Compound  = 10,
};

class NBTBase {
public:
    virtual ~NBTBase() = default;

    virtual void writeTagContents(DataOutput& out) const = 0;
    virtual void readTagContents(DataInput& in) = 0;
    virtual TagType getType() const noexcept = 0;
    virtual std::unique_ptr<NBTBase> clone() const = 0;

    const std::string& getKey() const noexcept { return key_; }
    NBTBase& setKey(std::string key) {
        key_ = std::move(key);
        return *this;
    }

    static std::unique_ptr<NBTBase> readTag(DataInput& in);
    static void writeTag(const NBTBase& tag, DataOutput& out);
    static std::unique_ptr<NBTBase> createTagOfType(TagType type);
    static const char* getTagName(TagType type) noexcept;

private:
    std::string key_;
};

class NBTTagEnd final : public NBTBase {
public:
    void writeTagContents(DataOutput&) const override {}
    void readTagContents(DataInput&) override {}
    TagType getType() const noexcept override { return TagType::End; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagEnd>(*this); }
};

class NBTTagByte final : public NBTBase {
public:
    NBTTagByte() = default;
    explicit NBTTagByte(i8 v) noexcept : byteValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeByte(byteValue); }
    void readTagContents(DataInput& in) override { byteValue = in.readByte(); }
    TagType getType() const noexcept override { return TagType::Byte; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagByte>(*this); }
    i8 byteValue = 0;
};

class NBTTagShort final : public NBTBase {
public:
    NBTTagShort() = default;
    explicit NBTTagShort(i16 v) noexcept : shortValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeShort(shortValue); }
    void readTagContents(DataInput& in) override { shortValue = in.readShort(); }
    TagType getType() const noexcept override { return TagType::Short; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagShort>(*this); }
    i16 shortValue = 0;
};

class NBTTagInt final : public NBTBase {
public:
    NBTTagInt() = default;
    explicit NBTTagInt(i32 v) noexcept : intValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeInt(intValue); }
    void readTagContents(DataInput& in) override { intValue = in.readInt(); }
    TagType getType() const noexcept override { return TagType::Int; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagInt>(*this); }
    i32 intValue = 0;
};

class NBTTagLong final : public NBTBase {
public:
    NBTTagLong() = default;
    explicit NBTTagLong(i64 v) noexcept : longValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeLong(longValue); }
    void readTagContents(DataInput& in) override { longValue = in.readLong(); }
    TagType getType() const noexcept override { return TagType::Long; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagLong>(*this); }
    i64 longValue = 0;
};

class NBTTagFloat final : public NBTBase {
public:
    NBTTagFloat() = default;
    explicit NBTTagFloat(float v) noexcept : floatValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeFloat(floatValue); }
    void readTagContents(DataInput& in) override { floatValue = in.readFloat(); }
    TagType getType() const noexcept override { return TagType::Float; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagFloat>(*this); }
    float floatValue = 0.0f;
};

class NBTTagDouble final : public NBTBase {
public:
    NBTTagDouble() = default;
    explicit NBTTagDouble(double v) noexcept : doubleValue(v) {}
    void writeTagContents(DataOutput& out) const override { out.writeDouble(doubleValue); }
    void readTagContents(DataInput& in) override { doubleValue = in.readDouble(); }
    TagType getType() const noexcept override { return TagType::Double; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagDouble>(*this); }
    double doubleValue = 0.0;
};

class NBTTagByteArray final : public NBTBase {
public:
    NBTTagByteArray() = default;
    explicit NBTTagByteArray(std::vector<u8> v) : byteArray(std::move(v)) {}
    void writeTagContents(DataOutput& out) const override;
    void readTagContents(DataInput& in) override;
    TagType getType() const noexcept override { return TagType::ByteArray; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagByteArray>(*this); }
    std::vector<u8> byteArray;
};

class NBTTagString final : public NBTBase {
public:
    NBTTagString() = default;
    explicit NBTTagString(std::string v) : stringValue(std::move(v)) {}
    void writeTagContents(DataOutput& out) const override { out.writeUTF(stringValue); }
    void readTagContents(DataInput& in) override { stringValue = in.readUTF(); }
    TagType getType() const noexcept override { return TagType::String; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagString>(*this); }
    std::string stringValue;
};

class NBTTagList final : public NBTBase {
public:
    NBTTagList() = default;
    NBTTagList(const NBTTagList& other);
    NBTTagList& operator=(const NBTTagList& other);
    NBTTagList(NBTTagList&&) noexcept = default;
    NBTTagList& operator=(NBTTagList&&) noexcept = default;

    void writeTagContents(DataOutput& out) const override;
    void readTagContents(DataInput& in) override;
    TagType getType() const noexcept override { return TagType::List; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagList>(*this); }

    void setTag(std::unique_ptr<NBTBase> tag);
    NBTBase* tagAt(std::size_t index) noexcept { return tagList_.at(index).get(); }
    const NBTBase* tagAt(std::size_t index) const noexcept { return tagList_.at(index).get(); }
    std::size_t tagCount() const noexcept { return tagList_.size(); }
    TagType elementType() const noexcept { return tagType_; }

private:
    std::vector<std::unique_ptr<NBTBase>> tagList_;
    // Beta 1.6.6 writes TAG_Byte (1) for empty lists.
    mutable TagType tagType_ = TagType::Byte;
};

class NBTTagCompound final : public NBTBase {
public:
    NBTTagCompound() = default;
    NBTTagCompound(const NBTTagCompound& other);
    NBTTagCompound& operator=(const NBTTagCompound& other);
    NBTTagCompound(NBTTagCompound&&) noexcept = default;
    NBTTagCompound& operator=(NBTTagCompound&&) noexcept = default;

    void writeTagContents(DataOutput& out) const override;
    void readTagContents(DataInput& in) override;
    TagType getType() const noexcept override { return TagType::Compound; }
    std::unique_ptr<NBTBase> clone() const override { return std::make_unique<NBTTagCompound>(*this); }

    void setTag(const std::string& key, std::unique_ptr<NBTBase> tag);
    void setByte(const std::string& key, i8 v);
    void setShort(const std::string& key, i16 v);
    void setInteger(const std::string& key, i32 v);
    void setLong(const std::string& key, i64 v);
    void setFloat(const std::string& key, float v);
    void setDouble(const std::string& key, double v);
    void setString(const std::string& key, std::string v);
    void setByteArray(const std::string& key, std::vector<u8> v);
    void setCompoundTag(const std::string& key, const NBTTagCompound& v);
    void setTagList(const std::string& key, const NBTTagList& v);
    void setBoolean(const std::string& key, bool v);

    bool hasKey(const std::string& key) const noexcept;
    const NBTBase* getTag(const std::string& key) const noexcept;

    i8 getByte(const std::string& key) const noexcept;
    i16 getShort(const std::string& key) const noexcept;
    i32 getInteger(const std::string& key) const noexcept;
    i64 getLong(const std::string& key) const noexcept;
    float getFloat(const std::string& key) const noexcept;
    double getDouble(const std::string& key) const noexcept;
    std::string getString(const std::string& key) const;
    std::vector<u8> getByteArray(const std::string& key) const;
    NBTTagCompound getCompoundTag(const std::string& key) const;
    NBTTagList getTagList(const std::string& key) const;
    bool getBoolean(const std::string& key) const noexcept;

    std::size_t size() const noexcept { return tagMap_.size(); }

private:
    std::unordered_map<std::string, std::unique_ptr<NBTBase>> tagMap_;
};

namespace CompressedStreamTools {

NBTTagCompound read(DataInput& in);
void write(const NBTTagCompound& tag, DataOutput& out);

NBTTagCompound readGzipped(const std::vector<u8>& data);
std::vector<u8> writeGzipped(const NBTTagCompound& tag);

NBTTagCompound readGzippedFile(std::string_view path);
void writeGzippedFile(const NBTTagCompound& tag, std::string_view path);

} // namespace CompressedStreamTools

} // namespace b166::nbt
