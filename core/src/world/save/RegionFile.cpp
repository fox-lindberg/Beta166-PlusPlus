// File: RegionFile.cpp
// Role: Implementation of Beta 1.6.6 RegionFile (.mcr) sector allocator and stream I/O.
#include "b166/world/save/RegionFile.hpp"
#include "b166/util/Compression.hpp"
#include "b166/util/DataStream.hpp"

#include <chrono>
#include <stdexcept>

namespace b166::save {

namespace {
void writeBigEndianInt(std::fstream& fs, i32 v) {
    u32 u = static_cast<u32>(v);
    char b[4] = {
        static_cast<char>((u >> 24) & 0xFF),
        static_cast<char>((u >> 16) & 0xFF),
        static_cast<char>((u >> 8) & 0xFF),
        static_cast<char>(u & 0xFF),
    };
    fs.write(b, 4);
}

i32 readBigEndianInt(std::fstream& fs) {
    char b[4]{};
    fs.read(b, 4);
    u32 b0 = static_cast<u8>(b[0]);
    u32 b1 = static_cast<u8>(b[1]);
    u32 b2 = static_cast<u8>(b[2]);
    u32 b3 = static_cast<u8>(b[3]);
    return static_cast<i32>((b0 << 24) | (b1 << 16) | (b2 << 8) | b3);
}

i32 currentEpochSeconds() noexcept {
    auto now = std::chrono::system_clock::now().time_since_epoch();
    return static_cast<i32>(std::chrono::duration_cast<std::chrono::seconds>(now).count());
}
} // namespace

RegionFile::RegionFile(const std::filesystem::path& path) : path_(path) {
    if (!path_.parent_path().empty()) {
        std::filesystem::create_directories(path_.parent_path());
    }

    if (!std::filesystem::exists(path_)) {
        std::ofstream touch(path_, std::ios::binary | std::ios::trunc);
    }

    file_.open(path_, std::ios::in | std::ios::out | std::ios::binary);
    if (!file_.is_open()) {
        throw std::runtime_error("Failed to open region file: " + path_.string());
    }

    file_.seekg(0, std::ios::end);
    std::streamoff fileLen = file_.tellg();

    // Initialize 8 KiB header (1024 offsets + 1024 timestamps) on new/truncated files.
    if (fileLen < kSectorBytes) {
        file_.seekp(0, std::ios::beg);
        for (i32 i = 0; i < 1024; ++i) writeBigEndianInt(file_, 0);
        for (i32 i = 0; i < 1024; ++i) writeBigEndianInt(file_, 0);
        file_.flush();
        sizeDelta_ += 2 * kSectorBytes;
        fileLen = 2 * kSectorBytes;
    }

    // Pad file length up to a 4096-byte sector boundary.
    std::streamoff rem = fileLen & (kSectorBytes - 1);
    if (rem != 0) {
        std::vector<char> pad(static_cast<std::size_t>(kSectorBytes - rem), 0);
        file_.seekp(0, std::ios::end);
        file_.write(pad.data(), static_cast<std::streamsize>(pad.size()));
        file_.flush();
        fileLen += static_cast<std::streamoff>(pad.size());
    }

    i32 totalSectors = static_cast<i32>(fileLen / kSectorBytes);
    sectorFree_.assign(static_cast<std::size_t>(totalSectors), true);
    sectorFree_[0] = false; // Offset table
    sectorFree_[1] = false; // Timestamp table

    file_.seekg(0, std::ios::beg);
    for (i32 i = 0; i < 1024; ++i) {
        i32 entry = readBigEndianInt(file_);
        offsets_[i] = entry;
        i32 sectorStart = entry >> 8;
        i32 sectorCount = entry & 0xFF;
        if (entry != 0 && sectorStart >= 0 && sectorStart + sectorCount <= totalSectors) {
            for (i32 s = 0; s < sectorCount; ++s) {
                sectorFree_[static_cast<std::size_t>(sectorStart + s)] = false;
            }
        }
    }
    for (i32 i = 0; i < 1024; ++i) {
        timestamps_[i] = readBigEndianInt(file_);
    }
}

RegionFile::~RegionFile() {
    close();
}

void RegionFile::close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
}

bool RegionFile::isChunkSaved(i32 chunkX, i32 chunkZ) const noexcept {
    if (outOfBounds(chunkX, chunkZ)) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    return getOffset(chunkX, chunkZ) != 0;
}

i32 RegionFile::getSizeDelta() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    i32 d = sizeDelta_;
    sizeDelta_ = 0;
    return d;
}

