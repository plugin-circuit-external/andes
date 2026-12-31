/*
    Andes' editor as ui.wasm.

    The original editor runs on the original's processor, which never plays here. The kit's bridge carries the parameters and states;
    the keys played in the editor go to the module, and those the module holds come back, see sync.h.

    The exports at the end are called from webclap-ui.js.
*/

#include <emscripten.h>

#include <wclap_juce/editor.h>
#include <wclap_juce/editor_bridge.h>

#include "../Source/PluginEditor.h"
#include "WebFonts.h"
#include "sync.h"

#include <bitset>

EM_JS (void, wclap_js_send, (const void* data, int size), {
    const host = Module["webclapHost"];
    if (host && host.send) host.send (HEAPU8.slice (data, data + size));
});

namespace
{
void sendToHost (const void* data, size_t size) { wclap_js_send (data, (int) size); }

struct App final : private juce::MidiKeyboardState::Listener
{
    App()
    {
        bridge.onPluginFrame = [this] (juce::uint8 type, const juce::uint8* payload, size_t size) { receiveFrame (type, payload, size); };
        bridge.onRemoteState = [this] { seed = processor.noise.getSeed(); };
        bridge.sendHello();
    }

    void createEditor()
    {
        editor.reset (static_cast<AndesAudioProcessorEditor*> (processor.createEditorIfNeeded()));
        editor->keyboardState.addListener (this);
        editor->setTopLeftPosition (0, 0);
        juce::webclap::setDesktop (editor->getWidth(), editor->getHeight(), pixelRatio);
        editor->addToDesktop (0);
        editor->setVisible (true);
        bridge.sendResize (editor->getWidth(), editor->getHeight());
        showHeld();
    }

    /** "Randomize" only changes the editor's processor. */
    void sendSeed()
    {
        if (const auto now = processor.noise.getSeed(); now != seed)
        {
            seed = now;
            bridge.sendPluginFrame (andes_sync::kSeed, &seed, sizeof (seed));
        }
    }

    juce::ScopedJuceInitialiser_GUI juce;
    AndesAudioProcessor processor;
    juce::webclap::ProcessorBridge bridge { processor, sendToHost };
    std::unique_ptr<AndesAudioProcessorEditor> editor;
    static inline double pixelRatio = 1.0;
    double startTime = -1.0;

private:
    void receiveFrame (juce::uint8 type, const juce::uint8* payload, size_t size)
    {
        if (type != andes_sync::kHeld || size != sizeof (held))
            return;

        std::memcpy (&held, payload, sizeof (held));
        showHeld();
    }

    /** Shows the module's keys, except those that are played here: what the module says about them is older. */
    void showHeld()
    {
        if (editor == nullptr)
            return;

        const juce::ScopedValueSetter<bool> setter (showing, true);
        auto& keys = editor->keyboardState;
        for (int note = 0; note < 128; ++note)
        {
            const bool down = (held[(size_t) note / 32] >> (note % 32) & 1u) != 0;
            if (played[(size_t) note] || down == shown[(size_t) note])
                continue;

            shown[(size_t) note] = down;
            if (down)
                keys.noteOn (1, note, 1.0f);
            else
                keys.noteOff (1, note, 0.0f);
        }
    }

    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override
    {
        if (showing)
            return;

        played[(size_t) note] = true;
        bridge.sendMidi (juce::MidiMessage::noteOn (channel, note, velocity));
    }

    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override
    {
        if (showing)
            return;

        played[(size_t) note] = false;
        shown[(size_t) note] = false;
        bridge.sendMidi (juce::MidiMessage::noteOff (channel, note, velocity));
    }

    uint32_t seed = processor.noise.getSeed();
    HeldNotes::Bits held {};
    std::bitset<128> played, shown;
    bool showing = false;
};

App* app = nullptr;
} // namespace

