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
        const juce::String& parameterID,
        float fallback)
    {
        auto* parameter = state.getRawParameterValue(parameterID);

        return parameter != nullptr
            ? parameter->load()
            : fallback;
    }

    void drawSpeaker(
        juce::Graphics& g,
        float centreX,
        float centreY,
        float diameter)
    {
        const float radius = diameter * 0.5f;

        g.setColour(juce::Colour(0xff050203));
        g.fillEllipse(
            centreX - radius,
            centreY - radius,
            diameter,
            diameter
        );

        juce::ColourGradient bezel(
            juce::Colour(0xffdedede),
            centreX - radius,
            centreY - radius,
            juce::Colour(0xff444444),
            centreX + radius,
            centreY + radius,
            false
        );

        g.setGradientFill(bezel);
        g.fillEllipse(
            centreX - radius * 0.92f,
            centreY - radius * 0.92f,
            radius * 1.84f,
            radius * 1.84f
        );

        const float coneRadius = radius * 0.75f;

        juce::ColourGradient cone(
            juce::Colour(0xff303030),
            centreX - coneRadius,
            centreY - coneRadius,
            juce::Colour(0xff050505),
            centreX + coneRadius,
            centreY + coneRadius,
            false
        );

        g.setGradientFill(cone);
        g.fillEllipse(
            centreX - coneRadius,
            centreY - coneRadius,
            coneRadius * 2.0f,
            coneRadius * 2.0f
        );

        g.setColour(juce::Colour(0xff777777).withAlpha(0.35f));

        for (int i = 1; i <= 3; ++i)
        {
            const float r = coneRadius * (0.25f + 0.18f * i);

            g.drawEllipse(
                centreX - r,
                centreY - r,
                r * 2.0f,
                r * 2.0f,
                0.7f
            );
        }

        const float capRadius = coneRadius * 0.32f;

        juce::ColourGradient cap(
            juce::Colour(0xff555555),
            centreX - capRadius,
            centreY - capRadius,
            juce::Colour(0xff080808),
            centreX + capRadius,
            centreY + capRadius,
            false
        );

        g.setGradientFill(cap);
        g.fillEllipse(
            centreX - capRadius,
            centreY - capRadius,
            capRadius * 2.0f,
            capRadius * 2.0f
        );

        g.setColour(juce::Colour(0xff4bc9bd).withAlpha(0.16f));
        g.fillEllipse(
            centreX - coneRadius * 0.8f,
            centreY - coneRadius * 0.8f,
            coneRadius * 1.6f,
            coneRadius * 1.6f
        );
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
                juce::roundToInt(x),
                area.getY(),
                area.getBottom()
            );
        }

        for (int i = 0; i <= 4; ++i)
        {
            const float y = area.getY()
                + area.getHeight() * static_cast<float>(i) / 4.0f;

            g.drawHorizontalLine(
                juce::roundToInt(y),
                area.getX(),
                area.getRight()
            );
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
            bounds.getX(),
            bounds.getY(),
            juce::Colour(0xff51432c),
            bounds.getRight(),
            bounds.getBottom(),
            false
        );

        g.setGradientFill(housing);
        g.fillRoundedRectangle(bounds, 7.0f);

        const auto face = bounds.reduced(9.0f);

        g.setColour(juce::Colour(0xff21190e));
        g.fillRoundedRectangle(face, 4.0f);

        const float centreX = face.getCentreX();
        const float centreY = face.getY() + face.getHeight() * 0.75f;

        const float radius = juce::jmax(
            5.0f,
            juce::jmin(face.getWidth() * 0.42f, face.getHeight() * 0.65f)
        );

        const float startAngle =
            juce::MathConstants<float>::pi * 1.12f;

        const float endAngle =
            juce::MathConstants<float>::pi * 1.88f;

        juce::Path arc;
        arc.addCentredArc(
            centreX,
            centreY,
            radius,
            radius,
            0.0f,
            startAngle,
            endAngle,
            true
        );

        g.setColour(juce::Colour(0xffd6b36d));
        g.strokePath(arc, juce::PathStrokeType(2.0f));

        for (int i = 0; i <= 20; ++i)
        {
            const float p = static_cast<float>(i) / 20.0f;
            const float angle = startAngle + p * (endAngle - startAngle);

            const float inner = radius - ((i % 5 == 0) ? 10.0f : 5.0f);

            g.drawLine(
                centreX + std::cos(angle) * inner,
                centreY + std::sin(angle) * inner,
                centreX + std::cos(angle) * radius,
                centreY + std::sin(angle) * radius,
                (i % 5 == 0) ? 1.8f : 0.8f
            );
        }

        const float safeLevel = juce::jlimit(0.0f, 1.0f, level);
        const float needleAngle =
            startAngle + safeLevel * (endAngle - startAngle);

        const float needleLength = radius - 7.0f;

        g.setColour(juce::Colour(0xffe7c56e));

        g.drawLine(
            centreX,
            centreY,
            centreX + std::cos(needleAngle) * needleLength,
            centreY + std::sin(needleAngle) * needleLength,
            2.0f
        );

        g.fillEllipse(
            centreX - 4.0f,
            centreY - 4.0f,
            8.0f,
            8.0f
        );
    }
}

