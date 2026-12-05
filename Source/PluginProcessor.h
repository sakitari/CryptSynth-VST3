#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

// ---------------------------------------------------------------------------
//  Crypt Synth - dungeon synth / black metal synth
//  2 осциллятора + саб + унисон, ADSR, фильтр, "хор" (форманты),
//  лоу-фай (bitcrush, лента, шипение), хорус и большая реверберация.
// ---------------------------------------------------------------------------

namespace cs
{
// TPT state-variable filter (Simper / Zavalishin)
struct SVF
{
    float s1 = 0, s2 = 0;
    float k = 1, a1 = 0, a2 = 0, a3 = 0;

    void set (float cutoff, float q, float sr)
    {
        cutoff = juce::jlimit (20.0f, sr * 0.45f, cutoff);
        const float g = std::tan (juce::MathConstants<float>::pi * cutoff / sr);
        k  = 1.0f / juce::jmax (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void copyCoeffs (const SVF& o) { k = o.k; a1 = o.a1; a2 = o.a2; a3 = o.a3; }
    void reset() { s1 = s2 = 0; }

    inline void process (float v0, float& lp, float& bp)
    {
        const float v3 = v0 - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        bp = v1;
        lp = v2;
    }
};

struct Voice
{
    bool active = false;
    bool released = false;
    int note = -1;
    float vel = 0.0f;
    float freq = 440.0f;
    unsigned int age = 0;
    std::array<float, 5> p1 {}, p2 {};
    float pSub = 0.0f;
    juce::ADSR env;
    SVF fl, fr;
};

// Значения параметров на время одного блока
struct Snap
{
    int w1, w2, oct2, unison;
    float det2, lvl2, sub, spread, width, hiss;
    float cutoff, res, fenv;
    float choir, vowel, drive, bits, rate;
    float wobDepth, wobRate;
    float chorus, revMix, revSize, revDamp, master;
    int distType;
    float distTone, distMix;
};
} // namespace cs

class CryptSynthProcessor : public juce::AudioProcessor
{
public:
    CryptSynthProcessor();
    ~CryptSynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Crypt Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    cs::Snap readSnap() const;
    void noteOn (int note, float vel);
    void noteOff (int note);
    void renderVoice (cs::Voice& v, const cs::Snap& s, float cents, float& oL, float& oR);
    void renderRange (juce::AudioBuffer<float>& buf, int start, int end, const cs::Snap& s);
    void postFx (juce::AudioBuffer<float>& buf, const cs::Snap& s);
    void distortion (juce::AudioBuffer<float>& buf, const cs::Snap& s);
    void setP (const char* id, float plainValue);

    std::array<cs::Voice, 8> voices;
    unsigned int ageCounter = 0;
    float sr = 44100.0f;

    // lfo ленты
    float wobPh1 = 0.0f, wobPh2 = 0.0f;
    float bendCents = 0.0f;

    // постобработка
    std::array<cs::SVF, 4> formants; // L1 L2 R1 R2
    float heldL = 0, heldR = 0, crushCount = 0;
    float hissLpL = 0, hissLpR = 0;
    juce::Random rng;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    int maxBlock = 512;
    std::array<float, 2> dcState { 0.0f, 0.0f }, toneState { 0.0f, 0.0f };
    juce::Reverb reverb;

    int currentProgram = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CryptSynthProcessor)
};
