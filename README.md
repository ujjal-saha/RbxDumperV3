<div align="center">

# RbxDumperV2 — patched fork, v3.0.0

**An offset and FFlag dumper for Roblox, fixed for build `version-c1f9d027352b4852`**

![Build](https://img.shields.io/badge/Roblox%20build-c1f9d027352b4852-blue)
![Version](https://img.shields.io/badge/version-3.0.0-brightgreen)
![Base](https://img.shields.io/badge/based%20on-2.2.5-informational)
![Language](https://img.shields.io/badge/C%2B%2B-20-00599C)
![Platform](https://img.shields.io/badge/Windows-x64-0078D6)
![License](https://img.shields.io/badge/license-GPLv3-green)

</div>

---

## 🌸 Credit where it's due

All the real work in this project was done by **theo**, the creator of RbxDumperV2.
This repository is a small patch set on top of his dumper, not a replacement for it.

| | |
|---|---|
| **Original author** | [theo](https://git.imtheo.lol/theo) |
| **Original repository** | [theo/RbxDumperV2](https://git.imtheo.lol/theo/RbxDumperV2) |
| **Base release** | [RbxDumper v2.2.5](https://git.imtheo.lol/theo/RbxDumperV2/releases/tag/2.2.5) |
| **This fork** | v3.0.0 (based on 2.2.5) |
| **Published offsets** | [offsets.imtheo.lol](https://offsets.imtheo.lol) |
| **License** | GNU GPL v3.0, Copyright (C) 2026 theo |

The 2.2.5 release notes list: added `MeshPart::MeshSize` and `HandleAdornment::CFrame`, renamed
`Weld::Part0/Part1` to `JointInstance::Part0/Part1`, and fixed the bytecode, material and colorshift
offsets. It also says you need to update `place.rbxl` for that version.

This fork is **not affiliated with, endorsed by, or supported by theo or Roblox**. Because the base is GPLv3,
this fork stays GPLv3 and keeps the original `LICENSE` file. The changes are listed below so they are easy to review.

---

## 📖 What this does

RbxDumperV2 attaches read-only to a running Roblox client and finds where things live in memory.
It writes the result as offset lists and FFlag lists.

- Opens the game with `PROCESS_VM_READ | PROCESS_QUERY_INFORMATION` only.
- Finds the main pointers (`TaskScheduler`, `VisualEngine`, `FakeDataModel`) by string xrefs and RTTI.
- Walks the object tree and scans for offsets by matching values it expects from a known test place.
- Writes everything into a folder named after the client version.

Output files in `version-<hash>/`:

| File | Content |
|---|---|
| `Offsets.txt`, `Offsets.hpp`, `Offsets.cs` | Offsets in text, C++ and C# form |
| `Offsets.json`, `OffsetsHex.json` | Offsets as decimal and hex JSON |
| `FFlags.*`, `FFlagsHex.json` | The dumped FFlags |
| `Types.json`, `Struct.hpp` | Type info and generated structs |
| `Logs/<date>.log` | Full log of the run |

---

## 🧭 How we got here

The dumper was built for an earlier client. On `version-c1f9d027352b4852` it broke.

1. **Symptom.** `FakeDataModel::Pointer` came back as `0x0`. Because the DataModel was never found, almost
   everything after it failed with `Invalid target instance` (Name, Children, Workspace, Players, Humanoid, Terrain, and more).
2. **Cause.** `rtti::scan` only searched the fixed window `0x8000000` to `0x9000000` from the module base.
   On this build the pointer lives past that (`FakeDataModel::Pointer = 0x940d350`, and `TaskScheduler::Pointer`
   was already at `0x939d9e8`).
3. **Fix.** The scan now reads the PE section table and walks the real non-executable sections.
4. **Result.** The DataModel resolved, `FakeDataModel::RealDataModel = 0x1f8` was found, and the dump grew to
   **394 offsets and 15540 FFlags**.
5. **Follow-ups.** Two more things were fixed or explained along the way: `Player::LocaleId` needs `config.json`
   to match your account, and `Camera::Position` depended on an avatar-specific test value.
6. **Proof.** A checker was added that reads the game back through the dumped offsets. On the last run it reported
   `pass=14 fail=0 skip=0`.

---

## 🛠️ What we changed

| File | Change |
|---|---|
| `RbxDumperV2/lib/rtti.cpp` | `rtti::scan` walks the module's non-executable PE sections one page at a time instead of the fixed window. An unreadable page is skipped, never treated as zeros. Falls back to the old window only if the PE headers can't be read. |
| `RbxDumperV2/dump/camera.cpp` | `Camera::Position` is taken from `Rotation + 0x24` (a CFrame is rotation then position) and checked for sanity. The old fixed-value scan stays as a fallback. |
| `RbxDumperV2/dump/verify.cpp` | **New.** The checker described below. |
| `RbxDumperV2/dump/dump.h`, `main.cpp`, `RbxDumperV2/CMakeLists.txt` | Declare and call `Dump::Verify()` after the dump, and add `verify.cpp` to the build. |
| `RbxDumperV2/classes/helper.h`, `helper.cpp` | `LogSizeCandidates` and `LogVec3Candidates`, logging-only diagnostics (`[DIAG]` lines). They never write offsets. |
| `RbxDumperV2/dump/pointerDump.cpp` | One call to `LogSizeCandidates` for `VisualEngine`. |
| `RbxDumperV2/globals.h` | `dumperVersion` raised from `2.2.5` to `3.0.0`. The console window title and the header of the output files (`.hpp`, `.cs`, `.json`) show the new version. |
| `config.json` | `localeId` changed from `GB` to `IN` for this account. Set it to your own. |

---

## 🚀 How to use

### 1. Build

```cmd
cmake -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release --config Release
```

Requirements: Windows x64, MSVC, CMake 3.16 or newer, C++20. Zydis `v4.1.1` is fetched by CMake.

### 2. Configure

`config.json` sits next to the executable:

```json
{
    "placeId": 113264082193197,
    "gameId": 8220026920,
    "creatorId": 8979812863,
    "localeId": "IN"
}
```

`localeId` must match the locale of **your** Roblox account, or `Player::LocaleId` will not be found.

### 3. Run

1. Open Roblox and join the test place [Dumper9000](https://www.roblox.com/games/113264082193197/Dumper9000).
2. Wait until it has fully loaded. **Do not move the camera.** Several scans compare against the default camera.
3. Run `run_dumper.bat` (or `RbxDumperV3.exe`).
4. Results appear in `version-<hash>/`. The log is in `Logs/`.

### 4. Read the checker

Open the newest file in `Logs/` and search for `[VERIFY]`.

| Tag | Meaning |
|---|---|
| `PASS` | The offset read back real game state and matched. |
| `FAIL` | That offset or chain is wrong. Do not trust it. |
| `SKIP` | A prerequisite was missing, so it was not checked. |
| `MANUAL` | A value printed for you to compare by eye (username, user ID, locale, health, walkspeed). |

The last line is a summary: `[VERIFY] DONE | pass=N fail=N skip=N`.

The checker covers a chosen set of offsets, not all of them. It checks:

- The Instance chain (children, names, class name).
- `DataModel::Workspace` with `Instance::Parent`.
- `PlaceId`, `GameId` and `CreatorId` against `config.json`.
- `LocalPlayer` and `UserId`, plus `Humanoid::Health/MaxHealth/Walkspeed`.
- Camera: `CurrentCamera`, `Rotation`, `CameraSubject`, `FieldOfView`.
- `Camera::Position` against the character's `HumanoidRootPart` position, read through a different offset chain.

---

## ✅ Current status

Last run on `version-c1f9d027352b4852`: **394 offsets, 15540 FFlags, `[VERIFY] pass=14 fail=0 skip=0`.**

Still **not found** on this build (they show as `0x0` and must not be used):

- `VisualEngine::Dimensions`, `Camera::Viewport`, `Camera::ViewportSize`, `GuiBase2D::AbsoluteSize` / `AbsolutePosition`
- `RunService::HeartbeatTask`, `World::Primitives`, `AirProperties` (and `AirProperties::GlobalWind`)
- `Humanoid::HipHeight`, `Humanoid::WalkTimer`, `Primitive::Flags`
- `GuiObject::ScreenGui_Enabled`, `ModuleScript::Hash`, the Instance attribute offsets
- `ScriptContext::RequireBypass`, `ModuleScript::IsCoreScript`, `ByteCode` offsets

Two offsets appear and disappear between runs (`BasePart::Shape`, `StatsItem::Value`, and at times `GuiObject::Visible`),
so some scans depend on in-game state.
A zero in the output can mean "found at 0" or "not found". For example, `Instance::Name = 0x0` is believed to be a
real value, because `NameContainer = 0x68`. Check the log warnings.

The window-size offsets were checked at both `1920x991` and fullscreen `1920x1080`, and the diagnostic found no
size-like pair in the first `0x1000` bytes of `VisualEngine` or `Camera`. They live somewhere else and need a
ReClass.NET or IDA look.

---

## ⚠️ Important notes

- **Offsets are build-specific.** They are only valid for `version-c1f9d027352b4852`. Rerun the dumper after
  every Roblox update.
- **Read-only.** The dumper cannot write to the game process.
- **Test place values.** Many scans match values from the Dumper9000 place. Running elsewhere will leave offsets unfound.
- **Built and run by the user.** The patched code was not compiled in the environment where it was written. The results above
  come from runs on the author's machine.

---

## 📜 License

GNU General Public License v3.0. See [`LICENSE`](LICENSE).
Original work Copyright (C) 2026 theo. Modifications in this fork are released under the same license.
