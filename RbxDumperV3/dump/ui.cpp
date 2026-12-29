#include "../globals.h"
#include <algorithm>

static Vector2 scaleFromBaseResolution(const UDim2& udim, float yTopOffset = 0.f)
{
	constexpr float topBarInset = 58.f;
	const float w = Globals::windowResolution.x;
	const float h = (std::max)(0.f, Globals::windowResolution.y - topBarInset);

	return {
		udim.x.scale * w + static_cast<float>(udim.x.offset),
		yTopOffset + udim.y.scale * h + static_cast<float>(udim.y.offset)
	};
}

void Dump::UI() {
	uintptr_t localPlayer = Roblox::GetLocalPlayer();
	uintptr_t playerGui = Mem::IsValid(localPlayer) ? Roblox::FindFirstChild(localPlayer, "PlayerGui") : 0;

	uintptr_t freecam = Mem::IsValid(playerGui) ? Roblox::FindFirstChild(playerGui, "Freecam") : 0;
	uintptr_t enabledUi = Mem::IsValid(playerGui) ? Roblox::FindFirstChild(playerGui, "Enabled") : 0;
	uintptr_t disabledUi = Mem::IsValid(playerGui) ? Roblox::FindFirstChild(playerGui, "NotEnabled") : 0;

	if (!Mem::IsValid(localPlayer)) {
		Logger::Log(Logger::Level::Warning, "ScreenGui_Enabled: LocalPlayer is invalid/not resolved");
	}
	else if (!Mem::IsValid(playerGui)) {
		Logger::Log(Logger::Level::Warning, "ScreenGui_Enabled: PlayerGui missing under LocalPlayer");
	}
	else {
		if (!Mem::IsValid(freecam)) Logger::Log(Logger::Level::Warning, "ScreenGui_Enabled: missing PlayerGui.Freecam");
		if (!Mem::IsValid(enabledUi)) Logger::Log(Logger::Level::Warning, "ScreenGui_Enabled: missing PlayerGui.Enabled");
		if (!Mem::IsValid(disabledUi)) Logger::Log(Logger::Level::Warning, "ScreenGui_Enabled: missing PlayerGui.NotEnabled");
	}

	if (!Mem::IsValid(freecam)) {
		const uintptr_t coreGui = Roblox::FindFirstChild(Globals::dataModel, "CoreGui");
		if (Mem::IsValid(coreGui)) {
			for (const char* sgName : { "TopBarApp", "RobloxGui" }) {
				const uintptr_t cand = Roblox::FindFirstChild(coreGui, sgName);
				if (Mem::IsValid(cand) && Roblox::GetClassN(cand) == "ScreenGui") {
					freecam = cand;
					Logger::Log(Logger::Level::Info, std::string("ScreenGui_Enabled: substituting CoreGui.") + sgName + " for missing Freecam");
					break;
				}
			}
		}
	}

	if (Mem::IsValid(freecam) && Mem::IsValid(enabledUi) && Mem::IsValid(disabledUi)) {
		Helper::DoBasicScan(BasicScanConfig<bool>(
			"ScreenGui_Enabled",
			"GuiObject",
			{ freecam, enabledUi, disabledUi },
			{ true, true, false },
			0x300, 0x1000, 0x0, false, 0.001f,
			{ "Freecam", "Enabled", "NotEnabled" }
		));
	}
	else if (Mem::IsValid(enabledUi) && Mem::IsValid(disabledUi)) {
		Helper::DoBasicScan(BasicScanConfig<bool>(
			"ScreenGui_Enabled",
			"GuiObject",
			{ enabledUi, disabledUi },
			{ true, false },
			0x300, 0x1000, 0x0, false, 0.001f,
			{ "Enabled", "NotEnabled" }
		));
	}
	else {
		Globals::offsets.AddNotFound("ScreenGui_Enabled", "GuiObject", "bool");
	}

	uintptr_t testFrame1 = Roblox::FindFirstChild(enabledUi, "Frame");
	const UDim2 framePosUdim{ {0.144f, 27}, {0.122f, 87} };
	const UDim2 frameSizeUdim{ {0.433f, 100}, {0.211f, 100} };

	Helper::DoBasicScan(BasicScanConfig<UDim2>(
		"Position",
		"GuiObject",
		{ testFrame1 },
		{ framePosUdim },
		0x0, 0x1000, 0x0, false, 0.001f, { "testFrame1" }
	));

	Helper::DoBasicScan(BasicScanConfig<UDim2>(
		"Size",
		"GuiObject",
		{ testFrame1 },
		{ frameSizeUdim },
		0x0, 0x1000, 0x0, false, 0.001f, { "testFrame1" }
	));

	uintptr_t visibleFrame = Roblox::FindFirstChild(enabledUi, "Visible");
	uintptr_t invisibleFrame = Roblox::FindFirstChild(enabledUi, "NotVisible");
	uintptr_t imageLabel = Roblox::FindFirstChild(enabledUi, "ImageLabel");
	uintptr_t textLabel = Roblox::FindFirstChild(enabledUi, "TextLabel");

	bool visibleFound = false;
	if (Mem::IsValid(visibleFrame) && Mem::IsValid(testFrame1) && Mem::IsValid(imageLabel) &&
		Mem::IsValid(textLabel) && Mem::IsValid(invisibleFrame)) {
		visibleFound = Helper::DoBasicScan(BasicScanConfig<bool>(
			"Visible",
			"GuiObject",
			{ visibleFrame, testFrame1, imageLabel, textLabel, invisibleFrame },
			{ true, true, true, true, false },
			0x80, 0x2000, 0x0, false, 0.001f,
			{ "visibleFrame", "testFrame1", "imageLabel", "textLabel", "invisibleFrame" }
		)).found;
	}
	else {
		visibleFound = Helper::DoBasicScan(BasicScanConfig<bool>(
			"Visible",
			"GuiObject",
			{ visibleFrame, testFrame1, invisibleFrame },
			{ true, true, false },
			0x80, 0x2000, 0x0, false, 0.001f,
			{ "visibleFrame", "testFrame1", "invisibleFrame" }
		)).found;
	}

	// Fallback: if Visible was packed into a bitflag byte, match a unique bit (1 on visible objects, 0 on invisibleFrame).
	if (!visibleFound && Mem::IsValid(visibleFrame) && Mem::IsValid(testFrame1) &&
		Mem::IsValid(imageLabel) && Mem::IsValid(textLabel) && Mem::IsValid(invisibleFrame)) {
		std::vector<uintptr_t> bitCands;
		for (uintptr_t off = 0x80; off < 0x2000; ++off) {
			bool overlaps = false;
			for (const auto& existing : Globals::offsets.offsets) {
				if (!existing.found || existing.category != "GuiObject") continue;
				const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
				if (off < exEnd && (off + 1) > existing.value) { overlaps = true; break; }
			}
			if (overlaps) continue;
			uint8_t b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0;
			if (!Mem::ReadChecked<uint8_t>(visibleFrame + off, b0) ||
				!Mem::ReadChecked<uint8_t>(testFrame1 + off, b1) ||
				!Mem::ReadChecked<uint8_t>(imageLabel + off, b2) ||
				!Mem::ReadChecked<uint8_t>(textLabel + off, b3) ||
				!Mem::ReadChecked<uint8_t>(invisibleFrame + off, b4)) continue;
			const uint8_t mask = static_cast<uint8_t>((b0 & b1 & b2 & b3) & ~b4);
			if (mask != 0) bitCands.push_back(off);
		}
		if (bitCands.size() == 1) {
			Logger::Log(Logger::Level::Info, "[SELF-CAL] GuiObject::Visible matched as bitflag byte at 0x" +
				Helper::FormatOffsetList({ bitCands[0] }).substr(2));
			Globals::offsets.Add("Visible", "GuiObject", bitCands[0], "BYTE");
		}
		else if (bitCands.size() > 1) {
			uintptr_t refVis = 0;
			if (Globals::GetReferenceOffset("GuiObject", "Visible", refVis) &&
				std::find(bitCands.begin(), bitCands.end(), refVis) != bitCands.end()) {
				Logger::Log(Logger::Level::Info, "[REFERENCE] GuiObject::Visible bitflag -> 0x" +
					Helper::FormatOffsetList({ refVis }).substr(2));
				Globals::offsets.Add(RbxDumper::Offset("Visible", "GuiObject", refVis, "BYTE",
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
			}
		}
	}

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Image",
		"GuiObject",
		{ imageLabel },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "imageLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Text",
		"GuiObject",
		{ textLabel },
		{ "RbxDumper" },
		0x0, 0x1000, 0x0, false, 0.001f, { "textLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"RichText",
		"GuiObject",
		{ textLabel },
		{ "<b>RbxDumper</b>" },
		0x0, 0x1000, 0x0, false, 0.001f, { "textLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"BackgroundColor3",
		"GuiObject",
		{ visibleFrame },
		{ Color3{ 0.752941f, 0.752941f, 0.752941f } },
		0x0, 0x1000, 0x0, false, 0.01f, { "visibleFrame" }
	));

	// Scan BackgroundTransparency before BorderColor3 so BorderColor3 cannot collide with it at 0x2e4.
	Helper::DoBasicScan(BasicScanConfig<float>(
		"BackgroundTransparency",
		"GuiObject",
		{ testFrame1 },
		{ 0.752f },
		0x0, 0x1000, 0x0, false, 0.001f, { "testFrame1" }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"BorderColor3",
		"GuiObject",
		{ testFrame1 },
		{ Color3{ 0.752941f, 0.752941f, 0.752941f } },
		0x0, 0x1000, 0x0, false, 0.01f, { "testFrame1" }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"TextColor3",
		"GuiObject",
		{ textLabel },
		{ Color3{ 0.752941f, 0.752941f, 0.752941f } },
		0x0, 0x1000, 0x0, false, 0.01f, { "textLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"LayoutOrder",
		"GuiObject",
		{ textLabel },
		{ -286 },
		0x0, 0x1000, 0x0, false, 0.001f, { "textLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"ZIndex",
		"GuiObject",
		{ testFrame1 },
		{ 67 },
		0x0, 0x1000, 0x0, false, 0.001f, { "testFrame1" }
	));

	const auto rotationEntry = Helper::DoBasicScan(BasicScanConfig<float>(
		"Rotation",
		"GuiObject",
		{ textLabel },
		{ 9.72f },
		0x0, 0x1000, 0x0, false, 0.01f, { "textLabel" }
	));

	const Vector2 absSize = scaleFromBaseResolution(frameSizeUdim, 0.f);
	const Vector2 absPos = scaleFromBaseResolution(framePosUdim, 58.f);

	// Prefer full Vector2 match (both X and Y) before single-axis float fallback to avoid false positives.
	auto findUniqueVec2 = [&](const char* fieldName, uintptr_t target, const std::vector<Vector2>& expectedOptions, float tol) -> bool {
		if (!Mem::IsValid(target)) return false;
		std::vector<uintptr_t> hits;
		for (const auto& exp : expectedOptions) {
			for (uintptr_t off = 0x0; off < 0x1000; off += alignof(Vector2)) {
				bool overlaps = false;
				for (const auto& existing : Globals::offsets.offsets) {
					if (!existing.found || existing.category != "GuiBase2D") continue;
					const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
					if (off < exEnd && (off + sizeof(Vector2)) > existing.value) { overlaps = true; break; }
				}
				if (overlaps) continue;
				Vector2 v{};
				if (Mem::ReadChecked<Vector2>(target + off, v) && v.Equals(exp, tol)) {
					if (std::find(hits.begin(), hits.end(), off) == hits.end()) hits.push_back(off);
				}
			}
			if (!hits.empty()) break;
		}
		if (hits.size() == 1) {
			Globals::offsets.Add(fieldName, "GuiBase2D", hits[0], "Vector2");
			return true;
		}
		if (hits.size() > 1) {
			uintptr_t refVal = 0;
			if (Globals::GetReferenceOffset("GuiBase2D", fieldName, refVal) &&
				std::find(hits.begin(), hits.end(), refVal) != hits.end()) {
				Globals::offsets.Add(RbxDumper::Offset(fieldName, "GuiBase2D", refVal, "Vector2",
					RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
				return true;
			}
		}
		return false;
	};

	if (!findUniqueVec2("AbsoluteSize", testFrame1, { absSize, scaleFromBaseResolution(frameSizeUdim, 0.f) }, 8.f)) {
		const auto absSizeRes = Helper::DoBasicScan(BasicScanConfig<float>(
			"AbsoluteSize",
			"GuiBase2D",
			{ testFrame1 },
			{ absSize.x },
			0x0, 0x1000, 0x0, false, 10.f, { "testFrame1" }
		));
		if (!absSizeRes.found) {
			Helper::LogSizeCandidates("GuiObject(testFrame1)", testFrame1, absSize.x, absSize.y);
		}
	}

	const Vector2 absPosNoInset = scaleFromBaseResolution(framePosUdim, 0.f);
	if (!findUniqueVec2("AbsolutePosition", testFrame1, { absPos, absPosNoInset }, 8.f)) {
		Helper::DoBasicScan(BasicScanConfig<float>(
			"AbsolutePosition",
			"GuiBase2D",
			{ testFrame1 },
			{ absPos.x },
			0x0, 0x1000, 0x0, false, 10.f, { "testFrame1" }
		));
	}

	Globals::offsets.AddDerived("AbsoluteRotation", "GuiBase2D", rotationEntry.value, "float", rotationEntry.found);

	uintptr_t textBox = Roblox::FindFirstChild(enabledUi, "TextBox");
	uintptr_t uis = Roblox::FindFirstChild(Globals::dataModel, "UserInputService");

	bool found = false;
	if (Mem::IsValid(uis) && Mem::IsValid(textBox)) {
		for (int i = 0x200; i < 0x400; i += sizeof(uintptr_t))
		{
			uintptr_t wis = 0;
			if (!Mem::ReadChecked<uintptr_t>(uis + i, wis) || !Mem::IsValid(wis)) continue;
			for (int j = 0x20; j < 0x50; j += sizeof(uintptr_t))
			{
				uintptr_t focused = 0;
				if (Mem::ReadChecked<uintptr_t>(wis + j, focused) && focused == textBox)
				{
					Globals::offsets.Add("WindowInputState", "UserInputService", i, "unsigned __int64");
					Globals::offsets.Add("CurrentTextBox", "WindowInputState", j, "unsigned __int64");
					found = true;
					break;
				}
			}

			if (found) break;
		}
	}

	if (!found) {
		Globals::offsets.AddNotFound("WindowInputState", "UserInputService", "unsigned __int64");
		Globals::offsets.AddNotFound("CurrentTextBox", "WindowInputState", "unsigned __int64");
	}

	const auto currentText = Globals::offsets.get("CurrentTextBox", "WindowInputState");
	const bool capsValid = currentText.found && currentText.value >= 0x8;
	Globals::offsets.AddDerived("CapsLock", "WindowInputState", capsValid ? currentText.value - 0x8 : 0, "bool", capsValid);

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t decal = Roblox::FindFirstChild(workspace, "Decal");

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Decal_Texture",
		"Textures",
		{ decal },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "decal" }
	));

	uintptr_t texture = Roblox::FindFirstChild(workspace, "Texture");

	Helper::DoBasicScan(BasicScanConfig<std::string>(
		"Texture_Texture",
		"Textures",
		{ texture },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "texture" }
	));
}
