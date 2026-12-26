#include "../globals.h"
#include <cctype>

bool isInRange(double value, double min, double max) {
	return value >= min && value <= max;
}

std::vector<std::string> splitString2(const std::string& input, char delimiter) {
	std::vector<std::string> result;
	std::string current;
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

static std::string toLowerAscii(std::string s) {
	for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

// Player::LocaleId.
// The string the client stores is not guaranteed to look like what a person types into config.json
// (it can be a language tag such as "en-us" rather than a region code such as "GB"), so an exact match
// against one configured value can miss for every account. This scan therefore self-calibrates:
//   1. If config.json has a localeId other than "auto", strings equal to it (case-insensitive) win.
//   2. Otherwise, or if nothing matched, strings shaped like a language tag
//      (^[a-z]{2,3}[-_][a-z0-9]{2,4}$, case-insensitive) are the candidates.
// Exactly one candidate is accepted. Several are kept (first one) but flagged as ambiguous.
static void scanLocaleId(uintptr_t localPlayer) {
	const std::string configured = toLowerAscii(DumperConfig::localeId);
	const bool useConfigured = !configured.empty() && configured != "auto";
	static const std::regex tagRegex("^[a-z]{2,3}[-_][a-z0-9]{2,4}$", std::regex::icase);

	std::vector<std::pair<uintptr_t, std::string>> exactMatches;
	std::vector<std::pair<uintptr_t, std::string>> tagMatches;

	if (Mem::IsValid(localPlayer)) {
		for (uintptr_t off = 0x0; off < 0x1000; off += alignof(std::string)) {
			bool overlaps = false;
			for (const auto& existing : Globals::offsets.offsets) {
				if (!existing.found || existing.category != "Player") continue;
				const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
				if (off < exEnd && (off + sizeof(std::string)) > existing.value) {
					overlaps = true;
					break;
				}
			}
			if (overlaps) continue;

			std::string val;
			if (!Mem::ReadStringChecked(localPlayer + off, val)) continue;

			if (useConfigured && toLowerAscii(val) == configured) {
				exactMatches.push_back({ off, val });
			}
			else if (std::regex_match(val, tagRegex)) {
				tagMatches.push_back({ off, val });
			}
		}
	}

	if (useConfigured && exactMatches.empty() && !tagMatches.empty()) {
		Logger::Log(Logger::Level::Warning,
			"Player::LocaleId: config localeId \"" + DumperConfig::localeId +
			"\" was not found in the Player object; falling back to language-tag detection");
	}

	const auto& matches = !exactMatches.empty() ? exactMatches : tagMatches;
	for (const auto& m : matches) {
		Logger::Log(Logger::Level::Info,
			"Player::LocaleId candidate +0x" + Helper::FormatOffsetList({ m.first }).substr(2) + " = " + m.second);
	}

	if (matches.size() == 1) {
		Globals::offsets.Add("LocaleId", "Player", matches[0].first, "string");
	}
	else if (matches.size() > 1) {
		uintptr_t refValue = 0;
		bool matchedRef = false;
		if (Globals::GetReferenceOffset("Player", "LocaleId", refValue)) {
			for (const auto& m : matches) {
				if (m.first == refValue) {
					matchedRef = true;
					break;
				}
			}
		}
		if (matchedRef) {
			Logger::Log(Logger::Level::Info,
				"[REFERENCE] Player::LocaleId -> 0x" + Helper::FormatOffsetList({ refValue }).substr(2) +
				" (previous version, confirmed by live scan)");
			Globals::offsets.Add(RbxDumper::Offset("LocaleId", "Player", refValue, "string",
				RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
		}
		else {
			Logger::Log(Logger::Level::Warning,
				"[AMBIGUOUS] Player::LocaleId matched " + std::to_string(matches.size()) + " strings");
			Globals::offsets.Add(RbxDumper::Offset(
				"LocaleId", "Player", matches[0].first, "string",
				RbxDumper::OffsetStatus::Found, true, true,
				"ambiguous (" + std::to_string(matches.size()) + " locale candidates)",
				RbxDumper::OffsetConfidence::Low));
		}
	}
	else {
		Logger::Log(Logger::Level::Warning, "No offset found for Player::LocaleId");
		Globals::offsets.AddNotFound("LocaleId", "Player", "string");
	}
}

void Dump::Players() {
	uintptr_t players = Roblox::FindFirstChild(Globals::dataModel, "Players");
	const auto playerChildren = Roblox::GetChildren(players);
	uintptr_t candidateLocalPlayer = 0;

	if (playerChildren.size() == 1) {
		candidateLocalPlayer = playerChildren[0];
	}
	else if (playerChildren.size() > 1) {
		// On a multi-player server, only the local player replicates PlayerGui/Backpack.
		for (uintptr_t p : playerChildren) {
			if (Mem::IsValid(Roblox::FindFirstChild(p, "PlayerGui")) ||
				Mem::IsValid(Roblox::FindFirstChild(p, "Backpack"))) {
				candidateLocalPlayer = p;
				break;
			}
		}
		if (!candidateLocalPlayer) {
			candidateLocalPlayer = playerChildren[0];
		}
		Logger::Log(Logger::Level::Info, "Players has " + std::to_string(playerChildren.size()) +
			" players; selected local player candidate: " + Roblox::GetName(candidateLocalPlayer));
	}

	const auto localPlayerOffset = Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"LocalPlayer",
		"Player",
		{ players },
		{ candidateLocalPlayer },
		0x0, 0x1000, 0x0, false, 0.001f, { "players" }
	));

	uintptr_t localPlayer = localPlayerOffset.found ? Roblox::GetLocalPlayer() : 0;
	if (!Mem::IsValid(localPlayer) && Mem::IsValid(candidateLocalPlayer)) {
		localPlayer = candidateLocalPlayer;
	}

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");

	uintptr_t userIdFolder = Roblox::FindFirstChild(workspace, "UserID");
	uintptr_t userId = 0;
	bool parsedUserId = false;
	try {
		userId = std::stoull(Roblox::GetName(Roblox::GetFirstChild(userIdFolder)));
		parsedUserId = true;
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse UserID");
	}

	if (parsedUserId) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"UserId",
			"Player",
			{ localPlayer },
			{ userId },
			0x0, 0x1000, 0x0, false, 0.001f, { "localPlayer" }
		));
	} else {
		Globals::offsets.AddNotFound("UserId", "Player", "unsigned __int64");
	}

	uintptr_t displayNameFolder = Roblox::FindFirstChild(workspace, "DisplayName");
	std::string displayName = Roblox::GetName(Roblox::GetFirstChild(displayNameFolder));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"DisplayName",
		"Player",
		{ localPlayer },
		{ displayName },
		0x100
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"HealthDisplayDistance",
		"Player",
		{ localPlayer },
		{ 132.233f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"NameDisplayDistance",
		"Player",
		{ localPlayer },
		{ 342.853f }
	));

	uintptr_t character = Roblox::FindFirstChild(workspace, Roblox::GetName(localPlayer));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"ModelInstance",
		"Player",
		{ localPlayer },
		{ character }
	));

	uintptr_t teams = Roblox::FindFirstChild(Globals::dataModel, "Teams");
	uintptr_t meowTeam = Roblox::FindFirstChild(teams, "Meow");

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Team",
		"Player",
		{ localPlayer },
		{ meowTeam }
	));

	Helper::DoBasicScan(BasicScanConfig<int32_t>(
		"BrickColor",
		"Team",
		{ meowTeam },
		{ 1015 }
	));

	Helper::DoBasicScan(BasicScanConfig<int32_t>(
		"TeamColor",
		"Player",
		{ localPlayer },
		{ 1015 }
	));

	scanLocaleId(localPlayer);

	uintptr_t accountAgeFolder = Roblox::FindFirstChild(workspace, "AccountAge");
	uintptr_t accountAgePart = Roblox::GetFirstChild(accountAgeFolder);
	int accountAge = 0;
	bool parsedAccountAge = false;
	try {
		accountAge = std::stoi(Roblox::GetName(accountAgePart));
		parsedAccountAge = true;
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse AccountAge");
	}

	if (parsedAccountAge) {
		Helper::DoBasicScan(BasicScanConfig<int>(
			"AccountAge",
			"Player",
			{ localPlayer },
			{ accountAge },
			0x0, 0x1000, 0x0, false, 0.001f, { "localPlayer" }
		));
	} else {
		Globals::offsets.AddNotFound("AccountAge", "Player", "int");
	}

	uintptr_t humanoid = Roblox::FindFirstChild(character, "Humanoid");
	uintptr_t rHumanoid = Roblox::FindFirstChild(workspace, "Humanoid");

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Health",
		"Humanoid",
		{ humanoid },
		{ 52.382f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"MaxHealth",
		"Humanoid",
		{ humanoid },
		{ 88.817f }
	));

	RbxDumper::Offset walkspeedOffset = Helper::DoBasicScan(BasicScanConfig<float>(
		"Walkspeed",
		"Humanoid",
		{ humanoid },
		{ 18.827f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"WalkspeedCheck",
		"Humanoid",
		{ humanoid },
		{ 18.827f },
		walkspeedOffset.found ? walkspeedOffset.value + sizeof(float) : 0
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"JumpPower",
		"Humanoid",
		{ humanoid },
		{ 27.322f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"JumpHeight",
		"Humanoid",
		{ humanoid },
		{ 7.812f }
	));

	// Scan HipHeight against the test place NPC Humanoid instead of the local player's avatar.
	// Note: Dumper9000 needs a script setting Workspace.Humanoid.HipHeight = 1.998 on this NPC.
	const auto hipHeightOff = Helper::DoBasicScan(BasicScanConfig<float>(
		"HipHeight",
		"Humanoid",
		{ rHumanoid },
		{ 1.998f },
		0x100, 0x1000, 0x0, false, 0.001f, { "Workspace.Humanoid (NPC)" }
	));
	if (!hipHeightOff.found) {
		Logger::Log(Logger::Level::Warning,
			"[PLACE-NOTE] Humanoid::HipHeight now scans NPC Workspace.Humanoid for 1.998f; "
			"add a script in the test place setting Workspace.Humanoid.HipHeight = 1.998");
		Globals::offsets.FlagOffset("HipHeight", "Humanoid", "test place NPC script needed (HipHeight = 1.998)");
	}

	Helper::DoBasicScan(BasicScanConfig<float>(
		"MaxSlopeAngle",
		"Humanoid",
		{ humanoid },
		{ 89.9f }
	));

	uintptr_t rig = Roblox::FindFirstChild(workspace, "Rig");
	uintptr_t rigHumanoid = Roblox::FindFirstChild(rig, "Humanoid");

	uintptr_t rHumanoid2 = Roblox::FindFirstChild(workspace, "Humanoid2");
	uintptr_t rHumanoid3 = Roblox::FindFirstChild(workspace, "Humanoid3");
	uintptr_t rHumanoid4 = Roblox::FindFirstChild(workspace, "Humanoid4");
	uintptr_t rHumanoid5 = Roblox::FindFirstChild(workspace, "Humanoid5");
	uintptr_t rHumanoid6 = Roblox::FindFirstChild(workspace, "Humanoid6");
	uintptr_t rHumanoid7 = Roblox::FindFirstChild(workspace, "Humanoid7");

	uintptr_t noobNpc = Roblox::FindFirstChild(workspace, "Noob");
	uintptr_t humanoidNoob = Roblox::FindFirstChild(noobNpc, "Humanoid");

	uintptr_t sittingNpc = Roblox::FindFirstChild(workspace, "SIT");
	uintptr_t sittingNpcHumanoid = Roblox::FindFirstChild(sittingNpc, "Humanoid");
	uintptr_t sittingNpcRoot = Roblox::FindFirstChild(sittingNpc, "HumanoidRootPart");
	uintptr_t seat = Roblox::FindFirstChild(workspace, "Seat");

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"SeatPart",
		"Humanoid",
		{ sittingNpcHumanoid },
		{ seat }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"HumanoidRootPart",
		"Humanoid",
		{ sittingNpcHumanoid },
		{ sittingNpcRoot }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"CameraOffset",
		"Humanoid",
		{ rHumanoid },
		{ Vector3(13.232f, 14.532f, 0.231f) }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"HealthDisplayDistance",
		"Humanoid",
		{ rHumanoid },
		{ 734.457f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"NameDisplayDistance",
		"Humanoid",
		{ rHumanoid },
		{ 342.789f }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"DisplayDistanceType",
		"Humanoid",
		{ rHumanoid, rHumanoid2, rHumanoid3, rHumanoid4 },
		{ 0, 1, 2, 0 }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"HealthDisplayType",
		"Humanoid",
		{ rHumanoid5, rHumanoid6, rHumanoid7, rHumanoid4 },
		{ 0, 2, 1, 0 }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"NameOcclusion",
		"Humanoid",
		{ rHumanoid5, rHumanoid6, rHumanoid7, rHumanoid4 },
		{ 1, 0, 1, 2 }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"DisplayName",
		"Humanoid",
		{ rHumanoid },
		{ "wow" }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"MoveDirection",
		"Humanoid",
		{ humanoidNoob },
		{ Vector3(-0.6884002089500427f, 0.43886613845825195f, 0.5774961709976196f) }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"RigType",
		"Humanoid",
		{ humanoid, rHumanoid, rigHumanoid },
		{ 1, 0, 0 },
		0x100, 0x200
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Jump",
		"Humanoid",
		{ humanoid, rHumanoid, rHumanoid3, rHumanoid4 },
		{ false, false, true, false },
		0x100, 0x200
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Sit",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ false, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"PlatformStand",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"UseJumpPower",
		"Humanoid",
		{ rHumanoid3, rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, true, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"AutomaticScalingEnabled",
		"Humanoid",
		{ rHumanoid3, rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, true, false, false, false }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"BreakJointsOnDeath",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, true, false, false }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"EvaluateStateMachine",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, false, true, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"RequiresNeck",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ false, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"AutoJumpEnabled",
		"Humanoid",
		{ rHumanoid4, rHumanoid5, rHumanoid6, rHumanoid7 },
		{ true, false, false, true }
	));

	RbxDumper::Offset autoRotateOffset = Helper::DoBasicScan(BasicScanConfig<bool>(
		"AutoRotate",
		"Humanoid",
		{ humanoid, rHumanoid, rigHumanoid, rHumanoid2 },
		{ true, false, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"IsWalking",
		"Humanoid",
		{ humanoid, rHumanoid, rigHumanoid, rHumanoid2, rHumanoid3, rHumanoid4 },
		{ false, true, false, true, false, true },
		autoRotateOffset.found ? autoRotateOffset.value + 1 : 0
	));

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"MoveToPoint",
		"Humanoid",
		{ rHumanoid2 },
		{ Vector3(8282.f, 222.243f, 3.232f)}
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"MoveToPart",
		"Humanoid",
		{ rHumanoid4 },
		{ Roblox::FindFirstChild(workspace, "Position") }
	));

	// Self-calibrating WalkTimer: check for an 8-byte aligned double that changes over time
	// between two reads instead of matching an exact hardcoded 8.0.
	// Prefer the walking NPC (humanoidNoob) first, then fall back to rHumanoid4.
	{
		std::vector<uintptr_t> walkTargets;
		if (Mem::IsValid(humanoidNoob)) walkTargets.push_back(humanoidNoob);
		if (Mem::IsValid(rHumanoid4) && rHumanoid4 != humanoidNoob) walkTargets.push_back(rHumanoid4);

		std::vector<uintptr_t> walkTimerCandidates;
		for (uintptr_t walkTimerTarget : walkTargets) {
			struct DoubleSample { uintptr_t off; double v1; };
			std::vector<DoubleSample> samples;
			for (uintptr_t off = 0x100; off < 0x1000; off += sizeof(double)) {
				bool overlaps = false;
				for (const auto& existing : Globals::offsets.offsets) {
					if (!existing.found || existing.category != "Humanoid") continue;
					const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
					if (off < exEnd && (off + sizeof(double)) > existing.value) {
						overlaps = true;
						break;
					}
				}
				if (overlaps) continue;

				double v1 = 0.0;
				if (Mem::ReadChecked<double>(walkTimerTarget + off, v1) &&
					std::isfinite(v1) && v1 >= 0.0 && v1 <= 1.0e6) {
					samples.push_back({ off, v1 });
				}
			}

			if (!samples.empty()) {
				Sleep(250);
				for (const auto& s : samples) {
					double v2 = 0.0;
					if (Mem::ReadChecked<double>(walkTimerTarget + s.off, v2) &&
						std::isfinite(v2) && v2 >= 0.0 && v2 <= 1.0e6 &&
						std::abs(v2 - s.v1) > 1e-6) {
						walkTimerCandidates.push_back(s.off);
						Logger::Log(Logger::Level::Info,
							"WalkTimer candidate +0x" + Helper::FormatOffsetList({ s.off }).substr(2) +
							": " + std::to_string(s.v1) + " -> " + std::to_string(v2));
					}
				}
			}
			if (!walkTimerCandidates.empty()) break;
		}

		if (walkTimerCandidates.size() == 1) {
			Globals::offsets.Add("WalkTimer", "Humanoid", walkTimerCandidates[0], "double");
		}
		else if (walkTimerCandidates.size() > 1) {
			uintptr_t refValue = 0;
			if (Globals::GetReferenceOffset("Humanoid", "WalkTimer", refValue) &&
				std::find(walkTimerCandidates.begin(), walkTimerCandidates.end(), refValue) != walkTimerCandidates.end()) {
				Logger::Log(Logger::Level::Info,
					"[REFERENCE] Humanoid::WalkTimer -> 0x" + Helper::FormatOffsetList({ refValue }).substr(2));
				Globals::offsets.Add(RbxDumper::Offset("WalkTimer", "Humanoid", refValue, "double",
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
			}
			else {
				Logger::Log(Logger::Level::Warning,
					"[AMBIGUOUS] Humanoid::WalkTimer had " + std::to_string(walkTimerCandidates.size()) +
					" changing doubles: " + Helper::FormatOffsetList(walkTimerCandidates));
				Globals::offsets.Add(RbxDumper::Offset(
					"WalkTimer", "Humanoid", walkTimerCandidates[0], "double",
					RbxDumper::OffsetStatus::Found, true, true,
					"ambiguous (" + std::to_string(walkTimerCandidates.size()) + " changing doubles)",
					RbxDumper::OffsetConfidence::Low));
			}
		}
		else {
			Logger::Log(Logger::Level::Warning, "Failed to find Humanoid::WalkTimer (no changing double found)");
			Globals::offsets.AddNotFound("WalkTimer", "Humanoid", "double");
		}
	}

	RbxDumper::Offset humanoidState = Helper::DoRTTIScan(RTTIScanConfig(
		"HumanoidState",
		"Humanoid",
		{ humanoid },
		{ "RBX::HUMAN::Running" },
		"int"
	));

	uintptr_t humanoidStatePtr = 0;
	if (Mem::IsValid(humanoid) && humanoidState.found) {
		Mem::ReadChecked<uintptr_t>(humanoid + humanoidState.value, humanoidStatePtr);
	}
	Helper::DoBasicScan(BasicScanConfig<int>(
		"HumanoidStateID",
		"Humanoid",
		{ humanoidStatePtr },
		{ 8 },
		0x0, 0x1000, 0x0, false, 0.001f, { "humanoidStatePtr" }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"FloorMaterial",
		"Humanoid",
		{ humanoid },
		{ 1056 }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Occupant",
		"Seat",
		{ seat },
		{ sittingNpcHumanoid }
	));

	uintptr_t vehicleSeat = Roblox::FindFirstChild(workspace, "VehicleSeat");

	Helper::DoBasicScan(BasicScanConfig<float>(
		"MaxSpeed",
		"VehicleSeat",
		{ vehicleSeat },
		{ 47.321f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"SteerFloat",
		"VehicleSeat",
		{ vehicleSeat },
		{ 0.892f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"ThrottleFloat",
		"VehicleSeat",
		{ vehicleSeat },
		{ 0.118f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Torque",
		"VehicleSeat",
		{ vehicleSeat },
		{ 24.234f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"TurnSpeed",
		"VehicleSeat",
		{ vehicleSeat },
		{ 2.992f }
	));

	uintptr_t mouseHit = Roblox::GetFirstChild(Roblox::FindFirstChild(workspace, "MouseHit"));
	std::vector<std::string> parts = splitString2(Roblox::GetName(mouseHit), ',');
	Vector3 mouseHitPos(0.f, 0.f, 0.f);
	bool parsedMouseHit = false;
	if (parts.size() >= 3) {
		try {
			mouseHitPos = Vector3(std::stof(parts[0]), std::stof(parts[1]), std::stof(parts[2]));
			parsedMouseHit = true;
		} catch (...) {
			Logger::Log(Logger::Level::Warning, "Failed to parse MouseHit vector");
		}
	}

	if (parsedMouseHit) {
		Helper::DoBasicScan(BasicScanConfig<Vector3>(
			"TargetPoint",
			"Humanoid",
			{ humanoid },
			{ mouseHitPos }
		));
	} else {
		Globals::offsets.AddNotFound("TargetPoint", "Humanoid", "Vector3");
	}

	uintptr_t stats = Roblox::FindFirstChild(Globals::dataModel, "Stats");
	uintptr_t stats2 = Roblox::FindFirstChild(stats, "PerformanceStats");
	uintptr_t pingBase = Roblox::FindFirstChild(stats2, "Ping");

	// Self-calibrating StatsItem::Value: read candidate doubles twice ~500ms apart,
	// accept plausible values (1..2000 ms) that stay finite across both reads.
	struct PingSample { uintptr_t off; double v1; double v2; };
	std::vector<PingSample> pingCandidates;
	if (Mem::IsValid(pingBase)) {
		std::vector<std::pair<uintptr_t, double>> firstPass;
		for (uintptr_t off = 0x50; off < 0x1000; off += sizeof(double)) {
			double v1 = 0.0;
			if (Mem::ReadChecked<double>(pingBase + off, v1) &&
				std::isfinite(v1) && isInRange(v1, 1.0, 2000.0)) {
				firstPass.push_back({ off, v1 });
			}
		}

		if (!firstPass.empty()) {
			Sleep(500);
			for (const auto& [off, v1] : firstPass) {
				double v2 = 0.0;
				if (Mem::ReadChecked<double>(pingBase + off, v2) &&
					std::isfinite(v2) && isInRange(v2, 1.0, 2000.0)) {
					pingCandidates.push_back({ off, v1, v2 });
				}
			}
		}
	}

	if (pingCandidates.size() == 1) {
		Logger::Log(Logger::Level::Info, "StatsItem::Value ping sample: " +
			std::to_string(pingCandidates[0].v1) + " -> " + std::to_string(pingCandidates[0].v2) + " ms");
		Globals::offsets.Add("Value", "StatsItem", pingCandidates[0].off, "double");
	}
	else if (pingCandidates.size() > 1) {
		std::vector<PingSample> changed;
		std::ostringstream desc;
		for (size_t idx = 0; idx < pingCandidates.size(); ++idx) {
			const auto& p = pingCandidates[idx];
			if (idx > 0) desc << ", ";
			desc << "0x" << std::hex << p.off << std::dec << " (" << p.v1 << " -> " << p.v2 << " ms)";
			if (std::abs(p.v2 - p.v1) > 1e-6) changed.push_back(p);
		}
		Logger::Log(Logger::Level::Info, "StatsItem::Value candidates: " + desc.str());

		if (changed.size() == 1) {
			Globals::offsets.Add("Value", "StatsItem", changed[0].off, "double");
		}
		else {
			// Cross-check sibling PerformanceStats items (e.g. CPU, Memory) and reference tie-break.
			std::vector<uintptr_t> siblingStats;
			for (uintptr_t child : Roblox::GetChildren(stats2)) {
				if (Mem::IsValid(child) && child != pingBase) siblingStats.push_back(child);
			}
			std::vector<PingSample> crossValid;
			const auto& pool = !changed.empty() ? changed : pingCandidates;
			for (const auto& p : pool) {
				bool okAll = !siblingStats.empty();
				for (uintptr_t sib : siblingStats) {
					double sv = 0.0;
					if (!Mem::ReadChecked<double>(sib + p.off, sv) || !std::isfinite(sv) || sv < 0.0 || sv > 1.0e8) {
						okAll = false;
						break;
					}
				}
				if (okAll) crossValid.push_back(p);
			}

			uintptr_t refValue = 0;
			bool matchedRef = false;
			if (Globals::GetReferenceOffset("StatsItem", "Value", refValue)) {
				for (const auto& p : pool) {
					if (p.off == refValue) { matchedRef = true; break; }
				}
			}

			if (crossValid.size() == 1) {
				Globals::offsets.Add(RbxDumper::Offset("Value", "StatsItem", crossValid[0].off, "double",
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::High));
			}
			else if (matchedRef) {
				Logger::Log(Logger::Level::Info,
					"[REFERENCE] StatsItem::Value -> 0x" + Helper::FormatOffsetList({ refValue }).substr(2) +
					" (previous version, confirmed by live scan)");
				Globals::offsets.Add(RbxDumper::Offset("Value", "StatsItem", refValue, "double",
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
			}
			else {
				Logger::Log(Logger::Level::Warning,
					"[AMBIGUOUS] StatsItem::Value matched " + std::to_string(pingCandidates.size()) + " plausible doubles");
				Globals::offsets.Add(RbxDumper::Offset(
					"Value", "StatsItem", pool[0].off, "double",
					RbxDumper::OffsetStatus::Found, true, true,
					"ambiguous (" + std::to_string(pingCandidates.size()) + " candidates)",
					RbxDumper::OffsetConfidence::Low));
			}
		}
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find StatsItem::Value");
		Globals::offsets.AddNotFound("Value", "StatsItem", "double");
	}

	uintptr_t backpack = Roblox::FindFirstChild(localPlayer, "Backpack");

	uintptr_t tool = Roblox::FindFirstChild(backpack, "Tool");
	uintptr_t tool2 = Roblox::FindFirstChild(backpack, "Tool2");
	uintptr_t tool3 = Roblox::FindFirstChild(backpack, "Tool3");
	uintptr_t tool4 = Roblox::FindFirstChild(backpack, "Tool4");

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Tooltip",
		"Tool",
		{ tool },
		{ "meow" }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"TextureId",
		"Tool",
		{ tool },
		{ "rbxassetid://73879578225090" }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"Grip",
		"Tool",
		{ tool },
		{ Vector3(67, 69, 420) }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Enabled",
		"Tool",
		{ tool, tool2, tool3, tool4 },
		{ true, false, true, false }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"CanBeDropped",
		"Tool",
		{ tool, tool2, tool3, tool4 },
		{ false, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"ManualActivationOnly",
		"Tool",
		{ tool, tool2, tool3, tool4 },
		{ true, false, true, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"RequiresHandle",
		"Tool",
		{ tool, tool2, tool3, tool4 },
		{ true, true, false, true }
	));

	uintptr_t clothing = Roblox::FindFirstChild(workspace, "Clothing");

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Template",
		"Clothing",
		{ clothing },
		{ "rbxassetid://73879578225090" }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"Color3",
		"Clothing",
		{ clothing },
		{ Color3(17, 199, 255) }
	));

	uintptr_t characterMesh = Roblox::FindFirstChild(workspace, "CharacterMesh");
	uintptr_t characterMesh2 = Roblox::FindFirstChild(workspace, "CharacterMesh2");

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"BaseTextureId",
		"CharacterMesh",
		{ characterMesh },
		{ "rbxassetid://3242" }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"OverlayTextureId",
		"CharacterMesh",
		{ characterMesh },
		{ "rbxassetid://2732" }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"MeshId",
		"CharacterMesh",
		{ characterMesh },
		{ "rbxassetid://5867" }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"BodyPart",
		"CharacterMesh",
		{ characterMesh, characterMesh2 },
		{ 3, 5 }
	));
}
