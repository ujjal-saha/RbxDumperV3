#pragma once
#include <Windows.h>
#include <iostream>
#include <d3d9.h>
#include <dwmapi.h>
#include <shared_mutex>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <regex>

namespace fs = std::filesystem;


namespace Console {
	// Replaces the shell "pause" command: no cmd.exe spawn, and the prompt text is ours.
	inline void WaitForEnter(const char* prompt = "Press Enter to continue...") {
		std::cout << prompt << std::flush;
		std::cin.get();
	}
}

#include "lib/logger.h"
#include "lib/mem.hpp"
#include "lib/json.hpp"
#include "classes/vectors.h"
#include "lib/rtti.hpp"
#include "lib/disassemble.h"

using json = nlohmann::ordered_json;

#include "classes/offset.h"
namespace Globals {
	inline RbxDumper::OffsetList offsets = RbxDumper::OffsetList("Offsets");
	inline RbxDumper::OffsetList fflagOffsets = RbxDumper::OffsetList("FFlagOffsets");

	inline uintptr_t baseAddress = 0;
	inline uintptr_t moduleSize = 0;
	inline uintptr_t dataModel = 0;

	// Offsets from a previous version, used only to break ties between several scan matches.
	// A tie-break value is used only when the live scan also matched that same offset.
	inline std::string dumperVersion = "3.5.0";
	inline std::string clientVersion = "";
	inline std::string robloxPath = "";

	inline std::map<std::string, uintptr_t> referenceOffsets;
	inline std::string referenceSource = "";
	inline std::string referenceDir = "auto";

	inline bool GetReferenceOffset(const std::string& category, const std::string& name, uintptr_t& out) {
		auto it = referenceOffsets.find(category + "::" + name);
		if (it == referenceOffsets.end()) return false;
		out = it->second;
		return true;
	}

	inline void LoadReferenceOffsets() {
		referenceOffsets.clear();
		referenceSource.clear();

		fs::path chosen;
		if (!referenceDir.empty() && referenceDir != "auto") {
			chosen = referenceDir;
		}
		else {
			try {
				fs::file_time_type bestTime{};
				bool haveBest = false;
				for (const auto& entry : fs::directory_iterator(".")) {
					if (!entry.is_directory()) continue;
					const std::string dirName = entry.path().filename().string();
					if (dirName.rfind("version-", 0) != 0) continue;
					if (dirName == clientVersion) continue;
					const fs::path offFile = entry.path() / "Offsets.txt";
					if (!fs::exists(offFile)) continue;
					const auto t = fs::last_write_time(offFile);
					if (!haveBest || t > bestTime) {
						bestTime = t;
						chosen = entry.path();
						haveBest = true;
					}
				}
			} catch (...) {}
		}

		if (chosen.empty()) {
			Logger::Log(Logger::Level::Info, "Reference offsets: none found for tie-breaking");
			return;
		}

		const fs::path offFile = chosen / "Offsets.txt";
		std::ifstream in(offFile);
		if (!in.is_open()) {
			Logger::Log(Logger::Level::Warning, "Reference offsets: could not open " + offFile.string());
			return;
		}

		static const std::regex lineRe(R"(^([A-Za-z0-9_]+)::([A-Za-z0-9_]+)\s*=\s*0x([0-9A-Fa-f]+))");
		std::string line;
		while (std::getline(in, line)) {
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (line.find("[placeholder]") != std::string::npos) continue;
			std::smatch m;
			if (!std::regex_search(line, m, lineRe)) continue;
			try {
				const uintptr_t value = static_cast<uintptr_t>(std::stoull(m[3].str(), nullptr, 16));
				referenceOffsets[m[1].str() + "::" + m[2].str()] = value;
			} catch (...) {}
		}

		referenceSource = chosen.filename().string();
		Logger::Log(Logger::Level::Info, "Reference offsets loaded from " + referenceSource + " (" +
			std::to_string(referenceOffsets.size()) + " entries) for ambiguity tie-breaking");
	}

	inline bool isFullDump = false;

