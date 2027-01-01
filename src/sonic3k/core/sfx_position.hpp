// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <cstdint>

namespace s3k_sfx_position {

struct Heard {
    float volume = 0, pan = 0;
};

namespace detail {
/** the distance in whole pixels, rounded, of the 16.16 positions. */
inline std::int32_t distance(std::int32_t x, std::int32_t y, std::int32_t x2, std::int32_t y2) {
    const auto apart = [](std::int32_t a, std::int32_t b) {
        const std::int64_t d = static_cast<std::int64_t>(a)-b;
        return static_cast<std::uint32_t>((d<0 ? -d : d) >> 16);
    };
    const std::uint32_t dx = apart(x, x2), dy = apart(y, y2);
    std::uint32_t rest = dx*dx+dy*dy, root = 0;
    for (std::uint32_t bit = 0x40000000; bit!=0; bit >>= 2) {
        const std::uint32_t with = root+bit;
        root >>= 1;
        if (rest>=with) rest -= with, root += bit;
    }
    return static_cast<std::int32_t>(rest>root ? root+1 : root);
}
}  // namespace detail

/** The sound at @p x, @p y (16.16) heard on the screen at @p screen_x, @p screen_y whose middle is @p center_x,
 * @p center_y (all whole pixels): silent from 640 px on, all to one side from the screen's edge on. */
inline Heard place(std::int32_t x, std::int32_t y, std::int32_t screen_x, std::int32_t screen_y, std::int32_t center_x, std::int32_t center_y) {
    const std::int32_t middle_x = (screen_x+center_x)*0x10000, middle_y = (screen_y+center_y)*0x10000, half = center_x*0x10000;
    const std::int32_t away = detail::distance(x, y, middle_x, middle_y);
    Heard h;
    // The product is rounded to a float before the subtraction, as in the original: some compilers fuse the two, which
    // leaves a little below 0 at 640 px.
    const float quieter = static_cast<float>(static_cast<double>(away<640 ? away : 640)*0.0015625f);
    h.volume = 1.0f-quieter;
    if (x<=middle_x-half) {
        h.pan = -1.0f;
    } else if (x>=middle_x+half) {
        h.pan = 1.0f;
    } else {
        const float part = static_cast<float>((x-middle_x) >> 16)/static_cast<float>(center_x);
        h.pan = part*(part<0 ? -part : part);
    }
    if (h.volume<=0.001f) h.pan *= h.volume;
    return h;
}

}  // namespace s3k_sfx_position
