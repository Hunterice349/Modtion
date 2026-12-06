#include "PluginEditor.h"
#include <cmath>

namespace
{
    const juce::Colour backgroundColour { 0xff10090c };
    const juce::Colour burgundyColour   { 0xff491522 };
    const juce::Colour darkBurgundy     { 0xff240d14 };
    const juce::Colour neonRed          { 0xffc43a49 };
    const juce::Colour warmWhite        { 0xffe6d9dc };

    float readRawParameter(
        juce::AudioProcessorValueTreeState& state,
        const juce::String& id,
        float fallback)
    {
        auto* p = state.getRawParameterValue(id);
        return p != nullptr ? p->load() : fallback;
    }

    void drawSpeaker(
        juce::Graphics& g,
        float cx,
        float cy,
        float diameter)
    {
        const float r = diameter * 0.5f;

        g.setColour(juce::Colour(0xff050203));
        g.fillEllipse(cx - r, cy - r, diameter, diameter);

        juce::ColourGradient bezel(
            juce::Colour(0xffdedede), cx - r, cy - r,
            juce::Colour(0xff444444), cx + r, cy + r, false);

        g.setGradientFill(bezel);
        g.fillEllipse(
            cx - r * 0.92f, cy - r * 0.92f,
            r * 1.84f, r * 1.84f);

        const float cr = r * 0.75f;

        juce::ColourGradient cone(
            juce::Colour(0xff303030), cx - cr, cy - cr,
            juce::Colour(0xff050505), cx + cr, cy + cr, false);

        g.setGradientFill(cone);
        g.fillEllipse(cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);

        g.setColour(juce::Colour(0xff777777).withAlpha(0.35f));

        for (int i = 1; i <= 3; ++i)
        {
            const float ring = cr * (0.25f + 0.18f * i);
            g.drawEllipse(
                cx - ring, cy - ring,
                ring * 2.0f, ring * 2.0f, 0.7f);
        }

        const float cap = cr * 0.32f;

        juce::ColourGradient capGradient(
            juce::Colour(0xff555555), cx - cap, cy - cap,
            juce::Colour(0xff080808), cx + cap, cy + cap, false);

        g.setGradientFill(capGradient);
        g.fillEllipse(cx - cap, cy - cap, cap * 2.0f, cap * 2.0f);
    }

    void drawGrid(
        juce::Graphics& g,
        const juce::Rectangle<float>& area)
    {
        g.setColour(juce::Colour(0xff26343a).withAlpha(0.8f));

        for (int i = 0; i <= 8; ++i)
        {
            const float x = area.getX()
                + area.getWidth() * static_cast<float>(i) / 8.0f;

            g.drawVerticalLine(
                juce::roundToInt(x), area.getY(), area.getBottom());
        }

        for (int i = 0; i <= 4; ++i)
        {
            const float y = area.getY()
                + area.getHeight() * static_cast<float>(i) / 4.0f;

            g.drawHorizontalLine(
                juce::roundToInt(y), area.getX(), area.getRight());
        }
    }

    void drawScreenGlow(
        juce::Graphics& g,
        const juce::Rectangle<float>& area)
    {
        g.setColour(juce::Colour(0xff9a3547).withAlpha(0.12f));
        g.fillRoundedRectangle(area.expanded(3.0f), 5.0f);

        g.setColour(juce::Colour(0xff9a3547).withAlpha(0.8f));
        g.drawRoundedRectangle(area, 3.0f, 1.0f);
    }

    void drawAnalogMeter(
        juce::Graphics& g,
        const juce::Rectangle<float>& bounds,
        float level)
    {
        juce::ColourGradient housing(
            juce::Colour(0xffd5c9a8),
            bounds.getX(), bounds.getY(),
            juce::Colour(0xff51432c),
            bounds.getRight(), bounds.getBottom(), false);

        g.setGradientFill(housing);
        g.fillRoundedRectangle(bounds, 7.0f);

        const auto face = bounds.reduced(9.0f);

        g.setColour(juce::Colour(0xff21190e));
        g.fillRoundedRectangle(face, 4.0f);

        const float cx = face.getCentreX();
        const float cy = face.getY() + face.getHeight() * 0.75f;

        const float radius = juce::jmax(
            5.0f,
            juce::jmin(face.getWidth() * 0.42f,
                       face.getHeight() * 0.65f));

        const float start =
            juce::MathConstants<float>::pi * 1.12f;
        const float end =
            juce::MathConstants<float>::pi * 1.88f;

        juce::Path arc;
        arc.addCentredArc(
            cx, cy, radius, radius, 0.0f, start, end, true);

        g.setColour(juce::Colour(0xffd6b36d));
        g.strokePath(arc, juce::PathStrokeType(2.0f));

        for (int i = 0; i <= 20; ++i)
        {
            const float p = static_cast<float>(i) / 20.0f;
            const float angle = start + p * (end - start);
            const float inner = radius - ((i % 5 == 0) ? 10.0f : 5.0f);

            g.drawLine(
                cx + std::cos(angle) * inner,
                cy + std::sin(angle) * inner,
                cx + std::cos(angle) * radius,
                cy + std::sin(angle) * radius,
                (i % 5 == 0) ? 1.8f : 0.8f);
        }

        const float safe = juce::jlimit(0.0f, 1.0f, level);
        const float needle = start + safe * (end - start);
        const float length = radius - 7.0f;

        g.setColour(juce::Colour(0xffe7c56e));
        g.drawLine(
            cx, cy,
            cx + std::cos(needle) * length,
            cy + std::sin(needle) * length,
            2.0f);

        g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
    }
}

// ============================================================
// ROTARY LOOK AND FEEL
// ============================================================

void MODTIONRotaryLookAndFeel::drawRotarySlider(
    juce::Graphics& g,
    int x, int y, int width, int height,
    float position,
    float startAngle,
    float endAngle,
    juce::Slider& slider)
{
    juce::ignoreUnused(slider);

    const float size = static_cast<float>(juce::jmin(width, height));
    const float cx = static_cast<float>(x) + width * 0.5f;
    const float cy = static_cast<float>(y) + height * 0.5f;
    const float radius = size * 0.38f;
    const float rim = size * 0.46f;

    const float safePosition = juce::jlimit(
        0.0f, 1.0f,
        std::isfinite(position) ? position : 0.0f);

    const float angle =
        startAngle + safePosition * (endAngle - startAngle);

    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(
        cx - radius + 3.0f, cy - radius + 5.0f,
        radius * 2.0f, radius * 2.0f);

    juce::ColourGradient rimGradient(
        juce::Colour(0xffdddddd), cx - rim, cy - rim,
        juce::Colour(0xff454545), cx + rim, cy + rim, false);

    rimGradient.addColour(0.5, juce::Colour(0xff999999));
    g.setGradientFill(rimGradient);
    g.fillEllipse(cx - rim, cy - rim, rim * 2.0f, rim * 2.0f);

    juce::ColourGradient knobGradient(
        juce::Colour(0xff454545), cx - radius, cy - radius,
        juce::Colour(0xff090909), cx + radius, cy + radius, false);

    g.setGradientFill(knobGradient);
    g.fillEllipse(
        cx - radius, cy - radius,
        radius * 2.0f, radius * 2.0f);

    for (int i = 0; i < 40; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi
            * static_cast<float>(i) / 40.0f;

        g.setColour(juce::Colour(0xff777777).withAlpha(0.55f));
        g.drawLine(
            cx + std::cos(a) * radius * 0.86f,
            cy + std::sin(a) * radius * 0.86f,
            cx + std::cos(a) * radius * 0.98f,
            cy + std::sin(a) * radius * 0.98f,
            1.4f);
    }

    juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::rotation(angle, cx, cy));

    juce::ColourGradient indicator(
        juce::Colour(0xffffffff), cx - 2.0f, cy - radius,
        juce::Colour(0xff888888), cx + 2.0f, cy - radius * 0.45f,
        false);

    g.setGradientFill(indicator);
    g.fillRoundedRectangle(
        cx - 2.5f, cy - radius + 5.0f,
        5.0f, radius * 0.48f, 2.0f);
}