	inline int windowWidth = 1920;
	inline int windowHeight = 1080;
	inline Vector2 windowResolution = Vector2(1920.f, 1080.f);

	inline double maxFps = 144.0;

	inline bool UpdateMaxFps() {
		char localAppData[MAX_PATH];
		if (!GetEnvironmentVariableA("LOCALAPPDATA", localAppData, MAX_PATH)) {
			return false;
		}

		std::filesystem::path settingsPath = std::filesystem::path(localAppData) / "Roblox" / "GlobalBasicSettings_13.xml";
		if (!std::filesystem::exists(settingsPath)) {
			return false;
		}

		std::ifstream file(settingsPath);
		if (!file.is_open()) {
			return false;
		}

		std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

		std::regex capRegex(R"(<int[^>]*name=["']FramerateCap["'][^>]*>\s*(\d+)\s*</int>)");
		std::smatch match;
		if (std::regex_search(content, match, capRegex) && match.size() > 1) {
			try {
				double fps = std::stod(match[1].str());
				if (fps > 0.0) {
					maxFps = fps;
					return true;
				}
			} catch (...) {}
		}

		std::string marker = "name=\"FramerateCap\">";
		size_t pos = content.find(marker);
		if (pos != std::string::npos) {
			pos += marker.length();
			size_t endPos = content.find("</int>", pos);
			if (endPos != std::string::npos) {
				try {
					double fps = std::stod(content.substr(pos, endPos - pos));
					if (fps > 0.0) {
						maxFps = fps;
						return true;
					}
				} catch (...) {}
			}
		}

		return false;
	}

	inline bool UpdateResolution() {
		HWND hwnd = FindWindowA(nullptr, "Roblox");
		if (hwnd) {
			RECT rect{};
			if (GetClientRect(hwnd, &rect)) {
				int width = rect.right - rect.left;
				int height = rect.bottom - rect.top;
				if (width > 0 && height > 0) {
					windowWidth = width;
					windowHeight = height;
					windowResolution = Vector2(static_cast<float>(width), static_cast<float>(height));
					return true;
				}
			}
		}
		return false;
	}
}

namespace DumperConfig {
	inline uintptr_t placeId = 0;
	inline uintptr_t gameId = 0;
	inline uintptr_t creatorId = 0;
	// "auto" = detect a language-tag string in the Player object. A region ("IN") or a full tag ("en-us")
	// can be given as a hint; see scanLocaleId() in dump/players.cpp.
	inline std::string localeId = "auto";
	// "auto" = use the newest other version-* folder next to the exe that has Offsets.txt.
	// A folder path can also be given to force a specific reference.
	
	inline bool load(const std::string& configPath = "config.json") {
		std::string resolvedPath = configPath;
		if (!std::filesystem::exists(resolvedPath) && std::filesystem::exists("../" + configPath)) {
			resolvedPath = "../" + configPath;
		}

		if (!std::filesystem::exists(resolvedPath)) {
			Logger::Log(Logger::Level::Error, "config.json not found!");
			return false;
		}

		Logger::Log(Logger::Level::Info, "config.json found");

		try {
			std::ifstream inFile(resolvedPath);
			if (!inFile.is_open()) {
				Logger::Log(Logger::Level::Error, "Failed to open config file: " + resolvedPath);
				return false;
			}

			json config = json::parse(inFile);

			if (config.contains("placeId")) placeId = config["placeId"].get<uintptr_t>();
			if (config.contains("gameId")) gameId = config["gameId"].get<uintptr_t>();
			if (config.contains("creatorId")) creatorId = config["creatorId"].get<uintptr_t>();
			if (config.contains("localeId")) localeId = config["localeId"].get<std::string>();
			if (config.contains("referenceDir")) Globals::referenceDir = config["referenceDir"].get<std::string>();
			
			return true;
		} catch (const std::exception& e) {
			Logger::Log(Logger::Level::Error, std::string("Error parsing ") + resolvedPath + ": " + e.what());
			return false;
		}
	}
}

#include "classes/helper.h"
#include "classes/roblox.h"
#include "dump/dump.h"