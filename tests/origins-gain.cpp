#include "OriginsGain.hpp"
#include <cassert>
#include <cmath>
#include <vector>

using namespace SWMOriginsGain;
int main()
{
    const unsigned char music[] = {0, 0x57, 2, 0, 23, 0, 0x44, 4, 0x3f, 0x80, 0, 0};
    const unsigned char waterfall[] = {0, 0x4f, 5, 0, 1, 0, 0x39, 0, 0, 0x57, 2, 0, 52};
    const unsigned char jump[] = {0, 0x57, 2, 0, 71};
    const unsigned char boost[] = {0, 0x57, 2, 0, 181};
    const unsigned char mute[] = {0, 0x57, 2, 0, 0};
    const unsigned char random[] = {0, 0x59, 4, 0, 50, 0, 10};
    assert(Cue(music, sizeof(music), 1.f) == 2300);
    assert(Cue(waterfall, sizeof(waterfall), 0.81f) == 4212);
    assert(Cue(jump, sizeof(jump), 0.81f) == 5751);
    assert(Cue(boost, sizeof(boost), 0.81f) == 14661);
    assert(Cue(mute, sizeof(mute), 1.f) == 0);
    assert(Cue(music, sizeof(music) - 1, 1.f) == Unknown);
    assert(Cue(random, sizeof(random), 1.f) == Unknown);
    assert(Cue(music, sizeof(music), -1.f) == Unknown);
    std::vector<unsigned char> hca = {'H','C','A',0,1,2,3,4};
    float gain = 0.5f;
    assert(!Read(hca.data(), hca.size(), gain) && gain == 0.5f);
    Append(hca, 4212);
    assert(Read(hca.data(), hca.size(), gain) && std::abs(gain - 0.4212f) < 0.00001f);
    hca.back() = 0xff;
    assert(!Read(hca.data(), hca.size(), gain));
    const auto size = hca.size();
    Append(hca, Unknown);
    assert(hca.size() == size);
    // The mixer's sum for a file that sounds on the left only (Origins' ring):
    // the same loudness on either side, nothing on the other one.
    const float left = 0.067f, right = 0.f;
    const auto mix = [&](float pan, bool rightSpeaker) {
        const float volL = pan < 0.f ? 1.f : 1.f - pan, volR = pan < 0.f ? 1.f + pan : 1.f;
        const PanFold fold = Fold(pan);
        return rightSpeaker ? right * volR + left * fold.leftToRight : left * volL + right * fold.rightToLeft;
    };
    assert(mix(1.f, true) == left && mix(1.f, false) == 0.f);
    assert(mix(-1.f, false) == left && mix(-1.f, true) == 0.f);
    assert(mix(0.f, false) == left && mix(0.f, true) == right); // centred: as it was
    assert(Fold(-0.5f).rightToLeft == 0.5f && Fold(-0.5f).leftToRight == 0.f);
}
