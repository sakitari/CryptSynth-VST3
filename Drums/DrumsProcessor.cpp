#include "DrumsProcessor.h"
#include "CryptUI.h"

using namespace juce;
using namespace drm;

namespace
{
constexpr float twoPi = MathConstants<float>::twoPi;

// "металлические" частоты (как у классических драм-машин) для хэтов и тарелок
const float metalFreq[6] = { 263.0f, 400.0f, 421.0f, 474.0f, 587.0f, 845.0f };
// панорама: хэт слева, томы по кругу, тарелки по краям
const float panTable[NumDrums] = { 0.0f, 0.0f, -0.35f, -0.35f, 0.5f, 0.2f, -0.3f, -0.5f, 0.55f };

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

struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        { "Black Metal Kit", {} },
        { "Raw Blast",   { {"kickTune",60}, {"kickDecay",0.15f}, {"kickClick",0.9f}, {"snareTune",240}, {"snareNoise",0.8f},
                           {"snareDecay",0.14f}, {"hatClosed",0.03f}, {"drive",0.6f}, {"bits",8}, {"rate",3}, {"revMix",0.1f} } },
        { "Dungeon Room",{ {"kickTune",48}, {"kickDecay",0.45f}, {"kickClick",0.3f}, {"snareDecay",0.3f}, {"snareNoise",0.55f},
                           {"hatTone",5500}, {"revMix",0.5f}, {"revSize",0.85f}, {"revDamp",0.6f}, {"bits",12}, {"rate",1.5f}, {"drive",0.25f} } },
        { "Tape Demo 94",{ {"bits",9}, {"rate",5}, {"drive",0.5f}, {"hatTone",4500}, {"cymTone",3500}, {"cymDecay",1.2f},
                           {"revMix",0.25f}, {"kickClick",0.25f}, {"snareNoise",0.5f} } },
        { "Cavern Toms",{ {"tomTune",0.7f}, {"tomDecay",0.8f}, {"revMix",0.6f}, {"revSize",0.95f}, {"kickTune",45},
                          {"kickDecay",0.6f}, {"bits",12}, {"rate",1.5f} } },
        { "Dry & Dead",  { {"revMix",0}, {"kickDecay",0.12f}, {"snareDecay",0.1f}, {"hatClosed",0.025f}, {"hatOpen",0.15f},
                           {"cymDecay",0.6f}, {"drive",0.3f}, {"bits",11} } },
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
    auto add = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        l.add (std::make_unique<F> (ParameterID { id, 1 }, name, R (lo, hi, 0.0f, skew), def));
    };

    add ("kickTune",   "Kick Tune (Hz)", 35.0f, 90.0f, 52.0f);
    add ("kickDecay",  "Kick Decay", 0.05f, 1.0f, 0.28f, 0.5f);
    add ("kickClick",  "Kick Click", 0.0f, 1.0f, 0.6f);
    add ("kickPitch",  "Kick Pitch Drop", 0.0f, 1.0f, 0.5f);
    add ("kickLvl",    "Kick Level", 0.0f, 1.0f, 0.9f);

    add ("snareTune",  "Snare Tune (Hz)", 120.0f, 400.0f, 215.0f);
    add ("snareDecay", "Snare Decay", 0.05f, 0.6f, 0.18f, 0.6f);
    add ("snareNoise", "Snare Noise vs Tone", 0.0f, 1.0f, 0.7f);
    add ("snareLvl",   "Snare Level", 0.0f, 1.0f, 0.8f);

    add ("hatTone",    "Hat Brightness (Hz)", 3000.0f, 12000.0f, 7500.0f);
    add ("hatClosed",  "Closed Hat Decay", 0.02f, 0.3f, 0.045f, 0.5f);
    add ("hatOpen",    "Open Hat Decay", 0.1f, 1.5f, 0.35f, 0.5f);
    add ("hatLvl",     "Hat Level", 0.0f, 1.0f, 0.6f);

    add ("tomTune",    "Tom Tune", 0.5f, 2.0f, 1.0f);
    add ("tomDecay",   "Tom Decay", 0.1f, 1.2f, 0.4f, 0.6f);
    add ("tomLvl",     "Tom Level", 0.0f, 1.0f, 0.8f);

    add ("cymDecay",   "Cymbal Decay", 0.3f, 4.0f, 1.8f, 0.6f);
    add ("cymTone",    "Cymbal Brightness (Hz)", 2000.0f, 10000.0f, 5000.0f);
    add ("cymLvl",     "Cymbal Level", 0.0f, 1.0f, 0.6f);

    add ("drive",      "Drive", 0.0f, 1.0f, 0.4f);
    add ("bits",       "Bit Depth", 4.0f, 16.0f, 10.0f);
    add ("rate",       "Sample Rate Divider", 1.0f, 20.0f, 2.0f, 0.5f);
    add ("revMix",     "Room Mix", 0.0f, 1.0f, 0.2f);
    add ("revSize",    "Room Size", 0.0f, 1.0f, 0.5f);
    add ("revDamp",    "Room Damping", 0.0f, 1.0f, 0.6f);
    add ("width",      "Stereo Width", 0.0f, 1.0f, 0.6f);
    add ("master",     "Master", 0.0f, 1.0f, 0.7f);
    return l;
}

