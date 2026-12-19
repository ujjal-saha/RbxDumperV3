#pragma once
/* =============================================================
/*                       theo's offsets                         
/*                  https://offsets.imtheo.lol                  
/* -------------------------------------------------------------
/*  Dumped With     : RbxDumperV2                               
/*  Source code     : https://git.imtheo.lol/theo/RbxDumperV2   
/*  Roblox Version  : version-c1f9d027352b4852
/*  Dumper Version  : 2.2.5
/*  Dumped At       : 22:21 19/12/2026 (GMT)
/*  Total Offsets   : 394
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
        // skipped AirDensity (0x0)
        // skipped GlobalWind (0x0)
    }; // sizeof = 0

    struct AnimationTrack {
        char pad_0[0xa0];
        uintptr_t Animation; // 0xa0
        char pad_1[0x14];
        float Speed; // 0xbc
        float TimePosition; // 0xc0
        char pad_2[0x9];
        bool Looped; // 0xcd
        char pad_3[0x2a];
        uintptr_t Animator; // 0xf8
        char pad_4[0x968];
        bool IsPlaying; // 0xa68
    }; // sizeof = 2665

    struct Animator {
        char pad_0[0x940];
        uintptr_t ActiveAnimations; // 0x940
    }; // sizeof = 2376

    struct Atmosphere {
        char pad_0[0xa0];
        Color3 Color; // 0xa0
        char pad_1[0x4];
        Color3 Decay; // 0xac
        char pad_2[0x4];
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
        // skipped Shape (0x0)
        char pad_0[0xf4];
        float Reflectance; // 0xf4
        char pad_1[0x20];
        float Transparency; // 0x118
        unsigned char Color3; // 0x11c
        // skipped CastShadow (0x120)
        // skipped Locked (0x121)
        // skipped Massless (0x122)
        char pad_2[0x54];
        uintptr_t Primitive; // 0x178
    }; // sizeof = 384

    struct Beam {
        char pad_0[0x128];
        string Texture; // 0x128
        char pad_1[0x18];
        uintptr_t Attachment0; // 0x148
        char pad_2[0x8];
        uintptr_t Attachment1; // 0x158
        char pad_3[0x8];
        float Brightness; // 0x168
        float CurveSize0; // 0x16c
        float CurveSize1; // 0x170
        float LightEmission; // 0x174
        float LightInfluence; // 0x178
        char pad_4[0x8];
        float TextureLength; // 0x184
        char pad_5[0x4];
        float TextureSpeed; // 0x18c
        float Width0; // 0x190
        float Width1; // 0x194
        float ZOffset; // 0x198
    }; // sizeof = 412

    struct BloomEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98
        char pad_1[0x7];
        float Intensity; // 0xa0
        float Size; // 0xa4
        float Threshold; // 0xa8
    }; // sizeof = 172

    struct BlurEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98
        char pad_1[0x7];
        float Size; // 0xa0
    }; // sizeof = 164

    struct ByteCode {
        char pad_0[0x18];
        uintptr_t Pointer; // 0x18
        char pad_1[0x8];
        uintptr_t Size; // 0x28
    }; // sizeof = 48

    struct CachedItem {
        char pad_0[0x40];
        unknown FileMeshData; // 0x40
    }; // sizeof = 72

    struct Camera {
        // skipped Viewport (0x0)
        // skipped ViewportSize (0x0)
        char pad_0[0xb0];
        uintptr_t CameraSubject; // 0xb0
        char pad_1[0x8];
        Matrix3x3 Rotation; // 0xc0
        Vector3 Position; // 0xe4
        char pad_2[0x30];
        int CameraType; // 0x120
        char pad_3[0x4];
        float FieldOfView; // 0x128
        char pad_4[0x1a8];
        float ImagePlaneDepth; // 0x2d4
    }; // sizeof = 728

    struct CharacterMesh {
        char pad_0[0xb0];
        string BaseTextureId; // 0xb0
        char pad_1[0x28];
        string MeshId; // 0xe0
        char pad_2[0x28];
        string OverlayTextureId; // 0x110
        char pad_3[0x18];
        int BodyPart; // 0x130
    }; // sizeof = 308

    struct ClickDetector {
        char pad_0[0xb0];
        string MouseIcon; // 0xb0
        char pad_1[0x18];
        float MaxActivationDistance; // 0xd0
    }; // sizeof = 212

    struct Clothing {
        char pad_0[0xe8];
        string Template; // 0xe8
        char pad_1[0x18];
        Color3 Color3; // 0x108
    }; // sizeof = 272

    struct ColorCorrectionEffect {
        char pad_0[0x7f];
        float Contrast; // 0x7f
        char pad_1[0x15];
        bool Enabled; // 0x98
        char pad_2[0x37];
        Color3 TintColor; // 0xd0
        char pad_3[0x4];
        float Brightness; // 0xdc
    }; // sizeof = 224

    struct ColorGradingEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98
        char pad_1[0x7];
        int TonemapperPreset; // 0xa0
    }; // sizeof = 164

    struct DataModel {
        char pad_0[0x8];
        uintptr_t ToRenderView2; // 0x8
        char pad_1[0x18];
        uintptr_t ToRenderView3; // 0x28
        char pad_2[0xd8];
        string JobId; // 0x108
        char pad_3[0x58];
        uintptr_t Workspace; // 0x168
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
        string ServerIP; // 0x5d0
        char pad_10[0x10];
        uintptr_t GameLoaded; // 0x5e8
    }; // sizeof = 1520

    struct DepthOfFieldEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98
        char pad_1[0x7];
        float FarIntensity; // 0xa0
        float FocusDistance; // 0xa4
        float InFocusRadius; // 0xa8
        float NearIntensity; // 0xac
    }; // sizeof = 176

    struct DragDetector {
        char pad_0[0xb0];
        string CursorIcon; // 0xb0
        char pad_1[0x18];
        float MaxActivationDistance; // 0xd0
        char pad_2[0xb4];
        string ActivatedCursorIcon; // 0x188
        char pad_3[0x28];
        uintptr_t ReferenceInstance; // 0x1b8
        char pad_4[0x74];
        Vector3 MaxDragTranslation; // 0x234
        Vector3 MinDragTranslation; // 0x240
        char pad_5[0x24];
        float MaxDragAngle; // 0x270
        float MaxForce; // 0x274
        float MaxTorque; // 0x278
        float MinDragAngle; // 0x27c
        char pad_6[0x8];
        float Responsiveness; // 0x288
    }; // sizeof = 652

    struct FakeDataModel {
        char pad_0[0x1f8];
        uintptr_t RealDataModel; // 0x1f8
        char pad_1[0x940d150];
        uintptr_t Pointer; // 0x940d350
    }; // sizeof = 155243352

    struct FileMeshData {
        // skipped Vertices (0x0)
        char pad_0[0x8];
        unknown VerticesEnd; // 0x8
        char pad_1[0x20];
        unknown Faces; // 0x30
        unknown FacesEnd; // 0x38
        char pad_2[0x140];
        unknown AABBMin; // 0x180
        char pad_3[0x4];
        unknown AABBMax; // 0x18c
    }; // sizeof = 404

    struct GuiBase2D {
        // skipped AbsoluteSize (0x0)
        char pad_0[0xa8];
        float AbsolutePosition; // 0xa8
        char pad_1[0x24];
        float AbsoluteRotation; // 0xd0
    }; // sizeof = 212

    struct GuiObject {
        // skipped ScreenGui_Enabled (0x0)
        char pad_0[0xd0];
        float Rotation; // 0xd0
        char pad_1[0x1d4];
        UDim2 Position; // 0x2a8
        char pad_2[0x10];
        UDim2 Size; // 0x2c8
        Color3 BackgroundColor3; // 0x2d8
        char pad_3[0x4];
        Color3 BorderColor3; // 0x2e4
        // skipped BackgroundTransparency (0x2e4)
        char pad_4[0x28];
        int LayoutOrder; // 0x314
        char pad_5[0x24];
        int ZIndex; // 0x33c
        char pad_6[0x330];
        string Image; // 0x670
        char pad_7[0xb8];
        bool Visible; // 0x730
        char pad_8[0x9f];
        string RichText; // 0x7d0
        char pad_9[0x260];
        string Text; // 0xa38
        char pad_10[0xa8];
        Color3 TextColor3; // 0xae8
    }; // sizeof = 2800

    struct HandleAdornment {
        char pad_0[0x100];
        CFrame CFrame; // 0x100
    }; // sizeof = 264

    struct Humanoid {
        // skipped HipHeight (0x0)
        // skipped WalkTimer (0x0)
        char pad_0[0x3];
        Vector3 TargetPoint; // 0x3
        char pad_1[0x11];
        int HumanoidStateID; // 0x20
        char pad_2[0x7c];
        string DisplayName; // 0xa0
        char pad_3[0x48];
        uintptr_t SeatPart; // 0xf0
        char pad_4[0x8];
        uintptr_t MoveToPart; // 0x100
        char pad_5[0x8];
        Vector3 CameraOffset; // 0x110
        char pad_6[0x18];
        Vector3 MoveDirection; // 0x134
        char pad_7[0x18];
        Vector3 MoveToPoint; // 0x158
        char pad_8[0x10];
        int DisplayDistanceType; // 0x174
        int FloorMaterial; // 0x178
        float HealthDisplayDistance; // 0x17c
        int HealthDisplayType; // 0x180
        float Health; // 0x184
        char pad_9[0x10];
        float JumpHeight; // 0x198
        float JumpPower; // 0x19c
        float MaxHealth; // 0x1a0
        float MaxSlopeAngle; // 0x1a4
        float NameDisplayDistance; // 0x1a8
        int NameOcclusion; // 0x1ac
        char pad_10[0x8];
        int RigType; // 0x1b8
        char pad_11[0xc];
        float Walkspeed; // 0x1c8
        bool AutoJumpEnabled; // 0x1cc
        bool AutoRotate; // 0x1cd
        bool AutomaticScalingEnabled; // 0x1ce
        char pad_12[0x1];
        bool BreakJointsOnDeath; // 0x1d0
        bool EvaluateStateMachine; // 0x1d1
        char pad_13[0x2];
        bool Jump; // 0x1d4
        bool PlatformStand; // 0x1d5
        bool Sit; // 0x1d6
        // skipped RequiresNeck (0x1d6)
        char pad_14[0x2];
        bool UseJumpPower; // 0x1d9
        char pad_15[0x1c2];
        float WalkspeedCheck; // 0x39c
        char pad_16[0xc0];
        uintptr_t HumanoidRootPart; // 0x460
        char pad_17[0x440];
        int HumanoidState; // 0x8a8
        char pad_18[0x192];
        bool IsWalking; // 0xa3e
    }; // sizeof = 2623

    struct Instance {
        // skipped Name (0x0)
        char pad_0[0x8];
        uintptr_t This; // 0x8
        // skipped ChildrenEnd (0x8)
        // skipped ClassName (0x8)
        char pad_1[0x8];
        uintptr_t ClassDescriptor; // 0x18
        char pad_2[0x40];
        uintptr_t Parent; // 0x60
        uintptr_t NameContainer; // 0x68
        uintptr_t ChildrenStart; // 0x70
        char pad_3[0x140];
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
        unknown MemEnforcedLRUCache; // 0x20
    }; // sizeof = 40

    struct LRUNode {
        // skipped Next (0x0)
        char pad_0[0x10];
        unknown AssetID; // 0x10
        char pad_1[0x28];
        unknown CachedItem; // 0x40
    }; // sizeof = 72

    struct Lighting {
        char pad_0[0xb0];
        float ClockTime; // 0xb0
        char pad_1[0x4];
        Color3 Ambient; // 0xb8
        char pad_2[0x4];
        Color3 ColorShift_Bottom; // 0xc4
        char pad_3[0x4];
        Color3 ColorShift_Top; // 0xd0
        char pad_4[0x4];
        Color3 FogColor; // 0xdc
        char pad_5[0x4];
        Color3 OutdoorAmbient; // 0xe8
        char pad_6[0x14];
        float Brightness; // 0x104
        float EnvironmentDiffuseScale; // 0x108
        float EnvironmentSpecularScale; // 0x10c
        float ExposureCompensation; // 0x110
        char pad_7[0x4];
        float FogEnd; // 0x118
        float FogStart; // 0x11c
        float GeographicLatitude; // 0x120
        char pad_8[0x10];
        bool GlobalShadows; // 0x134
        char pad_9[0xb];
        Color3 GradientTop; // 0x140
        char pad_10[0x4];
        Color3 LightColor; // 0x14c
        char pad_11[0x4];
        Vector3 LightDirection; // 0x158
        int Source; // 0x164
        Vector3 SunPosition; // 0x168
        Vector3 MoonPosition; // 0x174
        Color3 GradientBottom; // 0x180
        char pad_12[0x30];
        uintptr_t Sky; // 0x1b8
    }; // sizeof = 448

    struct LocalScript {
        // skipped ByteCode (0x0)
        char pad_0[0xb8];
        string GUID; // 0xb8
        char pad_1[0xc8];
        string Hash; // 0x188
    }; // sizeof = 400

    struct MaterialColors {
        char pad_0[0x6];
        ColorUint_8 Grass; // 0x6
        // skipped Slate (0x9)
        // skipped Concrete (0xc)
        char pad_1[0x1];
        ColorUint_8 Brick; // 0xf
        // skipped Sand (0x12)
        // skipped WoodPlanks (0x15)
        char pad_2[0x1];
        ColorUint_8 Rock; // 0x18
        // skipped Glacier (0x1b)
        // skipped Snow (0x1e)
        char pad_3[0x1];
        ColorUint_8 Sandstone; // 0x21
        // skipped Mud (0x24)
        // skipped Basalt (0x27)
        char pad_4[0x1];
        ColorUint_8 Ground; // 0x2a
        // skipped CrackedLava (0x2d)
        // skipped Asphalt (0x30)
        char pad_5[0x1];
        ColorUint_8 Cobblestone; // 0x33
        // skipped Ice (0x36)
        // skipped LeafyGrass (0x39)
        char pad_6[0x1];
        ColorUint_8 Salt; // 0x3c
        // skipped Limestone (0x3f)
        // skipped Pavement (0x42)
    }; // sizeof = 68

    struct MemEnforcedLRUCache {
        char pad_0[0x8];
        unknown Head; // 0x8
    }; // sizeof = 16

    struct MeshContentProvider {
        char pad_0[0xc0];
        unknown LRUHolder; // 0xc0
    }; // sizeof = 200

    struct MeshPart {
        char pad_0[0x208];
        Vector3 MeshSize; // 0x208
        char pad_1[0xfc];
        string MeshId; // 0x310
        char pad_2[0x28];
        string Texture; // 0x340
    }; // sizeof = 840

    struct Misc {
        char pad_0[0x10];
        int StringLength; // 0x10
        char pad_1[0x8c];
        string Value; // 0xa0
        string AnimationId; // 0xa8
        char pad_2[0x28];
        uintptr_t Adornee; // 0xd8
    }; // sizeof = 224

    struct Model {
        char pad_0[0x144];
        float Scale; // 0x144
        char pad_1[0x110];
        uintptr_t PrimaryPart; // 0x258
    }; // sizeof = 608

    struct ModuleScript {
        // skipped IsCoreScript (0x0)
        // skipped Hash (0x0)
        // skipped ByteCode (0x0)
        char pad_0[0xb8];
        string GUID; // 0xb8
    }; // sizeof = 192

    struct MouseService {
        // skipped SensitivityPointer (0x0)
        char pad_0[0xbc];
        Vector2 MousePosition; // 0xbc
        char pad_1[0x24];
        uintptr_t InputObject; // 0xe8
        char pad_2[0x8];
        uintptr_t InputObject2; // 0xf8
    }; // sizeof = 256

    struct ParticleEmitter {
        char pad_0[0x498];
        string Texture; // 0x498
        char pad_1[0x48];
        Vector3 Acceleration; // 0x4e8
        char pad_2[0x18];
        Vector2 Lifetime; // 0x50c
        float RotSpeed; // 0x514
        char pad_3[0x4];
        float Rotation; // 0x51c
        char pad_4[0x4];
        float Speed; // 0x524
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
        uintptr_t UserId; // 0xb8
        char pad_1[0x40];
        string LocaleId; // 0x100
        char pad_2[0x10];
        uintptr_t LocalPlayer; // 0x118
        string DisplayName; // 0x120
        char pad_3[0x1a8];
        uintptr_t ModelInstance; // 0x2d0
        char pad_4[0x38];
        uintptr_t Team; // 0x310
        char pad_5[0x7c];
        int AccountAge; // 0x394
        char pad_6[0x8];
        float MaxZoomDistance; // 0x3a0
        float MinZoomDistance; // 0x3a4
        int CameraMode; // 0x3a8
        char pad_7[0x24];
        float HealthDisplayDistance; // 0x3d0
        char pad_8[0xc];
        float NameDisplayDistance; // 0x3e0
        char pad_9[0x8];
        int TeamColor; // 0x3ec
        char pad_10[0xfa0];
        uintptr_t Mouse; // 0x1390
    }; // sizeof = 5016

    struct PlayerConfigurer {
        // skipped Pointer (0x0)
    }; // sizeof = 0

    struct PlayerMouse {
        char pad_0[0xb0];
        string Icon; // 0xb0
        char pad_1[0x80];
        uintptr_t Workspace; // 0x138
    }; // sizeof = 320

    struct Primitive {
        // skipped Flags (0x0)
        char pad_0[0x6];
        uintptr_t Validate; // 0x6
        char pad_1[0xa2];
        Matrix3x3 Rotation; // 0xb0
        Vector3 Position; // 0xd4
        Vector3 AssemblyLinearVelocity; // 0xe0
        Vector3 AssemblyAngularVelocity; // 0xec
        char pad_2[0xcc];
        Vector3 Size; // 0x1c4
        char pad_3[0x50];
        uintptr_t Owner; // 0x220
        char pad_4[0x2e];
        unsigned short Material; // 0x256
    }; // sizeof = 606

    struct PrimitiveFlags {
        char pad_0[0x2];
        unknown Anchored; // 0x2
        // skipped CanCollide (0x8)
        char pad_1[0x6];
        unknown CanTouch; // 0x10
        char pad_2[0x8];
        unknown CanQuery; // 0x20
    }; // sizeof = 40

    struct ProximityPrompt {
        char pad_0[0x98];
        string ActionText; // 0x98
        char pad_1[0x38];
        string ObjectText; // 0xd8
        char pad_2[0x44];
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
        // skipped LightingValid (0x0)
        // skipped SkyValid (0x0)
        // skipped VisualEngine (0x0)
        // skipped DeviceD3D11 (0x0)
    }; // sizeof = 0

    struct RunService {
        // skipped HeartbeatTask (0x0)
        // skipped HeartbeatFPS (0x0)
    }; // sizeof = 0

    struct Script {
        // skipped ByteCode (0x0)
        char pad_0[0xb8];
        string GUID; // 0xb8
        char pad_1[0xc8];
        string Hash; // 0x188
    }; // sizeof = 400

    struct ScriptContext {
        // skipped RequireBypass (0x0)
    }; // sizeof = 0

    struct Seat {
        char pad_0[0x200];
        uintptr_t Occupant; // 0x200
    }; // sizeof = 520

    struct Sky {
        char pad_0[0x46];
        float MoonAngularSize; // 0x46
        char pad_1[0x66];
        string MoonTextureId; // 0xb0
        char pad_2[0x28];
        string SkyboxBk; // 0xe0
        char pad_3[0x28];
        string SkyboxDn; // 0x110
        char pad_4[0x28];
        string SkyboxFt; // 0x140
        char pad_5[0x28];
        string SkyboxLf; // 0x170
        char pad_6[0x28];
        string SkyboxRt; // 0x1a0
        char pad_7[0x28];
        string SkyboxUp; // 0x1d0
        char pad_8[0x28];
        string SunTextureId; // 0x200
        char pad_9[0x18];
        Vector3 SkyboxOrientation; // 0x220
        // skipped SunAngularSize (0x224)
        char pad_10[0x4];
        int StarCount; // 0x230
    }; // sizeof = 564

    struct Sound {
        char pad_0[0xb0];
        string SoundId; // 0xb0
        char pad_1[0x18];
        uintptr_t SoundGroup; // 0xd0
        char pad_2[0x24];
        float PlaybackSpeed; // 0xfc
        float RollOffMaxDistance; // 0x100
        float RollOffMinDistance; // 0x104
        char pad_3[0x8];
        float Volume; // 0x110
        char pad_4[0x1];
        bool Looped; // 0x115
        char pad_5[0x2];
        bool IsPlaying; // 0x118
    }; // sizeof = 281

    struct SpawnLocation {
        char pad_0[0x174];
        bool Enabled; // 0x174
        char pad_1[0x5b];
        int ForcefieldDuration; // 0x1d0
        int TeamColor; // 0x1d4
        bool AllowTeamChangeOnTouch; // 0x1d8
        char pad_2[0x1];
        bool Neutral; // 0x1da
    }; // sizeof = 475

    struct SpecialMesh {
        char pad_0[0xac];
        Vector3 Scale; // 0xac
        char pad_1[0x28];
        string MeshId; // 0xe0
    }; // sizeof = 232

    struct StatsItem {
        // skipped Value (0x0)
    }; // sizeof = 0

    struct SunRaysEffect {
        char pad_0[0x98];
        bool Enabled; // 0x98
        char pad_1[0x7];
        float Intensity; // 0xa0
        float Spread; // 0xa4
    }; // sizeof = 168

    struct SurfaceAppearance {
        char pad_0[0xb0];
        string ColorMap; // 0xb0
        char pad_1[0x28];
        string EmissiveMaskContent; // 0xe0
        char pad_2[0x28];
        string MetalnessMap; // 0x110
        char pad_3[0x28];
        string NormalMap; // 0x140
        char pad_4[0x28];
        string RoughnessMap; // 0x170
        char pad_5[0x48];
        Color3 Color; // 0x1c0
        char pad_6[0x4];
        Color3 EmissiveTint; // 0x1cc
        char pad_7[0x4];
        int AlphaMode; // 0x1d8
        float EmissiveStrength; // 0x1dc
    }; // sizeof = 480

    struct TaskScheduler {
        char pad_0[0x18];
        string JobName; // 0x18
        char pad_1[0x90];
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
        char pad_1[0x8];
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
        string Decal_Texture; // 0x1c8
        // skipped Texture_Texture (0x1c8)
    }; // sizeof = 464

    struct Tool {
        char pad_0[0x358];
        string TextureId; // 0x358
        char pad_1[0x100];
        string Tooltip; // 0x460
        char pad_2[0x3c];
        Vector3 Grip; // 0x4a4
        bool CanBeDropped; // 0x4b0
        bool Enabled; // 0x4b1
        bool ManualActivationOnly; // 0x4b2
        bool RequiresHandle; // 0x4b3
    }; // sizeof = 1204

    struct UnionOperation {
        char pad_0[0x310];
        string AssetId; // 0x310
    }; // sizeof = 792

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
        // skipped Dimensions (0x0)
        char pad_0[0x1b0];
        ViewMatrix_t ViewMatrix; // 0x1b0
        char pad_1[0x900];
        uintptr_t FakeDataModel; // 0xaf0
        char pad_2[0x158];
        unknown RenderView; // 0xc50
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
        bool CapsLock; // 0x40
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
        // skipped AirProperties (0x0)
        // skipped Primitives (0x0)
        char pad_0[0x28c];
        float FallenPartsDestroyHeight; // 0x28c
        char pad_1[0x8];
        float Gravity; // 0x298
        char pad_2[0x65c];
        float worldStepsPerSec; // 0x8f8
    }; // sizeof = 2300

}
