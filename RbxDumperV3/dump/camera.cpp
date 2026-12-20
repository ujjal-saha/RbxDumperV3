#include "../globals.h"
#include <cmath>

void Dump::Camera() {
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t currentCamera = Roblox::FindFirstChild(workspace, "Camera");

	if (Mem::IsValid(workspace) && Mem::IsValid(currentCamera)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"CurrentCamera",
			"Workspace",
			{ workspace },
			{ currentCamera },
			0x0, 0x1000, 0x0, false, 0.001f, { "workspace" }
		));
	}
	else {
		Globals::offsets.AddNotFound("CurrentCamera", "Workspace", "unsigned __int64");
	}

	uintptr_t camRotOffset = 0;
	bool foundCamRot = false;
	if (Mem::IsValid(currentCamera)) {
		while (camRotOffset < 0x1000) {
			Matrix3x3 rotation{};
			if (Mem::ReadChecked<Matrix3x3>(currentCamera + camRotOffset, rotation)) {
				Vector3 rotationVector = rotation.MatrixToEulerAngles();
				if (std::isfinite(rotationVector.x) && abs(rotationVector.x - 15) <= 0.1f) {
					foundCamRot = true;
					break;
				}
			}

			camRotOffset += sizeof(float);
		}
	}
	if (foundCamRot) {
		Globals::offsets.Add("Rotation", "Camera", camRotOffset, "Matrix3x3");
	}
	else {
		camRotOffset = 0;
		Logger::Log(Logger::Level::Warning, "CameraRotation dump stalled, try rejoining the game.");
		Globals::offsets.AddNotFound("Rotation", "Camera", "Matrix3x3");
	}

	// Camera::Position: a CFrame is a 3x3 rotation followed by the position vector, so the
	// position sits right after Rotation. Derived from the 22-03-13 log (Rotation 0xc0, vec3 at 0xe4).
	// The old scan matched a hardcoded (0, 7.733, 12.074), which depends on the avatar, so it is
	// only kept as a fallback.
	bool foundCamPos = false;
	if (foundCamRot && Mem::IsValid(currentCamera)) {
		const uintptr_t camPosOffset = camRotOffset + sizeof(Matrix3x3);
		Vector3 camPos{};
		if (Mem::ReadChecked<Vector3>(currentCamera + camPosOffset, camPos)) {
			const bool finite = std::isfinite(camPos.x) && std::isfinite(camPos.y) && std::isfinite(camPos.z);
			const bool plausible = finite &&
				std::abs(camPos.x) < 1.0e6f && std::abs(camPos.y) < 1.0e6f && std::abs(camPos.z) < 1.0e6f &&
				(camPos.x != 0.f || camPos.y != 0.f || camPos.z != 0.f);

			if (plausible) {
				Globals::offsets.AddDerived("Position", "Camera", camPosOffset, "Vector3", true);
				foundCamPos = true;
			}
		}
	}

	if (!foundCamPos) {
		Logger::Log(Logger::Level::Warning, "Camera::Position not found after Rotation, falling back to the fixed-value scan");
		Helper::DoBasicScan(BasicScanConfig<Vector3>(
			"Position",
			"Camera",
			{ currentCamera },
			{ Vector3(0.f, 7.733f, 12.074f) }
		));
	}

	uintptr_t localPlayer = Roblox::GetLocalPlayer();
	uintptr_t character = Mem::IsValid(localPlayer) ? Roblox::FindFirstChild(workspace, Roblox::GetName(localPlayer)) : 0;
	uintptr_t humanoid = Mem::IsValid(character) ? Roblox::FindFirstChild(character, "Humanoid") : 0;

	if (Mem::IsValid(currentCamera) && Mem::IsValid(humanoid)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"CameraSubject",
			"Camera",
			{ currentCamera },
			{ humanoid },
			0x0, 0x1000, 0x0, false, 0.001f, { "currentCamera" }
		));
	}
	else {
		Globals::offsets.AddNotFound("CameraSubject", "Camera", "unsigned __int64");
	}

	Helper::DoBasicScan(BasicScanConfig<float>(
		"FieldOfView",
		"Camera",
		{ currentCamera },
		{ 1.3166f }
	));

	float imagePlaneDepth = 1.0f / (2.0f * tanf(1.3166f / 2.0f));
	Helper::DoBasicScan(BasicScanConfig<float>(
		"ImagePlaneDepth",
		"Camera",
		{ currentCamera },
		{ imagePlaneDepth }
	));

	RbxDumper::Offset zoomMinDistance = Helper::DoBasicScan(BasicScanConfig<float>(
		"MinZoomDistance",
		"Player",
		{ localPlayer },
		{ 0.528f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"MaxZoomDistance",
		"Player",
		{ localPlayer },
		{ 128.f }
	));

	Helper::DoBasicScan(BasicScanConfig<__int32>(
		"CameraMode",
		"Player",
		{ localPlayer },
		{ 0 },
		zoomMinDistance.found ? zoomMinDistance.value + sizeof(float) : 0
	));

	Helper::DoBasicScan(BasicScanConfig<__int32>(
		"CameraType",
		"Camera",
		{ currentCamera },
		{ 5 },
		0x100
	));

	Globals::UpdateResolution();

	Helper::DoBasicScan(BasicScanConfig<int16_t>(
		"Viewport",
		"Camera",
		{ currentCamera },
		{ static_cast<int16_t>(Globals::windowWidth) }
	));

	Helper::LogSizeCandidates("Camera", currentCamera, Globals::windowResolution.x, Globals::windowResolution.y);

	Helper::DoBasicScan(BasicScanConfig<Vector2>(
		"ViewportSize",
		"Camera",
		{ currentCamera },
		{ Globals::windowResolution }
	));
}
