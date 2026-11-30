#include "PluginEditor.h"
#include <cmath>

// ============================================================
// ROTARY KNOB LOOK AND FEEL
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
    juce::Slider& slider
)
{
    juce::ignoreUnused(slider);

    const float size = static_cast<float>(
        juce::jmin(width, height)
    );

    const float radius = size * 0.37f;
    const float centreX = static_cast<float>(x) + width * 0.5f;
    const float centreY = static_cast<float>(y) + height * 0.43f;

    const float angle =
        rotaryStartAngle
        +
        sliderPosProportional
        * (rotaryEndAngle - rotaryStartAngle);

    const auto outerBounds = juce::Rectangle<float>(
        centreX - radius - 7.0f,
        centreY - radius - 7.0f,
        (radius + 7.0f) * 2.0f,
        (radius + 7.0f) * 2.0f
    );

    const auto knobBounds = juce::Rectangle<float>(
        centreX - radius,
        centreY - radius,
        radius * 2.0f,
        radius * 2.0f
    );

    // Dark shadow beneath the knob.

    g.setColour(juce::Colour(0xff050303));

    g.fillEllipse(
        outerBounds.translated(0.0f, 5.0f)
    );

    // Outer chrome ring.

    juce::ColourGradient chromeGradient(
        juce::Colour(0xfff0eeee),
        centreX - radius,
        centreY - radius,
        juce::Colour(0xff555052),
        centreX + radius,
        centreY + radius,
        false
    );

    chromeGradient.addColour(
        0.35,
        juce::Colour(0xffa9a4a4)
    );

    chromeGradient.addColour(
        0.65,
        juce::Colour(0xff777171)
    );

    g.setGradientFill(chromeGradient);

    g.fillEllipse(outerBounds);

    g.setColour(juce::Colour(0xff292426));

    g.drawEllipse(
        outerBounds,
        1.5f
    );

    // Dark inset ring.

    const auto insetBounds = outerBounds.reduced(5.0f);

    g.setColour(juce::Colour(0xff171315));

    g.fillEllipse(insetBounds);

    // Red indicator arc.

    const float arcRadius = radius + 1.5f;

    juce::Path arcPath;

    arcPath.addCentredArc(
        centreX,
        centreY,
        arcRadius,
        arcRadius,
        0.0f,
        rotaryStartAngle,
        angle,
        true
    );

    g.setColour(juce::Colour(0xffa51e2b));

    g.strokePath(
        arcPath,
        juce::PathStrokeType(3.0f)
    );

    // Subtle neon accent around the active arc.

    if (slider.isEnabled())
    {
        g.setColour(
            juce::Colour(0x55ff2638)
        );

        g.strokePath(
            arcPath,
            juce::PathStrokeType(7.0f)
        );
    }

    // Main black metal knob body.

    juce::ColourGradient bodyGradient(
        juce::Colour(0xff555052),
        centreX - radius * 0.65f,
        centreY - radius * 0.75f,
        juce::Colour(0xff080708),
        centreX + radius * 0.7f,
        centreY + radius * 0.8f,
        false
    );

    bodyGradient.addColour(
        0.28,
        juce::Colour(0xff292629)
    );

    bodyGradient.addColour(
        0.58,
        juce::Colour(0xff151315)
    );

    g.setGradientFill(bodyGradient);

    g.fillEllipse(knobBounds);

    // Machined outer edge.

    g.setColour(juce::Colour(0xff080708));

    g.drawEllipse(
        knobBounds,
        2.0f
    );

    // Knurled grip marks.

    const int numberOfMarks = 32;

    for (int i = 0; i < numberOfMarks; ++i)
    {
        const float markAngle =
            juce::MathConstants<float>::twoPi
            * static_cast<float>(i)
            / static_cast<float>(numberOfMarks);

        const float innerRadius = radius * 0.82f;
        const float outerRadius = radius * 0.94f;

        const float x1 =
            centreX + std::cos(markAngle) * innerRadius;

        const float y1 =
            centreY + std::sin(markAngle) * innerRadius;

        const float x2 =
            centreX + std::cos(markAngle) * outerRadius;

        const float y2 =
            centreY + std::sin(markAngle) * outerRadius;

        g.setColour(
            i % 2 == 0
                ? juce::Colour(0xff777174)
                : juce::Colour(0xff171416)
        );

        g.drawLine(
            x1,
            y1,
            x2,
            y2,
            1.4f
        );
    }

    // Upper surface reflection.

    juce::ColourGradient reflection(
        juce::Colour(0x668d8588),
        centreX - radius * 0.35f,
        centreY - radius * 0.75f,
        juce::Colour(0x001d191b),
        centreX + radius * 0.3f,
        centreY + radius * 0.1f,
        false
    );

    g.setGradientFill(reflection);

    g.fillEllipse(
        knobBounds.reduced(radius * 0.18f)
    );

    // Central inset.

    const auto centreBounds = knobBounds.reduced(
        radius * 0.31f
    );

    juce::ColourGradient centreGradient(
        juce::Colour(0xff383336),
        centreBounds.getX(),
        centreBounds.getY(),
        juce::Colour(0xff090809),
        centreBounds.getRight(),
        centreBounds.getBottom(),
        false
    );

    g.setGradientFill(centreGradient);

    g.fillEllipse(centreBounds);

    g.setColour(juce::Colour(0xff777174));

    g.drawEllipse(
        centreBounds,
        1.0f
    );

    // Moving metallic pointer.

    const float pointerLength = radius * 0.72f;

    const float pointerEndX =
        centreX + std::sin(angle) * pointerLength;

    const float pointerEndY =
        centreY - std::cos(angle) * pointerLength;

    g.setColour(juce::Colour(0xfff1e9e9));

    g.drawLine(
        centreX,
        centreY,
        pointerEndX,
        pointerEndY,
        3.2f
    );

    g.setColour(juce::Colour(0xffa81e2b));

    g.fillEllipse(
        pointerEndX - 2.5f,
        pointerEndY - 2.5f,
        5.0f,
        5.0f
    );

    // Centre screw.

    g.setColour(juce::Colour(0xffb7afb1));

    g.fillEllipse(
        centreX - 3.0f,
        centreY - 3.0f,
        6.0f,
        6.0f
    );

    g.setColour(juce::Colour(0xff302b2d));

    g.drawLine(
        centreX - 1.8f,
        centreY,
        centreX + 1.8f,
        centreY,
        0.8f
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
    bool shouldDrawButtonAsDown
)
{
    juce::ignoreUnused(backgroundColour);

    const auto bounds = button.getLocalBounds().toFloat();

    const float diameter = juce::jmin(
        bounds.getWidth(),
        bounds.getHeight()
    ) - 12.0f;

    const auto buttonBounds = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f,
        bounds.getCentreY() - diameter * 0.5f,
        diameter,
        diameter
    );

    const bool active = button.getToggleState();

    // Base shadow.

    g.setColour(juce::Colour(0xff050405));

    g.fillEllipse(
        buttonBounds.translated(0.0f, 6.0f)
    );

    // Metal housing.

    juce::ColourGradient housingGradient(
        juce::Colour(0xfff1eeee),
        buttonBounds.getX(),
        buttonBounds.getY(),
        juce::Colour(0xff555052),
        buttonBounds.getRight(),
        buttonBounds.getBottom(),
        false
    );

    housingGradient.addColour(
        0.45,
        juce::Colour(0xffaaa4a6)
    );

    g.setGradientFill(housingGradient);

    g.fillEllipse(buttonBounds);

    g.setColour(juce::Colour(0xff292528));

    g.drawEllipse(
        buttonBounds,
        2.0f
    );

    // Recessed inner ring.

    const auto innerBounds = buttonBounds.reduced(7.0f);

    g.setColour(juce::Colour(0xff292528));

    g.fillEllipse(innerBounds);

    // Switch surface.

    const float surfaceInset =
        shouldDrawButtonAsDown ? 12.0f : 9.0f;

    const auto surfaceBounds =
        innerBounds.reduced(surfaceInset);

    juce::ColourGradient surfaceGradient(
        active
            ? juce::Colour(0xffeeeeee)
            : juce::Colour(0xffaaa6a8),

        surfaceBounds.getX(),
        surfaceBounds.getY(),

        active
            ? juce::Colour(0xff777174)
            : juce::Colour(0xff393538),

        surfaceBounds.getRight(),
        surfaceBounds.getBottom(),
        false
    );

    surfaceGradient.addColour(
        0.25,
        active
            ? juce::Colour(0xffc9c4c6)
            : juce::Colour(0xff686265)
    );

    g.setGradientFill(surfaceGradient);

    g.fillEllipse(surfaceBounds);

    // Highlight.

    g.setColour(
        shouldDrawButtonAsHighlighted
            ? juce::Colour(0xfffafafa)
            : juce::Colour(0x668f898c)
    );

    g.drawEllipse(
        surfaceBounds.reduced(1.5f),
        1.5f
    );

    // Small centre reflection.

    const auto reflectionBounds = juce::Rectangle<float>(
        surfaceBounds.getX() + surfaceBounds.getWidth() * 0.2f,
        surfaceBounds.getY() + surfaceBounds.getHeight() * 0.12f,
        surfaceBounds.getWidth() * 0.6f,
        surfaceBounds.getHeight() * 0.22f
    );

    g.setColour(juce::Colour(0x33999999));

    g.fillEllipse(reflectionBounds);
}

