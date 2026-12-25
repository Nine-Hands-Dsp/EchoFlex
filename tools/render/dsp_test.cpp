// Controles du son d'Echoflex (hors DAW) : direct intact, bypass transparent, mode Split, stabilite, retour sans fantome.
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
using namespace juce;
static void setP (EchoflexAudioProcessor& p, const char* id, float v)
{ auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static int fails = 0;
static void check (bool ok, const char* what) { std::cout << (ok ? "OK   " : "ECHEC ") << what << std::endl; if (! ok) ++fails; }
int main()
{
    ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0; const int bs = 256;
    auto run = [&] (EchoflexAudioProcessor& p, int blocks, float amp, float* maxL, float* maxR, double* errL, bool* nan)
    {
        AudioBuffer<float> b (2, bs); MidiBuffer m; Random r (1);
        *maxL = *maxR = 0; *errL = 0; *nan = false;
        for (int k = 0; k < blocks; ++k)
        {
            float in[bs];
            for (int i = 0; i < bs; ++i) { in[i] = amp * std::sin ((float) (k * bs + i) * 0.031f); b.setSample (0, i, in[i]); b.setSample (1, i, in[i]); }
            p.processBlock (b, m);
            for (int i = 0; i < bs; ++i)
            {
                const float l = b.getSample (0, i), rr = b.getSample (1, i);
                if (! std::isfinite (l) || ! std::isfinite (rr)) *nan = true;
                *maxL = jmax (*maxL, std::abs (l)); *maxR = jmax (*maxR, std::abs (rr));
                *errL = jmax (*errL, (double) std::abs (l - in[i]));
            }
        }
    };
    float mL, mR; double e; bool nan;
    {   // bypass (true) : sortie = entree exacte, meme signal chaud
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "active", 0.0f); run (p, 200, 2.0f, &mL, &mR, &e, &nan);
        check (e < 1.0e-6 && ! nan, "bypass : sortie identique a l'entree (signal a +6 dB)");
    }
    {   // effet actif, VOLUME 0 : le direct passe sans limitation
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "volume", 0.0f); run (p, 200, 2.0f, &mL, &mR, &e, &nan);
        check (e < 1.0e-4 && ! nan, "effet actif, echo a zero : direct intact (+6 dB)");
    }
    {   // Split : gauche = direct exact, droite = echo
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "channels", 2.0f); run (p, 400, 0.5f, &mL, &mR, &e, &nan);
        check (e < 1.0e-6 && mR > 0.05f && ! nan, "Split : direct a gauche, echo a droite");
    }
    {   // auto-oscillation : stable, borne, sans NaN
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "sustain", 10.0f); setP (p, "volume", 10.0f); setP (p, "ageOn", 1.0f); setP (p, "age", 10.0f);
        run (p, 1900, 0.5f, &mL, &mR, &e, &nan);
        check (! nan && mL < 1.6f, "SUSTAIN 10, AGE 10, 10 s : stable et borne");
        // true bypass puis retour : la bande s'est videe
        setP (p, "active", 0.0f); AudioBuffer<float> b (2, bs); MidiBuffer m;
        for (int k = 0; k < 400; ++k) { b.clear(); p.processBlock (b, m); }
        setP (p, "active", 1.0f); float mx = 0;
        for (int k = 0; k < 200; ++k) { b.clear(); p.processBlock (b, m); mx = jmax (mx, b.getMagnitude (0, 0, bs)); }
        check (mx < 1.0e-3f, "retour apres true bypass : aucune repetition fantome");
    }
    {   // trails : les repetitions continuent apres la coupure
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "bypassMode", 1.0f); setP (p, "sustain", 6.0f);
        run (p, 200, 0.5f, &mL, &mR, &e, &nan);
        setP (p, "active", 0.0f); AudioBuffer<float> b (2, bs); MidiBuffer m; float mx = 0;
        for (int k = 0; k < 100; ++k) { b.clear(); p.processBlock (b, m); mx = jmax (mx, b.getMagnitude (0, 0, bs)); }
        check (mx > 0.01f, "trails : les repetitions continuent apres la coupure");
    }
    {   // temps CPU (1 minute de son stereo)
        EchoflexAudioProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs);
        setP (p, "channels", 1.0f); setP (p, "ageOn", 1.0f);
        const double t0 = Time::getMillisecondCounterHiRes();
        run (p, (int) (60 * sr / bs), 0.3f, &mL, &mR, &e, &nan);
        const double ms = Time::getMillisecondCounterHiRes() - t0;
        std::cout << "CPU : 60 s de son stereo traites en " << (int) ms << " ms (" << String (ms / 600.0, 2) << " % d'un coeur)" << std::endl;
    }
    std::cout << (fails == 0 ? "Tous les controles passent" : "Des controles echouent") << std::endl;
    return fails;
}
