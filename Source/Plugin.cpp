#include "Plugin.h"
#include "Editor.h"
namespace {
struct Preset { const char* name; float fuzz, blend, gate; bool destroy; float output; };
const Preset presets[] = {
    { "Default",            0, 100, 50, false,  0 },
    { "Nebula Growl",      30,  70, 40, false,  0 },
    { "Black Hole Sludge", 80,  85, 55, false, -3 },
    { "Pulsar Lead",       65, 100, 60, true,  -4 },
    { "Supernova Destroy",100, 100, 70, true,  -6 } };
float coef(double hz, double sr) { return (float) (1.0 - std::exp(-juce::MathConstants<double>::twoPi * hz / sr)); }
}

juce::AudioProcessorValueTreeState::ParameterLayout Supernova::layout() {
    using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using ID = juce::ParameterID;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<F>(ID{"fuzz",1},   "Fuzz",   0.0f, 100.0f, 0.0f),
          std::make_unique<F>(ID{"blend",1},  "Blend",  0.0f, 100.0f, 100.0f),
          std::make_unique<F>(ID{"gate",1},   "Gate",   0.0f, 100.0f, 50.0f),
          std::make_unique<B>(ID{"destroy",1},"Destroy", false),
          std::make_unique<B>(ID{"bypass",1}, "Bypass",  false),
          std::make_unique<F>(ID{"output",1}, "Output", -24.0f, 12.0f, 0.0f));
    return l;
}

Supernova::Supernova()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "STATE", layout()) {}

bool Supernova::isBusesLayoutSupported(const BusesLayout& b) const {
    auto out = b.getMainOutputChannelSet();
    return out == b.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void Supernova::prepareToPlay(double sr, int block) {
    rate = sr; maxBlock = juce::jmax(1, block);
    auto ch = (juce::uint32) juce::jmax(1, getTotalNumInputChannels());
    os = std::make_unique<juce::dsp::Oversampling<float>>(ch, 2,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os->initProcessing((size_t) maxBlock);
    int latency = juce::roundToInt(os->getLatencyInSamples());
    setLatencySamples(latency);
    delay.prepare({ sr, (juce::uint32) maxBlock, ch });
    delay.setDelay((float) latency);
    dry.setSize((int) ch, maxBlock);
    drive.reset(sr * 4, 0.03); destroy.reset(sr * 4, 0.02);
    for (auto* s : { &blend, &output, &active }) s->reset(sr, 0.02);
    drive.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(6.0f + 0.4f * value("fuzz")));
    destroy.setCurrentAndTargetValue(value("destroy"));
    blend.setCurrentAndTargetValue(value("blend") * 0.01f);
    output.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(value("output")));
    active.setCurrentAndTargetValue(1.0f - value("bypass"));
    for (int c = 0; c < 2; ++c) inHp[c] = octDc[c] = tone1[c] = tone2[c] = dc[c] = {};
    env = 0; gateGain = 1;
}

void Supernova::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    juce::dsp::AudioBlock<float> all(buffer);
    for (size_t start = 0; start < all.getNumSamples(); start += (size_t) maxBlock)
        processChunk(all.getSubBlock(start, juce::jmin((size_t) maxBlock, all.getNumSamples() - start)));
}

void Supernova::processChunk(juce::dsp::AudioBlock<float> block) {
    const int n = (int) block.getNumSamples(), ch = juce::jmin(2, (int) block.getNumChannels());
    drive.setTargetValue(juce::Decibels::decibelsToGain(6.0f + 0.4f * value("fuzz")));
    destroy.setTargetValue(value("destroy"));
    blend.setTargetValue(value("blend") * 0.01f);
    output.setTargetValue(juce::Decibels::decibelsToGain(value("output")));
    active.setTargetValue(1.0f - value("bypass"));

    const float gate = value("gate");
    const float threshold = gate <= 0 ? 0.0f : juce::Decibels::decibelsToGain(-80.0f + 0.5f * gate);
    const float release = coef(8, rate), open = coef(300, rate), close = coef(15, rate);
    for (int i = 0; i < n; ++i) {
        float peak = 0;
        for (int c = 0; c < ch; ++c) peak = juce::jmax(peak, std::abs(block.getSample(c, i)));
        env = peak > env ? peak : env + release * (peak - env);
        const float target = env >= threshold ? 1.0f : 0.0f;
        gateGain += (target > gateGain ? open : close) * (target - gateGain);
        for (int c = 0; c < ch; ++c) {
            const float x = block.getSample(c, i);
            delay.pushSample(c, x);
            dry.setSample(c, i, delay.popSample(c));
            block.setSample(c, i, inHp[c].hp(x * gateGain, coef(35, rate)));
        }
    }

    auto up = os->processSamplesUp(block);
    const float dcA = coef(30, rate * 4);
    for (size_t i = 0; i < up.getNumSamples(); ++i) {
        const float g = drive.getNextValue(), d = destroy.getNextValue();
        for (int c = 0; c < ch; ++c) {
            float x = up.getSample(c, (int) i);
            // octave-up sebelum clipping agar oktafnya tetap terdengar
            const float oct = octDc[c].hp(std::abs(x), dcA) * 1.6f + 0.3f * x;
            x += d * (oct - x);
            const float a = std::tanh(x * g * (1.0f + 3.0f * d) + 0.25f) - 0.245f;
            const float b = a * 2.5f;
            up.setSample(c, (int) i, b / (1.0f + std::abs(b)));
        }
    }
    os->processSamplesDown(block);

    for (int i = 0; i < n; ++i) {
        const float mix = blend.getNextValue(), gain = output.getNextValue(), on = active.getNextValue();
        for (int c = 0; c < ch; ++c) {
            float wet = tone2[c].lp(tone1[c].lp(block.getSample(c, i), coef(7000, rate)), coef(7000, rate));
            wet = dc[c].hp(wet, coef(20, rate)) * 0.6f;
            const float clean = dry.getSample(c, i);
            const float fx = (clean + mix * (wet - clean)) * gain;
            block.setSample(c, i, clean + on * (fx - clean));
        }
    }
}

void Supernova::loadPreset(int i) {
    const int count = (int) std::size(presets);
    preset = (i % count + count) % count;
    const auto& p = presets[preset];
    auto set = [this](const char* id, float v) {
        auto* param = state.getParameter(id);
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(v));
        param->endChangeGesture();
    };
    set("fuzz", p.fuzz); set("blend", p.blend); set("gate", p.gate);
    set("destroy", p.destroy); set("output", p.output);
}
juce::String Supernova::presetName() const { return juce::String(presets[preset].name).toUpperCase(); }

void Supernova::getStateInformation(juce::MemoryBlock& data) {
    auto tree = state.copyState();
    tree.setProperty("preset", preset, nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary(*xml, data);
}
void Supernova::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) {
        auto tree = juce::ValueTree::fromXml(*xml);
        if (! tree.hasType(state.state.getType())) return;
        preset = juce::jlimit(0, (int) std::size(presets) - 1, (int) tree.getProperty("preset", 0));
        state.replaceState(tree);
    }
}
juce::AudioProcessorEditor* Supernova::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Supernova(); }