// ============================================================
// CONSTRUCTOR
// ============================================================

MODTIONAudioProcessorEditor::MODTIONAudioProcessorEditor(
    MODTIONAudioProcessor& processor
)
    : juce::AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    // Restore the saved UI scale.

    const float restoredScale =
        audioProcessor.getUiScale();

    uiScale = std::isfinite(restoredScale)
        ? juce::jlimit(0.5f, 1.0f, restoredScale)
        : 1.0f;

    // Restore the saved display page.

    const int restoredPage =
        audioProcessor.getDisplayPage();

    currentPage = static_cast<DisplayPage>(
        juce::jlimit(0, 5, restoredPage)
    );

    setSize(
        juce::roundToInt(
            static_cast<float>(designWidth) * uiScale
        ),
        juce::roundToInt(
            static_cast<float>(designHeight) * uiScale
        )
    );

    setOpaque(true);

    // --------------------------------------------------------
    // TITLE
    // --------------------------------------------------------

    titleLabel.setText(
        "MODTION",
        juce::dontSendNotification
    );

    titleLabel.setJustificationType(
        juce::Justification::centred
    );

    titleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe6d9dc)
    );

    titleLabel.setFont(
        juce::Font(36.0f, juce::Font::bold)
    );

    addAndMakeVisible(titleLabel);

    // --------------------------------------------------------
    // MANUFACTURER
    // --------------------------------------------------------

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

    manufacturerLabel.setFont(
        juce::Font(12.0f)
    );

    addAndMakeVisible(manufacturerLabel);

    // --------------------------------------------------------
    // DRIVE LABEL
    // --------------------------------------------------------

    driveLabel.setText(
        "DRIVE",
        juce::dontSendNotification
    );

    driveLabel.setJustificationType(
        juce::Justification::centred
    );

    driveLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0)
    );

    addAndMakeVisible(driveLabel);

    // --------------------------------------------------------
    // OUTPUT LABEL
    // --------------------------------------------------------

    outputLabel.setText(
        "OUTPUT",
        juce::dontSendNotification
    );

    outputLabel.setJustificationType(
        juce::Justification::centred
    );

    outputLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0)
    );

    addAndMakeVisible(outputLabel);

    // --------------------------------------------------------
    // BYPASS LABEL
    // --------------------------------------------------------

    bypassLabel.setText(
        "MECHANICAL BYPASS",
        juce::dontSendNotification
    );

    bypassLabel.setJustificationType(
        juce::Justification::centred
    );

    bypassLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc9b9bd)
    );

    addAndMakeVisible(bypassLabel);

    // --------------------------------------------------------
    // ROTARY LOOK AND FEEL
    // --------------------------------------------------------

    driveSlider.setLookAndFeel(&rotaryLookAndFeel);
    outputSlider.setLookAndFeel(&rotaryLookAndFeel);

    driveSlider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag
    );

    outputSlider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag
    );

    driveSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        90,
        24
    );

    outputSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        90,
        24
    );

    driveSlider.setRange(
        0.0,
        10.0,
        0.01
    );

    outputSlider.setRange(
        0.0,
        1.0,
        0.001
    );

    driveSlider.setDoubleClickReturnValue(
        true,
        0.0
    );

    outputSlider.setDoubleClickReturnValue(
        true,
        1.0
    );

    const auto textColour =
        juce::Colour(0xfff1e5e8);

    const auto textBoxColour =
        juce::Colour(0xff160e11);

    const auto outlineColour =
        juce::Colour(0xff70434b);

    for (auto* slider : {
        &driveSlider,
        &outputSlider
    })
    {
        slider->setColour(
            juce::Slider::textBoxTextColourId,
            textColour
        );

        slider->setColour(
            juce::Slider::textBoxBackgroundColourId,
            textBoxColour
        );

        slider->setColour(
            juce::Slider::textBoxOutlineColourId,
            outlineColour
        );

        slider->setColour(
            juce::Slider::textBoxHighlightColourId,
            juce::Colour(0xffa52b3a)
        );

        addAndMakeVisible(*slider);
    }

    // --------------------------------------------------------
    // FOOTSWITCH
    // --------------------------------------------------------

    bypassButton.setButtonText("");

    bypassButton.setLookAndFeel(
        &footswitchLookAndFeel
    );

    bypassButton.setClickingTogglesState(true);

    bypassButton.setColour(
        juce::TextButton::buttonColourId,
        juce::Colour(0xff777777)
    );

    bypassButton.setColour(
        juce::TextButton::buttonOnColourId,
        juce::Colour(0xffaaaaaa)
    );

    addAndMakeVisible(bypassButton);

    // --------------------------------------------------------
    // DISPLAY NAVIGATION
    // --------------------------------------------------------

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
            juce::Colour(0xffe6d5d9)
        );

        button->setColour(
            juce::TextButton::textColourOnId,
            juce::Colour(0xffffffff)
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

    // --------------------------------------------------------
    // SCALE BUTTONS
    // --------------------------------------------------------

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
            juce::Colour(0xffe6d7da)
        );

        button->setColour(
            juce::TextButton::textColourOnId,
            juce::Colour(0xffffffff)
        );

        addAndMakeVisible(*button);
    }

    scale50Button.onClick = [this]()
    {
        setUiScale(0.5f);
    };

    scale60Button.onClick = [this]()
    {
        setUiScale(0.6f);
    };

    scale70Button.onClick = [this]()
    {
        setUiScale(0.7f);
    };

    scale80Button.onClick = [this]()
    {
        setUiScale(0.8f);
    };

    scale90Button.onClick = [this]()
    {
        setUiScale(0.9f);
    };

    scale100Button.onClick = [this]()
    {
        setUiScale(1.0f);
    };

    // --------------------------------------------------------
    // APVTS ATTACHMENTS
    // --------------------------------------------------------

    driveAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(
            audioProcessor.apvts,
            "DRIVE",
            driveSlider
        );

    outputAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(
            audioProcessor.apvts,
            "OUTPUT",
            outputSlider
        );

    bypassAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment
        >(
            audioProcessor.apvts,
            "BYPASS",
            bypassButton
        );

    // --------------------------------------------------------
    // INITIAL STATE
    // --------------------------------------------------------

    startTimerHz(15);

    resized();
}