// ============================================================
// FOOTSWITCH LOOK AND FEEL
// ============================================================

void MODTIONFootswitchLookAndFeel::drawButtonBackground(
    juce::Graphics& g,
    juce::Button& button,
    const juce::Colour& background,
    bool highlighted,
    bool down)
{
    juce::ignoreUnused(background);

    const auto bounds = button.getLocalBounds().toFloat();
    const float diameter = juce::jmax(
        1.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - 12.0f);

    const auto circle = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f,
        bounds.getCentreY() - diameter * 0.5f,
        diameter, diameter);

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(circle.translated(0.0f, 5.0f));

    juce::ColourGradient metal(
        juce::Colour(0xffeeeeee), circle.getX(), circle.getY(),
        juce::Colour(0xff555052), circle.getRight(), circle.getBottom(),
        false);

    g.setGradientFill(metal);
    g.fillEllipse(circle);

    const auto inner = circle.reduced(7.0f);
    g.setColour(juce::Colour(0xff242124));
    g.fillEllipse(inner);

    juce::ColourGradient surface(
        button.getToggleState()
            ? juce::Colour(0xffe8e8e8)
            : juce::Colour(0xff999999),
        inner.getX(), inner.getY(),
        button.getToggleState()
            ? juce::Colour(0xff777777)
            : juce::Colour(0xff393939),
        inner.getRight(), inner.getBottom(), false);

    g.setGradientFill(surface);
    g.fillEllipse(inner.reduced(down ? 12.0f : 9.0f));

    if (highlighted)
    {
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        g.drawEllipse(inner.reduced(2.0f), 1.0f);
    }
}

// ============================================================
// LED BUTTON LOOK AND FEEL
// ============================================================

void MODTIONLedButtonLookAndFeel::drawButtonBackground(
    juce::Graphics& g,
    juce::Button& button,
    const juce::Colour& background,
    bool highlighted,
    bool down)
{
    juce::ignoreUnused(background, highlighted, down);

    const auto bounds = button.getLocalBounds().toFloat();
    const float diameter = juce::jmax(
        1.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - 12.0f);

    const auto circle = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f,
        bounds.getCentreY() - diameter * 0.5f,
        diameter, diameter);

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(circle.translated(0.0f, 5.0f));

    juce::ColourGradient metal(
        juce::Colour(0xffeeeeee), circle.getX(), circle.getY(),
        juce::Colour(0xff555052), circle.getRight(), circle.getBottom(),
        false);

    g.setGradientFill(metal);
    g.fillEllipse(circle);

    g.setColour(juce::Colour(0xff181618));
    g.fillEllipse(circle.reduced(8.0f));

    const auto ledColour = button.getToggleState()
        ? juce::Colour(0xffdf3548)
        : juce::Colour(0xff39c77a);

    const float ledSize = diameter * 0.28f;
    const auto led = juce::Rectangle<float>(
        circle.getCentreX() - ledSize * 0.5f,
        circle.getCentreY() - ledSize * 0.5f,
        ledSize, ledSize);

    g.setColour(ledColour.withAlpha(0.22f));
    g.fillEllipse(led.expanded(7.0f));

    g.setColour(ledColour);
    g.fillEllipse(led);
    g.setColour(juce::Colours::white.withAlpha(0.35f));
    g.drawEllipse(led, 1.0f);
}

// ============================================================
// CONSTRUCTOR
// ============================================================

MODTIONAudioProcessorEditor::MODTIONAudioProcessorEditor(
    MODTIONAudioProcessor& processor)
    : juce::AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    const float restoredScale = audioProcessor.getUiScale();

    uiScale = std::isfinite(restoredScale)
        ? juce::jlimit(0.5f, 1.0f, restoredScale)
        : 1.0f;

    currentPage = static_cast<DisplayPage>(
        juce::jlimit(0, 5, audioProcessor.getDisplayPage()));

    setSize(
        juce::roundToInt(designWidth * uiScale),
        juce::roundToInt(designHeight * uiScale));

    setOpaque(true);

    titleLabel.setText("MODTION", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, warmWhite);
    titleLabel.setFont(juce::Font(36.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    manufacturerLabel.setText(
        "HUNTERICE RECORDS", juce::dontSendNotification);
    manufacturerLabel.setJustificationType(juce::Justification::centred);
    manufacturerLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xffc2aeb2));
    manufacturerLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(manufacturerLabel);

    previousPageButton.setButtonText("<");
    nextPageButton.setButtonText(">");

    for (auto* button : { &previousPageButton, &nextPageButton })
    {
        button->setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff3a2026));
        button->setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff6d2934));
        button->setColour(
            juce::TextButton::textColourOffId, warmWhite);
        addAndMakeVisible(*button);
    }

    previousPageButton.onClick = [this] { changeDisplayPage(-1); };
    nextPageButton.onClick = [this] { changeDisplayPage(1); };

    scale50Button.setButtonText("50%");
    scale60Button.setButtonText("60%");
    scale70Button.setButtonText("70%");
    scale80Button.setButtonText("80%");
    scale90Button.setButtonText("90%");
    scale100Button.setButtonText("100%");

    for (auto* button : {
        &scale50Button, &scale60Button, &scale70Button,
        &scale80Button, &scale90Button, &scale100Button })
    {
        button->setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff28171b));
        button->setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff702b36));
        button->setColour(
            juce::TextButton::textColourOffId, warmWhite);
        button->setColour(
            juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible(*button);
    }

    scale50Button.onClick = [this] { setUiScale(0.5f); };
    scale60Button.onClick = [this] { setUiScale(0.6f); };
    scale70Button.onClick = [this] { setUiScale(0.7f); };
    scale80Button.onClick = [this] { setUiScale(0.8f); };
    scale90Button.onClick = [this] { setUiScale(0.9f); };
    scale100Button.onClick = [this] { setUiScale(1.0f); };

    setupUniversalKnobs();
    setupChainControls();

    selectedEffectTitleLabel.setText(
        "NO EFFECT SELECTED", juce::dontSendNotification);
    selectedEffectTitleLabel.setJustificationType(
        juce::Justification::centred);
    selectedEffectTitleLabel.setColour(
        juce::Label::textColourId, warmWhite);
    selectedEffectTitleLabel.setFont(
        juce::Font(18.0f, juce::Font::bold));
    addAndMakeVisible(selectedEffectTitleLabel);

    selectedEffectCategoryLabel.setJustificationType(
        juce::Justification::centred);
    selectedEffectCategoryLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xffc28b96));
    addAndMakeVisible(selectedEffectCategoryLabel);

    selectedEffectDescriptionLabel.setJustificationType(
        juce::Justification::centred);
    selectedEffectDescriptionLabel.setColour(
        juce::Label::textColourId, juce::Colour(0xffd0bec2));
    addAndMakeVisible(selectedEffectDescriptionLabel);

    masterBypassButton.setButtonText("BYPASS");
    masterBypassButton.setClickingTogglesState(true);
    masterBypassButton.setLookAndFeel(&ledButtonLookAndFeel);
    masterBypassButton.setColour(
        juce::TextButton::textColourOffId, warmWhite);

    if (auto* bypass = audioProcessor.apvts.getParameter("BYPASS"))
        masterBypassButton.setToggleState(
            bypass->getValue() >= 0.5f, juce::dontSendNotification);

    masterBypassButton.onClick = [this]
    {
        if (auto* parameter =
            audioProcessor.apvts.getParameter("BYPASS"))
        {
            parameter->setValueNotifyingHost(
                masterBypassButton.getToggleState() ? 1.0f : 0.0f);
        }
    };

    addAndMakeVisible(masterBypassButton);

    masterBypassLabel.setText(
        "MASTER", juce::dontSendNotification);
    masterBypassLabel.setJustificationType(
        juce::Justification::centred);
    masterBypassLabel.setColour(
        juce::Label::textColourId, warmWhite);
    addAndMakeVisible(masterBypassLabel);

    startTimerHz(15);
    refreshChainControls();
    resized();
}