CryptDrumsProcessor::CryptDrumsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CRYPTDRUMS", createLayout())
{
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
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Snap s;
    s.kickTune = g ("kickTune"); s.kickDecay = g ("kickDecay"); s.kickClick = g ("kickClick");
    s.kickPitch = g ("kickPitch"); s.kickLvl = g ("kickLvl");
    s.snareTune = g ("snareTune"); s.snareDecay = g ("snareDecay"); s.snareNoise = g ("snareNoise"); s.snareLvl = g ("snareLvl");
    s.hatTone = g ("hatTone"); s.hatClosed = g ("hatClosed"); s.hatOpen = g ("hatOpen"); s.hatLvl = g ("hatLvl");
    s.tomTune = g ("tomTune"); s.tomDecay = g ("tomDecay"); s.tomLvl = g ("tomLvl");
    s.cymDecay = g ("cymDecay"); s.cymTone = g ("cymTone"); s.cymLvl = g ("cymLvl");
    s.drive = g ("drive"); s.bits = g ("bits"); s.rate = g ("rate");
    s.revMix = g ("revMix"); s.revSize = g ("revSize"); s.revDamp = g ("revDamp");
    s.width = g ("width"); s.master = g ("master");
    return s;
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
    v.active = true; v.choked = false; v.gain = 1.0f;
    v.vel = vel; v.t = 0.0f; v.ph = 0.0f;
    for (auto& p : v.mph) p = rng.nextFloat();
    v.f1.reset(); v.f2.reset();

    switch (drum)
    {
        case Kick:  v.tau = s.kickDecay; v.life = v.tau * 8.0f + 0.05f; break;
        case Snare: v.tau = s.snareDecay; v.life = jmax (v.tau, 0.09f) * 8.0f;
                    v.f1.set (1800.0f, 0.7f, sr); break;
        case HatC:  v.tau = s.hatClosed; v.life = v.tau * 8.0f;
                    v.f1.set (s.hatTone, 0.7f, sr); v.f2.set (s.hatTone, 0.7f, sr);
                    voices[HatO].choked = true; // закрытый хэт глушит открытый
                    break;
        case HatO:  v.tau = s.hatOpen; v.life = v.tau * 8.0f;
                    v.f1.set (s.hatTone, 0.7f, sr); v.f2.set (s.hatTone, 0.7f, sr); break;
        case TomL:  v.tau = s.tomDecay * 1.2f; v.life = v.tau * 8.0f; break;
        case TomM:  v.tau = s.tomDecay;        v.life = v.tau * 8.0f; break;
        case TomH:  v.tau = s.tomDecay * 0.8f; v.life = v.tau * 8.0f; break;
        case Crash: v.tau = s.cymDecay; v.life = v.tau * 8.0f;
                    v.f1.set (s.cymTone, 0.7f, sr); v.f2.set (s.cymTone, 0.7f, sr); break;
        case Ride:  v.tau = s.cymDecay * 0.7f; v.life = v.tau * 8.0f;
                    v.f1.set (s.cymTone, 0.7f, sr); v.f2.set (s.cymTone, 0.7f, sr); break;
        default: break;
    }
}

float CryptDrumsProcessor::renderDrum (DrumVoice& v, int drum, const Snap& s)
{
    const float t = v.t;
    v.t += 1.0f / sr;
    const float n = rng.nextFloat() * 2.0f - 1.0f;
    float x = 0.0f;

    switch (drum)
    {
        case Kick:
        {
            const float f = s.kickTune * (1.0f + s.kickPitch * 5.0f * std::exp (-t / 0.02f));
            v.ph += f / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            const float body = std::sin (twoPi * v.ph) * std::exp (-t / v.tau);
            const float click = n * std::exp (-t / 0.0012f) * s.kickClick;
            x = std::tanh ((body + click * 0.7f) * 1.6f) * 0.95f * s.kickLvl;
            break;
        }
        case Snare:
        {
            const float f = s.snareTune * (1.0f + 0.35f * std::exp (-t / 0.012f));
            v.ph += f / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            const float tone = std::sin (twoPi * v.ph) * std::exp (-t / jmin (v.tau, 0.09f));
            const float noise = v.f1.highpass (n) * std::exp (-t / v.tau);
            x = (tone * (1.0f - s.snareNoise) * 0.9f + noise * s.snareNoise * 1.3f) * 0.8f * s.snareLvl;
            break;
        }
        case HatC:
        case HatO:
        {
            const float m = metallic (v, 1.0f, sr) * 0.7f + n * 0.3f;
            const float h = v.f2.highpass (v.f1.highpass (m));
            x = h * std::exp (-t / v.tau) * 1.4f * 0.5f * s.hatLvl;
            break;
        }
        case TomL: case TomM: case TomH:
        {
            static const float base[3] = { 95.0f, 135.0f, 185.0f };
            const float f = base[drum - TomL] * s.tomTune * (1.0f + 0.5f * std::exp (-t / 0.05f));
            v.ph += f / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            x = (std::sin (twoPi * v.ph) * std::exp (-t / v.tau) + n * std::exp (-t / 0.002f) * 0.15f) * 0.8f * s.tomLvl;
            break;
        }
        case Crash:
        {
            const float m = n * 0.55f + metallic (v, 1.37f, sr) * 0.45f;
            const float h = v.f2.highpass (v.f1.highpass (m));
            x = h * std::exp (-t / v.tau) * (1.0f - std::exp (-t / 0.002f)) * 1.1f * 0.5f * s.cymLvl;
            break;
        }
        case Ride:
        {
            const float m = n * 0.25f + metallic (v, 1.9f, sr) * 0.75f;
            const float h = v.f2.highpass (v.f1.highpass (m));
            v.ph += 3300.0f / sr; if (v.ph >= 1.0f) v.ph -= 1.0f;
            const float bell = std::sin (twoPi * v.ph) * 0.18f * std::exp (-t / 0.3f);
            x = (h * std::exp (-t / v.tau) + bell) * 0.9f * 0.5f * s.cymLvl;
            break;
        }
        default: break;
    }

    if (v.choked) { v.gain *= 0.99f; if (v.gain < 0.001f) v.active = false; }
    if (t > v.life) v.active = false;
    return x * (0.2f + 0.8f * v.vel) * v.gain;
}

