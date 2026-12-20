#pragma once
/* =============================================================
/*                       theo's offsets                         
/*                  https://offsets.imtheo.lol                  
/* -------------------------------------------------------------
/*  Dumped With     : RbxDumperV3 (fork of RbxDumperV2)         
/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   
/*  Roblox Version  : version-c1f9d027352b4852
/*  Dumper Version  : 3.0.0
/*  Dumped At       : 10:31 20/12/2026 (GMT)
/*  Total Offsets   : 371
/* -------------------------------------------------------------
/*  Join the discord!                                           
/*  https://offsets.imtheo.lol/discord                          
/* =============================================================
*/

#include <cstdint>
#include <string>
namespace Structs {
    inline std::string ClientVersion = "version-c1f9d027352b4852";

    struct AirProperties {
        char pad_0[0x18];
        float AirDensity; // 0x18
        char pad_1[0x20];
        Vector3 GlobalWind; // 0x3c
    }; // sizeof = 72

    struct AnimationTrack {
        char pad_0[0xa0];
        uintptr_t Animation; // 0xa0
        char pad_1[0x14];
        float Speed; // 0xbc
        float TimePosition; // 0xc0 [derived]
        char pad_2[0x9];
        bool Looped; // 0xcd [FLAGGED: ambiguous (4 candidates)]
        char pad_3[0x2a];
        uintptr_t Animator; // 0xf8
        char pad_4[0x968];
        bool IsPlaying; // 0xa68 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 2665

    struct Animator {
        char pad_0[0x940];
        uintptr_t ActiveAnimations; // 0x940
    }; // sizeof = 2376

    struct Atmosphere {
        char pad_0[0xa0];
        Color3 Color; // 0xa0
        Color3 Decay; // 0xac
        float Density; // 0xb8
        float Glare; // 0xbc
        float Haze; // 0xc0
        float Offset; // 0xc4
    }; // sizeof = 200

    struct Attachment {
        char pad_0[0xac];
        Vector3 Position; // 0xac
    }; // sizeof = 184

    struct BasePart {
        char pad_0[0xf4];
        float Reflectance; // 0xf4
        char pad_1[0x20];
        float Transparency; // 0x118
        uint8_t Color3; // 0x11c [FLAGGED: ambiguous (2 candidates)]
        char pad_2[0x3];
        bool CastShadow; // 0x120 [FLAGGED: ambiguous (3 candidates)]
        bool Locked; // 0x121 [FLAGGED: ambiguous (9 candidates)]
        bool Massless; // 0x122
        char pad_3[0x55];
        uintptr_t Primitive; // 0x178
    }; // sizeof = 384

    struct Beam {
        char pad_0[0x128];
        std::string Texture; // 0x128
        uintptr_t Attachment0; // 0x148
        char pad_1[0x8];
        uintptr_t Attachment1; // 0x158
        char pad_2[0x8];
        float Brightness; // 0x168
        float CurveSize0; // 0x16c
        float CurveSize1; // 0x170
        float LightEmission; // 0x174
        float LightInfluence; // 0x178
        char pad_3[0x8];
        float TextureLength; // 0x184
        char pad_4[0x4];
        float TextureSpeed; // 0x18c
        float Width0; // 0x190
        float Width1; // 0x194
        float ZOffset; // 0x198
    }; // sizeof = 412

    struct BloomEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [FLAGGED: ambiguous (23 candidates)]
        char pad_1[0x7];
        float Intensity; // 0xa0 [FLAGGED: ambiguous (2 candidates)]
        float Size; // 0xa4 [FLAGGED: ambiguous (2 candidates)]
        float Threshold; // 0xa8 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 172

    struct BlurEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [derived]
        char pad_1[0x7];
        float Size; // 0xa0
    }; // sizeof = 164

    struct ByteCode {
        char pad_0[0x18];
        uintptr_t Pointer; // 0x18 [derived]
        char pad_1[0x8];
        uintptr_t Size; // 0x28 [derived]
    }; // sizeof = 48

    struct CachedItem {
        char pad_0[0x40];
        uintptr_t FileMeshData; // 0x40
    }; // sizeof = 72

    struct Camera {
        char pad_0[0xb0];
        uintptr_t CameraSubject; // 0xb0
        char pad_1[0x8];
        Matrix3x3 Rotation; // 0xc0
        Vector3 Position; // 0xe4 [derived]
        char pad_2[0x30];
        int CameraType; // 0x120 [FLAGGED: ambiguous (21 candidates)]
        char pad_3[0x4];
        float FieldOfView; // 0x128
        char pad_4[0x1a8];
        float ImagePlaneDepth; // 0x2d4
    }; // sizeof = 728

