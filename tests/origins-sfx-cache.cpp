#include "OriginsSfxCache.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>

int main()
{
    int decoded = 0;
    std::size_t length = 100;
    bool good = true;
    auto decode = [&](const std::uint8_t *d, std::uint32_t, std::vector<float> *s, int *stereo) {
        ++decoded;
        if (!good) return false;
        s->assign(length, d[0] * 1.0f);
        *stereo = d[0] & 1;
        return true;
    };
    std::vector<float> out;
    int stereo = 0;
    std::uint8_t a[4] = { 1, 2, 3, 4 }, b[4] = { 2, 2, 3, 4 };
    assert(SWMSfxCache::Decode(a, 4, &out, &stereo, decode) && decoded == 1 && stereo == 1 && out[99] == 1.0f);
    assert(SWMSfxCache::Decode(b, 4, &out, &stereo, decode) && decoded == 2 && stereo == 0 && out[0] == 2.0f);
    assert(SWMSfxCache::Decode(a, 4, &out, &stereo, decode) && decoded == 2 && stereo == 1 && out.size() == 100 && out[0] == 1.0f);
    assert(SWMSfxCache::Decode(a, 3, &out, &stereo, decode) && decoded == 3); // a shorter file is another one
    good = false;
    std::uint8_t c[4] = { 9, 0, 0, 0 };
    assert(!SWMSfxCache::Decode(c, 4, &out, &stereo, decode) && decoded == 4); // a damaged file is not kept
    assert(!SWMSfxCache::Decode(c, 4, &out, &stereo, decode) && decoded == 5);
    good = true;
    length = SWMSfxCache::kMaxBytes / sizeof(float); // fills the cache: the others go
    assert(SWMSfxCache::Decode(c, 4, &out, &stereo, decode) && decoded == 6);
    assert(SWMSfxCache::Get().effects.size() == 1 && SWMSfxCache::Get().bytes <= SWMSfxCache::kMaxBytes);
    length = SWMSfxCache::kMaxBytes / sizeof(float) + 1; // too long to keep
    std::uint8_t d[4] = { 7, 0, 0, 0 };
    assert(SWMSfxCache::Decode(d, 4, &out, &stereo, decode) && out.size() == length && SWMSfxCache::Get().effects.size() == 1);
    std::puts("origins sfx cache: ok");
}
