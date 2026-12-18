#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace amx
{
//                                          name     hpf  lpf     eq(60,120,250,500,1k,2k,4k,8k)          thr  rat atk  rel  wid  tgt  slope
const std::array<RoleProfile, 9> kRoles { {
    { "Kick",   30,  20000, { 2, 0, -3, 0, 0, 0, 1.5f, 0 },       -16, 3.0f, 10, 80,  0.0f, -18, -6.0f },
    { "Bass",   30,  6000,  { 0, 1.5f, -2, 0, 1, 0, 0, 0 },       -18, 3.5f, 20, 120, 0.0f, -19, -9.0f },
    { "Davul",  30,  20000, { 0, 0, -2, 0, 0, 0, 1.5f, 0 },       -18, 2.5f, 25, 120, 1.0f, -20, -4.0f },
    { "Vokal",  90,  20000, { 0, 0, -1, -1, 0, 1.5f, 0, 1.5f },   -20, 3.0f, 10, 100, 0.9f, -17, -3.5f },
    { "Pad",    120, 12000, { 0, 0, -3, 0, 0, -1, 0, 0 },         0,   1.0f, 20, 150, 1.4f, -26, -5.5f },
    { "Synth",  100, 14000, { 0, 0, -2, 0, 0, 0, 1, 0 },          -20, 2.0f, 20, 150, 1.2f, -23, -5.0f },
    { "FX",     150, 20000, { 0, 0, 0, 0, 0, 0, 0, 0 },           0,   1.0f, 20, 150, 1.3f, -28, -4.5f },
    { "Diger",  40,  20000, { 0, 0, -1.5f, 0, 0, 0, 0, 0 },       0,   1.0f, 20, 150, 1.0f, -22, -4.5f },
    { "Master", 25,  20000, { 0, 0, 0, 0, 0, 0, 0, 0 },           -20, 1.5f, 30, 150, 1.0f, -14, -4.5f },
} };
}

static const char* eqIds[amx::kBands] = { "eq0", "eq1", "eq2", "eq3", "eq4", "eq5", "eq6", "eq7" };

juce::AudioProcessorValueTreeState::ParameterLayout AutoMixerProcessor::createLayout()
{
    using namespace juce;
    using PID = ParameterID;
    const auto& d = amx::kRoles[7];
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    StringArray roles;
    for (auto& r : amx::kRoles) roles.add (r.name);
    p.push_back (std::make_unique<AudioParameterChoice> (PID { "role", 1 }, "Rol", roles, 7));

    p.push_back (std::make_unique<AudioParameterFloat> (PID { "hpf", 1 }, "HPF", NormalisableRange<float> (20.f, 400.f, 0.1f, 0.4f), d.hpf));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "lpf", 1 }, "LPF", NormalisableRange<float> (2000.f, 20000.f, 1.f, 0.4f), d.lpf));
    for (int i = 0; i < amx::kBands; ++i)
        p.push_back (std::make_unique<AudioParameterFloat> (PID { eqIds[i], 1 }, String ((int) amx::kCenters[(size_t) i]) + " Hz",
                                                            NormalisableRange<float> (-12.f, 12.f, 0.1f), d.eq[(size_t) i]));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "thr", 1 }, "Esik", NormalisableRange<float> (-40.f, 0.f, 0.1f), d.thr));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "ratio", 1 }, "Oran", NormalisableRange<float> (1.f, 10.f, 0.1f), d.ratio));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "atk", 1 }, "Attack", NormalisableRange<float> (1.f, 100.f, 0.1f, 0.5f), d.atk));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "rel", 1 }, "Release", NormalisableRange<float> (10.f, 500.f, 1.f, 0.5f), d.rel));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "width", 1 }, "Genislik", NormalisableRange<float> (0.f, 2.f, 0.01f), d.width));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "gain", 1 }, "Cikis (dB)", NormalisableRange<float> (-30.f, 30.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "target", 1 }, "Hedef LUFS", NormalisableRange<float> (-30.f, -4.f, 0.1f), d.target));
    p.push_back (std::make_unique<AudioParameterBool> (PID { "limiter", 1 }, "Limiter", false));
    p.push_back (std::make_unique<AudioParameterFloat> (PID { "ceil", 1 }, "Tavan (dB)", NormalisableRange<float> (-6.f, 0.f, 0.1f), -1.f));
    return { p.begin(), p.end() };
}