// ============================================================
// DESTRUCTOR
// ============================================================

MODTIONAudioProcessorEditor::~MODTIONAudioProcessorEditor()
{
    stopTimer();

    driveSlider.setLookAndFeel(nullptr);
    outputSlider.setLookAndFeel(nullptr);

    bypassButton.setLookAndFeel(nullptr);
}

// ============================================================
// TIMER
// ============================================================

void MODTIONAudioProcessorEditor::timerCallback()
{
    repaint();
}

// ============================================================
// SCALE
// ============================================================

void MODTIONAudioProcessorEditor::setUiScale(
    float newScale
)
{
    uiScale = juce::jlimit(
        0.5f,
        1.0f,
        newScale
    );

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

// ============================================================
// DISPLAY PAGE NAVIGATION
// ============================================================

void MODTIONAudioProcessorEditor::changeDisplayPage(
    int direction
)
{
    constexpr int pageCount = 6;

    int pageIndex = static_cast<int>(currentPage);

    pageIndex += direction;

    if (pageIndex < 0)
        pageIndex = pageCount - 1;

    if (pageIndex >= pageCount)
        pageIndex = 0;

    currentPage = static_cast<DisplayPage>(pageIndex);

    audioProcessor.setDisplayPage(pageIndex);

    repaint();
}

// ============================================================
// PAINT
// ============================================================

void MODTIONAudioProcessorEditor::paint(
    juce::Graphics& graphics
)
{
    graphics.fillAll(
        juce::Colour(0xff10090c)
    );

    graphics.addTransform(
        juce::AffineTransform::scale(uiScale)
    );

    const bool pedalEnabled =
        !bypassButton.getToggleState();

    // --------------------------------------------------------
    // MAIN BURGUNDY BODY
    // --------------------------------------------------------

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
        juce::Colour(0xff240d14),
        0.0f,
        static_cast<float>(designHeight),
        false
    );

    bodyGradient.addColour(
        0.42,
        juce::Colour(0xff491522)
    );

    graphics.setGradientFill(bodyGradient);

    graphics.fillRoundedRectangle(
        body,
        18.0f
    );

    // --------------------------------------------------------
    // METALLIC OUTER FRAME
    // --------------------------------------------------------

    juce::ColourGradient frameGradient(
        juce::Colour(0xffd0c8ca),
        0.0f,
        8.0f,
        juce::Colour(0xff454044),
        0.0f,
        752.0f,
        false
    );

    graphics.setGradientFill(frameGradient);

    graphics.drawRoundedRectangle(
        body,
        18.0f,
        3.0f
    );

    graphics.setColour(
        juce::Colour(0xff170c10)
    );

    graphics.drawRoundedRectangle(
        body.reduced(7.0f),
        14.0f,
        2.0f
    );

    // --------------------------------------------------------
    // SIDE METAL INSERTS
    // --------------------------------------------------------

    juce::ColourGradient metalGradient(
        juce::Colour(0xffe0dadd),
        0.0f,
        0.0f,
        juce::Colour(0xff555052),
        0.0f,
        1.0f,
        false
    );

    graphics.setGradientFill(metalGradient);

    graphics.fillRoundedRectangle(
        19.0f,
        35.0f,
        13.0f,
        690.0f,
        5.0f
    );

    graphics.fillRoundedRectangle(
        968.0f,
        35.0f,
        13.0f,
        690.0f,
        5.0f
    );

    // --------------------------------------------------------
    // SIDE SCREWS
    // --------------------------------------------------------

    for (int i = 0; i < 4; ++i)
    {
        const float screwY =
            55.0f + static_cast<float>(i) * 215.0f;

        for (const float screwX : {25.5f, 974.5f})
        {
            graphics.setColour(
                juce::Colour(0xff282326)
            );

            graphics.fillEllipse(
                screwX - 4.0f,
                screwY - 4.0f,
                8.0f,
                8.0f
            );

            graphics.setColour(
                juce::Colour(0xffd2cacc)
            );

            graphics.drawLine(
                screwX - 2.0f,
                screwY,
                screwX + 2.0f,
                screwY,
                0.8f
            );
        }
    }

    // --------------------------------------------------------
    // HEADER ACCENTS
    // --------------------------------------------------------

    graphics.setColour(
        pedalEnabled
            ? juce::Colour(0xffc43a49)
            : juce::Colour(0xff4b3438)
    );

    graphics.fillRoundedRectangle(
        80.0f,
        111.0f,
        840.0f,
        2.0f,
        1.0f
    );

    // --------------------------------------------------------
    // DISPLAY
    // --------------------------------------------------------

    drawDisplay(
        graphics,
        juce::Rectangle<float>(
            230.0f,
            135.0f,
            540.0f,
            245.0f
        ),
        pedalEnabled
    );

    // --------------------------------------------------------
    // CONTROL PANEL
    // --------------------------------------------------------

    graphics.setColour(
        juce::Colour(0xff210f15)
    );

    graphics.fillRoundedRectangle(
        105.0f,
        410.0f,
        790.0f,
        195.0f,
        13.0f
    );

    graphics.setColour(
        juce::Colour(0xff81505a)
    );

    graphics.drawRoundedRectangle(
        105.0f,
        410.0f,
        790.0f,
        195.0f,
        13.0f,
        1.2f
    );

    // --------------------------------------------------------
    // NEON ACCENTS
    // --------------------------------------------------------

    if (pedalEnabled)
    {
        graphics.setColour(
            juce::Colour(0x66ff263d)
        );

        graphics.drawRoundedRectangle(
            108.0f,
            413.0f,
            784.0f,
            189.0f,
            11.0f,
            2.0f
        );

        graphics.setColour(
            juce::Colour(0xff9d2938)
        );

        graphics.fillRect(
            135.0f,
            400.0f,
            730.0f,
            2.0f
        );
    }

    // --------------------------------------------------------
    // FOOTSWITCH AREA
    // --------------------------------------------------------

    graphics.setColour(
        juce::Colour(0xff190d11)
    );

    graphics.fillRoundedRectangle(
        390.0f,
        605.0f,
        220.0f,
        125.0f,
        12.0f
    );

    graphics.setColour(
        juce::Colour(0xff70444d)
    );

    graphics.drawRoundedRectangle(
        390.0f,
        605.0f,
        220.0f,
        125.0f,
        12.0f,
        1.2f
    );

    // --------------------------------------------------------
    // BOTTOM BRANDING
    // --------------------------------------------------------

    graphics.setColour(
        juce::Colour(0xffc4aeb3)
    );

    graphics.setFont(
        juce::Font(10.0f)
    );

    graphics.drawText(
        "HUNTERICE RECORDS  /  MODTION",
        40,
        728,
        300,
        16,
        juce::Justification::centredLeft
    );
}

