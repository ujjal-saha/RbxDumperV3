#include "../globals.h"
#include <algorithm>
#include <map>
#include <cstdio>
#include <regex>

inline static const uint8_t expectedBytecode[] = { 0x22, 0xEE, 0x32, 0xE2, 0x41, 0x61, 0x14, 0x77, 0x90, 0xB0, 0x97, 0xE6, 0x7C, 0xFC, 0x11, 0xBD, 0x00, 0x4F, 0x45, 0x73, 0xBD, 0x71, 0xF1, 0xEE, 0xDB, 0xB4, 0x55, 0xD9, 0x7A, 0x2C, 0x81, 0x0A, 0x03, 0x15, 0xC3, 0x9C, 0x97, 0x15, 0xA0, 0xCF, 0x18, 0xD0, 0x3C, 0xD4, 0x51, 0x9A, 0xD7, 0x20, 0x9B, 0xBC, 0xDB, 0x62, 0x3E, 0x92, 0xE6, 0xF9, 0xCD, 0x6B, 0xBB, 0x9C, 0xBA, 0xA7, 0x77, 0x8F, 0xB7, 0xF5, 0xBF, 0xEE, 0x1F, 0x9B, 0xE6, 0xD3, 0x9B, 0x94, 0x39, 0x69, 0x85, 0x6C, 0x1C, 0x63, 0xE6, 0xB0, 0xAA, 0x13, 0xEC, 0x30, 0xE4, 0xCF, 0x88, 0x77 };

static uintptr_t findScriptBytecodeOffset(const char* scriptLabel, uintptr_t scriptInstance, uintptr_t bytecodeSizeOff, uintptr_t bytecodePointerOff) {
	if (!Mem::IsValid(scriptInstance)) {
		Logger::Log(Logger::Level::Warning, string(scriptLabel) + "::ByteCode skipped (invalid instance)");
		return 0;
	}

	// Exact-blob match first.
	for (uintptr_t i = 0x100; i < 0x1000; i += sizeof(uintptr_t)) {
		uintptr_t embedded = 0;
		if (!Mem::ReadChecked<uintptr_t>(scriptInstance + i, embedded) || !Mem::IsValid(embedded)) continue;

		uintptr_t size = 0;
		if (!Mem::ReadChecked<uintptr_t>(embedded + bytecodeSizeOff, size) || size != sizeof(expectedBytecode)) continue;

		uintptr_t dataPtr = 0;
		if (!Mem::ReadChecked<uintptr_t>(embedded + bytecodePointerOff, dataPtr) || !Mem::IsValid(dataPtr)) continue;

		auto bytes = Mem::ReadBytesSafe(dataPtr, sizeof(expectedBytecode));
		if (bytes.size() == sizeof(expectedBytecode) &&
			std::memcmp(bytes.data(), expectedBytecode, sizeof(expectedBytecode)) == 0) {
			return i;
		}
	}

	// Report expected blob/version, then run diagnostic structural fallback (never writes an offset).
	Logger::Log(Logger::Level::Warning,
		string(scriptLabel) + "::ByteCode exact-blob match failed (expected 90-byte Dumper9000 Luau blob, head=22 EE 32 E2, pointer=+0x18, size=+0x28)");

	int diagCount = 0;
	for (uintptr_t i = 0x100; i < 0x1000 && diagCount < 16; i += sizeof(uintptr_t)) {
		uintptr_t embedded = 0;
		if (!Mem::ReadChecked<uintptr_t>(scriptInstance + i, embedded) || !Mem::IsValid(embedded)) continue;

		uintptr_t size = 0;
		if (!Mem::ReadChecked<uintptr_t>(embedded + bytecodeSizeOff, size)) continue;
		if (size < 16 || size > 0x100000) continue;

		uintptr_t dataPtr = 0;
		if (!Mem::ReadChecked<uintptr_t>(embedded + bytecodePointerOff, dataPtr) || !Mem::IsValid(dataPtr)) continue;

		const size_t previewLen = (std::min)(static_cast<size_t>(size), static_cast<size_t>(16));
		auto bytes = Mem::ReadBytesSafe(dataPtr, previewLen);
		if (bytes.size() < previewLen) continue;

		char buf[256];
		std::snprintf(
			buf, sizeof(buf),
			"[DIAG] %s::ByteCode structural candidate +0x%llX (embedded=0x%llX, ptr=0x%llX, size=%llu, head=%02X %02X %02X %02X)",
			scriptLabel,
			static_cast<unsigned long long>(i),
			static_cast<unsigned long long>(embedded),
			static_cast<unsigned long long>(dataPtr),
			static_cast<unsigned long long>(size),
			bytes[0], bytes[1], bytes[2], bytes[3]
		);
		Logger::Log(Logger::Level::Info, buf);
		++diagCount;
	}

	if (diagCount == 0) {
		Logger::Log(Logger::Level::Info, "[DIAG] " + string(scriptLabel) + "::ByteCode structural fallback found 0 candidates");
	}

	return 0;
}