    struct CharacterMesh {
        char pad_0[0xb0];
        std::string BaseTextureId; // 0xb0
        char pad_1[0x10];
        std::string MeshId; // 0xe0
        char pad_2[0x10];
        std::string OverlayTextureId; // 0x110
        int BodyPart; // 0x130
    }; // sizeof = 308

    struct ClickDetector {
        char pad_0[0xb0];
        std::string MouseIcon; // 0xb0
        float MaxActivationDistance; // 0xd0
    }; // sizeof = 212

    struct Clothing {
        char pad_0[0xe8];
        std::string Template; // 0xe8
        Color3 Color3; // 0x108
    }; // sizeof = 276

    struct ColorCorrectionEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [derived]
        char pad_1[0x37];
        Color3 TintColor; // 0xd0
        float Brightness; // 0xdc
        char pad_2[0x4];
        float Contrast; // 0xe4
    }; // sizeof = 232

    struct ColorGradingEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [derived]
        char pad_1[0x7];
        int TonemapperPreset; // 0xa0
    }; // sizeof = 164

    struct DataModel {
        char pad_0[0x8];
        uintptr_t ToRenderView2; // 0x8 [derived]
        char pad_1[0x18];
        uintptr_t ToRenderView3; // 0x28
        char pad_2[0xd8];
        std::string JobId; // 0x108
        char pad_3[0x40];
        uintptr_t Workspace; // 0x168 [FLAGGED: ambiguous (2 candidates)]
        char pad_4[0x28];
        uintptr_t CreatorId; // 0x198
        uintptr_t GameId; // 0x1a0
        uintptr_t PlaceId; // 0x1a8
        char pad_5[0x14];
        int PlaceVersion; // 0x1c4
        char pad_6[0x18];
        uintptr_t ToRenderView1; // 0x1e0
        char pad_7[0x268];
        uintptr_t ScriptContext; // 0x450
        char pad_8[0x8];
        int PrimitiveCount; // 0x460
        char pad_9[0x16c];
        std::string ServerIP; // 0x5d0
        char pad_10[0x18];
        uintptr_t GameLoaded; // 0x608 [FLAGGED: ambiguous (3 candidates)]
    }; // sizeof = 1552

    struct DepthOfFieldEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [derived]
        char pad_1[0x7];
        float FarIntensity; // 0xa0
        float FocusDistance; // 0xa4
        float InFocusRadius; // 0xa8
        float NearIntensity; // 0xac
    }; // sizeof = 176

    struct DragDetector {
        char pad_0[0xb0];
        std::string CursorIcon; // 0xb0
        float MaxActivationDistance; // 0xd0
        char pad_1[0xb4];
        std::string ActivatedCursorIcon; // 0x188
        char pad_2[0x10];
        uintptr_t ReferenceInstance; // 0x1b8
        char pad_3[0x74];
        Vector3 MaxDragTranslation; // 0x234
        Vector3 MinDragTranslation; // 0x240
        char pad_4[0x24];
        float MaxDragAngle; // 0x270
        float MaxForce; // 0x274
        float MaxTorque; // 0x278
        float MinDragAngle; // 0x27c
        char pad_5[0x8];
        float Responsiveness; // 0x288
    }; // sizeof = 652

    struct FakeDataModel {
        char pad_0[0x1f8];
        uintptr_t RealDataModel; // 0x1f8
        char pad_1[0x940d150];
        uintptr_t Pointer; // 0x940d350
    }; // sizeof = 155243352

    struct FileMeshData {
        uintptr_t Vertices; // 0x0
        uintptr_t VerticesEnd; // 0x8 [derived]
        char pad_0[0x20];
        uintptr_t Faces; // 0x30
        uintptr_t FacesEnd; // 0x38 [derived]
        char pad_1[0x140];
        Vector3 AABBMin; // 0x180
        Vector3 AABBMax; // 0x18c [derived]
    }; // sizeof = 408

    struct GuiBase2D {
        char pad_0[0xd0];
        float AbsoluteRotation; // 0xd0 [derived]
    }; // sizeof = 212

    struct GuiObject {
        char pad_0[0xd0];
        float Rotation; // 0xd0 [FLAGGED: ambiguous (3 candidates)]
        char pad_1[0x1d4];
        UDim2 Position; // 0x2a8
        char pad_2[0x10];
        UDim2 Size; // 0x2c8
        Color3 BackgroundColor3; // 0x2d8
        float BackgroundTransparency; // 0x2e4 [FLAGGED: ambiguous (4 candidates)]
        char pad_3[0x2c];
        int LayoutOrder; // 0x314
        char pad_4[0x24];
        int ZIndex; // 0x33c
        char pad_5[0x330];
        std::string Image; // 0x670 [FLAGGED: ambiguous (3 candidates)]
        char pad_6[0x140];
        std::string RichText; // 0x7d0 [FLAGGED: ambiguous (3 candidates)]
        char pad_7[0x248];
        std::string Text; // 0xa38
        char pad_8[0x90];
        Color3 TextColor3; // 0xae8
    }; // sizeof = 2804

    struct HandleAdornment {
        char pad_0[0x100];
        CFrame CFrame; // 0x100
    }; // sizeof = 304

    struct Humanoid {
        char pad_0[0x14];
        Vector3 TargetPoint; // 0x14 [FLAGGED: ambiguous (609 candidates)]
        int HumanoidStateID; // 0x20 [FLAGGED: ambiguous (4 candidates)]
        char pad_1[0x7c];
        std::string DisplayName; // 0xa0
        char pad_2[0x30];
        uintptr_t SeatPart; // 0xf0
        char pad_3[0x8];
        uintptr_t MoveToPart; // 0x100
        char pad_4[0x8];
        Vector3 CameraOffset; // 0x110 [FLAGGED: scan pattern collision with Humanoid::TargetPoint]
        char pad_5[0x18];
        Vector3 MoveDirection; // 0x134 [FLAGGED: scan pattern collision with Humanoid::TargetPoint]
        char pad_6[0x18];
        Vector3 MoveToPoint; // 0x158 [FLAGGED: scan pattern collision with Humanoid::TargetPoint]
        char pad_7[0x10];
        int DisplayDistanceType; // 0x174
        int FloorMaterial; // 0x178
        float HealthDisplayDistance; // 0x17c
        int HealthDisplayType; // 0x180
        float Health; // 0x184
        char pad_8[0x10];
        float JumpHeight; // 0x198
        float JumpPower; // 0x19c
        float MaxHealth; // 0x1a0
        float MaxSlopeAngle; // 0x1a4
        float NameDisplayDistance; // 0x1a8
        int NameOcclusion; // 0x1ac
        char pad_9[0x8];
        int RigType; // 0x1b8
        char pad_10[0xc];
        float Walkspeed; // 0x1c8 [FLAGGED: ambiguous (2 candidates)]
        bool AutoJumpEnabled; // 0x1cc [FLAGGED: ambiguous (3 candidates)]
        bool AutoRotate; // 0x1cd [FLAGGED: ambiguous (4 candidates)]
        bool AutomaticScalingEnabled; // 0x1ce [FLAGGED: ambiguous (10 candidates)]
        char pad_11[0x1];
        bool BreakJointsOnDeath; // 0x1d0
        bool EvaluateStateMachine; // 0x1d1 [FLAGGED: ambiguous (4 candidates)]
        char pad_12[0x2];
        bool Jump; // 0x1d4
        bool PlatformStand; // 0x1d5 [FLAGGED: ambiguous (2 candidates)]
        bool Sit; // 0x1d6 [FLAGGED: ambiguous (2 candidates); scan pattern collision with Humanoid::RequiresNeck]
        bool RequiresNeck; // 0x1d7
        char pad_13[0x1];
        bool UseJumpPower; // 0x1d9
        char pad_14[0x1c2];
        float WalkspeedCheck; // 0x39c
        char pad_15[0xc0];
        uintptr_t HumanoidRootPart; // 0x460 [FLAGGED: ambiguous (2 candidates)]
        char pad_16[0x440];
        int HumanoidState; // 0x8a8
        char pad_17[0x192];
        bool IsWalking; // 0xa3e
    }; // sizeof = 2623

    struct Instance {
        uintptr_t Name; // 0x0
        uintptr_t This; // 0x8 [derived] [FLAGGED: overlaps Instance::ChildrenEnd; overlaps Instance::ClassName]
        // skipped ChildrenEnd (0x8)
        // skipped ClassName (0x8)
        char pad_0[0x8];
        uintptr_t ClassDescriptor; // 0x18 [FLAGGED: overlaps Instance::ClassName]
        char pad_1[0x40];
        uintptr_t Parent; // 0x60
        uintptr_t NameContainer; // 0x68
        uintptr_t ChildrenStart; // 0x70
        char pad_2[0x140];
        uintptr_t ClassBase; // 0x1b8
    }; // sizeof = 448

    struct JointInstance {
        char pad_0[0x100];
        uintptr_t Part0; // 0x100
        char pad_1[0x8];
        uintptr_t Part1; // 0x110
    }; // sizeof = 280

    struct LRUHolder {
        char pad_0[0x20];
        uintptr_t MemEnforcedLRUCache; // 0x20
    }; // sizeof = 40

    struct LRUNode {
        uintptr_t Next; // 0x0 [derived]
        char pad_0[0x8];
        std::string AssetID; // 0x10
        char pad_1[0x10];
        uintptr_t CachedItem; // 0x40
    }; // sizeof = 72

    struct Lighting {
        char pad_0[0xb0];
        float ClockTime; // 0xb0
        char pad_1[0x4];
        Color3 Ambient; // 0xb8
        Color3 ColorShift_Bottom; // 0xc4
        Color3 ColorShift_Top; // 0xd0
        Color3 FogColor; // 0xdc [FLAGGED: ambiguous (2 candidates)]
        Color3 OutdoorAmbient; // 0xe8
        char pad_2[0x10];
        float Brightness; // 0x104
        float EnvironmentDiffuseScale; // 0x108
        float EnvironmentSpecularScale; // 0x10c
        float ExposureCompensation; // 0x110
        char pad_3[0x4];
        float FogEnd; // 0x118
        float FogStart; // 0x11c
        float GeographicLatitude; // 0x120
        char pad_4[0x10];
        bool GlobalShadows; // 0x134 [FLAGGED: ambiguous (166 candidates)]
        char pad_5[0xb];
        Color3 GradientTop; // 0x140
        Color3 LightColor; // 0x14c
        Vector3 LightDirection; // 0x158
        int Source; // 0x164 [derived]
        Vector3 SunPosition; // 0x168
        Vector3 MoonPosition; // 0x174
        Color3 GradientBottom; // 0x180
        char pad_6[0x2c];
        uintptr_t Sky; // 0x1b8
    }; // sizeof = 448

    struct LocalScript {
        char pad_0[0xb8];
        std::string GUID; // 0xb8
        char pad_1[0xb0];
        std::string Hash; // 0x188 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 424

    struct MaterialColors {
        char pad_0[0x6];
        ColorUint_8 Grass; // 0x6
        ColorUint_8 Slate; // 0x9
        ColorUint_8 Concrete; // 0xc
        ColorUint_8 Brick; // 0xf
        ColorUint_8 Sand; // 0x12
        ColorUint_8 WoodPlanks; // 0x15
        ColorUint_8 Rock; // 0x18
        ColorUint_8 Glacier; // 0x1b
        ColorUint_8 Snow; // 0x1e
        ColorUint_8 Sandstone; // 0x21
        ColorUint_8 Mud; // 0x24
        ColorUint_8 Basalt; // 0x27
        ColorUint_8 Ground; // 0x2a
        ColorUint_8 CrackedLava; // 0x2d
        ColorUint_8 Asphalt; // 0x30
        ColorUint_8 Cobblestone; // 0x33
        ColorUint_8 Ice; // 0x36
        ColorUint_8 LeafyGrass; // 0x39
        ColorUint_8 Salt; // 0x3c
        ColorUint_8 Limestone; // 0x3f
        ColorUint_8 Pavement; // 0x42
    }; // sizeof = 69

    struct MemEnforcedLRUCache {
        char pad_0[0x8];
        uintptr_t Head; // 0x8
    }; // sizeof = 16

    struct MeshContentProvider {
        char pad_0[0xc0];
        uintptr_t LRUHolder; // 0xc0
    }; // sizeof = 200

    struct MeshPart {
        char pad_0[0x208];
        Vector3 MeshSize; // 0x208
        char pad_1[0xfc];
        std::string MeshId; // 0x310
        char pad_2[0x10];
        std::string Texture; // 0x340
    }; // sizeof = 864

    struct Misc {
        char pad_0[0x10];
        int StringLength; // 0x10
        char pad_1[0x8c];
        std::string Value; // 0xa0
        // skipped AnimationId (0xa8)
        char pad_2[0x18];
        uintptr_t Adornee; // 0xd8
    }; // sizeof = 224

    struct Model {
        char pad_0[0x144];
        float Scale; // 0x144
        char pad_1[0x110];
        uintptr_t PrimaryPart; // 0x258
    }; // sizeof = 608

    struct ModuleScript {
        char pad_0[0xb8];
        std::string GUID; // 0xb8
    }; // sizeof = 216

    struct MouseService {
        char pad_0[0xbc];
        Vector2 MousePosition; // 0xbc
        char pad_1[0x24];
        uintptr_t InputObject; // 0xe8
        char pad_2[0x8];
        uintptr_t InputObject2; // 0xf8 [derived]
    }; // sizeof = 256

    struct ParticleEmitter {
        char pad_0[0x498];
        std::string Texture; // 0x498
        char pad_1[0x30];
        Vector3 Acceleration; // 0x4e8
        char pad_2[0x18];
        Vector2 Lifetime; // 0x50c
        float RotSpeed; // 0x514 [FLAGGED: ambiguous (2 candidates)]
        char pad_3[0x4];
        float Rotation; // 0x51c [FLAGGED: ambiguous (2 candidates)]
        char pad_4[0x4];
        float Speed; // 0x524 [FLAGGED: ambiguous (2 candidates)]
        char pad_5[0x4];
        Vector2 SpreadAngle; // 0x52c
        char pad_6[0x10];
        float Brightness; // 0x544
        float Drag; // 0x548
        char pad_7[0x14];
        float LightEmission; // 0x560
        float LightInfluence; // 0x564
        char pad_8[0x8];
        float Rate; // 0x570
        char pad_9[0x10];
        float TimeScale; // 0x584
        float VelocityInheritance; // 0x588
        float ZOffset; // 0x58c
    }; // sizeof = 1424

    struct Player {
        char pad_0[0xb8];
        uintptr_t UserId; // 0xb8 [FLAGGED: ambiguous (3 candidates)]
        char pad_1[0x58];
        uintptr_t LocalPlayer; // 0x118
        std::string DisplayName; // 0x120
        char pad_2[0x190];
        uintptr_t ModelInstance; // 0x2d0
        char pad_3[0x38];
        uintptr_t Team; // 0x310
        char pad_4[0x7c];
        int AccountAge; // 0x394
        char pad_5[0x8];
        float MaxZoomDistance; // 0x3a0
        float MinZoomDistance; // 0x3a4
        int CameraMode; // 0x3a8 [FLAGGED: ambiguous (381 candidates)]
        char pad_6[0x24];
        float HealthDisplayDistance; // 0x3d0
        char pad_7[0xc];
        float NameDisplayDistance; // 0x3e0
        char pad_8[0x8];
        int TeamColor; // 0x3ec
        char pad_9[0xfa0];
        uintptr_t Mouse; // 0x1390
    }; // sizeof = 5016

    struct PlayerConfigurer {
        char pad_0[0x92d0bd8];
        uintptr_t Pointer; // 0x92d0bd8
    }; // sizeof = 153947104

    struct PlayerMouse {
        char pad_0[0xb0];
        std::string Icon; // 0xb0
        char pad_1[0x68];
        uintptr_t Workspace; // 0x138
    }; // sizeof = 320

    struct Primitive {
        char pad_0[0x6];
        uintptr_t Validate; // 0x6 [derived] [FLAGGED: misaligned (0x6) and mislabeled (workspace.cpp checks value 0x6 at primitive+0x8); misaligned (8-byte required)]
        char pad_1[0xa2];
        Matrix3x3 Rotation; // 0xb0
        Vector3 Position; // 0xd4
        Vector3 AssemblyLinearVelocity; // 0xe0 [FLAGGED: ambiguous (2 candidates)]
        Vector3 AssemblyAngularVelocity; // 0xec [FLAGGED: ambiguous (2 candidates)]
        char pad_2[0xcc];
        Vector3 Size; // 0x1c4
        char pad_3[0x50];
        uintptr_t Owner; // 0x220
        char pad_4[0x2e];
        uint16_t Material; // 0x256 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 600

    struct ProximityPrompt {
        char pad_0[0x98];
        std::string ActionText; // 0x98
        char pad_1[0x20];
        std::string ObjectText; // 0xd8
        char pad_2[0x2c];
        int GamepadKeyCode; // 0x124
        float HoldDuration; // 0x128
        int KeyCode; // 0x12c
        float MaxActivationDistance; // 0x130
        char pad_3[0xa];
        bool Enabled; // 0x13e
        bool RequiresLineOfSight; // 0x13f
    }; // sizeof = 320

    struct RenderJob {
        char pad_0[0x38];
        uintptr_t FakeDataModel; // 0x38
        char pad_1[0x1a0];
        uintptr_t RenderView; // 0x1e0
        char pad_2[0x8];
        uintptr_t RealDataModel; // 0x1f0
    }; // sizeof = 504

    struct RenderView {
        char pad_0[0x10];
        uintptr_t DeviceD3D11; // 0x10
        char pad_1[0x8];
        uintptr_t VisualEngine; // 0x20
    }; // sizeof = 40

    struct RunService {
        char pad_0[0x80];
        double HeartbeatFPS; // 0x80 [FLAGGED: ambiguous (9 candidates)]
        char pad_1[0x40];
        uintptr_t HeartbeatTask; // 0xc8 [FLAGGED: ambiguous (9 candidates)]
    }; // sizeof = 208

    struct Script {
        char pad_0[0xb8];
        std::string GUID; // 0xb8
        char pad_1[0xb0];
        std::string Hash; // 0x188
    }; // sizeof = 424

    struct Seat {
        char pad_0[0x200];
        uintptr_t Occupant; // 0x200
    }; // sizeof = 520

    struct Sky {
        char pad_0[0xb0];
        std::string MoonTextureId; // 0xb0
        char pad_1[0x10];
        std::string SkyboxBk; // 0xe0
        char pad_2[0x10];
        std::string SkyboxDn; // 0x110
        char pad_3[0x10];
        std::string SkyboxFt; // 0x140
        char pad_4[0x10];
        std::string SkyboxLf; // 0x170
        char pad_5[0x10];
        std::string SkyboxRt; // 0x1a0
        char pad_6[0x10];
        std::string SkyboxUp; // 0x1d0
        char pad_7[0x10];
        std::string SunTextureId; // 0x200
        char pad_8[0x4];
        float SunAngularSize; // 0x224 [FLAGGED: ambiguous (2 candidates)]
        char pad_9[0x4];
        float MoonAngularSize; // 0x22c
        int StarCount; // 0x230
    }; // sizeof = 564

    struct Sound {
        char pad_0[0xb0];
        std::string SoundId; // 0xb0
        uintptr_t SoundGroup; // 0xd0
        char pad_1[0x24];
        float PlaybackSpeed; // 0xfc
        float RollOffMaxDistance; // 0x100
        float RollOffMinDistance; // 0x104
        char pad_2[0x8];
        float Volume; // 0x110
        char pad_3[0x1];
        bool Looped; // 0x115
        char pad_4[0x2];
        bool IsPlaying; // 0x118 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 281

    struct SpawnLocation {
        char pad_0[0x174];
        bool Enabled; // 0x174 [FLAGGED: ambiguous (26 candidates)]
        char pad_1[0x5b];
        int ForcefieldDuration; // 0x1d0
        int TeamColor; // 0x1d4
        bool AllowTeamChangeOnTouch; // 0x1d8 [FLAGGED: ambiguous (4 candidates)]
        char pad_2[0x1];
        bool Neutral; // 0x1da [FLAGGED: ambiguous (13 candidates)]
    }; // sizeof = 475

    struct SpecialMesh {
        char pad_0[0xac];
        Vector3 Scale; // 0xac
        char pad_1[0x28];
        std::string MeshId; // 0xe0
    }; // sizeof = 256

    struct StatsItem {
        char pad_0[0x98];
        double Value; // 0x98 [FLAGGED: ambiguous (3 candidates)]
    }; // sizeof = 160

    struct SunRaysEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98 [derived]
        char pad_1[0x7];
        float Intensity; // 0xa0
        float Spread; // 0xa4
    }; // sizeof = 168

    struct SurfaceAppearance {
        char pad_0[0xb0];
        std::string ColorMap; // 0xb0
        char pad_1[0x10];
        std::string EmissiveMaskContent; // 0xe0
        char pad_2[0x10];
        std::string MetalnessMap; // 0x110
        char pad_3[0x10];
        std::string NormalMap; // 0x140
        char pad_4[0x10];
        std::string RoughnessMap; // 0x170
        char pad_5[0x30];
        Color3 Color; // 0x1c0
        Color3 EmissiveTint; // 0x1cc
        int AlphaMode; // 0x1d8
        float EmissiveStrength; // 0x1dc
    }; // sizeof = 480

    struct TaskScheduler {
        char pad_0[0x18];
        std::string JobName; // 0x18
        char pad_1[0x78];
        double MaxFPS; // 0xb0
        char pad_2[0x10];
        uintptr_t JobStart; // 0xc8
        uintptr_t JobEnd; // 0xd0
        char pad_3[0x939d910];
        uintptr_t Pointer; // 0x939d9e8
    }; // sizeof = 154786288

    struct Team {
        char pad_0[0xa0];
        int BrickColor; // 0xa0
    }; // sizeof = 164

    struct Terrain {
        char pad_0[0x208];
        Color3 WaterColor; // 0x208
        char pad_1[0x4];
        float GrassLength; // 0x218
        char pad_2[0x4];
        float WaterReflectance; // 0x220
        float WaterTransparency; // 0x224
        float WaterWaveSize; // 0x228
        float WaterWaveSpeed; // 0x22c
        char pad_3[0x2b8];
        uintptr_t MaterialColors; // 0x4e8
    }; // sizeof = 1264

    struct Textures {
        char pad_0[0x1c8];
        std::string Decal_Texture; // 0x1c8
        // skipped Texture_Texture (0x1c8)
    }; // sizeof = 488

    struct Tool {
        char pad_0[0x355];
        bool RequiresHandle; // 0x355 [FLAGGED: ambiguous (3 candidates)]
        char pad_1[0x2];
        std::string TextureId; // 0x358
        char pad_2[0xe8];
        std::string Tooltip; // 0x460
        char pad_3[0x24];
        Vector3 Grip; // 0x4a4
        bool CanBeDropped; // 0x4b0
        bool Enabled; // 0x4b1
        bool ManualActivationOnly; // 0x4b2 [FLAGGED: ambiguous (2 candidates)]
    }; // sizeof = 1203

    struct UnionOperation {
        char pad_0[0x310];
        std::string AssetId; // 0x310
    }; // sizeof = 816

    struct UserInputService {
        char pad_0[0x290];
        uintptr_t WindowInputState; // 0x290
    }; // sizeof = 664

    struct VehicleSeat {
        char pad_0[0x208];
        float MaxSpeed; // 0x208
        float SteerFloat; // 0x20c
        float ThrottleFloat; // 0x210
        float Torque; // 0x214
        float TurnSpeed; // 0x218
    }; // sizeof = 540

    struct VisualEngine {
        char pad_0[0x1b0];
        ViewMatrix_t ViewMatrix; // 0x1b0
        char pad_1[0x900];
        uintptr_t FakeDataModel; // 0xaf0 [FLAGGED: ambiguous (2 candidates)]
        char pad_2[0x158];
        uintptr_t RenderView; // 0xc50
        char pad_3[0x8e86c20];
        uintptr_t Pointer; // 0x8e87878
    }; // sizeof = 149452928

    struct WeldConstraint {
        char pad_0[0xa0];
        uintptr_t Part0; // 0xa0
        char pad_1[0x8];
        uintptr_t Part1; // 0xb0
    }; // sizeof = 184

    struct WindowInputState {
        char pad_0[0x40];
        bool CapsLock; // 0x40 [derived]
        char pad_1[0x7];
        uintptr_t CurrentTextBox; // 0x48
    }; // sizeof = 80

    struct Workspace {
        char pad_0[0x430];
        uintptr_t World; // 0x430
        char pad_1[0x98];
        uintptr_t CurrentCamera; // 0x4d0
        char pad_2[0x18];
        double DistributedGameTime; // 0x4f0
        char pad_3[0x530];
        float ReadOnlyGravity; // 0xa28
    }; // sizeof = 2604

    struct World {
        char pad_0[0x28c];
        float FallenPartsDestroyHeight; // 0x28c
        char pad_1[0x8];
        float Gravity; // 0x298
        char pad_2[0x14];
        uintptr_t AirProperties; // 0x2b0
        char pad_3[0x68];
        uintptr_t Primitives; // 0x320
        char pad_4[0x5d0];
        float worldStepsPerSec; // 0x8f8
    }; // sizeof = 2300

}
