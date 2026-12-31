// What JuceLibraryCode/JuceHeader.h includes in the WebCLAP build, in place of the Projucer's settings and modules.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#if ! ANDES_HEADLESS
 #include <juce_audio_utils/juce_audio_utils.h>
#endif

using namespace juce;
