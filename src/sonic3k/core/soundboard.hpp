// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <initializer_list>

#include "raw_entity.hpp"

namespace s3k_soundboard {

using namespace s3k_raw;

constexpr int kBoardCount = 4, kBoardSounds = 8, kBoardLoops = 0x48, kBoardChecks = 0xc8, kBoardUpdates = 0x1c8, kBoardOn = 0x2c8,
              kBoardChannel = 0x348, kBoardFrames = 0x3c8, kBoardFade = 0x448, kBoardFades = 0x4c8, kBoardMost = 32;

/** What a check says: whether it sounds; if it is to play out once it does not; the sound, and its loop's start. */
struct Sound {
    bool on = false, plays_out = false;
    std::uint16_t sfx = 0;
    std::uint32_t loop = 0;
};

inline void static_load(Static st) {
    std::memset(st.p, 0, 0x548);
    for (int i = 0; i<kBoardMost; ++i) st.u16(kBoardSounds+2*i) = 0xffff;
}

inline void stage_load(Static st) {
    st.u8(2) = 1;
    st.i32(kBoardCount) = 0;
    for (int i = 0; i<kBoardMost; ++i) {
        st.u16(kBoardSounds+2*i) = 0;
        for (const int off : {kBoardLoops, kBoardOn, kBoardChannel, kBoardFrames}) st.i32(off+4*i) = 0;
        for (const int off : {kBoardChecks, kBoardUpdates}) st.u64(off+8*i) = 0;
    }
}

template <class W> inline int add(Static st, std::uint64_t check, std::uint64_t update, W& w) {
    const int i = st.i32(kBoardCount);
    if (i>=kBoardMost) return -1;
    st.u64(kBoardChecks+8*i) = check;
    st.u64(kBoardUpdates+8*i) = update;
    st.i32(kBoardFades+4*i) = 0;
    st.i32(kBoardCount) += 1;
    w.stop(st.u16(kBoardSounds+2*i));
    return i;
}

/** @p check gives a check's Sound, @p update runs an update for the sound's number. */
template <class W, class C, class U> inline void static_update(Static st, W& w, C check, U update) {
    const int count = st.i32(kBoardCount)<kBoardMost-1 ? st.i32(kBoardCount) : kBoardMost-1;
    for (int i = 0; i<count; ++i) {
        const std::uint64_t asks = st.u64(kBoardChecks+8*i), runs = st.u64(kBoardUpdates+8*i);
        const Sound s = asks!=0 ? check(asks) : Sound{};
        auto on = st.i32(kBoardOn+4*i), frames = st.i32(kBoardFrames+4*i), fade = st.i32(kBoardFade+4*i);
        const std::int32_t fades = st.i32(kBoardFades+4*i);
        if (s.on) {
            fade = 0;
            if (on==0) {
                st.i32(kBoardChannel+4*i) = w.play_loop(s.sfx, static_cast<std::uint16_t>(s.loop));   // its lower half only, as in the original
                on = 1;
                frames = 0;
            }
            if (fades>0) w.set_channel(st.i32(kBoardChannel+4*i), 1.0f, 0.0f, 1.0f);
            if (runs!=0) {
                update(runs, i);
                frames += 1;
            }
        } else if (on==1) {
            fade = 0;
            if (fades==0&&s.sfx!=0) {
                if (s.plays_out) w.play(s.sfx);
                else w.stop(s.sfx);
            }
            on = 0;
            frames = 0;
        } else if (fades>0&&st.i32(kBoardChannel+4*i)>0) {
            if (fade<fades) {
                w.set_channel(st.i32(kBoardChannel+4*i), 1.0f-static_cast<float>(fade)/static_cast<float>(fades), 0.0f, 1.0f);
                fade += 1;
            } else {
                w.stop(s.sfx);
            }
        }
        if (w.scene_state()==3) w.stop(s.sfx);
    }
}

}  // namespace s3k_soundboard