void CryptDrumsProcessor::renderRange (AudioBuffer<float>& buf, int start, int end, const Snap& s)
{
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    float gl[NumDrums], gr[NumDrums];
    for (int d = 0; d < NumDrums; ++d)
    {
        const float angle = (panTable[d] * s.width + 1.0f) * MathConstants<float>::pi * 0.25f;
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
        L[i] = l * 0.4f; R[i] = r * 0.4f;
    }
}

void CryptDrumsProcessor::postFx (AudioBuffer<float>& buf, const Snap& s)
{
    const int n = buf.getNumSamples();
    auto* L = buf.getWritePointer (0);
    auto* R = buf.getWritePointer (1);

    const float g = 1.0f + s.drive * 9.0f;
    const float dn = 1.0f / std::sqrt (g);
    const float levels = std::exp2 (jlimit (4.0f, 16.0f, s.bits) - 1.0f);
    const bool crushOn = s.bits < 15.9f || s.rate > 1.01f;

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        if (s.drive > 0.001f) { l = std::tanh (l * g) * dn; r = std::tanh (r * g) * dn; }
        if (crushOn)
        {
            crushCount += 1.0f;
            if (crushCount >= s.rate)
            {
                crushCount -= s.rate;
                heldL = std::round (jlimit (-1.0f, 1.0f, l) * levels) / levels;
                heldR = std::round (jlimit (-1.0f, 1.0f, r) * levels) / levels;
            }
            l = heldL; r = heldR;
        }
        L[i] = l; R[i] = r;
    }

    Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.7f * s.revSize;
    rp.damping = s.revDamp;
    rp.width = 1.0f;
    rp.wetLevel = s.revMix * 0.5f;
    rp.dryLevel = 1.0f - 0.3f * s.revMix;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.processStereo (L, R, n);

    for (int i = 0; i < n; ++i)
    {
        L[i] = jlimit (-1.0f, 1.0f, L[i] * s.master);
        R[i] = jlimit (-1.0f, 1.0f, R[i] * s.master);
    }
}

void CryptDrumsProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();
    if (buffer.getNumChannels() < 2) return;

    const auto s = readSnap();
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
    std::vector<Row> rows;
    rows.push_back ({
        { "KICK",  { {"kickTune","TUNE"}, {"kickDecay","DECAY"}, {"kickClick","CLICK"}, {"kickPitch","PITCH DROP"}, {"kickLvl","LEVEL"} } },
        { "SNARE", { {"snareTune","TUNE"}, {"snareDecay","DECAY"}, {"snareNoise","NOISE"}, {"snareLvl","LEVEL"} } } });
    rows.push_back ({
        { "HATS",    { {"hatTone","BRIGHT"}, {"hatClosed","CLOSED"}, {"hatOpen","OPEN"}, {"hatLvl","LEVEL"} } },
        { "TOMS",    { {"tomTune","TUNE"}, {"tomDecay","DECAY"}, {"tomLvl","LEVEL"} } },
        { "CYMBALS", { {"cymDecay","DECAY"}, {"cymTone","BRIGHT"}, {"cymLvl","LEVEL"} } } });
    rows.push_back ({
        { "GRIT", { {"drive","DRIVE"}, {"bits","BITS"}, {"rate","RATE DIV"} } },
        { "ROOM", { {"revMix","MIX"}, {"revSize","SIZE"}, {"revDamp","DAMP"} } },
        { "MIX",  { {"width","WIDTH"}, {"master","MASTER"} } } });
    return new CryptEditor (*this, apvts, "CRYPT DRUMS", "synthesized war drums  .  no samples", std::move (rows));
}

// --- пресеты и состояние ---------------------------------------------------
void CryptDrumsProcessor::setP (const char* id, float plainValue)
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
        setP (kv.first, kv.second);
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
