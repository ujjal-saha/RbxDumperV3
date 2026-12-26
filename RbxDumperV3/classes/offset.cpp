#include "../globals.h"
#include <algorithm>
#include <map>

std::unordered_map<std::string, std::pair<size_t, std::string>> typeMap = {
	{"unsigned __int64", {sizeof(uintptr_t), "uintptr_t"}},
	{"uintptr_t", {sizeof(uintptr_t), "uintptr_t"}},
	{"Vector3", {sizeof(Vector3), "Vector3"}},
	{"Color3", {sizeof(Color3), "Color3"}},
	{"ColorUint_8", {sizeof(ColorUint_8), "ColorUint_8"}},
	{"Vector2", {sizeof(Vector2), "Vector2"}},
	{"bool", {sizeof(bool), "bool"}},
	{"BYTE", {sizeof(BYTE), "BYTE"}},
	{"unsigned char", {sizeof(uint8_t), "uint8_t"}},
	{"uint8_t", {sizeof(uint8_t), "uint8_t"}},
	{"short", {sizeof(int16_t), "int16_t"}},
	{"int16_t", {sizeof(int16_t), "int16_t"}},
	{"unsigned short", {sizeof(uint16_t), "uint16_t"}},
	{"uint16_t", {sizeof(uint16_t), "uint16_t"}},
	{"float", {sizeof(float), "float"}},
	{"double", {sizeof(double), "double"}},
	{"int", {sizeof(int), "int"}},
	{"__int32", {sizeof(int32_t), "int32_t"}},
	{"int32_t", {sizeof(int32_t), "int32_t"}},
	{"UDim2", {sizeof(UDim2), "UDim2"}},
	{"CFrame", {sizeof(CFrame), "CFrame"}},
	{"Matrix3x3", {sizeof(Matrix3x3), "Matrix3x3"}},
	{"ViewMatrix_t", {sizeof(ViewMatrix_t), "ViewMatrix_t"}},
	{"string", {sizeof(std::string), "std::string"}},
};

namespace RbxDumper
{
	std::string Offset::StatusLabel() const {
		switch (status) {
		case OffsetStatus::Found: return "found";
		case OffsetStatus::NotFound: return "not found";
		case OffsetStatus::Placeholder: return "placeholder";
		case OffsetStatus::Derived: return "derived";
		}
		return "unknown";
	}

	std::string Offset::ConfidenceLabel() const {
		switch (confidence) {
		case OffsetConfidence::High: return "high";
		case OffsetConfidence::Medium: return "medium";
		case OffsetConfidence::Low: return "low";
		case OffsetConfidence::Unknown: return "unknown";
		}
		return "unknown";
	}

	std::string Offset::ToString() const {
		std::stringstream stream;
		if (!found && status == OffsetStatus::NotFound) {
			stream << category << "::" << name << " = <unresolved>";
		}
		else {
			stream << category << "::" << name << " = 0x" << std::hex << value << std::dec;
		}

		if (status == OffsetStatus::Placeholder) {
			stream << " [placeholder]";
		}
		else if (status == OffsetStatus::Derived) {
			stream << " [derived]";
		}

		if (IsResolved() && confidence != OffsetConfidence::High) {
			stream << " [conf:" << ConfidenceLabel() << "]";
		}

		if (flagged) {
			stream << " [FLAGGED" << (flagReason.empty() ? "" : ": " + flagReason) << "]";
		}
		return stream.str();
	}

	std::string Offset::ToHeader() const {
		std::stringstream stream;
		stream << "     inline constexpr uintptr_t " << name << " = 0x" << std::hex << value << std::dec << ";";
		const bool showConf = IsResolved() && confidence != OffsetConfidence::High;
		if (status == OffsetStatus::Placeholder || status == OffsetStatus::Derived || showConf || flagged) {
			stream << " //";
			if (status == OffsetStatus::Placeholder) stream << " placeholder";
			else if (status == OffsetStatus::Derived) stream << " derived";
			if (showConf) stream << " conf=" << ConfidenceLabel();
			if (flagged) stream << " FLAGGED" << (flagReason.empty() ? "" : ": " + flagReason);
		}
		return stream.str();
	}

