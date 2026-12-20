#include "../globals.h"
namespace Roblox {
	vector<uintptr_t> GetChildren(uintptr_t instance)
	{
		if (!Mem::IsValid(instance)) return {};

		const auto childrenStart = Globals::offsets.get("ChildrenStart", "Instance");
		if (!childrenStart.found) return {};

		vector<uintptr_t> vec;
		uintptr_t childrenListPtr = 0;
		if (!Mem::ReadChecked<uintptr_t>(instance + childrenStart.value, childrenListPtr) || !Mem::IsValid(childrenListPtr))
			return {};

		uintptr_t listStart = 0;
		uintptr_t listEnd = 0;
		if (!Mem::ReadChecked<uintptr_t>(childrenListPtr, listStart) ||
			!Mem::ReadChecked<uintptr_t>(childrenListPtr + 0x8, listEnd)) {
			return {};
		}
		if (!Mem::IsValid(listStart) || !Mem::IsValid(listEnd)) return {};
		if (listEnd <= listStart || (listEnd - listStart) > 0x200000) return {};

		for (uintptr_t ptr = listStart; ptr < listEnd; ptr += 0x10) {
			uintptr_t child = 0;
			if (Mem::ReadChecked<uintptr_t>(ptr, child) && Mem::IsValid(child)) {
				vec.emplace_back(child);
			}
		}
		return vec;
	}

	uintptr_t GetFirstChild(uintptr_t instance)
	{
		auto children = GetChildren(instance);
		return children.empty() ? 0 : children[0];
	}

	uintptr_t GetLocalPlayer()
	{
		uintptr_t players = FindFirstChild(Globals::dataModel, "Players");
		if (!Mem::IsValid(players)) return 0;

		const auto lpOff = Globals::offsets.get("LocalPlayer", "Player");
		if (!lpOff.found) return 0;

		uintptr_t localPlayer = 0;
		if (!Mem::ReadChecked<uintptr_t>(players + lpOff.value, localPlayer) || !Mem::IsValid(localPlayer)) {
			return 0;
		}
		return localPlayer;
	}

	string GetName(uintptr_t instance)
	{
		if (!Mem::IsValid(instance)) return "invalid_str";

		const auto nameBaseOff = Globals::offsets.get("NameContainer", "Instance");
		const auto nameFieldOff = Globals::offsets.get("Name", "Instance");
		if (!nameBaseOff.found || !nameFieldOff.found) return "invalid_str";

		uintptr_t nameBase = 0;
		if (!Mem::ReadChecked<uintptr_t>(instance + nameBaseOff.value, nameBase) || !Mem::IsValid(nameBase))
			return "invalid_str";

		return Mem::ReadString(nameBase + nameFieldOff.value);
	}

	string GetClassN(uintptr_t instance)
	{
		if (!Mem::IsValid(instance)) return "invalid_str";

		const auto classDescriptorOffset = Globals::offsets.get("ClassDescriptor", "Instance");
		const auto classNameOffset = Globals::offsets.get("ClassName", "Instance");
		if (!classDescriptorOffset.found || !classNameOffset.found) return "invalid_str";

		uintptr_t classDescriptor = 0;
		if (!Mem::ReadChecked<uintptr_t>(instance + classDescriptorOffset.value, classDescriptor) ||
			!Mem::IsValid(classDescriptor)) return "invalid_str";

		uintptr_t classNamePointer = 0;
		if (!Mem::ReadChecked<uintptr_t>(classDescriptor + classNameOffset.value, classNamePointer) ||
			!Mem::IsValid(classNamePointer)) return "invalid_str";

		return Mem::ReadString(classNamePointer);
	}

	uintptr_t FindFirstChild(uintptr_t instance, string name)
	{
		if (!Mem::IsValid(instance)) return 0;

		for (auto child : GetChildren(instance)) {
			if (GetName(child) == name)
				return child;
		}
		return 0;
	}
}