// ============================================================
// ROTARY LOOK AND FEEL
// ============================================================

void MODTIONRotaryLookAndFeel::drawRotarySlider(
    juce::Graphics& g,
    int x,
    int y,
    int width,
    int height,
    float sliderPosProportional,
    float rotaryStartAngle,
    float rotaryEndAngle,
    juce::Slider& slider)
{
    juce::ignoreUnused(slider);

    const float size = static_cast<float>(
        juce::jmin(width, height)
    );

    const float centreX = static_cast<float>(x) + width * 0.5f;
    const float centreY = static_cast<float>(y) + height * 0.5f;

    const float radius = size * 0.38f;
    const float rimRadius = size * 0.46f;

    const float safePosition = juce::jlimit(
        0.0f,
        1.0f,
        std::isfinite(sliderPosProportional)
            ? sliderPosProportional
            : 0.0f
    );

    const float angle = rotaryStartAngle
        + safePosition * (rotaryEndAngle - rotaryStartAngle);

    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillEllipse(
        centreX - radius + 3.0f,
        centreY - radius + 5.0f,
        radius * 2.0f,
        radius * 2.0f
    );

    juce::ColourGradient rim(
        juce::Colour(0xffdddddd),
        centreX - rimRadius,
        centreY - rimRadius,
        juce::Colour(0xff454545),
        centreX + rimRadius,
        centreY + rimRadius,
        false
    );

    rim.addColour(0.5, juce::Colour(0xff999999));

    g.setGradientFill(rim);
    g.fillEllipse(
        centreX - rimRadius,
        centreY - rimRadius,
        rimRadius * 2.0f,
        rimRadius * 2.0f
    );

    juce::ColourGradient knob(
        juce::Colour(0xff454545),
        centreX - radius,
        centreY - radius,
        juce::Colour(0xff090909),
        centreX + radius,
        centreY + radius,
        false
    );

    g.setGradientFill(knob);
    g.fillEllipse(
        centreX - radius,
        centreY - radius,
        radius * 2.0f,
        radius * 2.0f
    );

    for (int i = 0; i < 40; ++i)
    {
        const float a =
            juce::MathConstants<float>::twoPi
            * static_cast<float>(i) / 40.0f;

        g.setColour(juce::Colour(0xff777777).withAlpha(0.55f));

        g.drawLine(
            centreX + std::cos(a) * radius * 0.86f,
            centreY + std::sin(a) * radius * 0.86f,
            centreX + std::cos(a) * radius * 0.98f,
            centreY + std::sin(a) * radius * 0.98f,
            1.4f
        );
    }

    juce::Graphics::ScopedSaveState state(g);

    g.addTransform(
        juce::AffineTransform::rotation(
            angle,
            centreX,
            centreY
        )
    );

    juce::ColourGradient indicator(
        juce::Colour(0xffffffff),
        centreX - 2.0f,
        centreY - radius,
        juce::Colour(0xff888888),
        centreX + 2.0f,
        centreY - radius * 0.45f,
        false
    );

    g.setGradientFill(indicator);

    g.fillRoundedRectangle(
        centreX - 2.5f,
        centreY - radius + 5.0f,
        5.0f,
        radius * 0.48f,
        2.0f
    );
}

// ============================================================
// FOOTSWITCH LOOK AND FEEL
// ============================================================

