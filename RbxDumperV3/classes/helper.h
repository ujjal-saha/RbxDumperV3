#pragma once
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <sstream>
#include <type_traits>

template<typename T>
class BasicScanConfig {
public:
	std::string name;
	std::string category;

	std::vector<uintptr_t> targetInstances;
	std::vector<T> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x0;

	bool doubleRead = false;
	float epsilon = 0.001f;
	std::vector<std::string> targetNames;

	BasicScanConfig(
		std::string name,
		std::string category,
		std::vector<uintptr_t> targetInstances,
		std::vector<T> expectedValues,
		uintptr_t start = 0x0,
		uintptr_t end = 0x1000,
		uintptr_t step = 0x0,
		bool doubleRead = false,
		float epsilon = 0.001f,
		std::vector<std::string> targetNames = {}
	) {
		this->name = name;
		this->category = category;
		this->targetInstances = targetInstances;
		this->expectedValues = expectedValues;
		this->start = start;
		this->end = end;
		this->step = step;
		this->doubleRead = doubleRead;
		this->epsilon = epsilon;
		this->targetNames = targetNames;
	}
};

class RTTIScanConfig {
public:
	std::string name;
	std::string category;
	std::string type;

	std::vector<uintptr_t> targetInstances;
	std::vector<std::string> expectedValues;

	uintptr_t start = 0x0;
	uintptr_t end = 0x1000;
	uintptr_t step = 0x0;
	std::vector<std::string> targetNames;

