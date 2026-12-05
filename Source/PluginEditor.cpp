#include "PluginEditor.h"

namespace
{
    const char* kIds[14] = { "mix", "predelay", "decay", "hifreq", "hishelf", "bassfreq", "bassmult",
                             "size", "ediff", "ldiff", "modrate", "moddepth", "highcut", "lowcut" };

    struct Preset { const char* name; const char* desc; float v[14]; };

    const Preset kPresets[] =
    {
        { "Mặc định",         "Mặc định: hồi âm cân bằng, phù hợp hầu hết nguồn âm.",
          { 30, 20, 2.5f, 6000, -3, 400, 1.2f, 1.0f, 80, 80, 1.0f, 30, 12000, 40 } },
        { "Phòng nhỏ",        "Phòng nhỏ: vang ngắn, gần gũi, tạo độ dày nhẹ cho giọng hát.",
          { 25, 5, 0.8f, 8000, -2, 300, 1.0f, 0.5f, 70, 70, 0.6f, 20, 14000, 60 } },
        { "Phòng hòa nhạc",   "Phòng hòa nhạc: vang chậm, mật độ phản xạ đầu thấp, âm sắc tối, điều biến dày.",
          { 30, 20, 4.0f, 6000, -6, 700, 1.5f, 1.0f, 100, 100, 2.5f, 38, 8000, 10 } },
        { "Nhà thờ lớn",      "Nhà thờ lớn: không gian rộng, vang rất dài và mềm.",
          { 35, 40, 8.0f, 5000, -6, 500, 1.4f, 1.8f, 90, 100, 0.8f, 35, 9000, 60 } },
        { "Tấm kim loại (Plate)", "Plate: vang sáng, mịn, rất hợp cho giọng hát và trống snare.",
          { 22, 10, 2.0f, 10000, -1, 250, 0.8f, 0.7f, 100, 100, 1.5f, 25, 16000, 120 } },
        { "Hang động",        "Hang động: vang cực dài, tối và huyền ảo, nhiều điều biến.",
          { 40, 60, 12.0f, 3500, -8, 600, 1.6f, 2.0f, 70, 90, 0.4f, 50, 6000, 80 } },
    };

    juce::Font vf (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Segoe UI", h, bold ? juce::Font::bold : juce::Font::plain));
    }

    const juce::Colour cOrange (0xfff7931e), cRed (0xffd2232a), cBack1 (0xff2e0606), cBack2 (0xff140000);
}

//==============================================================================
void VangVietEditor::addKnob (Knob& k, const char* id, const char* title, const char* suffix,
                              int decimals, juce::Colour col, int cx, int top)
{
    k.cx = cx; k.top = top;
    k.slider.setName (id);
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 96, 20);
    k.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, col);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setNumDecimalPlacesToDisplay (decimals);
        k.slider.setLookAndFeel (&laf);
    addAndMakeVisible (k.slider);

    k.label.setText (VN (title), juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, juce::Colours::white);
    k.label.setFont (vf (15.0f, true));
    addAndMakeVisible (k.label);

    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    const juce::String suf = VN (suffix);
    k.slider.textFromValueFunction = [decimals, suf] (double v) { return juce::String (v, decimals) + suf; };
    k.slider.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.-").getDoubleValue(); };
    k.slider.updateText();
    if (auto* p = proc.apvts.getParameter (id))
        k.slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

