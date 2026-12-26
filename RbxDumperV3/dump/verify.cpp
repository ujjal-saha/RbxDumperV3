#include "../globals.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// Dump::Verify checks a chosen set of dumped offsets against live game state.
// Each check reads memory through the offsets the dumper just found and compares the result
// with something that does not come from the scan that produced the offset.
// PASS/FAIL checks are machine-judged. MANUAL lines print a value for you to compare by eye.
namespace {
	int passCount = 0;
	int failCount = 0;
	int skipCount = 0;

	void pass(const std::string& id, const std::string& detail) {
		++passCount;
		Logger::Log(Logger::Level::Success, "[VERIFY] PASS " + id + " | " + detail);
	}

	void fail(const std::string& id, const std::string& detail) {
		++failCount;
		Logger::Log(Logger::Level::Error, "[VERIFY] FAIL " + id + " | " + detail);
	}

	void skip(const std::string& id, const std::string& why) {
		++skipCount;
		Logger::Log(Logger::Level::Warning, "[VERIFY] SKIP " + id + " | " + why);
	}

	void manual(const std::string& id, const std::string& detail) {
		Logger::Log(Logger::Level::Info, "[VERIFY] MANUAL " + id + " | " + detail);
	}

	void check(const std::string& id, bool ok, const std::string& detail) {
		if (ok) pass(id, detail);
		else fail(id, detail);
	}

	RbxDumper::Offset entry(const char* name, const char* category) {
		return Globals::offsets.get(name, category);
	}

	uintptr_t off(const char* name, const char* category) {
		return Globals::offsets.get(name, category).value;
	}

	std::string fnum(double v) {
		char buf[64];
		std::snprintf(buf, sizeof(buf), "%.3f", v);
		return buf;
	}

	std::string hex(uintptr_t v) {
		char buf[32];
		std::snprintf(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(v));
		return buf;
	}

	bool finite3(const Vector3& v) {
		return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
	}

	// Rows of a rotation matrix must be unit length and mutually perpendicular.
	bool isRotationMatrix(const Matrix3x3& m) {
		for (float f : m.data) {
			if (!std::isfinite(f)) return false;
		}

		const auto dot = [&](int a, int b) {
			return m.data[a * 3] * m.data[b * 3] + m.data[a * 3 + 1] * m.data[b * 3 + 1] + m.data[a * 3 + 2] * m.data[b * 3 + 2];
		};

		for (int r = 0; r < 3; ++r) {
			if (std::abs(dot(r, r) - 1.0f) > 0.01f) return false;
		}

		return std::abs(dot(0, 1)) < 0.01f && std::abs(dot(0, 2)) < 0.01f && std::abs(dot(1, 2)) < 0.01f;
	}
}