AutoMixerProcessor::AutoMixerProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pHpf = apvts.getRawParameterValue ("hpf");     pLpf = apvts.getRawParameterValue ("lpf");
    pThr = apvts.getRawParameterValue ("thr");     pRatio = apvts.getRawParameterValue ("ratio");
    pAtk = apvts.getRawParameterValue ("atk");     pRel = apvts.getRawParameterValue ("rel");
    pWidth = apvts.getRawParameterValue ("width"); pGain = apvts.getRawParameterValue ("gain");
    pTarget = apvts.getRawParameterValue ("target"); pLimiter = apvts.getRawParameterValue ("limiter");
    pCeil = apvts.getRawParameterValue ("ceil");   pRole = apvts.getRawParameterValue ("role");
    for (int i = 0; i < amx::kBands; ++i) pEq[(size_t) i] = apvts.getRawParameterValue (eqIds[i]);
    lastEq.fill (1e9f);
    apvts.addParameterListener ("role", this);
    status = TR ("Hazır. Rolü seç, şarkıyı çal ve ÖĞREN'e bas.");
    startTimerHz (10);
}

bool AutoMixerProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AutoMixerProcessor::KFilter::setup (double fs)
{
    // ITU-R BS.1770 K-agirlik
    {
        const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
        const double a0 = 1.0 + K / Q + K * K;
        for (int c = 0; c < 2; ++c)
        {
            b[c][0] = (Vh + Vb * K / Q + K * K) / a0;
            b[c][1] = 2.0 * (K * K - Vh) / a0;
            b[c][2] = (Vh - Vb * K / Q + K * K) / a0;
            a[c][0] = 2.0 * (K * K - 1.0) / a0;
            a[c][1] = (1.0 - K / Q + K * K) / a0;
        }
    }
    {
        const double f0 = 38.13547087602444, Q = 0.5003270373238773;
        const double K = std::tan (juce::MathConstants<double>::pi * f0 / fs);
        const double a0 = 1.0 + K / Q + K * K;
        hp[0] = 1.0; hp[1] = -2.0; hp[2] = 1.0;
        hpA[0] = 2.0 * (K * K - 1.0) / a0;
        hpA[1] = (1.0 - K / Q + K * K) / a0;
    }
    reset();
}

double AutoMixerProcessor::KFilter::process (int ch, double x)
{
    // asama 1 (shelf), transposed DF2
    double y = b[ch][0] * x + z1[ch][0];
    z1[ch][0] = b[ch][1] * x - a[ch][0] * y + z2[ch][0];
    z2[ch][0] = b[ch][2] * x - a[ch][1] * y;
    // asama 2 (yuksek geciren)
    double o = hp[0] * y + z1[ch][1];
    z1[ch][1] = hp[1] * y - hpA[0] * o + z2[ch][1];
    z2[ch][1] = hp[2] * y - hpA[1] * o;
    return o;
}

void AutoMixerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    hpf.prepare (spec); lpf.prepare (spec);
    for (auto& e : eq) e.prepare (spec);
    comp.prepare (spec); limiter.prepare (spec);
    hpf.reset(); lpf.reset();
    for (auto& e : eq) e.reset();
    comp.reset(); limiter.reset();
    lastHpf = lastLpf = lastThr = lastRatio = lastAtk = lastRel = lastCeil = -12345.f;
    lastEq.fill (1e9f);
    gainSm.reset (sampleRate, 0.03); widthSm.reset (sampleRate, 0.03);
    gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pGain->load()));
    widthSm.setCurrentAndTargetValue (pWidth->load());
    fftData.assign ((size_t) kFftSize * 2, 0.f);
    fifo.assign ((size_t) kFftSize, 0.f);
    powerAcc.assign ((size_t) kFftSize / 2 + 1, 0.0);
    blockSamples = (int) (0.4 * sampleRate);
    blockPowers.clear(); blockPowers.reserve (4000);
    kf.setup (sampleRate);
    learning = false; learningFlag.store (false);
}