// Finds up to maxCount ModuleScript instances under the core roots (breadth-first, bounded).
static vector<uintptr_t> findCoreModuleScripts(size_t maxCount) {
	vector<uintptr_t> found;
	vector<pair<uintptr_t, int>> queue;

	for (const char* rootName : { "CoreGui", "CorePackages" }) {
		const uintptr_t root = Roblox::FindFirstChild(Globals::dataModel, rootName);
		if (!Mem::IsValid(root)) {
			Logger::Log(Logger::Level::Info, string("[DIAG] IsCoreScript: ") + rootName + " not found under DataModel");
			continue;
		}
		Logger::Log(Logger::Level::Info, string("[DIAG] IsCoreScript: ") + rootName + " found, " +
			to_string(Roblox::GetChildren(root).size()) + " direct children");
		queue.push_back({ root, 0 });
	}

	size_t visited = 0;
	map<string, size_t> classCounts;
	for (size_t head = 0; head < queue.size() && found.size() < maxCount && visited < 30000; ++head) {
		const auto [node, depth] = queue[head];
		++visited;

		const string className = Roblox::GetClassN(node);
		if (classCounts.size() < 64) ++classCounts[className];
		if (className == "ModuleScript") {
			found.push_back(node);
			continue;
		}

		if (depth >= 12) continue;
		for (uintptr_t child : Roblox::GetChildren(node)) {
			if (Mem::IsValid(child)) queue.push_back({ child, depth + 1 });
		}
	}

	string summary;
	for (const auto& [name, count] : classCounts) summary += (summary.empty() ? "" : ", ") + name + " x" + to_string(count);
	Logger::Log(Logger::Level::Info, "[DIAG] IsCoreScript: visited " + to_string(visited) + " core nodes, classes: " +
		(summary.empty() ? string("none") : summary));

	return found;
}