	std::string Offset::ToCS() const {
		std::stringstream stream;
		stream << "     public const long " << name << " = 0x" << std::hex << value << std::dec << ";";
		const bool showConf = IsResolved() && confidence != OffsetConfidence::High;
		if (status == OffsetStatus::Placeholder || status == OffsetStatus::Derived || showConf || flagged) {
			stream << " //";
			if (status == OffsetStatus::Placeholder) stream << " placeholder";
			else if (status == OffsetStatus::Derived) stream << " derived";
			if (showConf) stream << " conf=" << ConfidenceLabel();
			if (flagged) stream << " FLAGGED" << (flagReason.empty() ? "" : ": " + flagReason);
		}
		return stream.str();
	}

	void Offset::Print() const {
		if (!found && status == OffsetStatus::NotFound) {
			Logger::Log(Logger::Level::Warning, ToString() + " (" + type + ")");
		}
		else {
			Logger::Log(Logger::Level::Offset, ToString() + " (" + type + ")");
		}
	}

	size_t OffsetList::GetTypeSize(const std::string& type) {
		auto it = typeMap.find(type);
		if (it != typeMap.end()) {
			return it->second.first;
		}
		return sizeof(uintptr_t);
	}

	size_t OffsetList::GetTypeAlignment(const std::string& type) {
		if (type == "bool" || type == "BYTE" || type == "unsigned char" || type == "uint8_t" || type == "ColorUint_8") {
			return 1;
		}
		if (type == "short" || type == "int16_t" || type == "unsigned short" || type == "uint16_t") {
			return 2;
		}
		if (type == "float" || type == "int" || type == "__int32" || type == "int32_t" ||
			type == "Vector2" || type == "Vector3" || type == "Color3" ||
			type == "UDim2" || type == "CFrame" || type == "Matrix3x3" || type == "ViewMatrix_t") {
			return 4;
		}
		return 8;
	}

	bool OffsetList::IsBitmaskCategory(const std::string& category) {
		return category == "PrimitiveFlags";
	}

	std::string OffsetList::GetStructBucket(const std::string& category, const std::string& name) {
		if (category == "Player" && name == "LocalPlayer") return "Players";
		if (category == "GuiObject" && name == "ScreenGui_Enabled") return "ScreenGui";
		if (category == "Textures") return "Textures::" + name;
		if (category == "Misc") return "Misc::" + name;
		if (category == "DataModel" && name == "ScriptContext") return "DataModelChildren";
		if (category == "DataModel" && name == "ToRenderView2") return "DataModel_RV1";
		if (category == "DataModel" && name == "ToRenderView3") return "DataModel_RV2";
		if (category == "RenderJob" && name == "RealDataModel") return "FakeDataModel_RJ";
		return category;
	}

	void OffsetList::Add(Offset offset, bool silent) {
		if (!silent) {
			offset.Print();
		}
		for (auto& existing : offsets) {
			if (existing.name == offset.name && existing.category == offset.category) {
				existing.value = offset.value;
				existing.type = offset.type;
				existing.found = offset.found;
				existing.status = offset.status;
				existing.confidence = offset.confidence;
				existing.flagged = offset.flagged;
				existing.flagReason = offset.flagReason;
				return;
			}
		}
		offsets.push_back(offset);
	}

	void OffsetList::AddSilent(std::string name, std::string category, uintptr_t value)
	{
		Offset offset(name, category, value, "unknown", OffsetStatus::Found, true);
		Add(offset, true);
	}

	void OffsetList::Add(std::string name, std::string category, uintptr_t value)
	{
		Offset offset(name, category, value, "unknown", OffsetStatus::Found, true);
		Add(offset, false);
	}

	void OffsetList::Add(std::string name, std::string category, uintptr_t value, std::string type)
	{
		Offset offset(name, category, value, type, OffsetStatus::Found, true);
		Add(offset, false);
	}

	void OffsetList::AddNotFound(std::string name, std::string category, std::string type, std::string flagReason)
	{
		Offset offset(name, category, 0, type, OffsetStatus::NotFound, false, !flagReason.empty(), flagReason);
		Add(offset, false);
	}

