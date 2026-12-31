/*
    What the engine (module.wasm) and the editor (ui.wasm) tell each other beside parameters, states and played keys. Both hold a
    complete AndesAudioProcessor, but the editor's never plays.

        held   module -> UI   HeldNotes::Bits: the keys the engine holds, when they have changed
        seed   UI -> module   uint32: "Randomize" has chosen another seed
*/

#pragma once

#include "../Source/PluginProcessor.h"
#include "held_notes.h"

#include <wclap_juce/protocol.h>

namespace andes_sync
{
constexpr uint8_t kHeld = juce::webclap::protocol::firstPluginType;
constexpr uint8_t kSeed = juce::webclap::protocol::firstPluginType + 1;
} // namespace andes_sync
