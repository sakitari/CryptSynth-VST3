#include "PluginProcessor.h"
#include "CryptUI.h"
#include "CryptDSP.h"

using namespace juce;

namespace
{
constexpr float twoPi = MathConstants<float>::twoPi;

inline float polyBlep (float t, float dt)
{
    if (t < dt)         { t /= dt;               return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt)  { t = (t - 1.0f) / dt;   return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float pulse (float p, float dt, float width)
{
    float v = p < width ? 1.0f : -1.0f;
    v += polyBlep (p, dt);
    float q = p - width; if (q < 0.0f) q += 1.0f;
    v -= polyBlep (q, dt);
    return v;
}

// 0 Saw, 1 Square, 2 Triangle, 3 Organ, 4 Pulse 25%
inline float osc (int type, float p, float dt)
{
    dt = jmin (dt, 0.45f);
    switch (type)
    {
        case 0:  return 2.0f * p - 1.0f - polyBlep (p, dt);
        case 1:  return pulse (p, dt, 0.5f);
        case 2:  return 4.0f * std::abs (p - 0.5f) - 1.0f;
        case 3:  // органные регистры 16' 8' 5⅓' 4' 2⅔' 2'
        {
            const float a = twoPi * p;
            return (std::sin (a * 0.5f) * 0.6f + std::sin (a) + std::sin (a * 2.0f) * 0.8f
                    + std::sin (a * 3.0f) * 0.5f + std::sin (a * 4.0f) * 0.4f + std::sin (a * 6.0f) * 0.25f) * 0.22f;
        }
        default: return pulse (p, dt, 0.25f);
    }
}

struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { "Dungeon Strings", {} }, // значения по умолчанию
        { "Choir of the Crypt", { {"w1",0}, {"w2",4}, {"unison",4}, {"choir",0.85f}, {"vowel",0.6f}, {"atk",1.8f},
                                  {"rel",3.5f}, {"cutoff",3500}, {"revMix",0.55f}, {"hiss",0.2f} } },
        { "Frozen Organ",      { {"w1",3}, {"w2",3}, {"oct2",1}, {"lvl2",0.5f}, {"unison",1}, {"sub",0.4f}, {"cutoff",6500},
                                 {"atk",0.01f}, {"dec",0.1f}, {"sus",1}, {"rel",0.35f}, {"bits",12}, {"rate",2}, {"revMix",0.35f}, {"wobDepth",3} } },
        { "Black Metal Wall",  { {"w1",0}, {"w2",0}, {"det2",14}, {"unison",5}, {"spread",35}, {"sub",0.5f}, {"cutoff",1800},
                                 {"res",0.3f}, {"fenv",0.2f}, {"drive",0.8f}, {"distType",2}, {"distTone",7000}, {"bits",9}, {"rate",5}, {"hiss",0.35f},
                                 {"atk",0.05f}, {"rel",1.0f}, {"chorus",0.6f}, {"revMix",0.45f}, {"wobDepth",4} } },
        { "Cold Flute",        { {"w1",2}, {"w2",2}, {"oct2",1}, {"lvl2",0.3f}, {"unison",1}, {"sub",0}, {"atk",0.15f}, {"cutoff",5000},
                                 {"wobDepth",14}, {"wobRate",5.2f}, {"hiss",0.25f}, {"revMix",0.5f}, {"bits",13}, {"rate",2} } },
        { "Lute Pluck",        { {"w1",4}, {"w2",0}, {"lvl2",0.4f}, {"unison",1}, {"sub",0}, {"atk",0.002f}, {"dec",0.6f}, {"sus",0},
                                 {"rel",0.5f}, {"cutoff",1500}, {"fenv",0.6f}, {"wobDepth",2}, {"revMix",0.35f}, {"chorus",0.2f} } },
        { "Tape Ghosts",       { {"w1",2}, {"w2",1}, {"lvl2",0.3f}, {"unison",3}, {"wobDepth",25}, {"wobRate",0.35f}, {"bits",10},
                                 {"rate",4}, {"atk",3.0f}, {"rel",6.0f}, {"revMix",0.7f}, {"revSize",0.95f}, {"hiss",0.4f}, {"cutoff",2200} } },
        { "Castle Horns",      { {"det2",4}, {"unison",2}, {"spread",10}, {"sub",0.2f}, {"cutoff",1400}, {"fenv",0.6f},
                                 {"atk",0.25f}, {"dec",0.5f}, {"sus",0.7f}, {"rel",0.6f}, {"revMix",0.35f} } },
        { "Harpsichord",       { {"w1",4}, {"w2",4}, {"oct2",1}, {"lvl2",0.5f}, {"sub",0}, {"unison",1}, {"atk",0.002f},
                                 {"dec",0.5f}, {"sus",0}, {"rel",0.4f}, {"cutoff",6000}, {"fenv",0.4f}, {"wobDepth",2},
                                 {"chorus",0.15f}, {"revMix",0.3f}, {"bits",13}, {"rate",2} } },
        { "Cathedral Organ",   { {"w1",3}, {"w2",3}, {"oct2",-1}, {"lvl2",0.4f}, {"unison",1}, {"cutoff",7000}, {"fenv",0},
                                 {"atk",0.05f}, {"dec",0.1f}, {"sus",1}, {"rel",0.6f}, {"wobDepth",4}, {"chorus",0.2f},
                                 {"revMix",0.65f}, {"revSize",0.95f}, {"revDamp",0.4f}, {"bits",14}, {"rate",1.5f} } },
        { "Whispering Voices", { {"w1",2}, {"lvl2",0.3f}, {"unison",4}, {"spread",25}, {"choir",1.0f}, {"vowel",0.2f},
                                 {"atk",2.5f}, {"rel",5.0f}, {"cutoff",4000}, {"fenv",0.1f}, {"hiss",0.3f}, {"bits",11},
                                 {"revMix",0.7f}, {"revSize",0.9f} } },
        { "Music Box",         { {"w1",2}, {"w2",2}, {"oct2",2}, {"det2",0}, {"lvl2",0.5f}, {"sub",0}, {"unison",1},
                                 {"atk",0.002f}, {"dec",1.2f}, {"sus",0}, {"rel",1.5f}, {"cutoff",8000}, {"fenv",0},
                                 {"wobDepth",8}, {"wobRate",0.5f}, {"hiss",0.25f}, {"bits",11}, {"chorus",0.1f}, {"revMix",0.6f} } },
        { "Necro Lead",        { {"w1",0}, {"w2",1}, {"det2",9}, {"lvl2",0.5f}, {"unison",2}, {"spread",14}, {"sub",0.2f},
                                 {"cutoff",4500}, {"res",0.25f}, {"fenv",0.35f}, {"atk",0.01f}, {"dec",0.4f}, {"sus",0.7f},
                                 {"rel",0.5f}, {"drive",0.85f}, {"distType",1}, {"distTone",8000}, {"bits",12}, {"rate",2},
                                 {"chorus",0.3f}, {"revMix",0.35f}, {"hiss",0.2f} } },
        { "Iron Fold",         { {"w1",2}, {"w2",2}, {"oct2",1}, {"lvl2",0.4f}, {"unison",1}, {"sub",0.2f}, {"cutoff",7000},
                                 {"atk",0.01f}, {"dec",0.6f}, {"sus",0.6f}, {"rel",0.8f}, {"drive",0.5f}, {"distType",3},
                                 {"distTone",10000}, {"distMix",0.7f}, {"revMix",0.45f}, {"wobDepth",3} } },
        { "Dungeon Drone",     { {"w2",1}, {"oct2",-1}, {"lvl2",0.5f}, {"sub",0.8f}, {"unison",2}, {"spread",12},
                                 {"cutoff",600}, {"res",0.25f}, {"fenv",0.1f}, {"atk",1.5f}, {"sus",1}, {"rel",3.0f},
                                 {"drive",0.3f}, {"wobDepth",10}, {"wobRate",0.3f}, {"revMix",0.3f} } },
    };
    return p;
}
} // namespace

