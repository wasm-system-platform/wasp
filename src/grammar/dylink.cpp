#include "grammar/dylink.hpp"

namespace grammar {

Expected<DylinkSection> DylinkSection::parse(ByteCursor& in) {
    uint8_t id = in.byte();
    switch (id) {
    default:
        return Unexpected(ERROR(fmt::format("unknown subsection id: {}", id)));   
    }

    return {};
}

};
