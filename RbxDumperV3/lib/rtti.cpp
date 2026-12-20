#include "../globals.h"

#include <Windows.h>
#include <TlHelp32.h>
#include <DbgHelp.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

#pragma comment(lib, "Dbghelp.lib")

struct RttiCompleteObjectLocator {
    DWORD signature;
    DWORD offset;
    DWORD cdOffset;
    DWORD typeDescriptor;
    DWORD classDescriptor;
    DWORD baseOffset;
};

struct TypeDescriptor {
    void* vtable;
    uint64_t spare;
    char name[255];
};

struct ModuleInfo {
    uintptr_t baseAddress;
    uintptr_t endAddress;
};

static std::vector<ModuleInfo> storedModules;
static DWORD storedModulesPid = 0;
static std::unordered_set<uintptr_t> missedModulePages;
static std::chrono::steady_clock::time_point lastModuleSnapshotTime{};

static std::string demangleSymbol(const std::string& mangledName) {
    try {
        if (mangledName.empty()) {
            return mangledName;
        }

        std::string name = mangledName;

        if (name.rfind(".?AV", 0) == 0 || name.rfind(".?AU", 0) == 0) {
            name = "?" + name.substr(4);
        }

        char buffer[1024]{};

        const DWORD length = UnDecorateSymbolName(
            name.c_str(),
            buffer,
            static_cast<DWORD>(sizeof(buffer)),
            UNDNAME_COMPLETE
        );

        if (!length || length >= sizeof(buffer)) {
            return name;
        }

        std::string result(buffer, length);

        if (result.rfind(" ?? ", 0) == 0) {
            result.erase(0, 4);
        }
        else if (result.rfind(" ??", 0) == 0) {
            result.erase(0, 3);
        }

        return result.empty() ? name : result;
    }
    catch (...) {
        return mangledName;
    }
}

static std::vector<ModuleInfo> getModules(DWORD processId) {
    std::vector<ModuleInfo> modules;

    HANDLE snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
        processId
    );

    if (snapshot == INVALID_HANDLE_VALUE) {
        return modules;
    }

    MODULEENTRY32 moduleEntry{};
    moduleEntry.dwSize = sizeof(moduleEntry);

    if (Module32First(snapshot, &moduleEntry)) {
        do {
            const uintptr_t baseAddress =
                reinterpret_cast<uintptr_t>(moduleEntry.modBaseAddr);

            const uintptr_t moduleSize =
                static_cast<uintptr_t>(moduleEntry.modBaseSize);

            if (!baseAddress ||
                !moduleSize ||
                baseAddress > UINTPTR_MAX - moduleSize) {
                continue;
            }

            modules.push_back({
                baseAddress,
                baseAddress + moduleSize
            });
        } while (Module32Next(snapshot, &moduleEntry));
    }

    CloseHandle(snapshot);
    return modules;
}

static uintptr_t getModuleContaining(
    DWORD processId,
    uintptr_t address
) {
    if (!address) {
        return 0;
    }

    const auto now = std::chrono::steady_clock::now();
    if (storedModules.empty() || storedModulesPid != processId) {
        storedModules = getModules(processId);
        storedModulesPid = processId;
        missedModulePages.clear();
        lastModuleSnapshotTime = now;
    }

    for (const auto& module : storedModules) {
        if (address >= module.baseAddress &&
            address < module.endAddress) {
            return module.baseAddress;
        }
    }

    const uintptr_t page = address & ~uintptr_t(0xFFF);
    if (missedModulePages.find(page) != missedModulePages.end()) {
        return 0;
    }

    // Throttle snapshot refreshes so heap/non-module misses never rebuild repeatedly.
    if (now - lastModuleSnapshotTime >= std::chrono::seconds(5)) {
        storedModules = getModules(processId);
        lastModuleSnapshotTime = now;
        for (const auto& module : storedModules) {
            if (address >= module.baseAddress &&
                address < module.endAddress) {
                return module.baseAddress;
            }
        }
    }

    missedModulePages.insert(page);
    return 0;
}

std::string rtti::get(uintptr_t objectAddress) {
    if (!objectAddress || !Mem::IsValid(objectAddress)) {
        return "???";
    }

    uintptr_t vtableAddress = 0;
    if (!Mem::ReadChecked<uintptr_t>(objectAddress, vtableAddress) ||
        !vtableAddress ||
        !Mem::IsValid(vtableAddress) ||
        vtableAddress <= sizeof(uintptr_t)) {
        return "???";
    }

    uintptr_t colAddress = 0;
    if (!Mem::ReadChecked<uintptr_t>(vtableAddress - sizeof(uintptr_t), colAddress) ||
        !colAddress ||
        !Mem::IsValid(colAddress)) {
        return "???";
    }

    RttiCompleteObjectLocator col{};
    if (!Mem::ReadChecked<RttiCompleteObjectLocator>(colAddress, col)) {
        return "???";
    }

    const uintptr_t moduleBase = getModuleContaining(
        Mem::TargetProcessId,
        colAddress
    );

    if (!moduleBase) {
        return "???";
    }

    const uintptr_t typeInfoAddress = moduleBase + col.typeDescriptor;

    if (!typeInfoAddress ||
        !Mem::IsValid(typeInfoAddress)) {
        return "???";
    }

    TypeDescriptor typeInfo{};
    if (!Mem::ReadChecked<TypeDescriptor>(typeInfoAddress, typeInfo)) {
        // The 272-byte descriptor can cross into an unreadable page. The class name is at the start of
        // the name field, so fall back to reading only its first bytes instead of failing.
        bool gotName = false;
        for (const size_t n : { size_t(128), size_t(64), size_t(32) }) {
            const auto raw = Mem::ReadBytesSafe(typeInfoAddress + offsetof(TypeDescriptor, name), n);
            if (raw.size() == n) {
                std::memset(typeInfo.name, 0, sizeof(typeInfo.name));
                std::memcpy(typeInfo.name, raw.data(), n);
                gotName = true;
                break;
            }
        }
        if (!gotName) {
            return "???";
        }
    }

    const size_t nameLen = strnlen(typeInfo.name, sizeof(typeInfo.name));
    if (nameLen == 0) {
        return "???";
    }

    return demangleSymbol(std::string(typeInfo.name, nameLen));
}

