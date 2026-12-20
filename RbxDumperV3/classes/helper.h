#pragma once
#include <cmath>
#include <cstdio>
#include <sstream>
#include <type_traits>

template<typename T>
class BasicScanConfig {
public:
	string name;
	string catagory;

	vector<uintptr_t> targetInstances;
	vector<T> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x0;

	bool doubleRead = false;
	float elipson = 0.001f;
	vector<string> targetNames;

	BasicScanConfig(
		string name,
		string catagory,
		vector<uintptr_t> targetInstances,
		vector<T> expectedValues,
		uintptr_t start = 0x0,
		uintptr_t end = 0x1000,
		uintptr_t step = 0x0,
		bool doubleRead = false,
		float elipson = 0.001f,
		vector<string> targetNames = {}
	) {
		this->name = name;
		this->catagory = catagory;
		this->targetInstances = targetInstances;
		this->expectedValues = expectedValues;
		this->start = start;
		this->end = end;
		this->step = step;
		this->doubleRead = doubleRead;
		this->elipson = elipson;
		this->targetNames = targetNames;
	}
};

class RTTIScanConfig {
public:
	string name;
	string catagory;
	string type;

	vector<uintptr_t> targetInstances;
	vector<string> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x0;
	vector<string> targetNames;

	RTTIScanConfig(
		string name,
		string catagory,
		vector<uintptr_t> targetInstances,
		vector<string> expectedValues,
		string type = "unknown",
		uintptr_t start = 0x0,
		uintptr_t end = 0x1000,
		uintptr_t step = 0x0,
		vector<string> targetNames = {}
	) {
		this->name = name;
		this->catagory = catagory;
		this->targetInstances = targetInstances;
		this->expectedValues = expectedValues;
		this->start = start;
		this->end = end;
		this->step = step;
		this->type = type;
		this->targetNames = targetNames;
	}
};

namespace Helper {
	inline string NormalizeTypeName(const string& input)
	{
		string result = input;

		if (result.rfind("struct ", 0) == 0)
			result.erase(0, 7);

		if (result.rfind("class ", 0) == 0)
			result.erase(0, 6);

		size_t pos = result.find("std::basic_string");
		if (pos != string::npos)
			result = "string";

		return result;
	}

	template<typename T>
	inline bool MatchesExpected(const T& actual, const T& expected, float epsilon)
	{
		if constexpr (is_floating_point_v<T>) {
			return std::isfinite(actual) && std::isfinite(expected) && std::abs(actual - expected) <= epsilon;
		}
		else if constexpr (is_same_v<T, Vector2> || is_same_v<T, Vector3> || is_same_v<T, Color3> ||
			is_same_v<T, CFrame> || is_same_v<T, UDim2> || is_same_v<T, ViewMatrix_t>) {
			return actual.Equals(expected, epsilon);
		}
		else {
			return actual == expected;
		}
	}

	// When true, a bool/byte/near-zero scan with several matches is reported as not found.
	// When false (default), the first match is kept and flagged as ambiguous, as upstream did.
	// The 2026-12-20 run with true dropped 35 offsets that the earlier run had found
	// (for example the 0x98 Enabled flag shared by all post-processing effects).
	inline constexpr bool kRejectAmbiguousLowEntropy = false;

