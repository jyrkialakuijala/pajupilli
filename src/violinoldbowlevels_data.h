// The violin's bow-evening table as it was before the viola's fixes reached it (PJ_VIOLIN_OLD=1: src/bass.cc),
// a copy of what tools/bowlevels.py -violin -emit wrote then: each bowed note of the violin against its
// neighbours (dB; MIDI 55 .. 105), for the player to even out with the bow.
#pragma once
namespace pajupilli {
constexpr int kViolinOldBowLevelLo = 55;
constexpr float kViolinOldBowLevels[] = {
    1.3f, -2.6f, -2.5f, -0.1f, 0.4f, 7.1f, 5.4f, -2.1f, -1.2f, 1.0f, 2.1f, 0.0f,
    -2.4f, 0.0f, -2.1f, 2.1f, -0.0f, 6.4f, 0.6f, -4.8f, -2.8f, 0.0f, 5.5f, 2.6f,
    -2.0f, 0.0f, 0.6f, -1.5f, -2.2f, -0.6f, 0.0f, 0.0f, 2.6f, 2.4f, 7.9f, 0.0f,
    -1.2f, 0.2f, 1.0f, -1.5f, -2.9f, -3.4f, 2.3f, 2.6f, 4.0f, -2.6f, -14.8f, -4.5f,
    3.2f, 3.6f, -1.0f,
};
constexpr int kViolinOldBowLevelN = int(sizeof kViolinOldBowLevels / sizeof kViolinOldBowLevels[0]);
}  // namespace pajupilli
