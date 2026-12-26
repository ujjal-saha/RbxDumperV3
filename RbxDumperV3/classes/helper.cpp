#include "../globals.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace Helper {
    RbxDumper::Offset DoRTTIScan(RTTIScanConfig config)
    {
        constexpr uintptr_t requiredAlign = alignof(uintptr_t);
        uintptr_t step = (config.step == 0) ? requiredAlign : config.step;
        if (step < requiredAlign) {
            step = requiredAlign;
        }

        if (config.targetInstances.empty() || config.targetInstances.size() != config.expectedValues.size() || step == 0) {
            Logger::Log(Logger::Level::Warning, "Invalid RTTI scan config for " + config.category + "::" + config.name);
            RbxDumper::Offset offset(config.name, config.category, 0, config.type, RbxDumper::OffsetStatus::NotFound, false);
            Globals::offsets.add(offset);
            return offset;
        }

        for (size_t idx = 0; idx < config.targetInstances.size(); ++idx) {
            uintptr_t inst = config.targetInstances[idx];
            if (!Mem::IsValid(inst)) {
                const std::string varName = (idx < config.targetNames.size() && !config.targetNames[idx].empty())
                    ? config.targetNames[idx]
                    : ("targetInstances[" + std::to_string(idx) + "]");
                std::ostringstream msg;
                msg << "Invalid target instance at index " << idx
                    << " (variable=" << varName << ", addr=0x" << std::hex << inst << std::dec << ")"
                    << " for RTTI scan " << config.category << "::" << config.name;
                Logger::Log(Logger::Level::Warning, msg.str());
                RbxDumper::Offset offset(config.name, config.category, 0, config.type, RbxDumper::OffsetStatus::NotFound, false);
                Globals::offsets.add(offset);
                return offset;
            }
        }

        const std::string myBucket = RbxDumper::OffsetList::GetStructBucket(config.category, config.name);
        const size_t mySize = sizeof(uintptr_t);
        const uintptr_t alignedStart = (config.start + requiredAlign - 1) & ~(requiredAlign - 1);
        std::vector<uintptr_t> candidates;

        for (uintptr_t i = alignedStart; i < config.end; i += step) {
            if ((i % requiredAlign) != 0) {
                continue;
            }

            bool allMatch = true;

            for (size_t j = 0; j < config.targetInstances.size(); j++) {
                uintptr_t addressToCheck = config.targetInstances[j] + i;

                uintptr_t val = 0;
                if (!Mem::ReadChecked<uintptr_t>(addressToCheck, val) || !Mem::IsValid(val)) {
                    allMatch = false;
                    break;
                }
                std::string valueAtAddress = rtti::get(val);

                if (valueAtAddress != config.expectedValues[j]) {
                    allMatch = false;
                    break;
                }
            }

            if (!allMatch) {
                continue;
            }

            bool overlapsExisting = false;
            for (const auto& existing : Globals::offsets.offsets) {
                if (!existing.found || existing.status == RbxDumper::OffsetStatus::Placeholder) continue;
                if (existing.name == config.name && existing.category == config.category) continue;
                if (RbxDumper::OffsetList::IsBitmaskCategory(existing.category)) continue;
                if (RbxDumper::OffsetList::GetStructBucket(existing.category, existing.name) != myBucket) continue;

                const uintptr_t exStart = existing.value;
                const uintptr_t exEnd = exStart + RbxDumper::OffsetList::GetTypeSize(existing.type);
                if (i < exEnd && (i + mySize) > exStart) {
                    overlapsExisting = true;
                    break;
                }
            }

            if (!overlapsExisting) {
                candidates.push_back(i);
            }
        }

        if (candidates.empty()) {
            Logger::Log(Logger::Level::Warning, "No offset found for " + config.category + "::" + config.name);
            RbxDumper::Offset offset(config.name, config.category, 0, config.type, RbxDumper::OffsetStatus::NotFound, false);
            Globals::offsets.add(offset);
            return offset;
        }

        if (candidates.size() > 1) {
            uintptr_t refValue = 0;
            if (Globals::GetReferenceOffset(config.category, config.name, refValue) &&
                std::find(candidates.begin(), candidates.end(), refValue) != candidates.end()) {
                Logger::Log(Logger::Level::Info,
                    "[REFERENCE] " + config.category + "::" + config.name + " -> 0x" +
                    FormatOffsetList({ refValue }).substr(2) + " (previous version, confirmed by live scan)");
                RbxDumper::Offset offset(config.name, config.category, refValue, config.type,
                    RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium);
                Globals::offsets.add(offset);
                return offset;
            }
            Logger::Log(Logger::Level::Warning,
                "[AMBIGUOUS] Multiple RTTI matches for " + config.category + "::" + config.name +
                " (" + std::to_string(candidates.size()) + " candidates: " + FormatOffsetList(candidates) + "); taking first");
            RbxDumper::Offset offset(
                config.name,
                config.category,
                candidates[0],
                config.type,
                RbxDumper::OffsetStatus::Found,
                true,
                true,
                "ambiguous (" + std::to_string(candidates.size()) + " candidates)",
                RbxDumper::OffsetConfidence::Low
            );
            Globals::offsets.add(offset);
            return offset;
        }

        RbxDumper::Offset offset(config.name, config.category, candidates[0], config.type,
            RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::High);
        Globals::offsets.add(offset);
        return offset;
    }


    std::vector<uintptr_t> ScanStringRuntime(const std::string& target, uintptr_t maxScanSize)
    {
        std::vector<uintptr_t> matches;
        if (target.empty() || !Globals::baseAddress)
            return matches;

        HANDLE handle = Mem::GetHandle();
        if (!handle)
            return matches;

        MEMORY_BASIC_INFORMATION mbi{};
        uintptr_t current = Globals::baseAddress;
        const uintptr_t effectiveScanSize = maxScanSize ? maxScanSize : (Globals::moduleSize ? Globals::moduleSize : 0x10000000);
        const uintptr_t scanEnd = Globals::baseAddress + effectiveScanSize;

        while (current < scanEnd && VirtualQueryEx(handle, reinterpret_cast<LPCVOID>(current), &mbi, sizeof(mbi)) == sizeof(mbi)) {
            const uintptr_t regionStart = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            const uintptr_t regionEnd = (std::min)(regionStart + mbi.RegionSize, scanEnd);

            if (mbi.State == MEM_COMMIT && !(mbi.Protect & PAGE_GUARD) && !(mbi.Protect & PAGE_NOACCESS)) {
                auto buffer = Mem::ReadBytesSafe(regionStart, regionEnd - regionStart);

                if (buffer.size() >= target.size()) {
                    for (size_t offset = 0; offset <= buffer.size() - target.size(); ++offset) {
                        if (std::memcmp(buffer.data() + offset, target.data(), target.size()) == 0) {
                            matches.push_back(regionStart + offset);
                        }
                    }
                }
            }

            if (regionEnd <= current) break;
            current = regionEnd;
        }

        return matches;
    }

    std::vector<uintptr_t> ScanXrefsRuntime(uintptr_t targetAddress, uintptr_t maxScanSize)
    {
        std::vector<uintptr_t> xrefs;
        if (!targetAddress || !Globals::baseAddress)
            return xrefs;

        HANDLE handle = Mem::GetHandle();
        if (!handle)
            return xrefs;

        ZydisDecoder decoderEngine;
        ZydisDecoderInit(&decoderEngine, ZYDIS_MACHINE_MODE_LONG_64, ZYDIS_STACK_WIDTH_64);

        MEMORY_BASIC_INFORMATION mbi{};
        uintptr_t current = Globals::baseAddress;
        const uintptr_t effectiveScanSize = maxScanSize ? maxScanSize : (Globals::moduleSize ? Globals::moduleSize : 0x8000000);
        const uintptr_t scanEnd = Globals::baseAddress + effectiveScanSize;

        while (current < scanEnd && VirtualQueryEx(handle, reinterpret_cast<LPCVOID>(current), &mbi, sizeof(mbi)) == sizeof(mbi)) {
            const uintptr_t regionStart = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            const uintptr_t regionEnd = (std::min)(regionStart + mbi.RegionSize, scanEnd);

            if (mbi.State == MEM_COMMIT && !(mbi.Protect & PAGE_GUARD) && !(mbi.Protect & PAGE_NOACCESS) &&
                (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) {

                auto buffer = Mem::ReadBytesSafe(regionStart, regionEnd - regionStart);

                if (!buffer.empty()) {
                    uintptr_t offset = 0;
                    while (offset < buffer.size()) {
                        ZydisDecodedInstruction instruction;
                        ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];

                        ZyanStatus status = ZydisDecoderDecodeFull(
                            &decoderEngine,
                            buffer.data() + offset,
                            buffer.size() - offset,
                            &instruction,
                            operands
                        );

                        if (!ZYAN_SUCCESS(status) || instruction.length == 0 || instruction.length > (buffer.size() - offset)) {
                            offset++;
                            continue;
                        }

                        const uintptr_t instruction_addr = regionStart + offset;

                        for (int i = 0; i < instruction.operand_count_visible; i++) {
                            const auto& operand = operands[i];
                            if (operand.type == ZYDIS_OPERAND_TYPE_MEMORY &&
                                operand.mem.base == ZYDIS_REGISTER_RIP &&
                                operand.mem.disp.has_displacement) {

                                const uintptr_t rip_target = instruction_addr + instruction.length + operand.mem.disp.value;
                                if (rip_target == targetAddress) {
                                    xrefs.push_back(instruction_addr);
                                }
                            }
                        }

                        offset += instruction.length;
                    }
                }
            }

            if (regionEnd <= current) break;
            current = regionEnd;
        }

        return xrefs;
    }

    std::vector<Disassembler::Instruction> DisassembleRuntime(uintptr_t address, size_t size, size_t bytesAbove)
    {
        const uintptr_t startAddress = (address > bytesAbove) ? address - bytesAbove : address;
        const size_t totalSize = size + (address - startAddress);

        auto buffer = Mem::ReadBytesSafe(startAddress, totalSize);
        if (buffer.empty())
            return {};

        Disassembler::Decoder dec(buffer);
        return dec.Disassemble(0, buffer.size(), startAddress - Globals::baseAddress);
    }

    std::vector<Disassembler::Instruction> FindStringRuntime(const std::string& targetString, size_t bytesAbove, size_t bytesTotal)
    {
        auto matches = ScanStringRuntime(targetString);
        if (matches.empty()) {
            return {};
        }

        for (uintptr_t strAddr : matches) {
            auto xrefs = ScanXrefsRuntime(strAddr);
            for (uintptr_t xref : xrefs) {
                auto insts = DisassembleRuntime(xref, bytesTotal, bytesAbove);
                if (!insts.empty()) {
                    return insts;
                }
            }
        }

        return {};
    }

    static void ScanBufferForSizeCandidates(
        const std::string& prefix,
        const std::vector<uint8_t>& bytes,
        size_t baseOff,
        float width,
        float height,
        int& logged,
        int maxLogged)
    {
        const auto isNear = [](double v, double target, double tol) {
            return std::isfinite(v) && std::abs(v - target) <= tol;
        };
        const double tw = (std::max)(2.0, width * 0.15);
        const double th = (std::max)(2.0, height * 0.25);

        const double hw = width * 0.5;
        const double hh = height * 0.5;
        const double invW = width > 0.f ? 1.0 / width : 0.0;
        const double invH = height > 0.f ? 1.0 / height : 0.0;
        const double invTolW = invW * 0.20;
        const double invTolH = invH * 0.30;

        auto logPair = [&](size_t off, const char* kind, double a, double b) {
            if (logged >= maxLogged) return;
            char buf[256];
            std::snprintf(buf, sizeof(buf), "[DIAG] %s+0x%zX %s = %.6g, %.6g", prefix.c_str(), baseOff + off, kind, a, b);
            Logger::Log(Logger::Level::Info, buf);
            ++logged;
        };

        auto logRect = [&](size_t off, const char* kind, double x0, double y0, double x1, double y1) {
            if (logged >= maxLogged) return;
            char buf[256];
            std::snprintf(buf, sizeof(buf), "[DIAG] %s+0x%zX %s = {%.3f, %.3f, %.3f, %.3f}", prefix.c_str(), baseOff + off, kind, x0, y0, x1, y1);
            Logger::Log(Logger::Level::Info, buf);
            ++logged;
        };

        for (size_t off = 0; off + 4 <= bytes.size() && logged < maxLogged; off += 2) {
            if (off + 4 <= bytes.size()) {
                int16_t s[2]{};
                std::memcpy(s, bytes.data() + off, 4);
                if (isNear(s[0], width, tw) && isNear(s[1], height, th)) logPair(off, "int16 (w,h)", s[0], s[1]);
                else if (isNear(s[0], height, th) && isNear(s[1], width, tw)) logPair(off, "int16 (h,w)", s[0], s[1]);
                else if (isNear(s[0], hw, tw * 0.5) && isNear(s[1], hh, th * 0.5)) logPair(off, "int16 half (w/2,h/2)", s[0], s[1]);
                else if (isNear(s[0], hh, th * 0.5) && isNear(s[1], hw, tw * 0.5)) logPair(off, "int16 half (h/2,w/2)", s[0], s[1]);
            }

            if ((off % 4) != 0) continue;

            if (off + 8 <= bytes.size()) {
                float f[2]{};
                int32_t i[2]{};
                std::memcpy(f, bytes.data() + off, 8);
                std::memcpy(i, bytes.data() + off, 8);

                if (isNear(f[0], width, tw) && isNear(f[1], height, th)) logPair(off, "float (w,h)", f[0], f[1]);
                else if (isNear(f[0], height, th) && isNear(f[1], width, tw)) logPair(off, "float (h,w)", f[0], f[1]);
                else if (isNear(f[0], hw, tw * 0.5) && isNear(f[1], hh, th * 0.5)) logPair(off, "float half (w/2,h/2)", f[0], f[1]);
                else if (isNear(f[0], hh, th * 0.5) && isNear(f[1], hw, tw * 0.5)) logPair(off, "float half (h/2,w/2)", f[0], f[1]);
                else if (invW > 0.0 && invH > 0.0 && isNear(f[0], invW, invTolW) && isNear(f[1], invH, invTolH)) logPair(off, "float recip (1/w,1/h)", f[0], f[1]);
                else if (invW > 0.0 && invH > 0.0 && isNear(f[0], invH, invTolH) && isNear(f[1], invW, invTolW)) logPair(off, "float recip (1/h,1/w)", f[0], f[1]);

                if (isNear(i[0], width, tw) && isNear(i[1], height, th)) logPair(off, "int32 (w,h)", i[0], i[1]);
                else if (isNear(i[0], height, th) && isNear(i[1], width, tw)) logPair(off, "int32 (h,w)", i[0], i[1]);
                else if (isNear(i[0], hw, tw * 0.5) && isNear(i[1], hh, th * 0.5)) logPair(off, "int32 half (w/2,h/2)", i[0], i[1]);
                else if (isNear(i[0], hh, th * 0.5) && isNear(i[1], hw, tw * 0.5)) logPair(off, "int32 half (h/2,w/2)", i[0], i[1]);
            }

            if (off + 16 <= bytes.size()) {
                double d[2]{};
                int32_t ri[4]{};
                float rf[4]{};
                std::memcpy(d, bytes.data() + off, 16);
                std::memcpy(ri, bytes.data() + off, 16);
                std::memcpy(rf, bytes.data() + off, 16);

                if (isNear(d[0], width, tw) && isNear(d[1], height, th)) logPair(off, "double (w,h)", d[0], d[1]);
                else if (isNear(d[0], height, th) && isNear(d[1], width, tw)) logPair(off, "double (h,w)", d[0], d[1]);
                else if (isNear(d[0], hw, tw * 0.5) && isNear(d[1], hh, th * 0.5)) logPair(off, "double half (w/2,h/2)", d[0], d[1]);
                else if (isNear(d[0], hh, th * 0.5) && isNear(d[1], hw, tw * 0.5)) logPair(off, "double half (h/2,w/2)", d[0], d[1]);
                else if (invW > 0.0 && invH > 0.0 && isNear(d[0], invW, invTolW) && isNear(d[1], invH, invTolH)) logPair(off, "double recip (1/w,1/h)", d[0], d[1]);
                else if (invW > 0.0 && invH > 0.0 && isNear(d[0], invH, invTolH) && isNear(d[1], invW, invTolW)) logPair(off, "double recip (1/h,1/w)", d[0], d[1]);

                if (ri[0] == 0 && ri[1] == 0 && isNear(ri[2], width, tw) && isNear(ri[3], height, th))
                    logRect(off, "int32 rect {0,0,w,h}", ri[0], ri[1], ri[2], ri[3]);
                else if (ri[0] == 0 && ri[1] == 0 && isNear(ri[2], hw, tw * 0.5) && isNear(ri[3], hh, th * 0.5))
                    logRect(off, "int32 rect {0,0,w/2,h/2}", ri[0], ri[1], ri[2], ri[3]);

                if (std::isfinite(rf[0]) && std::isfinite(rf[1]) && std::abs(rf[0]) < 1e-4f && std::abs(rf[1]) < 1e-4f &&
                    isNear(rf[2], width, tw) && isNear(rf[3], height, th))
                    logRect(off, "float rect {0,0,w,h}", rf[0], rf[1], rf[2], rf[3]);
                else if (std::isfinite(rf[0]) && std::isfinite(rf[1]) && std::abs(rf[0]) < 1e-4f && std::abs(rf[1]) < 1e-4f &&
                    isNear(rf[2], hw, tw * 0.5) && isNear(rf[3], hh, th * 0.5))
                    logRect(off, "float rect {0,0,w/2,h/2}", rf[0], rf[1], rf[2], rf[3]);
            }
        }
    }

    void LogSizeCandidates(const std::string& label, uintptr_t base, float width, float height)
    {
        if (!Mem::IsValid(base)) {
            Logger::Log(Logger::Level::Warning, "[DIAG] " + label + ": invalid base, skipped");
            return;
        }

        Logger::Log(Logger::Level::Info, "[DIAG] " + label + ": looking for size forms near " +
            std::to_string(width) + "x" + std::to_string(height) + " (direct 0x4000 + 1-level pointer indirect)");

        int logged = 0;
        constexpr int maxLogged = 80;
        constexpr size_t directScanLimit = 0x4000;
        constexpr size_t pageSize = 0x1000;

        for (size_t chunkOff = 0; chunkOff < directScanLimit && logged < maxLogged; chunkOff += pageSize) {
            const auto bytes = Mem::ReadBytesSafe(base + chunkOff, pageSize);
            if (bytes.size() < 16) {
                if (chunkOff == 0) {
                    Logger::Log(Logger::Level::Warning, "[DIAG] " + label + ": first page unreadable, skipped");
                    return;
                }
                break;
            }
            ScanBufferForSizeCandidates(label + " ", bytes, chunkOff, width, height, logged, maxLogged);

            if (chunkOff < 0x2000) {
                for (size_t pOff = 0; pOff + sizeof(uintptr_t) <= bytes.size() && logged < maxLogged; pOff += sizeof(uintptr_t)) {
                    uintptr_t subPtr = 0;
                    std::memcpy(&subPtr, bytes.data() + pOff, sizeof(subPtr));
                    if (!Mem::IsValid(subPtr)) continue;

                    const auto subBytes = Mem::ReadBytesSafe(subPtr, pageSize);
                    if (subBytes.size() < 16) continue;

                    char subPrefix[96];
                    std::snprintf(subPrefix, sizeof(subPrefix), "%s -> +0x%zX -> ", label.c_str(), chunkOff + pOff);
                    ScanBufferForSizeCandidates(subPrefix, subBytes, 0, width, height, logged, maxLogged);
                }
            }
        }

        if (logged == 0) {
            Logger::Log(Logger::Level::Info, "[DIAG] " + label + ": no size-like candidates found in 0x4000 or 1-level indirect 0x1000");
        }
        else {
            Logger::Log(Logger::Level::Info, "[DIAG] " + label + ": logged " + std::to_string(logged) +
                " candidate(s); compare windowed vs fullscreen runs before promoting any offset");
        }
    }

    void LogVec3Candidates(const std::string& label, uintptr_t base, float x, float y, float z, float tolX, float tolY, float tolZ)
    {
        if (!Mem::IsValid(base)) {
            Logger::Log(Logger::Level::Warning, "[DIAG] " + label + ": invalid base, skipped");
            return;
        }

        const auto bytes = Mem::ReadBytesSafe(base, 0x1000);
        if (bytes.size() < 0x1000) {
            Logger::Log(Logger::Level::Warning, "[DIAG] " + label + ": partial read, skipped");
            return;
        }

        int logged = 0;
        for (size_t off = 0; off + 12 <= bytes.size() && logged < 40; off += 4) {
            float f[3];
            std::memcpy(f, bytes.data() + off, 12);

            if (std::isfinite(f[0]) && std::isfinite(f[1]) && std::isfinite(f[2]) &&
                std::abs(f[0] - x) <= tolX && std::abs(f[1] - y) <= tolY && std::abs(f[2] - z) <= tolZ) {
                char buf[200];
                std::snprintf(buf, sizeof(buf), "[DIAG] %s +0x%zX vec3 = %.3f, %.3f, %.3f", label.c_str(), off, f[0], f[1], f[2]);
                Logger::Log(Logger::Level::Info, buf);
                ++logged;
            }
        }

        if (logged == 0) {
            Logger::Log(Logger::Level::Info, "[DIAG] " + label + ": no vec3 candidate in the first 0x1000 bytes");
        }
    }
}