// ============================================================
// DISPLAY FRAME
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplay(
    juce::Graphics& g,
    const juce::Rectangle<float>& area,
    bool pedalEnabled
)
{
    // Outer chrome frame.

    juce::ColourGradient frameGradient(
        juce::Colour(0xffe1dadd),
        area.getX(),
        area.getY(),
        juce::Colour(0xff4a4448),
        area.getRight(),
        area.getBottom(),
        false
    );

    g.setGradientFill(frameGradient);

    g.fillRoundedRectangle(
        area,
        12.0f
    );

    // Inner dark frame.

    const auto innerFrame = area.reduced(7.0f);

    g.setColour(
        juce::Colour(0xff161014)
    );

    g.fillRoundedRectangle(
        innerFrame,
        8.0f
    );

    // Screen glass.

    const auto screenArea = innerFrame.reduced(
        8.0f,
        9.0f
    );

    g.setColour(
        juce::Colour(0xff070b10)
    );

    g.fillRoundedRectangle(
        screenArea,
        5.0f
    );

    if (!pedalEnabled)
    {
        g.setColour(
            juce::Colour(0xff050608)
        );

        g.fillRoundedRectangle(
            screenArea,
            5.0f
        );

        g.setColour(
            juce::Colour(0xff282024)
        );

        g.setFont(
            juce::Font(12.0f)
        );

        g.drawText(
            "MODTION  /  POWER OFF",
            screenArea,
            juce::Justification::centred
        );

        return;
    }

    // Screen glow border.

    g.setColour(
        juce::Colour(0xff9a3547)
    );

    g.drawRoundedRectangle(
        screenArea,
        5.0f,
        1.0f
    );

    drawDisplayContent(
        g,
        screenArea
    );
}

