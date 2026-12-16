#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace nwp::colours
{
    inline const juce::Colour skyTop      { 0xff08111d };
    inline const juce::Colour skyMid      { 0xff15283f };
    inline const juce::Colour skyHorizon  { 0xff4f7799 };
    inline const juce::Colour mountainFar { 0xff2b4562 };
    inline const juce::Colour mountainMid { 0xff1d3249 };
    inline const juce::Colour mountainNear{ 0xff132233 };
    inline const juce::Colour snow        { 0xffe3edf5 };
    inline const juce::Colour pineDark    { 0xff0a1620 };
    inline const juce::Colour panelTop    { 0xff17212d };
    inline const juce::Colour panelBottom { 0xff0d141c };
    inline const juce::Colour silverLight { 0xfff4f7fa };
    inline const juce::Colour silver      { 0xffc3ccd5 };
    inline const juce::Colour silverDark  { 0xff7d8894 };
    inline const juce::Colour iceBlue     { 0xffa6dcff };
    inline const juce::Colour iceBlueDim  { 0xff3d6c8f };
    inline const juce::Colour lcdLight    { 0xffcdeafc };
    inline const juce::Colour lcdDark     { 0xff98cbea };
    inline const juce::Colour lcdInk      { 0xff0f3350 };
    inline const juce::Colour labelText   { 0xffb9c7d4 };
}

