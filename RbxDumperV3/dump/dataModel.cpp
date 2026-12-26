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
		static const std::regex ipPattern(R"(^((25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\.){3}(25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\|(\d{1,5})$)");
		for (int i = 0; i < 0x1000; i += sizeof(uintptr_t)) {
			std::string maybeIp;
			if (Mem::ReadStringChecked(Globals::dataModel + i, maybeIp) && std::regex_match(maybeIp, ipPattern)) {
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
	std::string jobId = Roblox::GetName(Roblox::GetFirstChild(jobIdFolder));

	if (!jobId.empty() && jobId != "invalid_str") {
		Helper::DoBasicScan(BasicScanConfig<std::string>(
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
		expectedVersion = std::stoi(Roblox::GetName(part));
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

	std::vector<uintptr_t> schedulerJobs;
	uintptr_t renderJob = 0;
	if (Mem::IsValid(jobStart) && Mem::IsValid(jobEnd) && jobEnd > jobStart && (jobEnd - jobStart) < 0x10000) {
		for (uintptr_t jobPtr = jobStart; jobPtr < jobEnd; jobPtr += 0x10) {
			uintptr_t job = 0;
			if (!Mem::ReadChecked<uintptr_t>(jobPtr, job) || !Mem::IsValid(job)) continue;
			schedulerJobs.push_back(job);

			if (jobNameEntry.found) {
				std::string jobName;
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
				if (std::abs(targetFps - Globals::maxFps) < 1.0) {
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
		Logger::Log(Logger::Level::Info, "TaskScheduler::MaxFPS live cap = " + std::to_string(liveMaxFps));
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
		std::string label;
	};
	std::vector<HeartbeatCandidate> hbCandidates;

	if (Mem::IsValid(runService)) {
		for (uintptr_t off = 0x50; off < 0x1000; off += sizeof(uintptr_t)) {
			uintptr_t taskPtr = 0;
			if (!Mem::ReadChecked<uintptr_t>(runService + off, taskPtr) || !Mem::IsValid(taskPtr)) continue;

			uintptr_t vtable = 0;
			if (!Mem::ReadChecked<uintptr_t>(taskPtr, vtable) || !Mem::IsValid(vtable)) continue;

			bool inJobs = std::find(schedulerJobs.begin(), schedulerJobs.end(), taskPtr) != schedulerJobs.end();
			std::string taskName;
			if (jobNameEntry.found) {
				Mem::ReadStringChecked(taskPtr + jobNameEntry.value, taskName);
			}
			const std::string rttiName = rtti::get(taskPtr);
			const bool nameHint = inJobs ||
				taskName.find("Heartbeat") != std::string::npos ||
				rttiName.find("Heartbeat") != std::string::npos ||
				rttiName.find("Task") != std::string::npos;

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

	std::vector<HeartbeatCandidate> heartbeatOnly;
	std::vector<HeartbeatCandidate> preferredHb;
	for (const auto& c : hbCandidates) {
		if (c.label.find("Heartbeat") != std::string::npos) heartbeatOnly.push_back(c);
		if (c.matchesSchedulerOrName) preferredHb.push_back(c);
	}
	const auto& stage1Pool = !heartbeatOnly.empty() ? heartbeatOnly : (!preferredHb.empty() ? preferredHb : hbCandidates);

	// Exclude fixed 20 Hz step fields (dt == 0.05) if dynamic frame-rate candidates also exist,
	// and prefer primary RunService member offsets (< 0x400) over duplicate trailing references.
	std::vector<HeartbeatCandidate> dynamicPool;
	for (const auto& c : stage1Pool) {
		if (std::abs(c.fps - 20.0) > 0.25) {
			dynamicPool.push_back(c);
		}
	}
	const auto& stage2Pool = !dynamicPool.empty() ? dynamicPool : stage1Pool;
	std::vector<HeartbeatCandidate> primaryPool;
	for (const auto& c : stage2Pool) {
		if (c.taskOff < 0x400) primaryPool.push_back(c);
	}
	const auto& chosenPool = !primaryPool.empty() ? primaryPool : stage2Pool;

	if (chosenPool.size() == 1) {
		const auto& c = chosenPool[0];
		Logger::Log(Logger::Level::Info, "RunService::HeartbeatTask matched (" + c.label + "), measured fps=" +
			std::to_string(c.fps) + ", MaxFPS cap=" + std::to_string(liveMaxFps));
		Globals::offsets.Add("HeartbeatTask", "RunService", c.taskOff, "unsigned __int64");
		Globals::offsets.Add("HeartbeatFPS", "RunService", c.fpsOff, "double");
	}
	else if (chosenPool.size() > 1) {
		uintptr_t refTask = 0, refFps = 0;
		const bool hasRefTask = Globals::GetReferenceOffset("RunService", "HeartbeatTask", refTask);
		const bool hasRefFps = Globals::GetReferenceOffset("RunService", "HeartbeatFPS", refFps);

		std::vector<HeartbeatCandidate> refMatches;
		for (const auto& c : chosenPool) {
			if ((!hasRefTask || c.taskOff == refTask) && (!hasRefFps || c.fpsOff == refFps)) {
				refMatches.push_back(c);
			}
		}

		if ((hasRefTask || hasRefFps) && refMatches.size() == 1) {
			const auto& c = refMatches[0];
			Logger::Log(Logger::Level::Info,
				"[REFERENCE] RunService::HeartbeatTask -> 0x" + Helper::FormatOffsetList({ c.taskOff }).substr(2) +
				", HeartbeatFPS -> 0x" + Helper::FormatOffsetList({ c.fpsOff }).substr(2) +
				" (tag=" + c.label + ", fps=" + std::to_string(c.fps) + ")");
			Globals::offsets.Add(RbxDumper::Offset("HeartbeatTask", "RunService", c.taskOff, "unsigned __int64",
				RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
			Globals::offsets.Add(RbxDumper::Offset("HeartbeatFPS", "RunService", c.fpsOff, "double",
				RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
		}
		else {
			// Pick the candidate closest to the live FPS cap rather than blindly taking index 0.
			size_t bestIdx = 0;
			double bestDiff = std::abs(chosenPool[0].fps - liveMaxFps);
			std::ostringstream candDesc;
			for (size_t idx = 0; idx < chosenPool.size(); ++idx) {
				if (idx > 0) candDesc << ", ";
				candDesc << "(task=0x" << std::hex << chosenPool[idx].taskOff
					<< ", fpsOff=0x" << chosenPool[idx].fpsOff << std::dec
					<< ", fps=" << chosenPool[idx].fps << ", tag=" << chosenPool[idx].label << ")";
				const double diff = std::abs(chosenPool[idx].fps - liveMaxFps);
				if (diff < bestDiff) {
					bestDiff = diff;
					bestIdx = idx;
				}
			}
			Logger::Log(Logger::Level::Warning, "[AMBIGUOUS] RunService::HeartbeatTask matched " +
				std::to_string(chosenPool.size()) + " candidates: " + candDesc.str() +
				"; picking closest to MaxFPS=" + std::to_string(liveMaxFps));
			const bool taskUnique = std::all_of(chosenPool.begin(), chosenPool.end(),
				[&](const HeartbeatCandidate& c) { return c.taskOff == chosenPool[bestIdx].taskOff; });
			Globals::offsets.Add(RbxDumper::Offset(
				"HeartbeatTask", "RunService", chosenPool[bestIdx].taskOff, "unsigned __int64",
				RbxDumper::OffsetStatus::Found, true, !taskUnique,
				taskUnique ? "" : ("ambiguous (" + std::to_string(chosenPool.size()) + " candidates)"),
				taskUnique ? RbxDumper::OffsetConfidence::High : RbxDumper::OffsetConfidence::Low));
			Globals::offsets.Add(RbxDumper::Offset(
				"HeartbeatFPS", "RunService", chosenPool[bestIdx].fpsOff, "double",
				RbxDumper::OffsetStatus::Found, true, true,
				"ambiguous (" + std::to_string(chosenPool.size()) + " candidates)",
				RbxDumper::OffsetConfidence::Low));
		}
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

				std::string name = Roblox::GetName(maybeRealDatamodel);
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