// ---------------------------------------------------------------------------
AudioProcessorValueTreeState::ParameterLayout CryptSynthProcessor::createLayout()
{
    using F = AudioParameterFloat;
    using C = AudioParameterChoice;
    using I = AudioParameterInt;
    using R = NormalisableRange<float>;
    AudioProcessorValueTreeState::ParameterLayout l;

    const StringArray waves { "Saw", "Square", "Triangle", "Organ", "Pulse 25%" };
    auto add = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        l.add (std::make_unique<F> (ParameterID { id, 1 }, name, R (lo, hi, 0.0f, skew), def));
    };

    l.add (std::make_unique<C> (ParameterID { "w1", 1 }, "Osc 1 Wave", waves, 0));
    l.add (std::make_unique<C> (ParameterID { "w2", 1 }, "Osc 2 Wave", waves, 0));
    l.add (std::make_unique<I> (ParameterID { "oct2", 1 }, "Osc 2 Octave", -2, 2, 0));
    add ("det2",   "Osc 2 Detune (cents)", -100.0f, 100.0f, 7.0f);
    add ("lvl2",   "Osc 2 Level", 0.0f, 1.0f, 0.6f);
    add ("sub",    "Sub Level", 0.0f, 1.0f, 0.3f);
    l.add (std::make_unique<I> (ParameterID { "unison", 1 }, "Unison Voices", 1, 5, 3));
    add ("spread", "Unison Spread (cents)", 0.0f, 60.0f, 18.0f);
    add ("width",  "Stereo Width", 0.0f, 1.0f, 0.7f);
    add ("hiss",   "Tape Hiss", 0.0f, 1.0f, 0.15f);

    add ("cutoff", "Filter Cutoff", 40.0f, 18000.0f, 2500.0f, 0.3f);
    add ("res",    "Filter Resonance", 0.0f, 1.0f, 0.15f);
    add ("fenv",   "Filter Env Amount", -1.0f, 1.0f, 0.3f);

    add ("atk",    "Attack",  0.002f, 8.0f, 1.2f, 0.35f);
    add ("dec",    "Decay",   0.01f, 5.0f, 1.0f, 0.4f);
    add ("sus",    "Sustain", 0.0f, 1.0f, 0.8f);
    add ("rel",    "Release", 0.02f, 10.0f, 2.0f, 0.4f);

    add ("choir",  "Choir Amount", 0.0f, 1.0f, 0.0f);
    add ("vowel",  "Choir Vowel (U-O-A)", 0.0f, 1.0f, 0.5f);
    l.add (std::make_unique<C> (ParameterID { "distType", 1 }, "Distortion Type", cdsp::shapeNames(), 0));
    add ("drive",    "Drive", 0.0f, 1.0f, 0.1f);
    add ("distTone", "Distortion Tone (Hz)", 400.0f, 16000.0f, 9000.0f, 0.4f);
    add ("distMix",  "Distortion Mix", 0.0f, 1.0f, 1.0f);
    add ("bits",   "Bit Depth", 4.0f, 16.0f, 12.0f);
    add ("rate",   "Sample Rate Divider", 1.0f, 40.0f, 3.0f, 0.5f);

    add ("wobDepth", "Tape Wobble Depth (cents)", 0.0f, 40.0f, 6.0f);
    add ("wobRate",  "Tape Wobble Rate (Hz)", 0.1f, 8.0f, 0.7f, 0.5f);

    add ("chorus",  "Chorus Mix", 0.0f, 1.0f, 0.35f);
    add ("revMix",  "Reverb Mix", 0.0f, 1.0f, 0.4f);
    add ("revSize", "Reverb Size", 0.0f, 1.0f, 0.8f);
    add ("revDamp", "Reverb Damping", 0.0f, 1.0f, 0.5f);
    add ("master",  "Master", 0.0f, 1.5f, 0.8f);
    return l;
}