void MODTIONFootswitchLookAndFeel::drawButtonBackground(
    juce::Graphics& g,
    juce::Button& button,
    const juce::Colour& backgroundColour,
    bool shouldDrawButtonAsHighlighted,
    bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(backgroundColour);

    const auto bounds = button.getLocalBounds().toFloat();

    const float diameter = juce::jmax(
        1.0f,
        juce::jmin(bounds.getWidth(), bounds.getHeight()) - 12.0f
    );

    const auto circle = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f,
        bounds.getCentreY() - diameter * 0.5f,
        diameter,
        diameter
    );

    const bool active = button.getToggleState();

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(circle.translated(0.0f, 5.0f));

    juce::ColourGradient metal(
        juce::Colour(0xffeeeeee),
        circle.getX(),
        circle.getY(),
        juce::Colour(0xff555052),
        circle.getRight(),
        circle.getBottom(),
        false
    );

    g.setGradientFill(metal);
    g.fillEllipse(circle);

    const auto inner = circle.reduced(7.0f);

    g.setColour(juce::Colour(0xff242124));
    g.fillEllipse(inner);

    const auto surface = inner.reduced(
        shouldDrawButtonAsDown ? 12.0f : 9.0f
    );

    juce::ColourGradient surfaceGradient(
        active
            ? juce::Colour(0xffe8e8e8)
            : juce::Colour(0xff999999),
        surface.getX(),
        surface.getY(),
        active
            ? juce::Colour(0xff777777)
            : juce::Colour(0xff393939),
        surface.getRight(),
        surface.getBottom(),
        false
    );

    g.setGradientFill(surfaceGradient);
    g.fillEllipse(surface);

    if (shouldDrawButtonAsHighlighted)
    {
        g.setColour(juce::Colours::white.withAlpha(0.25f));
        g.drawEllipse(surface.reduced(2.0f), 1.0f);
    }
}

// ============================================================
// BYPASS LED LOOK AND FEEL
// ============================================================

