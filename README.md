<div align="center">

# RbxDumperV3 — patched fork of RbxDumperV2, v3.0.0

**An offset and FFlag dumper for Roblox, patched for build `version-c1f9d027352b4852`**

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

RbxDumperV3 attaches read-only to a running Roblox client and finds where things live in memory.
It writes the result as offset lists and FFlag lists.

- Opens the game with `PROCESS_VM_READ | PROCESS_QUERY_INFORMATION` only.
- Finds the main pointers (`TaskScheduler`, `VisualEngine`, `FakeDataModel`) by string xrefs and RTTI.
- Walks the object tree and scans for offsets by matching values it expects from a known test place.
- Writes everything into a folder named after the client version.

Output files in `version-<hash>/`:

| File | Content |
|---|---|
| `Offsets.txt`, `Offsets.hpp`, `Offsets.cs` | Resolved, derived, and placeholder offsets in text, C++ and C# form (failed scans omitted) |
| `Offsets.json`, `OffsetsHex.json` | Offsets as decimal and hex JSON (`null` for unresolved) |
| `Unresolved.txt` | List of all unresolved offsets (`NotFound`) |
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
4. **Result (pre-patch run).** The DataModel resolved, `FakeDataModel::RealDataModel = 0x1f8` was found, and the
   checker reported `pass=14 fail=0 skip=0`.
5. **Follow-ups in this patch.** Made `NotFound` / `Placeholder` / `Derived` / `Flagged` explicit, fixed scan alignment,
   checked reads, epsilon handling, overlap exclusions, self-calibrating environment scans, RTTI robustness, and structural verification.

---

## 🛠️ What we changed

| File | Change |
|---|---|
| `CMakeLists.txt`, `run_dumper.bat` | Pointed `add_subdirectory` and runner paths to `RbxDumperV3` and `build/`. |
| `RbxDumperV3/lib/mem.hpp` | Added `ReadChecked` and `ReadStringChecked` so failed or partial reads are never treated as zeros inside scans. |
| `RbxDumperV3/lib/rtti.hpp`, `RbxDumperV3/lib/rtti.cpp` | Exposed `rtti::getDataRanges()`, checked partial reads of COL and `TypeDescriptor`, cached non-module page misses, and handled `.?AU` struct demangling. |
| `RbxDumperV3/classes/vectors.h` | Added epsilon-aware `Equals(..., eps)` with `std::isfinite` checks across vector/color/matrix types. |
| `RbxDumperV3/classes/offset.h`, `RbxDumperV3/classes/offset.cpp` | Added `found`, `OffsetStatus` (`Found`/`NotFound`/`Placeholder`/`Derived`), `flagged`, `Unresolved.txt` export, `null`/omission of unresolved offsets, versioned headers (`RbxDumperV3` + `Globals::dumperVersion`), and `RunStructuralChecks`. |
| `RbxDumperV3/classes/helper.h`, `RbxDumperV3/classes/helper.cpp` | Defaulted `step` to `alignof(T)`, enforced alignment, honored epsilon for `Color3` and structs, excluded same-class overlaps, logged/rejected low-entropy ambiguity, named invalid target index/variable, and extended `LogSizeCandidates` (`0x4000`, 1-level pointer indirect, swapped/half/reciprocal/rect forms, `[DIAG]` only). |
| `RbxDumperV3/classes/roblox.h`, `RbxDumperV3/classes/roblox.cpp` | Added `Roblox::GetLocalPlayer()` using the located `LocalPlayer` offset and checked reads in `GetChildren`/`GetName`. |
| `RbxDumperV3/dump/pointerDump.cpp`, `general.cpp`, `lighting.cpp`, `interactables.cpp`, `parts.cpp`, `animation.cpp`, `mouse.cpp`, `meshContentProvider.cpp` | Marked placeholders and derived offsets, replaced `0x1` step overrides with aligned steps, flagged `Primitive::Validate`, and used `GetLocalPlayer()` / `ReadChecked`. |
| `RbxDumperV3/dump/dataModel.cpp` | Scanned `ServerIP` before `GameLoaded` to reject `0x5e8` overlap, read `TaskScheduler::MaxFPS` first, and self-calibrated `RunService::HeartbeatTask` / `HeartbeatFPS` across `1..1000` fps. |
| `RbxDumperV3/dump/pointerDump.cpp`, `RbxDumperV3/dump/scripts.cpp` | Added scans for `PlayerConfigurer::Pointer`, `RenderView::VisualEngine`, `RenderView::DeviceD3D11` and `ModuleScript::IsCoreScript` (see Current status). |
| `RbxDumperV3/lib/rtti.cpp` | If the RTTI type descriptor read crosses into an unreadable page, only the class name bytes are read instead of failing. |
| `RbxDumperV3/dump/workspace.cpp` | Widened `AirProperties` and `Primitives` to full `World` (`0x0..0x1000`) + `Workspace` fallback; tolerated null slots, stride `0x8`/`0x10`, lifted 8192 cap, and tolerance matching for `Primitives`. |
| `RbxDumperV3/dump/fflags.cpp` | Replaced fixed `0x7000000..0x9000000` scan with `rtti::getDataRanges()`. |
| `RbxDumperV3/dump/players.cpp` | Handled multi-player servers for `LocalPlayer`, moved `HipHeight` to NPC `Workspace.Humanoid`, self-calibrated `StatsItem::Value` (two reads ~500ms apart, `1..2000` ms) and `Humanoid::WalkTimer` (changing double). |
| `RbxDumperV3/dump/ui.cpp` | Used `Roblox::GetLocalPlayer()`, logged missing `Freecam`/`Enabled`/`NotEnabled`, scanned `BackgroundTransparency` before `BorderColor3`, and fixed `scaleFromBaseResolution` (`abs = scale*W + offsetPx`, 58px y-inset). |
| `RbxDumperV3/dump/scripts.cpp` | Added MD5 regex scan (`^[0-9a-f]{32}$`) for `ModuleScript::Hash` and diagnostic-only structural fallback for `ByteCode`. |
| `RbxDumperV3/dump/verify.cpp`, `RbxDumperV3/main.cpp` | Kept all 14 live checks, added whole-set alignment/overlap checks, printed `found / unresolved / placeholder / derived / flagged` counts, and wrote `Unresolved.txt`. |

