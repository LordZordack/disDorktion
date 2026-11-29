#pragma once
#include <juce_core/juce_core.h>

namespace disdorktion
{
class ControlHelpState
{
public:
    const juce::String* update(const juce::String* target, double now) noexcept
    {
        if (target != hovered)
        {
            hovered = target;
            enteredAt = now;
        }
        return now - enteredAt >= delayMilliseconds ? hovered : nullptr;
    }

    void reset() noexcept { hovered = nullptr; }

private:
    static constexpr double delayMilliseconds = 1500.0;
    const juce::String* hovered = nullptr;
    double enteredAt = 0.0;
};
}
