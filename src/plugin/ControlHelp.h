#pragma once
#include "ControlHelpState.h"
#include <cmath>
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
    class TooltipLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        juce::Rectangle<int> getTooltipBounds(const juce::String& text, juce::Point<int> position,
                                             juce::Rectangle<int> area) override
        {
            const auto layout = layoutText(text, area.getWidth() - 14);
            const auto width = static_cast<int>(std::ceil(layout.getWidth())) + 14;
            const auto height = static_cast<int>(std::ceil(layout.getHeight())) + 6;
            const auto x = position.x > area.getCentreX() ? position.x - width - 12 : position.x + 24;
            const auto y = position.y > area.getCentreY() ? position.y - height - 6 : position.y + 6;
            return juce::Rectangle<int>(x, y, width, height).constrainedWithin(area);
        }

        void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
        {
            const juce::Rectangle<float> bounds{static_cast<float>(width), static_cast<float>(height)};
            g.setColour(findColour(juce::TooltipWindow::backgroundColourId));
            g.fillRoundedRectangle(bounds, 5.0f);
            g.setColour(findColour(juce::TooltipWindow::outlineColourId));
            g.drawRoundedRectangle(bounds.reduced(0.5f), 5.0f, 1.0f);
            layoutText(text, width - 14).draw(g, bounds.reduced(7.0f, 3.0f));
        }

    private:
        juce::TextLayout layoutText(const juce::String& text, int availableWidth)
        {
            juce::AttributedString content;
            content.setWordWrap(juce::AttributedString::WordWrap::byChar);
            content.setJustification(juce::Justification::centred);
            content.append(text, juce::FontOptions(13.0f).withMetricsKind(getDefaultMetricsKind()),
                           findColour(juce::TooltipWindow::textColourId));
            juce::TextLayout layout;
            layout.createLayout(content, static_cast<float>(juce::jlimit(1, 400, availableWidth)));
            return layout;
        }
    };

    class ManualTooltip final : public juce::TooltipWindow
    {
    public:
        explicit ManualTooltip(juce::Component* parent) : TooltipWindow(parent)
        {
            setLookAndFeel(&lookAndFeel);
            setInterceptsMouseClicks(false, false);
            setWantsKeyboardFocus(false);
        }

        ~ManualTooltip() override { setLookAndFeel(nullptr); }
        juce::String getTipFor(juce::Component&) override { return {}; }

    private:
        TooltipLookAndFeel lookAndFeel;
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
