#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <vector>
#include <array>
#include <cmath>

//==============================================================================
// Các khối DSP nhỏ
struct DelayLine
{
    std::vector<float> b;
    int mask = 0, w = 0;

    void init (int maxLen)
    {
        int n = 16;
        while (n < maxLen + 8) n <<= 1;
        b.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    // d >= 1 : số mẫu lùi lại (nội suy tuyến tính)
    inline float read (float d) const
    {
        const int i = (int) d;
        const float f = d - (float) i;
        const float a = b[(size_t) ((w - i) & mask)];
        const float c = b[(size_t) ((w - i - 1) & mask)];
        return a + (c - a) * f;
    }
    inline void push (float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
};

struct AllpassFilter
{
    DelayLine d;
    int len = 1;
    void init (int n) { len = juce::jmax (1, n); d.init (len + 2); }
    void clear() { d.clear(); }
    inline float process (float x, float g)
    {
        const float del = d.read ((float) len);
        const float v = x - g * del;
        d.push (v);
        return del + g * v;
    }
};

//==============================================================================
class VangVietProcessor : public juce::AudioProcessor
{
public:
    VangVietProcessor();
    ~VangVietProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Vang Viet Reverb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    static constexpr int N = 8; // số đường trễ của mạng phản hồi (FDN)

    double fs = 44100.0;

    DelayLine predelay[2];
    AllpassFilter inAp[2][4];

    DelayLine line[N];
    AllpassFilter lateAp[N];
    float lp1[N] {}, lp2[N] {};
    float phase[N] {};
    float baseMs[N] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };

    float hcState[2] {}, lcState[2] {};
    float sizeS = 1.0f, preS = 0.0f;

    std::atomic<float>* pr (const char* id) { return apvts.getRawParameterValue (id); }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VangVietProcessor)
};
