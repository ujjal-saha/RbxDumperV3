#include "../globals.h"

void Dump::General() {
    Globals::offsets.AddDerived("This", "Instance", 0x8, "unsigned __int64");

    uintptr_t nameOffset = 0;
    uintptr_t nameBase = 0;
    bool foundName = false;

    if (Mem::IsValid(Globals::dataModel)) {
        for (int i = 0; i < 0x200; i += sizeof(uintptr_t))
        {
            uintptr_t one = 0;
            if (!Mem::ReadChecked<uintptr_t>(Globals::dataModel + i, one) || !Mem::IsValid(one)) continue;

            for (int j = 0; j < 0x40; j += sizeof(uintptr_t))
            {
                std::string s;
                if (Mem::ReadStringChecked(one + j, s) && s == "Ugc")
                {
                    nameBase = i;
                    nameOffset = j;
                    foundName = true;
                    goto foundname;
                }
            }
        }
    }

foundname:
    if (foundName)
    {
        Globals::offsets.Add("NameContainer", "Instance", nameBase, "unsigned __int64");
        Globals::offsets.Add("Name", "Instance", nameOffset, "unsigned __int64");
    }
    else
    {
        Logger::Log(Logger::Level::Warning, "!!!!! Name failed to bruteforce !!!!!");
        Globals::offsets.AddNotFound("NameContainer", "Instance", "unsigned __int64");
        Globals::offsets.AddNotFound("Name", "Instance", "unsigned __int64");
    }

    uintptr_t childrenStartOffset = 0;
    bool foundChildren = false;
    const auto nameBaseOffEntry = Globals::offsets.get("NameContainer", "Instance");
    const auto nameFieldOffEntry = Globals::offsets.get("Name", "Instance");
    uintptr_t nameBaseOff = nameBaseOffEntry.value;
    uintptr_t nameFieldOff = nameFieldOffEntry.value;

    if (Mem::IsValid(Globals::dataModel) && nameBaseOffEntry.found && nameFieldOffEntry.found) {
        for (int i = 0; i < 0x1000; i += sizeof(uintptr_t))
        {
            uintptr_t childrenListPtr = 0;
            if (!Mem::ReadChecked<uintptr_t>(Globals::dataModel + i, childrenListPtr) || !Mem::IsValid(childrenListPtr)) continue;

            uintptr_t listStart = 0;
            if (!Mem::ReadChecked<uintptr_t>(childrenListPtr, listStart) || !Mem::IsValid(listStart)) continue;

            for (int i2 = 0; i2 < 100; i2++)
            {
                uintptr_t child = 0;
                if (!Mem::ReadChecked<uintptr_t>(listStart + i2 * 0x10, child) || !Mem::IsValid(child)) continue;

                uintptr_t childNameBase = 0;
                if (!Mem::ReadChecked<uintptr_t>(child + nameBaseOff, childNameBase) || !Mem::IsValid(childNameBase)) continue;

                std::string name;
                if (Mem::ReadStringChecked(childNameBase + nameFieldOff, name) &&
                    (name == "Workspace" || name == "Players" || name == "Run Service"))
                {
                    childrenStartOffset = i;
                    foundChildren = true;
                    break;
                }
            }
            if (foundChildren) break;
        }
    }

    if (foundChildren) {
        Globals::offsets.Add("ChildrenStart", "Instance", childrenStartOffset, "unsigned __int64");
    }
    else {
        Globals::offsets.AddNotFound("ChildrenStart", "Instance", "unsigned __int64");
    }
    Globals::offsets.AddDerived("ChildrenEnd", "Instance", 0x8, "unsigned __int64");

    uintptr_t workspace = Roblox::FindFirstChild(Globals::dataModel, "Workspace");
    uintptr_t workspaceNameBase = 0;
    if (Mem::IsValid(workspace) && nameBaseOffEntry.found) {
        Mem::ReadChecked<uintptr_t>(workspace + nameBaseOff, workspaceNameBase);
    }
    uintptr_t workspaceString = (Mem::IsValid(workspaceNameBase) && nameFieldOffEntry.found) ? (workspaceNameBase + nameFieldOff) : 0;

    Helper::DoBasicScan(BasicScanConfig<int>(
        "StringLength",
        "Misc",
        { workspaceString },
        { 9 },
        0x0, 0x1000, 0x0, false, 0.001f, { "workspaceString" }
    ));

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Parent",
        "Instance",
        { workspace },
        { Globals::dataModel },
        0x0, 0x1000, 0x0, false, 0.001f, { "workspace" }
    ));

    uintptr_t classDescriptorOffset = 0;
    uintptr_t classNameOffset = 0x8;
    bool foundClassDescriptor = false;

    if (Mem::IsValid(Globals::dataModel)) {
        while (classDescriptorOffset < 0x1000) {
            uintptr_t classDesc = 0;
            if (Mem::ReadChecked<uintptr_t>(Globals::dataModel + classDescriptorOffset, classDesc) && Mem::IsValid(classDesc)) {
                uintptr_t namePtr = 0;
                std::string className;
                if (Mem::ReadChecked<uintptr_t>(classDesc + classNameOffset, namePtr) &&
                    Mem::IsValid(namePtr) &&
                    Mem::ReadStringChecked(namePtr, className) &&
                    className == "DataModel") {
                    foundClassDescriptor = true;
                    break;
                }
            }

            classDescriptorOffset += sizeof(uintptr_t);
        }
    }

    if (foundClassDescriptor) {
        Globals::offsets.Add("ClassDescriptor", "Instance", classDescriptorOffset, "unsigned __int64");
    }
    else {
        Logger::Log(Logger::Level::Warning, "Failed to find Instance::ClassDescriptor");
        Globals::offsets.AddNotFound("ClassDescriptor", "Instance", "unsigned __int64");
    }
    Globals::offsets.AddDerived("ClassName", "Instance", classNameOffset, "string");

    uintptr_t baseClassOffset = 0x150;
    bool foundBaseClass = false;
    if (foundClassDescriptor && Mem::IsValid(workspace)) {
        uintptr_t classDescriptor = 0;
        if (Mem::ReadChecked<uintptr_t>(workspace + classDescriptorOffset, classDescriptor) && Mem::IsValid(classDescriptor)) {
            while (baseClassOffset < 0x1000) {
                uintptr_t baseClass = 0;
                if (Mem::ReadChecked<uintptr_t>(classDescriptor + baseClassOffset, baseClass) && Mem::IsValid(baseClass)) {
                    uintptr_t namePtr = 0;
                    std::string baseName;
                    if (Mem::ReadChecked<uintptr_t>(baseClass + classNameOffset, namePtr) &&
                        Mem::IsValid(namePtr) &&
                        Mem::ReadStringChecked(namePtr, baseName) &&
                        baseName == "WorldRoot") {
                        foundBaseClass = true;
                        break;
                    }
                }
                baseClassOffset += sizeof(uintptr_t);
            }
        }
    }
    if (foundBaseClass) {
        Globals::offsets.Add("ClassBase", "Instance", baseClassOffset, "unsigned __int64");
    }
    else {
        Logger::Log(Logger::Level::Warning, "Failed to find Instance::ClassBase");
        Globals::offsets.AddNotFound("ClassBase", "Instance", "unsigned __int64");
    }

    uintptr_t knownInstance = Roblox::FindFirstChild(workspace, "Position");
    bool found = false;

    if (knownInstance && Mem::IsValid(knownInstance))
    {
        for (int compMap = 0x10; compMap <= 0x120; compMap += sizeof(uintptr_t))
        {
            uintptr_t component = 0;
            if (!Mem::ReadChecked<uintptr_t>(knownInstance + compMap, component) || !Mem::IsValid(component)) continue;

            uintptr_t start = 0;
            uintptr_t end = 0;
            if (!Mem::ReadChecked<uintptr_t>(component, start) || !Mem::ReadChecked<uintptr_t>(component + 8, end)) continue;

            if (!Mem::IsValid(start) || !Mem::IsValid(end) || end <= start || (end - start) > 0x2000) continue;

            for (int attrStride = 0x30; attrStride <= 0x70; attrStride += 8)
            {
                for (int keyOff = 0x0; keyOff <= 0x10; keyOff += 4)
                {
                    for (int valueOff = 0x10; valueOff <= 0x30; valueOff += 4)
                    {
                        int foundCount = 0;

                        for (uintptr_t index = 0; index < end - start; index += 0x10)
                        {
                            uintptr_t entry = 0;
                            if (!Mem::ReadChecked<uintptr_t>(start + index, entry) || !Mem::IsValid(entry)) continue;

                            uintptr_t listing = 0;
                            if (!Mem::ReadChecked<uintptr_t>(entry + 0x10, listing) || !Mem::IsValid(listing)) continue;

                            for (int step = 0; step < attrStride * 32; step += attrStride)
                            {
                                uintptr_t namePtr = 0;
                                if (!Mem::ReadChecked<uintptr_t>(listing + step + keyOff, namePtr) || !Mem::IsValid(namePtr)) break;

                                std::string attrName;
                                if (!Mem::ReadStringChecked(namePtr, attrName) || attrName.empty() || attrName.length() > 64) break;

                                std::string attrValue;
                                Mem::ReadStringChecked(listing + step + valueOff, attrValue);

                                if ((attrName == "test" && attrValue == "meow") ||
                                    (attrName == "test2" && attrValue == "meow2"))
                                {
                                    foundCount++;
                                }

                                if (foundCount >= 2)
                                {
                                    Globals::offsets.add("ComponentMap", "Instance", compMap, "unsigned __int64");
                                    Globals::offsets.add("Length", "AttributesMap", 0, "unsigned __int64");
                                    Globals::offsets.add("Attributes", "AttributesMap", 0x10, "unsigned __int64");
                                    Globals::offsets.add("Key", "Attribute", keyOff, "unsigned __int64");
                                    Globals::offsets.add("Value", "Attribute", valueOff, "unsigned __int64");
                                    Globals::offsets.add("Size", "Attribute", attrStride, "unsigned __int64");

                                    found = true;
                                    break;
                                }
                            }
                            if (found) break;
                        }
                        if (found) break;
                    }
                    if (found) break;
                }
                if (found) break;
            }
            if (found) break;
        }
    }

    if (!found) {
        Logger::Log(Logger::Level::Warning, "Failed to find attribute offsets!");
        Globals::offsets.AddNotFound("ComponentMap", "Instance", "unsigned __int64");
        Globals::offsets.AddNotFound("Length", "AttributesMap", "unsigned __int64");
        Globals::offsets.AddNotFound("Attributes", "AttributesMap", "unsigned __int64");
        Globals::offsets.AddNotFound("Key", "Attribute", "unsigned __int64");
        Globals::offsets.AddNotFound("Value", "Attribute", "unsigned __int64");
        Globals::offsets.AddNotFound("Size", "Attribute", "unsigned __int64");
    }

    uintptr_t boxHandleAdornment = Roblox::FindFirstChild(workspace, "BoxHandleAdornment");
    uintptr_t posPart = Roblox::FindFirstChild(workspace, "Position");

    Helper::DoBasicScan(BasicScanConfig<uintptr_t>(
        "Adornee",
        "Misc",
        { boxHandleAdornment },
        { posPart }
    ));

    uintptr_t lineHandleAdornment = Roblox::FindFirstChild(workspace, "LineHandleAdornment");
    Helper::DoBasicScan(BasicScanConfig<CFrame>(
        "CFrame",
        "HandleAdornment",
        { lineHandleAdornment },
        { CFrame(0.987480283f, -0.0185016468f, 0.156653807f, 0.0284607131f, 0.997696877f, -0.061571151f, -0.155153841f, 0.0652587786f, 0.985732555f, 2.42000008f, 8.92000008f, 0.523000002f) }
    ));
}