// ============================================================
// DISPLAY CONTENT
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplayContent(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    const juce::String pageNames[] = {
        "SPECTRUM",
        "WAVEFORM",
        "OSCILLOSCOPE",
        "MODULATION",
        "ROUTING",
        "VU METER"
    };

    const auto pageIndex =
        static_cast<int>(currentPage);

    g.setColour(
        juce::Colour(0xffe3dce0)
    );

    g.setFont(
        juce::Font(13.0f, juce::Font::bold)
    );

    g.drawText(
        pageNames[pageIndex],
        area.getX() + 16.0f,
        area.getY() + 8.0f,
        area.getWidth() - 32.0f,
        22.0f,
        juce::Justification::centredLeft
    );

    g.setColour(
        juce::Colour(0xff6e7c83)
    );

    g.setFont(
        juce::Font(8.0f)
    );

    g.drawText(
        "DISPLAY PREVIEW",
        area.getX() + 16.0f,
        area.getBottom() - 19.0f,
        area.getWidth() - 32.0f,
        12.0f,
        juce::Justification::centredRight
    );

    auto contentArea = area.reduced(
        18.0f,
        38.0f
    );

    contentArea.removeFromBottom(17.0f);

    switch (currentPage)
    {
        case DisplayPage::Spectrum:
            drawSpectrum(g, contentArea);
            break;

        case DisplayPage::Waveform:
            drawWaveform(g, contentArea);
            break;

        case DisplayPage::Oscilloscope:
            drawOscilloscope(g, contentArea);
            break;

        case DisplayPage::Modulation:
            drawModulation(g, contentArea);
            break;

        case DisplayPage::Routing:
            drawRouting(g, contentArea);
            break;

        case DisplayPage::VU:
            drawVU(g, contentArea);
            break;
    }
}