// ============================================================
// DESTRUCTOR
// ============================================================

MODTIONAudioProcessorEditor::~MODTIONAudioProcessorEditor()
{
    stopTimer();

    clearUniversalKnobAttachments();

    for (auto& slider : universalKnobs)
        slider.setLookAndFeel(nullptr);

    masterBypassButton.setLookAndFeel(nullptr);

    for (auto& button : chainEnableButtons)
        button.setLookAndFeel(nullptr);
}

// ============================================================
// ROTARY SETUP
// ============================================================

void MODTIONAudioProcessorEditor::setupRotary(
    juce::Slider& slider,
    juce::Label& label,
    const juce::String& labelText,
    const juce::String& parameterID,
    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    >& attachment)
{
    slider.setLookAndFeel(&rotaryLookAndFeel);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(
        juce::Slider::TextBoxBelow, false, 58, 18);
    slider.setRange(0.0, 10.0, 0.01);

    slider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xfff1e5e8));
    slider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colour(0xff160e11));
    slider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff70434b));
    slider.setColour(
        juce::Slider::textBoxHighlightColourId,
        juce::Colour(0xffa52b3a));

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0));
    label.setFont(juce::Font(11.0f, juce::Font::bold));

    addAndMakeVisible(slider);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(audioProcessor.apvts, parameterID, slider);

    if (auto* parameter =
        audioProcessor.apvts.getParameter(parameterID))
    {
        if (auto* ranged =
            dynamic_cast<juce::RangedAudioParameter*>(parameter))
        {
            slider.setDoubleClickReturnValue(
                true,
                static_cast<double>(
                    ranged->convertFrom0to1(
                        ranged->getDefaultValue())));
        }
    }
}

// ============================================================
// SELECTOR SETUP (KEPT FOR HEADER COMPATIBILITY)
// ============================================================

void MODTIONAudioProcessorEditor::setupSelector(
    juce::ComboBox& box,
    juce::Label& label,
    const juce::String& labelText,
    const juce::StringArray& items,
    const juce::String& parameterID,
    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment
    >& attachment)
{
    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0));

    box.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff211217));
    box.setColour(
        juce::ComboBox::textColourId,
        juce::Colour(0xfff1e5e8));
    box.setColour(
        juce::ComboBox::outlineColourId,
        juce::Colour(0xff81505a));
    box.setColour(
        juce::ComboBox::arrowColourId,
        juce::Colour(0xffe4c4ca));

    for (int i = 0; i < items.size(); ++i)
        box.addItem(items[i], i + 1);

    addAndMakeVisible(box);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ComboBoxAttachment
        >(audioProcessor.apvts, parameterID, box);
}

// ============================================================
// FOOTSWITCH SETUP (KEPT FOR HEADER COMPATIBILITY)
// ============================================================

void MODTIONAudioProcessorEditor::setupFootswitch(
    juce::TextButton& button,
    juce::Label& label,
    const juce::String& buttonText,
    const juce::String& labelText,
    const juce::String& parameterID,
    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    >& attachment)
{
    button.setButtonText(buttonText);
    button.setClickingTogglesState(true);

    if (buttonText == "BYPASS")
        button.setLookAndFeel(&ledButtonLookAndFeel);
    else
        button.setLookAndFeel(&footswitchLookAndFeel);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc9b9bd));

    addAndMakeVisible(button);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment
        >(audioProcessor.apvts, parameterID, button);
}

// ============================================================
// UNIVERSAL KNOBS
// ============================================================

void MODTIONAudioProcessorEditor::clearUniversalKnobAttachments()
{
    for (int i = 0; i < universalKnobCount; ++i)
    {
        universalKnobAttachments[static_cast<std::size_t>(i)].reset();

        universalKnobs[static_cast<std::size_t>(i)].setVisible(false);
        universalKnobLabels[static_cast<std::size_t>(i)].setVisible(false);
        universalKnobValueLabels[static_cast<std::size_t>(i)].setVisible(false);
    }
}

