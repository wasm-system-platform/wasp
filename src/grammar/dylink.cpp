#include "grammar/dylink.hpp"
#include "util/error_handling.hpp"

namespace grammar {

Expected<std::unique_ptr<DylinkMemoryInfo>>
DylinkMemoryInfo::parse(ByteCursor& in) {
    class Constructor : public DylinkMemoryInfo {
    public:
        Constructor(uint32_t memory_size, uint32_t memory_alignment,
                    uint32_t table_size, uint32_t table_alignment)
            : DylinkMemoryInfo(memory_size, memory_alignment, table_size,
                               table_alignment) {}
    };

    Expected<U32> memory_size_exp = U32::parse(in);
    if (!memory_size_exp)
        return Unexpected(PROPAGATE(memory_size_exp));

    Expected<U32> memory_alignment_exp = U32::parse(in);
    if (!memory_alignment_exp)
        return Unexpected(PROPAGATE(memory_alignment_exp));

    Expected<U32> table_size_exp = U32::parse(in);
    if (!table_size_exp)
        return Unexpected(PROPAGATE(table_size_exp));

    Expected<U32> table_alignment_exp = U32::parse(in);
    if (!table_alignment_exp)
        return Unexpected(PROPAGATE(table_alignment_exp));

    return std::make_unique<Constructor>(*memory_size_exp,
                                         *memory_alignment_exp, *table_size_exp,
                                         *table_alignment_exp);
}

Expected<std::unique_ptr<DylinkNeeded>> DylinkNeeded::parse(ByteCursor& in) {
    class Constructor : public DylinkNeeded {
    public:
        Constructor(std::vector<Name>&& needed)
            : DylinkNeeded(std::move(needed)) {}
    };

    Expected<U32> num_needed_exp = U32::parse(in);
    if (!num_needed_exp)
        return Unexpected(PROPAGATE(num_needed_exp));

    const uint32_t num_needed = *num_needed_exp;

    if (static_cast<size_t>(num_needed) > in.size() - in.offset())
        return Unexpected(ERROR("dylink needed count exceeds subsection size"));

    std::vector<Name> needed;
    needed.reserve(num_needed);

    for (uint32_t i = 0; i < num_needed; i++) {
        Expected<Name> name_exp = Name::parse(in);
        if (!name_exp)
            return Unexpected(PROPAGATE(name_exp));

        needed.push_back(*name_exp);
    }

    return std::make_unique<Constructor>(std::move(needed));
}

Expected<DylinkSection> DylinkSection::parse(ByteCursor& in) {
    class Constructor : public DylinkSection {
    public:
        Constructor(std::unique_ptr<DylinkMemoryInfo>&& memory_info,
                    std::unique_ptr<DylinkNeeded>&& needed)
            : DylinkSection(std::move(memory_info), std::move(needed)) {}
    };

    std::unique_ptr<DylinkMemoryInfo> memory_info;
    std::unique_ptr<DylinkNeeded> needed;

    while (!in.eof()) {
        uint8_t id = in.byte();
        if (in.bad())
            return Unexpected(ERROR("broken stream"));

        Expected<U32> num_bytes_exp = U32::parse(in);
        if (!num_bytes_exp)
            return Unexpected(PROPAGATE(num_bytes_exp));

        const uint32_t num_bytes = *num_bytes_exp;
        std::span<const uint8_t> subsection_bytes = in.read(num_bytes);
        if (in.bad())
            return Unexpected(ERROR("invalid dylink subsection size"));

        ByteCursor subsection_in(subsection_bytes);

        switch (id) {
        case DylinkMemoryInfo::SUBSECTION_ID: {
            Expected<std::unique_ptr<DylinkMemoryInfo>> memory_info_exp =
                DylinkMemoryInfo::parse(subsection_in);
            if (!memory_info_exp)
                return Unexpected(PROPAGATE(memory_info_exp));
            if (!subsection_in.eof())
                return Unexpected(
                    ERROR("invalid dylink memory info subsection size"));

            memory_info = std::move(*memory_info_exp);
            break;
        }
        case DylinkNeeded::SUBSECTION_ID: {
            Expected<std::unique_ptr<DylinkNeeded>> needed_exp =
                DylinkNeeded::parse(subsection_in);
            if (!needed_exp)
                return Unexpected(PROPAGATE(needed_exp));
            if (!subsection_in.eof())
                return Unexpected(
                    ERROR("invalid dylink needed subsection size"));

            needed = std::move(*needed_exp);
            break;
        }
        default:
            return Unexpected(
                ERROR(fmt::format("unknown subsection id: {}", id)));
        }
    }

    return Constructor(std::move(memory_info), std::move(needed));
}

}; // namespace grammar