CryptSynthProcessor::CryptSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CRYPT", createLayout())
{
}

bool CryptSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void CryptSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = (float) sampleRate;
    for (auto& v : voices) { v.env.setSampleRate (sampleRate); v.active = false; v.fl.reset(); v.fr.reset(); }
    for (auto& f : formants) f.reset();

    maxBlock = jmax (16, samplesPerBlock);
    os.initProcessing ((size_t) maxBlock);
    os.reset();
    setLatencySamples (roundToInt (os.getLatencyInSamples()));
    dcState = { 0.0f, 0.0f }; toneState = { 0.0f, 0.0f };

    dsp::ProcessSpec spec { sampleRate, (uint32) samplesPerBlock, 2 };
    chorus.prepare (spec);
    chorus.reset();
    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

cs::Snap CryptSynthProcessor::readSnap() const
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    cs::Snap s;
    s.w1 = (int) g ("w1");   s.w2 = (int) g ("w2");
    s.oct2 = (int) g ("oct2"); s.unison = jlimit (1, 5, (int) g ("unison"));
    s.det2 = g ("det2");     s.lvl2 = g ("lvl2");   s.sub = g ("sub");
    s.spread = g ("spread"); s.width = g ("width"); s.hiss = g ("hiss");
    s.cutoff = g ("cutoff"); s.res = g ("res");     s.fenv = g ("fenv");
    s.choir = g ("choir");   s.vowel = g ("vowel"); s.drive = g ("drive");
    s.bits = g ("bits");     s.rate = g ("rate");
    s.wobDepth = g ("wobDepth"); s.wobRate = g ("wobRate");
    s.chorus = g ("chorus"); s.revMix = g ("revMix"); s.revSize = g ("revSize");
    s.revDamp = g ("revDamp"); s.master = g ("master");
    s.distType = (int) g ("distType"); s.distTone = g ("distTone"); s.distMix = g ("distMix");
    return s;
}

