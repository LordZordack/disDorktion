#pragma once
#include "ControlHelpState.h"
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace disdorktion
{
class ControlHelp final : private juce::MouseListener, private juce::Timer
{
public:
    using FindHelp = std::function<const juce::String*(juce::Point<float>)>;

    ControlHelp(juce::Component& hoverArea, juce::Component* tipParent, FindHelp find)
        : area(hoverArea), findHelp(std::move(find)), tip(tipParent)
    {
        area.addMouseListener(this, true);
        startTimerHz(30);
    }

    ~ControlHelp() override
    {
        stopTimer();
        area.removeMouseListener(this);
    }

private:
    class ManualTooltip final : public juce::TooltipWindow
    {
    public:
        explicit ManualTooltip(juce::Component* parent) : TooltipWindow(parent)
        {
            setInterceptsMouseClicks(false, false);
            setWantsKeyboardFocus(false);
        }

        juce::String getTipFor(juce::Component&) override { return {}; }
    };

    void timerCallback() override
    {
        const auto mouse = juce::Desktop::getInstance().getMainMouseSource();
        update(mouse, mouse.getScreenPosition());
    }

    void mouseEnter(const juce::MouseEvent& event) override { updateFromEvent(event); }
    void mouseMove(const juce::MouseEvent& event) override { updateFromEvent(event); }
    void mouseExit(const juce::MouseEvent& event) override { updateFromEvent(event); }
    void mouseDown(const juce::MouseEvent&) override { clear(); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override { clear(); }

    void updateFromEvent(const juce::MouseEvent& event)
    {
        update(event.source, event.eventComponent->localPointToGlobal(event.position));
    }

    void update(juce::MouseInputSource mouse, juce::Point<float> screen)
    {
        auto* target = mouse.getComponentUnderMouse();
        if (!area.isShowing() || !mouse.canHover() || mouse.getCurrentModifiers().isAnyMouseButtonDown()
            || target == nullptr || (target != &area && !area.isParentOf(target))
            || target->isCurrentlyBlockedByAnotherModalComponent())
        {
            clear();
            return;
        }

        const auto* help = state.update(findHelp(area.getLocalPoint(nullptr, screen)),
                                        juce::Time::getMillisecondCounterHiRes());
        if (help == nullptr)
            tip.hideTip();
        else if (!tip.isVisible())
            tip.displayTip(screen.roundToInt(), *help);
    }

    void clear()
    {
        state.reset();
        tip.hideTip();
    }

    juce::Component& area;
    FindHelp findHelp;
    ControlHelpState state;
    ManualTooltip tip;
};
}
