#include "DrumsProcessor.h"
#include "CryptUI.h"
#include "CryptDSP.h"

using namespace juce;
using namespace drm;

namespace
{
constexpr float twoPi = MathConstants<float>::twoPi;

// "металлические" частоты (как у классических драм-машин) для хэтов и тарелок
const float metalFreq[6] = { 263.0f, 400.0f, 421.0f, 474.0f, 587.0f, 845.0f };

float metallic (DrumVoice& v, float scale, float sr)
{
    float sum = 0.0f;
    for (size_t i = 0; i < 6; ++i)
    {
        v.mph[i] += metalFreq[i] * scale / sr;
        if (v.mph[i] >= 1.0f) v.mph[i] -= 1.0f;
        sum += v.mph[i] < 0.5f ? 1.0f : -1.0f;
    }
    return sum / 6.0f;
}

// Описание параметров каждого барабана
struct Def
{
    const char* prefix; const char* name;
    float tuneLo, tuneHi, tuneDef;
    float decLo, decHi, decDef;
    float lvl, pan, tone, drv;
    const char* x1n; float x1Lo, x1Hi, x1Def;
    const char* x2n; float x2Lo, x2Hi, x2Def;
};

const Def defs[NumDrums] = {
    { "k",  "Kick",       30, 100, 52,    0.05f, 1.2f, 0.30f,  1.0f,  0.0f,  0.9f,  0.15f, "Click", 0, 1, 0.6f,      "Punch", 0, 1, 0.6f },
    { "s",  "Snare",      120, 400, 215,  0.05f, 0.7f, 0.22f,  1.0f,  0.0f,  0.9f,  0.20f, "Noise", 0, 1, 0.7f,      "Snap",  0, 1, 0.6f },
    { "hc", "Closed Hat", 0.5f, 2, 1,     0.02f, 0.4f, 0.06f,  0.8f, -0.35f, 1.0f, 0.08f, "Bright", 3000, 12000, 7500, "Metal", 0, 1, 0.7f },
    { "ho", "Open Hat",   0.5f, 2, 1,     0.10f, 1.5f, 0.40f,  0.8f, -0.35f, 1.0f, 0.08f, "Bright", 3000, 12000, 7500, "Metal", 0, 1, 0.7f },
    { "tl", "Tom Low",    60, 200, 95,    0.10f, 1.2f, 0.50f,  1.0f,  0.5f,  0.85f, 0.10f, "Punch", 0, 1, 0.5f,      "Click", 0, 1, 0.3f },
    { "tm", "Tom Mid",    90, 260, 135,   0.10f, 1.2f, 0.45f,  1.0f,  0.2f,  0.85f, 0.10f, "Punch", 0, 1, 0.5f,      "Click", 0, 1, 0.3f },
    { "th", "Tom High",   130, 360, 185,  0.10f, 1.2f, 0.38f,  1.0f, -0.3f,  0.85f, 0.10f, "Punch", 0, 1, 0.5f,      "Click", 0, 1, 0.3f },
    { "cr", "Crash",      0.5f, 2, 1,     0.30f, 5.0f, 2.0f,   0.8f, -0.5f,  1.0f,  0.08f, "Bright", 2000, 10000, 5000, "Metal", 0, 1, 0.45f },
    { "rd", "Ride",       0.5f, 2, 1,     0.30f, 4.0f, 1.4f,   0.7f,  0.55f, 1.0f,  0.08f, "Bright", 2000, 10000, 5000, "Bell",  0, 1, 0.5f },
};

const char* const suffixes[9] = { "lvl", "pan", "tune", "dec", "tone", "drv", "bit", "x1", "x2" };

String pid (int d, int k) { return String (defs[d].prefix) + "_" + suffixes[k]; }

// усиление каждого барабана до общей обработки (подогнано тестом по пиковому уровню)
const float trim[NumDrums] = { 1.25f, 0.75f, 1.8f, 1.8f, 0.95f, 0.95f, 0.95f, 1.05f, 1.05f };

struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

// ключ вида "*_bit" применяется ко всем барабанам сразу
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { "Black Metal Kit", {} },
        { "Raw Blast",   { {"k_tune",60}, {"k_dec",0.15f}, {"k_x1",0.9f}, {"k_drv",0.5f}, {"s_tune",240}, {"s_dec",0.16f},
                           {"s_x1",0.8f}, {"s_drv",0.5f}, {"hc_dec",0.03f}, {"*_bit",10}, {"loud",0.8f}, {"revMix",0.1f}, {"rate",2} } },
        { "Dungeon Room",{ {"k_tune",48}, {"k_dec",0.5f}, {"k_x1",0.3f}, {"s_dec",0.35f}, {"s_x1",0.55f}, {"*_tone",0.7f},
                           {"revMix",0.55f}, {"revSize",0.9f}, {"revDamp",0.6f}, {"loud",0.4f} } },
        { "Tape Demo 94",{ {"*_bit",9}, {"rate",4}, {"*_tone",0.6f}, {"k_x1",0.25f}, {"s_x1",0.5f}, {"*_drv",0.35f},
                           {"revMix",0.25f}, {"cr_x1",3500}, {"rd_x1",3500}, {"hc_x1",4500}, {"ho_x1",4500} } },
        { "Cavern Toms", { {"tl_tune",70}, {"tm_tune",100}, {"th_tune",140}, {"tl_dec",0.9f}, {"tm_dec",0.8f}, {"th_dec",0.7f},
                           {"revMix",0.6f}, {"revSize",0.95f}, {"k_tune",45}, {"k_dec",0.6f} } },
        { "Dry & Dead",  { {"revMix",0}, {"k_dec",0.12f}, {"s_dec",0.1f}, {"hc_dec",0.025f}, {"ho_dec",0.15f},
                           {"cr_dec",0.6f}, {"rd_dec",0.6f}, {"*_drv",0.3f}, {"*_bit",11} } },
        { "Cracked Fuzz",{ {"distType",2}, {"*_drv",0.7f}, {"loud",0.9f}, {"rate",1.5f}, {"revMix",0.15f} } },
    };
    return p;
}
} // namespace

