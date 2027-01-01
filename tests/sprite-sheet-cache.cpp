#include "../patches/SpriteSheetCache.hpp"

#undef NDEBUG
#include <cassert>
#include <cstdio>

int main()
{
    using namespace SWMSheetCache;
    std::vector<std::uint8_t> file(21, 5), sheet(64, 7), out(64, 0);
    const Key key = KeyOf(file.data(), 21);
    Keep(key, sheet.data(), 64); // off: nothing is kept
    assert(!Find(key, out.data(), 64));
    Enable(true);
    Keep(key, sheet.data(), 64);
    assert(Find(key, out.data(), 64) && out == sheet && Get().bytes == 64);
    assert(!Find(key, out.data(), 32)); // another size
    for (std::size_t i = 0; i < file.size(); ++i) { // every byte counts, the last ones too
        file[i] ^= 0x80;
        assert(!Find(KeyOf(file.data(), 21), out.data(), 64));
        file[i] ^= 0x80;
    }
    file[20] = 0;
    assert(KeyOf(file.data(), 21) < KeyOf(file.data(), 20) || KeyOf(file.data(), 20) < KeyOf(file.data(), 21));
    std::vector<std::uint8_t> big(kMaxBytes, 1);
    Keep(KeyOf(file.data(), 3), big.data(), big.size()); // fills the cache: the others go
    assert(Get().sheets.size() == 1 && Get().bytes == kMaxBytes && !Find(key, out.data(), 64));
    Enable(false);
    assert(Get().sheets.empty() && Get().bytes == 0 && !Get().enabled);
    std::puts("sprite sheet cache: ok");
}
