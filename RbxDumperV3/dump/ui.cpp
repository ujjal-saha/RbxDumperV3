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

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"ScreenGui_Enabled",
		"GuiObject",
		{ freecam, enabledUi, disabledUi },
		{ true, true, false },
		0x300, 0x1000, 0x0, false, 0.001f,
		{ "Freecam", "Enabled", "NotEnabled" }
	));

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

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Visible",
		"GuiObject",
		{ visibleFrame, testFrame1, invisibleFrame },
		{ true, true, false },
		0x400, 0x1000, 0x0, false, 0.001f,
		{ "visibleFrame", "testFrame1", "invisibleFrame" }
	));

	uintptr_t imageLabel = Roblox::FindFirstChild(enabledUi, "ImageLabel");

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Image",
		"GuiObject",
		{ imageLabel },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "imageLabel" }
	));

	uintptr_t textLabel = Roblox::FindFirstChild(enabledUi, "TextLabel");

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Text",
		"GuiObject",
		{ textLabel },
		{ "RbxDumper" },
		0x0, 0x1000, 0x0, false, 0.001f, { "textLabel" }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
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

	Helper::DoBasicScan(BasicScanConfig<float>(
		"AbsoluteSize",
		"GuiBase2D",
		{ testFrame1 },
		{ absSize.x },
		0x0, 0x1000, 0x0, false, 10.f, { "testFrame1" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"AbsolutePosition",
		"GuiBase2D",
		{ testFrame1 },
		{ absPos.x },
		0x0, 0x1000, 0x0, false, 10.f, { "testFrame1" }
	));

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

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Decal_Texture",
		"Textures",
		{ decal },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "decal" }
	));

	uintptr_t texture = Roblox::FindFirstChild(workspace, "Texture");

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Texture_Texture",
		"Textures",
		{ texture },
		{ "rbxassetid://73879578225090" },
		0x0, 0x1000, 0x0, false, 0.001f, { "texture" }
	));
}