// Reads the PE section table of the target module out of the remote process and
// returns every non-executable section (.data/.rdata/.bss style) as an RVA range.
// Empty result = failure (partial header read, bad signatures, implausible sizes).
std::vector<rtti::ScanRange> rtti::getDataRanges() {
    std::vector<ScanRange> ranges;

    if (!Globals::baseAddress) {
        return ranges;
    }

    IMAGE_DOS_HEADER dos{};
    try {
        Mem::ReadBytes(Globals::baseAddress, &dos, sizeof(dos));
    }
    catch (...) {
        return ranges;
    }

    if (dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew <= 0 ||
        dos.e_lfanew > 0x1000) {
        return ranges;
    }

    IMAGE_NT_HEADERS64 nt{};
    try {
        Mem::ReadBytes(Globals::baseAddress + dos.e_lfanew, &nt, sizeof(nt));
    }
    catch (...) {
        return ranges;
    }

    if (nt.Signature != IMAGE_NT_SIGNATURE ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt.FileHeader.NumberOfSections == 0 ||
        nt.FileHeader.NumberOfSections > 96) {
        return ranges;
    }

    const uintptr_t imageSize = nt.OptionalHeader.SizeOfImage;
    const uintptr_t sectionTable =
        Globals::baseAddress + dos.e_lfanew +
        offsetof(IMAGE_NT_HEADERS64, OptionalHeader) +
        nt.FileHeader.SizeOfOptionalHeader;

    for (WORD i = 0; i < nt.FileHeader.NumberOfSections; ++i) {
        IMAGE_SECTION_HEADER section{};
        try {
            Mem::ReadBytes(
                sectionTable + i * sizeof(IMAGE_SECTION_HEADER),
                &section,
                sizeof(section));
        }
        catch (...) {
            return {};
        }

        if (section.Characteristics & IMAGE_SCN_MEM_EXECUTE) {
            continue;
        }

        const uintptr_t size = (std::max)(
            static_cast<uintptr_t>(section.Misc.VirtualSize),
            static_cast<uintptr_t>(section.SizeOfRawData));

        if (!size ||
            section.VirtualAddress >= imageSize ||
            size > imageSize ||
            section.VirtualAddress + size > imageSize) {
            continue;
        }

        ranges.push_back({
            section.VirtualAddress,
            section.VirtualAddress + size
        });
    }

    return ranges;
}

std::unordered_map<std::string, uintptr_t> rtti::scan(
    const std::vector<std::string>& symbols
) {
    std::unordered_map<std::string, uintptr_t> results;

    if (symbols.empty() || !Globals::baseAddress) {
        return results;
    }

    for (const auto& symbol : symbols) {
        results.emplace(symbol, 0);
    }

    // Old behaviour was a fixed 0x8000000..0x9000000 window, which misses any global
    // placed past 0x9000000 (TaskScheduler::Pointer on this build is already 0x939d9e8).
    // Walk the module's real non-executable sections instead; fall back to the old
    // window only if the PE headers cannot be read.
    std::vector<ScanRange> ranges = getDataRanges();
    if (ranges.empty()) {
        Logger::Log(Logger::Level::Warning,
            "rtti::scan: PE section table unreadable, using legacy 0x8000000-0x9000000 window");
        ranges.push_back({ 0x8000000, 0x9000000 });
    }

    size_t remaining = symbols.size();

    for (const auto& range : ranges) {
        if (remaining == 0) {
            break;
        }

        const uintptr_t rangeStart = range.startRva & ~(sizeof(uintptr_t) - 1);
        const size_t byteCount = static_cast<size_t>(range.endRva - rangeStart);

        // One read per page instead of one syscall per pointer. A page that cannot be
        // read in full is skipped, so one unreadable page cannot blind the whole section.
        constexpr size_t chunkBytes = 0x1000;

        for (size_t chunkOff = 0;
             chunkOff < byteCount && remaining > 0;
             chunkOff += chunkBytes) {

            const size_t thisChunk = (std::min)(chunkBytes, byteCount - chunkOff);
            const std::vector<uint8_t> chunk = Mem::ReadBytesSafe(
                Globals::baseAddress + rangeStart + chunkOff,
                thisChunk);

            // Partial or failed read = skip this page, never treat it as zeros.
            if (chunk.size() < thisChunk) {
                continue;
            }

            for (size_t i = 0;
                 i + sizeof(uintptr_t) <= chunk.size() && remaining > 0;
                 i += sizeof(uintptr_t)) {

                uintptr_t objectAddress = 0;
                std::memcpy(&objectAddress, chunk.data() + i, sizeof(objectAddress));

                if (!Mem::IsValid(objectAddress)) {
                    continue;
                }

                std::string rttiName;
                try {
                    rttiName = get(objectAddress);
                }
                catch (...) {
                    continue;
                }

                if (rttiName == "???") {
                    continue;
                }

                auto result = results.find(rttiName);
                if (result != results.end() && result->second == 0) {
                    result->second = rangeStart + chunkOff + i;
                    --remaining;
                }
            }
        }
    }

    return results;
}
