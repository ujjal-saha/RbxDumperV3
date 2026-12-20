#include "../globals.h"

// just deal with my different code style in this file
// - kitodoescode

void Dump::MeshContentProvider() {
	const auto mcp = Roblox::FindFirstChild(Globals::dataModel, "MeshContentProvider");

	if (!mcp) {
		Logger::Log(Logger::Level::Warning, "Failed to find MeshContentProvider");
		return;
	}

    uintptr_t lrucache = 0; // MemEnforcedLRUCache pointer, not offset
    bool found = false;
    for (auto i = 0; i < 0x300; i += 0x8) {
        uintptr_t lruholder = 0;
        if (!Mem::ReadChecked<uintptr_t>(mcp + i, lruholder) || !Mem::IsValid(lruholder)) continue;
        for (auto j = 0; j < 0x100; j += 0x8) {
            uintptr_t candidate = 0;
            if (!Mem::ReadChecked<uintptr_t>(lruholder + j, candidate) || !Mem::IsValid(candidate)) continue;
            auto rtti = rtti::get(candidate);
            if (!rtti.empty() && rtti.find("MemEnforcedLRUCache") != std::string::npos) {
                Globals::offsets.Add("LRUHolder", "MeshContentProvider", i, "unsigned __int64");
                Globals::offsets.Add("MemEnforcedLRUCache", "LRUHolder", j, "unsigned __int64");
                lrucache = candidate;
                found = true;
                break;
            }
        }
        if (found) break;
    }

    if (!found || !Mem::IsValid(lrucache) ||
        !Globals::offsets.get("LRUHolder", "MeshContentProvider").found ||
        !Globals::offsets.get("MemEnforcedLRUCache", "LRUHolder").found) {
        Logger::Log(Logger::Level::Warning,
            "Failed to get MeshContentProvider::LRUHolder or LRUHolder::MemEnforcedLRUCache");
        Globals::offsets.AddNotFound("LRUHolder", "MeshContentProvider", "unsigned __int64");
        Globals::offsets.AddNotFound("MemEnforcedLRUCache", "LRUHolder", "unsigned __int64");
        return;
    }

    bool foundHead = false;
    for (auto i = 0x8; i < 0x100; i += 0x8) {
        uintptr_t ptr = 0;
        if (!Mem::ReadChecked<uintptr_t>(lrucache + i, ptr) || !Mem::IsValid(ptr)) continue;
        uintptr_t next = 0, prev = 0;
        if (Mem::ReadChecked<uintptr_t>(ptr, next) &&
            Mem::ReadChecked<uintptr_t>(ptr + 0x8, prev) &&
            Mem::IsValid(next) && Mem::IsValid(prev)) {
            Globals::offsets.Add("Head", "MemEnforcedLRUCache", i, "unsigned __int64");
            foundHead = true;
            break;
        }
    }

    const auto headEntry = Globals::offsets.get("Head", "MemEnforcedLRUCache");
    if (!foundHead || !headEntry.found) {
        Logger::Log(Logger::Level::Warning, "Failed to get MemEnforcedLRUCache::Head");
        Globals::offsets.AddNotFound("Head", "MemEnforcedLRUCache", "unsigned __int64");
        return;
    }

    uintptr_t sentinel = 0;
    if (!Mem::ReadChecked<uintptr_t>(lrucache + headEntry.value, sentinel) || !Mem::IsValid(sentinel)) {
        Logger::Log(Logger::Level::Warning, "MemEnforcedLRUCache is empty");
        return;
    }
    uintptr_t first_node = 0;
    if (!Mem::ReadChecked<uintptr_t>(sentinel, first_node) || !Mem::IsValid(first_node) || sentinel == first_node) {
        Logger::Log(Logger::Level::Warning, "MemEnforcedLRUCache is empty");
        return;
    }

    bool foundAssetId = false;
    for (auto i = 0; i < 0x100; i += 0x8) {
        std::string str;
        if (Mem::ReadStringChecked(first_node + i, str) &&
            !str.empty() &&
            (str.find("rbxasset") != std::string::npos || str.find("http") != std::string::npos)) {
            Globals::offsets.AddDerived("Next", "LRUNode", 0x0, "unsigned __int64");
            Globals::offsets.Add("AssetID", "LRUNode", i, "string");
            foundAssetId = true;
            break;
        }
    }

    const auto assetidEntry = Globals::offsets.get("AssetID", "LRUNode");
    if (!foundAssetId || !assetidEntry.found) {
        Logger::Log(Logger::Level::Warning, "Failed to get LRUNode::AssetID");
        Globals::offsets.AddNotFound("AssetID", "LRUNode", "string");
        return;
    }
    const auto assetid = assetidEntry.value;

    auto str = std::string("rightleg");
    auto node = first_node;
    uintptr_t rightleg_node = 0;
    for (auto i = 0; i < 0x2000 && node != sentinel; i++) {
        std::string id;
        if (Mem::ReadStringChecked(node + assetid, id) && !id.empty() && id.find(str) != std::string::npos) {
            rightleg_node = node;
            break;
        }
        uintptr_t next = 0;
        if (!Mem::ReadChecked<uintptr_t>(node, next) || !Mem::IsValid(next) || next == node) break;
        node = next;
    }

    if (!Mem::IsValid(rightleg_node)) {
        Logger::Log(Logger::Level::Warning, "Failed to get rightleg in LRUCache");
        return;
    }

    found = false;
    const Vector3 expected_min(-0.5f, -1.0f, -0.5f);
    const float expected[3] = { expected_min.x, expected_min.y, expected_min.z };
    uintptr_t fmd_ptr = 0; // pointer to filemeshdata of rightleg node
    for (auto i = 0; i < 0x100; i += 0x8) {
        if (!i || i == assetid) continue;
        uintptr_t cached_item = 0;
        if (!Mem::ReadChecked<uintptr_t>(rightleg_node + i, cached_item) || !Mem::IsValid(cached_item)) continue;
        uintptr_t vtable = 0;
        if (!Mem::ReadChecked<uintptr_t>(cached_item, vtable) || !Mem::IsValid(vtable)) continue;
        for (auto j = 0x8; j < 0x100; j += 0x8) {
            uintptr_t filemeshdata = 0;
            if (!Mem::ReadChecked<uintptr_t>(cached_item + j, filemeshdata) || !Mem::IsValid(filemeshdata)) continue;
            for (auto k = 0; k < 0x300; k += 0x4) {
                auto all_match = true;
                for (auto l = 0; l < 3; l++) {
                    float val = 0.0f;
                    if (!Mem::ReadChecked<float>(filemeshdata + k + (l * 4), val) ||
                        std::isnan(val) || std::isinf(val) || std::abs(val - expected[l]) >= 0.01f) {
                        all_match = false;
                        break;
                    }
                }
                if (all_match) {
                    fmd_ptr = filemeshdata;
                    Globals::offsets.Add("CachedItem", "LRUNode", i, "unsigned __int64");
                    Globals::offsets.Add("FileMeshData", "CachedItem", j, "unsigned __int64");
                    Globals::offsets.Add("AABBMin", "FileMeshData", k, "Vector3");
                    Globals::offsets.AddDerived("AABBMax", "FileMeshData", k + 12, "Vector3");
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (found) break;
    }

    if (!found || !fmd_ptr ||
        !Globals::offsets.get("CachedItem", "LRUNode").found ||
        !Globals::offsets.get("FileMeshData", "CachedItem").found ||
        !Globals::offsets.get("AABBMin", "FileMeshData").found ||
        !Globals::offsets.get("AABBMax", "FileMeshData").found) {
        Logger::Log(Logger::Level::Warning,
            "Failed to get LRUNode::CachedItem or CachedItem::FileMeshData or FileMeshData::AABBMin or FileMeshData::AABBMax");
        Globals::offsets.AddNotFound("CachedItem", "LRUNode", "unsigned __int64");
        Globals::offsets.AddNotFound("FileMeshData", "CachedItem", "unsigned __int64");
        Globals::offsets.AddNotFound("AABBMin", "FileMeshData", "Vector3");
        Globals::offsets.AddNotFound("AABBMax", "FileMeshData", "Vector3");
        return;
    }

    const size_t vert_bytes = 0x690;
    const size_t face_bytes = 0x210;

    size_t verts = SIZE_MAX;
    for (auto i = 0; i < 0x100; i += 0x8) {
        uintptr_t start = 0, end = 0;
        if (Mem::ReadChecked<uintptr_t>(fmd_ptr + i, start) &&
            Mem::ReadChecked<uintptr_t>(fmd_ptr + i + 0x8, end) &&
            start && end &&
            Mem::IsValid(start) && Mem::IsValid(end) &&
            (end - start) == vert_bytes) {
            verts = i;
            break;
        }
    }

    if (verts == SIZE_MAX) {
        Logger::Log(Logger::Level::Warning, "Failed to get FileMeshData::Vertices");
        Globals::offsets.AddNotFound("Vertices", "FileMeshData", "unsigned __int64");
        Globals::offsets.AddNotFound("VerticesEnd", "FileMeshData", "unsigned __int64");
        return;
    }

    size_t faces = SIZE_MAX;
    for (auto i = verts + 0x10; i < 0x100; i += 0x8) {
        uintptr_t start = 0, end = 0;
        if (Mem::ReadChecked<uintptr_t>(fmd_ptr + i, start) &&
            Mem::ReadChecked<uintptr_t>(fmd_ptr + i + 0x8, end) &&
            start && end &&
            Mem::IsValid(start) && Mem::IsValid(end) &&
            (end - start) == face_bytes) {
            faces = i;
            break;
        }
    }

    if (faces == SIZE_MAX) {
        Logger::Log(Logger::Level::Warning, "Failed to get FileMeshData::Faces");
        Globals::offsets.AddNotFound("Faces", "FileMeshData", "unsigned __int64");
        Globals::offsets.AddNotFound("FacesEnd", "FileMeshData", "unsigned __int64");
        return;
    }

    Globals::offsets.Add("Vertices", "FileMeshData", verts, "unsigned __int64");
    Globals::offsets.AddDerived("VerticesEnd", "FileMeshData", verts + 0x8, "unsigned __int64");
    Globals::offsets.Add("Faces", "FileMeshData", faces, "unsigned __int64");
    Globals::offsets.AddDerived("FacesEnd", "FileMeshData", faces + 0x8, "unsigned __int64");
}
