#!/usr/bin/env python3
"""Exercise the actual patched resolver using the pinned engine checkout.
Run: python3 tests/origins-sfx-extension.py
Requires a C++17 host compiler and git submodules initialized.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / "external/RSDKv5-Decompilation-Plus/RSDKv5/RSDK/Plus/PlusAudio.cpp"
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    rel = Path("RSDKv5/RSDK/Plus/PlusAudio.cpp")
    target = tmp / rel
    target.parent.mkdir(parents=True)
    target.write_bytes(src.read_bytes())
    subprocess.run(["patch", "-p1", "--batch", "--fuzz=0", "-i",
                    str(root / "patches/origins-sfx-extension.patch")],
                   cwd=tmp, check=True)
    patched = target.read_text()
    start = patched.index("bool32 RSDK::Plus::ResolveLegacySfx(")
    end = patched.index("bool32 RSDK::Plus::ResolveLegacyMusic(", start)
    resolver = patched[start:end]
    harness = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cctype>
#include <string>
#include <map>
#include <set>
using bool32 = bool;
using int32 = int;
namespace RSDK { namespace Plus {
enum { DATAFILE_SOURCE_NONE, DATAFILE_SOURCE_GAME, DATAFILE_SOURCE_AUDIO };
struct RetroGame {
    struct Pack { std::string path = "origins-audio.rsdk"; } originsAudio;
    bool ready = true;
    bool HasOriginsAudio() const { return ready; }
};
RetroGame active;
struct State { bool audioPackRetired = false; } plus;
std::map<std::string,int> sources;
std::set<std::string> origins;
std::string gameId = "sonic2";
const std::string &CurrentGameId() { return gameId; }
int StandInGame() { return gameId == "sonic2"; }
const RetroGame *FindRetroGame(const std::string &) { return &active; }
bool SameName(const std::string &a, const char *b) {
    if (a.size() != std::strlen(b)) return false;
    for (size_t i=0; i<a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    return true;
}
bool CopyOut(const std::string &s, char *out, int size) {
    if (size <= 0 || s.size() >= static_cast<size_t>(size)) return false;
    std::memcpy(out,s.c_str(),s.size()+1); return true;
}
int FindDataFileSource(const char *p) {
    auto it=sources.find(p); return it==sources.end()?DATAFILE_SOURCE_NONE:it->second;
}
bool PackContains(const std::string &, const std::string &p) { return origins.count(p); }
void PrintLog(int, const char *, ...) {}
enum { PRINT_NORMAL };
void LogStandIn(const char *, const std::string &, const std::string &) {}
struct SfxStandIn { const char *retro; const char *mania; };
const SfxStandIn kSfxStandIns[] = {{"Global/HammerJump.ogg","Global/Jump.wav"}};
bool32 ResolveLegacySfx(const char *, char *, int32);
}}
'''
    cases = r'''
int main() {
    using namespace RSDK::Plus;
    const std::string wav = "Data/SoundFX/Global/Jump.wav";
    const std::string ogg = "Data/SoundFX/Global/Jump.ogg";
    char out[64] = {};
    sources[wav] = DATAFILE_SOURCE_GAME; origins.insert(wav);
    assert(ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    assert(std::string(out) == "Global/Jump.wav");
    assert(ResolveLegacySfx("Global/Jump.OGG", out, sizeof(out)));
    sources[ogg] = DATAFILE_SOURCE_GAME;
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    sources.erase(ogg);
    assert(!ResolveLegacySfx("Global/Jump.wav", out, sizeof(out)));
    assert(!ResolveLegacySfx("Global/Missing.ogg", out, sizeof(out)));
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, 3));
    plus.audioPackRetired = true;
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    plus.audioPackRetired = false;
    active.ready = false;
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    active.ready = true;
    origins.clear();
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    origins.insert(wav); sources[wav] = DATAFILE_SOURCE_AUDIO;
    assert(!ResolveLegacySfx("Global/Jump.ogg", out, sizeof(out)));
    assert(ResolveLegacySfx("Global/HammerJump.ogg", out, sizeof(out)));
    gameId = "mania";
    assert(!ResolveLegacySfx("Global/HammerJump.ogg", out, sizeof(out)));
}
'''
    test = tmp / "test.cpp"
    test.write_text(harness + resolver + cases)
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Wpedantic",
                    str(test), "-o", str(tmp / "test")], check=True)
    subprocess.run([str(tmp / "test")], check=True)
    print("Origins SFX extension resolver tests passed")