void Dump::Verify() {
	passCount = failCount = skipCount = 0;
	Logger::Log(Logger::Level::Info, "[VERIFY] Checking selected offsets against live game state...");

	const uintptr_t dm = Globals::dataModel;
	if (!Mem::IsValid(dm)) {
		skip("DataModel", "DataModel pointer invalid, live checks skipped");
		Logger::Log(Logger::Level::Error, "[VERIFY] DONE | pass=0 fail=0 skip=1 (DataModel not resolved)");
	}
	else {
		// 1. Instance chain: children list, name container, name.
		{
			const auto children = Roblox::GetChildren(dm);
			std::vector<std::string> names;
			bool hasWorkspace = false;
			bool hasPlayers = false;
			for (uintptr_t child : children) {
				const std::string name = Roblox::GetName(child);
				if (name == "Workspace") hasWorkspace = true;
				if (name == "Players") hasPlayers = true;
				if (names.size() < 10) names.push_back(name);
			}

			std::string list;
			for (const auto& n : names) list += (list.empty() ? "" : ", ") + n;
			check("Instance::ChildrenStart/NameContainer/Name",
				hasWorkspace && hasPlayers && !children.empty(),
				"DataModel has " + std::to_string(children.size()) + " children, first: " + list);
		}

		// 2. Class descriptor chain reads back the class name "DataModel".
		{
			const uintptr_t classDesc = entry("ClassDescriptor", "Instance").found
				? Mem::Read<uintptr_t>(dm + off("ClassDescriptor", "Instance")) : 0;
			const uintptr_t namePtr = Mem::IsValid(classDesc) ? Mem::Read<uintptr_t>(classDesc + off("ClassName", "Instance")) : 0;
			const std::string className = Mem::IsValid(namePtr) ? Mem::ReadString(namePtr) : "invalid_str";
			check("Instance::ClassDescriptor/ClassName", className == "DataModel", "class name read = \"" + className + "\"");
		}

		// 3. DataModel::Workspace points at the instance named Workspace whose Parent is the DataModel.
		const uintptr_t workspace = entry("Workspace", "DataModel").found
			? Mem::Read<uintptr_t>(dm + off("Workspace", "DataModel")) : 0;
		{
			const bool valid = Mem::IsValid(workspace);
			const std::string name = valid ? Roblox::GetName(workspace) : "invalid_str";
			const uintptr_t parent = (valid && entry("Parent", "Instance").found)
				? Mem::Read<uintptr_t>(workspace + off("Parent", "Instance")) : 0;
			check("DataModel::Workspace + Instance::Parent",
				valid && name == "Workspace" && parent == dm,
				"name = \"" + name + "\", parent = " + hex(parent) + ", DataModel = " + hex(dm));
		}

		// 4. IDs read back through the offsets must equal config.json.
		{
			const uint64_t placeId = entry("PlaceId", "DataModel").found ? Mem::Read<uint64_t>(dm + off("PlaceId", "DataModel")) : 0;
			const uint64_t gameId = entry("GameId", "DataModel").found ? Mem::Read<uint64_t>(dm + off("GameId", "DataModel")) : 0;
			const uint64_t creatorId = entry("CreatorId", "DataModel").found ? Mem::Read<uint64_t>(dm + off("CreatorId", "DataModel")) : 0;
			check("DataModel::PlaceId", placeId == DumperConfig::placeId, "read " + std::to_string(placeId) + ", config " + std::to_string(DumperConfig::placeId));
			check("DataModel::GameId", gameId == DumperConfig::gameId, "read " + std::to_string(gameId) + ", config " + std::to_string(DumperConfig::gameId));
			check("DataModel::CreatorId", creatorId == DumperConfig::creatorId, "read " + std::to_string(creatorId) + ", config " + std::to_string(DumperConfig::creatorId));
		}

		// 5. Local player: values you can compare with your own account.
		uintptr_t localPlayer = 0;
		{
			localPlayer = Roblox::GetLocalPlayer();

			if (!Mem::IsValid(localPlayer)) {
				skip("Player::LocalPlayer", "LocalPlayer offset unresolved or pointer invalid");
			}
			else {
				const std::string name = Roblox::GetName(localPlayer);
				const uint64_t userId = entry("UserId", "Player").found ? Mem::Read<uint64_t>(localPlayer + off("UserId", "Player")) : 0;
				const std::string display = entry("DisplayName", "Player").found ? Mem::ReadString(localPlayer + off("DisplayName", "Player")) : "unresolved";
				const std::string locale = entry("LocaleId", "Player").found ? Mem::ReadString(localPlayer + off("LocaleId", "Player")) : "unresolved";

				check("Player::LocalPlayer + UserId", !name.empty() && name != "invalid_str" && userId > 0 && userId < 100000000000ULL,
					"name = \"" + name + "\", userId = " + std::to_string(userId));
				manual("Player identity", "compare with your account: username \"" + name + "\", display name \"" + display +
					"\", user id " + std::to_string(userId) + ", locale \"" + locale + "\"");
			}
		}

		// 6. Humanoid health values.
		uintptr_t character = 0;
		uintptr_t humanoid = 0;
		if (Mem::IsValid(localPlayer) && entry("ModelInstance", "Player").found) {
			character = Mem::Read<uintptr_t>(localPlayer + off("ModelInstance", "Player"));
			humanoid = Mem::IsValid(character) ? Roblox::FindFirstChild(character, "Humanoid") : 0;
		}

		if (!Mem::IsValid(humanoid)) {
			skip("Humanoid", "character or Humanoid not found");
		}
		else {
			const float health = entry("Health", "Humanoid").found ? Mem::Read<float>(humanoid + off("Health", "Humanoid")) : NAN;
			const float maxHealth = entry("MaxHealth", "Humanoid").found ? Mem::Read<float>(humanoid + off("MaxHealth", "Humanoid")) : NAN;
			const float walkSpeed = entry("Walkspeed", "Humanoid").found ? Mem::Read<float>(humanoid + off("Walkspeed", "Humanoid")) : NAN;

			check("Humanoid::Health/MaxHealth",
				std::isfinite(health) && std::isfinite(maxHealth) && maxHealth > 0.f && health > 0.f && health <= maxHealth,
				"health = " + fnum(health) + ", max = " + fnum(maxHealth));
			check("Humanoid::Walkspeed", std::isfinite(walkSpeed) && walkSpeed > 0.f && walkSpeed < 1000.f, "walkspeed = " + fnum(walkSpeed));
			manual("Humanoid values", "compare with the game: health " + fnum(health) + " / " + fnum(maxHealth) + ", walkspeed " + fnum(walkSpeed));
		}

		// 7. Camera.
		if (Mem::IsValid(workspace)) {
			const uintptr_t camera = entry("CurrentCamera", "Workspace").found
				? Mem::Read<uintptr_t>(workspace + off("CurrentCamera", "Workspace")) : 0;
			const bool cameraValid = Mem::IsValid(camera);

			check("Workspace::CurrentCamera",
				cameraValid && Roblox::GetName(camera) == "Camera",
				"name = \"" + (cameraValid ? Roblox::GetName(camera) : std::string("invalid_str")) + "\"");

			if (cameraValid) {
				const Matrix3x3 rotation = entry("Rotation", "Camera").found
					? Mem::Read<Matrix3x3>(camera + off("Rotation", "Camera")) : Matrix3x3{};
				check("Camera::Rotation", entry("Rotation", "Camera").found && isRotationMatrix(rotation),
					"rows are unit length and perpendicular");

				if (Mem::IsValid(humanoid) && entry("CameraSubject", "Camera").found) {
					const uintptr_t subject = Mem::Read<uintptr_t>(camera + off("CameraSubject", "Camera"));
					check("Camera::CameraSubject", subject == humanoid, "subject = " + hex(subject) + ", Humanoid = " + hex(humanoid));
				}
				else {
					skip("Camera::CameraSubject", "no Humanoid or CameraSubject unresolved");
				}

				const float fov = entry("FieldOfView", "Camera").found ? Mem::Read<float>(camera + off("FieldOfView", "Camera")) : NAN;
				check("Camera::FieldOfView", std::isfinite(fov) && fov > 0.f && fov < 3.2f, "fov = " + fnum(fov));

				// Camera position must be near the character's HumanoidRootPart position,
				// which is read through a different offset chain (BasePart::Primitive + Primitive::Position).
				const auto cameraPosEntry = entry("Position", "Camera");
				const uintptr_t root = Mem::IsValid(character) ? Roblox::FindFirstChild(character, "HumanoidRootPart") : 0;

				if (!cameraPosEntry.found) {
					skip("Camera::Position", "offset is unresolved");
				}
				else if (!Mem::IsValid(root)) {
					skip("Camera::Position", "HumanoidRootPart not found");
				}
				else {
					const Vector3 camPos = Mem::Read<Vector3>(camera + cameraPosEntry.value);
					const uintptr_t primitive = entry("Primitive", "BasePart").found
						? Mem::Read<uintptr_t>(root + off("Primitive", "BasePart")) : 0;
					const Vector3 rootPos = (Mem::IsValid(primitive) && entry("Position", "Primitive").found)
						? Mem::Read<Vector3>(primitive + off("Position", "Primitive"))
						: Vector3(NAN, NAN, NAN);

					if (!finite3(camPos) || !finite3(rootPos)) {
						fail("Camera::Position + Primitive::Position", "non-finite value, camera " + fnum(camPos.x) + "," + fnum(camPos.y) + "," + fnum(camPos.z));
					}
					else {
						const double dx = camPos.x - rootPos.x;
						const double dy = camPos.y - rootPos.y;
						const double dz = camPos.z - rootPos.z;
						const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
						check("Camera::Position + Primitive::Position", dist < 60.0,
							"camera " + fnum(camPos.x) + "," + fnum(camPos.y) + "," + fnum(camPos.z) +
							" | root " + fnum(rootPos.x) + "," + fnum(rootPos.y) + "," + fnum(rootPos.z) + " | distance " + fnum(dist));
					}
				}
			}
		}
		else {
			skip("Camera", "Workspace pointer invalid");
		}

		// 8. TaskScheduler, RenderJob, VisualEngine, RenderView, and RunService chains.
		{
			const auto tsPtr = entry("Pointer", "TaskScheduler");
			const auto jobStartOff = entry("JobStart", "TaskScheduler");
			const auto jobEndOff = entry("JobEnd", "TaskScheduler");
			const auto jobNameOff = entry("JobName", "TaskScheduler");
			uintptr_t ts = 0;
			uintptr_t renderJob = 0;
			if (tsPtr.found && Mem::ReadChecked<uintptr_t>(Globals::baseAddress + tsPtr.value, ts) && Mem::IsValid(ts) &&
				jobStartOff.found && jobEndOff.found && jobNameOff.found) {
				uintptr_t js = 0, je = 0;
				Mem::ReadChecked<uintptr_t>(ts + jobStartOff.value, js);
				Mem::ReadChecked<uintptr_t>(ts + jobEndOff.value, je);
				size_t jobCount = 0;
				if (Mem::IsValid(js) && Mem::IsValid(je) && je > js && (je - js) < 0x10000) {
					for (uintptr_t p = js; p < je; p += 0x10) {
						uintptr_t job = 0;
						if (!Mem::ReadChecked<uintptr_t>(p, job) || !Mem::IsValid(job)) continue;
						++jobCount;
						std::string jn;
						if (Mem::ReadStringChecked(job + jobNameOff.value, jn) && jn == "RenderJob") {
							renderJob = job;
						}
					}
				}
				check("TaskScheduler::Jobs", jobCount > 0 && jobCount < 500 && Mem::IsValid(renderJob),
					"jobs=" + std::to_string(jobCount) + ", RenderJob=" + hex(renderJob));

				const auto maxFpsOff = entry("MaxFPS", "TaskScheduler");
				if (maxFpsOff.found) {
					double frameDt = 0.0;
					const bool okDt = Mem::ReadChecked<double>(ts + maxFpsOff.value, frameDt) &&
						std::isfinite(frameDt) && frameDt > 0.0;
					const double fpsVal = okDt ? (1.0 / frameDt) : 0.0;
					check("TaskScheduler::MaxFPS", okDt && std::abs(fpsVal - Globals::maxFps) < 1.5,
						"read fps=" + fnum(fpsVal) + ", config=" + fnum(Globals::maxFps));
				}
				else {
					skip("TaskScheduler::MaxFPS", "MaxFPS unresolved");
				}
			}
			else {
				skip("TaskScheduler::Jobs", "TaskScheduler pointer or job offsets unresolved");
			}

			if (Mem::IsValid(renderJob) && entry("FakeDataModel", "RenderJob").found && entry("RealDataModel", "RenderJob").found) {
				uintptr_t rjFakeDm = 0, rjRealDm = 0;
				Mem::ReadChecked<uintptr_t>(renderJob + off("FakeDataModel", "RenderJob"), rjFakeDm);
				if (Mem::IsValid(rjFakeDm)) Mem::ReadChecked<uintptr_t>(rjFakeDm + off("RealDataModel", "RenderJob"), rjRealDm);
				check("RenderJob::FakeDataModel + RealDataModel", rjRealDm == dm,
					"read=" + hex(rjRealDm) + ", DataModel=" + hex(dm));
			}
			else {
				skip("RenderJob::FakeDataModel + RealDataModel", "RenderJob or offsets unresolved");
			}

			const auto vePtr = entry("Pointer", "VisualEngine");
			uintptr_t ve = 0;
			if (vePtr.found && Mem::ReadChecked<uintptr_t>(Globals::baseAddress + vePtr.value, ve) && Mem::IsValid(ve)) {
				if (entry("FakeDataModel", "VisualEngine").found && entry("RealDataModel", "FakeDataModel").found) {
					uintptr_t veFakeDm = 0, veRealDm = 0;
					Mem::ReadChecked<uintptr_t>(ve + off("FakeDataModel", "VisualEngine"), veFakeDm);
					if (Mem::IsValid(veFakeDm)) Mem::ReadChecked<uintptr_t>(veFakeDm + off("RealDataModel", "FakeDataModel"), veRealDm);
					check("VisualEngine::FakeDataModel + RealDataModel", veRealDm == dm,
						"read=" + hex(veRealDm) + ", DataModel=" + hex(dm));
				}
				else {
					skip("VisualEngine::FakeDataModel + RealDataModel", "VisualEngine::FakeDataModel unresolved");
				}

				if (entry("ViewMatrix", "VisualEngine").found) {
					ViewMatrix_t vm{};
					const bool vmOk = Mem::ReadChecked<ViewMatrix_t>(ve + off("ViewMatrix", "VisualEngine"), vm) &&
						std::isfinite(vm.arrData[2][3]) && std::abs(vm.arrData[2][3] - 0.1f) <= 0.02f &&
						std::isfinite(vm.arrData[3][3]) && std::abs(vm.arrData[3][3]) >= 10.0f;
					check("VisualEngine::ViewMatrix", vmOk,
						"m23=" + fnum(vm.arrData[2][3]) + ", m33=" + fnum(vm.arrData[3][3]));
				}
				else {
					skip("VisualEngine::ViewMatrix", "ViewMatrix unresolved");
				}

				if (entry("ToRenderView1", "DataModel").found && entry("ToRenderView2", "DataModel").found &&
					entry("ToRenderView3", "DataModel").found && entry("VisualEngine", "RenderView").found) {
					uintptr_t p1 = 0, p2 = 0, rv = 0, rvVe = 0;
					Mem::ReadChecked<uintptr_t>(dm + off("ToRenderView1", "DataModel"), p1);
					if (Mem::IsValid(p1)) Mem::ReadChecked<uintptr_t>(p1 + off("ToRenderView2", "DataModel"), p2);
					if (Mem::IsValid(p2)) Mem::ReadChecked<uintptr_t>(p2 + off("ToRenderView3", "DataModel"), rv);
					if (Mem::IsValid(rv)) Mem::ReadChecked<uintptr_t>(rv + off("VisualEngine", "RenderView"), rvVe);
					check("DataModel::ToRenderView + RenderView::VisualEngine", rvVe == ve,
						"RenderView=" + hex(rv) + ", VE=" + hex(rvVe) + ", expected=" + hex(ve));

					if (entry("DeviceD3D11", "RenderView").found && Mem::IsValid(rv)) {
						uintptr_t devPtr = 0;
						Mem::ReadChecked<uintptr_t>(rv + off("DeviceD3D11", "RenderView"), devPtr);
						const std::string devRtti = Mem::IsValid(devPtr) ? rtti::get(devPtr) : "";
						check("RenderView::DeviceD3D11", devRtti.find("DeviceD3D11") != std::string::npos,
							"rtti=\"" + devRtti + "\"");
					}
					else {
						skip("RenderView::DeviceD3D11", "DeviceD3D11 unresolved");
					}
				}
				else {
					skip("DataModel::ToRenderView + RenderView::VisualEngine", "RenderView chain offsets unresolved");
				}
			}
			else {
				skip("VisualEngine", "VisualEngine pointer unresolved");
			}

			const uintptr_t runService = Roblox::FindFirstChild(dm, "Run Service");
			if (Mem::IsValid(runService) && entry("HeartbeatTask", "RunService").found && entry("HeartbeatFPS", "RunService").found) {
				uintptr_t hbTask = 0;
				Mem::ReadChecked<uintptr_t>(runService + off("HeartbeatTask", "RunService"), hbTask);
				double hbDt = 0.0;
				const bool okDt = Mem::IsValid(hbTask) && Mem::ReadChecked<double>(hbTask + off("HeartbeatFPS", "RunService"), hbDt) &&
					std::isfinite(hbDt) && hbDt > 0.0;
				const double hbFps = okDt ? (1.0 / hbDt) : 0.0;
				std::string taskLabel = Mem::IsValid(hbTask) ? rtti::get(hbTask) : "";
				if (Mem::IsValid(hbTask) && jobNameOff.found) {
					std::string jn;
					if (Mem::ReadStringChecked(hbTask + jobNameOff.value, jn) && !jn.empty()) taskLabel = jn;
				}
				check("RunService::HeartbeatTask + HeartbeatFPS", okDt && hbFps >= 1.0 && hbFps <= 1000.0,
					"task=\"" + taskLabel + "\", fps=" + fnum(hbFps));
			}
			else {
				skip("RunService::HeartbeatTask + HeartbeatFPS", "RunService or Heartbeat offsets unresolved");
			}
		}

		// 9. Workspace, World, Terrain, and Parts checks.
		if (Mem::IsValid(workspace)) {
			if (entry("World", "Workspace").found && entry("Gravity", "World").found) {
				uintptr_t world = 0;
				float gravity = NAN;
				Mem::ReadChecked<uintptr_t>(workspace + off("World", "Workspace"), world);
				if (Mem::IsValid(world)) Mem::ReadChecked<float>(world + off("Gravity", "World"), gravity);
				check("Workspace::World + World::Gravity", std::isfinite(gravity) && gravity > 1.0f && gravity < 1000.0f,
					"gravity=" + fnum(gravity));

				if (entry("ReadOnlyGravity", "Workspace").found) {
					float roGravity = NAN;
					Mem::ReadChecked<float>(workspace + off("ReadOnlyGravity", "Workspace"), roGravity);
					check("Workspace::ReadOnlyGravity", std::isfinite(roGravity) && std::abs(roGravity - gravity) < 0.01f,
						"readOnly=" + fnum(roGravity) + ", world=" + fnum(gravity));
				}
			}
			else {
				skip("Workspace::World + World::Gravity", "World or Gravity unresolved");
			}

			if (entry("DistributedGameTime", "Workspace").found) {
				double dgt = NAN;
				Mem::ReadChecked<double>(workspace + off("DistributedGameTime", "Workspace"), dgt);
				check("Workspace::DistributedGameTime", std::isfinite(dgt) && dgt >= 0.0 && dgt < 1e7,
					"time=" + fnum(dgt));
			}

			const uintptr_t posPart = Roblox::FindFirstChild(workspace, "Position");
			const uintptr_t sizePart = Roblox::FindFirstChild(workspace, "Size");
			const uintptr_t part67 = Roblox::FindFirstChild(workspace, "67");
			if (Mem::IsValid(posPart) && entry("Primitive", "BasePart").found) {
				uintptr_t prim = 0;
				Mem::ReadChecked<uintptr_t>(posPart + off("Primitive", "BasePart"), prim);
				if (Mem::IsValid(prim) && entry("Owner", "Primitive").found) {
					uintptr_t owner = 0;
					Mem::ReadChecked<uintptr_t>(prim + off("Owner", "Primitive"), owner);
					check("BasePart::Primitive + Primitive::Owner", owner == posPart,
						"owner=" + hex(owner) + ", part=" + hex(posPart));
				}
				if (Mem::IsValid(prim) && entry("Rotation", "Primitive").found) {
					Matrix3x3 rot{};
					const bool rotOk = Mem::ReadChecked<Matrix3x3>(prim + off("Rotation", "Primitive"), rot) && isRotationMatrix(rot);
					check("Primitive::Rotation", rotOk, "orthonormal 3x3 rotation matrix");
				}
				if (Mem::IsValid(sizePart) && entry("Size", "Primitive").found) {
					uintptr_t sizePrim = 0;
					Vector3 sz{};
					Mem::ReadChecked<uintptr_t>(sizePart + off("Primitive", "BasePart"), sizePrim);
					const bool szOk = Mem::IsValid(sizePrim) && Mem::ReadChecked<Vector3>(sizePrim + off("Size", "Primitive"), sz) &&
						finite3(sz) && sz.x > 0.f && sz.y > 0.f && sz.z > 0.f;
					check("Primitive::Size", szOk, "size=" + fnum(sz.x) + "," + fnum(sz.y) + "," + fnum(sz.z));
				}
				if (entry("Flags", "Primitive").found && entry("Anchored", "PrimitiveFlags").found &&
					entry("CanCollide", "PrimitiveFlags").found && Mem::IsValid(sizePart) && Mem::IsValid(part67)) {
					uintptr_t pSize = 0, p67 = 0;
					Mem::ReadChecked<uintptr_t>(sizePart + off("Primitive", "BasePart"), pSize);
					Mem::ReadChecked<uintptr_t>(part67 + off("Primitive", "BasePart"), p67);
					BYTE fPos = 0, fSize = 0, f67 = 0;
					const uintptr_t fOff = off("Flags", "Primitive");
					const uint8_t aMask = static_cast<uint8_t>(off("Anchored", "PrimitiveFlags"));
					const uint8_t cMask = static_cast<uint8_t>(off("CanCollide", "PrimitiveFlags"));
					const bool readOk = Mem::ReadChecked<BYTE>(prim + fOff, fPos) &&
						Mem::IsValid(pSize) && Mem::ReadChecked<BYTE>(pSize + fOff, fSize) &&
						Mem::IsValid(p67) && Mem::ReadChecked<BYTE>(p67 + fOff, f67);
					const bool bitsOk = readOk &&
						((fPos & aMask) != 0) && ((fPos & cMask) != 0) &&
						((fSize & aMask) != 0) && ((fSize & cMask) == 0) &&
						((f67 & aMask) == 0) && ((f67 & cMask) != 0);
					check("Primitive::Flags", bitsOk,
						"Position=" + hex(fPos) + ", Size=" + hex(fSize) + ", 67=" + hex(f67));
				}
				else {
					skip("Primitive::Flags", "Flags or PrimitiveFlags bitmasks unresolved");
				}
			}

			if (Mem::IsValid(part67) && entry("Transparency", "BasePart").found) {
				float tr = NAN;
				Mem::ReadChecked<float>(part67 + off("Transparency", "BasePart"), tr);
				check("BasePart::Transparency", std::isfinite(tr) && std::abs(tr - 0.231f) < 0.01f,
					"read=" + fnum(tr) + ", expected=0.231");
			}

			const auto shapeEntry = entry("Shape", "BasePart");
			const uintptr_t rotPart = Roblox::FindFirstChild(workspace, "Rotation");
			if (shapeEntry.found && Mem::IsValid(posPart) && Mem::IsValid(sizePart) && Mem::IsValid(rotPart)) {
				int s1 = -1, s2 = -1, s3 = -1;
				if (shapeEntry.type == "uint8_t" || shapeEntry.type == "unsigned char") {
					uint8_t b1 = 0, b2 = 0, b3 = 0;
					if (Mem::ReadChecked<uint8_t>(posPart + shapeEntry.value, b1) &&
						Mem::ReadChecked<uint8_t>(sizePart + shapeEntry.value, b2) &&
						Mem::ReadChecked<uint8_t>(rotPart + shapeEntry.value, b3)) {
						s1 = b1; s2 = b2; s3 = b3;
					}
				}
				else {
					Mem::ReadChecked<int>(posPart + shapeEntry.value, s1);
					Mem::ReadChecked<int>(sizePart + shapeEntry.value, s2);
					Mem::ReadChecked<int>(rotPart + shapeEntry.value, s3);
				}
				check("BasePart::Shape", s1 == 1 && s2 == 0 && s3 == 2,
					"Position=" + std::to_string(s1) + ", Size=" + std::to_string(s2) + ", Rotation=" + std::to_string(s3));
			}
			else {
				skip("BasePart::Shape", "Shape offset or test parts unresolved");
			}

			const uintptr_t weldFolder = Roblox::FindFirstChild(workspace, "Welds");
			const uintptr_t weld = Mem::IsValid(weldFolder) ? Roblox::FindFirstChild(weldFolder, "Weld") : 0;
			const uintptr_t weldP1 = Mem::IsValid(weldFolder) ? Roblox::FindFirstChild(weldFolder, "Part1") : 0;
			const uintptr_t weldP2 = Mem::IsValid(weldFolder) ? Roblox::FindFirstChild(weldFolder, "Part2") : 0;
			if (Mem::IsValid(weld) && Mem::IsValid(weldP1) && Mem::IsValid(weldP2) &&
				entry("Part0", "JointInstance").found && entry("Part1", "JointInstance").found) {
				uintptr_t p0 = 0, p1 = 0;
				Mem::ReadChecked<uintptr_t>(weld + off("Part0", "JointInstance"), p0);
				Mem::ReadChecked<uintptr_t>(weld + off("Part1", "JointInstance"), p1);
				check("JointInstance::Part0/Part1", p0 == weldP1 && p1 == weldP2,
					"Part0=" + hex(p0) + ", Part1=" + hex(p1));
			}

			// 10. Scripts & Bytecode checks.
			const uintptr_t ls = Roblox::FindFirstChild(workspace, "LocalScript");
			const uintptr_t ms = Roblox::FindFirstChild(workspace, "ModuleScript");
			const uintptr_t sc = Roblox::FindFirstChild(workspace, "Script");
			if (Mem::IsValid(ls) && entry("GUID", "LocalScript").found) {
				std::string guid;
				Mem::ReadStringChecked(ls + off("GUID", "LocalScript"), guid);
				check("LocalScript::GUID", guid.size() >= 36 && guid.front() == '{' && guid.back() == '}',
					"guid=" + guid);
			}
			if (entry("ByteCode", "LocalScript").found && entry("ByteCode", "ModuleScript").found &&
				entry("ByteCode", "Script").found && entry("Size", "ByteCode").found && entry("Pointer", "ByteCode").found &&
				Mem::IsValid(ls) && Mem::IsValid(ms) && Mem::IsValid(sc)) {
				auto readBc = [&](uintptr_t inst, uintptr_t bcOff, uintptr_t& outSize, std::vector<uint8_t>& outBytes) -> bool {
					uintptr_t emb = 0, ptr = 0;
					outSize = 0;
					if (!Mem::ReadChecked<uintptr_t>(inst + bcOff, emb) || !Mem::IsValid(emb)) return false;
					if (!Mem::ReadChecked<uintptr_t>(emb + off("Size", "ByteCode"), outSize) || outSize == 0 || outSize > 0x100000) return false;
					if (!Mem::ReadChecked<uintptr_t>(emb + off("Pointer", "ByteCode"), ptr) || !Mem::IsValid(ptr)) return false;
					outBytes = Mem::ReadBytesSafe(ptr, outSize);
					return outBytes.size() == outSize;
				};
				uintptr_t szL = 0, szM = 0, szS = 0;
				std::vector<uint8_t> bL, bM, bS;
				const bool okL = readBc(ls, off("ByteCode", "LocalScript"), szL, bL);
				const bool okM = readBc(ms, off("ByteCode", "ModuleScript"), szM, bM);
				const bool okS = readBc(sc, off("ByteCode", "Script"), szS, bS);
				check("Scripts::ByteCode", okL && okM && okS && szL == szM && szM == szS && bL == bM && bM == bS,
					"size=" + std::to_string(szL));
			}
			else {
				skip("Scripts::ByteCode", "one or more ByteCode offsets unresolved");
			}
		}

		// 11. Lighting / Sky & UI Text checks.
		{
			const uintptr_t lighting = Roblox::FindFirstChild(dm, "Lighting");
			if (Mem::IsValid(lighting) && entry("Sky", "Lighting").found && entry("SunTextureId", "Sky").found) {
				uintptr_t sky = 0;
				std::string sunTex;
				Mem::ReadChecked<uintptr_t>(lighting + off("Sky", "Lighting"), sky);
				if (Mem::IsValid(sky)) Mem::ReadStringChecked(sky + off("SunTextureId", "Sky"), sunTex);
				const uintptr_t wsSky = Mem::IsValid(workspace) ? Roblox::FindFirstChild(workspace, "Sky") : 0;
				std::string wsSunTex;
				if (Mem::IsValid(wsSky)) Mem::ReadStringChecked(wsSky + off("SunTextureId", "Sky"), wsSunTex);
				check("Lighting::Sky + Sky::SunTextureId",
					Mem::IsValid(sky) && sunTex.rfind("rbxasset", 0) == 0 &&
					(!Mem::IsValid(wsSky) || wsSunTex == "rbxasset://sky/sun.jpg"),
					"lightingSun=\"" + sunTex + "\", workspaceSun=\"" + wsSunTex + "\"");
			}

			if (Mem::IsValid(localPlayer) && entry("Text", "GuiObject").found) {
				const uintptr_t pGui = Roblox::FindFirstChild(localPlayer, "PlayerGui");
				const uintptr_t enabledUi = Mem::IsValid(pGui) ? Roblox::FindFirstChild(pGui, "Enabled") : 0;
				const uintptr_t textLabel = Mem::IsValid(enabledUi) ? Roblox::FindFirstChild(enabledUi, "TextLabel") : 0;
				if (Mem::IsValid(textLabel)) {
					std::string txt;
					Mem::ReadStringChecked(textLabel + off("Text", "GuiObject"), txt);
					check("GuiObject::Text", txt == "RbxDumper", "text=\"" + txt + "\"");
				}
			}
		}

		// 12. FFlags count sanity check.
		check("FFlags::Dump", Globals::fflagOffsets.offsets.size() > 1000,
			"count=" + std::to_string(Globals::fflagOffsets.offsets.size()));

		const std::string summary = "pass=" + std::to_string(passCount) + " fail=" + std::to_string(failCount) + " skip=" + std::to_string(skipCount);
		Logger::Log(failCount == 0 ? Logger::Level::Success : Logger::Level::Error, "[VERIFY] DONE | " + summary);
	}

	// Whole-set structural validation: alignment and overlap checks across all categories.
	Logger::Log(Logger::Level::Info, "[VERIFY] Running alignment and overlap checks across all offsets...");
	Globals::offsets.RunStructuralChecks(true);

	size_t foundCnt = 0, unresolvedCnt = 0, placeholderCnt = 0, derivedCnt = 0, flaggedCnt = 0;
	Globals::offsets.GetCounts(foundCnt, unresolvedCnt, placeholderCnt, derivedCnt, flaggedCnt);
	size_t highConf = 0, medConf = 0, lowConf = 0;
	Globals::offsets.GetConfidenceCounts(highConf, medConf, lowConf);

	const std::string countsLine =
		"found=" + std::to_string(foundCnt) +
		" unresolved=" + std::to_string(unresolvedCnt) +
		" placeholder=" + std::to_string(placeholderCnt) +
		" derived=" + std::to_string(derivedCnt) +
		" flagged=" + std::to_string(flaggedCnt);

	Logger::Log(flaggedCnt == 0 ? Logger::Level::Success : Logger::Level::Warning,
		"[VERIFY] OFFSETS | " + countsLine);
	Logger::Log(lowConf == 0 ? Logger::Level::Success : Logger::Level::Info,
		"[VERIFY] CONFIDENCE | high=" + std::to_string(highConf) +
		" medium=" + std::to_string(medConf) +
		" low=" + std::to_string(lowConf));
}