	void OffsetList::AddPlaceholder(std::string name, std::string category, std::string type)
	{
		Offset offset(name, category, 0, type, OffsetStatus::Placeholder, false);
		Add(offset, false);
	}

	void OffsetList::AddDerived(std::string name, std::string category, uintptr_t value, std::string type, bool found, bool flagged, std::string flagReason)
	{
		OffsetStatus st = found ? OffsetStatus::Derived : OffsetStatus::NotFound;
		Offset offset(name, category, found ? value : 0, type, st, found, flagged, flagReason);
		Add(offset, false);
	}

	void OffsetList::FlagOffset(const std::string& name, const std::string& category, const std::string& reason)
	{
		for (auto& existing : offsets) {
			if (existing.name == name && existing.category == category) {
				existing.flagged = true;
				existing.confidence = OffsetConfidence::Low;
				if (existing.flagReason.empty()) {
					existing.flagReason = reason;
				}
				else if (existing.flagReason.find(reason) == std::string::npos) {
					existing.flagReason += "; " + reason;
				}
				return;
			}
		}
	}

	void OffsetList::SetConfidence(const std::string& name, const std::string& category, OffsetConfidence confidence)
	{
		for (auto& existing : offsets) {
			if (existing.name == name && existing.category == category) {
				existing.confidence = confidence;
				return;
			}
		}
	}

	Offset OffsetList::Get(std::string name, std::string category) const {
		for (const Offset& offset : offsets) {
			if (category.empty()) {
				if (offset.name == name)
					return offset;
			}
			else {
				if (offset.name == name && offset.category == category)
					return offset;
			}
		}

		return Offset("", "", 0, "unknown", OffsetStatus::NotFound, false);
	}

	std::vector<Offset> OffsetList::GetUnresolved() const {
		std::vector<Offset> result;
		for (const auto& o : offsets) {
			if (!o.found && o.status == OffsetStatus::NotFound) {
				result.push_back(o);
			}
		}
		return result;
	}

	void OffsetList::GetCounts(size_t& outFound, size_t& outUnresolved, size_t& outPlaceholder, size_t& outDerived, size_t& outFlagged) const {
		outFound = outUnresolved = outPlaceholder = outDerived = outFlagged = 0;
		for (const auto& o : offsets) {
			switch (o.status) {
			case OffsetStatus::Found:
				if (o.found) ++outFound;
				else ++outUnresolved;
				break;
			case OffsetStatus::NotFound:
				++outUnresolved;
				break;
			case OffsetStatus::Placeholder:
				++outPlaceholder;
				break;
			case OffsetStatus::Derived:
				if (o.found) ++outDerived;
				else ++outUnresolved;
				break;
			}
			if (o.flagged) ++outFlagged;
		}
	}

	void OffsetList::GetConfidenceCounts(size_t& outHigh, size_t& outMedium, size_t& outLow) const {
		outHigh = outMedium = outLow = 0;
		for (const auto& o : offsets) {
			if (!o.IsResolved()) continue;
			switch (o.confidence) {
			case OffsetConfidence::High: ++outHigh; break;
			case OffsetConfidence::Medium: ++outMedium; break;
			case OffsetConfidence::Low:
			case OffsetConfidence::Unknown:
				++outLow;
				break;
			}
		}
	}