void MODTIONAudioProcessorEditor::setupUniversalKnobs()
{
    for (int i = 0; i < universalKnobCount; ++i)
    {
        auto& slider = universalKnobs[static_cast<std::size_t>(i)];
        auto& label = universalKnobLabels[static_cast<std::size_t>(i)];
        auto& valueLabel =
            universalKnobValueLabels[static_cast<std::size_t>(i)];

        slider.setLookAndFeel(&rotaryLookAndFeel);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(
            juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(0.0, 10.0, 0.01);
        slider.setDoubleClickReturnValue(true, 0.0);

        label.setJustificationType(juce::Justification::centred);
        label.setColour(
            juce::Label::textColourId,
            juce::Colour(0xffe7cbd0));
        label.setFont(juce::Font(10.0f, juce::Font::bold));

        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setColour(
            juce::Label::textColourId,
            juce::Colour(0xffd6b7bd));
        valueLabel.setFont(juce::Font(9.0f));

        slider.onValueChange = [this, i]
        {
            auto& current =
                universalKnobs[static_cast<std::size_t>(i)];

            universalKnobValueLabels[static_cast<std::size_t>(i)]
                .setText(
                    juce::String(current.getValue(), 2),
                    juce::dontSendNotification);
        };

        addAndMakeVisible(slider);
        addAndMakeVisible(label);
        addAndMakeVisible(valueLabel);

        slider.setVisible(false);
        label.setVisible(false);
        valueLabel.setVisible(false);
    }
}

void MODTIONAudioProcessorEditor::assignUniversalKnobs(
    modtion::EffectType effectType)
{
    clearUniversalKnobAttachments();

    std::array<juce::String, universalKnobCount> parameterIDs {};
    std::array<juce::String, universalKnobCount> parameterNames {};

    int count = 0;

    if (effectType == modtion::EffectType::ModDist)
    {
        parameterIDs = {
            "mod_pitch",
            "mod_rate",
            "mod_depth",
            "mod_drive",
            "mod_tone",
            "mod_mix",
            "", "", "", ""
        };

        parameterNames = {
            "PITCH",
            "RATE",
            "DEPTH",
            "DRIVE",
            "TONE",
            "EFFECT MIX",
            "", "", "", ""
        };

        count = 6;
    }
    else if (effectType == modtion::EffectType::ClassicDist)
    {
        parameterIDs = {
            "cls_drive",
            "cls_tone",
            "cls_bias",
            "cls_body",
            "cls_mix",
            "", "", "", "", ""
        };

        parameterNames = {
            "DRIVE",
            "TONE",
            "BIAS",
            "BODY",
            "EFFECT MIX",
            "", "", "", "", ""
        };

        count = 5;
    }

    for (int i = 0; i < count; ++i)
    {
        const auto index = static_cast<std::size_t>(i);

        if (parameterIDs[index].isEmpty())
            continue;

        if (audioProcessor.apvts.getParameter(parameterIDs[index]) == nullptr)
            continue;

        setupRotary(
            universalKnobs[index],
            universalKnobLabels[index],
            parameterNames[index],
            parameterIDs[index],
            universalKnobAttachments[index]);

        universalKnobs[index].setVisible(true);
        universalKnobLabels[index].setVisible(true);
        universalKnobValueLabels[index].setVisible(true);

        universalKnobValueLabels[index].setText(
            juce::String(universalKnobs[index].getValue(), 2),
            juce::dontSendNotification);
    }

    updateUniversalKnobLabels();
    resized();
}

void MODTIONAudioProcessorEditor::updateUniversalKnobLabels()
{
    for (int i = 0; i < universalKnobCount; ++i)
    {
        auto& slider = universalKnobs[static_cast<std::size_t>(i)];
        auto& valueLabel =
            universalKnobValueLabels[static_cast<std::size_t>(i)];

        if (!slider.isVisible())
            continue;

        valueLabel.setText(
            juce::String(slider.getValue(), 2),
            juce::dontSendNotification);
    }
}

void MODTIONAudioProcessorEditor::updateSelectedEffectDisplay()
{
    if (selectedEffectId == 0)
    {
        selectedEffectTitleLabel.setText(
            "NO EFFECT SELECTED",
            juce::dontSendNotification);

        selectedEffectCategoryLabel.setText(
            "EFFECT CHAIN",
            juce::dontSendNotification);

        selectedEffectDescriptionLabel.setText(
            "Add an effect to begin",
            juce::dontSendNotification);

        if (assignedEffectId != 0)
        {
            clearUniversalKnobAttachments();
            assignedEffectId = 0;
        }

        return;
    }

    const int count = audioProcessor.getChainSize();

    for (int i = 0; i < count; ++i)
    {
        modtion::EffectInstance entry;

        if (!audioProcessor.getChainEntry(i, entry))
            continue;

        if (entry.id != selectedEffectId)
            continue;

        const auto* definition =
            modtion::definitionFor(entry.type);

        if (definition == nullptr)
            return;

        selectedEffectTitleLabel.setText(
            definition->name,
            juce::dontSendNotification);

        selectedEffectCategoryLabel.setText(
            definition->category,
            juce::dontSendNotification);

        selectedEffectDescriptionLabel.setText(
            entry.enabled
                ? "SELECTED EFFECT  /  ACTIVE"
                : "SELECTED EFFECT  /  DISABLED",
            juce::dontSendNotification);

        if (assignedEffectId != selectedEffectId)
        {
            assignUniversalKnobs(entry.type);
            assignedEffectId = selectedEffectId;
        }

        return;
    }

    selectedEffectId = 0;
    selectedChainIndex = -1;

    updateSelectedEffectDisplay();
}

// ============================================================
// EFFECT CHAIN SETUP
// ============================================================

void MODTIONAudioProcessorEditor::setupChainControls()
{
    for (int i = 0; i < chainSlotCount; ++i)
    {
        const auto index = static_cast<std::size_t>(i);

        auto& slotButton = chainSlotButtons[index];
        auto& enableButton = chainEnableButtons[index];
        auto& mixSlider = chainMixSliders[index];
        auto& mixLabel = chainMixLabels[index];

        slotButton.setButtonText("EMPTY");
        slotButton.setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff241117));
        slotButton.setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff74303d));
        slotButton.setColour(
            juce::TextButton::textColourOffId,
            warmWhite);
        slotButton.setColour(
            juce::TextButton::textColourOnId,
            juce::Colours::white);

        slotButton.onClick = [this, i]
        {
            selectChainEffect(i);
        };

        addAndMakeVisible(slotButton);

        enableButton.setButtonText("ON");
        enableButton.setClickingTogglesState(true);
        enableButton.setColour(
            juce::ToggleButton::textColourId,
            warmWhite);
        enableButton.setLookAndFeel(&footswitchLookAndFeel);

        enableButton.onClick = [this, i]
        {
            setChainEffectEnabled(
                i,
                chainEnableButtons[static_cast<std::size_t>(i)]
                    .getToggleState());
        };

        addAndMakeVisible(enableButton);

        mixSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        mixSlider.setTextBoxStyle(
            juce::Slider::NoTextBox, false, 0, 0);
        mixSlider.setRange(0.0, 10.0, 0.01);
        mixSlider.setValue(10.0, juce::dontSendNotification);
        mixSlider.setColour(
            juce::Slider::trackColourId,
            juce::Colour(0xffb64a5b));
        mixSlider.setColour(
            juce::Slider::thumbColourId,
            juce::Colour(0xffe4d9dc));
        mixSlider.setColour(
            juce::Slider::backgroundColourId,
            juce::Colour(0xff211217));

        mixSlider.onValueChange = [this, i]
        {
            setChainEffectMix(
                i,
                static_cast<float>(
                    chainMixSliders[static_cast<std::size_t>(i)]
                        .getValue()));
        };

        addAndMakeVisible(mixSlider);

        mixLabel.setText("SLOT MIX 10.0", juce::dontSendNotification);
        mixLabel.setJustificationType(juce::Justification::centred);
        mixLabel.setColour(
            juce::Label::textColourId,
            juce::Colour(0xffd5bdc2));
        mixLabel.setFont(juce::Font(8.0f));
        addAndMakeVisible(mixLabel);

        slotButton.setVisible(false);
        enableButton.setVisible(false);
        mixSlider.setVisible(false);
        mixLabel.setVisible(false);
    }

    addModDistButton.setButtonText("+ MOD DIST");
    addClassicDistButton.setButtonText("+ CLASSIC DIST");
    removeEffectButton.setButtonText("REMOVE");
    moveEffectUpButton.setButtonText("UP");
    moveEffectDownButton.setButtonText("DOWN");

    for (auto* button : {
        &addModDistButton,
        &addClassicDistButton,
        &removeEffectButton,
        &moveEffectUpButton,
        &moveEffectDownButton
    })
    {
        button->setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff351923));
        button->setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff71303d));
        button->setColour(
            juce::TextButton::textColourOffId,
            warmWhite);
        addAndMakeVisible(*button);
    }

    addModDistButton.onClick = [this]
    {
        addChainEffect(modtion::EffectType::ModDist);
    };

    addClassicDistButton.onClick = [this]
    {
        addChainEffect(modtion::EffectType::ClassicDist);
    };

    removeEffectButton.onClick = [this]
    {
        removeSelectedEffect();
    };

    moveEffectUpButton.onClick = [this]
    {
        moveSelectedEffect(-1);
    };

    moveEffectDownButton.onClick = [this]
    {
        moveSelectedEffect(1);
    };
}
    {
        moveSelectedEffect(-1);
    };

    moveEffectDownButton.onClick = [this]
    {
        moveSelectedEffect(1);
    };

    chainStatusLabel.setText(
        "EFFECT CHAIN  /  0 OF 10",
        juce::dontSendNotification);
    chainStatusLabel.setJustificationType(
        juce::Justification::centredLeft);
    chainStatusLabel.setColour(
        juce::Label::textColourId, warmWhite);
    chainStatusLabel.setFont(
        juce::Font(10.0f, juce::Font::bold));
    addAndMakeVisible(chainStatusLabel);
}

// ============================================================
// CHAIN REFRESH
// ============================================================

