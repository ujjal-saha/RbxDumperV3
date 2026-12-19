#pragma once
#include <Windows.h>
#include <winternl.h>
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

typedef CLIENT_ID* PCLIENT_ID;

class DriverException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Mem {
    inline static HANDLE processHandle = nullptr;

    typedef NTSTATUS (NTAPI* NtOpenProcess_t)(
        PHANDLE,
        ACCESS_MASK,
        POBJECT_ATTRIBUTES,
        PCLIENT_ID
    );

    typedef NTSTATUS (NTAPI* NtReadVirtualMemory_t)(
        HANDLE,
        PVOID,
        PVOID,
        SIZE_T,
        PSIZE_T
    );

    inline static NtOpenProcess_t ntOpenProcessFn = nullptr;
    inline static NtReadVirtualMemory_t ntReadVirtualMemoryFn = nullptr;

    static bool ResolveNt() {
        static bool resolved = false;
        if (resolved) return true;

        HMODULE ntdll = GetModuleHandleA("ntdll.dll");
        if (!ntdll) return false;

        ntOpenProcessFn = (NtOpenProcess_t)GetProcAddress(ntdll, "NtOpenProcess");
        ntReadVirtualMemoryFn = (NtReadVirtualMemory_t)GetProcAddress(ntdll, "NtReadVirtualMemory");

        resolved = ntOpenProcessFn && ntReadVirtualMemoryFn;
        return resolved;
    }

public:
    inline static DWORD targetProcessId = 0;
    inline static DWORD& TargetProcessId = targetProcessId;

    static bool IsValid(uint64_t address) {
        if (address <= 0x400000 || address == 0xCCCCCCCCCCCCCCCC || address > 0x00007FFFFFFFFFFF)
            return false;
        return true;
    }

    static bool Initialize(DWORD processId) {
        if (!ResolveNt())
            return false;

        OBJECT_ATTRIBUTES objAttr{};
        CLIENT_ID clientId{};

        InitializeObjectAttributes(&objAttr, nullptr, 0, nullptr, nullptr);

        clientId.UniqueProcess = (HANDLE)(uintptr_t)processId;
        clientId.UniqueThread = nullptr;

        NTSTATUS status = ntOpenProcessFn(
            &processHandle,
            PROCESS_VM_READ | PROCESS_QUERY_INFORMATION,
            &objAttr,
            &clientId
        );

        if (status != 0)
            return false;

        targetProcessId = processId;
        return true;
    }

    template<typename T>
    static T Read(uint64_t address) {
        if (!IsValid(address) || !processHandle || !ntReadVirtualMemoryFn) return T{};

        T buffer{};
        SIZE_T bytesRead{};

        ntReadVirtualMemoryFn(
            processHandle,
            (PVOID)address,
            &buffer,
            sizeof(T),
            &bytesRead
        );

        return buffer;
    }

    static void ReadBytes(uintptr_t addr, void* buffer, size_t size) {
        if (!buffer || size == 0) return;
        if (!IsValid(addr) || !processHandle || !ntReadVirtualMemoryFn) {
            std::memset(buffer, 0, size);
            throw DriverException("Invalid address or uninitialized process handle");
        }

        SIZE_T bytesRead{};

        NTSTATUS status = ntReadVirtualMemoryFn(
            processHandle,
            (PVOID)addr,
            buffer,
            size,
            &bytesRead
        );

        if (status != 0)
            throw DriverException("NtReadVirtualMemory failed");
    }

    static std::vector<uint8_t> ReadBytesSafe(uintptr_t addr, size_t size) {
        if (!IsValid(addr) || size == 0 || !processHandle || !ntReadVirtualMemoryFn) return {};

        std::vector<uint8_t> buffer(size);
        SIZE_T bytesRead = 0;

        NTSTATUS status = ntReadVirtualMemoryFn(
            processHandle,
            (PVOID)addr,
            buffer.data(),
            size,
            &bytesRead
        );

        if (status != 0 || bytesRead == 0) {
            return {};
        }

        if (bytesRead < size) {
            buffer.resize(bytesRead);
        }

        return buffer;
    }

    static HANDLE GetHandle() {
        return processHandle;
    }

    static void Shutdown() {
        if (processHandle && processHandle != INVALID_HANDLE_VALUE) {
            CloseHandle(processHandle);
            processHandle = nullptr;
        }
        targetProcessId = 0;
    }

    static std::string ReadString(uintptr_t addr) {
        if (addr == 0 || !IsValid(addr))
            return "invalid_str";

        int length = Read<int>(addr + 0x10);
        if (length > 15000 || length <= 0)
            return "invalid_str";

        uintptr_t stringAddr = length >= 16 ? Read<uintptr_t>(addr) : addr;
        if (!IsValid(stringAddr))
            return "invalid_str";

        const size_t toRead = (std::min)(static_cast<size_t>(length), static_cast<size_t>(200));
        auto buf = ReadBytesSafe(stringAddr, toRead);
        if (buf.empty())
            return "invalid_str";

        auto nul = std::find(buf.begin(), buf.end(), '\0');
        return std::string(buf.begin(), nul);
    }

    static std::string ReadRawString(uintptr_t addr) {
        if (addr == 0 || !IsValid(addr))
            return "invalid_str";

        auto buf = ReadBytesSafe(addr, 256);
        if (buf.empty())
            return "invalid_str";

        auto nul = std::find(buf.begin(), buf.end(), '\0');
        return std::string(buf.begin(), nul);
    }
};