	void OffsetList::RunStructuralChecks(bool flagViolations) {
		std::map<std::string, std::vector<Offset*>> byBucket;

		for (auto& o : offsets) {
			if (!o.found || o.status == OffsetStatus::Placeholder) {
				continue;
			}
			if (IsBitmaskCategory(o.category)) {
				continue;
			}

			const size_t align = GetTypeAlignment(o.type);
			if (align > 1 && (o.value % align) != 0) {
				std::stringstream msg;
				msg << "[ALIGN] " << o.category << "::" << o.name
					<< " = 0x" << std::hex << o.value << std::dec
					<< " (" << o.type << ") is not " << align << "-byte aligned";
				Logger::Log(Logger::Level::Warning, msg.str());
				if (flagViolations) {
					FlagOffset(o.name, o.category, "misaligned (" + std::to_string(align) + "-byte required)");
				}
			}

			byBucket[GetStructBucket(o.category, o.name)].push_back(&o);
		}

		for (auto& [bucket, group] : byBucket) {
			if (group.size() < 2) continue;

			std::sort(group.begin(), group.end(), [](const Offset* a, const Offset* b) {
				if (a->value != b->value) return a->value < b->value;
				return a->name < b->name;
			});

			for (size_t i = 0; i < group.size(); ++i) {
				const uintptr_t aStart = group[i]->value;
				const uintptr_t aEnd = aStart + GetTypeSize(group[i]->type);

				for (size_t j = i + 1; j < group.size(); ++j) {
					const uintptr_t bStart = group[j]->value;
					if (bStart >= aEnd) break;

					const uintptr_t bEnd = bStart + GetTypeSize(group[j]->type);
					std::stringstream msg;
					msg << "[OVERLAP] " << bucket << ": "
						<< group[i]->category << "::" << group[i]->name
						<< " [0x" << std::hex << aStart << "..0x" << aEnd << ")"
						<< " overlaps "
						<< group[j]->category << "::" << group[j]->name
						<< " [0x" << bStart << "..0x" << bEnd << ")" << std::dec;
					Logger::Log(Logger::Level::Warning, msg.str());

					// Derived offsets are aliases of another slot by design (for example Instance::This,
					// ClassName and ChildrenEnd). Do not flag an overlap that involves an alias.
					const bool aliasOverlap = (group[i]->status == OffsetStatus::Derived) ||
						(group[j]->status == OffsetStatus::Derived);
					if (flagViolations && !aliasOverlap) {
						FlagOffset(group[i]->name, group[i]->category,
							"overlaps " + group[j]->category + "::" + group[j]->name);
						FlagOffset(group[j]->name, group[j]->category,
							"overlaps " + group[i]->category + "::" + group[i]->name);
					}
				}
			}
		}
	}

	void OffsetList::DumpToFile(std::string path, FileType type, bool hex) const
	{
		Logger::Log(Logger::Level::Info, "Writing offsets to path " + path + "...");

		std::ofstream out(path);
		if (!out.is_open()) {
			Logger::Log(Logger::Level::Error, "Failed to open output file: " + path);
			return;
		}
		time_t now = time(nullptr);
		tm localTime;
		localtime_s(&localTime, &now);

		std::stringstream timestamp;
		timestamp << std::setfill('0')
			<< std::setw(2) << localTime.tm_hour << ":"
			<< std::setw(2) << localTime.tm_min << " "
			<< std::setw(2) << localTime.tm_mday << "/"
			<< std::setw(2) << (localTime.tm_mon + 1) << "/"
			<< (localTime.tm_year + 1900);

		size_t foundCnt = 0, unresolvedCnt = 0, placeholderCnt = 0, derivedCnt = 0, flaggedCnt = 0;
		GetCounts(foundCnt, unresolvedCnt, placeholderCnt, derivedCnt, flaggedCnt);
		size_t highConf = 0, medConf = 0, lowConf = 0;
		GetConfidenceCounts(highConf, medConf, lowConf);
		const size_t exportedCount = foundCnt + derivedCnt;

		switch (type)
		{
		case HPP: {
			out << "#pragma once" << std::endl;
			out << "/* =============================================================" << std::endl;
			out << "/*                       theo's offsets                         " << std::endl;
			out << "/*                  https://offsets.imtheo.lol                  " << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << std::endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << std::endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << std::endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << std::endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << std::endl;
			out << "/*  Total Offsets   : " << exportedCount << " (found=" << foundCnt
				<< ", derived=" << derivedCnt << ", placeholder=" << placeholderCnt
				<< ", unresolved=" << unresolvedCnt << ", flagged=" << flaggedCnt << ")" << std::endl;
			out << "/*  Confidence      : high=" << highConf << ", medium=" << medConf << ", low=" << lowConf << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Join the discord!                                           " << std::endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << std::endl;
			out << "/* =============================================================" << std::endl;
			out << "*/" << std::endl << std::endl;

			out << "#include <cstdint>\n#include <string>" << std::endl;
			std::map<std::string, std::vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					continue;
				}
				sorted[o.category].push_back(o);
			}

			out << "namespace " << namespaceName << " {" << std::endl;
			out << "    inline std::string ClientVersion = \"" << Globals::clientVersion << "\";" << std::endl << std::endl;

			for (const auto& [cat, group] : sorted) {
				out << "    namespace " << cat << " {" << std::endl;

				std::vector<Offset> sortedGroup = group;
				std::sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.name < b.name;
					});