std::optional<std::vector<u8>> RegionFile::readChunkRaw(i32 chunkX, i32 chunkZ) {
    if (outOfBounds(chunkX, chunkZ)) return std::nullopt;
    std::lock_guard<std::mutex> lock(mutex_);

    i32 entry = getOffset(chunkX, chunkZ);
    if (entry == 0) return std::nullopt;

    i32 sectorStart = entry >> 8;
    i32 sectorCount = entry & 0xFF;
    if (sectorStart < 2 || static_cast<std::size_t>(sectorStart + sectorCount) > sectorFree_.size()) {
        return std::nullopt;
    }

    file_.seekg(static_cast<std::streamoff>(sectorStart) * kSectorBytes, std::ios::beg);
    i32 len = readBigEndianInt(file_);
    if (len <= 1 || len > kSectorBytes * sectorCount) {
        return std::nullopt;
    }

    char versionByte = 0;
    file_.get(versionByte);
    u8 version = static_cast<u8>(versionByte);

    std::vector<u8> compressed(static_cast<std::size_t>(len - 1));
    file_.read(reinterpret_cast<char*>(compressed.data()), static_cast<std::streamsize>(compressed.size()));

    if (version == 1) {
        return Compression::gzipDecompress(compressed);
    }
    if (version == 2) {
        return Compression::zlibDecompress(compressed);
    }
    return std::nullopt;
}

bool RegionFile::writeChunkRaw(i32 chunkX, i32 chunkZ, const std::vector<u8>& uncompressedNbt) {
    if (outOfBounds(chunkX, chunkZ)) return false;
    std::vector<u8> compressed = Compression::zlibCompress(uncompressedNbt);

    std::lock_guard<std::mutex> lock(mutex_);
    i32 oldEntry = getOffset(chunkX, chunkZ);
    i32 oldStart = oldEntry >> 8;
    i32 oldCount = oldEntry & 0xFF;
    i32 neededSectors = static_cast<i32>((compressed.size() + 5) / kSectorBytes) + 1;
    if (neededSectors >= 256) {
        return false; // McRegion stores sector count in a single byte.
    }

    if (oldStart != 0 && oldCount == neededSectors) {
        writeSectorData(oldStart, compressed.data(), compressed.size());
    } else {
        // Free previously occupied sectors.
        for (i32 i = 0; i < oldCount; ++i) {
            if (static_cast<std::size_t>(oldStart + i) < sectorFree_.size()) {
                sectorFree_[static_cast<std::size_t>(oldStart + i)] = true;
            }
        }

        // First-fit search for a contiguous run of neededSectors free sectors.
        i32 runStart = -1;
        i32 runLen = 0;
        for (std::size_t i = 2; i < sectorFree_.size(); ++i) {
            if (sectorFree_[i]) {
                if (runLen == 0) runStart = static_cast<i32>(i);
                ++runLen;
                if (runLen >= neededSectors) break;
            } else {
                runLen = 0;
            }
        }

        if (runLen >= neededSectors) {
            for (i32 i = 0; i < neededSectors; ++i) {
                sectorFree_[static_cast<std::size_t>(runStart + i)] = false;
            }
            writeSectorData(runStart, compressed.data(), compressed.size());
            setOffset(chunkX, chunkZ, (runStart << 8) | neededSectors);
        } else {
            // Grow file by neededSectors zeroed 4 KiB sectors.
            file_.seekp(0, std::ios::end);
            i32 newStart = static_cast<i32>(sectorFree_.size());
            std::vector<char> zeros(static_cast<std::size_t>(kSectorBytes * neededSectors), 0);
            file_.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
            sectorFree_.resize(static_cast<std::size_t>(newStart + neededSectors), false);
            sizeDelta_ += kSectorBytes * neededSectors;

            writeSectorData(newStart, compressed.data(), compressed.size());
            setOffset(chunkX, chunkZ, (newStart << 8) | neededSectors);
        }
    }

    setTimestamp(chunkX, chunkZ, currentEpochSeconds());
    file_.flush();
    return true;
}

std::optional<nbt::NBTTagCompound> RegionFile::readChunkNBT(i32 chunkX, i32 chunkZ) {
    auto raw = readChunkRaw(chunkX, chunkZ);
    if (!raw) return std::nullopt;
    DataInput in(*raw);
    return nbt::CompressedStreamTools::read(in);
}

bool RegionFile::writeChunkNBT(i32 chunkX, i32 chunkZ, const nbt::NBTTagCompound& root) {
    DataOutput out;
    nbt::CompressedStreamTools::write(root, out);
    return writeChunkRaw(chunkX, chunkZ, out.buffer());
}

void RegionFile::writeSectorData(i32 sectorNumber, const u8* compressed, std::size_t length) {
    file_.seekp(static_cast<std::streamoff>(sectorNumber) * kSectorBytes, std::ios::beg);
    writeBigEndianInt(file_, static_cast<i32>(length + 1));
    file_.put(static_cast<char>(2)); // Version 2 = zlib/deflate
    if (length > 0) {
        file_.write(reinterpret_cast<const char*>(compressed), static_cast<std::streamsize>(length));
    }
}

void RegionFile::setOffset(i32 x, i32 z, i32 val) {
    i32 idx = x + z * kRegionDim;
    offsets_[idx] = val;
    file_.seekp(static_cast<std::streamoff>(idx) * 4, std::ios::beg);
    writeBigEndianInt(file_, val);
}

void RegionFile::setTimestamp(i32 x, i32 z, i32 timestamp) {
    i32 idx = x + z * kRegionDim;
    timestamps_[idx] = timestamp;
    file_.seekp(static_cast<std::streamoff>(kSectorBytes) + static_cast<std::streamoff>(idx) * 4, std::ios::beg);
    writeBigEndianInt(file_, timestamp);
}

} // namespace b166::save
