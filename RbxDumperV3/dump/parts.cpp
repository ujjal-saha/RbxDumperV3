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
                    std::abs(position.x - 255.0f) <= 0.1f &&
                    std::abs(position.y - 84.7f) <= 0.1f &&
                    std::abs(position.z + 255.0f) <= 0.1f) {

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
                    std::abs(rotation.x + 78.81f) <= 0.1f &&
                    std::abs(rotation.y - 16.93f) <= 0.1f &&
                    std::abs(rotation.z - 21.32f) <= 0.1f) {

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

    auto isKnownPrimitiveOverlap = [&](uintptr_t off, size_t size) {
        for (const auto& existing : Globals::offsets.offsets) {
            if (!existing.found || existing.status == RbxDumper::OffsetStatus::Placeholder) continue;
            if (existing.category != "Primitive") continue;
            const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
            if (off < exEnd && (off + size) > existing.value) return true;
        }
        return false;
    };

    uintptr_t flagsOffset = 0;
    bool foundFlags = false;
    bool flagsFromRef = false;
    uint8_t detectedAnchoredMask = 0x2;
    uint8_t detectedCollideMask = 0x8;

    if (Mem::IsValid(testPart1Prim) && Mem::IsValid(testPart2Prim) && Mem::IsValid(testPart3Prim) && Mem::IsValid(testPart4Prim)) {
        for (uintptr_t off = 0x8; off < 0x1000; ++off) {
            if (isKnownPrimitiveOverlap(off, sizeof(BYTE))) continue;
            BYTE f1 = 0, f2 = 0, f3 = 0, f4 = 0;
            if (Mem::ReadChecked<BYTE>(testPart1Prim + off, f1) &&
                Mem::ReadChecked<BYTE>(testPart2Prim + off, f2) &&
                Mem::ReadChecked<BYTE>(testPart3Prim + off, f3) &&
                Mem::ReadChecked<BYTE>(testPart4Prim + off, f4)) {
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
                    flagsOffset = off;
                    foundFlags = true;
                    break;
                }
            }
        }

        // Dynamic bitmask fallback if bit positions changed: require a unique offset where
        // some (anchoredMask, collideMask) bit pair matches (T,T,T,F) and (T,F,T,T).
        if (!foundFlags) {
            struct FlagsCand { uintptr_t off; uint8_t anchoredBit; uint8_t collideBit; BYTE f1; BYTE f2; BYTE f3; BYTE f4; };
            std::vector<FlagsCand> dynCands;
            for (uintptr_t off = 0x8; off < 0x1000; ++off) {
                if (isKnownPrimitiveOverlap(off, sizeof(BYTE))) continue;
                BYTE f1 = 0, f2 = 0, f3 = 0, f4 = 0;
                if (!Mem::ReadChecked<BYTE>(testPart1Prim + off, f1) ||
                    !Mem::ReadChecked<BYTE>(testPart2Prim + off, f2) ||
                    !Mem::ReadChecked<BYTE>(testPart3Prim + off, f3) ||
                    !Mem::ReadChecked<BYTE>(testPart4Prim + off, f4)) continue;

                const uint8_t anchBits = static_cast<uint8_t>((f1 & f2 & f3) & ~f4);
                const uint8_t collBits = static_cast<uint8_t>((f1 & f3 & f4) & ~f2);
                if (anchBits && collBits && (anchBits != collBits)) {
                    uint8_t aMask = anchBits & static_cast<uint8_t>(~collBits);
                    uint8_t cMask = collBits & static_cast<uint8_t>(~anchBits);
                    if (aMask && cMask) {
                        const uint8_t singleA = (aMask & 0x2) ? 0x2 : static_cast<uint8_t>(aMask & static_cast<uint8_t>(~aMask + 1u));
                        const uint8_t singleC = (cMask & 0x8) ? 0x8 : static_cast<uint8_t>(cMask & static_cast<uint8_t>(~cMask + 1u));
                        dynCands.push_back({ off, singleA, singleC, f1, f2, f3, f4 });
                    }
                }
            }

            if (dynCands.size() == 1) {
                flagsOffset = dynCands[0].off;
                detectedAnchoredMask = dynCands[0].anchoredBit;
                detectedCollideMask = dynCands[0].collideBit;
                foundFlags = true;
                Logger::Log(Logger::Level::Info, "[SELF-CAL] Primitive::Flags matched dynamically at 0x" +
                    Helper::FormatOffsetList({ flagsOffset }).substr(2));
            }
            else if (!dynCands.empty()) {
                uintptr_t refFlags = 0;
                if (Globals::GetReferenceOffset("Primitive", "Flags", refFlags)) {
                    for (const auto& c : dynCands) {
                        if (c.off == refFlags) {
                            flagsOffset = c.off;
                            detectedAnchoredMask = c.anchoredBit;
                            detectedCollideMask = c.collideBit;
                            foundFlags = true;
                            flagsFromRef = true;
                            Logger::Log(Logger::Level::Info, "[REFERENCE] Primitive::Flags -> 0x" +
                                Helper::FormatOffsetList({ flagsOffset }).substr(2));
                            break;
                        }
                    }
                }
                if (!foundFlags) {
                    for (size_t i = 0; i < dynCands.size() && i < 8; ++i) {
                        Logger::Log(Logger::Level::Info, "[DIAG] Primitive::Flags candidate +0x" +
                            Helper::FormatOffsetList({ dynCands[i].off }).substr(2));
                    }
                }
            }
        }
    }
    if (foundFlags) {
        Globals::offsets.Add(RbxDumper::Offset("Flags", "Primitive", flagsOffset, "BYTE",
            RbxDumper::OffsetStatus::Found, true, false, "",
            flagsFromRef ? RbxDumper::OffsetConfidence::Medium : RbxDumper::OffsetConfidence::High));
    }
    else {
        Logger::Log(Logger::Level::Warning, "Failed to find Primitive::Flags");
        Globals::offsets.AddNotFound("Flags", "Primitive", "BYTE");
    }

    Globals::offsets.AddDerived("Anchored", "PrimitiveFlags", detectedAnchoredMask, "unknown");
    Globals::offsets.AddDerived("CanCollide", "PrimitiveFlags", detectedCollideMask, "unknown");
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

    const auto shapeOff = Helper::DoBasicScan(BasicScanConfig<int>(
        "Shape",
        "BasePart",
        { testPart1, testPart2, testPart3 },
        { 1, 0, 2 }
    ));

    if (!shapeOff.found && Mem::IsValid(testPart1) && Mem::IsValid(testPart2) && Mem::IsValid(testPart3)) {
        // Fallback: Shape may be packed as a 1-byte enum instead of 4-byte int.
        std::vector<uintptr_t> byteCands;
        for (uintptr_t off = 0x40; off < 0x1000; ++off) {
            bool overlaps = false;
            for (const auto& existing : Globals::offsets.offsets) {
                if (!existing.found || existing.category != "BasePart") continue;
                const uintptr_t exEnd = existing.value + RbxDumper::OffsetList::GetTypeSize(existing.type);
                if (off < exEnd && (off + 1) > existing.value) { overlaps = true; break; }
            }
            if (overlaps) continue;

            uint8_t s1 = 0, s2 = 0, s3 = 0;
            if (Mem::ReadChecked<uint8_t>(testPart1 + off, s1) &&
                Mem::ReadChecked<uint8_t>(testPart2 + off, s2) &&
                Mem::ReadChecked<uint8_t>(testPart3 + off, s3) &&
                s1 == 1 && s2 == 0 && s3 == 2) {
                byteCands.push_back(off);
            }
        }
        if (byteCands.size() == 1) {
            Globals::offsets.Add(RbxDumper::Offset("Shape", "BasePart", byteCands[0], "uint8_t",
                RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
        }
        else if (!byteCands.empty()) {
            uintptr_t refShape = 0;
            if (Globals::GetReferenceOffset("BasePart", "Shape", refShape) &&
                std::find(byteCands.begin(), byteCands.end(), refShape) != byteCands.end()) {
                Globals::offsets.Add(RbxDumper::Offset("Shape", "BasePart", refShape, "uint8_t",
                    RbxDumper::OffsetStatus::Found, true, false, "", RbxDumper::OffsetConfidence::Medium));
            }
            else {
                Logger::Log(Logger::Level::Info, "[DIAG] BasePart::Shape byte candidates (" +
                    std::to_string(byteCands.size()) + "): " + Helper::FormatOffsetList(byteCands));
            }
        }
    }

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

    Helper::DoBasicScan(BasicScanConfig<std::string>(
        "MeshId",
        "MeshPart",
        { meshPart },
        { "rbxassetid://5281167063" }
    ));

    Helper::DoBasicScan(BasicScanConfig<std::string>(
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
    Helper::DoBasicScan(BasicScanConfig<std::string>(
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

    Helper::DoBasicScan(BasicScanConfig<std::string>(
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
    Helper::DoBasicScan(BasicScanConfig<std::string>(
        "AssetId",
        "UnionOperation",
        { union2 },
        { "https://www.roblox.com//asset/?id=83292086558510" }
    ));
}