void CryptSynthProcessor::noteOn (int note, float vel)
{
    cs::Voice* target = nullptr;
    for (auto& v : voices) if (! v.active) { target = &v; break; }
    if (target == nullptr) // воровство самого старого голоса
    {
        target = &voices[0];
        for (auto& v : voices) if (v.age < target->age) target = &v;
    }
    target->active = true;
    target->released = false;
    target->note = note;
    target->vel = vel;
    target->freq = (float) MidiMessage::getMidiNoteInHertz (note);
    target->age = ++ageCounter;
    for (auto& p : target->p1) p = rng.nextFloat();
    for (auto& p : target->p2) p = rng.nextFloat();
    target->pSub = 0.0f;
    target->fl.reset(); target->fr.reset();
    target->env.noteOn();
}

void CryptSynthProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && ! v.released && v.note == note) { v.released = true; v.env.noteOff(); }
}

void CryptSynthProcessor::renderVoice (cs::Voice& v, const cs::Snap& s, float cents, float& oL, float& oR)
{
    oL = oR = 0.0f;
    const float e = v.env.getNextSample();
    if (! v.env.isActive()) { v.active = false; return; }

    const int n = s.unison;
    const float norm = 1.0f / std::sqrt ((float) n);
    const float det2Ratio = std::exp2 ((s.det2 + 1200.0f * (float) s.oct2) / 1200.0f);
    float l = 0.0f, r = 0.0f;

    for (int u = 0; u < n; ++u)
    {
        const float pos = n > 1 ? (2.0f * (float) u / (float) (n - 1) - 1.0f) : 0.0f;
        const float f1 = v.freq * std::exp2 ((cents + pos * s.spread) / 1200.0f);
        const float f2 = f1 * det2Ratio;
        const float d1 = f1 / sr, d2 = f2 / sr;

        float o = osc (s.w1, v.p1[(size_t) u], d1) + s.lvl2 * osc (s.w2, v.p2[(size_t) u], d2);

        v.p1[(size_t) u] += d1; if (v.p1[(size_t) u] >= 1.0f) v.p1[(size_t) u] -= 1.0f;
        v.p2[(size_t) u] += d2; if (v.p2[(size_t) u] >= 1.0f) v.p2[(size_t) u] -= 1.0f;

        const float angle = ((pos * s.width) + 1.0f) * MathConstants<float>::pi * 0.25f;
        l += o * std::cos (angle);
        r += o * std::sin (angle);
    }
    l *= norm * 0.16f; r *= norm * 0.16f;

    // саб-осциллятор, синус на октаву ниже
    const float subF = v.freq * 0.5f * std::exp2 (cents / 1200.0f);
    const float sub = std::sin (twoPi * v.pSub) * s.sub * 0.2f;
    v.pSub += subF / sr; if (v.pSub >= 1.0f) v.pSub -= 1.0f;
    l += sub; r += sub;

    // фильтр, огибающая амплитуды двигает частоту среза
    const float fc = s.cutoff * std::exp2 (s.fenv * e * 5.0f);
    const float q = 0.6f + s.res * s.res * 9.0f;
    v.fl.set (fc, q, sr);
    v.fr.copyCoeffs (v.fl);
    float lpL, bpL, lpR, bpR;
    v.fl.process (l, lpL, bpL);
    v.fr.process (r, lpR, bpR);

    const float gain = e * (0.3f + 0.7f * v.vel);
    oL = lpL * gain;
    oR = lpR * gain;
}

void CryptSynthProcessor::renderRange (AudioBuffer<float>& buf, int start, int end, const cs::Snap& s)
{
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    for (int i = start; i < end; ++i)
    {
        wobPh1 += s.wobRate / sr;          if (wobPh1 >= 1.0f) wobPh1 -= 1.0f;
        wobPh2 += s.wobRate * 0.37f / sr;  if (wobPh2 >= 1.0f) wobPh2 -= 1.0f;
        const float cents = s.wobDepth * (0.7f * std::sin (twoPi * wobPh1) + 0.3f * std::sin (twoPi * wobPh2)) + bendCents;

        float l = 0.0f, r = 0.0f;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            float vl, vr;
            renderVoice (v, s, cents, vl, vr);
            l += vl; r += vr;
        }
        L[i] = l; R[i] = r;
    }
}

