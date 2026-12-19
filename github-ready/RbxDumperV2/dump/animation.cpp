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

	uintptr_t valueOffset = Globals::offsets.get("Value", "Misc").value;

	auto readTrack = [workspace, valueOffset](const char* holderName) -> uintptr_t {
		if (!valueOffset) return 0;
		uintptr_t holder = Roblox::FindFirstChild(workspace, holderName);
		return Mem::IsValid(holder) ? Mem::Read<uintptr_t>(holder + valueOffset) : 0;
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
		Globals::offsets.add("Animation", "AnimationTrack", 0, "unsigned __int64");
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
		Globals::offsets.add("Animator", "AnimationTrack", 0, "unsigned __int64");
	}

	uintptr_t speedOff = Helper::DoBasicScan(BasicScanConfig<float>(
		"Speed",
		"AnimationTrack",
		{ animationTrack },
		{ 6.218f }
	)).value;
	Globals::offsets.add("TimePosition", "AnimationTrack", speedOff ? (speedOff + 4) : 0, "float");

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
	if (Mem::IsValid(animator)) {
		bool found = false;
		for (int i = 0x600; i < 0x1000; i++) {
			uintptr_t head = Mem::Read<uintptr_t>(animator + i);
			if (!Mem::IsValid(head)) continue;
			uintptr_t node = Mem::Read<uintptr_t>(head);

			size_t guard = 0;
			while (Mem::IsValid(node) && node != head && guard++ < 4096) {
				uintptr_t track = Mem::Read<uintptr_t>(node + 0x10);
				if (Mem::IsValid(track) && Roblox::GetName(track) == "Animation") {
					activeAnimationsOffset = i;
					found = true;
					break;
				}

				uintptr_t next = Mem::Read<uintptr_t>(node);
				if (next == node) break;
				node = next;
			}

			if (found) break;
		}
	}

	if (!activeAnimationsOffset) {
		Logger::Log(Logger::Level::Warning, "Failed to find Animator::ActiveAnimations");
	}
	Globals::offsets.add("ActiveAnimations", "Animator", activeAnimationsOffset, "unsigned __int64");
}
