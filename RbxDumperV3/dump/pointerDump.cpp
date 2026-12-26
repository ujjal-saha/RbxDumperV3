#include "../globals.h"
#include <cctype>
#include <algorithm>

bool isValidViewMatrix(const ViewMatrix_t& mat)
{
	if (std::abs(mat.arrData[2][3] - 0.1f) > 0.01f)
		return false;

	if (std::abs(mat.arrData[3][2] + 1.0f) < 0.01f &&
		std::abs(mat.arrData[3][3]) < 0.01f)
	{
		return false;
	}

	if (std::abs(mat.arrData[3][3]) < 10.0f ||
		std::abs(mat.arrData[3][3]) > 10000.0f)
	{
		return false;
	}

	for (int r = 0; r < 4; r++)
	{
		for (int c = 0; c < 4; c++)
		{
			const float value = mat.arrData[r][c];

			if (std::isnan(value) || std::isinf(value))
				return false;
		}
	}

	return true;
}

void Dump::StaticDump()
{
	Logger::Log(Logger::Level::Info, "Scanning for TaskScheduler::Pointer...");
	uintptr_t taskSchedulerPointer = 0;


	auto stringMatches = Helper::ScanStringRuntime("Default job arbiter must always be valid");
	for (uintptr_t strAddr : stringMatches)
	{
		auto xrefs = Helper::ScanXrefsRuntime(strAddr);
		for (uintptr_t xref : xrefs)
		{
			auto taskInstructions = Helper::DisassembleRuntime(xref, 200, 50);

			for (const auto& instruction : taskInstructions)
			{
				if (instruction.info.mnemonic == ZYDIS_MNEMONIC_MOV) {
					uintptr_t disp = Disassembler::Decoder::GetRipDisplacement(instruction);
					if (disp == 0) continue;

					uintptr_t addr = instruction.address + instruction.info.length + disp;
					uintptr_t possibleSched = Mem::Read<uintptr_t>(Globals::baseAddress + addr);
					if (!Mem::IsValid(possibleSched)) continue;

					taskSchedulerPointer = addr;
					break;
				}
			}

			if (taskSchedulerPointer != 0) break;
		}

		if (taskSchedulerPointer != 0) break;
	}

	if (!taskSchedulerPointer) {
		Logger::Log(Logger::Level::Error, "!!!!! TaskScheduler::Pointer failed to dump !!!!!");
	}

	Logger::Log(Logger::Level::Info, "Scanning for VisualEngine::Pointer && FakeDataModel::Pointer...");

	const std::vector<std::string> rttiSymbols = {
		"RBX::Graphics::VisualEngine",
		"RBX::DataModel",
		"RBX::PlayerConfigurer"
	};

	const auto results = rtti::scan(rttiSymbols);

	const auto visualEngineIt = results.find("RBX::Graphics::VisualEngine");
	const auto dataModelIt = results.find("RBX::DataModel");

	const uintptr_t visualEnginePointer = visualEngineIt != results.end() ? visualEngineIt->second : 0;
	const uintptr_t fakeDataModelPointer = dataModelIt != results.end() ? dataModelIt->second : 0;

	// PlayerConfigurer::Pointer: same global-pointer RTTI scan as VisualEngine and FakeDataModel.
	// The class name RBX::PlayerConfigurer is taken from the offset's own category name and is NOT yet
	// confirmed on this build. If rtti::scan cannot find it, the offset stays NotFound.
	const auto playerConfigurerIt = results.find("RBX::PlayerConfigurer");
	const uintptr_t playerConfigurerPointer = playerConfigurerIt != results.end() ? playerConfigurerIt->second : 0;

	if (!visualEnginePointer) {
		Logger::Log(Logger::Level::Error, "!!!!! VisualEngine::Pointer failed to dump !!!!!");
	}

	if (!fakeDataModelPointer) {
		Logger::Log(Logger::Level::Error, "!!!!! FakeDataModel::Pointer failed to dump !!!!!");
	}

	Logger::Log(Logger::Level::Success, "Finished main pointer dump!");

	if (taskSchedulerPointer)
		Globals::offsets.Add("Pointer", "TaskScheduler", taskSchedulerPointer, "unsigned __int64");
	else
		Globals::offsets.AddNotFound("Pointer", "TaskScheduler", "unsigned __int64");

	if (visualEnginePointer)
		Globals::offsets.Add("Pointer", "VisualEngine", visualEnginePointer, "unsigned __int64");
	else
		Globals::offsets.AddNotFound("Pointer", "VisualEngine", "unsigned __int64");

	if (fakeDataModelPointer)
		Globals::offsets.Add("Pointer", "FakeDataModel", fakeDataModelPointer, "unsigned __int64");
	else
		Globals::offsets.AddNotFound("Pointer", "FakeDataModel", "unsigned __int64");

	if (playerConfigurerPointer)
		Globals::offsets.Add("Pointer", "PlayerConfigurer", playerConfigurerPointer, "unsigned __int64");
	else {
		Logger::Log(Logger::Level::Warning, "PlayerConfigurer::Pointer: no global with RTTI RBX::PlayerConfigurer found");
		Globals::offsets.AddNotFound("Pointer", "PlayerConfigurer", "unsigned __int64");
	}

	uintptr_t taskScheduler = 0;
	if (taskSchedulerPointer) Mem::ReadChecked<uintptr_t>(Globals::baseAddress + taskSchedulerPointer, taskScheduler);

	uintptr_t jobStartOff = 0;
	uintptr_t jobEndOff = 0;
	uintptr_t jobNameOff = 0;
	bool foundJob = false;
	if (Mem::IsValid(taskScheduler)) {
		for (int i = 0x50; i < 0x250; i += sizeof(uintptr_t))
		{
			uintptr_t jobStart = 0;
			if (!Mem::ReadChecked<uintptr_t>(taskScheduler + i, jobStart) || !Mem::IsValid(jobStart)) continue;

			for (int j = 0x50; j < 0x250; j += sizeof(uintptr_t))
			{
				uintptr_t jobEnd = 0;
				if (!Mem::ReadChecked<uintptr_t>(taskScheduler + j, jobEnd) || !Mem::IsValid(jobEnd)) continue;
				if (jobEnd <= jobStart || (jobEnd - jobStart) >= 0x1000) continue;

				for (uintptr_t jobPtr = jobStart; jobPtr < jobEnd; jobPtr += 0x10) {
					uintptr_t job = 0;
					if (!Mem::ReadChecked<uintptr_t>(jobPtr, job) || !Mem::IsValid(job)) continue;

					for (int r = 0x10; r < 0x30; r += 0x8)
					{
						std::string jobName;
						if (Mem::ReadStringChecked(job + r, jobName) && jobName == "RenderJob") {
							jobStartOff = i;
							jobEndOff = j;
							jobNameOff = r;
							foundJob = true;
							goto foundjob;
						}
					}
				}
			}
		}
	}

foundjob:
	if (foundJob) {
		Globals::offsets.Add("JobStart", "TaskScheduler", jobStartOff, "unsigned __int64");
		Globals::offsets.Add("JobEnd", "TaskScheduler", jobEndOff, "unsigned __int64");
		Globals::offsets.Add("JobName", "TaskScheduler", jobNameOff, "string");
	}
	else {
		Globals::offsets.AddNotFound("JobStart", "TaskScheduler", "unsigned __int64");
		Globals::offsets.AddNotFound("JobEnd", "TaskScheduler", "unsigned __int64");
		Globals::offsets.AddNotFound("JobName", "TaskScheduler", "string");
	}

	uintptr_t fakeDataModel = 0;
	if (fakeDataModelPointer) Mem::ReadChecked<uintptr_t>(Globals::baseAddress + fakeDataModelPointer, fakeDataModel);
	RbxDumper::Offset realDataModelOffset = Helper::DoRTTIScan(RTTIScanConfig(
		"RealDataModel",
		"FakeDataModel",
		{ fakeDataModel },
		{ "RBX::DataModel" },
		"unsigned __int64",
		0x0, 0x1000, 0x0, { "fakeDataModel" }
	));

	Globals::dataModel = 0;
	if (Mem::IsValid(fakeDataModel) && realDataModelOffset.found) {
		Mem::ReadChecked<uintptr_t>(fakeDataModel + realDataModelOffset.value, Globals::dataModel);
	}
	if (Mem::IsValid(Globals::dataModel)) {
		Logger::Log(Logger::Level::Success, "DataModel found at: " + std::to_string(Globals::dataModel));
	} else {
		Logger::Log(Logger::Level::Warning, "DataModel not found (0)");
	}

	uintptr_t visualEngine = 0;
	if (visualEnginePointer) Mem::ReadChecked<uintptr_t>(Globals::baseAddress + visualEnginePointer, visualEngine);
	Helper::DoBasicScan(BasicScanConfig<Vector2>(
		"Dimensions",
		"VisualEngine",
		{ visualEngine },
		{ Globals::windowResolution },
		0x0, 0x1000, 0x0, false, 0.001f, { "visualEngine" }
	));

	Helper::LogSizeCandidates("VisualEngine", visualEngine, Globals::windowResolution.x, Globals::windowResolution.y);

	bool foundViewMatrix = false;
	if (Mem::IsValid(visualEngine)) {
		for (uintptr_t offset = 0x0; offset < 0x1000; offset += 0x10) {
			ViewMatrix_t candidateMatrix{};
			if (Mem::ReadChecked<ViewMatrix_t>(visualEngine + offset, candidateMatrix) && isValidViewMatrix(candidateMatrix))
			{
				Globals::offsets.Add("ViewMatrix", "VisualEngine", offset, "ViewMatrix_t");
				foundViewMatrix = true;
				break;
			}
		}
	}
	if (!foundViewMatrix) {
		Globals::offsets.AddNotFound("ViewMatrix", "VisualEngine", "ViewMatrix_t");
	}

	// Still placeholders (upstream stopped dumping these and no derivation is known yet):
	// RenderView::LightingValid, RenderView::SkyValid, ScriptContext::RequireBypass, MouseService::SensitivityPointer.
	// RenderView::VisualEngine/DeviceD3D11, PlayerConfigurer::Pointer and ModuleScript::IsCoreScript are scanned now.
	Globals::offsets.AddPlaceholder("LightingValid", "RenderView", "bool");
	Globals::offsets.AddPlaceholder("SkyValid", "RenderView", "bool");
	Globals::offsets.AddPlaceholder("RequireBypass", "ScriptContext", "unknown");
	Globals::offsets.AddPlaceholder("SensitivityPointer", "MouseService", "float");

	const auto renderViewField = Helper::DoRTTIScan(RTTIScanConfig(
		"RenderView",
		"VisualEngine",
		{ visualEngine },
		{ "RBX::Graphics::RenderView" },
		"unsigned __int64",
		0x0, 0x1000, 0x0, { "visualEngine" }
	));

	// RenderView::VisualEngine and RenderView::DeviceD3D11.
	// The RenderView object comes from VisualEngine::RenderView. Inside it:
	//  - VisualEngine is the field whose value equals the VisualEngine pointer we already hold.
	//  - DeviceD3D11 is the field whose pointee has an RTTI class name containing "D3D11".
	// Each offset is only accepted when exactly one field qualifies. Not yet confirmed in-game.
	uintptr_t renderViewObject = 0;
	if (renderViewField.found && Mem::IsValid(visualEngine)) {
		Mem::ReadChecked<uintptr_t>(visualEngine + renderViewField.value, renderViewObject);
	}

	std::vector<uintptr_t> visualEngineFields;
	std::vector<std::pair<uintptr_t, std::string>> exactDeviceFields;
	std::vector<std::pair<uintptr_t, std::string>> looseDeviceFields;

	if (Mem::IsValid(renderViewObject)) {
		for (uintptr_t off = 0x0; off < 0x1000; off += sizeof(uintptr_t)) {
			uintptr_t pointee = 0;
			if (!Mem::ReadChecked<uintptr_t>(renderViewObject + off, pointee) || !Mem::IsValid(pointee)) continue;

			if (pointee == visualEngine) {
				visualEngineFields.push_back(off);
				continue;
			}

			std::string rttiName;
			try {
				rttiName = rtti::get(pointee);
			}
			catch (...) {
				continue;
			}

			std::string lowered = rttiName;
			std::transform(lowered.begin(), lowered.end(), lowered.begin(),
				[](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (lowered.find("deviced3d11") != std::string::npos &&
				lowered.find("_ref_count") == std::string::npos) {
				exactDeviceFields.push_back({ off, rttiName });
			}
			else if (lowered.find("d3d11") != std::string::npos) {
				looseDeviceFields.push_back({ off, rttiName });
			}
		}
	}
	else {
		Logger::Log(Logger::Level::Warning, "RenderView object not resolved, skipping RenderView::VisualEngine/DeviceD3D11");
	}

	if (visualEngineFields.size() == 1) {
		Globals::offsets.Add("VisualEngine", "RenderView", visualEngineFields[0], "unsigned __int64");
	}
	else {
		Logger::Log(Logger::Level::Warning, "RenderView::VisualEngine: " + std::to_string(visualEngineFields.size()) +
			" fields hold the VisualEngine pointer: " + Helper::FormatOffsetList(visualEngineFields));
		Globals::offsets.AddNotFound("VisualEngine", "RenderView", "unsigned __int64");
	}

	const auto& deviceFields = (exactDeviceFields.size() == 1) ? exactDeviceFields :
		(!exactDeviceFields.empty() ? exactDeviceFields : looseDeviceFields);

	if (deviceFields.size() == 1) {
		Logger::Log(Logger::Level::Info, "RenderView::DeviceD3D11 matched class = " + deviceFields[0].second);
		Globals::offsets.Add("DeviceD3D11", "RenderView", deviceFields[0].first, "unsigned __int64");
	}
	else {
		std::vector<uintptr_t> offs;
		for (const auto& f : deviceFields) {
			offs.push_back(f.first);
			Logger::Log(Logger::Level::Info, "[DIAG] RenderView D3D11-like field +" + Helper::FormatOffsetList({ f.first }) + " class = " + f.second);
		}
		Logger::Log(Logger::Level::Warning, "RenderView::DeviceD3D11: " + std::to_string(deviceFields.size()) +
			" fields with a D3D11 class name " + Helper::FormatOffsetList(offs));
		Globals::offsets.AddNotFound("DeviceD3D11", "RenderView", "unsigned __int64");
	}
}
