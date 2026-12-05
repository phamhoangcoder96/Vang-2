#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;
using Range = juce::NormalisableRange<float>;

//==============================================================================
APVTS::ParameterLayout VangVietProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto add = [&] (const char* id, const char* name, float lo, float hi, float def)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, Range (lo, hi), def));
    };
    auto addC = [&] (const char* id, const char* name, float lo, float hi, float def, float centre)
    {
        Range r (lo, hi);
        r.setSkewForCentre (centre);
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def));
    };

    add  ("mix",       "Do vang",        0.0f,   100.0f, 30.0f);
    add  ("predelay",  "Tre truoc",      0.0f,   500.0f, 20.0f);
    addC ("decay",     "Thoi gian vang", 0.2f,    30.0f, 2.5f, 3.0f);
    addC ("hifreq",    "Tan so cao",   1000.0f, 16000.0f, 6000.0f, 5000.0f);
    add  ("hishelf",   "Giam cao",      -24.0f,    0.0f, -3.0f);
    addC ("bassfreq",  "Tan so tram",   100.0f, 1000.0f, 400.0f, 350.0f);
    add  ("bassmult",  "He so tram",      0.5f,    2.5f, 1.2f);
    add  ("size",      "Kich thuoc",      0.3f,    2.0f, 1.0f);
    add  ("ediff",     "Khuech tan som",  0.0f,  100.0f, 80.0f);
    add  ("ldiff",     "Khuech tan muon", 0.0f,  100.0f, 80.0f);
    addC ("modrate",   "Toc do bien dieu", 0.1f,   5.0f, 1.0f, 1.0f);
    add  ("moddepth",  "Do sau bien dieu", 0.0f, 100.0f, 30.0f);
    addC ("highcut",   "Cat cao",      1000.0f, 20000.0f, 12000.0f, 7000.0f);
    addC ("lowcut",    "Cat thap",       20.0f, 1000.0f, 40.0f, 150.0f);

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "color", 1 }, "Mau sac",
        juce::StringArray { "Hien dai", "Thap nien 1980", "Thap nien 1970" }, 0));

    return { p.begin(), p.end() };
}

VangVietProcessor::VangVietProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool VangVietProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == l.getMainInputChannelSet();
}

void VangVietProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;

    for (auto& d : predelay) d.init ((int) (0.55 * fs));

    const int apLen[2][4] = { { 142, 107, 379, 277 }, { 151, 113, 367, 263 } };
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < 4; ++k)
            inAp[c][k].init ((int) (apLen[c][k] * fs / 44100.0));

    const int lateLen[N] = { 113, 149, 181, 211, 233, 263, 293, 317 };
    for (int i = 0; i < N; ++i)
    {
        line[i].init ((int) (0.30 * fs));
        lateAp[i].init ((int) (lateLen[i] * fs / 44100.0));
        lp1[i] = lp2[i] = 0.0f;
        phase[i] = juce::MathConstants<float>::twoPi * (float) i / (float) N;
    }
    hcState[0] = hcState[1] = lcState[0] = lcState[1] = 0.0f;
    sizeS = pr ("size")->load();
    preS  = pr ("predelay")->load() * 0.001f * (float) fs;
}