// ============================================================
// DISPLAY GRID
// ============================================================

static void drawMODTIONGrid(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    g.setColour(
        juce::Colour(0xff1d3038)
    );

    for (int i = 0; i <= 8; ++i)
    {
        const float x =
            area.getX()
            +
            area.getWidth()
            * static_cast<float>(i)
            / 8.0f;

        g.drawVerticalLine(
            juce::roundToInt(x),
            area.getY(),
            area.getBottom()
        );
    }

    for (int i = 0; i <= 4; ++i)
    {
        const float y =
            area.getY()
            +
            area.getHeight()
            * static_cast<float>(i)
            / 4.0f;

        g.drawHorizontalLine(
            juce::roundToInt(y),
            area.getX(),
            area.getRight()
        );
    }
}

// ============================================================
// SPECTRUM PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawSpectrum(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    drawMODTIONGrid(g, area);

    const float barWidth =
        area.getWidth() / 36.0f;

    for (int i = 0; i < 32; ++i)
    {
        const float position =
            static_cast<float>(i) / 31.0f;

        const float envelope =
            0.15f
            +
            0.72f
            * std::exp(-position * 3.0f);

        const float variation =
            0.16f
            * std::abs(
                std::sin(
                    static_cast<float>(i) * 1.71f
                )
            );

        const float barHeight =
            area.getHeight()
            * juce::jlimit(
                0.08f,
                0.95f,
                envelope + variation
            );

        const float barX =
            area.getX()
            +
            static_cast<float>(i) * barWidth;

        const float barY =
            area.getBottom() - barHeight;

        const juce::Colour barColour =
            position < 0.33f
                ? juce::Colour(0xff47c6b0)
                : position < 0.68f
                    ? juce::Colour(0xffd5bd62)
                    : juce::Colour(0xffd75a70);

        g.setColour(barColour);

        g.fillRoundedRectangle(
            barX + 1.0f,
            barY,
            barWidth - 2.0f,
            barHeight,
            1.5f
        );
    }

    g.setColour(
        juce::Colour(0xffaab7bf)
    );

    g.setFont(8.0f);

    g.drawText(
        "20 Hz",
        area.getX(),
        area.getBottom() + 1.0f,
        45.0f,
        12.0f,
        juce::Justification::centredLeft
    );

    g.drawText(
        "1 kHz",
        area.getCentreX() - 25.0f,
        area.getBottom() + 1.0f,
        50.0f,
        12.0f,
        juce::Justification::centred
    );

    g.drawText(
        "20 kHz",
        area.getRight() - 45.0f,
        area.getBottom() + 1.0f,
        45.0f,
        12.0f,
        juce::Justification::centredRight
    );
}

