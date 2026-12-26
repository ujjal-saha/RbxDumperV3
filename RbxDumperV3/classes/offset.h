#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace RbxDumper
{
	enum class OffsetStatus {
		Found,
		NotFound,
		Placeholder,
		Derived
	};

	enum class OffsetConfidence {
		Unknown,
		Low,
		Medium,
		High
	};

	class Offset
	{
	public:
		std::string name;
		std::string category;
		std::string type;
		uintptr_t value;
		bool found = false;
		OffsetStatus status = OffsetStatus::NotFound;
		OffsetConfidence confidence = OffsetConfidence::Unknown;
		bool flagged = false;
		std::string flagReason;

		Offset(std::string name, std::string category, uintptr_t value,
			std::string type = "unknown",
			OffsetStatus status = OffsetStatus::Found,
			bool found = true,
			bool flagged = false,
			std::string flagReason = "",
			OffsetConfidence confidence = OffsetConfidence::Unknown)
		{
			this->name = name;
			this->category = category;
			this->value = value;
			this->type = type;
			this->status = status;
			this->found = found;
			this->flagged = flagged;
			this->flagReason = flagReason;
			if (confidence != OffsetConfidence::Unknown) {
				this->confidence = confidence;
			}
			else if (!found || status == OffsetStatus::NotFound || status == OffsetStatus::Placeholder) {
				this->confidence = OffsetConfidence::Low;
			}
			else if (flagged) {
				this->confidence = OffsetConfidence::Low;
			}
			else {
				this->confidence = OffsetConfidence::High;
			}
		}

		bool IsResolved() const { return found && status != OffsetStatus::Placeholder; }
		std::string StatusLabel() const;
		std::string ConfidenceLabel() const;
		std::string ToString() const;
		std::string ToHeader() const;
		std::string ToCS() const;
		void Print() const;

		std::string toString() const { return ToString(); }
		std::string toHeader() const { return ToHeader(); }
		std::string toCS() const { return ToCS(); }
		void print() const { Print(); }
	};

	enum FileType {
		HPP,
		CS,
		JSON,
		TXT,
		TYPESJSON,
		STRUCTHPP,
		UNRESOLVEDTXT
	};

	class OffsetList
	{
	public:
		std::string namespaceName;
		std::vector<Offset> offsets;

		static size_t GetTypeSize(const std::string& type);
		static size_t GetTypeAlignment(const std::string& type);
		static std::string GetStructBucket(const std::string& category, const std::string& name);
		static bool IsBitmaskCategory(const std::string& category);

		void Add(Offset offset, bool silent = false);
		void Add(std::string name, std::string category, uintptr_t value);
		void Add(std::string name, std::string category, uintptr_t value, std::string type);
		void AddSilent(std::string name, std::string category, uintptr_t value);
		void AddNotFound(std::string name, std::string category, std::string type = "unknown", std::string flagReason = "");
		void AddPlaceholder(std::string name, std::string category, std::string type = "unknown");
		void AddDerived(std::string name, std::string category, uintptr_t value, std::string type = "unknown", bool found = true, bool flagged = false, std::string flagReason = "");
		void FlagOffset(const std::string& name, const std::string& category, const std::string& reason);
		void SetConfidence(const std::string& name, const std::string& category, OffsetConfidence confidence);
		Offset Get(std::string name, std::string category = "") const;

		std::vector<Offset> GetUnresolved() const;
		void GetCounts(size_t& outFound, size_t& outUnresolved, size_t& outPlaceholder, size_t& outDerived, size_t& outFlagged) const;
		void GetConfidenceCounts(size_t& outHigh, size_t& outMedium, size_t& outLow) const;
		void RunStructuralChecks(bool flagViolations = true);

		void DumpToFile(std::string path, FileType type, bool hex = true) const;

		void add(Offset offset, bool silent = false) { Add(offset, silent); }
		void add(std::string name, std::string category, uintptr_t value) { Add(name, category, value); }
		void add(std::string name, std::string category, uintptr_t value, std::string type) { Add(name, category, value, type); }
		void addSilent(std::string name, std::string category, uintptr_t value) { AddSilent(name, category, value); }
		Offset get(std::string name, std::string category = "") const { return Get(name, category); }
		void dumpToFile(std::string path, FileType type, bool hex = true) const { DumpToFile(path, type, hex); }

		OffsetList(std::string namespaceName) {
			this->namespaceName = namespaceName;
		}
	};
}
