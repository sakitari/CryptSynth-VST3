#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cmath>

// ---------------------------------------------------------------------------
//  Crypt Drums - синтезированная драм-машина (без сэмплов) для black metal /
//  dungeon synth. У каждого барабана свои настройки: уровень, панорама,
//  высота, затухание, тон, дисторшн, битность и две особые ручки.
// ---------------------------------------------------------------------------

namespace drm
{
struct SVF
{
    float s1 = 0, s2 = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    void set (float cutoff, float q, float sr)
    {
        cutoff = juce::jlimit (20.0f, sr * 0.45f, cutoff);
        const float g = std::tan (juce::MathConstants<float>::pi * cutoff / sr);
        k = 1.0f / juce::jmax (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() { s1 = s2 = 0; }
    inline float highpass (float v0)
    {
        const float v3 = v0 - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return v0 - k * v1 - v2;
    }
};

enum Drum { Kick = 0, Snare, HatC, HatO, TomL, TomM, TomH, Crash, Ride, NumDrums };

struct DrumSnap { float lvl, pan, tune, dec, tone, drv, bit, x1, x2; };

struct Snap
{
    std::array<DrumSnap, NumDrums> d;
    int distType;
    float rate, loud, revMix, revSize, revDamp, width, master;
};

struct DrumVoice
{
    bool active = false, choked = false;
    float vel = 0, t = 0, tau = 0.2f, life = 1.0f, gain = 1.0f, ph = 0, ph2 = 0;
    float lpState = 0, lpA = 1.0f;
    std::array<float, 6> mph {};
    SVF f1, f2;
};
} // namespace drm

class CryptDrumsProcessor : public juce::AudioProcessor
{
public:
    CryptDrumsProcessor();
    ~CryptDrumsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Crypt Drums"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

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
    static int noteToDrum (int note);

    drm::Snap readSnap() const;
    void prepareDrive (const drm::Snap& s);
    void trigger (int drum, float vel, const drm::Snap& s);
    float renderDrum (drm::DrumVoice& v, int drum, const drm::Snap& s);
    void renderRange (juce::AudioBuffer<float>& buf, int start, int end, const drm::Snap& s);
    void postFx (juce::AudioBuffer<float>& buf, const drm::Snap& s);
    void setP (const juce::String& id, float plainValue);

    std::array<drm::DrumVoice, drm::NumDrums> voices;
    std::array<std::array<std::atomic<float>*, 9>, drm::NumDrums> dp {};
    std::atomic<float> *pDistType = nullptr, *pRate = nullptr, *pLoud = nullptr, *pRevMix = nullptr,
                       *pRevSize = nullptr, *pRevDamp = nullptr, *pWidth = nullptr, *pMaster = nullptr;

    std::array<float, drm::NumDrums> driveG {}, driveC {}, crushLevels {};
    std::array<bool, drm::NumDrums> crushOn {};

    float sr = 44100.0f;
    float heldL = 0, heldR = 0, crushCount = 0;
    juce::Random rng;
    juce::Reverb reverb;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CryptDrumsProcessor)
};