	template<typename T>
	inline bool IsLowEntropyScan(const vector<T>& expectedValues, float epsilon)
	{
		if constexpr (is_same_v<T, bool> || is_same_v<T, uint8_t> || is_same_v<T, int8_t> || is_same_v<T, char>) {
			return true;
		}
		else if constexpr (is_integral_v<T>) {
			for (const auto& v : expectedValues) {
				if (v < -16 || v > 16) return false;
			}
			return true;
		}
		else if constexpr (is_floating_point_v<T>) {
			const double nearZeroThresh = (std::max)(0.05, static_cast<double>(epsilon) * 2.0);
			for (const auto& v : expectedValues) {
				if (std::abs(static_cast<double>(v)) > nearZeroThresh) return false;
			}
			return true;
		}
		else if constexpr (is_same_v<T, Vector2>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.x) > 0.05f || std::abs(v.y) > 0.05f) return false;
			}
			return true;
		}
		else if constexpr (is_same_v<T, Vector3>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.x) > 0.05f || std::abs(v.y) > 0.05f || std::abs(v.z) > 0.05f) return false;
			}
			return true;
		}
		else if constexpr (is_same_v<T, Color3>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.r) > 0.05f || std::abs(v.g) > 0.05f || std::abs(v.b) > 0.05f) return false;
			}
			return true;
		}
		else {
			return false;
		}
	}

	inline string FormatOffsetList(const vector<uintptr_t>& offsets)
	{
		std::ostringstream oss;
		for (size_t i = 0; i < offsets.size(); ++i) {
			if (i > 0) oss << ", ";
			oss << "0x" << std::hex << offsets[i];
		}
		return oss.str();
	}

	template<typename T>
	inline RbxDumper::Offset DoBasicScan(BasicScanConfig<T> config)
	{
		string typeString = NormalizeTypeName(typeid(T).name());
		constexpr uintptr_t requiredAlign = alignof(T);
		uintptr_t step = (config.step == 0) ? requiredAlign : config.step;
		if (step < requiredAlign) {
			step = requiredAlign;
		}

		if (config.targetInstances.empty() || config.targetInstances.size() != config.expectedValues.size() || step == 0) {
			Logger::Log(Logger::Level::Warning, "Invalid scan config for " + config.catagory + "::" + config.name);
			RbxDumper::Offset offset(config.name, config.catagory, 0, typeString, RbxDumper::OffsetStatus::NotFound, false);
			Globals::offsets.add(offset);
			return offset;
		}

		for (size_t idx = 0; idx < config.targetInstances.size(); ++idx) {
			uintptr_t inst = config.targetInstances[idx];
			if (!Mem::IsValid(inst)) {
				const string varName = (idx < config.targetNames.size() && !config.targetNames[idx].empty())
					? config.targetNames[idx]
					: ("targetInstances[" + to_string(idx) + "]");
				std::ostringstream msg;
				msg << "Invalid target instance at index " << idx
					<< " (variable=" << varName << ", addr=0x" << std::hex << inst << std::dec << ")"
					<< " for " << config.catagory << "::" << config.name;
				Logger::Log(Logger::Level::Warning, msg.str());
				RbxDumper::Offset offset(config.name, config.catagory, 0, typeString, RbxDumper::OffsetStatus::NotFound, false);
				Globals::offsets.add(offset);
				return offset;
			}
		}

		const string myBucket = RbxDumper::OffsetList::GetStructBucket(config.catagory, config.name);
		const size_t mySize = RbxDumper::OffsetList::GetTypeSize(typeString);
		const uintptr_t alignedStart = (config.start + requiredAlign - 1) & ~(requiredAlign - 1);

		vector<uintptr_t> candidates;
		vector<string> excludedCollisions;

		for (uintptr_t i = alignedStart; i < config.end; i += step) {
			if ((i % requiredAlign) != 0) {
				continue;
			}

			bool allMatch = true;

			for (size_t j = 0; j < config.targetInstances.size(); j++) {
				uintptr_t addressToCheck = config.targetInstances[j] + i;
				T valueAtAddress{};

				if constexpr (is_same_v<T, string>)
				{
					if (config.doubleRead) {
						uintptr_t firstRead = 0;
						if (!Mem::ReadChecked<uintptr_t>(addressToCheck, firstRead) || !Mem::IsValid(firstRead)) {
							allMatch = false;
							break;
						}
						addressToCheck = firstRead;
					}

					if (!Mem::ReadStringChecked(addressToCheck, valueAtAddress)) {
						allMatch = false;
						break;
					}
				}
				else {
					if (!Mem::ReadChecked<T>(addressToCheck, valueAtAddress)) {
						allMatch = false;
						break;
					}
				}

				if (!MatchesExpected<T>(valueAtAddress, static_cast<T>(config.expectedValues[j]), config.elipson)) {
					allMatch = false;
					break;
				}
			}

			if (!allMatch) {
				continue;
			}

			// Exclude overlap with already-found offsets in the same struct bucket.
			bool overlapsExisting = false;
			for (const auto& existing : Globals::offsets.offsets) {
				if (!existing.found || existing.status == RbxDumper::OffsetStatus::Placeholder) continue;
				if (existing.name == config.name && existing.catagory == config.catagory) continue;
				if (RbxDumper::OffsetList::IsBitmaskCategory(existing.catagory)) continue;
				if (RbxDumper::OffsetList::GetStructBucket(existing.catagory, existing.name) != myBucket) continue;

				const uintptr_t exStart = existing.value;
				const uintptr_t exEnd = exStart + RbxDumper::OffsetList::GetTypeSize(existing.type);
				if (i < exEnd && (i + mySize) > exStart) {
					overlapsExisting = true;
					std::ostringstream msg;
					msg << "[OVERLAP-SKIP] Excluded candidate 0x" << std::hex << i
						<< " for " << config.catagory << "::" << config.name
						<< " (overlaps " << existing.catagory << "::" << existing.name
						<< " [0x" << exStart << "..0x" << exEnd << "))";
					Logger::Log(Logger::Level::Warning, msg.str());
					excludedCollisions.push_back(existing.catagory + "::" + existing.name + "@0x" + FormatOffsetList({ existing.value }).substr(2));
					if (i == exStart && existing.type == typeString) {
						Globals::offsets.FlagOffset(existing.name, existing.catagory,
							"scan pattern collision with " + config.catagory + "::" + config.name);
					}
					break;
				}
			}

			if (!overlapsExisting) {
				candidates.push_back(i);
			}
		}

		if (candidates.empty()) {
			Logger::Log(Logger::Level::Warning, "No offset found for " + config.catagory + "::" + config.name);
			string reason = excludedCollisions.empty() ? "" : ("all candidates overlapped (" + excludedCollisions[0] + ")");
			RbxDumper::Offset offset(config.name, config.catagory, 0, typeString, RbxDumper::OffsetStatus::NotFound, false, !reason.empty(), reason);
			Globals::offsets.add(offset);
			return offset;
		}

		if (candidates.size() == 1) {
			RbxDumper::Offset offset(config.name, config.catagory, candidates[0], typeString, RbxDumper::OffsetStatus::Found, true);
			Globals::offsets.add(offset);
			return offset;
		}

		const string candList = FormatOffsetList(candidates);
		if (kRejectAmbiguousLowEntropy && IsLowEntropyScan(config.expectedValues, config.elipson)) {
			Logger::Log(Logger::Level::Warning,
				"[AMBIGUOUS] Rejecting low-entropy scan for " + config.catagory + "::" + config.name +
				" (" + to_string(candidates.size()) + " candidates: " + candList + ")");
			RbxDumper::Offset offset(
				config.name,
				config.catagory,
				0,
				typeString,
				RbxDumper::OffsetStatus::NotFound,
				false,
				true,
				"ambiguous low-entropy scan (" + to_string(candidates.size()) + " candidates)"
			);
			Globals::offsets.add(offset);
			return offset;
		}

		Logger::Log(Logger::Level::Warning,
			"[AMBIGUOUS] Multiple matches for " + config.catagory + "::" + config.name +
			" (" + to_string(candidates.size()) + " candidates: " + candList + "); taking first");
		RbxDumper::Offset offset(
			config.name,
			config.catagory,
			candidates[0],
			typeString,
			RbxDumper::OffsetStatus::Found,
			true,
			true,
			"ambiguous (" + to_string(candidates.size()) + " candidates)"
		);
		Globals::offsets.add(offset);
		return offset;
	}

	RbxDumper::Offset DoRTTIScan(RTTIScanConfig config);

	// Diagnostics only: log candidate offsets, never write into Globals::offsets.
	void LogSizeCandidates(const std::string& label, uintptr_t base, float width, float height);
	void LogVec3Candidates(const std::string& label, uintptr_t base, float x, float y, float z, float tolX, float tolY, float tolZ);

	std::vector<uintptr_t> ScanStringRuntime(const std::string& target, uintptr_t maxScanSize = 0);
	std::vector<uintptr_t> ScanXrefsRuntime(uintptr_t targetAddress, uintptr_t maxScanSize = 0);
	std::vector<Dissasembler::Instruction> DisassembleRuntime(uintptr_t address, size_t size, size_t bytesAbove = 0);
	std::vector<Dissasembler::Instruction> FindStringRuntime(const std::string& targetString, size_t bytesAbove = 100, size_t bytesTotal = 200);
}