void MODTIONAudioProcessorEditor::refreshChainControls()
{
    const int count = juce::jlimit(
        0, chainSlotCount, audioProcessor.getChainSize());

    selectedChainIndex = -1;

    for (int i = 0; i < chainSlotCount; ++i)
    {
        const auto index = static_cast<std::size_t>(i);

        auto& slotButton = chainSlotButtons[index];
        auto& enableButton = chainEnableButtons[index];
        auto& mixSlider = chainMixSliders[index];
        auto& mixLabel = chainMixLabels[index];

        modtion::EffectInstance entry;
        const bool valid =
            i < count && audioProcessor.getChainEntry(i, entry);

        slotButton.setVisible(valid);
        enableButton.setVisible(valid);
        mixSlider.setVisible(valid);
        mixLabel.setVisible(valid);

        if (!valid)
        {
            slotButton.setButtonText("EMPTY");
            continue;
        }

        const auto* definition =
            modtion::definitionFor(entry.type);

        const juce::String name =
            definition != nullptr
                ? juce::String(definition->name)
                : juce::String("UNKNOWN");

        slotButton.setButtonText(
            juce::String(i + 1) + ". " + name);

        slotButton.setToggleState(
            entry.id == selectedEffectId,
            juce::dontSendNotification);

        enableButton.setToggleState(
            entry.enabled,
            juce::dontSendNotification);

        enableButton.setButtonText(
            entry.enabled ? "ON" : "OFF");

        mixSlider.setValue(
            entry.mix,
            juce::dontSendNotification);

        mixLabel.setText(
            "SLOT MIX " + juce::String(entry.mix, 1),
            juce::dontSendNotification);

        if (entry.id == selectedEffectId)
            selectedChainIndex = i;
    }

    if (selectedEffectId != 0 && selectedChainIndex < 0)
        selectedEffectId = 0;

    chainStatusLabel.setText(
        "EFFECT CHAIN  /  "
        + juce::String(count)
        + " OF "
        + juce::String(chainSlotCount),
        juce::dontSendNotification);

    const bool hasSelection = selectedEffectId != 0;

    removeEffectButton.setEnabled(hasSelection);
    moveEffectUpButton.setEnabled(
        hasSelection && selectedChainIndex > 0);
    moveEffectDownButton.setEnabled(
        hasSelection && selectedChainIndex >= 0
            && selectedChainIndex < count - 1);

    addModDistButton.setEnabled(count < chainSlotCount);
    addClassicDistButton.setEnabled(count < chainSlotCount);

    updateSelectedEffectDisplay();
}

// ============================================================
// SELECT EFFECT
// ============================================================

void MODTIONAudioProcessorEditor::selectChainEffect(int index)
{
    modtion::EffectInstance entry;

    if (!audioProcessor.getChainEntry(index, entry))
        return;

    selectedChainIndex = index;
    selectedEffectId = entry.id;

    refreshChainControls();
    repaint();
}

// ============================================================
// ADD EFFECT
// ============================================================

void MODTIONAudioProcessorEditor::addChainEffect(
    modtion::EffectType effectType)
{
    if (audioProcessor.getChainSize() >= chainSlotCount)
        return;

    std::uint32_t newId = 0;

    if (!audioProcessor.addEffectToChain(effectType, &newId))
        return;

    selectedEffectId = newId;
    selectedChainIndex = audioProcessor.getChainSize() - 1;

    refreshChainControls();
    repaint();
}

// ============================================================
// REMOVE SELECTED EFFECT
// ============================================================

void MODTIONAudioProcessorEditor::removeSelectedEffect()
{
    if (selectedEffectId == 0)
        return;

    const int oldIndex = selectedChainIndex;

    if (!audioProcessor.removeEffectFromChain(selectedEffectId))
        return;

    selectedEffectId = 0;
    selectedChainIndex = -1;

    const int newCount = audioProcessor.getChainSize();

    if (newCount > 0)
    {
        const int nextIndex = juce::jlimit(
            0, newCount - 1, oldIndex);

        modtion::EffectInstance entry;

        if (audioProcessor.getChainEntry(nextIndex, entry))
        {
            selectedEffectId = entry.id;
            selectedChainIndex = nextIndex;
        }
    }

    refreshChainControls();
    repaint();
}

// ============================================================
// MOVE SELECTED EFFECT
// ============================================================

void MODTIONAudioProcessorEditor::moveSelectedEffect(int direction)
{
    if (selectedEffectId == 0 || direction == 0)
        return;

    const int count = audioProcessor.getChainSize();
    const int destination = selectedChainIndex + direction;

    if (destination < 0 || destination >= count)
        return;

    if (!audioProcessor.moveEffectInChain(
        selectedEffectId, destination))
        return;

    selectedChainIndex = destination;

    refreshChainControls();
    repaint();
}

// ============================================================
// ENABLE / DISABLE CHAIN SLOT
// ============================================================

void MODTIONAudioProcessorEditor::setChainEffectEnabled(
    int index,
    bool enabled)
{
    if (index < 0 || index >= chainSlotCount)
        return;

    modtion::EffectInstance entry;

    if (!audioProcessor.getChainEntry(index, entry))
        return;

    if (!audioProcessor.setChainEffectEnabled(entry.id, enabled))
        return;

    refreshChainControls();
    repaint();
}

// ============================================================
// CHAIN SLOT MIX
// ============================================================

void MODTIONAudioProcessorEditor::setChainEffectMix(
    int index,
    float mix)
{
    if (index < 0 || index >= chainSlotCount)
        return;

    if (!std::isfinite(mix))
        return;

    modtion::EffectInstance entry;

    if (!audioProcessor.getChainEntry(index, entry))
        return;

    const float safeMix = juce::jlimit(0.0f, 10.0f, mix);

    audioProcessor.setChainEffectMix(entry.id, safeMix);

    chainMixLabels[static_cast<std::size_t>(index)].setText(
        "SLOT MIX " + juce::String(safeMix, 1),
        juce::dontSendNotification);
}

// ============================================================
// TIMER
// ============================================================

void MODTIONAudioProcessorEditor::timerCallback()
{
    const float left = audioProcessor.getOutputPeakLeft();
    const float right = audioProcessor.getOutputPeakRight();

    const float safeLeft = std::isfinite(left)
        ? juce::jmax(0.0f, left)
        : 0.0f;

    const float safeRight = std::isfinite(right)
        ? juce::jmax(0.0f, right)
        : 0.0f;

    const float peak = juce::jmax(safeLeft, safeRight);

    const float target = peak < 1.0e-6f
        ? 0.0f
        : juce::jlimit(
            0.0f, 1.0f,
            (20.0f * std::log10(peak) + 20.0f) / 23.0f);

    const double now =
        juce::Time::getMillisecondCounterHiRes();

    if (lastMeterUpdateMs <= 0.0)
    {
        displayPeakMono = target;
    }
    else
    {
        const float dt = static_cast<float>(
            juce::jlimit(1.0, 100.0, now - lastMeterUpdateMs));

        const float tau = target > displayPeakMono
            ? 60.0f
            : 300.0f;

        const float alpha = 1.0f - std::exp(-dt / tau);
        displayPeakMono += alpha * (target - displayPeakMono);
    }

    lastMeterUpdateMs = now;
    repaint();
}

// ============================================================
// SCALE AND DISPLAY NAVIGATION
// ============================================================

void MODTIONAudioProcessorEditor::setUiScale(float newScale)
{
    if (!std::isfinite(newScale))
        return;

    uiScale = juce::jlimit(0.5f, 1.0f, newScale);

    audioProcessor.setUiScale(uiScale);

    setSize(
        juce::roundToInt(
            static_cast<float>(designWidth) * uiScale),
        juce::roundToInt(
            static_cast<float>(designHeight) * uiScale));
}

