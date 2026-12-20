// shout out to https://github.com/NtReadVirtualMemory/Roblox-FFlag-Dumper all credit to them ♥

#include "../globals.h"
#include <algorithm>

namespace offsets {
	uintptr_t fflagList = 0x0;
	uintptr_t valueGetSet = 0x30;
	uintptr_t flagToValue = 0x0;
}

void Dump::FFlags() {
	bool foundMap = false;
	constexpr size_t chunkSize = 0x1000;

	std::vector<rtti::ScanRange> ranges = rtti::getDataRanges();
	if (ranges.empty()) {
		Logger::Log(Logger::Level::Warning, "Dump::FFlags: PE section table unreadable, falling back to 0x7000000-0x9000000 window");
		ranges.push_back({ 0x7000000, 0x9000000 });
	}

	for (const auto& range : ranges) {
		if (foundMap) break;

		const uintptr_t scanStart = range.startRva & ~(sizeof(uintptr_t) - 1);
		const uintptr_t scanEnd = range.endRva;

		for (uintptr_t currentOffset = scanStart; currentOffset < scanEnd; currentOffset += chunkSize) {
			if (foundMap) {
				break;
			}

			const size_t bytesToRead = (std::min)(chunkSize, static_cast<size_t>(scanEnd - currentOffset));
			std::vector<uint8_t> buffer = Mem::ReadBytesSafe(Globals::baseAddress + currentOffset, bytesToRead);
			if (buffer.size() < bytesToRead || buffer.size() < sizeof(uintptr_t)) {
				continue;
			}

			auto* data = reinterpret_cast<uintptr_t*>(buffer.data());
			size_t amountOfPointers = buffer.size() / sizeof(uintptr_t);

			for (size_t i = 0; i < amountOfPointers; i++) {
				uintptr_t maybeMap = data[i];

				if (!Mem::IsValid(maybeMap))
					continue;

				uintptr_t isThisReallyAMapValidation = 0;
				if (!Mem::ReadChecked<uintptr_t>(maybeMap, isThisReallyAMapValidation))
					continue;

				if (isThisReallyAMapValidation == 0x3F800000) {
					uintptr_t wow = currentOffset + (i * sizeof(uintptr_t));

					// Yes this is a Map
					uintptr_t mapStart = 0;
					if (!Mem::ReadChecked<uintptr_t>(maybeMap + 0x8, mapStart) || !Mem::IsValid(mapStart)) {
						continue;
					}

					uintptr_t mapEnd = 0;
					uintptr_t current = 0;
					if (!Mem::ReadChecked<uintptr_t>(mapStart + 0x8, mapEnd) ||
						!Mem::ReadChecked<uintptr_t>(mapStart, current) ||
						!Mem::IsValid(current)) {
						continue;
					}

					size_t listGuard = 0;
					while (current != 0 && current != mapEnd && listGuard++ < 100000) {
						std::string name;
						if (Mem::ReadStringChecked(current + 0x10, name) && name == "BatchThumbnailMinWaitMs") {
							uintptr_t valueGetSet = 0;
							if (Mem::ReadChecked<uintptr_t>(current + offsets::valueGetSet, valueGetSet) && Mem::IsValid(valueGetSet)) {
								for (uintptr_t pointerToValueOffset = 0x0; pointerToValueOffset < 0x300; pointerToValueOffset += 0x8) {
									uintptr_t pointerToValue = 0;
									if (!Mem::ReadChecked<uintptr_t>(valueGetSet + pointerToValueOffset, pointerToValue) || !Mem::IsValid(pointerToValue)) continue;
									int value = 0;
									if (Mem::ReadChecked<int>(pointerToValue, value) && value == 15) {
										foundMap = true;
										offsets::fflagList = wow;
										offsets::flagToValue = pointerToValueOffset;
										goto flagOffsetFound;
									}
								}
							}
						}

						uintptr_t newCurrent = 0;
						if (!Mem::ReadChecked<uintptr_t>(current, newCurrent) || !Mem::IsValid(newCurrent) || current == newCurrent) {
							break;
						}
						current = newCurrent;
					}
				}
			}
		}
	}

flagOffsetFound:

	if (foundMap && offsets::fflagList) {
		Globals::fflagOffsets.Add("Pointer", "FFlagList", offsets::fflagList, "unsigned __int64");
		Globals::fflagOffsets.AddDerived("ToFlag", "FFlagList", offsets::valueGetSet, "unsigned __int64");
		Globals::fflagOffsets.Add("ToValue", "FFlagList", offsets::flagToValue, "unsigned __int64");
	}
	else {
		Globals::fflagOffsets.AddNotFound("Pointer", "FFlagList", "unsigned __int64");
		Globals::fflagOffsets.AddDerived("ToFlag", "FFlagList", offsets::valueGetSet, "unsigned __int64");
		Globals::fflagOffsets.AddNotFound("ToValue", "FFlagList", "unsigned __int64");
		Logger::Log(Logger::Level::Warning, "Failed to find FFlagList!");
		return;
	}

	uintptr_t fflagPointer1 = 0;
	if (!Mem::ReadChecked<uintptr_t>(Globals::baseAddress + offsets::fflagList, fflagPointer1) || !Mem::IsValid(fflagPointer1)) return;
	uintptr_t fflagList = 0;
	if (!Mem::ReadChecked<uintptr_t>(fflagPointer1 + 0x8, fflagList) || !Mem::IsValid(fflagList)) return;

	uintptr_t last = 0;
	Mem::ReadChecked<uintptr_t>(fflagList + 0x8, last);
	uintptr_t current = fflagList;

	size_t guard = 0;
	while (Mem::IsValid(current) && current != last && guard++ < 100000)
	{
		std::string name;
		if (!Mem::ReadStringChecked(current + 0x10, name)) name = "invalid_str";
		uintptr_t valueGetSet = 0;
		if (!Mem::ReadChecked<uintptr_t>(current + offsets::valueGetSet, valueGetSet) || !Mem::IsValid(valueGetSet)) {
			uintptr_t next = 0;
			if (!Mem::ReadChecked<uintptr_t>(current, next) || next == current) break;
			current = next;
			continue;
		}

		std::string mhm;
		if (Mem::ReadStringChecked(valueGetSet + offsets::flagToValue, mhm) && (mhm == "True" || mhm == "False"))
		{
			// gg
		}
		else
		{
			uintptr_t rawTarget = 0;
			if (!Mem::ReadChecked<uintptr_t>(valueGetSet + offsets::flagToValue, rawTarget) || rawTarget <= Globals::baseAddress) {
				uintptr_t next = 0;
				if (!Mem::ReadChecked<uintptr_t>(current, next) || next == current) break;
				current = next;
				continue;
			}
			uintptr_t offset = rawTarget - Globals::baseAddress;

			if (offset < 0x10000 || offset > 0x00007FFFFFFFFFFF) {
				uintptr_t next = 0;
				if (!Mem::ReadChecked<uintptr_t>(current, next) || next == current) break;
				current = next;
				continue;
			}

			for (auto& c : name)
			{
				if (!isalnum(static_cast<unsigned char>(c)))
					c = '_';
			}

			Globals::fflagOffsets.addSilent(name, "FFlags", offset);
		}

		uintptr_t next = 0;
		if (!Mem::ReadChecked<uintptr_t>(current, next) || next == current) break;
		current = next;
	}
}