void MODTIONLedButtonLookAndFeel::drawButtonBackground(
    juce::Graphics& g,
    juce::Button& button,
    const juce::Colour& backgroundColour,
    bool shouldDrawButtonAsHighlighted,
    bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(
        backgroundColour,
        shouldDrawButtonAsHighlighted,
        shouldDrawButtonAsDown
    );

    const auto bounds = button.getLocalBounds().toFloat();

    const float diameter = juce::jmax(
        1.0f,
        juce::jmin(bounds.getWidth(), bounds.getHeight()) - 12.0f
    );

    const auto circle = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f,
        bounds.getCentreY() - diameter * 0.5f,
        diameter,
        diameter
    );

    const bool bypassed = button.getToggleState();

    const juce::Colour ledColour = bypassed
        ? juce::Colour(0xffdf3548)
        : juce::Colour(0xff39c77a);

    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillEllipse(circle.translated(0.0f, 5.0f));

    juce::ColourGradient metal(
        juce::Colour(0xffeeeeee),
        circle.getX(),
        circle.getY(),
        juce::Colour(0xff555052),
        circle.getRight(),
        circle.getBottom(),
        false
    );

    g.setGradientFill(metal);
    g.fillEllipse(circle);

    const auto inner = circle.reduced(8.0f);

    g.setColour(juce::Colour(0xff181618));
    g.fillEllipse(inner);

    const float ledSize = diameter * 0.28f;

    const auto led = juce::Rectangle<float>(
        circle.getCentreX() - ledSize * 0.5f,
        circle.getCentreY() - ledSize * 0.5f,
        ledSize,
        ledSize
    );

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

    const int restoredPage = audioProcessor.getDisplayPage();

    currentPage = static_cast<DisplayPage>(
        juce::jlimit(0, 5, restoredPage)
    );

    setSize(
        juce::roundToInt(designWidth * uiScale),
        juce::roundToInt(designHeight * uiScale)
    );

    setOpaque(true);

    // Header
    titleLabel.setText("MODTION", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(
        juce::Label::textColourId,
        warmWhite
    );
    titleLabel.setFont(juce::Font(36.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    manufacturerLabel.setText(
        "HUNTERICE RECORDS",
        juce::dontSendNotification
    );

    manufacturerLabel.setJustificationType(
        juce::Justification::centred
    );

    manufacturerLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc2aeb2)
    );

    manufacturerLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(manufacturerLabel);

    // Display navigation
    previousPageButton.setButtonText("<");
    nextPageButton.setButtonText(">");

    for (auto* button : {
        &previousPageButton,
        &nextPageButton
    })
    {
        button->setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff3a2026)
        );

        button->setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff6d2934)
        );

        button->setColour(
            juce::TextButton::textColourOffId,
            warmWhite
        );

        addAndMakeVisible(*button);
    }

    previousPageButton.onClick = [this]()
    {
        changeDisplayPage(-1);
    };

    nextPageButton.onClick = [this]()
    {
        changeDisplayPage(1);
    };

    // UI scale buttons
    scale50Button.setButtonText("50%");
    scale60Button.setButtonText("60%");
    scale70Button.setButtonText("70%");
    scale80Button.setButtonText("80%");
    scale90Button.setButtonText("90%");
    scale100Button.setButtonText("100%");

    for (auto* button : {
        &scale50Button,
        &scale60Button,
        &scale70Button,
        &scale80Button,
        &scale90Button,
        &scale100Button
    })
    {
        button->setColour(
            juce::TextButton::buttonColourId,
            juce::Colour(0xff28171b)
        );

        button->setColour(
            juce::TextButton::buttonOnColourId,
            juce::Colour(0xff702b36)
        );

        button->setColour(
            juce::TextButton::textColourOffId,
            warmWhite
        );

        button->setColour(
            juce::TextButton::textColourOnId,
            juce::Colours::white
        );

        addAndMakeVisible(*button);
    }

    scale50Button.onClick = [this]() { setUiScale(0.5f); };
    scale60Button.onClick = [this]() { setUiScale(0.6f); };
    scale70Button.onClick = [this]() { setUiScale(0.7f); };
    scale80Button.onClick = [this]() { setUiScale(0.8f); };
    scale90Button.onClick = [this]() { setUiScale(0.9f); };
    scale100Button.onClick = [this]() { setUiScale(1.0f); };

    // MOD DIST controls
    modTitleLabel.setText("MOD DIST", juce::dontSendNotification);
    modTitleLabel.setJustificationType(juce::Justification::centred);
    modTitleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffffd7dc)
    );
    modTitleLabel.setFont(juce::Font(20.0f, juce::Font::bold));
    addAndMakeVisible(modTitleLabel);

    setupRotary(
        modDriveSlider,
        modDriveLabel,
        "DRIVE",
        "mod_drive",
        modDriveAttachment
    );

    setupRotary(
        modMixSlider,
        modMixLabel,
        "MIX",
        "mod_mix",
        modMixAttachment
    );

    setupSelector(
        modModeBox,
        modModeLabel,
        "TYPE",
        {
            "Tonal Drive",
            "Pitch Pulse",
            "Tonal Wavefold",
            "Tonal Fuzz"
        },
        "mod_mode",
        modModeAttachment
    );

    setupSelector(
        modCharacterBox,
        modCharacterLabel,
        "CHARACTER",
        {
            "Tube",
            "Digital",
            "Hybrid"
        },
        "mod_char",
        modCharacterAttachment
    );

    setupFootswitch(
        modOnButton,
        modOnLabel,
        "ON",
        "POWER",
        "mod_on",
        modOnAttachment
    );

    setupFootswitch(
        modBypassButton,
        modBypassLabel,
        "BYPASS",
        "BYPASS",
        "mod_bypass",
        modBypassAttachment
    );

    // CLASSIC DIST controls
    clsTitleLabel.setText(
        "CLASSIC DIST",
        juce::dontSendNotification
    );

    clsTitleLabel.setJustificationType(
        juce::Justification::centred
    );

    clsTitleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffffd7dc)
    );

    clsTitleLabel.setFont(
        juce::Font(20.0f, juce::Font::bold)
    );

    addAndMakeVisible(clsTitleLabel);

    setupRotary(
        clsDriveSlider,
        clsDriveLabel,
        "DRIVE",
        "cls_drive",
        clsDriveAttachment
    );

    setupRotary(
        clsMixSlider,
        clsMixLabel,
        "MIX",
        "cls_mix",
        clsMixAttachment
    );

    setupSelector(
        clsModeBox,
        clsModeLabel,
        "TYPE",
        {
            "Drive",
            "Overdrive",
            "Distortion",
            "Fuzz"
        },
        "cls_mode",
        clsModeAttachment
    );

    setupSelector(
        clsCharacterBox,
        clsCharacterLabel,
        "CHARACTER",
        {
            "Tube",
            "Digital",
            "Hybrid"
        },
        "cls_char",
        clsCharacterAttachment
    );

    setupFootswitch(
        clsOnButton,
        clsOnLabel,
        "ON",
        "POWER",
        "cls_on",
        clsOnAttachment
    );

    setupFootswitch(
        clsBypassButton,
        clsBypassLabel,
        "BYPASS",
        "BYPASS",
        "cls_bypass",
        clsBypassAttachment
    );

    startTimerHz(15);

    resized();
}

