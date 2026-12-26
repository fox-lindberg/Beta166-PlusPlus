// File: NBT.cpp
// Role: Binary serialization and deep-copy semantics for Beta 1.6.6 NBT tags (0..10).
#include "b166/nbt/NBT.hpp"
#include "b166/util/Compression.hpp"

#include <fstream>
#include <stdexcept>

namespace b166::nbt {

// --- NBTBase ---

std::unique_ptr<NBTBase> NBTBase::readTag(DataInput& in) {
    TagType type = static_cast<TagType>(in.readByte());
    if (type == TagType::End) {
        return std::make_unique<NBTTagEnd>();
    }
    auto tag = createTagOfType(type);
    if (!tag) {
        throw std::runtime_error("Unknown NBT tag type");
    }
    tag->key_ = in.readUTF();
    tag->readTagContents(in);
    return tag;
}

void NBTBase::writeTag(const NBTBase& tag, DataOutput& out) {
    TagType type = tag.getType();
    out.writeByte(static_cast<i8>(type));
    if (type != TagType::End) {
        out.writeUTF(tag.getKey());
        tag.writeTagContents(out);
    }
}

std::unique_ptr<NBTBase> NBTBase::createTagOfType(TagType type) {
    switch (type) {
        case TagType::End:       return std::make_unique<NBTTagEnd>();
        case TagType::Byte:      return std::make_unique<NBTTagByte>();
        case TagType::Short:     return std::make_unique<NBTTagShort>();
        case TagType::Int:       return std::make_unique<NBTTagInt>();
        case TagType::Long:      return std::make_unique<NBTTagLong>();
        case TagType::Float:     return std::make_unique<NBTTagFloat>();
        case TagType::Double:    return std::make_unique<NBTTagDouble>();
        case TagType::ByteArray: return std::make_unique<NBTTagByteArray>();
        case TagType::String:    return std::make_unique<NBTTagString>();
        case TagType::List:      return std::make_unique<NBTTagList>();
        case TagType::Compound:  return std::make_unique<NBTTagCompound>();
    }
    return nullptr;
}

const char* NBTBase::getTagName(TagType type) noexcept {
    switch (type) {
        case TagType::End:       return "TAG_End";
        case TagType::Byte:      return "TAG_Byte";
        case TagType::Short:     return "TAG_Short";
        case TagType::Int:       return "TAG_Int";
        case TagType::Long:      return "TAG_Long";
        case TagType::Float:     return "TAG_Float";
        case TagType::Double:    return "TAG_Double";
        case TagType::ByteArray: return "TAG_Byte_Array";
        case TagType::String:    return "TAG_String";
        case TagType::List:      return "TAG_List";
        case TagType::Compound:  return "TAG_Compound";
    }
    return "UNKNOWN";
}

// --- NBTTagByteArray ---

void NBTTagByteArray::writeTagContents(DataOutput& out) const {
    out.writeInt(static_cast<i32>(byteArray.size()));
    if (!byteArray.empty()) {
        out.writeBytes(byteArray.data(), byteArray.size());
    }
}

void NBTTagByteArray::readTagContents(DataInput& in) {
    i32 len = in.readInt();
    if (len < 0) {
        throw std::runtime_error("Negative NBTTagByteArray length");
    }
    byteArray.resize(static_cast<std::size_t>(len));
    if (len > 0) {
        in.readFully(byteArray.data(), static_cast<std::size_t>(len));
    }
}

// --- NBTTagList ---

NBTTagList::NBTTagList(const NBTTagList& other)
    : NBTBase(other), tagType_(other.tagType_) {
    tagList_.reserve(other.tagList_.size());
    for (const auto& t : other.tagList_) {
        tagList_.push_back(t->clone());
    }
}

NBTTagList& NBTTagList::operator=(const NBTTagList& other) {
    if (this == &other) return *this;
    setKey(other.getKey());
    tagType_ = other.tagType_;
    tagList_.clear();
    tagList_.reserve(other.tagList_.size());
    for (const auto& t : other.tagList_) {
        tagList_.push_back(t->clone());
    }
    return *this;
}

void NBTTagList::writeTagContents(DataOutput& out) const {
    // Matches Beta 1.6.6: empty lists serialize element type TAG_Byte (1).
    tagType_ = tagList_.empty() ? TagType::Byte : tagList_[0]->getType();
    out.writeByte(static_cast<i8>(tagType_));
    out.writeInt(static_cast<i32>(tagList_.size()));
    for (const auto& t : tagList_) {
        t->writeTagContents(out);
    }
}

void NBTTagList::readTagContents(DataInput& in) {
    tagType_ = static_cast<TagType>(in.readByte());
    i32 count = in.readInt();
    if (count < 0) {
        throw std::runtime_error("Negative NBTTagList count");
    }
    tagList_.clear();
    tagList_.reserve(static_cast<std::size_t>(count));
    for (i32 i = 0; i < count; ++i) {
        auto elem = NBTBase::createTagOfType(tagType_);
        if (!elem) {
            throw std::runtime_error("Unknown NBTTagList element type");
        }
        elem->readTagContents(in);
        tagList_.push_back(std::move(elem));
    }
}

void NBTTagList::setTag(std::unique_ptr<NBTBase> tag) {
    tagType_ = tag->getType();
    tagList_.push_back(std::move(tag));
}

// --- NBTTagCompound ---

NBTTagCompound::NBTTagCompound(const NBTTagCompound& other) : NBTBase(other) {
    for (const auto& [k, v] : other.tagMap_) {
        tagMap_.emplace(k, v->clone());
    }
}

NBTTagCompound& NBTTagCompound::operator=(const NBTTagCompound& other) {
    if (this == &other) return *this;
    setKey(other.getKey());
    tagMap_.clear();
    for (const auto& [k, v] : other.tagMap_) {
        tagMap_.emplace(k, v->clone());
    }
    return *this;
}

void NBTTagCompound::writeTagContents(DataOutput& out) const {
    for (const auto& [k, v] : tagMap_) {
        (void)k;
        NBTBase::writeTag(*v, out);
    }
    out.writeByte(static_cast<i8>(TagType::End));
}

void NBTTagCompound::readTagContents(DataInput& in) {
    tagMap_.clear();
    while (true) {
        auto tag = NBTBase::readTag(in);
        if (tag->getType() == TagType::End) {
            return;
        }
        std::string key = tag->getKey();
        tagMap_[std::move(key)] = std::move(tag);
    }
}

void NBTTagCompound::setTag(const std::string& key, std::unique_ptr<NBTBase> tag) {
    tag->setKey(key);
    tagMap_[key] = std::move(tag);
}

void NBTTagCompound::setByte(const std::string& key, i8 v) {
    setTag(key, std::make_unique<NBTTagByte>(v));
}

void NBTTagCompound::setShort(const std::string& key, i16 v) {
    setTag(key, std::make_unique<NBTTagShort>(v));
}

void NBTTagCompound::setInteger(const std::string& key, i32 v) {
    setTag(key, std::make_unique<NBTTagInt>(v));
}

void NBTTagCompound::setLong(const std::string& key, i64 v) {
    setTag(key, std::make_unique<NBTTagLong>(v));
}

void NBTTagCompound::setFloat(const std::string& key, float v) {
    setTag(key, std::make_unique<NBTTagFloat>(v));
}

void NBTTagCompound::setDouble(const std::string& key, double v) {
    setTag(key, std::make_unique<NBTTagDouble>(v));
}

void NBTTagCompound::setString(const std::string& key, std::string v) {
    setTag(key, std::make_unique<NBTTagString>(std::move(v)));
}

void NBTTagCompound::setByteArray(const std::string& key, std::vector<u8> v) {
    setTag(key, std::make_unique<NBTTagByteArray>(std::move(v)));
}

void NBTTagCompound::setCompoundTag(const std::string& key, const NBTTagCompound& v) {
    auto copy = std::make_unique<NBTTagCompound>(v);
    setTag(key, std::move(copy));
}

void NBTTagCompound::setTagList(const std::string& key, const NBTTagList& v) {
    auto copy = std::make_unique<NBTTagList>(v);
    setTag(key, std::move(copy));
}

void NBTTagCompound::setBoolean(const std::string& key, bool v) {
    setByte(key, v ? 1 : 0);
}

bool NBTTagCompound::hasKey(const std::string& key) const noexcept {
    return tagMap_.find(key) != tagMap_.end();
}

const NBTBase* NBTTagCompound::getTag(const std::string& key) const noexcept {
    auto it = tagMap_.find(key);
    return it == tagMap_.end() ? nullptr : it->second.get();
}

i8 NBTTagCompound::getByte(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagByte*>(getTag(key));
    return t ? t->byteValue : 0;
}

i16 NBTTagCompound::getShort(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagShort*>(getTag(key));
    return t ? t->shortValue : 0;
}

i32 NBTTagCompound::getInteger(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagInt*>(getTag(key));
    return t ? t->intValue : 0;
}

i64 NBTTagCompound::getLong(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagLong*>(getTag(key));
    return t ? t->longValue : 0;
}

float NBTTagCompound::getFloat(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagFloat*>(getTag(key));
    return t ? t->floatValue : 0.0f;
}

double NBTTagCompound::getDouble(const std::string& key) const noexcept {
    auto* t = dynamic_cast<const NBTTagDouble*>(getTag(key));
    return t ? t->doubleValue : 0.0;
}

std::string NBTTagCompound::getString(const std::string& key) const {
    auto* t = dynamic_cast<const NBTTagString*>(getTag(key));
    return t ? t->stringValue : std::string{};
}

std::vector<u8> NBTTagCompound::getByteArray(const std::string& key) const {
    auto* t = dynamic_cast<const NBTTagByteArray*>(getTag(key));
    return t ? t->byteArray : std::vector<u8>{};
}

NBTTagCompound NBTTagCompound::getCompoundTag(const std::string& key) const {
    auto* t = dynamic_cast<const NBTTagCompound*>(getTag(key));
    return t ? *t : NBTTagCompound{};
}

NBTTagList NBTTagCompound::getTagList(const std::string& key) const {
    auto* t = dynamic_cast<const NBTTagList*>(getTag(key));
    return t ? *t : NBTTagList{};
}

bool NBTTagCompound::getBoolean(const std::string& key) const noexcept {
    return getByte(key) != 0;
}

// --- CompressedStreamTools ---

namespace CompressedStreamTools {

NBTTagCompound read(DataInput& in) {
    auto root = NBTBase::readTag(in);
    auto* compound = dynamic_cast<NBTTagCompound*>(root.get());
    if (!compound) {
        throw std::runtime_error("Root NBT tag must be a compound tag");
    }
    return std::move(*compound);
}

void write(const NBTTagCompound& tag, DataOutput& out) {
    NBTBase::writeTag(tag, out);
}

NBTTagCompound readGzipped(const std::vector<u8>& data) {
    auto raw = Compression::gzipDecompress(data);
    DataInput in(raw);
    return read(in);
}

std::vector<u8> writeGzipped(const NBTTagCompound& tag) {
    DataOutput out;
    write(tag, out);
    return Compression::gzipCompress(out.buffer());
}

NBTTagCompound readGzippedFile(std::string_view path) {
    std::ifstream ifs(std::string(path), std::ios::binary | std::ios::ate);
    if (!ifs) {
        throw std::runtime_error("Failed to open NBT file for reading");
    }
    auto endPos = ifs.tellg();
    std::vector<u8> bytes(static_cast<std::size_t>(endPos));
    ifs.seekg(0, std::ios::beg);
    if (!bytes.empty()) {
        ifs.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    return readGzipped(bytes);
}

void writeGzippedFile(const NBTTagCompound& tag, std::string_view path) {
    auto gz = writeGzipped(tag);
    std::ofstream ofs(std::string(path), std::ios::binary | std::ios::trunc);
    if (!ofs) {
        throw std::runtime_error("Failed to open NBT file for writing");
    }
    if (!gz.empty()) {
        ofs.write(reinterpret_cast<const char*>(gz.data()), static_cast<std::streamsize>(gz.size()));
    }
}

} // namespace CompressedStreamTools

} // namespace b166::nbt
