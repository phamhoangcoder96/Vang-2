#pragma once
#include "PluginProcessor.h"

// Chuyển chuỗi UTF-8 (tiếng Việt) sang juce::String đúng cách
inline juce::String VN (const char* s) { return juce::String::fromUTF8 (s); }

//==============================================================================
class VietLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VietLookAndFeel()
    {
        setDefaultSansSerifTypefaceName ("Segoe UI");
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff3a0a0a));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xfff7931e));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff8a2a10));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (0xfff7931e));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff2a0606));
        setColour (juce::PopupMenu::textColourId, juce::Colour (0xfff7931e));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff7a1a10));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
        const auto c = r.getCentre();
        const float ang = startAngle + pos * (endAngle - startAngle);
        auto col = s.findColour (juce::Slider::rotarySliderFillColourId);

        if (s.getName() == "decay")
        {
            // núm lớn nhiều vòng màu
            const juce::Colour rings[] = { juce::Colour (0xffb01818), juce::Colour (0xffd8341c),
                                           juce::Colour (0xfff05a24), juce::Colour (0xfff7931e),
                                           juce::Colour (0xffffb43c), juce::Colour (0xffffd070) };
            for (int i = 0; i < 6; ++i)
            {
                const float rr = rad * (1.0f - 0.085f * (float) i);
                g.setColour (rings[i]);
                g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
            }
            const float inner = rad * 0.5f;
            g.setColour (juce::Colours::black);
            g.fillEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2);
            g.setColour (juce::Colour (0xff1a0000));
            g.drawLine (juce::Line<float> (c.getPointOnCircumference (rad * 0.55f, ang),
                                           c.getPointOnCircumference (rad * 1.0f, ang)), 5.0f);
        }
        else
        {
            g.setColour (col);
            g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
            g.setColour (col.darker (0.5f));
            g.drawEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2, 1.5f);
            g.setColour (juce::Colour (0xff1a0000));
            g.drawLine (juce::Line<float> (c.getPointOnCircumference (rad * 0.3f, ang),
                                           c.getPointOnCircumference (rad * 0.95f, ang)), 3.5f);
        }
    }
};

//==============================================================================
class VangVietEditor : public juce::AudioProcessorEditor
{
public:
    explicit VangVietEditor (VangVietProcessor&);
    ~VangVietEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        int cx = 0, top = 0;
    };

    void addKnob (Knob& k, const char* id, const char* title, const char* suffix,
                  int decimals, juce::Colour col, int cx, int top);
    void applyPreset (int index);

    VangVietProcessor& proc;
    VietLookAndFeel laf;

    Knob mix, pre, decay, hf, hs, bf, bm, size, ed, ld, mr, md, hc, lc;
    juce::ComboBox presetBox, colorBox;
    juce::Label presetLabel, colorLabel, desc;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> colorAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VangVietEditor)
};
