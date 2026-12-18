#include "PluginEditor.h"

static constexpr int kCellW = 96, kCellH = 112, kTop = 120, kLeft = 14;

AutoMixerEditor::AutoMixerEditor (AutoMixerProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    roleLabel.setText (TR ("Rol:"), juce::dontSendNotification);
    addAndMakeVisible (roleLabel);
    for (int i = 0; i < (int) amx::kRoles.size(); ++i)
        roleBox.addItem (amx::kRoles[(size_t) i].name, i + 1);
    addAndMakeVisible (roleBox);
    roleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "role", roleBox);

    learnBtn.onClick = [this] { proc.requestLearn (! proc.isLearning()); };
    addAndMakeVisible (learnBtn);

    addAndMakeVisible (limiterBtn);
    limAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "limiter", limiterBtn);

    status.setJustificationType (juce::Justification::topLeft);
    status.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (status);

    // satir 0: filtre + cikis, satir 1: EQ, satir 2: dinamik
    addKnob ("hpf", "HPF (Hz)", 0, 0);
    addKnob ("lpf", "LPF (Hz)", 0, 1);
    addKnob ("width", TR ("Genişlik"), 0, 2);
    addKnob ("gain", TR ("Çıkış (dB)"), 0, 3);
    addKnob ("target", "Hedef LUFS", 0, 4);
    addKnob ("ceil", "Tavan (dB)", 0, 5);
    for (int i = 0; i < amx::kBands; ++i)
        addKnob ("eq" + juce::String (i), juce::String ((int) amx::kCenters[(size_t) i]) + " Hz", 1, i);
    addKnob ("thr", TR ("Eşik (dB)"), 2, 0);
    addKnob ("ratio", "Oran", 2, 1);
    addKnob ("atk", "Attack (ms)", 2, 2);
    addKnob ("rel", "Release (ms)", 2, 3);

    setSize (kLeft * 2 + kCellW * 8, kTop + kCellH * 3 + 10);
    startTimerHz (10);
    timerCallback();
}

void AutoMixerEditor::addKnob (const juce::String& id, const juce::String& text, int row, int col)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    knobs.push_back (std::move (k));
    cells.emplace_back (row, col);
}

void AutoMixerEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d22));
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.setFont (13.f);
    g.drawText (TR ("EQ bantları (otomatik ayarlanır, elle de değiştirebilirsin)"), kLeft, kTop + kCellH - 14, 500, 14, juce::Justification::left);
    g.drawText (TR ("Kompresör"), kLeft, kTop + kCellH * 2 - 14, 200, 14, juce::Justification::left);
}

void AutoMixerEditor::resized()
{
    roleLabel.setBounds (kLeft, 14, 40, 28);
    roleBox.setBounds (kLeft + 44, 14, 150, 28);
    learnBtn.setBounds (kLeft + 210, 14, 230, 28);
    limiterBtn.setBounds (kLeft + 456, 14, 120, 28);
    status.setBounds (kLeft, 52, getWidth() - kLeft * 2, 60);
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int x = kLeft + cells[i].second * kCellW, y = kTop + cells[i].first * kCellH;
        knobs[i]->label.setBounds (x, y, kCellW, 16);
        knobs[i]->slider.setBounds (x + 4, y + 16, kCellW - 8, kCellH - 22);
    }
}

void AutoMixerEditor::timerCallback()
{
    if (proc.isLearning())
        learnBtn.setButtonText (TR ("■ BİTİR  (öğreniyor: ") + juce::String (proc.getLearnSeconds(), 0) + " sn)");
    else
        learnBtn.setButtonText (TR ("▶ ÖĞREN (şarkıyı çal)"));
    status.setText (proc.getStatus(), juce::dontSendNotification);
}
