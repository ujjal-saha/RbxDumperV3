#include "../globals.h"

void Dump::Parts() {
    uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");

    // Position
    uintptr_t testPart1 = Roblox::FindFirstChild(workspace, "Position");

    uintptr_t primitiveOffset = 0;
    uintptr_t positionOffset = 0;
    bool foundPrim = false;

    auto readPrim = [&](uintptr_t part) -> uintptr_t {
        uintptr_t p = 0;
        if (foundPrim && Mem::IsValid(part)) {
            Mem::ReadChecked<uintptr_t>(part + primitiveOffset, p);
        }
        return p;
    };

    if (Mem::IsValid(testPart1)) {
        for (int i = 0; i < 0x1000; i += sizeof(uintptr_t)) {
            uintptr_t primitive = 0;
            if (!Mem::ReadChecked<uintptr_t>(testPart1 + i, primitive) || !Mem::IsValid(primitive)) continue;

            for (int j = 0x0; j <= 0xFFF; j += sizeof(float)) {
                Vector3 position{};
                if (!Mem::ReadChecked<Vector3>(primitive + j, position)) continue;

                if (std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z) &&
                    abs(position.x - 255.0f) <= 0.1f &&
                    abs(position.y - 84.7f) <= 0.1f &&
                    abs(position.z + 255.0f) <= 0.1f) {

                    foundPrim = true;
                    positionOffset = j;
                    primitiveOffset = i;
                    break;
                }
            }

            if (foundPrim) break;
        }
    }

    if (foundPrim) {
        Globals::offsets.Add("Primitive", "BasePart", primitiveOffset, "unsigned __int64");
        Globals::offsets.Add("Position", "Primitive", positionOffset, "Vector3");
    }
    else {
        Globals::offsets.AddNotFound("Primitive", "BasePart", "unsigned __int64");
        Globals::offsets.AddNotFound("Position", "Primitive", "Vector3");
    }

    // Position
    uintptr_t testPart1Prim = readPrim(testPart1);

    Globals::offsets.AddDerived(
        "Validate",
        "Primitive",
        0x6,
        "unsigned __int64",
        true,
        true,
        "misaligned (0x6) and mislabeled (workspace.cpp checks value 0x6 at primitive+0x8)"
    );
    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Owner",
        "Primitive",
        { testPart1Prim },
        { testPart1 }
    ));

    // Size
    uintptr_t testPart2 = Roblox::FindFirstChild(workspace, "Size");
    // Size
    uintptr_t testPart2Prim = readPrim(testPart2);

    Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "Size",
        "Primitive",
        { testPart2Prim },
        { Vector3(77.1f, 4.2f, 99.f) }
    ));

    // Rotation
    uintptr_t testPart3 = Roblox::FindFirstChild(workspace, "Rotation");
    // Rotation
    uintptr_t testPart3Prim = readPrim(testPart3);

    uintptr_t rotationOffset = 0;
    bool foundRotation = false;
    if (Mem::IsValid(testPart3Prim)) {
        while (rotationOffset < 0x1000) {
            Matrix3x3 rotationMatrix{};
            if (Mem::ReadChecked<Matrix3x3>(testPart3Prim + rotationOffset, rotationMatrix)) {
                Vector3 rotation = rotationMatrix.MatrixToEulerAngles();

                if (std::isfinite(rotation.x) && std::isfinite(rotation.y) && std::isfinite(rotation.z) &&
                    abs(rotation.x + 78.81f) <= 0.1f &&
                    abs(rotation.y - 16.93f) <= 0.1f &&
                    abs(rotation.z - 21.32f) <= 0.1f) {

                    foundRotation = true;
                    break;
                }
            }

            rotationOffset += sizeof(float);
        }
    }
    if (foundRotation) {
        Globals::offsets.Add("Rotation", "Primitive", rotationOffset, "Matrix3x3");
    }
    else {
        Logger::Log(Logger::Level::Warning, "Failed to find Primitive::Rotation");
        Globals::offsets.AddNotFound("Rotation", "Primitive", "Matrix3x3");
    }

    // 67
    uintptr_t testPart4 = Roblox::FindFirstChild(workspace, "67");
    // 67
    uintptr_t testPart4Prim = readPrim(testPart4);

    Helper::DoBasicScan(BasicScanConfig<float>(
        "Transparency",
        "BasePart",
        { testPart4, testPart1 },
        { 0.231f, 0.749f }
    ));

    uintptr_t flagsOffset = 0x100;
    bool foundFlags = false;
    if (Mem::IsValid(testPart1Prim) && Mem::IsValid(testPart2Prim) && Mem::IsValid(testPart3Prim) && Mem::IsValid(testPart4Prim)) {
        while (flagsOffset < 0x1000) {
            BYTE f1 = 0, f2 = 0, f3 = 0, f4 = 0;
            if (Mem::ReadChecked<BYTE>(testPart1Prim + flagsOffset, f1) &&
                Mem::ReadChecked<BYTE>(testPart2Prim + flagsOffset, f2) &&
                Mem::ReadChecked<BYTE>(testPart3Prim + flagsOffset, f3) &&
                Mem::ReadChecked<BYTE>(testPart4Prim + flagsOffset, f4)) {
                bool collide1 = (f1 & 0x8) != 0;
                bool collide2 = (f2 & 0x8) != 0;
                bool collide3 = (f3 & 0x8) != 0;
                bool collide4 = (f4 & 0x8) != 0;

                bool anchored1 = (f1 & 0x2) != 0;
                bool anchored2 = (f2 & 0x2) != 0;
                bool anchored3 = (f3 & 0x2) != 0;
                bool anchored4 = (f4 & 0x2) != 0;

                if (collide1 == true && collide2 == false && collide3 == true && collide4 == true
                    && anchored1 == true && anchored2 == true && anchored3 == true && anchored4 == false) {
                    foundFlags = true;
                    break;
                }
            }

            flagsOffset++;
        }
    }
    if (foundFlags) {
        Globals::offsets.Add("Flags", "Primitive", flagsOffset, "BYTE");
    }
    else {
        Logger::Log(Logger::Level::Warning, "Failed to find Primitive::Flags");
        Globals::offsets.AddNotFound("Flags", "Primitive", "BYTE");
    }

    Globals::offsets.AddDerived("Anchored", "PrimitiveFlags", 0x2, "unknown");
    Globals::offsets.AddDerived("CanCollide", "PrimitiveFlags", 0x8, "unknown");
    Globals::offsets.AddDerived("CanTouch", "PrimitiveFlags", 0x10, "unknown");
    Globals::offsets.AddDerived("CanQuery", "PrimitiveFlags", 0x20, "unknown");

    uintptr_t meshPart = Roblox::FindFirstChild(workspace, "MeshPart");

    Helper::DoBasicScan(BasicScanConfig<uint8_t>(
        "Color3",
        "BasePart",
        { testPart1 },
        { 121 }
    ));

    uintptr_t testPart5 = Roblox::FindFirstChild(workspace, "Anchored");

    Helper::DoBasicScan(BasicScanConfig<uint16_t>(
        "Material",
        "Primitive",
        { testPart2Prim},
        { 1088 }
    ));

    Helper::DoBasicScan(BasicScanConfig<int>(
        "Shape",
        "BasePart",
        { testPart1, testPart2, testPart3 },
        { 1, 0, 2 }
    ));

    uintptr_t testPart6 = Roblox::FindFirstChild(workspace, "Velocity");
    uintptr_t testPart6Prim = readPrim(testPart6);

    Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "AssemblyLinearVelocity",
        "Primitive",
        { testPart6Prim },
        { Vector3(100.f, 59.2f, 2.f) }
    ));

    Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "AssemblyAngularVelocity",
        "Primitive",
        { testPart6Prim },
        { Vector3(67.f, 67.69f, 6.f) }
    ));

    Helper::DoBasicScan(BasicScanConfig<string>(
        "MeshId",
        "MeshPart",
        { meshPart },
        { "rbxassetid://5281167063" }
    ));

    Helper::DoBasicScan(BasicScanConfig<string>(
        "Texture",
        "MeshPart",
        { meshPart },
        { "rbxassetid://73879578225090" }
    ));
	
	Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "MeshSize",
        "MeshPart",
        { meshPart },
        { Vector3(4.028f, 2.956f, 4.028f) }
    ));

    uintptr_t thePart = Roblox::FindFirstChild(workspace, "ThePart");
    uintptr_t thePart2 = Roblox::FindFirstChild(workspace, "ThePart2");
    uintptr_t thePart3 = Roblox::FindFirstChild(workspace, "ThePart3");
    uintptr_t thePart4 = Roblox::FindFirstChild(workspace, "ThePart4");

    Helper::DoBasicScan(BasicScanConfig<bool>(
        "Massless",
        "BasePart",
        { thePart, thePart2, thePart3, thePart4 },
        { true, false, true, true }
    ));

    Helper::DoBasicScan(BasicScanConfig<bool>(
        "CastShadow",
        "BasePart",
        { thePart, thePart2, thePart3, thePart4 },
        { true, false, true, false }
    ));

    Helper::DoBasicScan(BasicScanConfig<bool>(
        "Locked",
        "BasePart",
        { thePart, thePart2, thePart3, thePart4 },
        { false, true, false, true }
    ));

    Helper::DoBasicScan(BasicScanConfig<float>(
        "Reflectance",
        "BasePart",
        { thePart },
        { 0.832f }
    ));

    uintptr_t value = Roblox::FindFirstChild(workspace, "Value");
    Helper::DoBasicScan(BasicScanConfig<string>(
        "Value",
        "Misc",
        { value },
        { "Value :3" }
    ));

    uintptr_t model = Roblox::FindFirstChild(workspace, "Model");
    uintptr_t part0 = Roblox::GetFirstChild(model);

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "PrimaryPart",
        "Model",
        { model },
        { part0 }
    ));

    Helper::DoBasicScan(BasicScanConfig<float>(
        "Scale",
        "Model",
        { model },
        { 1.622f }
    ));

    uintptr_t specialMesh = Roblox::FindFirstChild(workspace, "Mesh");

    Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "Scale",
        "SpecialMesh",
        { specialMesh },
        { Vector3(17.2f, 13.f, 23.f) }
    ));

    Helper::DoBasicScan(BasicScanConfig<string>(
        "MeshId",
        "SpecialMesh",
        { specialMesh },
        { "rbxassetid://5281167063" }
    ));

    uintptr_t attachment = Roblox::FindFirstChild(workspace, "Attachment");

    Helper::DoBasicScan(BasicScanConfig<Vector3>(
        "Position",
        "Attachment",
        { attachment },
        { Vector3(12.23f, 24.23f, 1.23f) }
    ));

    uintptr_t weldFolder = Roblox::FindFirstChild(workspace, "Welds");
    uintptr_t weldPart1 = Roblox::FindFirstChild(weldFolder, "Part1");
    uintptr_t weldPart2 = Roblox::FindFirstChild(weldFolder, "Part2");
    uintptr_t weld = Roblox::FindFirstChild(weldFolder, "Weld");
    uintptr_t weldConstraint = Roblox::FindFirstChild(weldFolder, "WeldConstraint");

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Part0",
        "JointInstance",
        { weld },
        { weldPart1 }
    ));

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Part1",
        "JointInstance",
        { weld },
        { weldPart2 }
    ));

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Part0",
        "WeldConstraint",
        { weldConstraint },
        { weldPart1 }
    ));

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Part1",
        "WeldConstraint",
        { weldConstraint },
        { weldPart2 }
    ));

    uintptr_t union2 = Roblox::FindFirstChild(workspace, "Union2");
    Helper::DoBasicScan(BasicScanConfig<string>(
        "AssetId",
        "UnionOperation",
        { union2 },
        { "https://www.roblox.com//asset/?id=83292086558510" }
    ));
}
