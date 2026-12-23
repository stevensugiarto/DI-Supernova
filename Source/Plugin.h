#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

struct OnePole {
    float z = 0;
    float lp(float x, float a) { z += a * (x - z); return z; }
    float hp(float x, float a) { return x - lp(x, a); }
};

class Supernova : public juce::AudioProcessor {
public:
    Supernova();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DI Supernova"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }

    void loadPreset(int);
    juce::String presetName() const;
    juce::AudioProcessorValueTreeState state;
    int preset = 0;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void processChunk(juce::dsp::AudioBlock<float>);
    float value(const char* id) const { return state.getRawParameterValue(id)->load(); }

    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> delay { 4096 };
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> drive, destroy, blend, output, active;
    OnePole inHp[2], octDc[2], tone1[2], tone2[2], dc[2];
    float env = 0, gateGain = 1;
    double rate = 44100;
    int maxBlock = 512;
};