extern "C"
{
EMSCRIPTEN_KEEPALIVE void wclap_ui_set_screen (int width, int height)
{
    juce::webclap::setScreenSize (width, height);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_init (double pixelRatio)
{
    if (app != nullptr)
        return 1;

    App::pixelRatio = pixelRatio;
    juce::webclap::registerFont (WebFonts::DejaVuSans_ttf, (size_t) WebFonts::DejaVuSans_ttfSize, true);
    juce::webclap::setDesktop (16, 16, pixelRatio);
    app = new App();
    return 1;
}

/** Returns the number of dirty rectangles to copy to the canvas. */
EMSCRIPTEN_KEEPALIVE int wclap_ui_frame (double timeMs)
{
    if (app == nullptr)
        return 0;

    if (app->startTime < 0)
        app->startTime = timeMs;

    // Without an answer from the module after a second, it shows the defaults
    if (app->editor == nullptr
        && (app->bridge.getSnapshotsReceived() > 0 || timeMs - app->startTime > 1000.0))
        app->createEditor();

    app->processor.noise.update(); // nothing plays here, the display draws the new gradients
    const auto changed = juce::webclap::tick (timeMs);
    app->sendSeed();
    app->bridge.flush();

    return changed ? (int) juce::webclap::getDirtyRects().size() : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_set_desktop (int width, int height, double pixelRatio)
{
    App::pixelRatio = pixelRatio;

    juce::webclap::setDesktop (width, height, pixelRatio);
}

EMSCRIPTEN_KEEPALIVE const uint8_t* wclap_ui_framebuffer() { return juce::webclap::getFramebuffer(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_width()      { return juce::webclap::getFramebufferWidth(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_height()     { return juce::webclap::getFramebufferHeight(); }

/** x, y, width, height per rectangle, physical pixels. */
EMSCRIPTEN_KEEPALIVE const int* wclap_ui_dirty_rects()
{
    return reinterpret_cast<const int*> (juce::webclap::getDirtyRects().data());
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_mouse (int type, float x, float y, int buttons, int modifiers)
{
    juce::webclap::mouse ((juce::webclap::MouseEventType) type, x, y, buttons, modifiers);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_wheel (float x, float y, float deltaX, float deltaY, int isSmooth, int modifiers)
{
    return juce::webclap::wheel (x, y, deltaX, deltaY, isSmooth != 0, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_key (int isDown, int keyCode, int textCharacter, int modifiers)
{
    return juce::webclap::key (isDown != 0, keyCode, (juce::juce_wchar) textCharacter, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_focus (int hasFocus) { juce::webclap::focus (hasFocus != 0); }

EMSCRIPTEN_KEEPALIVE void wclap_ui_clipboard (const char* utf8)
{
    juce::webclap::setClipboardText (juce::String::fromUTF8 (utf8));
}

/** A protocol frame from the DSP side (relayed by the host). */
EMSCRIPTEN_KEEPALIVE void wclap_ui_receive (const uint8_t* data, int size)
{
    if (app != nullptr)
        app->bridge.receive (data, (size_t) size);
}

/** Parameter list as JSON, for test hosts that have no DSP module to ask. Not part of the protocol. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_describe()
{
    static std::string json;

    if (app == nullptr)
        return "[]";

    juce::Array<juce::var> list;

    for (auto* parameter : app->processor.getParameters())
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", (juce::int64) juce::webclap::ProcessorBridge::clapIdFor (*parameter));
        object->setProperty ("name", parameter->getName (64));
        object->setProperty ("value", parameter->getValue());
        object->setProperty ("text", parameter->getCurrentValueAsText());
        list.add (juce::var (object));
    }

    json = juce::JSON::toString (juce::var (list), true).toStdString();
    return json.c_str();
}

/** Display text for a normalised value, for the same test hosts. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_value_text (uint32_t clapId, double value)
{
    static std::string text;

    if (app == nullptr)
        return "";

    if (auto* parameter = app->bridge.findParameter (clapId))
        text = parameter->getText ((float) value, 32).toStdString();
    else
        text.clear();

    return text.c_str();
}
}
