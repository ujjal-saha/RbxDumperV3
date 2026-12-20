#include "../globals.h"
#include <algorithm>
#include <map>

unordered_map<string, pair<size_t, string>> typeMap = {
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
	string Offset::StatusLabel() const {
		switch (status) {
		case OffsetStatus::Found: return "found";
		case OffsetStatus::NotFound: return "not found";
		case OffsetStatus::Placeholder: return "placeholder";
		case OffsetStatus::Derived: return "derived";
		}
		return "unknown";
	}

	string Offset::ToString() const {
		stringstream stream;
		if (!found && status == OffsetStatus::NotFound) {
			stream << catagory << "::" << name << " = <unresolved>";
		}
		else {
			stream << catagory << "::" << name << " = 0x" << hex << value << dec;
		}

		if (status == OffsetStatus::Placeholder) {
			stream << " [placeholder]";
		}
		else if (status == OffsetStatus::Derived) {
			stream << " [derived]";
		}

		if (flagged) {
			stream << " [FLAGGED" << (flagReason.empty() ? "" : ": " + flagReason) << "]";
		}
		return stream.str();
	}

	string Offset::ToHeader() const {
		stringstream stream;
		stream << "     inline constexpr uintptr_t " << name << " = 0x" << hex << value << dec << ";";
		if (status == OffsetStatus::Placeholder || status == OffsetStatus::Derived || flagged) {
			stream << " //";
			if (status == OffsetStatus::Placeholder) stream << " placeholder";
			else if (status == OffsetStatus::Derived) stream << " derived";
			if (flagged) stream << " FLAGGED" << (flagReason.empty() ? "" : ": " + flagReason);
		}
		return stream.str();
	}

	string Offset::ToCS() const {
		stringstream stream;
		stream << "     public const long " << name << " = 0x" << hex << value << dec << ";";
		if (status == OffsetStatus::Placeholder || status == OffsetStatus::Derived || flagged) {
			stream << " //";
			if (status == OffsetStatus::Placeholder) stream << " placeholder";
			else if (status == OffsetStatus::Derived) stream << " derived";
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

	size_t OffsetList::GetTypeSize(const string& type) {
		auto it = typeMap.find(type);
		if (it != typeMap.end()) {
			return it->second.first;
		}
		return sizeof(uintptr_t);
	}

	size_t OffsetList::GetTypeAlignment(const string& type) {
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

	bool OffsetList::IsBitmaskCategory(const string& catagory) {
		return catagory == "PrimitiveFlags";
	}

	string OffsetList::GetStructBucket(const string& catagory, const string& name) {
		if (catagory == "Player" && name == "LocalPlayer") return "Players";
		if (catagory == "GuiObject" && name == "ScreenGui_Enabled") return "ScreenGui";
		if (catagory == "Textures") return "Textures::" + name;
		if (catagory == "Misc") return "Misc::" + name;
		if (catagory == "DataModel" && name == "ScriptContext") return "DataModelChildren";
		if (catagory == "DataModel" && name == "ToRenderView2") return "DataModel_RV1";
		if (catagory == "DataModel" && name == "ToRenderView3") return "DataModel_RV2";
		if (catagory == "RenderJob" && name == "RealDataModel") return "FakeDataModel_RJ";
		return catagory;
	}

	void OffsetList::Add(Offset offset, bool silent) {
		if (!silent) {
			offset.Print();
		}
		for (auto& existing : offsets) {
			if (existing.name == offset.name && existing.catagory == offset.catagory) {
				existing.value = offset.value;
				existing.type = offset.type;
				existing.found = offset.found;
				existing.status = offset.status;
				existing.flagged = offset.flagged;
				existing.flagReason = offset.flagReason;
				return;
			}
		}
		offsets.push_back(offset);
	}

	void OffsetList::AddSilent(string name, string catagory, uintptr_t value)
	{
		Offset offset(name, catagory, value, "unknown", OffsetStatus::Found, true);
		Add(offset, true);
	}

	void OffsetList::Add(string name, string catagory, uintptr_t value)
	{
		Offset offset(name, catagory, value, "unknown", OffsetStatus::Found, true);
		Add(offset, false);
	}

	void OffsetList::Add(string name, string catagory, uintptr_t value, string type)
	{
		Offset offset(name, catagory, value, type, OffsetStatus::Found, true);
		Add(offset, false);
	}

	void OffsetList::AddNotFound(string name, string catagory, string type, string flagReason)
	{
		Offset offset(name, catagory, 0, type, OffsetStatus::NotFound, false, !flagReason.empty(), flagReason);
		Add(offset, false);
	}

	void OffsetList::AddPlaceholder(string name, string catagory, string type)
	{
		Offset offset(name, catagory, 0, type, OffsetStatus::Placeholder, false);
		Add(offset, false);
	}

	void OffsetList::AddDerived(string name, string catagory, uintptr_t value, string type, bool found, bool flagged, string flagReason)
	{
		OffsetStatus st = found ? OffsetStatus::Derived : OffsetStatus::NotFound;
		Offset offset(name, catagory, found ? value : 0, type, st, found, flagged, flagReason);
		Add(offset, false);
	}

	void OffsetList::FlagOffset(const string& name, const string& catagory, const string& reason)
	{
		for (auto& existing : offsets) {
			if (existing.name == name && existing.catagory == catagory) {
				existing.flagged = true;
				if (existing.flagReason.empty()) {
					existing.flagReason = reason;
				}
				else if (existing.flagReason.find(reason) == string::npos) {
					existing.flagReason += "; " + reason;
				}
				return;
			}
		}
	}

	Offset OffsetList::Get(string name, string catagory) const {
		for (const Offset& offset : offsets) {
			if (catagory.empty()) {
				if (offset.name == name)
					return offset;
			}
			else {
				if (offset.name == name && offset.catagory == catagory)
					return offset;
			}
		}

		return Offset("", "", 0, "unknown", OffsetStatus::NotFound, false);
	}

	vector<Offset> OffsetList::GetUnresolved() const {
		vector<Offset> result;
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

	void OffsetList::RunStructuralChecks(bool flagViolations) {
		map<string, vector<Offset*>> byBucket;

		for (auto& o : offsets) {
			if (!o.found || o.status == OffsetStatus::Placeholder) {
				continue;
			}
			if (IsBitmaskCategory(o.catagory)) {
				continue;
			}

			const size_t align = GetTypeAlignment(o.type);
			if (align > 1 && (o.value % align) != 0) {
				stringstream msg;
				msg << "[ALIGN] " << o.catagory << "::" << o.name
					<< " = 0x" << hex << o.value << dec
					<< " (" << o.type << ") is not " << align << "-byte aligned";
				Logger::Log(Logger::Level::Warning, msg.str());
				if (flagViolations) {
					FlagOffset(o.name, o.catagory, "misaligned (" + to_string(align) + "-byte required)");
				}
			}

			byBucket[GetStructBucket(o.catagory, o.name)].push_back(&o);
		}

		for (auto& [bucket, group] : byBucket) {
			if (group.size() < 2) continue;

			sort(group.begin(), group.end(), [](const Offset* a, const Offset* b) {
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
					stringstream msg;
					msg << "[OVERLAP] " << bucket << ": "
						<< group[i]->catagory << "::" << group[i]->name
						<< " [0x" << hex << aStart << "..0x" << aEnd << ")"
						<< " overlaps "
						<< group[j]->catagory << "::" << group[j]->name
						<< " [0x" << bStart << "..0x" << bEnd << ")" << dec;
					Logger::Log(Logger::Level::Warning, msg.str());

					if (flagViolations) {
						FlagOffset(group[i]->name, group[i]->catagory,
							"overlaps " + group[j]->catagory + "::" + group[j]->name);
						FlagOffset(group[j]->name, group[j]->catagory,
							"overlaps " + group[i]->catagory + "::" + group[i]->name);
					}
				}
			}
		}
	}

	void OffsetList::DumpToFile(string path, FileType type, bool hex) const
	{
		Logger::Log(Logger::Level::Info, "Writing offsets to path " + path + "...");

		ofstream out(path);
		if (!out.is_open()) {
			Logger::Log(Logger::Level::Error, "Failed to open output file: " + path);
			return;
		}
		time_t now = time(nullptr);
		tm localTime;
		localtime_s(&localTime, &now);

		stringstream timestamp;
		timestamp << setfill('0')
			<< setw(2) << localTime.tm_hour << ":"
			<< setw(2) << localTime.tm_min << " "
			<< setw(2) << localTime.tm_mday << "/"
			<< setw(2) << (localTime.tm_mon + 1) << "/"
			<< (localTime.tm_year + 1900);

		size_t foundCnt = 0, unresolvedCnt = 0, placeholderCnt = 0, derivedCnt = 0, flaggedCnt = 0;
		GetCounts(foundCnt, unresolvedCnt, placeholderCnt, derivedCnt, flaggedCnt);
		const size_t exportedCount = foundCnt + derivedCnt;

		switch (type)
		{
		case HPP: {
			out << "#pragma once" << endl;
			out << "/* =============================================================" << endl;
			out << "/*                       theo's offsets                         " << endl;
			out << "/*                  https://offsets.imtheo.lol                  " << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << endl;
			out << "/*  Total Offsets   : " << exportedCount << " (found=" << foundCnt
				<< ", derived=" << derivedCnt << ", placeholder=" << placeholderCnt
				<< ", unresolved=" << unresolvedCnt << ", flagged=" << flaggedCnt << ")" << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Join the discord!                                           " << endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << endl;
			out << "/* =============================================================" << endl;
			out << "*/" << endl << endl;

			out << "#include <cstdint>\n#include <string>" << endl;
			map<string, vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					continue;
				}
				sorted[o.catagory].push_back(o);
			}

			out << "namespace " << namespaceName << " {" << endl;
			out << "    inline std::string ClientVersion = \"" << Globals::clientVersion << "\";" << endl << endl;

			for (const auto& [cat, group] : sorted) {
				out << "    namespace " << cat << " {" << endl;

				vector<Offset> sortedGroup = group;
				sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.name < b.name;
					});

				for (const auto& o : sortedGroup) {
					out << "    " << o.ToHeader() << endl;
				}

				out << "    }" << endl << endl;
			}

			out << "}" << endl;
			out.close();
			break;
		}
		case STRUCTHPP: {
			out << "#pragma once" << endl;
			out << "/* =============================================================" << endl;
			out << "/*                       theo's offsets                         " << endl;
			out << "/*                  https://offsets.imtheo.lol                  " << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << endl;
			out << "/*  Total Offsets   : " << exportedCount << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Join the discord!                                           " << endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << endl;
			out << "/* =============================================================" << endl;
			out << "*/" << endl << endl;

			out << "#include <cstdint>\n#include <string>" << endl;
			map<string, vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found || o.status == OffsetStatus::Placeholder || IsBitmaskCategory(o.catagory)) {
					continue;
				}
				sorted[o.catagory].push_back(o);
			}

			out << "namespace Structs {" << endl;
			out << "    inline std::string ClientVersion = \"" << Globals::clientVersion << "\";" << endl << endl;

			for (const auto& [cat, group] : sorted) {
				out << "    struct " << cat << " {" << endl;

				std::vector<Offset> sortedGroup = group;
				std::sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.value < b.value;
				});

				size_t currentOffset = 0;
				int padCount = 0;

				for (const auto& o : sortedGroup) {
					if (o.value < currentOffset) {
						out << "        // skipped " << o.name << " (0x" << std::hex << o.value << std::dec << ")" << endl;
						continue;
					}

					if (o.value > currentOffset) {
						size_t padSize = o.value - currentOffset;
						out << "        char pad_" << std::to_string(padCount++) << "[0x" << std::hex << padSize << "];" << endl;
						currentOffset = o.value;
					}

					string typeName = o.type;
					size_t fieldSize = sizeof(uintptr_t);
					if (typeMap.find(o.type) != typeMap.end()) {
						typeName = typeMap[o.type].second;
						fieldSize = typeMap[o.type].first;
					}
					currentOffset += fieldSize;

					out << "        " << typeName << " " << o.name << "; // 0x" << std::hex << o.value << std::dec;
					if (o.status == OffsetStatus::Derived) out << " [derived]";
					if (o.flagged) out << " [FLAGGED" << (o.flagReason.empty() ? "" : ": " + o.flagReason) << "]";
					out << endl;
				}

				out << "    }; // sizeof = " << std::dec << currentOffset << endl << endl;
			}

			out << "}" << endl;
			out.close();
			break;
		}
		case CS: {
			out << "/* =============================================================" << endl;
			out << "/*                       theo's offsets                         " << endl;
			out << "/*                  https://offsets.imtheo.lol                  " << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         " << endl;
			out << "/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   " << endl;
			out << "/*  Roblox Version  : " << Globals::clientVersion << endl;
			out << "/*  Dumper Version  : " << Globals::dumperVersion << endl;
			out << "/*  Dumped At       : " << timestamp.str() << " (GMT)" << endl;
			out << "/*  Total Offsets   : " << exportedCount << " (found=" << foundCnt
				<< ", derived=" << derivedCnt << ", placeholder=" << placeholderCnt
				<< ", unresolved=" << unresolvedCnt << ", flagged=" << flaggedCnt << ")" << endl;
			out << "/* -------------------------------------------------------------" << endl;
			out << "/*  Join the discord!                                           " << endl;
			out << "/*  https://offsets.imtheo.lol/discord                          " << endl;
			out << "/* =============================================================" << endl;
			out << "*/" << endl << endl;

			map<string, vector<Offset>> sorted;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					continue;
				}
				sorted[o.catagory].push_back(o);
			}

			out << "namespace " << namespaceName << " {" << endl;
			out << "    public static class Info {" << endl;
			out << "        public static string ClientVersion = \"" << Globals::clientVersion << "\";" << endl;
			out << "    }" << endl << endl;

			for (const auto& [cat, group] : sorted) {
				out << "    public static class " << cat << " {" << endl;

				vector<Offset> sortedGroup = group;
				sort(sortedGroup.begin(), sortedGroup.end(), [](const Offset& a, const Offset& b) {
					return a.name < b.name;
					});

				for (const auto& o : sortedGroup) {
					out << "    " << o.ToCS() << endl;
				}

				out << "    }" << endl << endl;
			}

			out << "}" << endl;
			out.close();
			break;
		}
		case JSON: {
			json offsetsJson;
			for (const auto& offsetEntry : offsets) {
				if (!offsetEntry.found && offsetEntry.status == OffsetStatus::NotFound) {
					offsetsJson[offsetEntry.catagory][offsetEntry.name] = nullptr;
				}
				else if (hex) {
					stringstream hexStream;
					hexStream << "0x" << std::hex << offsetEntry.value;
					offsetsJson[offsetEntry.catagory][offsetEntry.name] = hexStream.str();
				}
				else {
					offsetsJson[offsetEntry.catagory][offsetEntry.name] = offsetEntry.value;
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
			orderedRoot[namespaceName] = offsetsJson;

			out << orderedRoot.dump(4);
			out.close();
			break;
		}
		case TYPESJSON: {
			json offsetsJson;
			for (const auto& offsetEntry : offsets) {
				offsetsJson[offsetEntry.catagory][offsetEntry.name] = offsetEntry.type;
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
				out << o.ToString() << endl;
			}

			out.close();
			break;
		}
		case UNRESOLVEDTXT: {
			out << "# RbxDumperV3 (" << Globals::dumperVersion << ") - Unresolved Offsets" << endl;
			out << "# Roblox Version: " << Globals::clientVersion << endl;
			out << "# Count: " << unresolvedCnt << endl << endl;
			for (const auto& o : offsets) {
				if (!o.found && o.status == OffsetStatus::NotFound) {
					out << o.catagory << "::" << o.name << " (" << o.type << ")";
					if (!o.flagReason.empty()) {
						out << " - " << o.flagReason;
					}
					out << endl;
				}
			}
			out.close();
			break;
		}
		}

		Logger::Log(Logger::Level::Success, "Offsets written to " + path + " successfully.");
	}
}