// ---------------------------------------------------------------------------
AudioProcessorValueTreeState::ParameterLayout CryptDrumsProcessor::createLayout()
{
    using F = AudioParameterFloat;
    using R = NormalisableRange<float>;
    AudioProcessorValueTreeState::ParameterLayout l;

    for (int d = 0; d < NumDrums; ++d)
    {
        const auto& df = defs[d];
        auto addF = [&] (int k, const String& label, float lo, float hi, float def, float skew = 1.0f)
        {
            l.add (std::make_unique<F> (ParameterID { pid (d, k), 1 }, String (df.name) + " " + label,
                                        R (lo, hi, 0.0f, skew), def));
        };
        addF (0, "Level", 0.0f, 1.5f, df.lvl);
        addF (1, "Pan", -1.0f, 1.0f, df.pan);
        addF (2, "Tune", df.tuneLo, df.tuneHi, df.tuneDef);
        addF (3, "Decay", df.decLo, df.decHi, df.decDef, 0.5f);
        addF (4, "Tone", 0.0f, 1.0f, df.tone);
        addF (5, "Drive", 0.0f, 1.0f, df.drv);
        addF (6, "Crush Bits", 4.0f, 16.0f, 16.0f);
        addF (7, df.x1n, df.x1Lo, df.x1Hi, df.x1Def);
        addF (8, df.x2n, df.x2Lo, df.x2Hi, df.x2Def);
    }

    auto add = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        l.add (std::make_unique<F> (ParameterID { id, 1 }, name, R (lo, hi, 0.0f, skew), def));
    };
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "distType", 1 }, "Distortion Type", cdsp::shapeNames(), 0));
    add ("rate",    "Sample Rate Divider", 1.0f, 20.0f, 1.0f, 0.5f);
    add ("loud",    "Loudness", 0.0f, 1.0f, 0.25f);
    add ("revMix",  "Room Mix", 0.0f, 1.0f, 0.2f);
    add ("revSize", "Room Size", 0.0f, 1.0f, 0.5f);
    add ("revDamp", "Room Damping", 0.0f, 1.0f, 0.6f);
    add ("width",   "Stereo Width", 0.0f, 1.0f, 0.8f);
    add ("master",  "Master", 0.0f, 1.5f, 1.0f);
    return l;
}

CryptDrumsProcessor::CryptDrumsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CRYPTDRUMS2", createLayout())
{
    for (int d = 0; d < NumDrums; ++d)
        for (int k = 0; k < 9; ++k)
            dp[(size_t) d][(size_t) k] = apvts.getRawParameterValue (pid (d, k));
    pDistType = apvts.getRawParameterValue ("distType");
    pRate = apvts.getRawParameterValue ("rate");
    pLoud = apvts.getRawParameterValue ("loud");
    pRevMix = apvts.getRawParameterValue ("revMix");
    pRevSize = apvts.getRawParameterValue ("revSize");
    pRevDamp = apvts.getRawParameterValue ("revDamp");
    pWidth = apvts.getRawParameterValue ("width");
    pMaster = apvts.getRawParameterValue ("master");
}

