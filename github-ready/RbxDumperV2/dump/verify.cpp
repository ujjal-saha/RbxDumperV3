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

	void pass(const string& id, const string& detail) {
		++passCount;
		Logger::Log(Logger::Level::Success, "[VERIFY] PASS " + id + " | " + detail);
	}

	void fail(const string& id, const string& detail) {
		++failCount;
		Logger::Log(Logger::Level::Error, "[VERIFY] FAIL " + id + " | " + detail);
	}

	void skip(const string& id, const string& why) {
		++skipCount;
		Logger::Log(Logger::Level::Warning, "[VERIFY] SKIP " + id + " | " + why);
	}

	void manual(const string& id, const string& detail) {
		Logger::Log(Logger::Level::Info, "[VERIFY] MANUAL " + id + " | " + detail);
	}

	void check(const string& id, bool ok, const string& detail) {
		if (ok) pass(id, detail);
		else fail(id, detail);
	}

	uintptr_t off(const char* name, const char* category) {
		return Globals::offsets.get(name, category).value;
	}

	string fnum(double v) {
		char buf[64];
		std::snprintf(buf, sizeof(buf), "%.3f", v);
		return buf;
	}

	string hex(uintptr_t v) {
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
		skip("DataModel", "DataModel pointer invalid, nothing else can be checked");
		Logger::Log(Logger::Level::Error, "[VERIFY] DONE | pass=0 fail=0 skip=1 (DataModel not resolved)");
		return;
	}

	// 1. Instance chain: children list, name container, name.
	{
		const auto children = Roblox::GetChildren(dm);
		vector<string> names;
		bool hasWorkspace = false;
		bool hasPlayers = false;
		for (uintptr_t child : children) {
			const string name = Roblox::GetName(child);
			if (name == "Workspace") hasWorkspace = true;
			if (name == "Players") hasPlayers = true;
			if (names.size() < 10) names.push_back(name);
		}

		string list;
		for (const auto& n : names) list += (list.empty() ? "" : ", ") + n;
		check("Instance::ChildrenStart/NameContainer/Name",
			hasWorkspace && hasPlayers && !children.empty(),
			"DataModel has " + to_string(children.size()) + " children, first: " + list);
	}

	// 2. Class descriptor chain reads back the class name "DataModel".
	{
		const uintptr_t classDesc = Mem::Read<uintptr_t>(dm + off("ClassDescriptor", "Instance"));
		const uintptr_t namePtr = Mem::IsValid(classDesc) ? Mem::Read<uintptr_t>(classDesc + off("ClassName", "Instance")) : 0;
		const string className = Mem::IsValid(namePtr) ? Mem::ReadString(namePtr) : "invalid_str";
		check("Instance::ClassDescriptor/ClassName", className == "DataModel", "class name read = \"" + className + "\"");
	}

	// 3. DataModel::Workspace points at the instance named Workspace whose Parent is the DataModel.
	const uintptr_t workspace = Mem::Read<uintptr_t>(dm + off("Workspace", "DataModel"));
	{
		const bool valid = Mem::IsValid(workspace);
		const string name = valid ? Roblox::GetName(workspace) : "invalid_str";
		const uintptr_t parent = valid ? Mem::Read<uintptr_t>(workspace + off("Parent", "Instance")) : 0;
		check("DataModel::Workspace + Instance::Parent",
			valid && name == "Workspace" && parent == dm,
			"name = \"" + name + "\", parent = " + hex(parent) + ", DataModel = " + hex(dm));
	}

	// 4. IDs read back through the offsets must equal config.json.
	{
		const uint64_t placeId = Mem::Read<uint64_t>(dm + off("PlaceId", "DataModel"));
		const uint64_t gameId = Mem::Read<uint64_t>(dm + off("GameId", "DataModel"));
		const uint64_t creatorId = Mem::Read<uint64_t>(dm + off("CreatorId", "DataModel"));
		check("DataModel::PlaceId", placeId == DumperConfig::placeId, "read " + to_string(placeId) + ", config " + to_string(DumperConfig::placeId));
		check("DataModel::GameId", gameId == DumperConfig::gameId, "read " + to_string(gameId) + ", config " + to_string(DumperConfig::gameId));
		check("DataModel::CreatorId", creatorId == DumperConfig::creatorId, "read " + to_string(creatorId) + ", config " + to_string(DumperConfig::creatorId));
	}

	// 5. Local player: values you can compare with your own account.
	uintptr_t localPlayer = 0;
	{
		const uintptr_t players = Roblox::FindFirstChild(dm, "Players");
		localPlayer = Mem::IsValid(players) ? Mem::Read<uintptr_t>(players + off("LocalPlayer", "Player")) : 0;

		if (!Mem::IsValid(localPlayer)) {
			skip("Player::LocalPlayer", "LocalPlayer pointer invalid");
		}
		else {
			const string name = Roblox::GetName(localPlayer);
			const uint64_t userId = Mem::Read<uint64_t>(localPlayer + off("UserId", "Player"));
			const string display = Mem::ReadString(localPlayer + off("DisplayName", "Player"));
			const string locale = Mem::ReadString(localPlayer + off("LocaleId", "Player"));

			check("Player::LocalPlayer + UserId", !name.empty() && name != "invalid_str" && userId > 0 && userId < 100000000000ULL,
				"name = \"" + name + "\", userId = " + to_string(userId));
			manual("Player identity", "compare with your account: username \"" + name + "\", display name \"" + display +
				"\", user id " + to_string(userId) + ", locale \"" + locale + "\"");
		}
	}

	// 6. Humanoid health values.
	uintptr_t character = 0;
	uintptr_t humanoid = 0;
	if (Mem::IsValid(localPlayer)) {
		character = Mem::Read<uintptr_t>(localPlayer + off("ModelInstance", "Player"));
		humanoid = Mem::IsValid(character) ? Roblox::FindFirstChild(character, "Humanoid") : 0;
	}

	if (!Mem::IsValid(humanoid)) {
		skip("Humanoid", "character or Humanoid not found");
	}
	else {
		const float health = Mem::Read<float>(humanoid + off("Health", "Humanoid"));
		const float maxHealth = Mem::Read<float>(humanoid + off("MaxHealth", "Humanoid"));
		const float walkSpeed = Mem::Read<float>(humanoid + off("Walkspeed", "Humanoid"));

		check("Humanoid::Health/MaxHealth",
			std::isfinite(health) && std::isfinite(maxHealth) && maxHealth > 0.f && health > 0.f && health <= maxHealth,
			"health = " + fnum(health) + ", max = " + fnum(maxHealth));
		check("Humanoid::Walkspeed", std::isfinite(walkSpeed) && walkSpeed > 0.f && walkSpeed < 1000.f, "walkspeed = " + fnum(walkSpeed));
		manual("Humanoid values", "compare with the game: health " + fnum(health) + " / " + fnum(maxHealth) + ", walkspeed " + fnum(walkSpeed));
	}

	// 7. Camera.
	if (Mem::IsValid(workspace)) {
		const uintptr_t camera = Mem::Read<uintptr_t>(workspace + off("CurrentCamera", "Workspace"));
		const bool cameraValid = Mem::IsValid(camera);

		check("Workspace::CurrentCamera",
			cameraValid && Roblox::GetName(camera) == "Camera",
			"name = \"" + (cameraValid ? Roblox::GetName(camera) : string("invalid_str")) + "\"");

		if (cameraValid) {
			const Matrix3x3 rotation = Mem::Read<Matrix3x3>(camera + off("Rotation", "Camera"));
			check("Camera::Rotation", isRotationMatrix(rotation), "rows are unit length and perpendicular");

			if (Mem::IsValid(humanoid)) {
				const uintptr_t subject = Mem::Read<uintptr_t>(camera + off("CameraSubject", "Camera"));
				check("Camera::CameraSubject", subject == humanoid, "subject = " + hex(subject) + ", Humanoid = " + hex(humanoid));
			}
			else {
				skip("Camera::CameraSubject", "no Humanoid to compare with");
			}

			const float fov = Mem::Read<float>(camera + off("FieldOfView", "Camera"));
			check("Camera::FieldOfView", std::isfinite(fov) && fov > 0.f && fov < 3.2f, "fov = " + fnum(fov));

			// Camera position must be near the character's HumanoidRootPart position,
			// which is read through a different offset chain (BasePart::Primitive + Primitive::Position).
			const uintptr_t cameraPosOffset = off("Position", "Camera");
			const uintptr_t root = Mem::IsValid(character) ? Roblox::FindFirstChild(character, "HumanoidRootPart") : 0;

			if (!cameraPosOffset) {
				skip("Camera::Position", "offset is unset (0)");
			}
			else if (!Mem::IsValid(root)) {
				skip("Camera::Position", "HumanoidRootPart not found");
			}
			else {
				const Vector3 camPos = Mem::Read<Vector3>(camera + cameraPosOffset);
				const uintptr_t primitive = Mem::Read<uintptr_t>(root + off("Primitive", "BasePart"));
				const Vector3 rootPos = Mem::IsValid(primitive) ? Mem::Read<Vector3>(primitive + off("Position", "Primitive")) : Vector3(NAN, NAN, NAN);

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

	const string summary = "pass=" + to_string(passCount) + " fail=" + to_string(failCount) + " skip=" + to_string(skipCount);
	Logger::Log(failCount == 0 ? Logger::Level::Success : Logger::Level::Error, "[VERIFY] DONE | " + summary);
}