VangVietEditor::VangVietEditor (VangVietProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    const juce::Colour orange (0xfff7931e), red (0xffe8501e), crimson (0xffc42a38), dark (0xffa00c0c);

    addKnob (mix,   "mix",      "ĐỘ VANG",   " %",   1, red,    65, 128);
    addKnob (pre,   "predelay", "TRỄ TRƯỚC", " ms",  1, red,    65, 250);
    addKnob (decay, "decay",    "THỜI GIAN VANG", " s", 2, orange, 215, 128);

    addKnob (hf, "hifreq",   "Tần số cao",  " Hz", 0, orange, 355, 150);
    addKnob (hs, "hishelf",  "Giảm cao",    " dB", 1, orange, 455, 150);
    addKnob (bf, "bassfreq", "Tần số trầm", " Hz", 0, orange, 355, 262);
    addKnob (bm, "bassmult", "Hệ số trầm",  " X",  2, orange, 455, 262);

    addKnob (size, "size",   "Kích thước",  "",    2, orange, 560, 150);

    addKnob (ed, "ediff",    "Sớm",         " %",  1, red, 660, 150);
    addKnob (ld, "ldiff",    "Muộn",        " %",  1, red, 660, 262);

    addKnob (mr, "modrate",  "Tốc độ",      " Hz", 2, crimson, 760, 150);
    addKnob (md, "moddepth", "Độ sâu",      " %",  1, crimson, 760, 262);

    addKnob (hc, "highcut",  "Cắt cao",     " Hz", 0, dark, 860, 150);
    addKnob (lc, "lowcut",   "Cắt thấp",    " Hz", 0, dark, 860, 262);

    // Cài sẵn
    for (int i = 0; i < (int) std::size (kPresets); ++i)
        presetBox.addItem (VN (kPresets[i].name), i + 1);
    presetBox.setText (VN ("Chọn cài sẵn..."), juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) applyPreset (idx);
    };
    addAndMakeVisible (presetBox);

    colorBox.addItemList (juce::StringArray { VN ("Hiện đại"), VN ("Thập niên 1980"), VN ("Thập niên 1970") }, 1);
    addAndMakeVisible (colorBox);
    colorAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "color", colorBox);

    for (auto* l : { &presetLabel, &colorLabel })
    {
        l->setColour (juce::Label::textColourId, juce::Colours::white);
        l->setFont (vf (17.0f, true));
        addAndMakeVisible (l);
    }
    presetLabel.setText (VN ("CÀI SẴN:"), juce::dontSendNotification);
    colorLabel.setText (VN ("MÀU ÂM:"), juce::dontSendNotification);

    desc.setColour (juce::Label::textColourId, juce::Colours::white);
    desc.setFont (vf (15.0f));
    desc.setText (VN ("Kéo núm để chỉnh. Nhấp đúp vào núm để về giá trị mặc định."), juce::dontSendNotification);
    addAndMakeVisible (desc);

    setSize (940, 490); // phải đặt SAU KHI đã tạo xong các núm
}

VangVietEditor::~VangVietEditor()
{
    for (auto* k : { &mix, &pre, &decay, &hf, &hs, &bf, &bm, &size, &ed, &ld, &mr, &md, &hc, &lc })
        k->slider.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void VangVietEditor::applyPreset (int index)
{
    const auto& pr = kPresets[index];
    for (int i = 0; i < 14; ++i)
        if (auto* p = proc.apvts.getParameter (kIds[i]))
            p->setValueNotifyingHost (p->convertTo0to1 (pr.v[i]));
    desc.setText (VN (pr.desc), juce::dontSendNotification);
}

//==============================================================================
void VangVietEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (cBack1, 0, 0, cBack2, 0, (float) getHeight(), false));
    g.fillAll();

    juce::AttributedString title;
    title.append (VN ("Vang "), vf (46.0f, true), cOrange);
    title.append (VN ("Việt "), vf (46.0f, true), cRed);
    title.append (VN ("Reverb"), vf (46.0f, true), cOrange);
    title.draw (g, juce::Rectangle<float> (25.0f, 14.0f, 560.0f, 64.0f));

    g.setColour (cOrange);
    g.setFont (vf (15.0f, true));
    g.drawText (VN ("Phiên bản 1.0"), getWidth() - 260, 22, 235, 20, juce::Justification::right);
    g.drawText (VN ("Plugin hồi âm — giao diện tiếng Việt"), getWidth() - 360, 42, 335, 20, juce::Justification::right);

    struct Panel { const char* name; int x, w; juce::Colour c; };
    const Panel panels[] = {
        { "HẤP THỤ ÂM", 305, 200, juce::Colour (0xfff7a83c) },
        { "HÌNH DÁNG",  515,  90, juce::Colour (0xfff7931e) },
        { "KHUẾCH TÁN", 615,  90, juce::Colour (0xffee5a22) },
        { "ĐIỀU BIẾN",  715,  90, juce::Colour (0xffc42a38) },
        { "CÂN BẰNG",   815,  90, juce::Colour (0xffa00c0c) },
    };
    for (auto& p : panels)
    {
        g.setColour (p.c);
        g.drawRoundedRectangle ((float) p.x, 118.0f, (float) p.w, 258.0f, 14.0f, 2.5f);
        g.setFont (vf (16.0f, true));
        g.setColour (juce::Colours::white);
        g.drawText (VN (p.name), p.x, 122, p.w, 22, juce::Justification::centred);
    }
}

void VangVietEditor::resized()
{
    auto place = [] (Knob& k, int w = 90, int h = 94)
    {
        k.label.setBounds (k.cx - w / 2, k.top, w, 20);
        k.slider.setBounds (k.cx - w / 2, k.top + 18, w, h);
    };
    for (auto* k : { &mix, &pre, &hf, &hs, &bf, &bm, &size, &ed, &ld, &mr, &md, &hc, &lc })
        place (*k);

    decay.label.setBounds (130, decay.top, 170, 20);
    decay.slider.setBounds (130, decay.top + 18, 170, 196);

    presetLabel.setBounds (25, 392, 90, 28);
    presetBox.setBounds (115, 392, 200, 28);
    colorLabel.setBounds (350, 392, 90, 28);
    colorBox.setBounds (440, 392, 170, 28);
    desc.setBounds (25, 436, 890, 36);
}