// ============================================================
// CONTROL SETUP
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

    slider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag
    );

    slider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        66,
        20
    );

    slider.setRange(0.0, 10.0, 0.01);

    slider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xfff1e5e8)
    );

    slider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colour(0xff160e11)
    );

    slider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff70434b)
    );

    slider.setColour(
        juce::Slider::textBoxHighlightColourId,
        juce::Colour(0xffa52b3a)
    );

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);

    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0)
    );

    label.setFont(juce::Font(13.0f, juce::Font::bold));

    addAndMakeVisible(slider);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(
            audioProcessor.apvts,
            parameterID,
            slider
        );

    if (auto* parameter = audioProcessor.apvts.getParameter(parameterID))
    {
        if (auto* ranged =
            dynamic_cast<juce::RangedAudioParameter*>(parameter))
        {
            const float defaultValue =
                ranged->convertFrom0to1(ranged->getDefaultValue());

            slider.setDoubleClickReturnValue(
                true,
                static_cast<double>(defaultValue)
            );
        }
    }
}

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
        juce::Colour(0xffe7cbd0)
    );

    label.setFont(juce::Font(11.0f, juce::Font::bold));

    box.setColour(
        juce::ComboBox::backgroundColourId,
        juce::Colour(0xff211217)
    );

    box.setColour(
        juce::ComboBox::textColourId,
        juce::Colour(0xfff1e5e8)
    );

    box.setColour(
        juce::ComboBox::outlineColourId,
        juce::Colour(0xff81505a)
    );

    box.setColour(
        juce::ComboBox::arrowColourId,
        juce::Colour(0xffe4c4ca)
    );

    for (int i = 0; i < items.size(); ++i)
        box.addItem(items[i], i + 1);

    addAndMakeVisible(box);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ComboBoxAttachment
        >(
            audioProcessor.apvts,
            parameterID,
            box
        );
}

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

    button.setColour(
        juce::TextButton::textColourOffId,
        juce::Colour(0xfff4e8eb)
    );

    button.setColour(
        juce::TextButton::textColourOnId,
        juce::Colours::white
    );

    if (buttonText == "BYPASS")
        button.setLookAndFeel(&ledButtonLookAndFeel);
    else
        button.setLookAndFeel(&footswitchLookAndFeel);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);

    label.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc9b9bd)
    );

    label.setFont(juce::Font(10.0f, juce::Font::bold));

    addAndMakeVisible(button);
    addAndMakeVisible(label);

    attachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment
        >(
            audioProcessor.apvts,
            parameterID,
            button
        );
}

// ============================================================
// DESTRUCTOR
// ============================================================

MODTIONAudioProcessorEditor::~MODTIONAudioProcessorEditor()
{
    stopTimer();

    modDriveSlider.setLookAndFeel(nullptr);
    modMixSlider.setLookAndFeel(nullptr);

    clsDriveSlider.setLookAndFeel(nullptr);
    clsMixSlider.setLookAndFeel(nullptr);

    modOnButton.setLookAndFeel(nullptr);
    modBypassButton.setLookAndFeel(nullptr);

    clsOnButton.setLookAndFeel(nullptr);
    clsBypassButton.setLookAndFeel(nullptr);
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
            0.0f,
            1.0f,
            (20.0f * std::log10(peak) + 20.0f) / 23.0f
        );

    const double now =
        juce::Time::getMillisecondCounterHiRes();

    if (lastMeterUpdateMs <= 0.0)
    {
        displayPeakMono = target;
    }
    else
    {
        const float dt = static_cast<float>(
            juce::jlimit(
                1.0,
                100.0,
                now - lastMeterUpdateMs
            )
        );

        const float tau = target > displayPeakMono
            ? 60.0f
            : 300.0f;

        const float alpha = 1.0f - std::exp(-dt / tau);

        displayPeakMono +=
            alpha * (target - displayPeakMono);
    }

    lastMeterUpdateMs = now;

    repaint();
}

// ============================================================
// SCALE AND NAVIGATION
// ============================================================

void MODTIONAudioProcessorEditor::setUiScale(float newScale)
{
    uiScale = juce::jlimit(0.5f, 1.0f, newScale);

    audioProcessor.setUiScale(uiScale);

    setSize(
        juce::roundToInt(
            static_cast<float>(designWidth) * uiScale
        ),
        juce::roundToInt(
            static_cast<float>(designHeight) * uiScale
        )
    );
}