// ModuleScript::IsCoreScript by comparison: a normal ModuleScript and ModuleScripts under CoreGui
// differ in a one-byte flag. A byte offset qualifies when it is 0 on the normal script and 1 on every
// core script. Accepted only when exactly one offset qualifies. Not yet confirmed in-game.
static void scanIsCoreScript(uintptr_t userModuleScript) {
	if (!Mem::IsValid(userModuleScript)) {
		Logger::Log(Logger::Level::Warning, "ModuleScript::IsCoreScript skipped (no normal ModuleScript)");
		Globals::offsets.AddNotFound("IsCoreScript", "ModuleScript", "bool");
		return;
	}

	const vector<uintptr_t> coreScripts = findCoreModuleScripts(3);
	if (coreScripts.empty()) {
		Logger::Log(Logger::Level::Warning, "ModuleScript::IsCoreScript skipped (no ModuleScript found under CoreGui or CorePackages)");
		Globals::offsets.AddNotFound("IsCoreScript", "ModuleScript", "bool");
		return;
	}

	constexpr size_t scanStart = 0x40;

	// Heap objects can end before a fixed read size, so use the largest size that reads in full
	// from the normal ModuleScript and from every core ModuleScript.
	vector<uint8_t> userBytes;
	vector<vector<uint8_t>> coreBytes;
	size_t scanEnd = 0;
	for (const size_t size : { size_t(0x640), size_t(0x500), size_t(0x400), size_t(0x300), size_t(0x200), size_t(0x100) }) {
		auto user = Mem::ReadBytesSafe(userModuleScript, size);
		if (user.size() < size) continue;

		vector<vector<uint8_t>> cores;
		bool allRead = true;
		for (uintptr_t core : coreScripts) {
			auto bytes = Mem::ReadBytesSafe(core, size);
			if (bytes.size() < size) { allRead = false; break; }
			cores.push_back(std::move(bytes));
		}
		if (!allRead) continue;

		userBytes = std::move(user);
		coreBytes = std::move(cores);
		scanEnd = size;
		break;
	}

	if (!scanEnd || coreBytes.empty()) {
		Logger::Log(Logger::Level::Warning, "ModuleScript::IsCoreScript skipped (could not read the ModuleScripts in full, even at 0x100 bytes)");
		Globals::offsets.AddNotFound("IsCoreScript", "ModuleScript", "bool");
		return;
	}
	Logger::Log(Logger::Level::Info, "[DIAG] IsCoreScript: comparing 0x" + Helper::FormatOffsetList({ scanEnd }).substr(2) + " bytes");

	vector<uintptr_t> candidates;
	for (size_t off = scanStart; off < scanEnd; ++off) {
		if (userBytes[off] != 0) continue;

		bool allCore = true;
		for (const auto& bytes : coreBytes) {
			if (bytes[off] != 1) { allCore = false; break; }
		}
		if (allCore) candidates.push_back(off);
	}

	Logger::Log(Logger::Level::Info, "ModuleScript::IsCoreScript compared against " + to_string(coreBytes.size()) +
		" core ModuleScript(s), " + to_string(candidates.size()) + " raw byte candidate(s): " + Helper::FormatOffsetList(candidates));

	// Filter 1: a candidate inside an already-dumped Instance or ModuleScript field (name, GUID, hash, pointers)
	// is data, not a standalone flag.
	// Filter 2: a real flag differs alone. If other bytes of the same aligned 8-byte word also differ between
	// the normal and the core scripts, the word is pointer or string data.
	vector<uintptr_t> filtered;
	for (uintptr_t off : candidates) {
		bool insideKnownField = false;
		for (const auto& existing : Globals::offsets.offsets) {
			if (!existing.found || existing.status == RbxDumper::OffsetStatus::Placeholder) continue;
			if (existing.catagory != "ModuleScript" && existing.catagory != "Instance") continue;
			const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
			if (off >= existing.value && off < exEnd) { insideKnownField = true; break; }
		}
		if (insideKnownField) continue;

		const size_t wordStart = off & ~size_t(7);
		if (wordStart + 8 > scanEnd) continue;

		bool aloneInWord = true;
		for (const auto& bytes : coreBytes) {
			for (size_t i = wordStart; i < wordStart + 8; ++i) {
				if (i != off && bytes[i] != userBytes[i]) { aloneInWord = false; break; }
			}
			if (!aloneInWord) break;
		}
		if (aloneInWord) filtered.push_back(off);
	}

	Logger::Log(Logger::Level::Info, "ModuleScript::IsCoreScript after filters: " + to_string(filtered.size()) +
		" candidate(s): " + Helper::FormatOffsetList(filtered));

	if (filtered.size() == 1) {
		Globals::offsets.Add(RbxDumper::Offset("IsCoreScript", "ModuleScript", filtered[0], "bool",
			RbxDumper::OffsetStatus::Found, true, true, "diff-scan heuristic, not independently verified"));
	}
	else {
		Globals::offsets.AddNotFound("IsCoreScript", "ModuleScript", "bool");
	}
}

