#include "../globals.h"
#include <regex>

void Dump::DataModel() {
	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"PlaceId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::placeId }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"GameId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::gameId }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"CreatorId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::creatorId }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"GameLoaded",
		"DataModel",
		{ Globals::dataModel },
		{ 31 },
		0x500
	));

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t jobIdFolder = Roblox::FindFirstChild(workspace, "GetAJob");
	string jobId = Roblox::GetName(Roblox::GetFirstChild(jobIdFolder));

	Helper::DoBasicScan(BasicScanConfig<string>(
		"JobId",
		"DataModel",
		{ Globals::dataModel },
		{ jobId }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Workspace",
		"DataModel",
		{ Globals::dataModel },
		{ workspace }
	));

	uintptr_t childrenStartOff = Globals::offsets.get("ChildrenStart").value;
	uintptr_t childrenListPtr = (Mem::IsValid(Globals::dataModel) && childrenStartOff) ? Mem::Read<uintptr_t>(Globals::dataModel + childrenStartOff) : 0;
	uintptr_t childrenPtr = Mem::IsValid(childrenListPtr) ? Mem::Read<uintptr_t>(childrenListPtr) : 0;
	uintptr_t scriptContext = Roblox::FindFirstChild(Globals::dataModel, "Script Context");

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"ScriptContext",
		"DataModel",
		{ childrenPtr },
		{ scriptContext }
	));

	uintptr_t folder = Roblox::FindFirstChild(workspace, "PlaceVersion");
	uintptr_t part = Roblox::GetFirstChild(folder);
	int expectedVersion = 0;
	try {
		expectedVersion = stoi(Roblox::GetName(part));
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse PlaceVersion");
	}

	Helper::DoBasicScan(BasicScanConfig<int>(
		"PlaceVersion",
		"DataModel",
		{ Globals::dataModel },
		{ expectedVersion }
	));

	uintptr_t runService = Roblox::FindFirstChild(Globals::dataModel, "Run Service");
	uintptr_t heartbeatJobOffset = 0xe0;
	uintptr_t heartbeatFpsOffset = 0;
	bool foundHeartbeat = false;

	if (Mem::IsValid(runService)) {
		while (heartbeatJobOffset < 0x1000) {
			uintptr_t heartbeat = Mem::Read<uintptr_t>(runService + heartbeatJobOffset);
			if (Mem::IsValid(heartbeat)) {
				for (int i = 0xb0; i < 0xFF; i++) {
					double frameTime = Mem::Read<double>(heartbeat + i);
					if (frameTime > 0.0) {
						double fps = 1.0 / frameTime;
						if (abs(fps - Globals::maxFps) < 30.0) {
							heartbeatFpsOffset = i;
							foundHeartbeat = true;
							break;
						}
					}
				}
			}

			if (foundHeartbeat) break;
			heartbeatJobOffset++;
		}
	}

	if (!foundHeartbeat) {
		heartbeatJobOffset = 0;
		Logger::Log(Logger::Level::Warning, "Failed to find RunService::HeartbeatTask");
	}

	Globals::offsets.add("HeartbeatTask", "RunService", heartbeatJobOffset, "unsigned __int64");
	Globals::offsets.add("HeartbeatFPS", "RunService", heartbeatFpsOffset, "double");

	if (Mem::IsValid(Globals::dataModel)) {
		static const regex ipPattern(R"(^((25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\.){3}(25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\|(\d{1,5})$)");
		for (int i = 0; i < 0x1000; i++) {
			string maybeIp = Mem::ReadString(Globals::dataModel + i);
			if (regex_match(maybeIp, ipPattern)) {
				Globals::offsets.add("ServerIP", "DataModel", i, "string");
				break;
			}
		}
	}

	uintptr_t taskSchedulerPtrOff = Globals::offsets.get("Pointer", "TaskScheduler").value;
	uintptr_t taskScheduler = taskSchedulerPtrOff ? Mem::Read<uintptr_t>(Globals::baseAddress + taskSchedulerPtrOff) : 0;
	uintptr_t jobStart = Mem::IsValid(taskScheduler) ? Mem::Read<uintptr_t>(taskScheduler + Globals::offsets.get("JobStart", "TaskScheduler").value) : 0;
	uintptr_t jobEnd = Mem::IsValid(taskScheduler) ? Mem::Read<uintptr_t>(taskScheduler + Globals::offsets.get("JobEnd", "TaskScheduler").value) : 0;

	uintptr_t renderJob = 0;
	if (Mem::IsValid(jobStart) && Mem::IsValid(jobEnd) && jobEnd > jobStart && (jobEnd - jobStart) < 0x10000) {
		for (uintptr_t jobPtr = jobStart; jobPtr < jobEnd; jobPtr += 0x10) {
			uintptr_t job = Mem::Read<uintptr_t>(jobPtr);
			if (!job || !Mem::IsValid(job)) continue;

			string jobName = Mem::ReadString(job + Globals::offsets.get("JobName", "TaskScheduler").value);
			if (jobName == "RenderJob") {
				renderJob = job;
			}
		}
	}

	if (!renderJob) {
		Logger::Log(Logger::Level::Warning, "Failed to find RenderJob in TaskScheduler!");
	}

	uintptr_t renderViewOffset = Helper::DoRTTIScan(RTTIScanConfig(
		"RenderView",
		"RenderJob",
		{ renderJob },
		{ "RBX::Graphics::RenderView" },
		"unsigned __int64"
	)).value;

	uintptr_t renderView = Mem::IsValid(renderJob) ? Mem::Read<uintptr_t>(renderJob + renderViewOffset) : 0;
	bool rvFound = false;
	if (Mem::IsValid(renderView)) {
		for (int i = 0x100; i < 0x250; i++)
		{
			uintptr_t ptr1 = Mem::Read<uintptr_t>(Globals::dataModel + i);
			if (!Mem::IsValid(ptr1)) continue;
			uintptr_t ptr2 = Mem::Read<uintptr_t>(ptr1 + 0x8);
			if (!Mem::IsValid(ptr2)) continue;
			for (int j = 0x8; j < 0x50; j++)
			{
				uintptr_t ptr3 = Mem::Read<uintptr_t>(ptr2 + j);
				if (ptr3 == renderView)
				{
					Globals::offsets.add("ToRenderView1", "DataModel", i, "unsigned __int64");
					Globals::offsets.add("ToRenderView2", "DataModel", 0x8, "unsigned __int64");
					Globals::offsets.add("ToRenderView3", "DataModel", j, "unsigned __int64");
					rvFound = true;
					break;
				}
			}

			if (rvFound) break;
		}
	}

	uintptr_t targetFpsOffset = 0;
	bool foundMaxFps = false;
	if (Mem::IsValid(taskScheduler)) {
		while (targetFpsOffset < 0x1000) {
			double frameTime = Mem::Read<double>(taskScheduler + targetFpsOffset);
			if (frameTime > 0.0) {
				double targetFps = 1.0 / frameTime;
				if (abs(targetFps - Globals::maxFps) < 1.0) {
					foundMaxFps = true;
					break;
				}
			}
			targetFpsOffset++;
		}
	}
	if (!foundMaxFps) targetFpsOffset = 0;
	Globals::offsets.add("MaxFPS", "TaskScheduler", targetFpsOffset, "double");

	uintptr_t fakeDatamodel = 0;
	uintptr_t maybeRealDatamodel = 0;
	bool found = false;

	if (Mem::IsValid(renderJob)) {
		for (uintptr_t offset1 = 0x20; offset1 < 0x100; offset1 += 0x1) {
			fakeDatamodel = Mem::Read<uintptr_t>(renderJob + offset1);
			if (!Mem::IsValid(fakeDatamodel)) continue;

			for (uintptr_t offset2 = 0x100; offset2 < 0x300; offset2 += 0x1) {
				maybeRealDatamodel = Mem::Read<uintptr_t>(fakeDatamodel + offset2);
				if (!Mem::IsValid(maybeRealDatamodel)) continue;

				string name = Roblox::GetName(maybeRealDatamodel);
				if (name == "Ugc") {
					Globals::offsets.add("FakeDataModel", "RenderJob", offset1, "unsigned __int64");
					Globals::offsets.add("RealDataModel", "RenderJob", offset2, "unsigned __int64");

					found = true;
					break;
				}
			}
			if (found) break;
		}
	}

	uintptr_t visualEnginePtrOff = Globals::offsets.get("Pointer", "VisualEngine").value;
	uintptr_t fakeDataModelPtrOff = Globals::offsets.get("Pointer", "FakeDataModel").value;
	uintptr_t visualEngine = visualEnginePtrOff ? Mem::Read<uintptr_t>(Globals::baseAddress + visualEnginePtrOff) : 0;
	uintptr_t fakeDataModel = fakeDataModelPtrOff ? Mem::Read<uintptr_t>(Globals::baseAddress + fakeDataModelPtrOff) : 0;

	if (Mem::IsValid(visualEngine) && Mem::IsValid(fakeDataModel)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"FakeDataModel",
			"VisualEngine",
			{ visualEngine },
			{ fakeDataModel }
		));
	}
	else {
		Logger::Log(Logger::Level::Warning, "Skipping VisualEngine::FakeDataModel scan (invalid pointer)");
		Globals::offsets.add("FakeDataModel", "VisualEngine", 0, "unsigned __int64");
	}
}
