https://discord.gg/pjvdqwZVm
<div align="center">

# RbxDumperV3 — patched fork of RbxDumperV2, v3.5.0

**An offset and FFlag dumper for Roblox, updated and verified on build `version-dad5a61e875c45b3` (MSVC x64 Release)**

![Build](https://img.shields.io/badge/Roblox%20build-dad5a61e875c45b3-blue)
![Version](https://img.shields.io/badge/version-3.5.0-brightgreen)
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
| **This fork** | v3.5.0 by [Ujjal Saha](https://github.com/ujjal-saha/RbxDumperV3) (based on 2.2.5) |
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

### Follow-up cleanup & MSVC Release improvements (2026-12-26)

| Area | Change |
|---|---|
| Naming & headers | `catagory` → `category`, `elipson` → `epsilon`, `dissasemble.h` / `Dissasembler` → `disassemble.h` / `Disassembler`; removed `using namespace std;` from `globals.h`. |
| Console | `system("pause")` replaced by `Console::WaitForEnter()`, and `system("title ...")` replaced by `SetConsoleTitleA(...)`. |
| MSVC build fix | Wrapped `std::min` as `(std::min)` in `RbxDumperV3/classes/helper.cpp` to avoid `<Windows.h>` `min` macro collisions under MSVC `/permissive-`. |
| Confidence system | Added `OffsetConfidence` (`High`, `Medium`, `Low`) to `Offset` / `OffsetList`, exported in `Offsets.json`, headers, logs (`[conf:...]`), and `[VERIFY] CONFIDENCE`. Low-entropy scans with `>= 9` unconfirmed candidates are rejected instead of guessing index `0`. |
| Scanner accuracy | Fixed `RunService::HeartbeatTask` (`0xd8`) / `HeartbeatFPS` (`0xc8`) selection to prefer `Heartbeat` primary fields (`< 0x400`) and live frame rate over fixed `20 Hz` (`0.05s`); added reference tie-breaking to `Player::LocaleId` and `StatsItem::Value` (plus sibling `PerformanceStats` cross-checking); narrowed `GuiObject::Visible` across 5 UI instances (`0xcc5`). |
| Newly recovered scans | `RenderView::DeviceD3D11` (`0x10`, excludes `TextureD3D11` ref-counters), `Primitive::Flags` (`0x8..0x1000` + dynamic bitmask fallback), `BasePart::Shape` (`0x1c0`, unique `uint8_t` fallback), cross-script structural `ByteCode` calibration (`LocalScript=0x178`, `ModuleScript=0x120`, `Script=0x178`), `Humanoid::WalkTimer` walking-NPC priority, `GuiBase2D` `Vector2` scan, `ModuleScript::IsCoreScript` 16-script comparison, and widened checked `ComponentMap` scan. |
| Expanded live tests | Expanded `Dump::Verify()` from **14** to **37 live checks** covering `TaskScheduler`, `RenderJob`, `VisualEngine`, `RenderView`, `RunService`, `Workspace`/`World`, `Primitive`/`BasePart`, `JointInstance`, `Scripts::ByteCode`, `Lighting`/`Sky`, `GuiObject::Text`, and `FFlags`. |
| CI | `.github/workflows/build.yml` builds Windows x64 Release with MSVC, uploads the exe, and fails if `using namespace std;` returns to a header or `system("pause")` returns. |

### v3.5.0 updates (`version-dad5a61e875c45b3`, 2026-12-29)

| Area | Change |
|---|---|
| `Primitive::Flags` | Widened the dynamic bitmask fallback scan in `RbxDumperV3/dump/parts.cpp` from `0x400` to `0x1000` and isolated single-bit `Anchored`/`CanCollide` masks with reference tie-breaking. |
| `Scripts::ByteCode` | Added reference tie-breaking in `RbxDumperV3/dump/scripts.cpp` when cross-script structural calibration finds multiple matching triples (`LocalScript=0x178`, `ModuleScript=0x120`, `Script=0x178`). |
| `GuiObject` visibility | Widened `GuiObject::Visible` scan window to `0x80..0x2000` (`0x345`) with a bitflag byte fallback, and substituted `CoreGui.RobloxGui`/`TopBarApp` when `PlayerGui.Freecam` is absent for `GuiObject::ScreenGui_Enabled` (`0x40d`). |
| Expanded `[VERIFY]` suite | Expanded `Dump::Verify()` in `RbxDumperV3/dump/verify.cpp` from `37` to `67` live checks covering `Instance::ChildrenEnd`, `DataModel` metadata (`GameLoaded`, `JobId`, `PlaceVersion`, `ScriptContext`), `Player`/`PlayerMouse`, `Humanoid` (`JumpHeight`, `JumpPower`, `MaxSlopeAngle`, `HumanoidRootPart`, `RigType`), `World`/`Terrain`/`AirProperties`, `Primitive::Material`, `BasePart::Color3`, `MeshPart`, `Model`, `Lighting`/`Sky`, `GuiObject` (`ScreenGui_Enabled`, `Visible`, `Layout + Style`), `ProximityPrompt`/`ClickDetector`/`DragDetector`, `Scripts::Hash`, and `MeshContentProvider`. |
| Export metadata & version | Bumped `Globals::dumperVersion` to `3.5.0` and updated exported offset headers/JSON metadata in `RbxDumperV3/classes/offset.cpp` to `Ujjal Saha (ujjal-saha)` and `https://github.com/ujjal-saha/RbxDumperV3`. |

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
    "localeId": "auto"
}
```

`localeId` is optional and defaults to `"auto"`. The scan for `Player::LocaleId` works like this:

1. If you give a value (for example `"IN"` or `"en-us"`), strings in the Player object equal to it (case-insensitive) win.
2. Otherwise, or if nothing matched, it looks for a string shaped like a language tag (`en-us`, `pt-br`, `zh-hans`).
3. Exactly one candidate is accepted. Several are kept but flagged as ambiguous. None means not found.

The checker prints the value it read next to your account details (`[VERIFY] MANUAL Player identity`) so you can compare by eye.
This was not run live after the change, so check that line on your next run.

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

The checker prints `[VERIFY] DONE | pass=N fail=N skip=N`, followed by alignment/overlap diagnostics (`[ALIGN]` / `[OVERLAP]`),
`[VERIFY] OFFSETS | found=N unresolved=N placeholder=N derived=N flagged=N`, and
`[VERIFY] CONFIDENCE | high=N medium=N low=N`.

---

## ✅ Current status

> **Note:** The numbers below come from the latest MSVC x64 Release build run, `Logs/2026-12-29_17-06-55.log`, on `version-dad5a61e875c45b3`
> in the Dumper9000 test place. All **66** executed `[VERIFY]` checks passed (`pass=66 fail=0 skip=1`).

### Coverage (400 offsets)

| | Count | Share of 400 |
|---|---|---|
| Found | 353 | 88.25% |
| Derived | 26 | 6.50% |
| **Offsets with a value (found + derived)** | **379** | **94.75%** |
| Unresolved | 17 | 4.25% |
| Placeholders (hard-coded `0x0`) | 4 | 1.00% |
| Flagged | 4 | 1.00% |

- **Confidence breakdown (among 379 valued offsets)**: `high=318`, `medium=59`, `low=2`.
- **Live verification**: `[VERIFY] DONE | pass=66 fail=0 skip=1` (**100% of executed checks**; `1` skipped for `Primitive::Flags`). **15,547 FFlags** were dumped in **8.52s**.
- **Key improvements in v3.5.0 on `version-dad5a61e875c45b3` (vs. v3.0.0 `374 / 93.50%`, `22` unresolved)**:
  - Coverage increased from **374 (93.50%)** to **379 (94.75%)** (`unresolved` reduced from `22` to `17`).
  - Recovered & live-verified: `GuiObject::Visible` (`0x345`), `GuiObject::ScreenGui_Enabled` (`0x40d`), `LocalScript::ByteCode` (`0x178`), `ModuleScript::ByteCode` (`0x120`), `Script::ByteCode` (`0x178`).

### Unresolved (17, also listed in `version-dad5a61e875c45b3/Unresolved.txt`)

- **Scene and UI:** `VisualEngine::Dimensions`, `Camera::Viewport`, `Camera::ViewportSize`, `GuiObject::BorderColor3` (all candidates overlapped `BackgroundTransparency`), `GuiBase2D::AbsoluteSize`, `GuiBase2D::AbsolutePosition`, `Sky::SkyboxOrientation` (all candidates overlapped `SunAngularSize`).
- **Parts:** `Primitive::Flags` (missed on the 17:07 run; resolved at `0x35a` in `Logs/2026-12-29_16-52-49.log`).
- **Player and humanoid:** `Humanoid::HipHeight` (needs the test-place NPC script setting `Workspace.Humanoid.HipHeight = 1.998`), `Humanoid::WalkTimer` (no changing double found).
- **Scripts:** `ModuleScript::Hash`, `ModuleScript::IsCoreScript`.
- **Instance attributes:** `Instance::ComponentMap`, `AttributesMap::Length`, `AttributesMap::Attributes`, `Attribute::Key`, `Attribute::Value`, `Attribute::Size`.

### Placeholders & Derived

- **Placeholders** (hard-coded `0x0`, not scanned; upstream stopped dumping these and no derivation is known yet):
  `RenderView::LightingValid`, `RenderView::SkyValid`, `ScriptContext::RequireBypass`, `MouseService::SensitivityPointer`.
- **Derived / Assumed** (26, calculated from another offset or fixed constant):
  `Instance::This`, `Instance::ChildrenEnd`, `Instance::ClassName`, `DataModel::ToRenderView2`, `Camera::Position`, `Primitive::Validate` (also flagged),
  `PrimitiveFlags::*`, `MouseService::InputObject2`, `GuiBase2D::AbsoluteRotation`, `WindowInputState::CapsLock`, `Lighting::Source`,
  the `Enabled` copies (`DepthOfFieldEffect`, `SunRaysEffect`, `ColorCorrectionEffect`, `ColorGradingEffect`, `BlurEffect`),
  `AnimationTrack::TimePosition`, `ByteCode::Size`, `ByteCode::Pointer`, `LRUNode::Next`, `FileMeshData::AABBMax` / `VerticesEnd` / `FacesEnd`.

---

## ⚠️ Important notes

- **Offsets are build-specific.** `version-dad5a61e875c45b3/` offsets are valid for `version-dad5a61e875c45b3` (`version-52ce6b53b208434f/` for `version-52ce6b53b208434f`, and `version-c1f9d027352b4852/` for `version-c1f9d027352b4852`). Rerun the dumper after every Roblox update.
- **Read-only.** The dumper opens Roblox with `PROCESS_VM_READ | PROCESS_QUERY_INFORMATION` only and never writes to the game process.
- **Test place values.** Many scans match values from the Dumper9000 place. Running elsewhere will leave offsets unfound.
- **Build status.** Built cleanly with MSVC x64 Release (0 errors, 0 warnings) and verified live (`pass=66 fail=0 skip=1`).

---

## 📜 License

GNU General Public License v3.0. See [`LICENSE`](LICENSE).
Original work Copyright (C) 2026 theo. Modifications in this fork are released under the same license.