void MODTIONAudioProcessorEditor::changeDisplayPage(int direction)
{
    constexpr int pageCount = 6;

    int pageIndex =
        static_cast<int>(currentPage) + direction;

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

    g.addTransform(
        juce::AffineTransform::scale(uiScale)
    );

    const bool modActive =
        readRawParameter(audioProcessor.apvts, "mod_on", 1.0f) > 0.5f
        && readRawParameter(audioProcessor.apvts, "mod_bypass", 0.0f) < 0.5f;

    const bool classicActive =
        readRawParameter(audioProcessor.apvts, "cls_on", 1.0f) > 0.5f
        && readRawParameter(audioProcessor.apvts, "cls_bypass", 0.0f) < 0.5f;

    const bool anyPedalActive = modActive || classicActive;

    const juce::Rectangle<float> body(
        8.0f,
        8.0f,
        984.0f,
        744.0f
    );

    juce::ColourGradient bodyGradient(
        juce::Colour(0xff69212f),
        0.0f,
        0.0f,
        darkBurgundy,
        0.0f,
        static_cast<float>(designHeight),
        false
    );

    bodyGradient.addColour(0.42, burgundyColour);

    g.setGradientFill(bodyGradient);
    g.fillRoundedRectangle(body, 18.0f);

    juce::ColourGradient frameGradient(
        juce::Colour(0xffd0c8ca),
        0.0f,
        8.0f,
        juce::Colour(0xff454044),
        0.0f,
        752.0f,
        false
    );

    g.setGradientFill(frameGradient);
    g.drawRoundedRectangle(body, 18.0f, 3.0f);

    g.setColour(juce::Colour(0xff170c10));
    g.drawRoundedRectangle(body.reduced(7.0f), 14.0f, 2.0f);

    // Metal side rails
    juce::ColourGradient metal(
        juce::Colour(0xffe0dadd),
        0.0f,
        0.0f,
        juce::Colour(0xff555052),
        0.0f,
        1.0f,
        false
    );

    g.setGradientFill(metal);

    g.fillRoundedRectangle(19.0f, 35.0f, 13.0f, 690.0f, 5.0f);
    g.fillRoundedRectangle(968.0f, 35.0f, 13.0f, 690.0f, 5.0f);

    // Screws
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
        anyPedalActive
            ? neonRed
            : juce::Colour(0xff4b3438)
    );

    g.fillRoundedRectangle(80.0f, 111.0f, 840.0f, 2.0f, 1.0f);

    // Speakers
    drawSpeaker(g, 110.0f, 257.0f, 134.0f);
    drawSpeaker(g, 890.0f, 257.0f, 134.0f);

    // Screen
    drawDisplay(
        g,
        juce::Rectangle<float>(
            230.0f,
            135.0f,
            540.0f,
            245.0f
        ),
        anyPedalActive
    );

    // Pedal housings
    const juce::Rectangle<float> modPanel(
        55.0f,
        390.0f,
        435.0f,
        330.0f
    );

    const juce::Rectangle<float> classicPanel(
        510.0f,
        390.0f,
        435.0f,
        330.0f
    );

    auto drawPedalPanel = [&g](
        const juce::Rectangle<float>& panel,
        bool active)
    {
        g.setColour(juce::Colour(0xff160a0e));
        g.fillRoundedRectangle(
            panel.translated(0.0f, 5.0f),
            13.0f
        );

        juce::ColourGradient panelGradient(
            juce::Colour(0xff5b1d2b),
            panel.getX(),
            panel.getY(),
            juce::Colour(0xff210d13),
            panel.getRight(),
            panel.getBottom(),
            false
        );

        panelGradient.addColour(
            0.45,
            juce::Colour(0xff39131d)
        );

        g.setGradientFill(panelGradient);
        g.fillRoundedRectangle(panel, 13.0f);

        g.setColour(juce::Colour(0xffa77b83));
        g.drawRoundedRectangle(panel, 13.0f, 1.4f);

        g.setColour(
            active
                ? juce::Colour(0x66ff4358)
                : juce::Colour(0x33444444)
        );

        g.drawRoundedRectangle(
            panel.reduced(4.0f),
            10.0f,
            1.0f
        );

        g.setColour(juce::Colour(0x55ffffff));

        g.drawLine(
            panel.getX() + 20.0f,
            panel.getY() + 43.0f,
            panel.getRight() - 20.0f,
            panel.getY() + 43.0f,
            1.0f
        );
    };

    drawPedalPanel(modPanel, modActive);
    drawPedalPanel(classicPanel, classicActive);

    g.setColour(juce::Colour(0xffc4aeb3));
    g.setFont(juce::Font(9.0f));

    g.drawText(
        "HUNTERICE RECORDS",
        40,
        731,
        200,
        14,
        juce::Justification::centredLeft
    );
}

