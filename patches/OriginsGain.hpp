#ifndef SWM_ORIGINS_GAIN_HPP
#define SWM_ORIGINS_GAIN_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Experimental interpretation of the CRIWARE compact parameter-0 command
// observed in Sonic Origins. The actual runtime transfer curve remains to be
// confirmed. No assumptions about other commands, randomisation or AISACs.
namespace SWMOriginsGain
{
constexpr std::uint32_t Unknown = 0xffffffffu;
constexpr std::uint32_t Scale = 10000;
constexpr std::uint32_t MaxCode = 25 * Scale;
constexpr unsigned char Magic[8] = {'S','W','M','G','A','I','N','1'};

inline std::uint32_t Cue(const unsigned char *data, std::size_t size, float sheet)
{
    if (!std::isfinite(sheet) || sheet < 0.f || sheet > 5.f)
        return Unknown;
    unsigned raw = 0;
    bool found = false;
    for (std::size_t pos = 0; pos < size;) {
        if (size - pos < 3)
            return Unknown;
        const unsigned command = (unsigned(data[pos]) << 8) | data[pos + 1];
        const unsigned bytes = data[pos + 2];
        pos += 3;
        if (bytes > size - pos)
            return Unknown;
        if (command == 0x0057) {
            if (bytes != 2 || found)
                return Unknown;
            raw = (unsigned(data[pos]) << 8) | data[pos + 1];
            if (raw > 500)
                return Unknown;
            found = true;
        }
        // A randomized gain cannot be represented by one static factor.
        if (command == 0x0058 || command == 0x0059)
            return Unknown;
        pos += bytes;
    }
    // Preserve the old mixer gain for unrecognized/missing volume commands.
    return found ? static_cast<std::uint32_t>(sheet * raw * 100.f + 0.5f) : Unknown;
}

// Add metadata after the HCA payload, rather than altering its codec header
// or encrypted blocks. Older decoders ignore trailing bytes.
inline void Append(std::vector<unsigned char> &data, std::uint32_t code)
{
    if (code > MaxCode)
        return;
    data.insert(data.end(), Magic, Magic + sizeof(Magic));
    for (unsigned i = 0; i < 4; ++i)
        data.push_back(static_cast<unsigned char>(code >> (8 * i)));
}

inline bool Read(const unsigned char *data, std::size_t size, float &gain)
{
    constexpr std::size_t footer = sizeof(Magic) + 4;
    if (!data || size < footer || std::memcmp(data + size - footer, Magic, sizeof(Magic)) != 0)
        return false;
    std::uint32_t code = 0;
    for (unsigned i = 0; i < 4; ++i)
        code |= std::uint32_t(data[size - 4 + i]) << (8 * i);
    if (code > MaxCode)
        return false;
    gain = static_cast<float>(code) / Scale;
    return true;
}

// How much of a stereo effect's far side the near speaker gets on top of its
// own. The games pan every other ring hard right, but Origins' ring files
// sound on the left only: turning just the left side down would mute them. As
// in a mono effect, all of the sound moves to the side it is panned to.
struct PanFold {
    float rightToLeft, leftToRight;
};
inline PanFold Fold(float pan)
{
    return { pan < 0.f ? -pan : 0.f, pan > 0.f ? pan : 0.f };
}
}
#endif
