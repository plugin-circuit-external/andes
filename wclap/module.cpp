/*
    Andes as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. ANDES_HEADLESS leaves out the editor, which is
    ui.wasm (editor.cpp). sync.h lists what the two tell each other.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include <cstring>
#include <optional>

namespace
{
struct Page final : wclap_juce::PageExtension
{
    void opened() override { sent.reset(); }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        const auto held = static_cast<AndesAudioProcessor&> (processor).heldNotes.get();
        if (sent == held)
            return;

        sent = held;
        send (andes_sync::kHeld, held.data(), sizeof (held));
    }

    void receive (juce::AudioProcessor& processor, uint8_t type, const void* payload, size_t size) override
    {
        uint32_t seed;
        if (type != andes_sync::kSeed || size != sizeof (seed))
            return;

        std::memcpy (&seed, payload, sizeof (seed));
        static_cast<AndesAudioProcessor&> (processor).noise.setSeed (seed);
        pageEditedState = true;
    }

private:
    std::optional<HeldNotes::Bits> sent;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, CLAP_PLUGIN_FEATURE_SYNTHESIZER, CLAP_PLUGIN_FEATURE_STEREO, nullptr };

    static const PluginInfo info {
        "net.artfwo.andes-1", // the original has no CLAP, its bundle identifier is net.artfwo.Andes-1
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/artfwo/andes",
        JucePlugin_VersionString,
        "Synthesiser based on Perlin noise",
        features,
        "/ui/index.html",
        500,
        314
    };

    return info;
}