	RTTIScanConfig(
		std::string name,
		std::string category,
		std::vector<uintptr_t> targetInstances,
		std::vector<std::string> expectedValues,
		std::string type = "unknown",
		uintptr_t start = 0x0,
		uintptr_t end = 0x1000,
		uintptr_t step = 0x0,
		std::vector<std::string> targetNames = {}
	) {
		this->name = name;
		this->category = category;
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
	inline std::string NormalizeTypeName(const std::string& input)
	{
		std::string result = input;

		if (result.rfind("struct ", 0) == 0)
			result.erase(0, 7);

		if (result.rfind("class ", 0) == 0)
			result.erase(0, 6);

		size_t pos = result.find("std::basic_string");
		if (pos != std::string::npos)
			result = "string";

		return result;
	}

	template<typename T>
	inline bool MatchesExpected(const T& actual, const T& expected, float epsilon)
	{
		if constexpr (std::is_floating_point_v<T>) {
			return std::isfinite(actual) && std::isfinite(expected) && std::abs(actual - expected) <= epsilon;
		}
		else if constexpr (std::is_same_v<T, Vector2> || std::is_same_v<T, Vector3> || std::is_same_v<T, Color3> ||
			std::is_same_v<T, CFrame> || std::is_same_v<T, UDim2> || std::is_same_v<T, ViewMatrix_t>) {
			return actual.Equals(expected, epsilon);
		}
		else {
			return actual == expected;
		}
	}

	// Reject low-entropy scans (bool/byte/small int/near-zero) when too many candidates match
	// and no previous-version reference confirms one of them. 9+ unconfirmed low-entropy
	// candidates are unreliable and prone to wrong picks.
	inline constexpr bool kRejectAmbiguousLowEntropy = false;
	inline constexpr size_t kMaxUnconfirmedLowEntropyCandidates = 9;

	template<typename T>
	inline bool IsLowEntropyScan(const std::vector<T>& expectedValues, float epsilon)
	{
		if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, uint8_t> || std::is_same_v<T, int8_t> || std::is_same_v<T, char>) {
			return true;
		}
		else if constexpr (std::is_integral_v<T>) {
			for (const auto& v : expectedValues) {
				if (v < -16 || v > 16) return false;
			}
			return true;
		}
		else if constexpr (std::is_floating_point_v<T>) {
			const double nearZeroThresh = (std::max)(0.05, static_cast<double>(epsilon) * 2.0);
			for (const auto& v : expectedValues) {
				if (std::abs(static_cast<double>(v)) > nearZeroThresh) return false;
			}
			return true;
		}
		else if constexpr (std::is_same_v<T, Vector2>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.x) > 0.05f || std::abs(v.y) > 0.05f) return false;
			}
			return true;
		}
		else if constexpr (std::is_same_v<T, Vector3>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.x) > 0.05f || std::abs(v.y) > 0.05f || std::abs(v.z) > 0.05f) return false;
			}
			return true;
		}
		else if constexpr (std::is_same_v<T, Color3>) {
			for (const auto& v : expectedValues) {
				if (std::abs(v.r) > 0.05f || std::abs(v.g) > 0.05f || std::abs(v.b) > 0.05f) return false;
			}
			return true;
		}
		else {
			return false;
		}
	}

	inline std::string FormatOffsetList(const std::vector<uintptr_t>& offsets)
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
		std::string typeString = NormalizeTypeName(typeid(T).name());
		constexpr uintptr_t requiredAlign = alignof(T);
		uintptr_t step = (config.step == 0) ? requiredAlign : config.step;
		if (step < requiredAlign) {
			step = requiredAlign;
		}

		if (config.targetInstances.empty() || config.targetInstances.size() != config.expectedValues.size() || step == 0) {
			Logger::Log(Logger::Level::Warning, "Invalid scan config for " + config.category + "::" + config.name);
			RbxDumper::Offset offset(config.name, config.category, 0, typeString, RbxDumper::OffsetStatus::NotFound, false);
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
					<< " for " << config.category << "::" << config.name;
				Logger::Log(Logger::Level::Warning, msg.str());
				RbxDumper::Offset offset(config.name, config.category, 0, typeString, RbxDumper::OffsetStatus::NotFound, false);
				Globals::offsets.add(offset);
				return offset;
			}
		}

		const std::string myBucket = RbxDumper::OffsetList::GetStructBucket(config.category, config.name);
		const size_t mySize = RbxDumper::OffsetList::GetTypeSize(typeString);
		const uintptr_t alignedStart = (config.start + requiredAlign - 1) & ~(requiredAlign - 1);

		std::vector<uintptr_t> candidates;
		std::vector<std::string> excludedCollisions;

		for (uintptr_t i = alignedStart; i < config.end; i += step) {
			if ((i % requiredAlign) != 0) {
				continue;
			}

			bool allMatch = true;

			for (size_t j = 0; j < config.targetInstances.size(); j++) {
				uintptr_t addressToCheck = config.targetInstances[j] + i;
				T valueAtAddress{};

				if constexpr (std::is_same_v<T, std::string>)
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

				if (!MatchesExpected<T>(valueAtAddress, static_cast<T>(config.expectedValues[j]), config.epsilon)) {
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
				if (existing.name == config.name && existing.category == config.category) continue;
				if (RbxDumper::OffsetList::IsBitmaskCategory(existing.category)) continue;
				if (RbxDumper::OffsetList::GetStructBucket(existing.category, existing.name) != myBucket) continue;

				const uintptr_t exStart = existing.value;
				const uintptr_t exEnd = exStart + RbxDumper::OffsetList::GetTypeSize(existing.type);
				if (i < exEnd && (i + mySize) > exStart) {
					overlapsExisting = true;
					std::ostringstream msg;
					msg << "[OVERLAP-SKIP] Excluded candidate 0x" << std::hex << i
						<< " for " << config.category << "::" << config.name
						<< " (overlaps " << existing.category << "::" << existing.name
						<< " [0x" << exStart << "..0x" << exEnd << "))";
					Logger::Log(Logger::Level::Warning, msg.str());
					excludedCollisions.push_back(existing.category + "::" + existing.name + "@0x" + FormatOffsetList({ existing.value }).substr(2));
					if (i == exStart && existing.type == typeString) {
						Globals::offsets.FlagOffset(existing.name, existing.category,
							"scan pattern collision with " + config.category + "::" + config.name);
					}
					break;
				}
			}

			if (!overlapsExisting) {
				candidates.push_back(i);
			}
		}

		if (candidates.empty()) {
			Logger::Log(Logger::Level::Warning, "No offset found for " + config.category + "::" + config.name);
			std::string reason = excludedCollisions.empty() ? "" : ("all candidates overlapped (" + excludedCollisions[0] + ")");
			RbxDumper::Offset offset(config.name, config.category, 0, typeString, RbxDumper::OffsetStatus::NotFound, false, !reason.empty(), reason);
			Globals::offsets.add(offset);
			return offset;
		}

		if (candidates.size() == 1) {
			RbxDumper::Offset offset(config.name, config.category, candidates[0], typeString,
				RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::High);
			Globals::offsets.add(offset);
			return offset;
		}

		// Reference tie-break: if the previous version had an offset for this field and the live
		// scan also matched that exact offset, take it. Both the old offset and the test-place
		// value agree, so this is much safer than taking the first of several candidates.
		{
			uintptr_t refValue = 0;
			if (Globals::GetReferenceOffset(config.category, config.name, refValue) &&
				std::find(candidates.begin(), candidates.end(), refValue) != candidates.end()) {
				Logger::Log(Logger::Level::Info,
					"[REFERENCE] " + config.category + "::" + config.name + " -> 0x" +
					FormatOffsetList({ refValue }).substr(2) + " (previous version, confirmed by live scan)");
				RbxDumper::Offset offset(config.name, config.category, refValue, typeString,
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium);
				Globals::offsets.add(offset);
				return offset;
			}
		}

		const std::string candList = FormatOffsetList(candidates);
		const bool lowEntropy = IsLowEntropyScan(config.expectedValues, config.epsilon);
		if (lowEntropy && (kRejectAmbiguousLowEntropy || candidates.size() >= kMaxUnconfirmedLowEntropyCandidates)) {
			Logger::Log(Logger::Level::Warning,
				"[AMBIGUOUS] Rejecting low-entropy scan for " + config.category + "::" + config.name +
				" (" + std::to_string(candidates.size()) + " candidates: " + candList + ")");
			RbxDumper::Offset offset(
				config.name,
				config.category,
				0,
				typeString,
				RbxDumper::OffsetStatus::NotFound,
				false,
				true,
				"unreliable low-entropy scan (" + std::to_string(candidates.size()) + " candidates)",
				RbxDumper::OffsetConfidence::Low
			);
			Globals::offsets.add(offset);
			return offset;
		}

		Logger::Log(Logger::Level::Warning,
			"[AMBIGUOUS] Multiple matches for " + config.category + "::" + config.name +
			" (" + std::to_string(candidates.size()) + " candidates: " + candList + "); taking first");
		RbxDumper::Offset offset(
			config.name,
			config.category,
			candidates[0],
			typeString,
			RbxDumper::OffsetStatus::Found,
			true,
			true,
			"ambiguous (" + std::to_string(candidates.size()) + " candidates)",
			RbxDumper::OffsetConfidence::Low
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
	std::vector<Disassembler::Instruction> DisassembleRuntime(uintptr_t address, size_t size, size_t bytesAbove = 0);
	std::vector<Disassembler::Instruction> FindStringRuntime(const std::string& targetString, size_t bytesAbove = 100, size_t bytesTotal = 200);
}