// ============================================================
// DISPLAY
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplay(
    juce::Graphics& g,
    const juce::Rectangle<float>& area,
    bool enabled)
{
    juce::ColourGradient frame(
        juce::Colour(0xffe1dadd),
        area.getX(),
        area.getY(),
        juce::Colour(0xff4a4448),
        area.getRight(),
        area.getBottom(),
        false
    );

    g.setGradientFill(frame);
    g.fillRoundedRectangle(area, 12.0f);

    const auto inner = area.reduced(7.0f);

    g.setColour(juce::Colour(0xff161014));
    g.fillRoundedRectangle(inner, 8.0f);

    const auto screen = inner.reduced(8.0f, 9.0f);

    juce::ColourGradient glass(
        juce::Colour(0xff101b20),
        screen.getX(),
        screen.getY(),
        juce::Colour(0xff030608),
        screen.getRight(),
        screen.getBottom(),
        false
    );

    g.setGradientFill(glass);
    g.fillRoundedRectangle(screen, 5.0f);

    if (!enabled)
    {
        g.setColour(juce::Colour(0xff050608));
        g.fillRoundedRectangle(screen, 5.0f);

        g.setColour(juce::Colour(0xff62565a));
        g.setFont(juce::Font(12.0f));

        g.drawText(
            "MODTION  /  STANDBY",
            screen,
            juce::Justification::centred
        );

        return;
    }

    drawScreenGlow(g, screen);
    drawDisplayContent(g, screen);
}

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
        0,
        5,
        static_cast<int>(currentPage)
    );

    g.setColour(juce::Colour(0xffe3dce0));
    g.setFont(juce::Font(13.0f, juce::Font::bold));

    g.drawText(
        pageNames[pageIndex],
        area.getX() + 16.0f,
        area.getY() + 7.0f,
        area.getWidth() - 32.0f,
        21.0f,
        juce::Justification::centredLeft
    );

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
            juce::Justification::centredRight
        );
    }
    else
    {
        g.drawText(
            "VISUAL PREVIEW / NOT CONNECTED TO LIVE AUDIO",
            area.getX() + 16.0f,
            area.getBottom() - 17.0f,
            area.getWidth() - 32.0f,
            11.0f,
            juce::Justification::centredRight
        );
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
// SPECTRUM
// ============================================================

void MODTIONAudioProcessorEditor::drawSpectrum(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    drawGrid(g, area);

    const float barWidth = area.getWidth() / 36.0f;

    for (int i = 0; i < 32; ++i)
    {
        const float position =
            static_cast<float>(i) / 31.0f;

        const float envelope =
            0.15f + 0.72f * std::exp(-position * 3.0f);

        const float variation =
            0.16f * std::abs(
                std::sin(static_cast<float>(i) * 1.71f)
            );

        const float barHeight =
            area.getHeight()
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
            barX - 1.0f,
            barY - 2.0f,
            barWidth,
            barHeight + 3.0f,
            2.0f
        );

        g.setColour(colour);

        g.fillRoundedRectangle(
            barX + 1.0f,
            barY,
            barWidth - 2.0f,
            barHeight,
            1.5f
        );
    }
}

// ============================================================
// WAVEFORM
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

        const float wave =
            std::sin(t * 35.0f) * envelope;

        const float y =
            area.getCentreY()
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
// OSCILLOSCOPE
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
        area.getX(),
        area.getRight()
    );

    juce::Path wave;

    constexpr int pointCount = 220;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            / static_cast<float>(pointCount - 1);

        const float x =
            area.getX() + t * area.getWidth();

        const float signal =
            std::sin(
                t * 18.0f * juce::MathConstants<float>::pi
            ) * std::exp(-t * 0.3f);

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
// MODULATION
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

        const float x =
            area.getX() + t * area.getWidth();

        const float signal =
            std::sin(
                t * 6.0f * juce::MathConstants<float>::pi
            )
            * std::sin(
                t * 1.5f * juce::MathConstants<float>::pi
            );

        const float secondSignal =
            std::sin(
                t * 12.0f * juce::MathConstants<float>::pi
            ) * 0.35f;

        const float y =
            area.getCentreY()
            - signal * area.getHeight() * 0.4f;

        const float secondY =
            area.getCentreY()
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
// ROUTING
// ============================================================

