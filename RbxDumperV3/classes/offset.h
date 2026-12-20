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

	class Offset
	{
	public:
		string name;
		string catagory;
		string type;
		uintptr_t value;
		bool found = false;
		OffsetStatus status = OffsetStatus::NotFound;
		bool flagged = false;
		string flagReason;

		Offset(string name, string catagory, uintptr_t value,
			string type = "unknown",
			OffsetStatus status = OffsetStatus::Found,
			bool found = true,
			bool flagged = false,
			string flagReason = "")
		{
			this->name = name;
			this->catagory = catagory;
			this->value = value;
			this->type = type;
			this->status = status;
			this->found = found;
			this->flagged = flagged;
			this->flagReason = flagReason;
		}

		bool IsResolved() const { return found && status != OffsetStatus::Placeholder; }
		string StatusLabel() const;
		string ToString() const;
		string ToHeader() const;
		string ToCS() const;
		void Print() const;

		string toString() const { return ToString(); }
		string toHeader() const { return ToHeader(); }
		string toCS() const { return ToCS(); }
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
		string namespaceName;
		vector<Offset> offsets;

		static size_t GetTypeSize(const string& type);
		static size_t GetTypeAlignment(const string& type);
		static string GetStructBucket(const string& catagory, const string& name);
		static bool IsBitmaskCategory(const string& catagory);

		void Add(Offset offset, bool silent = false);
		void Add(string name, string catagory, uintptr_t value);
		void Add(string name, string catagory, uintptr_t value, string type);
		void AddSilent(string name, string catagory, uintptr_t value);
		void AddNotFound(string name, string catagory, string type = "unknown", string flagReason = "");
		void AddPlaceholder(string name, string catagory, string type = "unknown");
		void AddDerived(string name, string catagory, uintptr_t value, string type = "unknown", bool found = true, bool flagged = false, string flagReason = "");
		void FlagOffset(const string& name, const string& catagory, const string& reason);
		Offset Get(string name, string catagory = "") const;

		vector<Offset> GetUnresolved() const;
		void GetCounts(size_t& outFound, size_t& outUnresolved, size_t& outPlaceholder, size_t& outDerived, size_t& outFlagged) const;
		void RunStructuralChecks(bool flagViolations = true);

		void DumpToFile(string path, FileType type, bool hex = true) const;

		void add(Offset offset, bool silent = false) { Add(offset, silent); }
		void add(string name, string catagory, uintptr_t value) { Add(name, catagory, value); }
		void add(string name, string catagory, uintptr_t value, string type) { Add(name, catagory, value, type); }
		void addSilent(string name, string catagory, uintptr_t value) { AddSilent(name, catagory, value); }
		Offset get(string name, string catagory = "") const { return Get(name, catagory); }
		void dumpToFile(string path, FileType type, bool hex = true) const { DumpToFile(path, type, hex); }

		OffsetList(string namespaceName) {
			this->namespaceName = namespaceName;
		}
	};
}
