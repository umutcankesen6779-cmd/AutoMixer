#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

#define TR(x) juce::String(juce::CharPointer_UTF8(x))

namespace amx
{
constexpr int kBands = 8;
constexpr std::array<float, kBands> kCenters { 60.f, 120.f, 250.f, 500.f, 1000.f, 2000.f, 4000.f, 8000.f };

struct RoleProfile
{
    const char* name;
    float hpf, lpf;
    std::array<float, kBands> eq;
    float thr, ratio, atk, rel, width, target, slope;
};
extern const std::array<RoleProfile, 9> kRoles;
constexpr int kMasterIndex = 8;

struct LearnResult
{
    std::array<float, kBands> bandDb {};
    float lufs = -70.f;
    bool valid = false;
};
} // namespace amx

class AutoMixerProcessor : public juce::AudioProcessor,
                           private juce::Timer,
                           private juce::AudioProcessorValueTreeState::Listener
{
public:
    AutoMixerProcessor();
    ~AutoMixerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AutoMixer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Ogrenme (Learn)
    void requestLearn (bool start) { learnCmd.store (start ? 1 : 2); }
    bool isLearning() const { return learningFlag.load(); }
    float getLearnSeconds() const { return learnSecs.load(); }
    juce::String getStatus() const { return status; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override { roleDirty.store (true); }
    void timerCallback() override;

    void setParam (const juce::String& id, float value);
    void applyRoleProfile (int idx);
    void applyLearn (const amx::LearnResult& r);
    int currentRole() const;

    // audio thread
    void handleLearnCommands();
    void analyse (const juce::AudioBuffer<float>&);
    void finalizeLearn();
    void updateDsp();

    // DSP
    using Filt = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filt hpf, lpf;
    std::array<Filt, amx::kBands> eq;
    juce::dsp::Compressor<float> comp;
    juce::dsp::Limiter<float> limiter;
    juce::SmoothedValue<float> gainSm, widthSm;
    double sr = 44100.0;
    float lastHpf = -1, lastLpf = -1, lastThr = 1e9f, lastRatio = -1, lastAtk = -1, lastRel = -1, lastCeil = 1e9f;
    std::array<float, amx::kBands> lastEq;

    std::atomic<float>*pHpf, *pLpf, *pThr, *pRatio, *pAtk, *pRel, *pWidth, *pGain, *pTarget, *pLimiter, *pCeil, *pRole;
    std::array<std::atomic<float>*, amx::kBands> pEq;

    // learn state (audio thread)
    static constexpr int kFftOrder = 12, kFftSize = 1 << kFftOrder;
    juce::dsp::FFT fft { kFftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) kFftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> fftData, fifo;
    int fifoPos = 0;
    std::vector<double> powerAcc;
    long frames = 0;
    struct KFilter
    {
        double b[2][3] {}, a[2][2] {}, hp[3] {}, hpA[2] {}, z1[2][2] {}, z2[2][2] {};
        void setup (double fs);
        double process (int ch, double x);
        void reset() { for (auto& r : z1) r[0] = r[1] = 0; for (auto& r : z2) r[0] = r[1] = 0; }
    } kf;
    std::vector<double> blockPowers;
    double blockSum = 0;
    int blockCount = 0, blockSamples = 17640;
    long learnedSamples = 0;
    bool learning = false;

    std::atomic<int> learnCmd { 0 };
    std::atomic<bool> learningFlag { false }, resultReady { false }, roleDirty { false };
    std::atomic<float> learnSecs { 0.f };
    amx::LearnResult pending;

    // message thread
    juce::String status;
    int lastRoleApplied = 7;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AutoMixerProcessor)
};