void MODTIONAudioProcessorEditor::changeDisplayPage(int direction)
{
    constexpr int pageCount = 6;

    int pageIndex = static_cast<int>(currentPage) + direction;

    if (pageIndex < 0)
        pageIndex = pageCount - 1;

    if (pageIndex >= pageCount)
        pageIndex = 0;

    currentPage = static_cast<DisplayPage>(pageIndex);

    audioProcessor.setDisplayPage(pageIndex);
    repaint();
}

// ============================================================
// MAIN PAINT
// ============================================================

void MODTIONAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(backgroundColour);

    g.addTransform(juce::AffineTransform::scale(uiScale));

    bool anyPedalActive = false;
    const int chainCount = audioProcessor.getChainSize();

    for (int i = 0; i < chainCount; ++i)
    {
        modtion::EffectInstance entry;

        if (audioProcessor.getChainEntry(i, entry)
            && entry.enabled)
        {
            anyPedalActive = true;
            break;
        }
    }

    const bool masterBypassed =
        readRawParameter(audioProcessor.apvts, "BYPASS", 0.0f) > 0.5f;

    const juce::Rectangle<float> body(
        8.0f, 8.0f, 984.0f, 744.0f);

    juce::ColourGradient bodyGradient(
        juce::Colour(0xff69212f),
        0.0f, 0.0f,
        darkBurgundy,
        0.0f, static_cast<float>(designHeight),
        false);

    bodyGradient.addColour(0.42, burgundyColour);

    g.setGradientFill(bodyGradient);
    g.fillRoundedRectangle(body, 18.0f);

    juce::ColourGradient frameGradient(
        juce::Colour(0xffd0c8ca),
        0.0f, 8.0f,
        juce::Colour(0xff454044),
        0.0f, 752.0f,
        false);

    g.setGradientFill(frameGradient);
    g.drawRoundedRectangle(body, 18.0f, 3.0f);

    g.setColour(juce::Colour(0xff170c10));
    g.drawRoundedRectangle(body.reduced(7.0f), 14.0f, 2.0f);

    // Metal side rails.
    juce::ColourGradient metal(
        juce::Colour(0xffe0dadd),
        0.0f, 0.0f,
        juce::Colour(0xff555052),
        0.0f, 1.0f,
        false);

    g.setGradientFill(metal);
    g.fillRoundedRectangle(19.0f, 35.0f, 13.0f, 690.0f, 5.0f);
    g.fillRoundedRectangle(968.0f, 35.0f, 13.0f, 690.0f, 5.0f);

    // Chassis screws.
    for (int i = 0; i < 4; ++i)
    {
        const float y = 55.0f + static_cast<float>(i) * 215.0f;

        for (const float x : { 25.5f, 974.5f })
        {
            g.setColour(juce::Colour(0xff282326));
            g.fillEllipse(x - 4.0f, y - 4.0f, 8.0f, 8.0f);

            g.setColour(juce::Colour(0xffd2cacc));
            g.drawLine(x - 2.0f, y, x + 2.0f, y, 0.8f);
        }
    }

    g.setColour(
        anyPedalActive && !masterBypassed
            ? neonRed
            : juce::Colour(0xff4b3438));

    g.fillRoundedRectangle(80.0f, 111.0f, 840.0f, 2.0f, 1.0f);

    // Speakers.
    drawSpeaker(g, 110.0f, 257.0f, 134.0f);
    drawSpeaker(g, 890.0f, 257.0f, 134.0f);

    // Main display.
    drawDisplay(
        g,
        juce::Rectangle<float>(
            230.0f, 135.0f, 540.0f, 245.0f),
        !masterBypassed);

    // Chain housing.
    const juce::Rectangle<float> chainPanel(
        48.0f, 390.0f, 904.0f, 112.0f);

    g.setColour(juce::Colour(0xff160a0e));
    g.fillRoundedRectangle(
        chainPanel.translated(0.0f, 4.0f), 9.0f);

    juce::ColourGradient chainGradient(
        juce::Colour(0xff55202c),
        chainPanel.getX(), chainPanel.getY(),
        juce::Colour(0xff210d13),
        chainPanel.getRight(), chainPanel.getBottom(),
        false);

    g.setGradientFill(chainGradient);
    g.fillRoundedRectangle(chainPanel, 9.0f);

    g.setColour(juce::Colour(0xffa77b83));
    g.drawRoundedRectangle(chainPanel, 9.0f, 1.2f);

    // Universal control housing.
    const juce::Rectangle<float> controlsPanel(
        48.0f, 510.0f, 904.0f, 210.0f);

    g.setColour(juce::Colour(0xff160a0e));
    g.fillRoundedRectangle(
        controlsPanel.translated(0.0f, 4.0f), 10.0f);

    juce::ColourGradient controlsGradient(
        juce::Colour(0xff4a1b27),
        controlsPanel.getX(), controlsPanel.getY(),
        juce::Colour(0xff1d0b11),
        controlsPanel.getRight(), controlsPanel.getBottom(),
        false);

    g.setGradientFill(controlsGradient);
    g.fillRoundedRectangle(controlsPanel, 10.0f);

    g.setColour(juce::Colour(0xff9c6e78));
    g.drawRoundedRectangle(controlsPanel, 10.0f, 1.2f);

    g.setColour(juce::Colour(0xffc4aeb3));
    g.setFont(juce::Font(9.0f));

    g.drawText(
        "HUNTERICE RECORDS",
        40, 731, 200, 14,
        juce::Justification::centredLeft);
}

// ============================================================
// DISPLAY FRAME
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplay(
    juce::Graphics& g,
    const juce::Rectangle<float>& area,
    bool enabled)
{
    juce::ColourGradient frame(
        juce::Colour(0xffe1dadd),
        area.getX(), area.getY(),
        juce::Colour(0xff4a4448),
        area.getRight(), area.getBottom(),
        false);

    g.setGradientFill(frame);
    g.fillRoundedRectangle(area, 12.0f);

    const auto inner = area.reduced(7.0f);

    g.setColour(juce::Colour(0xff161014));
    g.fillRoundedRectangle(inner, 8.0f);

    const auto screen = inner.reduced(8.0f, 9.0f);

    juce::ColourGradient glass(
        juce::Colour(0xff101b20),
        screen.getX(), screen.getY(),
        juce::Colour(0xff030608),
        screen.getRight(), screen.getBottom(),
        false);

    g.setGradientFill(glass);
    g.fillRoundedRectangle(screen, 5.0f);

    if (!enabled)
    {
        g.setColour(juce::Colour(0xff050608));
        g.fillRoundedRectangle(screen, 5.0f);

        g.setColour(juce::Colour(0xff62565a));
        g.setFont(juce::Font(12.0f));

        g.drawText(
            "MODTION  /  MASTER BYPASS",
            screen,
            juce::Justification::centred);
        return;
    }

    drawScreenGlow(g, screen);
    drawDisplayContent(g, screen);
}

