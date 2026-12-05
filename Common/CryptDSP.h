#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Общие формы дисторшн для Crypt Synth и Crypt Drums.
namespace cdsp
{
enum ShapeType { Soft = 0, Hard, Fuzz, Fold, Tube };

inline const juce::StringArray& shapeNames()
{
    static const juce::StringArray n { "Soft", "Hard", "Fuzz", "Fold", "Tube" };
    return n;
}

// x - входной сигнал, g - усиление перед клиппером
inline float shape (float x, int type, float g)
{
    const float y = x * g;
    switch (type)
    {
        case Hard:  return juce::jlimit (-1.0f, 1.0f, y);

        case Fuzz:  // смещённый tanh: чётные гармоники, "рваный" фузз
        {
            const float b = 0.35f;
            return std::tanh (y + b) - std::tanh (b);
        }
        case Fold:  // треугольный wavefolder: при росте усиления волна "складывается"
        {
            float p = std::fmod (y + 1.0f, 4.0f);
            if (p < 0.0f) p += 4.0f;
            return p < 2.0f ? p - 1.0f : 3.0f - p;
        }
        case Tube:  // асимметричная "ламповая" кривая
            return y >= 0.0f ? 1.0f - std::exp (-y) : -(1.0f - std::exp (0.7f * y)) * 0.9f;

        default:    return std::tanh (y);
    }
}

// компенсация громкости: чем сильнее усиление, тем тише выход
inline float comp (float g, float k = 0.55f) { return 1.0f / std::pow (g, k); }
} // namespace cdsp
