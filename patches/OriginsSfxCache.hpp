#pragma once
// Decoded Sonic Origins sound effects kept for the next scene. A scene load decodes all of its stage's effects again,
// most of the load's time; acts that lead into each other (Angel Island's fire) pause for it. An effect is known by
// its file's bytes, so another game's or pack's effect of the same name is another one. Included by the engine's
// Audio.cpp overlay (cmake/Sonic3GamePatch.cmake).
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <utility>
#include <vector>

namespace SWMSfxCache {

constexpr std::size_t kMaxBytes = 24u << 20; // of samples; a new effect beyond it starts the cache again

struct Key {
    std::uint64_t hash;
    std::uint32_t size;
    bool operator<(const Key &o) const { return hash != o.hash ? hash < o.hash : size < o.size; }
};
struct Effect {
    std::vector<float> samples;
    bool stereo = false;
};
struct Cache {
    std::map<Key, Effect> effects;
    std::size_t bytes = 0;
};
inline Cache &Get()
{
    static Cache cache;
    return cache;
}
inline Key KeyOf(const std::uint8_t *data, std::uint32_t size)
{
    // FNV-1a's steps on eight bytes at a time (each product's high half folded in, as it takes only the low one).
    std::uint64_t h = 14695981039346656037ull;
    for (std::uint32_t i = 0; i < size; i += 8) {
        std::uint64_t word = 0;
        std::memcpy(&word, data + i, size - i < 8 ? size - i : 8);
        h = (h ^ word) * 1099511628211ull;
        h ^= h >> 32;
    }
    return { h, size };
}

/** @p decode(data, size, &samples, &stereo) or, for a known file, what it gave before. */
template <class Flag, class Decoder>
bool Decode(const std::uint8_t *data, std::uint32_t size, std::vector<float> *samples, Flag *stereo, Decoder decode)
{
    Cache &cache  = Get();
    const Key key = KeyOf(data, size);
    auto it       = cache.effects.find(key);
    if (it != cache.effects.end()) {
        *samples = it->second.samples;
        *stereo  = it->second.stereo;
        return true;
    }
    if (!decode(data, size, samples, stereo))
        return false;
    const std::size_t bytes = samples->size() * sizeof(float);
    if (bytes > kMaxBytes)
        return true;
    if (cache.bytes + bytes > kMaxBytes)
        cache = Cache();
    cache.bytes += bytes;
    cache.effects.emplace(key, Effect{ *samples, *stereo != 0 });
    return true;
}

} // namespace SWMSfxCache
