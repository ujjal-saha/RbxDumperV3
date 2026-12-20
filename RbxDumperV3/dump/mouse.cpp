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
			break;
		}

		string mousePosString = Roblox::GetName(part);
		vector<string> parts = splitString(mousePosString, ',');
		if (parts.size() < 2) {
			Logger::Log(Logger::Level::Warning, "Invalid MousePosition format: " + mousePosString);
			break;
		}

		Vector2 mousePos(0.f, 0.f);
		try {
			mousePos = Vector2(stof(parts[0]), stof(parts[1]));
		} catch (...) {
			Logger::Log(Logger::Level::Warning, "Failed to parse MousePosition coordinates");
			break;
		}

		if (mousePos.x < 100 || mousePos.y < 100) {
			Logger::Log(Logger::Level::Warning, "Move your mouse to a different position");
			system("pause");
			continue;
		}

		for (int i = 0xE0; i <= 0x250; i += sizeof(uintptr_t)) {
			uintptr_t inputObj = 0;
			if (!Mem::ReadChecked<uintptr_t>(mouseService + i, inputObj) || !Mem::IsValid(inputObj)) continue;

			for (int j = 0xB0; j <= 0x100; j += sizeof(float)) {
				Vector2 position{};
				if (Mem::ReadChecked<Vector2>(inputObj + j, position) &&
					std::isfinite(position.x) && std::isfinite(position.y) &&
					abs(position.x - mousePos.x) <= 1.0f && abs(position.y - mousePos.y) <= 75.0f) {
					Globals::offsets.Add("InputObject", "MouseService", i, "unsigned __int64");
					Globals::offsets.AddDerived("InputObject2", "MouseService", i + 0x10, "unsigned __int64", true);
					Globals::offsets.Add("MousePosition", "MouseService", j, "Vector2");
					return;
				}
			}
		}

		Logger::Log(Logger::Level::Warning, "mouse dump failed pls try again");
		system("pause");
	}

	Logger::Log(Logger::Level::Warning, "MouseService dump failed/exceeded max attempts");
	Globals::offsets.AddNotFound("InputObject", "MouseService", "unsigned __int64");
	Globals::offsets.AddNotFound("InputObject2", "MouseService", "unsigned __int64");
	Globals::offsets.AddNotFound("MousePosition", "MouseService", "Vector2");
}

void Dump::Mouse() {
	dumpMouse();

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t localPlayer = Roblox::GetLocalPlayer();

	uintptr_t playerMouseOffset = 0xB00;
	bool foundPlayerMouse = false;
	if (Mem::IsValid(localPlayer) && Mem::IsValid(workspace)) {
		while (playerMouseOffset < 0x2000) {
			uintptr_t playerMouse = 0;
			if (Mem::ReadChecked<uintptr_t>(localPlayer + playerMouseOffset, playerMouse) && Mem::IsValid(playerMouse)) {
				for (int i = 0x100; i <= 0x250; i += sizeof(uintptr_t)) {
					uintptr_t workspaceMaybe = 0;
					if (Mem::ReadChecked<uintptr_t>(playerMouse + i, workspaceMaybe) && workspaceMaybe == workspace) {
						foundPlayerMouse = true;
						Globals::offsets.Add("Workspace", "PlayerMouse", i, "unsigned __int64");
						break;
					}
				}
			}

			if (foundPlayerMouse) break;
			playerMouseOffset += sizeof(uintptr_t);
		}
	}
	if (foundPlayerMouse) {
		Globals::offsets.Add("Mouse", "Player", playerMouseOffset, "unsigned __int64");
	}
	else {
		playerMouseOffset = 0;
		Logger::Log(Logger::Level::Warning, "Failed to find Player::Mouse");
		Globals::offsets.AddNotFound("Workspace", "PlayerMouse", "unsigned __int64");
		Globals::offsets.AddNotFound("Mouse", "Player", "unsigned __int64");
	}

	uintptr_t playerMouse = 0;
	if (foundPlayerMouse && Mem::IsValid(localPlayer)) {
		Mem::ReadChecked<uintptr_t>(localPlayer + playerMouseOffset, playerMouse);
	}
	Helper::DoBasicScan(BasicScanConfig<string>(
		"Icon",
		"PlayerMouse",
		{ playerMouse },
		{ "meow" },
		0x0, 0x1000, 0x0, false, 0.001f, { "playerMouse" }
	));
}