bool CryptDrumsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo();
}

void CryptDrumsProcessor::prepareToPlay (double sampleRate, int)
{
    sr = (float) sampleRate;
    for (auto& v : voices) { v.active = false; v.f1.reset(); v.f2.reset(); }
    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

Snap CryptDrumsProcessor::readSnap() const
{
    Snap s;
    for (size_t d = 0; d < (size_t) NumDrums; ++d)
    {
        auto& o = s.d[d];
        const auto& p = dp[d];
        o.lvl = p[0]->load(); o.pan = p[1]->load(); o.tune = p[2]->load(); o.dec = p[3]->load();
        o.tone = p[4]->load(); o.drv = p[5]->load(); o.bit = p[6]->load(); o.x1 = p[7]->load(); o.x2 = p[8]->load();
    }
    s.distType = (int) pDistType->load();
    s.rate = pRate->load(); s.loud = pLoud->load();
    s.revMix = pRevMix->load(); s.revSize = pRevSize->load(); s.revDamp = pRevDamp->load();
    s.width = pWidth->load(); s.master = pMaster->load();
    return s;
}

void CryptDrumsProcessor::prepareDrive (const Snap& s)
{
    for (size_t d = 0; d < (size_t) NumDrums; ++d)
    {
        const float dr = s.d[d].drv;
        driveG[d] = 1.0f + dr * dr * 50.0f;
        driveC[d] = cdsp::comp (driveG[d], 0.4f);
        crushOn[d] = s.d[d].bit < 15.9f;
        crushLevels[d] = std::exp2 (jlimit (4.0f, 16.0f, s.d[d].bit) - 1.0f);
    }
}

// General MIDI раскладка ударных
int CryptDrumsProcessor::noteToDrum (int note)
{
    switch (note)
    {
        case 35: case 36:                       return Kick;
        case 37: case 38: case 39: case 40:     return Snare;
        case 42: case 44:                       return HatC;
        case 46:                                return HatO;
        case 41: case 43:                       return TomL;
        case 45: case 47:                       return TomM;
        case 48: case 50:                       return TomH;
        case 49: case 52: case 55: case 57:     return Crash;
        case 51: case 53: case 59:              return Ride;
        default:                                return -1;
    }
}

void CryptDrumsProcessor::trigger (int drum, float vel, const Snap& s)
{
    auto& v = voices[(size_t) drum];
    const auto& p = s.d[(size_t) drum];
    v.active = true; v.choked = false; v.gain = 1.0f;
    v.vel = vel; v.t = 0.0f; v.ph = 0.0f; v.ph2 = 0.0f;
    for (auto& m : v.mph) m = rng.nextFloat();
    v.f1.reset(); v.f2.reset();
    v.tau = p.dec;
    v.life = p.dec * 8.0f + 0.05f;

    // тон: ФНЧ на каждом ударе (0 = глухо, 1 = открыто)
    const float fc = jmin (sr * 0.45f, 300.0f * std::exp2 (6.0f * p.tone));
    v.lpA = 1.0f - std::exp (-twoPi * fc / sr);
    v.lpState = 0.0f;

    switch (drum)
    {
        case Snare: v.life = jmax (p.dec, 0.1f) * 8.0f; v.f1.set (2200.0f, 0.7f, sr); break;
        case HatC:  v.f1.set (p.x1, 0.7f, sr); v.f2.set (p.x1, 0.7f, sr);
                    voices[HatO].choked = true; // закрытый хэт глушит открытый
                    break;
        case HatO:
        case Crash:
        case Ride:  v.f1.set (p.x1, 0.7f, sr); v.f2.set (p.x1, 0.7f, sr); break;
        default: break;
    }
}

float CryptDrumsProcessor::renderDrum (DrumVoice& v, int drum, const Snap& s)
{
    const auto& p = s.d[(size_t) drum];
    const float t = v.t;
    v.t += 1.0f / sr;
    const float n = rng.nextFloat() * 2.0f - 1.0f;
    float x = 0.0f;

    switch (drum)
    {
        case Kick:
        {
            const float f = p.tune * (1.0f + p.x2 * 6.0f * std::exp (-t / 0.018f));
            v.ph += f / sr;       if (v.ph >= 1.0f) v.ph -= 1.0f;
            v.ph2 += 3200.0f / sr; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;
            const float body = std::sin (twoPi * v.ph) * std::exp (-t / v.tau);
            const float click = (n * std::exp (-t / 0.001f) + std::sin (twoPi * v.ph2) * std::exp (-t / 0.0025f)) * p.x1;
            x = (body + click * 0.9f) * trim[Kick];
            break;
        }
        case Snare:
        {
            const float f = p.tune * (1.0f + 0.35f * std::exp (-t / 0.012f));
            v.ph += f / sr;        if (v.ph >= 1.0f) v.ph -= 1.0f;
            v.ph2 += f * 1.5f / sr; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;
            const float tone = (std::sin (twoPi * v.ph) + 0.5f * std::sin (twoPi * v.ph2)) * std::exp (-t / jmin (v.tau, 0.1f));
            const float noise = v.f1.highpass (n) * std::exp (-t / v.tau);
            const float snap = (rng.nextFloat() * 2.0f - 1.0f) * std::exp (-t / 0.004f) * p.x2;
            x = (tone * (1.0f - p.x1) * 0.8f + noise * p.x1 * 1.3f + snap * 1.2f) * trim[Snare];
            break;
        }
        case HatC:
        case HatO:
        {
            const float m = metallic (v, p.tune, sr) * p.x2 + n * (1.0f - p.x2) * 0.8f;
            const float h = v.f2.highpass (v.f1.highpass (m));
            x = h * std::exp (-t / v.tau) * trim[drum];
            break;
        }
        case TomL: case TomM: case TomH:
        {
            const float f = p.tune * (1.0f + p.x1 * 1.2f * std::exp (-t / 0.05f));
            v.ph += f / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            x = (std::sin (twoPi * v.ph) * std::exp (-t / v.tau) + n * std::exp (-t / 0.002f) * p.x2 * 0.5f) * trim[drum];
            break;
        }
        case Crash:
        {
            const float m = n * (1.0f - p.x2) + metallic (v, 1.37f * p.tune, sr) * p.x2;
            const float h = v.f2.highpass (v.f1.highpass (m));
            x = h * std::exp (-t / v.tau) * (1.0f - std::exp (-t / 0.002f)) * trim[Crash];
            break;
        }
        case Ride:
        {
            const float m = n * 0.25f + metallic (v, 1.9f * p.tune, sr) * 0.75f;
            const float h = v.f2.highpass (v.f1.highpass (m));
            v.ph += 3300.0f * p.tune / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            const float bell = std::sin (twoPi * v.ph) * p.x2 * 0.35f * std::exp (-t / 0.3f);
            x = (h * std::exp (-t / v.tau) + bell) * trim[Ride];
            break;
        }
        default: break;
    }

    // тон -> дисторшн -> битность -> уровень (у каждого барабана свои)
    v.lpState += v.lpA * (x - v.lpState);
    x = v.lpState;
    if (p.drv > 0.001f)
        x = cdsp::shape (x, s.distType, driveG[(size_t) drum]) * driveC[(size_t) drum];
    if (crushOn[(size_t) drum])
    {
        const float lv = crushLevels[(size_t) drum];
        x = std::round (jlimit (-1.0f, 1.0f, x) * lv) / lv;
    }

    if (v.choked) { v.gain *= 0.99f; if (v.gain < 0.001f) v.active = false; }
    if (t > v.life) v.active = false;
    return x * p.lvl * (0.2f + 0.8f * v.vel) * v.gain;
}

void CryptDrumsProcessor::renderRange (AudioBuffer<float>& buf, int start, int end, const Snap& s)
{
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    float gl[NumDrums], gr[NumDrums];
    for (size_t d = 0; d < (size_t) NumDrums; ++d)
    {
        const float angle = (jlimit (-1.0f, 1.0f, s.d[d].pan * s.width) + 1.0f) * MathConstants<float>::pi * 0.25f;
        gl[d] = std::cos (angle); gr[d] = std::sin (angle);
    }

    for (int i = start; i < end; ++i)
    {
        float l = 0.0f, r = 0.0f;
        for (int d = 0; d < NumDrums; ++d)
        {
            auto& v = voices[(size_t) d];
            if (! v.active) continue;
            const float x = renderDrum (v, d, s);
            l += x * gl[d]; r += x * gr[d];
        }
        L[i] = l; R[i] = r;
    }
}

void CryptDrumsProcessor::postFx (AudioBuffer<float>& buf, const Snap& s)
{
    const int n = buf.getNumSamples();
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    // общий делитель частоты дискретизации (лоу-фай)
    if (s.rate > 1.01f)
    {
        for (int i = 0; i < n; ++i)
        {
            crushCount += 1.0f;
            if (crushCount >= s.rate) { crushCount -= s.rate; heldL = L[i]; heldR = R[i]; }
            L[i] = heldL; R[i] = heldR;
        }
    }

    // громкость: мягкий клиппер поднимает тихие части и держит пики
    const float lg = 1.0f + s.loud * 3.0f;
    const float ln = 1.0f / std::tanh (lg);
    for (int i = 0; i < n; ++i) { L[i] = std::tanh (L[i] * lg) * ln; R[i] = std::tanh (R[i] * lg) * ln; }

    Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.7f * s.revSize;
    rp.damping = s.revDamp;
    rp.width = 1.0f;
    rp.wetLevel = s.revMix * 0.5f;
    rp.dryLevel = 0.5f * (1.0f - 0.3f * s.revMix);   // Reverb в JUCE удваивает сухой сигнал
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (L, R, n);

    // мягкий лимитер на выходе: выше 0.8 пики плавно прижимаются к 1.0
    auto soft = [] (float x)
    {
        const float a = std::abs (x);
        if (a < 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0.0f ? -y : y;
    };
    for (int i = 0; i < n; ++i)
    {
        L[i] = soft (L[i] * s.master);
        R[i] = soft (R[i] * s.master);
    }
}

void CryptDrumsProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;

    const auto s = readSnap();
    prepareDrive (s);
    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = jlimit (pos, buffer.getNumSamples(), meta.samplePosition);
        renderRange (buffer, pos, at, s);
        pos = at;

        if (msg.isNoteOn())
        {
            const int d = noteToDrum (msg.getNoteNumber());
            if (d >= 0) trigger (d, msg.getFloatVelocity(), s);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            for (auto& v : voices) v.active = false;
    }
    renderRange (buffer, pos, buffer.getNumSamples(), s);
    postFx (buffer, s);
}

AudioProcessorEditor* CryptDrumsProcessor::createEditor()
{
    using namespace cui;
    static const char* const shortName[NumDrums] = { "KICK", "SNARE", "HAT C", "HAT O", "TOM L", "TOM M", "TOM H", "CRASH", "RIDE" };

    std::vector<Page> pages;
    for (int d = 0; d < NumDrums; ++d)
    {
        const auto& df = defs[d];
        Page pg;
        pg.name = shortName[d];
        Row row;
        row.push_back ({ String (df.name).toUpperCase(),
                         { { pid (d, 0), "LEVEL" }, { pid (d, 1), "PAN" }, { pid (d, 2), "TUNE" }, { pid (d, 3), "DECAY" },
                           { pid (d, 4), "TONE" }, { pid (d, 7), String (df.x1n).toUpperCase() },
                           { pid (d, 8), String (df.x2n).toUpperCase() } } });
        row.push_back ({ "GRIT", { { pid (d, 5), "DRIVE" }, { pid (d, 6), "CRUSH" } } });
        pg.rows.push_back (std::move (row));
        pages.push_back (std::move (pg));
    }

    std::vector<Row> global;
    global.push_back ({
        { "DISTORTION", { { "distType", "TYPE" } } },
        { "ROOM",       { { "revMix", "MIX" }, { "revSize", "SIZE" }, { "revDamp", "DAMP" } } },
        { "BUS",        { { "rate", "RATE DIV" }, { "width", "WIDTH" }, { "loud", "LOUD" }, { "master", "MASTER" } } } });

    return new CryptEditor (*this, apvts, "Crypt Drums", "war drums forged in the dark  -  no samples",
                            std::move (pages), std::move (global));
}

// --- пресеты и состояние ---------------------------------------------------
void CryptDrumsProcessor::setP (const String& id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

int CryptDrumsProcessor::getNumPrograms() { return (int) presets().size(); }

const String CryptDrumsProcessor::getProgramName (int index)
{
    return (index >= 0 && index < getNumPrograms()) ? String (presets()[(size_t) index].name) : String();
}

void CryptDrumsProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (auto& kv : presets()[(size_t) index].values)
    {
        const String key (kv.first);
        if (key.startsWithChar ('*'))
            for (int d = 0; d < NumDrums; ++d) setP (String (defs[d].prefix) + key.substring (1), kv.second);
        else
            setP (key, kv.second);
    }
}

void CryptDrumsProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void CryptDrumsProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

#ifndef CRYPT_NO_PLUGIN_FACTORY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CryptDrumsProcessor(); }
#endif