// ============================================================
// DISPLAY CONTENT
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplayContent(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    const juce::String pageNames[] = {
        "SPECTRUM ANALYSER",
        "WAVEFORM MONITOR",
        "OSCILLOSCOPE",
        "MODULATION",
        "SIGNAL ROUTING",
        "ANALOG VU METER"
    };

    const int pageIndex = juce::jlimit(
        0, 5, static_cast<int>(currentPage));

    g.setColour(juce::Colour(0xffe3dce0));
    g.setFont(juce::Font(13.0f, juce::Font::bold));

    g.drawText(
        pageNames[pageIndex],
        area.getX() + 16.0f,
        area.getY() + 7.0f,
        area.getWidth() - 32.0f,
        21.0f,
        juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff78878c));
    g.setFont(juce::Font(8.0f));

    if (currentPage == DisplayPage::VU)
    {
        g.drawText(
            "LIVE AUDIO / PEAK LEVEL",
            area.getX() + 16.0f,
            area.getBottom() - 17.0f,
            area.getWidth() - 32.0f,
            11.0f,
            juce::Justification::centredRight);
    }
    else
    {
        g.drawText(
            "VISUAL PREVIEW / NOT CONNECTED TO LIVE AUDIO",
            area.getX() + 16.0f,
            area.getBottom() - 17.0f,
            area.getWidth() - 32.0f,
            11.0f,
            juce::Justification::centredRight);
    }

    auto content = area.reduced(18.0f, 35.0f);
    content.removeFromBottom(17.0f);

    switch (currentPage)
    {
        case DisplayPage::Spectrum:
            drawSpectrum(g, content);
            break;

        case DisplayPage::Waveform:
            drawWaveform(g, content);
            break;

        case DisplayPage::Oscilloscope:
            drawOscilloscope(g, content);
            break;

        case DisplayPage::Modulation:
            drawModulation(g, content);
            break;

        case DisplayPage::Routing:
            drawRouting(g, content);
            break;

        case DisplayPage::VU:
            drawVU(g, content);
            break;
    }
}

// ============================================================
// SPECTRUM PREVIEW
// ============================================================

void MODTIONAudioProcessorEditor::drawSpectrum(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    drawGrid(g, area);

    const float barWidth = area.getWidth() / 36.0f;

    for (int i = 0; i < 32; ++i)
    {
        const float position = static_cast<float>(i) / 31.0f;

        const float envelope =
            0.15f + 0.72f * std::exp(-position * 3.0f);

        const float variation =
            0.16f * std::abs(
                std::sin(static_cast<float>(i) * 1.71f));

        const float barHeight = area.getHeight()
            * juce::jlimit(0.08f, 0.95f, envelope + variation);

        const float barX =
            area.getX() + static_cast<float>(i) * barWidth;

        const float barY = area.getBottom() - barHeight;

        const juce::Colour colour =
            position < 0.33f
                ? juce::Colour(0xff47c6b0)
                : position < 0.68f
                    ? juce::Colour(0xffd5bd62)
                    : juce::Colour(0xffd75a70);

        g.setColour(colour.withAlpha(0.18f));
        g.fillRoundedRectangle(
            barX - 1.0f, barY - 2.0f,
            barWidth, barHeight + 3.0f, 2.0f);

        g.setColour(colour);
        g.fillRoundedRectangle(
            barX + 1.0f, barY,
            barWidth - 2.0f, barHeight, 1.5f);
    }
}

// ============================================================
// WAVEFORM PREVIEW
// ============================================================

void MODTIONAudioProcessorEditor::drawWaveform(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    drawGrid(g, area);

    juce::Path waveform;
    juce::Path shadow;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float envelope =
            0.65f + 0.2f * std::sin(t * 9.0f);

        const float wave = std::sin(t * 35.0f) * envelope;

        const float y = area.getCentreY()
            - wave * area.getHeight() * 0.38f;

        if (i == 0)
        {
            waveform.startNewSubPath(x, y);
            shadow.startNewSubPath(x, y + 2.0f);
        }
        else
        {
            waveform.lineTo(x, y);
            shadow.lineTo(x, y + 2.0f);
        }
    }

    g.setColour(juce::Colour(0x6645c9b7));
    g.strokePath(shadow, juce::PathStrokeType(5.0f));

    g.setColour(juce::Colour(0xff45c9b7));
    g.strokePath(waveform, juce::PathStrokeType(1.8f));
}

// ============================================================
// OSCILLOSCOPE PREVIEW
// ============================================================
void MODTIONAudioProcessorEditor::drawOscilloscope(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    drawGrid(g, area);

    const float centreY = area.getCentreY();

    g.setColour(juce::Colour(0xff304c42));
    g.drawHorizontalLine(
        juce::roundToInt(centreY),
        area.getX(), area.getRight());

    juce::Path wave;
    constexpr int pointCount = 220;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float signal = std::sin(
            t * 18.0f * juce::MathConstants<float>::pi)
            * std::exp(-t * 0.3f);

        const float y =
            centreY - signal * area.getHeight() * 0.38f;

        if (i == 0)
            wave.startNewSubPath(x, y);
        else
            wave.lineTo(x, y);
    }

    g.setColour(juce::Colour(0x55e6bd63));
    g.strokePath(wave, juce::PathStrokeType(5.0f));

    g.setColour(juce::Colour(0xffe6bd63));
    g.strokePath(wave, juce::PathStrokeType(1.8f));
}

// ============================================================
// MODULATION PREVIEW
// ============================================================

void MODTIONAudioProcessorEditor::drawModulation(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    drawGrid(g, area);

    juce::Path modulation;
    juce::Path secondary;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float signal =
            std::sin(t * 6.0f * juce::MathConstants<float>::pi)
            * std::sin(t * 1.5f * juce::MathConstants<float>::pi);

        const float secondSignal =
            std::sin(t * 12.0f * juce::MathConstants<float>::pi)
            * 0.35f;

        const float y = area.getCentreY()
            - signal * area.getHeight() * 0.4f;

        const float secondY = area.getCentreY()
            - secondSignal * area.getHeight() * 0.4f;

        if (i == 0)
        {
            modulation.startNewSubPath(x, y);
            secondary.startNewSubPath(x, secondY);
        }
        else
        {
            modulation.lineTo(x, y);
            secondary.lineTo(x, secondY);
        }
    }

    g.setColour(juce::Colour(0x55c77ce0));
    g.strokePath(modulation, juce::PathStrokeType(5.0f));

    g.setColour(juce::Colour(0xffc77ce0));
    g.strokePath(modulation, juce::PathStrokeType(1.8f));

    g.setColour(juce::Colour(0xff65c4bd));
    g.strokePath(secondary, juce::PathStrokeType(1.0f));
}

// ============================================================
// LIVE ROUTING DISPLAY
// ============================================================

void MODTIONAudioProcessorEditor::drawRouting(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    const int chainCount = audioProcessor.getChainSize();
    const int visibleEffects = juce::jmin(chainCount, 5);
    const int nodeCount = visibleEffects + 2;

    const float boxWidth = visibleEffects > 3 ? 62.0f : 76.0f;
    const float boxHeight = 32.0f;
    const float gap = 9.0f;

    const float totalWidth =
        boxWidth * static_cast<float>(nodeCount)
        + gap * static_cast<float>(nodeCount - 1);

    const float startX = area.getCentreX() - totalWidth * 0.5f;
    const float y = area.getCentreY() - boxHeight * 0.5f;

    for (int i = 0; i < nodeCount; ++i)
    {
        juce::String name;
        bool active = true;

        if (i == 0)
        {
            name = "INPUT";
        }
        else if (i == nodeCount - 1)
        {
            name = "OUTPUT";
        }
        else
        {
            modtion::EffectInstance entry;

            if (audioProcessor.getChainEntry(i - 1, entry))
            {
                const auto* definition =
                    modtion::definitionFor(entry.type);

                name = definition != nullptr
                    ? juce::String(definition->name)
                    : juce::String("EFFECT");

                active = entry.enabled;
            }
        }

        const float x =
            startX + static_cast<float>(i) * (boxWidth + gap);

        const juce::Rectangle<float> box(
            x, y, boxWidth, boxHeight);

        g.setColour(
            active
                ? juce::Colour(0xff3d2029)
                : juce::Colour(0xff191316));

        g.fillRoundedRectangle(box, 5.0f);

        g.setColour(
            active
                ? juce::Colour(0xffc45b6c)
                : juce::Colour(0xff66545a));

        g.drawRoundedRectangle(box, 5.0f, 1.2f);

        g.setColour(juce::Colour(0xfff0e2e5));
        g.setFont(juce::Font(7.0f, juce::Font::bold));

        g.drawText(
            name, box,
            juce::Justification::centred,
            true);

        if (i < nodeCount - 1)
        {
            g.setColour(juce::Colour(0xffd45d70));

            g.drawLine(
                box.getRight() + 1.0f,
                box.getCentreY(),
                box.getRight() + gap - 1.0f,
                box.getCentreY(),
                1.5f);
        }
    }

    if (chainCount > visibleEffects)
    {
        g.setColour(juce::Colour(0xffd6b7bd));
        g.setFont(juce::Font(8.0f));

        g.drawText(
            "+" + juce::String(chainCount - visibleEffects)
                + " MORE EFFECTS",
            area.getX(),
            area.getBottom() - 15.0f,
            area.getWidth(),
            12.0f,
            juce::Justification::centred);
    }
}