// ============================================================
// WAVEFORM PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawWaveform(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    drawMODTIONGrid(g, area);

    juce::Path waveform;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            /
            static_cast<float>(pointCount - 1);

        const float x =
            area.getX() + t * area.getWidth();

        const float envelope =
            0.65f + 0.2f * std::sin(t * 9.0f);

        const float wave =
            std::sin(t * 35.0f)
            * envelope;

        const float y =
            area.getCentreY()
            -
            wave * area.getHeight() * 0.38f;

        if (i == 0)
            waveform.startNewSubPath(x, y);
        else
            waveform.lineTo(x, y);
    }

    g.setColour(
        juce::Colour(0xff45c9b7)
    );

    g.strokePath(
        waveform,
        juce::PathStrokeType(2.0f)
    );
}

// ============================================================
// OSCILLOSCOPE PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawOscilloscope(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    drawMODTIONGrid(g, area);

    juce::Path wave;

    constexpr int pointCount = 220;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            /
            static_cast<float>(pointCount - 1);

        const float x =
            area.getX() + t * area.getWidth();

        const float signal =
            std::sin(t * 18.0f * juce::MathConstants<float>::pi)
            *
            std::exp(-t * 0.3f);

        const float y =
            area.getCentreY()
            -
            signal * area.getHeight() * 0.38f;

        if (i == 0)
            wave.startNewSubPath(x, y);
        else
            wave.lineTo(x, y);
    }

    g.setColour(
        juce::Colour(0xffe6bd63)
    );

    g.strokePath(
        wave,
        juce::PathStrokeType(2.0f)
    );
}

// ============================================================
// MODULATION PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawModulation(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    drawMODTIONGrid(g, area);

    juce::Path modulation;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i)
            /
            static_cast<float>(pointCount - 1);

        const float x =
            area.getX() + t * area.getWidth();

        const float signal =
            std::sin(t * 6.0f * juce::MathConstants<float>::pi)
            *
            std::sin(t * 1.5f * juce::MathConstants<float>::pi);

        const float y =
            area.getCentreY()
            -
            signal * area.getHeight() * 0.4f;

        if (i == 0)
            modulation.startNewSubPath(x, y);
        else
            modulation.lineTo(x, y);
    }

    g.setColour(
        juce::Colour(0xffc77ce0)
    );

    g.strokePath(
        modulation,
        juce::PathStrokeType(2.0f)
    );
}

