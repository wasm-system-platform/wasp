#pragma once

#include "util/byte_cursor.hpp"
#include "util/error_handling.hpp"


namespace grammar {

class DylinkMemoryInfo {

};

class DylinkSubSection {

    
};

class DylinkSection {
public:
    static constexpr const char* NAME = "dylink.0";

    static Expected<DylinkSection> parse(ByteCursor& in);

private:


};

};
