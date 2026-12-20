#include "../globals.h"
#include <algorithm>
#include <cmath>
#include <regex>

void Dump::DataModel() {
	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"PlaceId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::placeId },
		0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"GameId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::gameId },
		0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
	));

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"CreatorId",
		"DataModel",
		{ Globals::dataModel },
		{ DumperConfig::creatorId },
		0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
	));

	// Scan ServerIP before GameLoaded so GameLoaded excludes the ServerIP std::string span
	// (including its capacity slot at ServerIP + 0x18 which can equal 31).
	bool foundServerIp = false;
	if (Mem::IsValid(Globals::dataModel)) {
		static const regex ipPattern(R"(^((25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\.){3}(25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\|(\d{1,5})$)");
		for (int i = 0; i < 0x1000; i += sizeof(uintptr_t)) {
			string maybeIp;
			if (Mem::ReadStringChecked(Globals::dataModel + i, maybeIp) && regex_match(maybeIp, ipPattern)) {
				Globals::offsets.Add("ServerIP", "DataModel", i, "string");
				foundServerIp = true;
				break;
			}
		}
	}
	if (!foundServerIp) {
		Globals::offsets.AddNotFound("ServerIP", "DataModel", "string");
	}

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"GameLoaded",
		"DataModel",
		{ Globals::dataModel },
		{ 31 },
		0x500, 0x1000, 0x0, false, 0.001f, { "dataModel" }
	));

	uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
	uintptr_t jobIdFolder = Roblox::FindFirstChild(workspace, "GetAJob");
	string jobId = Roblox::GetName(Roblox::GetFirstChild(jobIdFolder));

	if (!jobId.empty() && jobId != "invalid_str") {
		Helper::DoBasicScan(BasicScanConfig<string>(
			"JobId",
			"DataModel",
			{ Globals::dataModel },
			{ jobId },
			0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
		));
	}
	else {
		Globals::offsets.AddNotFound("JobId", "DataModel", "string");
	}

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"Workspace",
		"DataModel",
		{ Globals::dataModel },
		{ workspace },
		0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
	));

	const auto childrenStartOff = Globals::offsets.get("ChildrenStart", "Instance");
	uintptr_t childrenListPtr = 0;
	if (Mem::IsValid(Globals::dataModel) && childrenStartOff.found) {
		Mem::ReadChecked<uintptr_t>(Globals::dataModel + childrenStartOff.value, childrenListPtr);
	}
	uintptr_t childrenPtr = 0;
	if (Mem::IsValid(childrenListPtr)) {
		Mem::ReadChecked<uintptr_t>(childrenListPtr, childrenPtr);
	}
	uintptr_t scriptContext = Roblox::FindFirstChild(Globals::dataModel, "Script Context");

	Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
		"ScriptContext",
		"DataModel",
		{ childrenPtr },
		{ scriptContext },
		0x0, 0x1000, 0x0, false, 0.001f, { "childrenPtr" }
	));

	uintptr_t folder = Roblox::FindFirstChild(workspace, "PlaceVersion");
	uintptr_t part = Roblox::GetFirstChild(folder);
	int expectedVersion = 0;
	bool parsedPlaceVersion = false;
	try {
		expectedVersion = stoi(Roblox::GetName(part));
		parsedPlaceVersion = true;
	} catch (...) {
		Logger::Log(Logger::Level::Warning, "Failed to parse PlaceVersion");
	}

	if (parsedPlaceVersion) {
		Helper::DoBasicScan(BasicScanConfig<int>(
			"PlaceVersion",
			"DataModel",
			{ Globals::dataModel },
			{ expectedVersion },
			0x0, 0x1000, 0x0, false, 0.001f, { "dataModel" }
		));
	}
	else {
		Globals::offsets.AddNotFound("PlaceVersion", "DataModel", "int");
	}

	// Resolve TaskScheduler jobs & MaxFPS first so RunService::HeartbeatTask can use live cap & job chain.
	const auto taskSchedulerPtrEntry = Globals::offsets.get("Pointer", "TaskScheduler");
	const auto jobStartEntry = Globals::offsets.get("JobStart", "TaskScheduler");
	const auto jobEndEntry = Globals::offsets.get("JobEnd", "TaskScheduler");
	const auto jobNameEntry = Globals::offsets.get("JobName", "TaskScheduler");

	uintptr_t taskScheduler = 0;
	if (taskSchedulerPtrEntry.found) {
		Mem::ReadChecked<uintptr_t>(Globals::baseAddress + taskSchedulerPtrEntry.value, taskScheduler);
	}

	uintptr_t jobStart = 0;
	uintptr_t jobEnd = 0;
	if (Mem::IsValid(taskScheduler) && jobStartEntry.found && jobEndEntry.found) {
		Mem::ReadChecked<uintptr_t>(taskScheduler + jobStartEntry.value, jobStart);
		Mem::ReadChecked<uintptr_t>(taskScheduler + jobEndEntry.value, jobEnd);
	}

	vector<uintptr_t> schedulerJobs;
	uintptr_t renderJob = 0;
	if (Mem::IsValid(jobStart) && Mem::IsValid(jobEnd) && jobEnd > jobStart && (jobEnd - jobStart) < 0x10000) {
		for (uintptr_t jobPtr = jobStart; jobPtr < jobEnd; jobPtr += 0x10) {
			uintptr_t job = 0;
			if (!Mem::ReadChecked<uintptr_t>(jobPtr, job) || !Mem::IsValid(job)) continue;
			schedulerJobs.push_back(job);

			if (jobNameEntry.found) {
				string jobName;
				if (Mem::ReadStringChecked(job + jobNameEntry.value, jobName) && jobName == "RenderJob") {
					renderJob = job;
				}
			}
		}
	}

	if (!renderJob) {
		Logger::Log(Logger::Level::Warning, "Failed to find RenderJob in TaskScheduler!");
	}

	uintptr_t targetFpsOffset = 0;
	bool foundMaxFps = false;
	double liveMaxFps = Globals::maxFps;
	if (Mem::IsValid(taskScheduler)) {
		while (targetFpsOffset < 0x1000) {
			double frameTime = 0.0;
			if (Mem::ReadChecked<double>(taskScheduler + targetFpsOffset, frameTime) &&
				std::isfinite(frameTime) && frameTime > 0.0) {
				double targetFps = 1.0 / frameTime;
				if (abs(targetFps - Globals::maxFps) < 1.0) {
					foundMaxFps = true;
					liveMaxFps = targetFps;
					break;
				}
			}
			targetFpsOffset += sizeof(double);
		}
	}
	if (foundMaxFps) {
		Globals::offsets.Add("MaxFPS", "TaskScheduler", targetFpsOffset, "double");
		Logger::Log(Logger::Level::Info, "TaskScheduler::MaxFPS live cap = " + to_string(liveMaxFps));
	}
	else {
		Globals::offsets.AddNotFound("MaxFPS", "TaskScheduler", "double");
	}

	// Self-calibrating RunService::HeartbeatTask / HeartbeatFPS:
	// Do not require measured FPS to be within 30 of the cap; detect via pointer chain +
	// double fields whose reciprocal is a plausible frame rate (1..1000).
	uintptr_t runService = Roblox::FindFirstChild(Globals::dataModel, "Run Service");
	struct HeartbeatCandidate {
		uintptr_t taskOff;
		uintptr_t fpsOff;
		double fps;
		bool matchesSchedulerOrName;
		string label;
	};
	vector<HeartbeatCandidate> hbCandidates;

	if (Mem::IsValid(runService)) {
		for (uintptr_t off = 0x50; off < 0x1000; off += sizeof(uintptr_t)) {
			uintptr_t taskPtr = 0;
			if (!Mem::ReadChecked<uintptr_t>(runService + off, taskPtr) || !Mem::IsValid(taskPtr)) continue;

			uintptr_t vtable = 0;
			if (!Mem::ReadChecked<uintptr_t>(taskPtr, vtable) || !Mem::IsValid(vtable)) continue;

			bool inJobs = std::find(schedulerJobs.begin(), schedulerJobs.end(), taskPtr) != schedulerJobs.end();
			string taskName;
			if (jobNameEntry.found) {
				Mem::ReadStringChecked(taskPtr + jobNameEntry.value, taskName);
			}
			const string rttiName = rtti::get(taskPtr);
			const bool nameHint = inJobs ||
				taskName.find("Heartbeat") != string::npos ||
				rttiName.find("Heartbeat") != string::npos ||
				rttiName.find("Task") != string::npos;

			for (uintptr_t fOff = 0x80; fOff < 0x200; fOff += sizeof(double)) {
				double dt = 0.0;
				if (!Mem::ReadChecked<double>(taskPtr + fOff, dt) || !std::isfinite(dt) || dt <= 0.0) continue;
				const double fps = 1.0 / dt;
				if (fps >= 1.0 && fps <= 1000.0) {
					hbCandidates.push_back({ off, fOff, fps, nameHint, !taskName.empty() ? taskName : rttiName });
				}
			}
		}
	}

	vector<HeartbeatCandidate> preferredHb;
	for (const auto& c : hbCandidates) {
		if (c.matchesSchedulerOrName) preferredHb.push_back(c);
	}
	const auto& chosenPool = !preferredHb.empty() ? preferredHb : hbCandidates;

	if (chosenPool.size() == 1) {
		const auto& c = chosenPool[0];
		Logger::Log(Logger::Level::Info, "RunService::HeartbeatTask matched (" + c.label + "), measured fps=" +
			to_string(c.fps) + ", MaxFPS cap=" + to_string(liveMaxFps));
		Globals::offsets.Add("HeartbeatTask", "RunService", c.taskOff, "unsigned __int64");
		Globals::offsets.Add("HeartbeatFPS", "RunService", c.fpsOff, "double");
	}
	else if (chosenPool.size() > 1) {
		std::ostringstream candDesc;
		for (size_t idx = 0; idx < chosenPool.size(); ++idx) {
			if (idx > 0) candDesc << ", ";
			candDesc << "(task=0x" << std::hex << chosenPool[idx].taskOff
				<< ", fpsOff=0x" << chosenPool[idx].fpsOff << std::dec
				<< ", fps=" << chosenPool[idx].fps << ", tag=" << chosenPool[idx].label << ")";
		}
		Logger::Log(Logger::Level::Warning, "[AMBIGUOUS] RunService::HeartbeatTask matched " +
			to_string(chosenPool.size()) + " candidates: " + candDesc.str());
		Globals::offsets.Add(RbxDumper::Offset(
			"HeartbeatTask", "RunService", chosenPool[0].taskOff, "unsigned __int64",
			RbxDumper::OffsetStatus::Found, true, true,
			"ambiguous (" + to_string(chosenPool.size()) + " candidates)"));
		Globals::offsets.Add(RbxDumper::Offset(
			"HeartbeatFPS", "RunService", chosenPool[0].fpsOff, "double",
			RbxDumper::OffsetStatus::Found, true, true,
			"ambiguous (" + to_string(chosenPool.size()) + " candidates)"));
	}
	else {
		Logger::Log(Logger::Level::Warning, "Failed to find RunService::HeartbeatTask");
		Globals::offsets.AddNotFound("HeartbeatTask", "RunService", "unsigned __int64");
		Globals::offsets.AddNotFound("HeartbeatFPS", "RunService", "double");
	}

	uintptr_t renderViewOffset = Helper::DoRTTIScan(RTTIScanConfig(
		"RenderView",
		"RenderJob",
		{ renderJob },
		{ "RBX::Graphics::RenderView" },
		"unsigned __int64",
		0x0, 0x1000, 0x0, { "renderJob" }
	)).value;

	uintptr_t renderView = 0;
	if (Mem::IsValid(renderJob) && Globals::offsets.get("RenderView", "RenderJob").found) {
		Mem::ReadChecked<uintptr_t>(renderJob + renderViewOffset, renderView);
	}
	bool rvFound = false;
	if (Mem::IsValid(renderView)) {
		for (int i = 0x100; i < 0x250; i += sizeof(uintptr_t))
		{
			uintptr_t ptr1 = 0;
			if (!Mem::ReadChecked<uintptr_t>(Globals::dataModel + i, ptr1) || !Mem::IsValid(ptr1)) continue;
			uintptr_t ptr2 = 0;
			if (!Mem::ReadChecked<uintptr_t>(ptr1 + 0x8, ptr2) || !Mem::IsValid(ptr2)) continue;
			for (int j = 0x8; j < 0x50; j += sizeof(uintptr_t))
			{
				uintptr_t ptr3 = 0;
				if (Mem::ReadChecked<uintptr_t>(ptr2 + j, ptr3) && ptr3 == renderView)
				{
					Globals::offsets.Add("ToRenderView1", "DataModel", i, "unsigned __int64");
					Globals::offsets.AddDerived("ToRenderView2", "DataModel", 0x8, "unsigned __int64");
					Globals::offsets.Add("ToRenderView3", "DataModel", j, "unsigned __int64");
					rvFound = true;
					break;
				}
			}

			if (rvFound) break;
		}
	}
	if (!rvFound) {
		Globals::offsets.AddNotFound("ToRenderView1", "DataModel", "unsigned __int64");
		Globals::offsets.AddNotFound("ToRenderView2", "DataModel", "unsigned __int64");
		Globals::offsets.AddNotFound("ToRenderView3", "DataModel", "unsigned __int64");
	}

	uintptr_t fakeDatamodel = 0;
	uintptr_t maybeRealDatamodel = 0;
	bool found = false;

	if (Mem::IsValid(renderJob)) {
		for (uintptr_t offset1 = 0x20; offset1 < 0x100; offset1 += sizeof(uintptr_t)) {
			if (!Mem::ReadChecked<uintptr_t>(renderJob + offset1, fakeDatamodel) || !Mem::IsValid(fakeDatamodel)) continue;

			for (uintptr_t offset2 = 0x100; offset2 < 0x300; offset2 += sizeof(uintptr_t)) {
				if (!Mem::ReadChecked<uintptr_t>(fakeDatamodel + offset2, maybeRealDatamodel) || !Mem::IsValid(maybeRealDatamodel)) continue;

				string name = Roblox::GetName(maybeRealDatamodel);
				if (name == "Ugc") {
					Globals::offsets.Add("FakeDataModel", "RenderJob", offset1, "unsigned __int64");
					Globals::offsets.Add("RealDataModel", "RenderJob", offset2, "unsigned __int64");

					found = true;
					break;
				}
			}
			if (found) break;
		}
	}
	if (!found) {
		Globals::offsets.AddNotFound("FakeDataModel", "RenderJob", "unsigned __int64");
		Globals::offsets.AddNotFound("RealDataModel", "RenderJob", "unsigned __int64");
	}

	const auto visualEnginePtrEntry = Globals::offsets.get("Pointer", "VisualEngine");
	const auto fakeDataModelPtrEntry = Globals::offsets.get("Pointer", "FakeDataModel");
	uintptr_t visualEngine = 0;
	uintptr_t fakeDataModel = 0;
	if (visualEnginePtrEntry.found) Mem::ReadChecked<uintptr_t>(Globals::baseAddress + visualEnginePtrEntry.value, visualEngine);
	if (fakeDataModelPtrEntry.found) Mem::ReadChecked<uintptr_t>(Globals::baseAddress + fakeDataModelPtrEntry.value, fakeDataModel);

	if (Mem::IsValid(visualEngine) && Mem::IsValid(fakeDataModel)) {
		Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
			"FakeDataModel",
			"VisualEngine",
			{ visualEngine },
			{ fakeDataModel },
			0x0, 0x1000, 0x0, false, 0.001f, { "visualEngine" }
		));
	}
	else {
		Logger::Log(Logger::Level::Warning, "Skipping VisualEngine::FakeDataModel scan (invalid pointer)");
		Globals::offsets.AddNotFound("FakeDataModel", "VisualEngine", "unsigned __int64");
	}
}