// ============================================================
// VU METER
// ============================================================

void MODTIONAudioProcessorEditor::drawVU(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    const float meterWidth = area.getWidth() * 0.85f;
    const float meterHeight = area.getHeight() - 2.0f;

    const float meterX =
        area.getX() + (area.getWidth() - meterWidth) * 0.5f;

    const float meterY = area.getY() + 1.0f;

    drawAnalogMeter(
        g,
        juce::Rectangle<float>(
            meterX, meterY, meterWidth, meterHeight),
        displayPeakMono);
}

// ============================================================
// RESIZED
// ============================================================

void MODTIONAudioProcessorEditor::resized()
{
    const auto scaled = [this](float value)
    {
        return juce::roundToInt(value * uiScale);
    };

    const auto setBounds = [&scaled](
        juce::Component& component,
        float x,
        float y,
        float width,
        float height)
    {
        component.setBounds(
            scaled(x),
            scaled(y),
            scaled(width),
            scaled(height));
    };

    // --------------------------------------------------------
    // HEADER
    // --------------------------------------------------------

    titleLabel.setFont(
        juce::Font(scaled(36.0f), juce::Font::bold));

    manufacturerLabel.setFont(
        juce::Font(scaled(12.0f)));

    setBounds(titleLabel, 80, 25, 840, 48);
    setBounds(manufacturerLabel, 80, 73, 840, 24);

    // --------------------------------------------------------
    // DISPLAY NAVIGATION
    // --------------------------------------------------------

    setBounds(previousPageButton, 185, 230, 38, 48);
    setBounds(nextPageButton, 777, 230, 38, 48);

    // --------------------------------------------------------
    // SCALE BUTTONS
    // --------------------------------------------------------

    setBounds(scale50Button, 650, 32, 42, 25);
    setBounds(scale60Button, 696, 32, 42, 25);
    setBounds(scale70Button, 742, 32, 42, 25);
    setBounds(scale80Button, 788, 32, 42, 25);
    setBounds(scale90Button, 834, 32, 42, 25);
    setBounds(scale100Button, 880, 32, 48, 25);

    // --------------------------------------------------------
    // MASTER BYPASS
    // --------------------------------------------------------

    setBounds(masterBypassButton, 918, 42, 55, 55);
    setBounds(masterBypassLabel, 912, 94, 68, 16);

    masterBypassLabel.setFont(
        juce::Font(scaled(9.0f), juce::Font::bold));

    // --------------------------------------------------------
    // CHAIN STATUS AND MANAGEMENT
    // --------------------------------------------------------

    setBounds(chainStatusLabel, 62, 395, 230, 20);

    chainStatusLabel.setFont(
        juce::Font(scaled(10.0f), juce::Font::bold));

    setBounds(addModDistButton, 520, 394, 105, 22);
    setBounds(addClassicDistButton, 630, 394, 125, 22);
    setBounds(removeEffectButton, 760, 394, 65, 22);
    setBounds(moveEffectUpButton, 830, 394, 48, 22);
    setBounds(moveEffectDownButton, 883, 394, 58, 22);

    // --------------------------------------------------------
    // TEN CHAIN SLOTS
    // --------------------------------------------------------

    constexpr float chainStartX = 57.0f;
    constexpr float chainColumnWidth = 88.0f;

    for (int i = 0; i < chainSlotCount; ++i)
    {
        const float x =
            chainStartX + static_cast<float>(i) * chainColumnWidth;

        const auto index = static_cast<std::size_t>(i);

        setBounds(
            chainSlotButtons[index],
            x, 422, 82, 20);

        setBounds(
            chainEnableButtons[index],
            x + 3.0f, 444, 76, 17);

        setBounds(
            chainMixSliders[index],
            x + 5.0f, 463, 72, 12);

        setBounds(
            chainMixLabels[index],
            x + 5.0f, 476, 72, 12);

        chainSlotButtons[index].setFont(
            juce::Font(scaled(8.0f), juce::Font::bold));

        chainEnableButtons[index].setFont(
            juce::Font(scaled(9.0f), juce::Font::bold));

        chainMixLabels[index].setFont(
            juce::Font(scaled(8.0f)));
    }
    // --------------------------------------------------------
    // SELECTED EFFECT INFORMATION
    // --------------------------------------------------------

    setBounds(
        selectedEffectTitleLabel,
        90, 513, 820, 22);

    setBounds(
        selectedEffectCategoryLabel,
        90, 534, 820, 15);

    setBounds(
        selectedEffectDescriptionLabel,
        90, 548, 820, 14);

    selectedEffectTitleLabel.setFont(
        juce::Font(scaled(15.0f), juce::Font::bold));

    selectedEffectCategoryLabel.setFont(
        juce::Font(scaled(9.0f), juce::Font::bold));

    selectedEffectDescriptionLabel.setFont(
        juce::Font(scaled(8.0f)));

    // --------------------------------------------------------
    // UNIVERSAL KNOBS
    // --------------------------------------------------------

    int visibleKnobCount = 0;

    for (const auto& slider : universalKnobs)
    {
        if (slider.isVisible())
            ++visibleKnobCount;
    }

    if (visibleKnobCount > 0)
    {
        constexpr float left = 65.0f;
        constexpr float right = 935.0f;

        const float totalWidth = right - left;
        const float columnWidth =
            totalWidth / static_cast<float>(visibleKnobCount);

        int visibleIndex = 0;

        for (int i = 0; i < universalKnobCount; ++i)
        {
            const auto index = static_cast<std::size_t>(i);

            if (!universalKnobs[index].isVisible())
                continue;

            const float centreX =
                left + columnWidth
                    * (static_cast<float>(visibleIndex) + 0.5f);

            const float knobWidth =
                juce::jmin(82.0f, columnWidth - 5.0f);

            const float knobX = centreX - knobWidth * 0.5f;

            setBounds(
                universalKnobLabels[index],
                knobX, 564, knobWidth, 17);

            setBounds(
                universalKnobs[index],
                knobX, 580, knobWidth, 102);

            setBounds(
                universalKnobValueLabels[index],
                knobX, 684, knobWidth, 15);

            universalKnobLabels[index].setFont(
                juce::Font(scaled(10.0f), juce::Font::bold));

            universalKnobValueLabels[index].setFont(
                juce::Font(scaled(9.0f)));

            universalKnobs[index].setTextBoxStyle(
                juce::Slider::NoTextBox,
                false,
                0,
                0);

            ++visibleIndex;
        }
    }
}