// ============================================================
// ROUTING PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawRouting(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    const juce::String names[] = {
        "INPUT",
        "DRIVE",
        "OUTPUT"
    };

    const float boxWidth = 82.0f;
    const float boxHeight = 35.0f;

    const float gap = 35.0f;

    const float totalWidth =
        boxWidth * 3.0f + gap * 2.0f;

    const float startX =
        area.getCentreX() - totalWidth * 0.5f;

    const float y =
        area.getCentreY() - boxHeight * 0.5f;

    for (int i = 0; i < 3; ++i)
    {
        const float x =
            startX
            +
            static_cast<float>(i) * (boxWidth + gap);

        const juce::Rectangle<float> box(
            x,
            y,
            boxWidth,
            boxHeight
        );

        g.setColour(
            juce::Colour(0xff3d2029)
        );

        g.fillRoundedRectangle(
            box,
            5.0f
        );

        g.setColour(
            juce::Colour(0xffc45b6c)
        );

        g.drawRoundedRectangle(
            box,
            5.0f,
            1.2f
        );

        g.setColour(
            juce::Colour(0xfff0e2e5)
        );

        g.setFont(9.0f);

        g.drawText(
            names[i],
            box,
            juce::Justification::centred
        );

        if (i < 2)
        {
            const float lineStart =
                box.getRight() + 3.0f;

            const float lineEnd =
                box.getRight() + gap - 3.0f;

            g.setColour(
                juce::Colour(0xffd45d70)
            );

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
// VU METER PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawVU(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    const float meterWidth = 18.0f;
    const float meterHeight = area.getHeight() * 0.55f;

    const float meterY =
        area.getCentreY() - meterHeight * 0.5f;

    const float leftX =
        area.getCentreX() - 35.0f;

    const float rightX =
        area.getCentreX() + 17.0f;

    for (const float x : {leftX, rightX})
    {
        const juce::Rectangle<float> meter(
            x,
            meterY,
            meterWidth,
            meterHeight
        );

        g.setColour(
            juce::Colour(0xff202b31)
        );

        g.fillRoundedRectangle(
            meter,
            3.0f
        );

        for (int i = 0; i < 12; ++i)
        {
            const float segmentHeight =
                meterHeight / 12.0f;

            const float segmentY =
                meter.getBottom()
                -
                static_cast<float>(i + 1) * segmentHeight;

            const juce::Colour segmentColour =
                i < 7
                    ? juce::Colour(0xff4cc3a4)
                    : i < 10
                        ? juce::Colour(0xffd8bb5e)
                        : juce::Colour(0xffd85868);

            g.setColour(segmentColour.withAlpha(0.8f));

            g.fillRoundedRectangle(
                x + 2.0f,
                segmentY + 1.0f,
                meterWidth - 4.0f,
                segmentHeight - 2.0f,
                1.0f
            );
        }
    }

    g.setColour(
        juce::Colour(0xffdce1e4)
    );

    g.setFont(9.0f);

    g.drawText(
        "L",
        leftX,
        meterY - 15.0f,
        meterWidth,
        12.0f,
        juce::Justification::centred
    );

    g.drawText(
        "R",
        rightX,
        meterY - 15.0f,
        meterWidth,
        12.0f,
        juce::Justification::centred
    );
}

// ============================================================
// RESIZED
// ============================================================

void MODTIONAudioProcessorEditor::resized()
{
    const float scale = uiScale;

    const auto scaled = [scale](float value)
    {
        return juce::roundToInt(value * scale);
    };

    titleLabel.setFont(
        juce::Font(scaled(36.0f), juce::Font::bold)
    );

    manufacturerLabel.setFont(
        juce::Font(scaled(12.0f))
    );

    driveLabel.setFont(
        juce::Font(scaled(18.0f), juce::Font::bold)
    );

    outputLabel.setFont(
        juce::Font(scaled(18.0f), juce::Font::bold)
    );

    bypassLabel.setFont(
        juce::Font(scaled(11.0f), juce::Font::bold)
    );

    titleLabel.setBounds(
        scaled(80.0f),
        scaled(25.0f),
        scaled(840.0f),
        scaled(48.0f)
    );

    manufacturerLabel.setBounds(
        scaled(80.0f),
        scaled(73.0f),
        scaled(840.0f),
        scaled(24.0f)
    );

    previousPageButton.setBounds(
        scaled(185.0f),
        scaled(230.0f),
        scaled(38.0f),
        scaled(48.0f)
    );

    nextPageButton.setBounds(
        scaled(777.0f),
        scaled(230.0f),
        scaled(38.0f),
        scaled(48.0f)
    );

    // Six UI scale buttons.

    scale50Button.setBounds(
        scaled(650.0f),
        scaled(32.0f),
        scaled(42.0f),
        scaled(25.0f)
    );

    scale60Button.setBounds(
        scaled(696.0f),
        scaled(32.0f),
        scaled(42.0f),
        scaled(25.0f)
    );

    scale70Button.setBounds(
        scaled(742.0f),
        scaled(32.0f),
        scaled(42.0f),
        scaled(25.0f)
    );

    scale80Button.setBounds(
        scaled(788.0f),
        scaled(32.0f),
        scaled(42.0f),
        scaled(25.0f)
    );

    scale90Button.setBounds(
        scaled(834.0f),
        scaled(32.0f),
        scaled(42.0f),
        scaled(25.0f)
    );

    scale100Button.setBounds(
        scaled(880.0f),
        scaled(32.0f),
        scaled(48.0f),
        scaled(25.0f)
    );

    driveLabel.setBounds(
        scaled(245.0f),
        scaled(420.0f),
        scaled(190.0f),
        scaled(30.0f)
    );

    outputLabel.setBounds(
        scaled(565.0f),
        scaled(420.0f),
        scaled(190.0f),
        scaled(30.0f)
    );

    driveSlider.setBounds(
        scaled(245.0f),
        scaled(445.0f),
        scaled(190.0f),
        scaled(150.0f)
    );

    outputSlider.setBounds(
        scaled(565.0f),
        scaled(445.0f),
        scaled(190.0f),
        scaled(150.0f)
    );

    driveSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        scaled(90.0f),
        scaled(24.0f)
    );

    outputSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        scaled(90.0f),
        scaled(24.0f)
    );

    bypassButton.setBounds(
        scaled(450.0f),
        scaled(615.0f),
        scaled(100.0f),
        scaled(85.0f)
    );

    bypassLabel.setBounds(
        scaled(400.0f),
        scaled(700.0f),
        scaled(200.0f),
        scaled(20.0f)
    );
}