				for (const auto& o : sortedGroup) {
					out << "    " << o.ToHeader() << std::endl;
				}

				out << "    }" << std::endl << std::endl;
			}

			out << "}" << std::endl;
			out.close();
			break;
		}
		case STRUCTHPP: {
			out << "#pragma once" << std::endl;
			out << "/* =============================================================" << std::endl;
			out << "/*                       theo's offsets                         " << std::endl;
			out << "/*                  https://offsets.imtheo.lol                  " << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << std::endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << std::endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << std::endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << std::endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << std::endl;
			out << "/*  Total Offsets   : " << exportedCount << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Join the discord!                                           " << std::endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << std::endl;
			out << "/* =============================================================" << std::endl;
			out << "*/" << std::endl << std::endl;

			out << "#include <cstdint>\n#include <string>" << std::endl;
			std::map<std::string, std::vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found || o.status == OffsetStatus::Placeholder || IsBitmaskCategory(o.category)) {
					continue;
				}
				sorted[o.category].push_back(o);
			}

			out << "namespace Structs {" << std::endl;
			out << "    inline std::string ClientVersion = \"" << Globals::clientVersion << "\";" << std::endl << std::endl;

			for (const auto& [cat, group] : sorted) {
				out << "    struct " << cat << " {" << std::endl;

				std::vector<Offset> sortedGroup = group;
				std::sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.value < b.value;
				});

				size_t currentOffset = 0;
				int padCount = 0;

				for (const auto& o : sortedGroup) {
					if (o.value < currentOffset) {
						out << "        // skipped " << o.name << " (0x" << std::hex << o.value << std::dec << ")" << std::endl;
						continue;
					}

					if (o.value > currentOffset) {
						size_t padSize = o.value - currentOffset;
						out << "        char pad_" << std::to_string(padCount++) << "[0x" << std::hex << padSize << "];" << std::endl;
						currentOffset = o.value;
					}

					std::string typeName = o.type;
					size_t fieldSize = sizeof(uintptr_t);
					if (typeMap.find(o.type) != typeMap.end()) {
						typeName = typeMap[o.type].second;
						fieldSize = typeMap[o.type].first;
					}
					currentOffset += fieldSize;

					out << "        " << typeName << " " << o.name << "; // 0x" << std::hex << o.value << std::dec;
					if (o.status == OffsetStatus::Derived) out << " [derived]";
					if (o.flagged) out << " [FLAGGED" << (o.flagReason.empty() ? "" : ": " + o.flagReason) << "]";
					out << std::endl;
				}

				out << "    }; // sizeof = " << std::dec << currentOffset << std::endl << std::endl;
			}

			out << "}" << std::endl;
			out.close();
			break;
		}
		case CS: {
			out << "/* =============================================================" << std::endl;
			out << "/*                       theo's offsets                         " << std::endl;
			out << "/*                  https://offsets.imtheo.lol                  " << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << std::endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << std::endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << std::endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << std::endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << std::endl;
			out << "/*  Total Offsets   : " << exportedCount << " (found=" << foundCnt
				<< ", derived=" << derivedCnt << ", placeholder=" << placeholderCnt
				<< ", unresolved=" << unresolvedCnt << ", flagged=" << flaggedCnt << ")" << std::endl;
			out << "/*  Confidence      : high=" << highConf << ", medium=" << medConf << ", low=" << lowConf << std::endl;
			out << "/* -------------------------------------------------------------" << std::endl;
			out << "/*  Join the discord!                                           " << std::endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << std::endl;
			out << "/* =============================================================" << std::endl;
			out << "*/" << std::endl << std::endl;

			std::map<std::string, std::vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					continue;
				}
				sorted[o.category].push_back(o);
			}

			out << "namespace " << namespaceName << " {" << std::endl;
			out << "    public static class Info {" << std::endl;
			out << "        public static string ClientVersion = \"" << Globals::clientVersion << "\";" << std::endl;
			out << "    }" << std::endl << std::endl;

			for (const auto& [cat, group] : sorted) {
				out << "    public static class " << cat << " {" << std::endl;

				std::vector<Offset> sortedGroup = group;
				std::sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.name < b.name;
					});

				for (const auto& o : sortedGroup) {
					out << "    " << o.ToCS() << std::endl;
				}

				out << "    }" << std::endl << std::endl;
			}

			out << "}" << std::endl;
			out.close();
			break;
		}
		case JSON: {
			json offsetsJson;
			for (const auto& offsetEntry : offsets) {
				if (!offsetEntry.found && offsetEntry.status == OffsetStatus::NotFound) {
					offsetsJson[offsetEntry.category][offsetEntry.name] = nullptr;
				}
				else if (hex) {
					std::stringstream hexStream;
					hexStream << "0x" << std::hex << offsetEntry.value;
					offsetsJson[offsetEntry.category][offsetEntry.name] = hexStream.str();
				}
				else {
					offsetsJson[offsetEntry.category][offsetEntry.name] = offsetEntry.value;
				}
			}

			json orderedRoot;
			orderedRoot["Source"] = "https://offsets.imtheo.lol";
			orderedRoot["Roblox Version"] = Globals::clientVersion;
			orderedRoot["Dumper Version"] = Globals::dumperVersion;
			orderedRoot["Dumped With"] = "RbxDumperV3 (fork of RbxDumperV2)";
			orderedRoot["Dumped At"] = timestamp.str();
			orderedRoot["Source Code"] = "https://git.imtheo.lol/theo/RbxDumperV2";
			orderedRoot["Discord"] = "https://offsets.imtheo.lol/discord";
			orderedRoot["Total Offsets"] = exportedCount;
			orderedRoot["Unresolved"] = unresolvedCnt;
			orderedRoot["Placeholders"] = placeholderCnt;
			orderedRoot["Derived"] = derivedCnt;
			orderedRoot["Flagged"] = flaggedCnt;
			orderedRoot["Confidence"] = {
				{"High", highConf},
				{"Medium", medConf},
				{"Low", lowConf}
			};
			orderedRoot[namespaceName] = offsetsJson;

			out << orderedRoot.dump(4);
			out.close();
			break;
		}
		case TYPESJSON: {
			json offsetsJson;
			for (const auto& offsetEntry : offsets) {
				offsetsJson[offsetEntry.category][offsetEntry.name] = offsetEntry.type;
			}

			json orderedRoot;
			orderedRoot["Source"] = "https://offsets.imtheo.lol";
			orderedRoot["Roblox Version"] = Globals::clientVersion;
			orderedRoot["Dumper Version"] = Globals::dumperVersion;
			orderedRoot["Dumped With"] = "RbxDumperV3 (fork of RbxDumperV2)";
			orderedRoot["Dumped At"] = timestamp.str();
			orderedRoot["Source Code"] = "https://git.imtheo.lol/theo/RbxDumperV2";
			orderedRoot["Discord"] = "https://offsets.imtheo.lol/discord";
			orderedRoot["Types"] = offsetsJson;

			out << orderedRoot.dump(4);
			out.close();
			break;
		}
		case TXT: {
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					continue;
				}
				out << o.ToString() << std::endl;
			}

			out.close();
			break;
		}
		case UNRESOLVEDTXT: {
			out << "# RbxDumperV3 (" << Globals::dumperVersion << ") - Unresolved Offsets" << std::endl;
			out << "# Roblox Version: " << Globals::clientVersion << std::endl;
			out << "# Count: " << unresolvedCnt << std::endl << std::endl;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					out << o.category << "::" << o.name << " (" << o.type << ")";
					if (!o.flagReason.empty()) {
						out << " - " << o.flagReason;
					}
					out << std::endl;
				}
			}
			out.close();
			break;
		}
		}

		Logger::Log(Logger::Level::Success, "Offsets written to " + path + " successfully.");
	}
}