void CryptSynthProcessor::distortion (AudioBuffer<float>& buf, const cs::Snap& s)
{
    const float g = std::pow (10.0f, s.drive * 42.0f / 20.0f);   // до +42 дБ перед клиппером
    const float cmp = cdsp::comp (g);
    const float osRate = sr * (float) os.getOversamplingFactor();
    const float toneA = 1.0f - std::exp (-MathConstants<float>::twoPi * jmin (s.distTone, osRate * 0.45f) / osRate);
    const float dcA = 1.0f - std::exp (-MathConstants<float>::twoPi * 15.0f / osRate);
    const float mix = s.distMix;
    const int total = buf.getNumSamples();

    dsp::AudioBlock<float> whole (buf);
    for (int start = 0; start < total; start += maxBlock)
    {
        const int len = jmin (maxBlock, total - start);
        auto sub = whole.getSubBlock ((size_t) start, (size_t) len);
        auto up = os.processSamplesUp (sub);          // дисторшн на 4-кратной частоте: меньше алиасинга
        for (size_t ch = 0; ch < 2; ++ch)
        {
            float* d = up.getChannelPointer (ch);
            float& dc = dcState[ch];
            float& tn = toneState[ch];
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float dry = d[i];
                float wet = cdsp::shape (dry, s.distType, g) * cmp;
                dc += dcA * (wet - dc);
                wet -= dc;                              // убираем постоянную составляющую (после fuzz)
                tn += toneA * (wet - tn);               // тон: срез верхов после дисторшн
                d[i] = dry + (tn - dry) * mix;
            }
        }
        os.processSamplesDown (sub);
    }
}

void CryptSynthProcessor::postFx (AudioBuffer<float>& buf, const cs::Snap& s)
{
    const int n = buf.getNumSamples();
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    // форманты гласных U - O - A
    static const float f1[3] = { 300.0f, 500.0f, 800.0f };
    static const float f2[3] = { 870.0f, 1000.0f, 1200.0f };
    const float vp = jlimit (0.0f, 1.0f, s.vowel) * 2.0f;
    const int seg = jmin (1, (int) vp);
    const float fr = vp - (float) seg;
    const float fa = f1[seg] + (f1[seg + 1] - f1[seg]) * fr;
    const float fb = f2[seg] + (f2[seg + 1] - f2[seg]) * fr;
    formants[0].set (fa, 6.0f, sr); formants[1].set (fb, 6.0f, sr);
    formants[2].copyCoeffs (formants[0]); formants[3].copyCoeffs (formants[1]);

    const float c = s.choir;
    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        if (c > 0.001f)
        {
            float lp, b1, b2, b3, b4;
            formants[0].process (l, lp, b1); formants[1].process (l, lp, b2);
            formants[2].process (r, lp, b3); formants[3].process (r, lp, b4);
            const float fmL = (b1 * formants[0].k + 0.7f * b2 * formants[1].k) * 2.5f;
            const float fmR = (b3 * formants[2].k + 0.7f * b4 * formants[3].k) * 2.5f;
            l = l * (1.0f - c) + fmL * c;
            r = r * (1.0f - c) + fmR * c;
        }
        // шипение ленты
        const float nl = rng.nextFloat() * 2.0f - 1.0f, nr = rng.nextFloat() * 2.0f - 1.0f;
        hissLpL += 0.35f * (nl - hissLpL); hissLpR += 0.35f * (nr - hissLpR);
        L[i] = l + hissLpL * s.hiss * 0.04f;
        R[i] = r + hissLpR * s.hiss * 0.04f;
    }

    distortion (buf, s);

    // bitcrusher
    const float levels = std::exp2 (jlimit (4.0f, 16.0f, s.bits) - 1.0f);
    if (s.bits < 15.9f || s.rate > 1.01f)
    {
        for (int i = 0; i < n; ++i)
        {
            crushCount += 1.0f;
            if (crushCount >= s.rate)
            {
                crushCount -= s.rate;
                heldL = std::round (jlimit (-1.0f, 1.0f, L[i]) * levels) / levels;
                heldR = std::round (jlimit (-1.0f, 1.0f, R[i]) * levels) / levels;
            }
            L[i] = heldL; R[i] = heldR;
        }
    }

    // хорус
    chorus.setRate (0.35f); chorus.setDepth (0.45f); chorus.setCentreDelay (9.0f);
    chorus.setFeedback (0.1f); chorus.setMix (s.chorus * 0.6f);
    if (s.chorus > 0.001f)
    {
        dsp::AudioBlock<float> block (buf);
        dsp::ProcessContextReplacing<float> ctx (block);
        chorus.process (ctx);
    }

    // реверберация
    Reverb::Parameters rp;
    rp.roomSize = 0.5f + 0.5f * s.revSize;
    rp.damping = s.revDamp;
    rp.width = 1.0f;
    rp.wetLevel = s.revMix * 0.6f;
    rp.dryLevel = 1.0f - 0.4f * s.revMix;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (L, R, n);

    const float m = s.master;
    for (int i = 0; i < n; ++i) { L[i] = jlimit (-1.0f, 1.0f, L[i] * m); R[i] = jlimit (-1.0f, 1.0f, R[i] * m); }
}

void CryptSynthProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;

    const auto s = readSnap();

    ADSR::Parameters ap { apvts.getRawParameterValue ("atk")->load(), apvts.getRawParameterValue ("dec")->load(),
                          apvts.getRawParameterValue ("sus")->load(), apvts.getRawParameterValue ("rel")->load() };
    for (auto& v : voices) v.env.setParameters (ap);

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = jlimit (pos, buffer.getNumSamples(), meta.samplePosition);
        renderRange (buffer, pos, at, s);
        pos = at;

        if (msg.isNoteOn())                  noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())            noteOff (msg.getNoteNumber());
        else if (msg.isPitchWheel())         bendCents = (float) (msg.getPitchWheelValue() - 8192) / 8192.0f * 200.0f;
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            for (auto& v : voices) { v.env.reset(); v.active = false; }
    }
    renderRange (buffer, pos, buffer.getNumSamples(), s);
    postFx (buffer, s);
}

AudioProcessorEditor* CryptSynthProcessor::createEditor()
{
    using namespace cui;
    Page page;
    page.rows.push_back ({
        { "OSCILLATORS", { {"w1","OSC 1"}, {"w2","OSC 2"}, {"oct2","OCTAVE"}, {"det2","DETUNE"}, {"lvl2","LEVEL"}, {"sub","SUB"} } },
        { "UNISON",      { {"unison","VOICES"}, {"spread","SPREAD"}, {"width","WIDTH"} } } });
    page.rows.push_back ({
        { "FILTER",   { {"cutoff","CUTOFF"}, {"res","RESO"}, {"fenv","ENV AMT"} } },
        { "ENVELOPE", { {"atk","ATTACK"}, {"dec","DECAY"}, {"sus","SUSTAIN"}, {"rel","RELEASE"} } },
        { "CHOIR",    { {"choir","AMOUNT"}, {"vowel","VOWEL"} } } });
    page.rows.push_back ({
        { "DISTORTION", { {"distType","TYPE"}, {"drive","DRIVE"}, {"distTone","TONE"}, {"distMix","MIX"} } },
        { "GRIT",       { {"bits","BITS"}, {"rate","RATE DIV"}, {"hiss","HISS"} } },
        { "TAPE",       { {"wobDepth","WOBBLE"}, {"wobRate","SPEED"} } } });
    page.rows.push_back ({
        { "SPACE",  { {"chorus","CHORUS"}, {"revMix","REVERB"}, {"revSize","SIZE"}, {"revDamp","DAMP"} } },
        { "OUTPUT", { {"master","MASTER"} } } });

    std::vector<Page> pages;
    pages.push_back (std::move (page));
    return new CryptEditor (*this, apvts, "Crypt Synth", "dungeon synth  -  black metal", std::move (pages));
}

// --- пресеты ---------------------------------------------------------------
void CryptSynthProcessor::setP (const char* id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

int CryptSynthProcessor::getNumPrograms() { return (int) presets().size(); }

const String CryptSynthProcessor::getProgramName (int index)
{
    return (index >= 0 && index < getNumPrograms()) ? String (presets()[(size_t) index].name) : String();
}

void CryptSynthProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& kv : presets()[(size_t) index].values)
        setP (kv.first, kv.second);
}

// --- состояние -------------------------------------------------------------
void CryptSynthProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void CryptSynthProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

#ifndef CRYPT_NO_PLUGIN_FACTORY
#ifndef CRYPT_NO_PLUGIN_FACTORY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CryptSynthProcessor(); }
#endif
#endif
