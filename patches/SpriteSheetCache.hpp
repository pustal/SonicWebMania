#pragma once
// Decoded sprite sheets kept for the next scene, for the games that ask for it (Sonic 3 & Knuckles). A scene load
// unpacks all of its GIF sheets again, most of the load's time; Angel Island's Act 2 follows Act 1's fire in the
// middle of the game and uses nearly the same ones. A sheet is known by its file's bytes, so a mod's sheet of the same
// name is another one. Included by the engine's Sprite.cpp overlay (cmake/Sonic3GamePatch.cmake).
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

#if __has_include("../Audio/OriginsSfxCache.hpp")
#include "../Audio/OriginsSfxCache.hpp" // Key, KeyOf(): in the engine
#else
#include "OriginsSfxCache.hpp"
#endif

namespace SWMSheetCache {

using SWMSfxCache::Key;
using SWMSfxCache::KeyOf;

constexpr std::size_t kMaxBytes = 40u << 20; // of pixels; a new sheet beyond it starts the cache again

struct Cache {
    bool enabled = false;
    std::map<Key, std::vector<std::uint8_t>> sheets;
    std::size_t bytes = 0;
};
inline Cache &Get()
{
    static Cache cache;
    return cache;
}
/** Off also forgets the sheets kept. */
inline void Enable(bool on)
{
    if (!on)
        Get() = Cache();
    Get().enabled = on;
}
/** Copies the kept sheet to @p pixels; false if there is none of this size. */
inline bool Find(const Key &key, std::uint8_t *pixels, std::size_t size)
{
    const auto it = Get().sheets.find(key);
    if (it == Get().sheets.end() || it->second.size() != size)
        return false;
    std::memcpy(pixels, it->second.data(), size);
    return true;
}
inline void Keep(const Key &key, const std::uint8_t *pixels, std::size_t size)
{
    Cache &cache = Get();
    if (!cache.enabled || size > kMaxBytes || cache.sheets.count(key))
        return;
    if (cache.bytes + size > kMaxBytes) {
        cache.sheets.clear();
        cache.bytes = 0;
    }
    cache.bytes += size;
    cache.sheets.emplace(key, std::vector<std::uint8_t>(pixels, pixels + size));
}

} // namespace SWMSheetCache