//==============================================================================
void VangVietProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    if (numCh == 0) return;

    const float fsf = (float) fs;
    const float twoPi = juce::MathConstants<float>::twoPi;

    // ---- đọc tham số
    const float mix      = pr ("mix")->load() * 0.01f;
    const float preT     = pr ("predelay")->load() * 0.001f * fsf;
    const float decay    = juce::jmax (0.1f, pr ("decay")->load());
    const float hiFreq   = pr ("hifreq")->load();
    const float shelf    = std::pow (10.0f, pr ("hishelf")->load() / 20.0f);
    const float bassFreq = pr ("bassfreq")->load();
    const float bassMult = pr ("bassmult")->load();
    const float sizeT    = pr ("size")->load();
    const float apE      = pr ("ediff")->load() * 0.01f * 0.7f;
    const float apL      = pr ("ldiff")->load() * 0.01f * 0.6f;
    const float modRate  = pr ("modrate")->load();
    const int   color    = (int) pr ("color")->load();

    float modScale = 0.002f; // tối đa ~2ms
    float hcFreq = pr ("highcut")->load();
    if (color == 1) hcFreq = juce::jmin (hcFreq, 14000.0f);
    if (color == 2) { hcFreq = juce::jmin (hcFreq, 10000.0f); modScale = 0.0028f; }
    const float modDepth = pr ("moddepth")->load() * 0.01f * modScale * fsf;
    const float lcFreq = pr ("lowcut")->load();

    auto coef = [&] (float f) { return 1.0f - std::exp (-twoPi * juce::jmin (f, 0.45f * fsf) / fsf); };
    const float aHigh = coef (hiFreq), aBass = coef (bassFreq);
    const float aHC = coef (hcFreq), aLC = coef (lcFreq);

    // ---- hệ số suy giảm của từng đường trễ (theo thời gian vang mong muốn)
    float g[N], lowRatio[N], baseSamp[N];
    for (int i = 0; i < N; ++i)
    {
        const float dSec = baseMs[i] * 0.001f * sizeS;
        float gm = std::pow (10.0f, -3.0f * dSec / decay);
        float gl = std::pow (10.0f, -3.0f * dSec / (decay * bassMult));
        gm = juce::jmin (gm, 0.9995f);
        gl = juce::jmin (gl, 0.9995f);
        g[i] = gm;
        lowRatio[i] = gl / gm - 1.0f;
        baseSamp[i] = baseMs[i] * 0.001f * fsf;
    }

    const float norm = 0.35355339f; // 1/sqrt(8)
    float* ch[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int n = 0; n < numSamples; ++n)
    {
        const float dryL = ch[0][n];
        const float dryR = ch[1] ? ch[1][n] : dryL;

        sizeS += 0.0004f * (sizeT - sizeS);
        preS  += 0.0004f * (preT - preS);

        // tiền trễ
        predelay[0].push (dryL);
        predelay[1].push (dryR);
        float aL = predelay[0].read (preS + 1.0f);
        float aR = predelay[1].read (preS + 1.0f);

        // khuếch tán sớm
        for (int k = 0; k < 4; ++k)
        {
            aL = inAp[0][k].process (aL, apE);
            aR = inAp[1][k].process (aR, apE);
        }

        // đọc các đường trễ + lọc tắt dần
        float y[N];
        for (int i = 0; i < N; ++i)
        {
            const float lfo = std::sin (phase[i]);
            phase[i] += twoPi * modRate * (0.8f + 0.07f * (float) i) / fsf;
            if (phase[i] > twoPi) phase[i] -= twoPi;

            float d = baseSamp[i] * sizeS + lfo * modDepth;
            d = juce::jmax (2.0f, d);
            float x = line[i].read (d);

            lp1[i] += aBass * (x - lp1[i]);          // chỉnh độ vang vùng trầm
            x += lp1[i] * lowRatio[i];

            lp2[i] += aHigh * (x - lp2[i]);          // hấp thụ vùng cao
            x += (x - lp2[i]) * (shelf - 1.0f);

            x *= g[i];
            y[i] = lateAp[i].process (x, apL);       // khuếch tán muộn
        }

        // đầu ra stereo
        const float wetL = 0.35f * (y[0] + y[2] + y[4] + y[6]);
        const float wetR = 0.35f * (y[1] - y[3] + y[5] - y[7]);

        // ma trận Hadamard 8x8
        for (int s = 1; s < N; s <<= 1)
            for (int i = 0; i < N; i += s << 1)
                for (int j = i; j < i + s; ++j)
                {
                    const float a = y[j], b = y[j + s];
                    y[j] = a + b;
                    y[j + s] = a - b;
                }

        for (int i = 0; i < N; ++i)
        {
            const float inj = (i & 1) ? aR : aL;
            line[i].push (y[i] * norm + inj * 0.5f);
        }

        // EQ đầu ra
        float wet[2] = { wetL, wetR };
        for (int c = 0; c < 2; ++c)
        {
            hcState[c] += aHC * (wet[c] - hcState[c]);
            float v = hcState[c];
            lcState[c] += aLC * (v - lcState[c]);
            wet[c] = v - lcState[c];
        }

        if (ch[1])
        {
            ch[0][n] = dryL * (1.0f - mix) + wet[0] * mix;
            ch[1][n] = dryR * (1.0f - mix) + wet[1] * mix;
        }
        else
            ch[0][n] = dryL * (1.0f - mix) + 0.5f * (wet[0] + wet[1]) * mix;
    }
}

//==============================================================================
juce::AudioProcessorEditor* VangVietProcessor::createEditor() { return new VangVietEditor (*this); }

void VangVietProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void VangVietProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VangVietProcessor(); }
