#include "../globals.h"

void Dump::Workspace() {
	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");

	uintptr_t pointer2Offset = 0;
	uintptr_t realGravityOffset = 0;
	bool foundWorld = false;
	if (Mem::IsValid(workspace)) {
		while (pointer2Offset < 0x1000) {
			uintptr_t pointer2 = 0;
			if (!Mem::ReadChecked<uintptr_t>(workspace + pointer2Offset, pointer2) || !Mem::IsValid(pointer2)) {
				pointer2Offset += sizeof(uintptr_t);
				continue;
			}

			for (int i = 0; i < 0x300; i += sizeof(float)) {
				float gravity = 0.0f;
				if (Mem::ReadChecked<float>(pointer2 + i, gravity) && std::isfinite(gravity) && abs(gravity - 165.231f) <= 0.001f) {
					realGravityOffset = i;
					foundWorld = true;
					break;
				}
			}

			if (foundWorld) break;
			pointer2Offset += sizeof(uintptr_t);
		}
	}
	if (foundWorld) {
		Globals::offsets.Add("World", "Workspace", pointer2Offset, "unsigned __int64");
		Globals::offsets.Add("Gravity", "World", realGravityOffset, "float");
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find Workspace::World");
		Globals::offsets.AddNotFound("World", "Workspace", "unsigned __int64");
		Globals::offsets.AddNotFound("Gravity", "World", "float");
	}

	uintptr_t world = 0;
	if (foundWorld && Mem::IsValid(workspace)) {
		Mem::ReadChecked<uintptr_t>(workspace + pointer2Offset, world);
	}

	Helper::DoBasicScan(BasicScanConfig<float>(
		"worldStepsPerSec",
		"World",
		{ world },
		{ 240.f },
		0x600, 0x1000, 0x0, false, 0.001f, { "world" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"FallenPartsDestroyHeight",
		"World",
		{ world },
		{ -231.232f },
		0x0, 0x1000, 0x0, false, 0.001f, { "world" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"ReadOnlyGravity",
		"Workspace",
		{ workspace },
		{ 165.231f },
		0x0, 0x1000, 0x0, false, 0.001f, { "workspace" }
	));

	uintptr_t gameTimeFolder = Roblox::FindFirstChild(workspace, "GameTime");
	uintptr_t part = Roblox::GetFirstChild(gameTimeFolder);

	double realGameTime = 0.0;
	bool parsedGameTime = false;
	try {
		realGameTime = stod(Roblox::GetName(part));
		parsedGameTime = true;
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse GameTime");
	}
	if (parsedGameTime) {
		Helper::DoBasicScan(BasicScanConfig<double>(
			"DistributedGameTime",
			"Workspace",
			{ workspace },
			{ realGameTime },
			0x0, 0x1000, 0x0, false, 2.f, { "workspace" }
		));
	} else {
		Globals::offsets.AddNotFound("DistributedGameTime", "Workspace", "double");
	}

	// Widen AirProperties scan to full World object (0x0..0x1000), and fallback to Workspace itself.
	uintptr_t airOffset = 0;
	uintptr_t airDensityOffset = 0;
	uintptr_t air = 0;
	bool foundAir = false;
	bool airOnWorkspace = false;

	auto tryFindAirProperties = [&](uintptr_t ownerBase, bool isWorkspace) -> bool {
		if (!Mem::IsValid(ownerBase)) return false;
		for (int i = 0x0; i < 0x1000; i += sizeof(uintptr_t)) {
			uintptr_t candidateAir = 0;
			if (!Mem::ReadChecked<uintptr_t>(ownerBase + i, candidateAir) || !Mem::IsValid(candidateAir)) continue;

			for (int j = 0x8; j < 0x200; j += sizeof(float)) {
				float airDensity = 0.0f;
				if (Mem::ReadChecked<float>(candidateAir + j, airDensity) &&
					std::isfinite(airDensity) &&
					abs(airDensity - 0.201f) <= 0.001f) {
					airOffset = i;
					airDensityOffset = j;
					air = candidateAir;
					airOnWorkspace = isWorkspace;
					return true;
				}
			}
		}
		return false;
	};

	foundAir = tryFindAirProperties(world, false);
	if (!foundAir) {
		foundAir = tryFindAirProperties(workspace, true);
	}

	if (foundAir) {
		if (airOnWorkspace) {
			Logger::Log(Logger::Level::Info, "AirProperties found on Workspace (not World)");
			Globals::offsets.Add("AirProperties", "Workspace", airOffset, "unsigned __int64");
			Globals::offsets.AddNotFound("AirProperties", "World", "unsigned __int64");
		}
		else {
			Globals::offsets.Add("AirProperties", "World", airOffset, "unsigned __int64");
		}
		Globals::offsets.Add("AirDensity", "AirProperties", airDensityOffset, "float");
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find World::AirProperties");
		Globals::offsets.AddNotFound("AirProperties", "World", "unsigned __int64");
		Globals::offsets.AddNotFound("AirDensity", "AirProperties", "float");
	}

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"GlobalWind",
		"AirProperties",
		{ air },
		{ Vector3(154.632f, 155.632f, 156.632f) },
		0x0, 0x1000, 0x0, false, 0.001f, { "airProperties" }
	));

	uintptr_t primCountFolder = Roblox::FindFirstChild(workspace, "PrimCount");
	uintptr_t part2 = Roblox::GetFirstChild(primCountFolder);
	int primCount = -1;
	try {
		primCount = stoi(Roblox::GetName(part2));
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse PrimCount");
	}

	// Widen Primitives scan to full World object (0x0..0x1000) and fallback to Workspace,
	// tolerating null slots, allowing stride 0x8 and 0x10, lifting the 8192 cap,
	// and accepting counts within a small tolerance of PrimCount.
	uintptr_t primitivesPointer2Offset = 0;
	bool foundPrimitives = false;
	bool primitivesOnWorkspace = false;

	if (primCount >= 0) {
		const int tol = (std::max)(5, primCount / 20);
		const size_t maxSlots = (std::max)(static_cast<size_t>(primCount) * 4 + 1024, static_cast<size_t>(65536));
		int bestDiff = tol + 1;
		size_t bestStride = 0;
		int bestCount = 0;

		auto scanPrimitivesOn = [&](uintptr_t ownerBase, bool isWorkspace) {
			if (!Mem::IsValid(ownerBase)) return;
			for (int pointer2 = 0x0; pointer2 < 0x1000; pointer2 += sizeof(uintptr_t)) {
				uintptr_t primitivesPointer2 = 0;
				if (!Mem::ReadChecked<uintptr_t>(ownerBase + pointer2, primitivesPointer2) || !Mem::IsValid(primitivesPointer2)) {
					continue;
				}

				for (size_t stride : { size_t(0x8), size_t(0x10) }) {
					int totalPrims = 0;
					size_t consecutiveNullOrBad = 0;
					bool aborted = false;

					const size_t maxBytes = maxSlots * stride;
					constexpr size_t chunkSize = 0x1000;
					for (size_t baseByte = 0; baseByte < maxBytes && !aborted; baseByte += chunkSize) {
						const size_t toRead = (std::min)(chunkSize, maxBytes - baseByte);
						const auto buf = Mem::ReadBytesSafe(primitivesPointer2 + baseByte, toRead);
						if (buf.size() < sizeof(uintptr_t)) {
							break;
						}

						for (size_t off = 0; off + sizeof(uintptr_t) <= buf.size(); off += stride) {
							uintptr_t primitive = 0;
							std::memcpy(&primitive, buf.data() + off, sizeof(primitive));
							if (!primitive || !Mem::IsValid(primitive)) {
								if (++consecutiveNullOrBad >= 64) {
									aborted = true;
									break;
								}
								continue;
							}
							consecutiveNullOrBad = 0;

							int isValid = 0;
							if (Mem::ReadChecked<int>(primitive + 0x8, isValid) && isValid == 0x6) {
								totalPrims++;
								if (totalPrims > primCount + tol) {
									aborted = true;
									break;
								}
							}
						}
					}

					const int diff = std::abs(totalPrims - primCount);
					if (totalPrims > 0 && diff <= tol && diff < bestDiff) {
						bestDiff = diff;
						bestStride = stride;
						bestCount = totalPrims;
						primitivesPointer2Offset = pointer2;
						foundPrimitives = true;
						primitivesOnWorkspace = isWorkspace;
						if (diff == 0) return;
					}
				}
			}
		};

		scanPrimitivesOn(world, false);
		if (!foundPrimitives) {
			scanPrimitivesOn(workspace, true);
		}

		if (foundPrimitives) {
			Logger::Log(Logger::Level::Info,
				"Primitives matched on " + string(primitivesOnWorkspace ? "Workspace" : "World") +
				" (stride=0x" + to_string(bestStride) + ", count=" + to_string(bestCount) +
				", expected=" + to_string(primCount) + ")");
		}
	}

	if (foundPrimitives) {
		if (primitivesOnWorkspace) {
			Globals::offsets.Add("Primitives", "Workspace", primitivesPointer2Offset, "unsigned __int64");
			Globals::offsets.AddNotFound("Primitives", "World", "unsigned __int64");
		}
		else {
			Globals::offsets.Add("Primitives", "World", primitivesPointer2Offset, "unsigned __int64");
		}
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find World::Primitives");
		Globals::offsets.AddNotFound("Primitives", "World", "unsigned __int64");
	}

	uintptr_t allPrimCountFolder = Roblox::FindFirstChild(workspace, "AllPrimCount");
	uintptr_t part3 = Roblox::GetFirstChild(allPrimCountFolder);
	int allPrimCount = -1;
	try {
		allPrimCount = stoi(Roblox::GetName(part3));
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse AllPrimCount");
	}

	if (allPrimCount >= 0) {
		Helper::DoBasicScan(BasicScanConfig<int>(
			"PrimitiveCount",
			"DataModel",
			{ Globals::dataModel },
			{ allPrimCount },
			0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
		));
	} else {
		Globals::offsets.AddNotFound("PrimitiveCount", "DataModel", "int");
	}

	uintptr_t terrain = Roblox::FindFirstChild(workspace, "Terrain");

	Helper::DoBasicScan(BasicScanConfig<float>(
		"GrassLength",
		"Terrain",
		{ terrain },
		{ 0.723f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"WaterReflectance",
		"Terrain",
		{ terrain },
		{ 0.652f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"WaterTransparency",
		"Terrain",
		{ terrain },
		{ 0.323f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"WaterWaveSize",
		"Terrain",
		{ terrain },
		{ 0.123f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"WaterWaveSpeed",
		"Terrain",
		{ terrain },
		{ 35.234f }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"WaterColor",
		"Terrain",
		{ terrain },
		{ Color3(0.047f, 0.329f, 0.361f) }
	));

	uintptr_t materialColorsOffset = 0;
	bool foundMatColors = false;
	if (Mem::IsValid(terrain)) {
		for (int i = 0; i < 0x1000; i += sizeof(uintptr_t)) {
			uintptr_t colors = 0;
			if (!Mem::ReadChecked<uintptr_t>(terrain + i, colors) || !Mem::IsValid(colors)) continue;

			for (int j = 0x6; j < 0x50; j++) {
				ColorUint_8 color{};
				if (Mem::ReadChecked<ColorUint_8>(colors + j, color) && color == ColorUint_8(80, 84, 84)) {
					materialColorsOffset = i;
					foundMatColors = true;
					break;
				}
			}

			if (foundMatColors) break;
		}
	}
	if (foundMatColors) {
		Globals::offsets.Add("MaterialColors", "Terrain", materialColorsOffset, "unsigned __int64");
	}
	else {
		Globals::offsets.AddNotFound("MaterialColors", "Terrain", "unsigned __int64");
	}

	vector<pair<string, ColorUint_8>> materials = {
		{"Asphalt", ColorUint_8(80, 84, 84)},
		{"Basalt", ColorUint_8(75, 74, 74)},
		{"Brick", ColorUint_8(138, 97, 73)},
		{"Cobblestone", ColorUint_8(134, 134, 118)},
		{"Concrete", ColorUint_8(152, 152, 152)},
		{"CrackedLava", ColorUint_8(255, 24, 67)},
		{"Glacier", ColorUint_8(221, 228, 229)},
		{"Grass", ColorUint_8(111, 126, 62)},
		{"Ground", ColorUint_8(140, 130, 104)},
		{"Ice", ColorUint_8(204, 210, 223)},
		{"LeafyGrass", ColorUint_8(106, 134, 64)},
		{"Limestone", ColorUint_8(255, 243, 192)},
		{"Mud", ColorUint_8(121, 112, 98)},
		{"Pavement", ColorUint_8(143, 144, 135)},
		{"Rock", ColorUint_8(99, 100, 102)},
		{"Salt", ColorUint_8(255, 255, 254)},
		{"Sand", ColorUint_8(207, 203, 167)},
		{"Sandstone", ColorUint_8(148, 124, 95)},
		{"Slate", ColorUint_8(88, 89, 86)},
		{"Snow", ColorUint_8(235, 253, 255)},
		{"WoodPlanks", ColorUint_8(172, 148, 108)}
	};

	uintptr_t materialColors = 0;
	if (foundMatColors && Mem::IsValid(terrain)) {
		Mem::ReadChecked<uintptr_t>(terrain + materialColorsOffset, materialColors);
	}
	for (const auto& [materialName, materialColor] : materials) {
		Helper::DoBasicScan(BasicScanConfig<ColorUint_8>(
			materialName,
			"MaterialColors",
			{ materialColors },
			{ materialColor }
		));
	}

	uintptr_t sound = Roblox::FindFirstChild(workspace, "Sound");

	Helper::DoBasicScan(BasicScanConfig<string>(
		"SoundId",
		"Sound",
		{ sound },
		{ "rbxassetid://skibidi" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"RollOffMaxDistance",
		"Sound",
		{ sound },
		{ 2312.321f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"RollOffMinDistance",
		"Sound",
		{ sound },
		{ 2423.213f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"PlaybackSpeed",
		"Sound",
		{ sound },
		{ 1.237f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Volume",
		"Sound",
		{ sound },
		{ 0.523f }
	));

	uintptr_t soundGroup = Roblox::FindFirstChild(workspace, "SoundGroup");

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"SoundGroup",
		"Sound",
		{ sound },
		{ soundGroup }
	));

	uintptr_t sound2 = Roblox::FindFirstChild(workspace, "Sound2");
	uintptr_t sound3 = Roblox::FindFirstChild(workspace, "Sound3");
	uintptr_t sound4 = Roblox::FindFirstChild(workspace, "Sound4");

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"IsPlaying",
		"Sound",
		{ sound, sound2, sound3, sound4 },
		{ false, true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Looped",
		"Sound",
		{ sound, sound2, sound3, sound4 },
		{ false, true, true, false }
	));

	uintptr_t spawnLocation = Roblox::FindFirstChild(workspace, "SpawnLocation");
	uintptr_t spawnLocation2 = Roblox::FindFirstChild(workspace, "SpawnLocation2");
	uintptr_t spawnLocation3 = Roblox::FindFirstChild(workspace, "SpawnLocation3");

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"AllowTeamChangeOnTouch",
		"SpawnLocation",
		{ spawnLocation, spawnLocation2, spawnLocation3 },
		{ true, true, false }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Enabled",
		"SpawnLocation",
		{ spawnLocation, spawnLocation2, spawnLocation3 },
		{ true, false, true }
	));

	Helper::DoBasicScan(BasicScanConfig<bool>(
		"Neutral",
		"SpawnLocation",
		{ spawnLocation, spawnLocation2, spawnLocation3 },
		{ false, true, false }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"ForcefieldDuration",
		"SpawnLocation",
		{ spawnLocation, spawnLocation2 },
		{ 4345, 4350 }
	));

	Helper::DoBasicScan(BasicScanConfig<int>(
		"TeamColor",
		"SpawnLocation",
		{ spawnLocation, spawnLocation2 },
		{ 307, 315 }
	));

	uintptr_t surfaceAppearance = Roblox::FindFirstChild(workspace, "SurfaceAppearance");
	uintptr_t surfaceAppearance2 = Roblox::FindFirstChild(workspace, "SurfaceAppearance2");
	uintptr_t surfaceAppearance3 = Roblox::FindFirstChild(workspace, "SurfaceAppearance3");

	Helper::DoBasicScan(BasicScanConfig<int>(
		"AlphaMode",
		"SurfaceAppearance",
		{ surfaceAppearance, surfaceAppearance2, surfaceAppearance3 },
		{ 0, 2, 1 }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"Color",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ Color3(45, 172, 102) }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"ColorMap",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ "rbxassetid://73879578225090" }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"EmissiveMaskContent",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ "rbxassetid://73879578225091" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"EmissiveStrength",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ 3.532f }
	));

	Helper::DoBasicScan(BasicScanConfig<Color3>(
		"EmissiveTint",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ Color3(18, 100, 231) }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"MetalnessMap",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ "rbxassetid://73879578225092" }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"NormalMap",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ "rbxassetid://73879578225093" }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"RoughnessMap",
		"SurfaceAppearance",
		{ surfaceAppearance },
		{ "rbxassetid://73879578225094" }
	));

	uintptr_t particleEmitter = Roblox::FindFirstChild(workspace, "ParticleEmitter");

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Brightness",
		"ParticleEmitter",
		{ particleEmitter },
		{ 1.993f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"LightEmission",
		"ParticleEmitter",
		{ particleEmitter },
		{ 0.872f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"LightInfluence",
		"ParticleEmitter",
		{ particleEmitter },
		{ 1.332f }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Texture",
		"ParticleEmitter",
		{ particleEmitter },
		{ "rbxasset://textures/particles/sparkles_main.dds" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"ZOffset",
		"ParticleEmitter",
		{ particleEmitter },
		{ 832.235f }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector2>(
		"Lifetime",
		"ParticleEmitter",
		{ particleEmitter },
		{ Vector2(5.32f, 10.88f) }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Rate",
		"ParticleEmitter",
		{ particleEmitter },
		{ 33.884f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Rotation",
		"ParticleEmitter",
		{ particleEmitter },
		{ 88.243f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"RotSpeed",
		"ParticleEmitter",
		{ particleEmitter },
		{ 23.856f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Speed",
		"ParticleEmitter",
		{ particleEmitter },
		{ 2.123f }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector2>(
		"SpreadAngle",
		"ParticleEmitter",
		{ particleEmitter },
		{ Vector2(4.233f, 8.354f) }
	));

	Helper::DoBasicScan(BasicScanConfig<Vector3>(
		"Acceleration",
		"ParticleEmitter",
		{ particleEmitter },
		{ Vector3(90.394f, 32.234f, 12.857f) }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Drag",
		"ParticleEmitter",
		{ particleEmitter },
		{ 0.376f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"TimeScale",
		"ParticleEmitter",
		{ particleEmitter },
		{ 0.728f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"VelocityInheritance",
		"ParticleEmitter",
		{ particleEmitter },
		{ 0.238f }
	));

	uintptr_t beam = Roblox::FindFirstChild(workspace, "Beam");
	uintptr_t beamAttach1 = Roblox::FindFirstChild(workspace, "BeamAttach1");
	uintptr_t beamAttach2 = Roblox::FindFirstChild(workspace, "BeamAttach2");

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Brightness",
		"Beam",
		{ beam },
		{ 1.775f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"LightEmission",
		"Beam",
		{ beam },
		{ 0.392f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"LightInfluence",
		"Beam",
		{ beam },
		{ 0.745f }
	));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"Texture",
		"Beam",
		{ beam },
		{ "rbxassetid://73879578225090" }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"TextureLength",
		"Beam",
		{ beam },
		{ 1.625f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"TextureSpeed",
		"Beam",
		{ beam },
		{ 0.642f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"ZOffset",
		"Beam",
		{ beam },
		{ 0.975f }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Attachment0",
		"Beam",
		{ beam },
		{ beamAttach1 }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Attachment1",
		"Beam",
		{ beam },
		{ beamAttach2 }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"CurveSize0",
		"Beam",
		{ beam },
		{ 3.324f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"CurveSize1",
		"Beam",
		{ beam },
		{ 7.885f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Width0",
		"Beam",
		{ beam },
		{ 0.328f }
	));

	Helper::DoBasicScan(BasicScanConfig<float>(
		"Width1",
		"Beam",
		{ beam },
		{ 5.775f }
	));
}
