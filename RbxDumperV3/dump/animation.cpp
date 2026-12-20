#include "../globals.h"

void Dump::Animation() {
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t animation = Roblox::FindFirstChild(workspace, "Animation");

	Helper::DoBasicScan(BasicScanConfig<string>(
		"AnimationId",
		"Misc",
		{ animation },
		{ "rbxassetid://121903298942078" }
	));

	const auto valueOffEntry = Globals::offsets.get("Value", "Misc");

	auto readTrack = [workspace, valueOffEntry](const char* holderName) -> uintptr_t {
		if (!valueOffEntry.found) return 0;
		uintptr_t holder = Roblox::FindFirstChild(workspace, holderName);
		uintptr_t track = 0;
		if (Mem::IsValid(holder)) Mem::ReadChecked<uintptr_t>(holder + valueOffEntry.value, track);
		return track;
	};

	uintptr_t animationTrack = readTrack("AnimationTrackHolder");
	uintptr_t animationTrack2 = readTrack("AnimationTrackHolder2");
	uintptr_t animationTrack3 = readTrack("AnimationTrackHolder3");
	uintptr_t animationTrack4 = readTrack("AnimationTrackHolder4");

	uintptr_t rig = Roblox::FindFirstChild(workspace, "Rig");
	uintptr_t humanoid = Roblox::FindFirstChild(rig, "Humanoid");
	uintptr_t animator = Roblox::FindFirstChild(humanoid, "Animator");

	if (Mem::IsValid(animationTrack) && Mem::IsValid(animation)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"Animation",
			"AnimationTrack",
			{ animationTrack },
			{ animation }
		));
	}
	else {
		Globals::offsets.AddNotFound("Animation", "AnimationTrack", "unsigned __int64");
	}

	if (Mem::IsValid(animationTrack) && Mem::IsValid(animator)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"Animator",
			"AnimationTrack",
			{ animationTrack },
			{ animator }
		));
	}
	else {
		Globals::offsets.AddNotFound("Animator", "AnimationTrack", "unsigned __int64");
	}

	const auto speedOff = Helper::DoBasicScan(BasicScanConfig<float>(
		"Speed",
		"AnimationTrack",
		{ animationTrack },
		{ 6.218f }
	));
	Globals::offsets.AddDerived(
		"TimePosition",
		"AnimationTrack",
		speedOff.found ? (speedOff.value + sizeof(float)) : 0,
		"float",
		speedOff.found
	);

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Looped",
		"AnimationTrack",
		{ animationTrack, animationTrack2, animationTrack3, animationTrack4 },
		{ true, false, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"IsPlaying",
		"AnimationTrack",
		{ animationTrack, animationTrack2, animationTrack3, animationTrack4 },
		{ true, false, false, true },
		0x200
	));

	uintptr_t activeAnimationsOffset = 0;
	bool foundActive = false;
	if (Mem::IsValid(animator)) {
		for (int i = 0x600; i < 0x1000; i += sizeof(uintptr_t)) {
			uintptr_t head = 0;
			if (!Mem::ReadChecked<uintptr_t>(animator + i, head) || !Mem::IsValid(head)) continue;
			uintptr_t node = 0;
			if (!Mem::ReadChecked<uintptr_t>(head, node)) continue;

			size_t guard = 0;
			while (Mem::IsValid(node) && node != head && guard++ < 4096) {
				uintptr_t track = 0;
				if (Mem::ReadChecked<uintptr_t>(node + 0x10, track) &&
					Mem::IsValid(track) && Roblox::GetName(track) == "Animation") {
					activeAnimationsOffset = i;
					foundActive = true;
					break;
				}

				uintptr_t next = 0;
				if (!Mem::ReadChecked<uintptr_t>(node, next) || next == node) break;
				node = next;
			}

			if (foundActive) break;
		}
	}

	if (foundActive) {
		Globals::offsets.Add("ActiveAnimations", "Animator", activeAnimationsOffset, "unsigned __int64");
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find Animator::ActiveAnimations");
		Globals::offsets.AddNotFound("ActiveAnimations", "Animator", "unsigned __int64");
	}
}
