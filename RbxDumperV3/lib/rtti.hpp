#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace rtti
{
    struct ScanRange {
        uintptr_t startRva;
        uintptr_t endRva;
    };

    std::vector<ScanRange> getDataRanges();
    std::string get(uintptr_t objectAddress);
    std::unordered_map<std::string, uintptr_t> scan(
        const std::vector<std::string>& symbols
    );
}