namespace nwp
{
inline juce::Font uiFont (float height, bool bold = false, float kerning = 0.0f)
{
    auto opts = juce::FontOptions (height).withKerningFactor (kerning);
    if (bold) opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

inline juce::Font lcdFont (float height, bool bold = false)
{
    auto opts = juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height,
                                   bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (opts);
}

//==============================================================================
class NorthWindLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    NorthWindLookAndFeel()
    {
        using namespace colours;
        setColour (juce::Slider::textBoxTextColourId, labelText);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1b2734));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff243a50));
        setColour (juce::TextButton::textColourOffId, labelText);
        setColour (juce::TextButton::textColourOnId, silverLight);
        setColour (juce::ToggleButton::textColourId, labelText);
    }

    //--------------------------------------------------------------------------
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace colours;
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
        const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto  centre = bounds.getCentre();
        const float arcR   = size * 0.5f - 2.0f;
        const float knobR  = arcR - juce::jmax (5.0f, size * 0.09f);
        const float angle  = startAngle + pos * (endAngle - startAngle);
        const bool  bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;

        // track
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff0a1118));
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // value arc with soft glow
        const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
        if (std::abs (angle - from) > 0.01f)
        {
            juce::Path val;
            val.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
            g.setColour (iceBlue.withAlpha (0.18f));
            g.strokePath (val, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (iceBlue);
            g.strokePath (val, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre.translated (0.0f, knobR * 0.12f)).expanded (1.5f));

        // silver skirt
        auto body = juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre);
        juce::ColourGradient skirt (silverLight, centre.x - knobR * 0.6f, centre.y - knobR * 0.8f,
                                    silverDark, centre.x + knobR * 0.7f, centre.y + knobR, true);
        skirt.addColour (0.45, silver);
        g.setGradientFill (skirt);
        g.fillEllipse (body);

        // knurling
        g.setColour (juce::Colour (0x22000000));
        const int ridges = 36;
        for (int i = 0; i < ridges; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) ridges;
            const auto p1 = centre.getPointOnCircumference (knobR - 0.5f, a);
            const auto p2 = centre.getPointOnCircumference (knobR * 0.86f, a);
            g.drawLine ({ p1, p2 }, 1.0f);
        }
        g.setColour (juce::Colour (0x55ffffff));
        g.drawEllipse (body.reduced (0.5f), 1.0f);

        // white cap
        auto cap = body.reduced (knobR * 0.2f);
        juce::ColourGradient capGrad (juce::Colours::white, cap.getX(), cap.getY(),
                                      juce::Colour (0xffd9e1e8), cap.getRight(), cap.getBottom(), false);
        g.setGradientFill (capGrad);
        g.fillEllipse (cap);
        g.setColour (juce::Colour (0x40000000));
        g.drawEllipse (cap, 0.8f);

        // pointer
        const auto tip  = centre.getPointOnCircumference (knobR * 0.74f, angle);
        const auto tail = centre.getPointOnCircumference (knobR * 0.22f, angle);
        g.setColour (juce::Colour (0xff1c3a56));
        g.drawLine ({ tail, tip }, juce::jmax (2.0f, size * 0.035f));

        if (slider.isMouseOverOrDragging() && slider.isEnabled())
        {
            g.setColour (iceBlue.withAlpha (0.12f));
            g.fillEllipse (body.expanded (2.0f));
        }
    }

    //--------------------------------------------------------------------------
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float, float, const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        using namespace colours;
        if (style != juce::Slider::LinearVertical)
        {
            LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, 0, 0, style, slider);
            return;
        }

        const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        const float cx = area.getCentreX();
        const float thumbH = 18.0f;

        // tick marks
        g.setColour (labelText.withAlpha (0.35f));
        for (int i = 0; i <= 10; ++i)
        {
            const float ty = area.getY() + thumbH * 0.5f + (area.getHeight() - thumbH) * (float) i / 10.0f;
            const float len = (i % 5 == 0) ? 7.0f : 4.0f;
            g.drawLine (area.getX() + 1.0f, ty, area.getX() + 1.0f + len, ty, 1.0f);
            g.drawLine (area.getRight() - 1.0f - len, ty, area.getRight() - 1.0f, ty, 1.0f);
        }

        // recessed slot
        auto slot = juce::Rectangle<float> (cx - 3.0f, area.getY() + thumbH * 0.5f, 6.0f, area.getHeight() - thumbH);
        g.setColour (juce::Colour (0xff05090d));
        g.fillRoundedRectangle (slot, 3.0f);
        g.setColour (juce::Colour (0x30ffffff));
        g.drawRoundedRectangle (slot.expanded (0.5f), 3.0f, 0.8f);

        // ice-blue fill below the thumb
        auto fill = slot.withTop (sliderPos).reduced (1.5f, 0.0f);
        g.setColour (iceBlue.withAlpha (0.2f));
        g.fillRoundedRectangle (fill.expanded (3.0f, 0.0f), 3.0f);
        g.setColour (iceBlue);
        g.fillRoundedRectangle (fill, 1.5f);

        // silver cap
        auto thumb = juce::Rectangle<float> ((float) juce::jmin (width - 4, 36), thumbH).withCentre ({ cx, sliderPos });
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (thumb.translated (0.0f, 2.0f), 3.0f);
        juce::ColourGradient cg (silverLight, thumb.getX(), thumb.getY(), silverDark, thumb.getX(), thumb.getBottom(), false);
        cg.addColour (0.5, silver);
        g.setGradientFill (cg);
        g.fillRoundedRectangle (thumb, 3.0f);
        g.setColour (juce::Colours::white);
        g.fillRect (thumb.withSizeKeepingCentre (thumb.getWidth() - 8.0f, 2.0f));
        g.setColour (juce::Colour (0x50000000));
        g.drawRoundedRectangle (thumb, 3.0f, 0.8f);

        if (slider.isMouseOverOrDragging())
        {
            g.setColour (iceBlue.withAlpha (0.15f));
            g.fillRoundedRectangle (thumb.expanded (2.0f), 4.0f);
        }
    }

    //--------------------------------------------------------------------------
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        using namespace colours;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = b.getToggleState();

        juce::ColourGradient bg (juce::Colour (on ? 0xff2a4058 : 0xff1f2b39), r.getX(), r.getY(),
                                 juce::Colour (on ? 0xff1a2b3d : 0xff121a24), r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 4.0f);

        g.setColour (on ? iceBlue.withAlpha (0.7f) : silverDark.withAlpha (over ? 0.8f : 0.45f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);

        if (down)
        {
            g.setColour (juce::Colour (0x22ffffff));
            g.fillRoundedRectangle (r, 4.0f);
        }

        // indicator LED
        if (b.getClickingTogglesState() || b.getRadioGroupId() != 0)
        {
            const auto led = juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ r.getX() + 8.0f, r.getCentreY() });
            if (on)
            {
                g.setColour (iceBlue.withAlpha (0.35f));
                g.fillEllipse (led.expanded (3.0f));
                g.setColour (juce::Colour (0xffdff3ff));
            }
            else
            {
                g.setColour (juce::Colour (0xff2a3a4a));
            }
            g.fillEllipse (led);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        using namespace colours;
        const bool on = b.getToggleState();
        g.setColour (on ? silverLight : labelText.withAlpha (0.85f));
        g.setFont (uiFont (juce::jmin (b.getWidth() < 90 ? 10.5f : 12.0f, (float) b.getHeight() * 0.48f), true, 0.04f));
        auto r = b.getLocalBounds();
        if (b.getClickingTogglesState() || b.getRadioGroupId() != 0)
            r.removeFromLeft (12);
        g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1, 0.8f);
    }
};
} // namespace nwp
