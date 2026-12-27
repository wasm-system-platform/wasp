#pragma once

#include <memory>
#include <vector>

#include "grammar/values.hpp"

#include "util/byte_cursor.hpp"
#include "util/error_handling.hpp"

namespace grammar {

class DylinkMemoryInfo {
public:
    static constexpr uint8_t SUBSECTION_ID = 0x01;

    static Expected<std::unique_ptr<DylinkMemoryInfo>> parse(ByteCursor& in);

    uint32_t getMemorySize() const { return memory_size_; }
    uint32_t getMemoryAlignment() const { return memory_alignment_; }
    uint32_t getTableSize() const { return table_size_; }
    uint32_t getTableAlignment() const { return table_alignment_; }

protected:
    DylinkMemoryInfo(uint32_t memory_size, uint32_t memory_alignment,
                     uint32_t table_size, uint32_t table_alignment)
        : memory_size_(memory_size), memory_alignment_(memory_alignment),
          table_size_(table_size), table_alignment_(table_alignment) {}

private:
    uint32_t memory_size_;
    uint32_t memory_alignment_;
    uint32_t table_size_;
    uint32_t table_alignment_;
};

class DylinkNeeded {
public:
    static constexpr uint8_t SUBSECTION_ID = 0x02;

    static Expected<std::unique_ptr<DylinkNeeded>> parse(ByteCursor& in);

    const std::vector<Name>& getNeeded() const { return needed_; }

protected:
    DylinkNeeded(std::vector<Name>&& needed) : needed_(std::move(needed)) {}

private:
    std::vector<Name> needed_;
};

class DylinkSection {
public:
    static constexpr const char* NAME = "dylink.0";

    DylinkSection() = default;

    static Expected<DylinkSection> parse(ByteCursor& in);

    bool hasMemoryInfo() const { return memory_info_ != nullptr; }
    bool hasNeeded() const { return needed_ != nullptr; }

    const DylinkMemoryInfo& getMemoryInfo() const { return *memory_info_; }
    const DylinkNeeded& getNeeded() const { return *needed_; }

protected:
    DylinkSection(std::unique_ptr<DylinkMemoryInfo>&& memory_info,
                  std::unique_ptr<DylinkNeeded>&& needed)
        : memory_info_(std::move(memory_info)), needed_(std::move(needed)) {}

private:
    std::unique_ptr<DylinkMemoryInfo> memory_info_;
    std::unique_ptr<DylinkNeeded> needed_;
};

}; // namespace grammar
