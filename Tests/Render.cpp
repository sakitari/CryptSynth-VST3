#include "PluginProcessor.h"
#include "DrumsProcessor.h"
#include "CryptUI.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

using namespace juce;

// Рендерит процессор с MIDI-паттерном в wav и печатает пик / наличие NaN
static void render (AudioProcessor& proc, MidiBuffer pattern, double seconds, const File& out, const char* label)
{
    const double sr = 44100.0; const int bs = 512;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);
    const int total = (int) (seconds * sr);
    AudioBuffer<float> all (2, total);
    float peak = 0; bool bad = false; double sumSq = 0;
    for (int pos = 0; pos < total; pos += bs)
    {
        const int n = jmin (bs, total - pos);
        AudioBuffer<float> b (2, bs); b.clear();
        MidiBuffer m;
        for (auto meta : pattern)
            if (meta.samplePosition >= pos && meta.samplePosition < pos + n)
                m.addEvent (meta.getMessage(), meta.samplePosition - pos);
        proc.processBlock (b, m);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float v = b.getSample (c, i);
                if (! std::isfinite (v)) bad = true;
                peak = jmax (peak, std::abs (v)); sumSq += v * v;
                all.setSample (c, pos + i, v);
            }
    }
    printf ("%s: peak=%.3f rms=%.4f nan=%s\n", label, peak, std::sqrt (sumSq / (2.0 * total)), bad ? "YES" : "no");
    out.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (out), sr, 2, 16, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (all, 0, total);
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    File dir (argc > 1 ? argv[1] : ".");
    const double sr = 44100.0;
    auto at = [&] (double beat, double bpm) { return (int) (beat * 60.0 / bpm * sr); };


    // --- снимки интерфейса ---
    {
        auto shot = [&] (AudioProcessor& p, const char* name, int page = -1)
        {
            std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
            if (page >= 0)
                if (auto* ce = dynamic_cast<cui::CryptEditor*> (ed.get())) ce->selectPage (page);
            ed->setSize (ed->getWidth(), ed->getHeight());
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File f = dir.getChildFile (name); f.deleteFile();
            PNGImageFormat png;
            if (auto os = f.createOutputStream()) png.writeImageToStream (img, *os);
            printf ("%s: %dx%d\n", name, ed->getWidth(), ed->getHeight());
        };
        CryptSynthProcessor s; shot (s, "synth_ui.png");
        CryptDrumsProcessor d; shot (d, "drums_ui.png");
        shot (d, "drums_ui_snare.png", 1);
    }

    // --- громкость одиночных ударов по умолчанию ---
    {
        const int notes[] = { 36, 38, 42, 46, 41, 45, 48, 49, 51 };
        const char* names[] = { "kick", "snare", "hatC", "hatO", "tomL", "tomM", "tomH", "crash", "ride" };
        for (int i = 0; i < 9; ++i)
        {
            CryptDrumsProcessor d; MidiBuffer m;
            m.addEvent (MidiMessage::noteOn (1, notes[i], (uint8) 100), 100);
            render (d, m, 1.5, dir.getChildFile ("hit.wav"), names[i]);
        }
    }

    // --- диагностика кика: что даёт пик ---
    {
        auto run = [&] (const char* label, const char* id, float v)
        {
            CryptDrumsProcessor d; MidiBuffer m;
            if (id) d.apvts.getParameter (id)->setValueNotifyingHost (d.apvts.getParameter (id)->convertTo0to1 (v));
            m.addEvent (MidiMessage::noteOn (1, 36, (uint8) 100), 100);
            render (d, m, 1.5, dir.getChildFile ("hit.wav"), label);
        };
        run ("kick revMix=0", "revMix", 0.0f);
        run ("kick loud=0", "loud", 0.0f);
        run ("kick drive=0", "k_drv", 0.0f);
    }

    // --- барабаны: бласт-бит 190 bpm, потом сбивка на томах ---
    {
        CryptDrumsProcessor d;
        const double bpm = 190.0;
        MidiBuffer m;
        for (int bar = 0; bar < 4; ++bar)
            for (int i = 0; i < 16; ++i) // 16-е
            {
                const double b = bar * 4 + i * 0.25;
                const int s = at (b, bpm);
                m.addEvent (MidiMessage::noteOn (1, 36, (uint8) 110), s);       // бочка в каждую 16-ю
                if (i % 4 == 0 || i % 4 == 2) m.addEvent (MidiMessage::noteOn (1, 38, (uint8) 105), s); // малый на 1/8
                m.addEvent (MidiMessage::noteOn (1, i % 8 == 7 ? 46 : 42, (uint8) (i % 2 ? 80 : 100)), s);
                if (i == 0 && bar % 2 == 0) m.addEvent (MidiMessage::noteOn (1, 49, (uint8) 120), s);
            }
        for (int i = 0; i < 4; ++i) // сбивка
        {
            m.addEvent (MidiMessage::noteOn (1, 48, (uint8) 110), at (16 + i * 0.5, bpm));
            m.addEvent (MidiMessage::noteOn (1, 45, (uint8) 110), at (18 + i * 0.5, bpm));
            m.addEvent (MidiMessage::noteOn (1, 41, (uint8) 115), at (20 + i * 0.5, bpm));
        }
        m.addEvent (MidiMessage::noteOn (1, 49, (uint8) 127), at (22, bpm));
        m.addEvent (MidiMessage::noteOn (1, 36, (uint8) 127), at (22, bpm));
        render (d, m, 8.5, dir.getChildFile ("drums_demo.wav"), "drums");
    }

    // --- синт: аккорд Am - F - G - Em пэдом (пресет Dungeon Strings), потом Black Metal Wall ---
    for (int preset = 0; preset < 13; ++preset)
    {
        CryptSynthProcessor s;
        s.setCurrentProgram (preset);
        MidiBuffer m;
        const int chords[4][3] = { {57,60,64}, {53,57,60}, {55,59,62}, {52,55,59} };
        for (int c = 0; c < 4; ++c)
            for (int k = 0; k < 3; ++k)
            {
                m.addEvent (MidiMessage::noteOn (1, chords[c][k], (uint8) 100), (int) (c * 2.0 * sr));
                m.addEvent (MidiMessage::noteOff (1, chords[c][k]), (int) ((c * 2.0 + 1.9) * sr));
            }
        render (s, m, 10.0, dir.getChildFile ("synth_preset_" + String (preset) + ".wav"),
                s.getProgramName (preset).toRawUTF8());
    }
    return 0;
}
