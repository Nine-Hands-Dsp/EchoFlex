#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#define private public
#include "PluginProcessor.h"
#include "PluginEditor.h"
#undef private
using namespace juce;
static void setP (EchoflexAudioProcessor& p, const char* id, float v)
{ auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const String dir = argv[1];
    EchoflexAudioProcessor p;
    p.setPlayConfigDetails (2, 2, 48000, 256); p.prepareToPlay (48000, 256);
    std::unique_ptr<AudioProcessorEditor> base (p.createEditor());
    auto* ed = dynamic_cast<EchoflexAudioProcessorEditor*> (base.get());
    const int H = argc > 2 ? String (argv[2]).getIntValue() : 958;
    ed->setScaledHeight (H);
    ed->stopTimer();
    ed->forceRenderScale (2.0f);
    ed->resizeSettle = 0;
    auto shot = [&] (const String& name)
    {
        ed->lastStatus = ed->buildStatusLine(); ed->lastPreset = ed->buildPresetLine();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        File f (dir + "/" + name); f.deleteFile();
        FileOutputStream os (f); PNGImageFormat png; png.writeImageToStream (img, os);
        std::cout << name << " " << img.getWidth() << "x" << img.getHeight() << std::endl;
    };
    auto reset = [&]
    {
        p.applyFactoryPreset (0); p.delayMsDisplay = EchoflexAudioProcessor::knobToMs (5.0f); p.ageEdit = false;
        ed->ledLevel = 1.0f; ed->footswitch.ledLevel = 1.0f; ed->ageLedLevel = 0.0f; ed->syncLedLevel = 0.0f; ed->tapFlash = 0.0f;
        ed->statusAlpha = 0.0f; ed->presetAlpha = 1.0f; ed->lastChanged = -1; ed->echoGlow = 0.0f; ed->ledFlicker = 1.0f;
    };
    reset(); shot ("ech_main.png");
    ed->ledLevel = 0.0f; ed->footswitch.ledLevel = 0.0f; setP (p, "active", 0.0f); shot ("ech_bypass.png");
    reset(); setP (p, "ageOn", 1.0f); ed->ageLedLevel = 1.0f; shot ("ech_age.png");
    reset(); p.ageEdit = true; setP (p, "ageOn", 1.0f); ed->ageLedLevel = 1.0f; ed->statusAlpha = 1.0f; ed->presetAlpha = 0.0f; shot ("ech_ageedit.png");
    reset(); ed->lastChanged = 0; ed->statusAlpha = 1.0f; ed->presetAlpha = 0.0f; shot ("ech_statusline.png");
    reset(); p.hostBpm = 120.0f; setP (p, "syncDiv", 4.0f); setP (p, "delay", EchoflexAudioProcessor::knobForSyncDiv (4)); setP (p, "timeSrc", 2.0f);
    p.delayMsDisplay = 375.0f; ed->syncLedLevel = 1.0f; ed->lastChanged = 7; ed->statusAlpha = 1.0f; ed->presetAlpha = 0.0f; shot ("ech_sync.png");
    reset(); setP (p, "tapMs", 420.0f); setP (p, "timeSrc", 1.0f); ed->tapFlash = 1.0f; ed->lastChanged = 8; ed->statusAlpha = 1.0f; ed->presetAlpha = 0.0f; shot ("ech_tap.png");
    reset(); setP (p, "delay", 7.0f); setP (p, "sustain", 3.0f); p.currentPreset = -1; shot ("ech_edited.png");
    for (int i = 0; i < EchoflexAudioProcessor::getNumFactoryPresets(); ++i)
    {
        reset(); p.applyFactoryPreset (i); const auto& fp = EchoflexAudioProcessor::getFactoryPreset (i);
        ed->ageLedLevel = fp.ageOn ? 1.0f : 0.0f; shot ("ech_preset" + String (i + 1) + ".png");
    }
    // anti-scintillement : la zone des potards / LED doit etre identique quel que soit l'etat de la ligne d'etat
    {
        reset();
        auto zone = [&] (float sa, float pa)
        {
            ed->statusAlpha = sa; ed->presetAlpha = pa; ed->lastChanged = 0;
            ed->lastStatus = ed->buildStatusLine(); ed->lastPreset = ed->buildPresetLine();
            return ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        };
        auto a = zone (0.0f, 1.0f), b = zone (0.3f, 0.0f), c = zone (1.0f, 0.0f);
        auto bar = ed->scaled (layout::presetRect.expanded (4.0f));
        int diff = 0;
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (! bar.contains (x, y))
                    if (a.getPixelAt (x, y) != b.getPixelAt (x, y) || a.getPixelAt (x, y) != c.getPixelAt (x, y)) ++diff;
        std::cout << "pixels changes hors barre selon la ligne d'etat : " << diff << std::endl;
        // apres un changement de preset : nom, pas d'etoile, pas de ligne d'etat
        ed->statusAlpha = 0.0f; ed->presetAlpha = 1.0f;
        p.applyFactoryPreset (4); ed->timerCallback();
        std::cout << "apres preset : '" << ed->buildPresetLine() << "' status=" << ed->statusAlpha << std::endl;
        setP (p, "sustain", 7.3f); ed->timerCallback();
        std::cout << "apres reglage : '" << ed->buildPresetLine() << "' status=" << ed->statusAlpha << " '" << ed->buildStatusLine() << "'" << std::endl;
    }
    return 0;
}