void Dump::Scripts() {
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t localScript = Roblox::FindFirstChild(workspace, "LocalScript");

	constexpr uintptr_t bytecodeSize = 0x28;
	constexpr uintptr_t bytecodePointer = 0x18;

	string lsGuid = "{704E7537-4EFC-4E9E-BB5A-60CDCA238EAD}";
	string lsHash = "d41d8cd98f00b204e9800998ecf8427e";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"LocalScript",
		{ localScript },
		{ lsGuid }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Hash",
		"LocalScript",
		{ localScript },
		{ lsHash }
	));

	uintptr_t localScriptBytecodeOffset = findScriptBytecodeOffset("LocalScript", localScript, bytecodeSize, bytecodePointer);
	if (localScriptBytecodeOffset) {
		Globals::offsets.Add("ByteCode", "LocalScript", localScriptBytecodeOffset, "unsigned __int64");
	}
	else {
		Globals::offsets.AddNotFound("ByteCode", "LocalScript", "unsigned __int64");
	}

	Globals::offsets.AddDerived("Size", "ByteCode", bytecodeSize, "unsigned __int64");
	Globals::offsets.AddDerived("Pointer", "ByteCode", bytecodePointer, "unsigned __int64");

	uintptr_t moduleScript = Roblox::FindFirstChild(workspace, "ModuleScript");
	string msGuid = "{4330BBB6-38D5-43C8-B302-C2DC97068AF6}";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"ModuleScript",
		{ moduleScript },
		{ msGuid }
	));

	// Self-calibrating ModuleScript::Hash: scan for strings matching ^[0-9a-f]{32}$ instead of a fixed MD5.
	vector<pair<uintptr_t, string>> md5Matches;
	if (Mem::IsValid(moduleScript)) {
		static const std::regex md5Regex("^[0-9a-f]{32}$");
		for (uintptr_t off = 0x0; off < 0x1000; off += sizeof(std::string) > 0 ? alignof(std::string) : 8) {
			bool overlaps = false;
			for (const auto& existing : Globals::offsets.offsets) {
				if (!existing.found || existing.catagory != "ModuleScript") continue;
				const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
				if (off < exEnd && (off + sizeof(std::string)) > existing.value) {
					overlaps = true;
					break;
				}
			}
			if (overlaps) continue;

			string val;
			if (Mem::ReadStringChecked(moduleScript + off, val) && std::regex_match(val, md5Regex)) {
				md5Matches.push_back({ off, val });
				Logger::Log(Logger::Level::Info,
					"ModuleScript::Hash MD5 candidate +0x" + Helper::FormatOffsetList({ off }).substr(2) + " = " + val);
			}
		}
	}

	if (md5Matches.size() == 1) {
		Globals::offsets.Add("Hash", "ModuleScript", md5Matches[0].first, "string");
	}
	else if (md5Matches.size() > 1) {
		Logger::Log(Logger::Level::Warning,
			"[AMBIGUOUS] ModuleScript::Hash matched " + to_string(md5Matches.size()) + " MD5 strings");
		Globals::offsets.Add(RbxDumper::Offset(
			"Hash", "ModuleScript", md5Matches[0].first, "string",
			RbxDumper::OffsetStatus::Found, true, true,
			"ambiguous (" + to_string(md5Matches.size()) + " MD5 candidates)"));
	}
	else {
		Logger::Log(Logger::Level::Warning, "No offset found for ModuleScript::Hash");
		Globals::offsets.AddNotFound("Hash", "ModuleScript", "string");
	}

	scanIsCoreScript(moduleScript);

	uintptr_t moduleScriptBytecodeOffset = findScriptBytecodeOffset("ModuleScript", moduleScript, bytecodeSize, bytecodePointer);
	if (moduleScriptBytecodeOffset) {
		Globals::offsets.Add("ByteCode", "ModuleScript", moduleScriptBytecodeOffset, "unsigned __int64");
	}
	else {
		Globals::offsets.AddNotFound("ByteCode", "ModuleScript", "unsigned __int64");
	}

	uintptr_t script = Roblox::FindFirstChild(workspace, "Script");
	string scriptGuid = "{7C692C7B-5ABE-400F-AA26-035C6BC2A36A}";

	Helper::DoBasicScan(BasicScanConfig<string>(
		"GUID",
		"Script",
		{ script },
		{ scriptGuid }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Hash",
		"Script",
		{ script },
		{ lsHash }
	));

	uintptr_t scriptBytecodeOffset = findScriptBytecodeOffset("Script", script, bytecodeSize, bytecodePointer);
	if (scriptBytecodeOffset) {
		Globals::offsets.Add("ByteCode", "Script", scriptBytecodeOffset, "unsigned __int64");
	}
	else {
		Globals::offsets.AddNotFound("ByteCode", "Script", "unsigned __int64");
	}
}