---

## 🚀 How to use

### 1. Build

```cmd
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Requirements: Windows x64, MSVC, CMake 3.16 or newer, C++20. Zydis `v4.1.1` is fetched by CMake.

### 2. Configure

`config.json` sits next to the executable:

```json
{
    "placeId": 113264082193197,
    "gameId": 8220026920,
    "creatorId": 8979812863,
    "localeId": "GB"
}
```

`localeId` ships as `GB`. Change it to the locale of **your** Roblox account (for example `IN`), or `Player::LocaleId` will not be found.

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

The checker prints `[VERIFY] DONE | pass=N fail=N skip=N`, followed by alignment/overlap diagnostics (`[ALIGN]` / `[OVERLAP]`)
and `[VERIFY] OFFSETS | found=N unresolved=N placeholder=N derived=N flagged=N`.

---

## ✅ Current status

> **Note:** Scans that match a bool, byte or near-zero value and have several candidates keep the first match and are flagged as ambiguous. Set `kRejectAmbiguousLowEntropy` to `true` in `classes/helper.h` to report them as not found instead; on the 2026-12-20 run that dropped 35 offsets that an earlier run had found.
>
> **Note:** The numbers below come from a run on 2026-12-20 on `version-c1f9d027352b4852`, in the Dumper9000 place with the camera untouched.
> The code builds with MSVC and runs, but only the 14 `[VERIFY]` checks were confirmed against the live game.
> Everything else was found by scanning and is not independently verified.

### Coverage

| | Count | Share of 400 |
|---|---|---|
| Offsets with a value (found 345 + derived 26) | 371 | 92.8% |
| Unfound | 25 | 6.3% |
| Placeholders (hard-coded `0x0`) | 4 | 1.0% |
| **Offsets with a value and not flagged ambiguous** | **312** | **78.0%** |

- 59 of the 371 are flagged as ambiguous: several places matched and the first was kept, so they may be wrong.
- `[VERIFY] DONE | pass=14 fail=0 skip=0`.
- 15540 FFlags were dumped. There is no known total, so no percentage is given.
- Counts change between runs, because some scans depend on in-game state (for example `BasePart::Shape`,
  `Primitive::Flags` and `GuiObject::BorderColor3` come and go).

- **Placeholders** (hard-coded `0x0`, not scanned; upstream stopped dumping these and no derivation is known yet):
  `RenderView::LightingValid`, `RenderView::SkyValid`, `ScriptContext::RequireBypass`, `MouseService::SensitivityPointer`.
- **Newly scanned** (each is accepted only when exactly one candidate qualifies). Result of the 2026-12-20 run on
  `version-c1f9d027352b4852`: `PlayerConfigurer::Pointer = 0x92d0bd8`, `RenderView::VisualEngine = 0x20` and
  `RenderView::DeviceD3D11 = 0x10` were found (the class behind the last one reads back as `RBX::Graphics::DeviceD3D11`).
  `ModuleScript::IsCoreScript` was not found: it compared a normal ModuleScript with 3 core ModuleScripts, got 14 raw byte candidates, and 0 survived the filters.
  The first three are found, not independently verified.
- **Derived / Assumed** (calculated from another offset or fixed constant):
  `GuiBase2D::AbsoluteRotation`, `WindowInputState::CapsLock`, `AnimationTrack::TimePosition`,
  `MouseService::InputObject2`, `ByteCode::Size`, `ByteCode::Pointer`, `Primitive::Validate` (also flagged),
  `Camera::Position` (when derived from `Rotation + 0x24`), `Lighting::Source`, `Lighting` `Enabled` copies
  (`DepthOfFieldEffect`, `SunRaysEffect`, `ColorCorrectionEffect`, `ColorGradingEffect`, `BlurEffect`),
  `Instance::This`, `Instance::ChildrenEnd`, `Instance::ClassName`, `DataModel::ToRenderView2`,
  `PrimitiveFlags::*`, `LRUNode::Next`, `FileMeshData::AABBMax` / `VerticesEnd` / `FacesEnd`, `FFlagList::ToFlag`.

- **Unresolved** (failed in the pre-patch `2026-12-19` run; exported as `null` in JSON and listed in `Unresolved.txt`):
  `VisualEngine::Dimensions`, `Camera::Viewport`, `Camera::ViewportSize`, `GuiBase2D::AbsoluteSize`,
  `RunService::HeartbeatTask`, `RunService::HeartbeatFPS`, `World::AirProperties`, `AirProperties::AirDensity`,
  `AirProperties::GlobalWind`, `World::Primitives`, `Humanoid::HipHeight`, `Humanoid::WalkTimer`,
  `StatsItem::Value`, `Primitive::Flags`, `BasePart::Shape`, `GuiObject::ScreenGui_Enabled`,
  `ModuleScript::Hash`, `LocalScript::ByteCode`, `ModuleScript::ByteCode`, `Script::ByteCode`,
  and the Instance attribute offsets (`ComponentMap`, `AttributesMap::*`, `Attribute::*`).

- **Suspect / Flagged** (wrong, misaligned, or colliding in the pre-patch `2026-12-19` run; rejected or flagged by the updated scans and `Verify.cpp`):
  - `DataModel::GameLoaded = 0x5e8` (was `DataModel::ServerIP + 0x18`, the `std::string` capacity slot `31`; now excluded via overlap check)
  - `GuiObject::BorderColor3 = 0x2e4` (collided with `GuiObject::BackgroundTransparency = 0x2e4`; now excluded via scan order + overlap check)
  - `Humanoid::TargetPoint = 0x3` (misaligned `Vector3`; rejected by `alignof` step/alignment check)
  - `Sky::MoonAngularSize = 0x46` (misaligned `float`; rejected by `alignof` step/alignment check)
  - `ColorCorrectionEffect::Contrast = 0x7f` (misaligned `float`; rejected by `alignof` step/alignment check)
  - `Primitive::Validate = 0x6` (misaligned `unsigned __int64` and mislabeled; flagged)
  - `Humanoid::Sit` and `Humanoid::RequiresNeck` (both `0x1d6` due to identical bool scan patterns; collision flagged)
  - `Humanoid::HipHeight` (now targets NPC `Workspace.Humanoid` instead of the local player's avatar; test place needs a script setting `Workspace.Humanoid.HipHeight = 1.998`)

---

## ⚠️ Important notes

- **Offsets are build-specific.** They are only valid for `version-c1f9d027352b4852`. Rerun the dumper after
  every Roblox update.
- **Read-only.** The dumper cannot write to the game process.
- **Test place values.** Many scans match values from the Dumper9000 place. Running elsewhere will leave offsets unfound.
- **Not built or run here.** Rebuild locally on Windows x64 with MSVC and run against the test place to inspect the new `Logs/` and `Unresolved.txt`.

---

## 📜 License

GNU General Public License v3.0. See [`LICENSE`](LICENSE).
Original work Copyright (C) 2026 theo. Modifications in this fork are released under the same license.
