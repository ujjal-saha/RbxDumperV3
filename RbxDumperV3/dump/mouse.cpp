#include "../globals.h"

vector<string> splitString(const string& input, char delimiter) {
	vector<string> result;
	string current;
	for (char c : input) {
		if (c == delimiter) {
			if (!current.empty()) result.push_back(current);
			current.clear();
		}
		else {
			current += c;
		}
	}
	if (!current.empty()) result.push_back(current);
	return result;
}

void dumpMouse()
{
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t mouseService = Roblox::FindFirstChild(Globals::dataModel, "MouseService");
	if (!Mem::IsValid(workspace) || !Mem::IsValid(mouseService)) {
		Logger::Log(Logger::Level::Warning, "Failed to find Workspace or MouseService");
		return;
	}

	constexpr int maxAttempts = 5;
	for (int attempt = 0; attempt < maxAttempts; ++attempt) {
		uintptr_t folder = Roblox::FindFirstChild(workspace, "MousePosition");
		uintptr_t part = Roblox::GetFirstChild(folder);
		if (!Mem::IsValid(part)) {
			Logger::Log(Logger::Level::Warning, "Failed to find MousePosition part");
			return;
		}

		string mousePosString = Roblox::GetName(part);
		vector<string> parts = splitString(mousePosString, ',');
		if (parts.size() < 2) {
			Logger::Log(Logger::Level::Warning, "Invalid MousePosition format: " + mousePosString);
			return;
		}

		Vector2 mousePos(0.f, 0.f);
		try {
			mousePos = Vector2(stof(parts[0]), stof(parts[1]));
		} catch (...) {
			Logger::Log(Logger::Level::Warning, "Failed to parse MousePosition coordinates");
			return;
		}

		if (mousePos.x < 100 || mousePos.y < 100) {
			Logger::Log(Logger::Level::Warning, "Move your mouse to a different position");
			system("pause");
			continue;
		}

		for (int i = 0xE0; i <= 0x250; i++) {
			uintptr_t inputObj = Mem::Read<uintptr_t>(mouseService + i);
			if (!Mem::IsValid(inputObj)) continue;

			for (int j = 0xB0; j <= 0x100; j++) {
				Vector2 position = Mem::Read<Vector2>(inputObj + j);
				if (abs(position.x - mousePos.x) <= 1.0f && abs(position.y - mousePos.y) <= 75.0f) {
					Globals::offsets.add("InputObject", "MouseService", i, "unsigned __int64");
					Globals::offsets.add("InputObject2", "MouseService", i + 0x10, "unsigned __int64");
					Globals::offsets.add("MousePosition", "MouseService", j, "Vector2");
					return;
				}
			}
		}

		Logger::Log(Logger::Level::Warning, "mouse dump failed pls try again");
		system("pause");
	}

	Logger::Log(Logger::Level::Warning, "MouseService dump exceeded max attempts");
}

void Dump::Mouse() {
	dumpMouse();

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t players = Roblox::FindFirstChild(Globals::dataModel, "Players");
	uintptr_t localPlayer = Roblox::GetFirstChild(players);

	uintptr_t playerMouseOffset = 0xB00;
	bool foundPlayerMouse = false;
	if (Mem::IsValid(localPlayer) && Mem::IsValid(workspace)) {
		while (playerMouseOffset < 0x2000) {
			uintptr_t playerMouse = Mem::Read<uintptr_t>(localPlayer + playerMouseOffset);
			if (Mem::IsValid(playerMouse)) {
				for (int i = 0x100; i <= 0x250; i++) {
					uintptr_t workspaceMaybe = Mem::Read<uintptr_t>(playerMouse + i);
					if (workspaceMaybe == workspace) {
						foundPlayerMouse = true;
						Globals::offsets.add("Workspace", "PlayerMouse", i, "unsigned __int64");
						break;
					}
				}
			}

			if (foundPlayerMouse) break;
			playerMouseOffset++;
		}
	}
	if (!foundPlayerMouse) {
		playerMouseOffset = 0;
		Logger::Log(Logger::Level::Warning, "Failed to find Player::Mouse");
	}

	Globals::offsets.add("Mouse", "Player", playerMouseOffset, "unsigned __int64");

	uintptr_t playerMouse = (foundPlayerMouse && Mem::IsValid(localPlayer)) ? Mem::Read<uintptr_t>(localPlayer + playerMouseOffset) : 0;
	Helper::DoBasicScan(BasicScanConfig<string>(
		"Icon",
		"PlayerMouse",
		{ playerMouse },
		{ "meow" }
	));
}