void MODTIONAudioProcessorEditor::drawRouting(
    juce::Graphics& g,
    const juce::Rectangle<float>& area)
{
    const juce::String names[] = {
        "INPUT",
        "MOD DIST",
        "CLASSIC DIST",
        "OUTPUT"
    };

    const float boxWidth = 76.0f;
    const float boxHeight = 35.0f;
    const float gap = 22.0f;

    const float totalWidth =
        boxWidth * 4.0f + gap * 3.0f;

    const float startX =
        area.getCentreX() - totalWidth * 0.5f;

    const float y =
        area.getCentreY() - boxHeight * 0.5f;

    for (int i = 0; i < 4; ++i)
    {
        const float x =
            startX + static_cast<float>(i) * (boxWidth + gap);

        const juce::Rectangle<float> box(
            x,
            y,
            boxWidth,
            boxHeight
        );

        g.setColour(juce::Colour(0xff3d2029));
        g.fillRoundedRectangle(box, 5.0f);

        g.setColour(juce::Colour(0xffc45b6c));
        g.drawRoundedRectangle(box, 5.0f, 1.2f);

        g.setColour(juce::Colour(0xfff0e2e5));
        g.setFont(juce::Font(8.0f, juce::Font::bold));

        g.drawText(
            names[i],
            box,
            juce::Justification::centred
        );

        if (i < 3)
        {
            const float lineStart = box.getRight() + 3.0f;
            const float lineEnd = box.getRight() + gap - 3.0f;

            g.setColour(juce::Colour(0xffd45d70));

            g.drawLine(
                lineStart,
                box.getCentreY(),
                lineEnd,
                box.getCentreY(),
                2.0f
            );
        }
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
            meterX,
            meterY,
            meterWidth,
            meterHeight
        ),
        displayPeakMono
    );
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

    auto setBounds = [&scaled](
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
            scaled(height)
        );
    };

    // Header
    titleLabel.setFont(
        juce::Font(scaled(36.0f), juce::Font::bold)
    );

    manufacturerLabel.setFont(
        juce::Font(scaled(12.0f))
    );

    setBounds(titleLabel, 80, 25, 840, 48);
    setBounds(manufacturerLabel, 80, 73, 840, 24);

    // Display navigation
    setBounds(previousPageButton, 185, 230, 38, 48);
    setBounds(nextPageButton, 777, 230, 38, 48);

    // Scale buttons
    setBounds(scale50Button, 650, 32, 42, 25);
    setBounds(scale60Button, 696, 32, 42, 25);
    setBounds(scale70Button, 742, 32, 42, 25);
    setBounds(scale80Button, 788, 32, 42, 25);
    setBounds(scale90Button, 834, 32, 42, 25);
    setBounds(scale100Button, 880, 32, 48, 25);

    // Pedal title labels
    modTitleLabel.setFont(
        juce::Font(scaled(20.0f), juce::Font::bold)
    );

    clsTitleLabel.setFont(
        juce::Font(scaled(20.0f), juce::Font::bold)
    );

    setBounds(modTitleLabel, 75, 397, 395, 35);
    setBounds(clsTitleLabel, 530, 397, 395, 35);

    // MOD DIST selectors
    setBounds(modModeLabel, 78, 440, 175, 18);
    setBounds(modModeBox, 78, 460, 175, 30);

    setBounds(modCharacterLabel, 265, 440, 175, 18);
    setBounds(modCharacterBox, 265, 460, 175, 30);

    // CLASSIC DIST selectors
    setBounds(clsModeLabel, 533, 440, 175, 18);
    setBounds(clsModeBox, 533, 460, 175, 30);

    setBounds(clsCharacterLabel, 720, 440, 175, 18);
    setBounds(clsCharacterBox, 720, 460, 175, 30);

    // MOD DIST rotary controls
    setBounds(modDriveLabel, 85, 500, 100, 20);
    setBounds(modDriveSlider, 75, 520, 120, 130);

    setBounds(modMixLabel, 195, 500, 100, 20);
    setBounds(modMixSlider, 185, 520, 120, 130);

    // CLASSIC DIST rotary controls
    setBounds(clsDriveLabel, 540, 500, 100, 20);
    setBounds(clsDriveSlider, 530, 520, 120, 130);

    setBounds(clsMixLabel, 650, 500, 100, 20);
    setBounds(clsMixSlider, 640, 520, 120, 130);

    // MOD DIST footswitches
    setBounds(modOnButton, 330, 510, 76, 76);
    setBounds(modOnLabel, 330, 586, 76, 18);

    setBounds(modBypassButton, 410, 510, 76, 76);
    setBounds(modBypassLabel, 410, 586, 76, 18);

    // CLASSIC DIST footswitches
    setBounds(clsOnButton, 785, 510, 76, 76);
    setBounds(clsOnLabel, 785, 586, 76, 18);

    setBounds(clsBypassButton, 865, 510, 76, 76);
    setBounds(clsBypassLabel, 865, 586, 76, 18);

    // Scaled slider text boxes
    const int textWidth = scaled(66.0f);
    const int textHeight = scaled(20.0f);

    for (auto* slider : {
        &modDriveSlider,
        &modMixSlider,
        &clsDriveSlider,
        &clsMixSlider
    })
    {
        slider->setTextBoxStyle(
            juce::Slider::TextBoxBelow,
            false,
            textWidth,
            textHeight
        );
    }

    for (auto* label : {
        &modDriveLabel,
        &modMixLabel,
        &clsDriveLabel,
        &clsMixLabel
    })
    {
        label->setFont(
            juce::Font(scaled(13.0f), juce::Font::bold)
        );
    }

    for (auto* label : {
        &modModeLabel,
        &modCharacterLabel,
        &clsModeLabel,
        &clsCharacterLabel
    })
    {
        label->setFont(
            juce::Font(scaled(11.0f), juce::Font::bold)
        );
    }

    for (auto* label : {
        &modOnLabel,
        &modBypassLabel,
        &clsOnLabel,
        &clsBypassLabel
    })
    {
        label->setFont(
            juce::Font(scaled(10.0f), juce::Font::bold)
        );
    }
}