void AutoMixerProcessor::updateDsp()
{
    const float nyq = (float) (sr * 0.45);
    if (pHpf->load() != lastHpf)
    {
        lastHpf = pHpf->load();
        *hpf.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, juce::jmin (lastHpf, nyq));
    }
    if (pLpf->load() != lastLpf)
    {
        lastLpf = pLpf->load();
        *lpf.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, juce::jmin (lastLpf, nyq));
    }
    for (size_t i = 0; i < amx::kBands; ++i)
        if (pEq[i]->load() != lastEq[i])
        {
            lastEq[i] = pEq[i]->load();
            *eq[i].state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
                sr, juce::jmin (amx::kCenters[i], nyq), 1.0f, juce::Decibels::decibelsToGain (lastEq[i]));
        }
    if (pThr->load() != lastThr)   { lastThr = pThr->load();     comp.setThreshold (lastThr); }
    if (pRatio->load() != lastRatio) { lastRatio = pRatio->load(); comp.setRatio (lastRatio); }
    if (pAtk->load() != lastAtk)   { lastAtk = pAtk->load();     comp.setAttack (lastAtk); }
    if (pRel->load() != lastRel)   { lastRel = pRel->load();     comp.setRelease (lastRel); }
    if (pCeil->load() != lastCeil) { lastCeil = pCeil->load();   limiter.setThreshold (lastCeil); limiter.setRelease (100.f); }
    gainSm.setTargetValue (juce::Decibels::decibelsToGain (pGain->load()));
    widthSm.setTargetValue (pWidth->load());
}

void AutoMixerProcessor::handleLearnCommands()
{
    const int cmd = learnCmd.exchange (0);
    if (cmd == 1)
    {
        std::fill (powerAcc.begin(), powerAcc.end(), 0.0);
        frames = 0; fifoPos = 0; blockSum = 0; blockCount = 0; learnedSamples = 0;
        blockPowers.clear(); kf.reset();
        learning = true; learningFlag.store (true);
    }
    else if (cmd == 2 && learning)
    {
        learning = false; learningFlag.store (false);
        finalizeLearn();
    }
}

void AutoMixerProcessor::analyse (const juce::AudioBuffer<float>& buf)
{
    const int n = buf.getNumSamples();
    const float* L = buf.getReadPointer (0);
    const float* R = buf.getNumChannels() > 1 ? buf.getReadPointer (1) : L;
    for (int i = 0; i < n; ++i)
    {
        fifo[(size_t) fifoPos++] = 0.5f * (L[i] + R[i]);
        if (fifoPos >= kFftSize)
        {
            std::copy (fifo.begin(), fifo.end(), fftData.begin());
            std::fill (fftData.begin() + kFftSize, fftData.end(), 0.f);
            window.multiplyWithWindowingTable (fftData.data(), (size_t) kFftSize);
            fft.performFrequencyOnlyForwardTransform (fftData.data());
            for (int k = 0; k <= kFftSize / 2; ++k)
                powerAcc[(size_t) k] += (double) fftData[(size_t) k] * fftData[(size_t) k];
            ++frames; fifoPos = 0;
        }
        const double l = kf.process (0, L[i]), r = kf.process (1, R[i]);
        blockSum += l * l + r * r;
        if (++blockCount >= blockSamples)
        {
            if (blockPowers.size() < blockPowers.capacity())
                blockPowers.push_back (blockSum / blockCount);
            blockSum = 0; blockCount = 0;
        }
    }
    learnedSamples += n;
    learnSecs.store ((float) (learnedSamples / sr));
}

void AutoMixerProcessor::finalizeLearn()
{
    amx::LearnResult r;
    if (frames > 0)
    {
        const double binHz = sr / kFftSize;
        for (size_t b = 0; b < amx::kBands; ++b)
        {
            const double c = amx::kCenters[b], lo = c / std::sqrt (2.0), hi = c * std::sqrt (2.0);
            double sum = 0; int cnt = 0;
            for (int k = 1; k <= kFftSize / 2; ++k)
            {
                const double f = k * binHz;
                if (f >= lo && f <= hi) { sum += powerAcc[(size_t) k] / (double) frames; ++cnt; }
            }
            r.bandDb[b] = cnt ? (float) (10.0 * std::log10 (sum / cnt + 1e-20)) : -200.f;
        }
        // butunlesik loudness (mutlak -70 ve goreceli -10 kapi)
        double s1 = 0; int n1 = 0;
        for (double p : blockPowers)
            if (p > 0 && -0.691 + 10.0 * std::log10 (p) > -70.0) { s1 += p; ++n1; }
        if (n1 > 0)
        {
            const double relThr = -0.691 + 10.0 * std::log10 (s1 / n1) - 10.0;
            double s2 = 0; int n2 = 0;
            for (double p : blockPowers)
                if (p > 0 && -0.691 + 10.0 * std::log10 (p) > relThr) { s2 += p; ++n2; }
            if (n2 > 0) { r.lufs = (float) (-0.691 + 10.0 * std::log10 (s2 / n2)); r.valid = true; }
        }
    }
    pending = r;
    resultReady.store (true, std::memory_order_release);
}

void AutoMixerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) return;

    handleLearnCommands();
    if (learning) analyse (buffer);
    updateDsp();

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    hpf.process (ctx);
    lpf.process (ctx);
    for (auto& e : eq) e.process (ctx);
    if (pRatio->load() > 1.01f) comp.process (ctx);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float w = widthSm.getNextValue(), g = gainSm.getNextValue();
        const float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]) * w;
        L[i] = (m + s) * g;
        R[i] = (m - s) * g;
    }
    if (pLimiter->load() > 0.5f) limiter.process (ctx);
}

// ---------------------------------------------------------------- mesaj thread
int AutoMixerProcessor::currentRole() const
{
    return juce::jlimit (0, (int) amx::kRoles.size() - 1, (int) std::lround (pRole->load()));
}

void AutoMixerProcessor::setParam (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void AutoMixerProcessor::applyRoleProfile (int idx)
{
    const auto& r = amx::kRoles[(size_t) idx];
    setParam ("hpf", r.hpf);   setParam ("lpf", r.lpf);
    for (int i = 0; i < amx::kBands; ++i) setParam (eqIds[i], r.eq[(size_t) i]);
    setParam ("thr", r.thr);   setParam ("ratio", r.ratio);
    setParam ("atk", r.atk);   setParam ("rel", r.rel);
    setParam ("width", r.width); setParam ("gain", 0.f);
    setParam ("target", r.target);
    setParam ("limiter", idx == amx::kMasterIndex ? 1.f : 0.f);
    setParam ("ceil", -1.f);
}

void AutoMixerProcessor::applyLearn (const amx::LearnResult& res)
{
    if (!res.valid)
    {
        status = TR ("Ses algılanamadı. Şarkı çalarken ÖĞREN'e bas, sonra BİTİR.");
        return;
    }
    const int idx = currentRole();
    const auto& r = amx::kRoles[(size_t) idx];
    const bool master = idx == amx::kMasterIndex;
    const float strength = master ? 0.4f : 0.5f, limit = master ? 2.0f : 3.0f;

    float tgt[amx::kBands], tMean = 0, bMean = 0;
    for (size_t i = 0; i < amx::kBands; ++i)
    {
        tgt[i] = r.slope * std::log2 (amx::kCenters[i] / 1000.f);
        tMean += tgt[i]; bMean += res.bandDb[i];
    }
    tMean /= amx::kBands; bMean /= amx::kBands;
    juce::String eqText;
    for (size_t i = 0; i < amx::kBands; ++i)
    {
        float corr = juce::jlimit (-limit, limit, (tgt[i] - tMean) - (res.bandDb[i] - bMean)) * strength;
        if (std::abs (corr) < 0.4f) corr = 0.f;
        setParam (eqIds[i], juce::jlimit (-12.f, 12.f, r.eq[i] + corr));
        if (corr != 0.f) eqText << juce::String ((int) amx::kCenters[i]) << "Hz " << juce::String (corr, 1) << "  ";
    }
    const float tLufs = pTarget->load();
    const float g = juce::jlimit (-30.f, 30.f, tLufs - res.lufs);
    setParam ("gain", g);
    status = TR ("Öğrenildi. Ölçülen: ") + juce::String (res.lufs, 1) + " LUFS, hedef " + juce::String (tLufs, 1)
           + TR (" → çıkış ") + juce::String (g, 1) + " dB. EQ: " + (eqText.isEmpty() ? TR ("değişiklik yok") : eqText);
}

void AutoMixerProcessor::timerCallback()
{
    if (roleDirty.exchange (false))
    {
        const int idx = currentRole();
        if (idx != lastRoleApplied)
        {
            lastRoleApplied = idx;
            applyRoleProfile (idx);
            status = TR ("Rol profili yüklendi: ") + amx::kRoles[(size_t) idx].name;
        }
    }
    if (resultReady.exchange (false, std::memory_order_acquire))
        applyLearn (pending);
}

void AutoMixerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void AutoMixerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            lastRoleApplied = currentRole();   // kayitli ayarlari rol profiliyle ezme
            roleDirty.store (false);
        }
}

juce::AudioProcessorEditor* AutoMixerProcessor::createEditor() { return new AutoMixerEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AutoMixerProcessor(); }
