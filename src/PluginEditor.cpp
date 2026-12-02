#include "PluginEditor.h"
#include <cmath>

// ============================================================
// COLOURS AND SMALL DRAWING HELPERS
// ============================================================

namespace
{
    const juce::Colour backgroundColour  { 0xff10090c };
    const juce::Colour burgundyColour    { 0xff491522 };
    const juce::Colour darkBurgundy      { 0xff240d14 };
    const juce::Colour neonRed           { 0xffc43a49 };
    const juce::Colour warmWhite         { 0xffe6d9dc };

    // --------------------------------------------------------
    // SPEAKER DRAWING HELPER (FIXED LAYER ORDER)
    // --------------------------------------------------------

    void drawMODTIONSpeaker(
        juce::Graphics& g,
        float centreX,
        float centreY,
        float diameter
    )
    {
        const float radius = diameter * 0.5f;

        // 1. Deep Recessed Housing & Inner Shadow
        {
            const float recessRadius = radius + 2.0f;

            juce::ColourGradient shadowGrad(
                juce::Colour(0xff000000).withAlpha(0.7f),
                centreX - recessRadius,
                centreY - recessRadius,
                juce::Colour(0x00000000),
                centreX + recessRadius * 0.5f,
                centreY + recessRadius * 0.5f,
                false
            );

            g.setGradientFill(shadowGrad);
            g.fillEllipse(
                centreX - recessRadius,
                centreY - recessRadius,
                recessRadius * 2.0f,
                recessRadius * 2.0f
            );

            g.setColour(juce::Colour(0xff050203));
            g.fillEllipse(
                centreX - radius + 2.0f,
                centreY - radius + 2.0f,
                (radius - 2.0f) * 2.0f,
                (radius - 2.0f) * 2.0f
            );
        }

        // 2. Multi-layered Metallic Bezel
        {
            const float rOuter = radius;

            juce::ColourGradient bezelGrad(
                juce::Colour(0xffdcdcdc),
                centreX - rOuter,
                centreY - rOuter,
                juce::Colour(0xff4a4a4a),
                centreX + rOuter,
                centreY + rOuter,
                false
            );
            bezelGrad.addColour(0.5, juce::Colour(0xff999999));

            g.setGradientFill(bezelGrad);
            g.fillEllipse(
                centreX - rOuter,
                centreY - rOuter,
                rOuter * 2.0f,
                rOuter * 2.0f
            );
        }

        {
            const float rOuter = radius * 0.85f;
            const float rInner = radius * 0.78f;

            juce::ColourGradient chamferGrad(
                juce::Colour(0xffeeeeee),
                centreX - rOuter,
                centreY - rOuter,
                juce::Colour(0xff666666),
                centreX + rOuter,
                centreY + rOuter,
                false
            );

            g.setGradientFill(chamferGrad);
            g.fillEllipse(
                centreX - rOuter,
                centreY - rOuter,
                rOuter * 2.0f,
                rOuter * 2.0f
            );

            g.setColour(juce::Colour(0xffffffff).withAlpha(0.4f));
            g.drawEllipse(
                centreX - rInner - 0.5f,
                centreY - rInner - 0.5f,
                (rInner + 0.5f) * 2.0f,
                (rInner + 0.5f) * 2.0f,
                0.5f
            );
        }

        // 3. Speaker Cone Assembly
        {
            const float coneRadius = radius * 0.76f;

            {
                juce::ColourGradient coneGrad(
                    juce::Colour(0xff050505),
                    centreX,
                    centreY,
                    juce::Colour(0xff252525),
                    centreX + coneRadius,
                    centreY + coneRadius,
                    false
                );

                g.setGradientFill(coneGrad);
                g.fillEllipse(
                    centreX - coneRadius,
                    centreY - coneRadius,
                    coneRadius * 2.0f,
                    coneRadius * 2.0f
                );

                g.setColour(juce::Colour(0xff000000).withAlpha(0.1f));
                for (int i = 1; i <= 3; ++i)
                {
                    float r = coneRadius * (0.3f + static_cast<float>(i) * 0.2f);
                    g.drawEllipse(
                        centreX - r,
                        centreY - r,
                        r * 2.0f,
                        r * 2.0f,
                        0.5f
                    );
                }
            }

            {
                const float glowRadius = coneRadius * 0.85f;

                juce::ColourGradient glowGrad(
                    juce::Colour(0xff00ffff).withAlpha(0.15f),
                    centreX,
                    centreY,
                    juce::Colour(0xff008080).withAlpha(0.0f),
                    centreX + glowRadius,
                    centreY + glowRadius,
                    true
                );

                g.setGradientFill(glowGrad);
                g.fillEllipse(
                    centreX - glowRadius,
                    centreY - glowRadius,
                    glowRadius * 2.0f,
                    glowRadius * 2.0f
                );
            }

            {
                juce::Path meshClip;
                meshClip.addEllipse(
                    centreX - coneRadius,
                    centreY - coneRadius,
                    coneRadius * 2.0f,
                    coneRadius * 2.0f
                );

                juce::Graphics::ScopedSaveState state(g);
                g.reduceClipRegion(meshClip);

                g.setColour(juce::Colour(0xffaaaaaa).withAlpha(0.15f));

                const float spacing = 3.0f;
                const float limit = coneRadius + 1.0f;

                for (float x = centreX - limit; x <= centreX + limit; x += spacing)
                {
                    g.drawLine(x, centreY - limit, x, centreY + limit, 0.5f);
                }

                for (float y = centreY - limit; y <= centreY + limit; y += spacing)
                {
                    g.drawLine(centreX - limit, y, centreX + limit, y, 0.5f);
                }
            }

            {
                const float capRadius = coneRadius * 0.35f;

                g.setColour(juce::Colours::black.withAlpha(0.6f));
                g.fillEllipse(
                    centreX - capRadius + 1.5f,
                    centreY - capRadius + 1.5f,
                    capRadius * 2.0f,
                    capRadius * 2.0f
                );

                juce::ColourGradient capGrad(
                    juce::Colour(0xff333333),
                    centreX - capRadius,
                    centreY - capRadius,
                    juce::Colour(0xff020202),
                    centreX + capRadius,
                    centreY + capRadius,
                    false
                );

                capGrad.addColour(0.15, juce::Colour(0xff555555));

                g.setGradientFill(capGrad);
                g.fillEllipse(
                    centreX - capRadius,
                    centreY - capRadius,
                    capRadius * 2.0f,
                    capRadius * 2.0f
                );

                g.setColour(juce::Colours::white.withAlpha(0.15f));
                g.fillEllipse(
                    centreX - capRadius * 0.3f,
                    centreY - capRadius * 0.3f,
                    capRadius * 0.5f,
                    capRadius * 0.5f
                );
            }
        }
    }

    void drawMODTIONGrid(
        juce::Graphics& g,
        const juce::Rectangle<float>& area,
        juce::Colour gridColour = juce::Colour(0xff26343a)
    )
    {
        g.setColour(gridColour.withAlpha(0.75f));

        for (int i = 0; i <= 8; ++i)
        {
            const float x = area.getX() + area.getWidth() * static_cast<float>(i) / 8.0f;
            g.drawVerticalLine(juce::roundToInt(x), area.getY(), area.getBottom());
        }

        for (int i = 0; i <= 4; ++i)
        {
            const float y = area.getY() + area.getHeight() * static_cast<float>(i) / 4.0f;
            g.drawHorizontalLine(juce::roundToInt(y), area.getX(), area.getRight());
        }
    }

    void drawScreenGlow(
        juce::Graphics& g,
        const juce::Rectangle<float>& area,
        juce::Colour colour
    )
    {
        g.setColour(colour.withAlpha(0.10f));
        g.fillRoundedRectangle(area.expanded(3.0f), 5.0f);

        g.setColour(colour.withAlpha(0.8f));
        g.drawRoundedRectangle(area, 3.0f, 1.0f);
    }

    void drawAnalogMeter(
        juce::Graphics& g,
        const juce::Rectangle<float>& bounds,
        const juce::String& channel,
        float level
    )
    {
        const auto panel = bounds;

        juce::ColourGradient housing(
            juce::Colour(0xffd5c9a8),
            panel.getX(),
            panel.getY(),
            juce::Colour(0xff51432c),
            panel.getRight(),
            panel.getBottom(),
            false
        );

        g.setGradientFill(housing);
        g.fillRoundedRectangle(panel, 7.0f);

        g.setColour(juce::Colour(0xff17110a));
        g.drawRoundedRectangle(panel, 7.0f, 2.0f);

        const auto inset = panel.reduced(5.0f);
        g.setColour(juce::Colour(0xff21190e));
        g.fillRoundedRectangle(inset, 4.0f);

        const auto face = inset.reduced(4.0f);

        juce::ColourGradient faceGradient(
            juce::Colour(0xffffe59a),
            face.getX(),
            face.getY(),
            juce::Colour(0xff8e5c1e),
            face.getX(),
            face.getBottom(),
            false
        );

        faceGradient.addColour(0.42, juce::Colour(0xffe9b957));
        faceGradient.addColour(0.78, juce::Colour(0xffbd812f));

        g.setGradientFill(faceGradient);
        g.fillRoundedRectangle(face, 3.0f);

        juce::ColourGradient reflection(
            juce::Colour(0x66fff5d5),
            face.getX(),
            face.getY(),
            juce::Colour(0x00fff5d5),
            face.getCentreX(),
            face.getCentreY(),
            false
        );

        g.setGradientFill(reflection);
        auto reflectionRect = face.withHeight(face.getHeight() * 0.34f);
        g.fillRoundedRectangle(reflectionRect, 3.0f);

        const float centreX = panel.getCentreX();
        const float centreY = panel.getY() + panel.getHeight() * 0.70f;

        const float maxRadiusByWidth = (face.getWidth() * 0.5f) - 6.0f;
        const float maxRadiusByHeight = centreY - face.getY() - 6.0f;
        const float radius = juce::jmin(maxRadiusByWidth, maxRadiusByHeight);

        const float startAngle = juce::MathConstants<float>::pi * 1.12f;
        const float endAngle   = juce::MathConstants<float>::pi * 1.88f;

        juce::Path scaleArc;
        scaleArc.addCentredArc(centreX, centreY, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(juce::Colour(0xff4a2b10));
        g.strokePath(scaleArc, juce::PathStrokeType(2.0f));

        constexpr int tickCount = 21;
        for (int i = 0; i < tickCount; ++i)
        {
            const float proportion = static_cast<float>(i) / static_cast<float>(tickCount - 1);
            const float angle = startAngle + proportion * (endAngle - startAngle);
            const bool major = (i % 5 == 0);
            const float innerRadius = radius - (major ? 14.0f : 8.0f);
            const float outerRadius = radius - 2.0f;
            g.setColour(juce::Colour(0xff39200b));
            g.drawLine(
                centreX + std::cos(angle) * innerRadius,
                centreY + std::sin(angle) * innerRadius,
                centreX + std::cos(angle) * outerRadius,
                centreY + std::sin(angle) * outerRadius,
                major ? 2.0f : 1.0f
            );
        }

        g.setColour(juce::Colour(0xff42270e));
        g.setFont(juce::Font(9.0f, juce::Font::bold));
        const juce::String scaleLabels[] = { "-20", "-10", "-7", "-5", "-3", "0", "+3" };
        for (int i = 0; i < 7; ++i)
        {
            const float proportion = static_cast<float>(i) / 6.0f;
            const float angle = startAngle + proportion * (endAngle - startAngle);
            const float labelRadius = radius - 26.0f;
            g.drawText(
                scaleLabels[i],
                juce::Rectangle<float>(
                    centreX + std::cos(angle) * labelRadius - 14.0f,
                    centreY + std::sin(angle) * labelRadius - 6.0f,
                    28.0f, 12.0f
                ),
                juce::Justification::centred
            );
        }

        const float safeLevel = juce::jlimit(0.0f, 1.0f, level);
        const float needleAngle = startAngle + safeLevel * (endAngle - startAngle);
        const float needleLength = radius - 18.0f;
        const float needleX = centreX + std::cos(needleAngle) * needleLength;
        const float needleY = centreY + std::sin(needleAngle) * needleLength;

        g.setColour(juce::Colour(0x663b1c08));
        g.drawLine(centreX + 1.0f, centreY + 1.0f, needleX + 1.0f, needleY + 1.0f, 3.0f);
        g.setColour(juce::Colour(0xff54230b));
        g.drawLine(centreX, centreY, needleX, needleY, 2.0f);
        g.setColour(juce::Colour(0xff4b2c14));
        g.fillEllipse(centreX - 6.0f, centreY - 6.0f, 12.0f, 12.0f);
        g.setColour(juce::Colour(0xffd6b36d));
        g.fillEllipse(centreX - 2.5f, centreY - 2.5f, 5.0f, 5.0f);

        g.setColour(juce::Colour(0xff4a2a10));
        g.setFont(juce::Font(10.0f, juce::Font::bold));
        g.drawText(channel, panel.getX() + 5.0f, panel.getY() + 6.0f, panel.getWidth() - 10.0f, 14.0f, juce::Justification::centred);

        g.setFont(juce::Font(7.5f, juce::Font::plain));
        g.drawText("MODTION  /  VU", face.getX() + 5.0f, face.getBottom() - 16.0f, face.getWidth() - 10.0f, 12.0f, juce::Justification::centred);
        g.setColour(juce::Colour(0x55ffffff));
        g.drawLine(face.getX() + 8.0f, face.getY() + 4.0f, face.getRight() - 8.0f, face.getY() + 4.0f, 1.0f);
    }
}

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

    const float size = static_cast<float>(juce::jmin(width, height));
    const float centreX = static_cast<float>(x) + width * 0.5f;
    const float centreY = static_cast<float>(y) + height * 0.5f;

    const float knobRadius = size * 0.38f;
    const float rimRadius  = size * 0.46f;
    const float capRadius  = knobRadius * 0.35f;

    float safeProportion = sliderPosProportional;
    if (!std::isfinite(safeProportion)) safeProportion = 0.0f;
    const float clampedProportion = juce::jlimit(0.0f, 1.0f, safeProportion);

    const float totalAngleRange = rotaryEndAngle - rotaryStartAngle;
    const float currentAngleRad = rotaryStartAngle + (clampedProportion * totalAngleRange);

    {
        const float shadowOffset = knobRadius * 0.15f;
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillEllipse(centreX - knobRadius + shadowOffset * 0.5f, centreY - knobRadius + shadowOffset, knobRadius * 2.0f, knobRadius * 2.0f);
    }

    {
        juce::Path rimPath;
        rimPath.addEllipse(centreX - rimRadius, centreY - rimRadius, rimRadius * 2.0f, rimRadius * 2.0f);

        juce::ColourGradient rimGrad(
            juce::Colour(0xffd0d0d0), centreX - rimRadius, centreY - rimRadius,
            juce::Colour(0xff505050), centreX + rimRadius, centreY + rimRadius, false
        );
        rimGrad.addColour(0.5, juce::Colour(0xff909090));

        g.setGradientFill(rimGrad);
        g.fillPath(rimPath);
        g.setColour(juce::Colour(0xff303030));
        g.strokePath(rimPath, juce::PathStrokeType(1.0f));
    }

    {
        juce::Graphics::ScopedSaveState scopedState(g);
        g.addTransform(juce::AffineTransform::rotation(currentAngleRad, centreX, centreY));

        {
            g.setColour(juce::Colour(0xff111111));
            g.fillEllipse(centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
        }

        {
            const int numKnurls = 48;
            g.setColour(juce::Colour(0xff333333));
            for (int i = 0; i < numKnurls; ++i)
            {
                float angle = juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(numKnurls);
                float rInner = knobRadius * 0.85f;
                float rOuter = knobRadius * 0.98f;
                g.drawLine(
                    centreX + std::cos(angle) * rInner, centreY + std::sin(angle) * rInner,
                    centreX + std::cos(angle) * rOuter, centreY + std::sin(angle) * rOuter, 1.5f
                );
            }
        }

        {
            const float indWidth = 5.0f;
            const float indHeight = knobRadius * 0.45f;
            juce::ColourGradient indGrad(
                juce::Colour(0xffeeeeee), centreX - indWidth/2, centreY - knobRadius,
                juce::Colour(0xff888888), centreX + indWidth/2, centreY - knobRadius + indHeight, false
            );
            g.setGradientFill(indGrad);
            g.fillRoundedRectangle(centreX - indWidth/2, centreY - knobRadius + 2.0f, indWidth, indHeight, 1.0f);
        }

        {
            juce::ColourGradient capGrad(
                juce::Colour(0xff444444), centreX - capRadius, centreY - capRadius,
                juce::Colour(0xff111111), centreX + capRadius, centreY + capRadius, false
            );
            g.setGradientFill(capGrad);
            g.fillEllipse(centreX - capRadius, centreY - capRadius, capRadius * 2.0f, capRadius * 2.0f);

            g.setColour(juce::Colour(0xff050505));
            g.drawLine(centreX - capRadius * 0.6f, centreY, centreX + capRadius * 0.6f, centreY, 1.5f);

            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.drawEllipse(centreX - capRadius, centreY - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);
        }
    }

    {
        juce::ColourGradient volumeGrad(
            juce::Colour(0xffffffff).withAlpha(0.05f), centreX, centreY - knobRadius,
            juce::Colour(0xff000000).withAlpha(0.25f), centreX, centreY + knobRadius, false
        );
        g.setGradientFill(volumeGrad);
        g.fillEllipse(centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    }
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
    constexpr float designHeight = 76.0f;
    const float scale = juce::jmax(0.1f, bounds.getHeight() / designHeight);
    const float outerPadding = 12.0f * scale;
    const float diameter = juce::jmax(1.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - outerPadding);
    const auto buttonBounds = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f, bounds.getCentreY() - diameter * 0.5f, diameter, diameter
    );
    const bool active = button.getToggleState();

    g.setColour(juce::Colour(0xff050405));
    g.fillEllipse(buttonBounds.translated(0.0f, 6.0f * scale));

    juce::ColourGradient housingGradient(
        juce::Colour(0xfff1eeee), buttonBounds.getX(), buttonBounds.getY(),
        juce::Colour(0xff555052), buttonBounds.getRight(), buttonBounds.getBottom(), false
    );
    housingGradient.addColour(0.45, juce::Colour(0xffaaa4a6));
    g.setGradientFill(housingGradient);
    g.fillEllipse(buttonBounds);
    g.setColour(juce::Colour(0xff292528));
    g.drawEllipse(buttonBounds, juce::jmax(0.5f, 2.0f * scale));

    const float innerReduction = juce::jmax(0.0f, 7.0f * scale);
    const auto innerBounds = buttonBounds.reduced(innerReduction);
    if (innerBounds.getWidth() > 0.0f && innerBounds.getHeight() > 0.0f)
    {
        g.setColour(juce::Colour(0xff292528));
        g.fillEllipse(innerBounds);
        const float surfaceInset = juce::jmax(0.0f, (shouldDrawButtonAsDown ? 12.0f : 9.0f) * scale);
        const auto surfaceBounds = innerBounds.reduced(surfaceInset);
        if (surfaceBounds.getWidth() > 0.0f && surfaceBounds.getHeight() > 0.0f)
        {
            juce::ColourGradient surfaceGradient(
                active ? juce::Colour(0xffeeeeee) : juce::Colour(0xffaaa6a8),
                surfaceBounds.getX(), surfaceBounds.getY(),
                active ? juce::Colour(0xff777174) : juce::Colour(0xff393538),
                surfaceBounds.getRight(), surfaceBounds.getBottom(), false
            );
            surfaceGradient.addColour(0.25, active ? juce::Colour(0xffc9c4c6) : juce::Colour(0xff686265));
            g.setGradientFill(surfaceGradient);
            g.fillEllipse(surfaceBounds);

            const float highlightReduction = juce::jmax(0.0f, 1.5f * scale);
            const auto highlightBounds = surfaceBounds.reduced(highlightReduction);
            if (highlightBounds.getWidth() > 0.0f && highlightBounds.getHeight() > 0.0f)
            {
                g.setColour(shouldDrawButtonAsHighlighted ? juce::Colour(0xfffafafa) : juce::Colour(0x668f898c));
                g.drawEllipse(highlightBounds, juce::jmax(0.5f, 1.5f * scale));
            }
            const auto reflectionBounds = juce::Rectangle<float>(
                surfaceBounds.getX() + surfaceBounds.getWidth() * 0.2f,
                surfaceBounds.getY() + surfaceBounds.getHeight() * 0.12f,
                surfaceBounds.getWidth() * 0.6f,
                surfaceBounds.getHeight() * 0.22f
            );
            if (reflectionBounds.getWidth() > 0.0f && reflectionBounds.getHeight() > 0.0f)
            {
                g.setColour(juce::Colour(0x33999999));
                g.fillEllipse(reflectionBounds);
            }
        }
    }
}

// ============================================================
// LED BUTTON LOOK AND FEEL (For Global Bypass)
// ============================================================

void MODTIONLedButtonLookAndFeel::drawButtonBackground(
    juce::Graphics& g,
    juce::Button& button,
    const juce::Colour& backgroundColour,
    bool shouldDrawButtonAsHighlighted,
    bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(backgroundColour);
    juce::ignoreUnused(shouldDrawButtonAsHighlighted);
    juce::ignoreUnused(shouldDrawButtonAsDown);

    const auto bounds = button.getLocalBounds().toFloat();
    constexpr float designHeight = 76.0f;
    const float scale = juce::jmax(0.1f, bounds.getHeight() / designHeight);
    const float outerPadding = 12.0f * scale;
    const float diameter = juce::jmax(1.0f, juce::jmin(bounds.getWidth(), bounds.getHeight()) - outerPadding);
    const auto buttonBounds = juce::Rectangle<float>(
        bounds.getCentreX() - diameter * 0.5f, bounds.getCentreY() - diameter * 0.5f, diameter, diameter
    );

    const bool isBypassed = button.getToggleState();
    const juce::Colour ledColor = isBypassed ? juce::Colours::red : juce::Colours::green;

    g.setColour(juce::Colour(0xff050405));
    g.fillEllipse(buttonBounds.translated(0.0f, 6.0f * scale));

    juce::ColourGradient housingGradient(
        juce::Colour(0xfff1eeee), buttonBounds.getX(), buttonBounds.getY(),
        juce::Colour(0xff555052), buttonBounds.getRight(), buttonBounds.getBottom(), false
    );
    housingGradient.addColour(0.45, juce::Colour(0xffaaa4a6));
    g.setGradientFill(housingGradient);
    g.fillEllipse(buttonBounds);
    g.setColour(juce::Colour(0xff292528));
    g.drawEllipse(buttonBounds, juce::jmax(0.5f, 2.0f * scale));

    const float innerReduction = juce::jmax(0.0f, 7.0f * scale);
    const auto innerBounds = buttonBounds.reduced(innerReduction);
    if (innerBounds.getWidth() > 0.0f && innerBounds.getHeight() > 0.0f)
    {
        g.setColour(juce::Colour(0xff292528));
        g.fillEllipse(innerBounds);

        const float ledSize = diameter * 0.3f;
        const float ledX = buttonBounds.getCentreX() - ledSize * 0.5f;
        const float ledY = buttonBounds.getCentreY() - ledSize * 0.5f;

        g.setColour(ledColor.withAlpha(0.9f));
        g.fillEllipse(ledX, ledY, ledSize, ledSize);

        g.setColour(ledColor.withAlpha(0.3f));
        g.fillEllipse(ledX - ledSize*0.2f, ledY - ledSize*0.2f, ledSize*1.4f, ledSize*1.4f);
    }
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
    const float restoredScale = audioProcessor.getUiScale();
    uiScale = std::isfinite(restoredScale) ? juce::jlimit(0.5f, 1.0f, restoredScale) : 1.0f;

    const int restoredPage = audioProcessor.getDisplayPage();
    currentPage = static_cast<DisplayPage>(juce::jlimit(0, 5, restoredPage));

    setSize(
        juce::roundToInt(static_cast<float>(designWidth) * uiScale),
        juce::roundToInt(static_cast<float>(designHeight) * uiScale)
    );
    setOpaque(true);

    titleLabel.setText("MODTION", juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setColour(juce::Label::textColourId, warmWhite);
    titleLabel.setFont(juce::Font(36.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel);

    manufacturerLabel.setText("HUNTERICE RECORDS", juce::dontSendNotification);
    manufacturerLabel.setJustificationType(juce::Justification::centred);
    manufacturerLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc2aeb2));
    manufacturerLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(manufacturerLabel);

    driveLabel.setText("DRIVE", juce::dontSendNotification);
    driveLabel.setJustificationType(juce::Justification::centred);
    driveLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe7cbd0));
    addAndMakeVisible(driveLabel);

    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    outputLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe7cbd0));
    addAndMakeVisible(outputLabel);

    bypassLabel.setText("GLOBAL BYPASS", juce::dontSendNotification);
    bypassLabel.setJustificationType(juce::Justification::centred);
    bypassLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc9b9bd));
    addAndMakeVisible(bypassLabel);

    driveSlider.setLookAndFeel(&rotaryLookAndFeel);
    outputSlider.setLookAndFeel(&rotaryLookAndFeel);

    driveSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);

    driveSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
    outputSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);

    driveSlider.setRange(0.0, 10.0, 0.01);
    outputSlider.setRange(0.0, 1.0, 0.001);

    driveSlider.setDoubleClickReturnValue(true, 0.0);
    outputSlider.setDoubleClickReturnValue(true, 1.0);

    const auto textColour = juce::Colour(0xfff1e5e8);
    const auto textBoxColour = juce::Colour(0xff160e11);
    const auto outlineColour = juce::Colour(0xff70434b);

    for (auto* slider : { &driveSlider, &outputSlider })
    {
        slider->setColour(juce::Slider::textBoxTextColourId, textColour);
        slider->setColour(juce::Slider::textBoxBackgroundColourId, textBoxColour);
        slider->setColour(juce::Slider::textBoxOutlineColourId, outlineColour);
        slider->setColour(juce::Slider::textBoxHighlightColourId, juce::Colour(0xffa52b3a));
        addAndMakeVisible(*slider);
    }

    bypassButton.setButtonText("");
    bypassButton.setLookAndFeel(&ledButtonLookAndFeel);
    bypassButton.setClickingTogglesState(true);
    addAndMakeVisible(bypassButton);

    previousPageButton.setButtonText("<");
    nextPageButton.setButtonText(">");

    for (auto* button : { &previousPageButton, &nextPageButton })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a2026));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff6d2934));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6d5d9));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
        addAndMakeVisible(*button);
    }

    previousPageButton.onClick = [this]() { changeDisplayPage(-1); };
    nextPageButton.onClick = [this]() { changeDisplayPage(1); };

    scale50Button.setButtonText("50%");
    scale60Button.setButtonText("60%");
    scale70Button.setButtonText("70%");
    scale80Button.setButtonText("80%");
    scale90Button.setButtonText("90%");
    scale100Button.setButtonText("100%");

    for (auto* button : { &scale50Button, &scale60Button, &scale70Button, &scale80Button, &scale90Button, &scale100Button })
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff28171b));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff702b36));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6d7da));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffffff));
        addAndMakeVisible(*button);
    }

    scale50Button.onClick = [this]() { setUiScale(0.5f); };
    scale60Button.onClick = [this]() { setUiScale(0.6f); };
    scale70Button.onClick = [this]() { setUiScale(0.7f); };
    scale80Button.onClick = [this]() { setUiScale(0.8f); };
    scale90Button.onClick = [this]() { setUiScale(0.9f); };
    scale100Button.onClick = [this]() { setUiScale(1.0f); };

    driveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DRIVE", driveSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "OUTPUT", outputSlider);

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "BYPASS", bypassButton);

    // --- INITIALIZE NEW CONTROLS ---
    auto setupNewSlider = [this, &textColour, &textBoxColour, &outlineColour](
        juce::Slider& slider,
        juce::Label& label,
        const juce::String& labelText,
        const juce::String& paramID,
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& attachment,
        bool useExplicitDefault = false,
        float explicitDefault = 0.0f
    ) {
        slider.setLookAndFeel(&rotaryLookAndFeel);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
        slider.setRange(0.0, 10.0, 0.01);

        slider.setColour(juce::Slider::textBoxTextColourId, textColour);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, textBoxColour);
        slider.setColour(juce::Slider::textBoxOutlineColourId, outlineColour);
        slider.setColour(juce::Slider::textBoxHighlightColourId, juce::Colour(0xffa52b3a));

        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffe7cbd0));
        label.setFont(juce::Font(14.0f, juce::Font::bold));

        addAndMakeVisible(slider);
        addAndMakeVisible(label);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.apvts, paramID, slider
        );

        float defaultVal = explicitDefault;
        if (!useExplicitDefault) {
            if (auto* param = audioProcessor.apvts.getParameter(paramID)) {
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param)) {
                    defaultVal = ranged->convertFrom0to1(ranged->getDefaultValue());
                }
            }
        }
        slider.setDoubleClickReturnValue(true, static_cast<double>(defaultVal));
    };

    // MOD DIST
    setupNewSlider(modPitchSlider, modPitchLabel, "PITCH", "mod_pitch", modPitchAttachment, true, 5.0f);
    setupNewSlider(modRateSlider, modRateLabel, "RATE", "mod_rate", modRateAttachment);
    setupNewSlider(modDepthSlider, modDepthLabel, "DEPTH", "mod_depth", modDepthAttachment);
    setupNewSlider(modDriveSlider, modDriveLabel, "DRIVE", "mod_drive", modDriveAttachment);
    setupNewSlider(modToneSlider, modToneLabel, "TONE", "mod_tone", modToneAttachment);
    setupNewSlider(modMixSlider, modMixLabel, "MIX", "mod_mix", modMixAttachment);

    // CLASSIC DIST
    setupNewSlider(clsDriveSlider, clsDriveLabel, "DRIVE", "cls_drive", clsDriveAttachment);
    setupNewSlider(clsToneSlider, clsToneLabel, "TONE", "cls_tone", clsToneAttachment);
    setupNewSlider(clsBiasSlider, clsBiasLabel, "BIAS", "cls_bias", clsBiasAttachment);
    setupNewSlider(clsBodySlider, clsBodyLabel, "BODY", "cls_body", clsBodyAttachment);
    setupNewSlider(clsMixSlider, clsMixLabel, "MIX", "cls_mix", clsMixAttachment);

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

    modPitchSlider.setLookAndFeel(nullptr);
    modRateSlider.setLookAndFeel(nullptr);
    modDepthSlider.setLookAndFeel(nullptr);
    modDriveSlider.setLookAndFeel(nullptr);
    modToneSlider.setLookAndFeel(nullptr);
    modMixSlider.setLookAndFeel(nullptr);

    clsDriveSlider.setLookAndFeel(nullptr);
    clsToneSlider.setLookAndFeel(nullptr);
    clsBiasSlider.setLookAndFeel(nullptr);
    clsBodySlider.setLookAndFeel(nullptr);
    clsMixSlider.setLookAndFeel(nullptr);
}

// ============================================================
// TIMER
// ============================================================

void MODTIONAudioProcessorEditor::timerCallback()
{
    const double currentTimeMs = juce::Time::getMillisecondCounterHiRes();
    const double dt = (lastMeterUpdateMs > 0.0) ? (currentTimeMs - lastMeterUpdateMs) : 0.0;

    float rawLeft  = audioProcessor.getOutputPeakLeft();
    float rawRight = audioProcessor.getOutputPeakRight();

    if (!std::isfinite(rawLeft))  rawLeft  = 0.0f;
    if (!std::isfinite(rawRight)) rawRight = 0.0f;
    rawLeft  = juce::jmax(0.0f, rawLeft);
    rawRight = juce::jmax(0.0f, rawRight);

    float rawMax = juce::jmax(rawLeft, rawRight);

    const auto normalizeLevel = [](float peak) -> float {
        if (peak < 1e-6f) return 0.0f;
        float db = 20.0f * std::log10(peak);
        return juce::jlimit(0.0f, 1.0f, (db + 20.0f) / 23.0f);
    };

    const float targetMono = normalizeLevel(rawMax);

    if (lastMeterUpdateMs == 0.0) {
        displayPeakMono = targetMono;
    } else {
        const float dtClamped = static_cast<float>(juce::jlimit(1.0, 100.0, dt));
        const float tauAttack  = 60.0f;
        const float tauRelease = 300.0f;

        const auto smooth = [](float current, float target, float dtMs, float attackTau, float releaseTau) -> float {
            const float tau = (target > current) ? attackTau : releaseTau;
            const float alpha = 1.0f - std::exp(-dtMs / tau);
            return current + alpha * (target - current);
        };

        displayPeakMono = smooth(displayPeakMono, targetMono, dtClamped, tauAttack, tauRelease);
    }

    lastMeterUpdateMs = currentTimeMs;
    repaint();
}

// ============================================================
// SCALE & NAVIGATION
// ============================================================

void MODTIONAudioProcessorEditor::setUiScale(float newScale)
{
    uiScale = juce::jlimit(0.5f, 1.0f, newScale);
    audioProcessor.setUiScale(uiScale);
    setSize(
        juce::roundToInt(static_cast<float>(designWidth) * uiScale),
        juce::roundToInt(static_cast<float>(designHeight) * uiScale)
    );
}

void MODTIONAudioProcessorEditor::changeDisplayPage(int direction)
{
    constexpr int pageCount = 6;
    int pageIndex = static_cast<int>(currentPage) + direction;

    if (pageIndex < 0) pageIndex = pageCount - 1;
    if (pageIndex >= pageCount) pageIndex = 0;

    currentPage = static_cast<DisplayPage>(pageIndex);
    audioProcessor.setDisplayPage(pageIndex);
    repaint();
}

// ============================================================
// MAIN PAINT
// ============================================================

void MODTIONAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(backgroundColour);
    graphics.addTransform(juce::AffineTransform::scale(uiScale));

    const bool isBypassed = bypassButton.getToggleState();
    const bool pedalEnabled = !isBypassed;

    const juce::Rectangle<float> body(8.0f, 8.0f, 984.0f, 744.0f);

    juce::ColourGradient bodyGradient(
        juce::Colour(0xff69212f), 0.0f, 0.0f,
        darkBurgundy, 0.0f, static_cast<float>(designHeight), false
    );
    bodyGradient.addColour(0.42, burgundyColour);
    graphics.setGradientFill(bodyGradient);
    graphics.fillRoundedRectangle(body, 18.0f);

    juce::ColourGradient frameGradient(
        juce::Colour(0xffd0c8ca), 0.0f, 8.0f,
        juce::Colour(0xff454044), 0.0f, 752.0f, false
    );
    graphics.setGradientFill(frameGradient);
    graphics.drawRoundedRectangle(body, 18.0f, 3.0f);

    graphics.setColour(juce::Colour(0xff170c10));
    graphics.drawRoundedRectangle(body.reduced(7.0f), 14.0f, 2.0f);

    juce::ColourGradient metalGradient(
        juce::Colour(0xffe0dadd), 0.0f, 0.0f,
        juce::Colour(0xff555052), 0.0f, 1.0f, false
    );
    graphics.setGradientFill(metalGradient);
    graphics.fillRoundedRectangle(19.0f, 35.0f, 13.0f, 690.0f, 5.0f);
    graphics.fillRoundedRectangle(968.0f, 35.0f, 13.0f, 690.0f, 5.0f);

    for (int i = 0; i < 4; ++i)
    {
        const float screwY = 55.0f + static_cast<float>(i) * 215.0f;
        for (const float screwX : { 25.5f, 974.5f })
        {
            graphics.setColour(juce::Colour(0xff282326));
            graphics.fillEllipse(screwX - 4.0f, screwY - 4.0f, 8.0f, 8.0f);
            graphics.setColour(juce::Colour(0xffd2cacc));
            graphics.drawLine(screwX - 2.0f, screwY, screwX + 2.0f, screwY, 0.8f);
        }
    }

    graphics.setColour(pedalEnabled ? neonRed : juce::Colour(0xff4b3438));
    graphics.fillRoundedRectangle(80.0f, 111.0f, 840.0f, 2.0f, 1.0f);

    // Speakers
    drawMODTIONSpeaker(graphics, 110.0f, 257.0f, 134.0f);
    drawMODTIONSpeaker(graphics, 890.0f, 257.0f, 134.0f);

    // In Bypass: darken speakers and disable teal glow with a soft overlay.
    if (!pedalEnabled)
    {
        const auto darkenSpeaker = [](juce::Graphics& g, float cx, float cy, float d) {
            // Soft dark veil
            g.setColour(juce::Colour(0xff000000).withAlpha(0.65f));
            g.fillEllipse(cx - d * 0.5f, cy - d * 0.5f, d, d);

            // Kill the teal glow specifically by drawing a dark radial gradient
            juce::ColourGradient killGrad(
                juce::Colour(0xff000000).withAlpha(0.8f),
                cx, cy,
                juce::Colour(0x00000000),
                cx, cy - d * 0.6f,
                true
            );
            g.setGradientFill(killGrad);
            g.fillEllipse(cx - d * 0.5f, cy - d * 0.5f, d, d);
        };

        darkenSpeaker(graphics, 110.0f, 257.0f, 134.0f);
        darkenSpeaker(graphics, 890.0f, 257.0f, 134.0f);
    }

    drawDisplay(graphics, juce::Rectangle<float>(230.0f, 135.0f, 540.0f, 245.0f), pedalEnabled);

    // Extended decorative panel for new controls
    graphics.setColour(juce::Colour(0xff210f15));
    graphics.fillRoundedRectangle(105.0f, 370.0f, 790.0f, 370.0f, 13.0f);

    graphics.setColour(juce::Colour(0xff81505a));
    graphics.drawRoundedRectangle(105.0f, 370.0f, 790.0f, 370.0f, 13.0f, 1.2f);

    if (pedalEnabled)
    {
        graphics.setColour(juce::Colour(0x66ff263d));
        graphics.drawRoundedRectangle(108.0f, 373.0f, 784.0f, 364.0f, 11.0f, 2.0f);

        graphics.setColour(juce::Colour(0xff9d2938));
        graphics.fillRect(135.0f, 370.0f, 730.0f, 2.0f);
    }

    // Footswitch (Global BYPASS) panel frame.
    graphics.setColour(juce::Colour(0xff190d11));
    graphics.fillRoundedRectangle(415.0f, 634.0f, 170.0f, 106.0f, 12.0f);

    graphics.setColour(juce::Colour(0xff70444d));
    graphics.drawRoundedRectangle(415.0f, 634.0f, 170.0f, 106.0f, 12.0f, 1.2f);

    graphics.setColour(juce::Colour(0xffc4aeb3));
    graphics.setFont(juce::Font(10.0f));
    graphics.drawText("HUNTERICE RECORDS  /  MODTION", 40, 728, 180, 16, juce::Justification::centredLeft);
}

// ============================================================
// DISPLAY FUNCTIONS
// ============================================================

void MODTIONAudioProcessorEditor::drawDisplay(juce::Graphics& g, const juce::Rectangle<float>& area, bool pedalEnabled)
{
    juce::ColourGradient frameGradient(
        juce::Colour(0xffe1dadd), area.getX(), area.getY(),
        juce::Colour(0xff4a4448), area.getRight(), area.getBottom(), false
    );
    g.setGradientFill(frameGradient);
    g.fillRoundedRectangle(area, 12.0f);

    const auto innerFrame = area.reduced(7.0f);
    g.setColour(juce::Colour(0xff161014));
    g.fillRoundedRectangle(innerFrame, 8.0f);

    const auto screenArea = innerFrame.reduced(8.0f, 9.0f);
    juce::ColourGradient glassGradient(
        juce::Colour(0xff101b20), screenArea.getX(), screenArea.getY(),
        juce::Colour(0xff030608), screenArea.getRight(), screenArea.getBottom(), false
    );
    g.setGradientFill(glassGradient);
    g.fillRoundedRectangle(screenArea, 5.0f);

    if (!pedalEnabled)
    {
        g.setColour(juce::Colour(0xff050608));
        g.fillRoundedRectangle(screenArea, 5.0f);
        g.setColour(juce::Colour(0xff62565a));
        g.setFont(juce::Font(12.0f));
        g.drawText("MODTION  /  POWER OFF", screenArea, juce::Justification::centred);
        return;
    }

    drawScreenGlow(g, screenArea, juce::Colour(0xff9a3547));
    drawDisplayContent(g, screenArea);
}

void MODTIONAudioProcessorEditor::drawDisplayContent(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    const juce::String pageNames[] = {
        "SPECTRUM ANALYSER", "WAVEFORM MONITOR", "OSCILLOSCOPE",
        "MODULATION", "SIGNAL ROUTING", "ANALOG VU METER"
    };

    const int pageIndex = juce::jlimit(0, 5, static_cast<int>(currentPage));
    g.setColour(juce::Colour(0xffe3dce0));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText(pageNames[pageIndex], area.getX() + 16.0f, area.getY() + 7.0f, area.getWidth() - 32.0f, 21.0f, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff78878c));
    g.setFont(juce::Font(8.0f));

    if (currentPage == DisplayPage::VU) {
        g.drawText("LIVE AUDIO / PEAK LEVEL", area.getX() + 16.0f, area.getBottom() - 17.0f, area.getWidth() - 32.0f, 11.0f, juce::Justification::centredRight);
    } else {
        g.drawText("VISUAL PREVIEW  /  NOT CONNECTED TO LIVE AUDIO", area.getX() + 16.0f, area.getBottom() - 17.0f, area.getWidth() - 32.0f, 11.0f, juce::Justification::centredRight);
    }

    auto contentArea = area.reduced(18.0f, 35.0f);
    contentArea.removeFromBottom(17.0f);

    switch (currentPage)
    {
        case DisplayPage::Spectrum: drawSpectrum(g, contentArea); break;
        case DisplayPage::Waveform: drawWaveform(g, contentArea); break;
        case DisplayPage::Oscilloscope: drawOscilloscope(g, contentArea); break;
        case DisplayPage::Modulation: drawModulation(g, contentArea); break;
        case DisplayPage::Routing: drawRouting(g, contentArea); break;
        case DisplayPage::VU: drawVU(g, contentArea); break;
    }
}

void MODTIONAudioProcessorEditor::drawSpectrum(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    drawMODTIONGrid(g, area);
    const float barWidth = area.getWidth() / 36.0f;
    for (int i = 0; i < 32; ++i)
    {
        const float position = static_cast<float>(i) / 31.0f;
        const float envelope = 0.15f + 0.72f * std::exp(-position * 3.0f);
        const float variation = 0.16f * std::abs(std::sin(static_cast<float>(i) * 1.71f));
        const float barHeight = area.getHeight() * juce::jlimit(0.08f, 0.95f, envelope + variation);
        const float barX = area.getX() + static_cast<float>(i) * barWidth;
        const float barY = area.getBottom() - barHeight;

        const juce::Colour barColour = position < 0.33f ? juce::Colour(0xff47c6b0) : (position < 0.68f ? juce::Colour(0xffd5bd62) : juce::Colour(0xffd75a70));
        g.setColour(barColour.withAlpha(0.18f));
        g.fillRoundedRectangle(barX - 1.0f, barY - 2.0f, barWidth, barHeight + 3.0f, 2.0f);
        g.setColour(barColour);
        g.fillRoundedRectangle(barX + 1.0f, barY, barWidth - 2.0f, barHeight, 1.5f);
    }
    g.setColour(juce::Colour(0xffaab7bf));
    g.setFont(juce::Font(8.0f));
    g.drawText("20 Hz", area.getX(), area.getBottom() + 1.0f, 45.0f, 12.0f, juce::Justification::centredLeft);
    g.drawText("1 kHz", area.getCentreX() - 25.0f, area.getBottom() + 1.0f, 50.0f, 12.0f, juce::Justification::centred);
    g.drawText("20 kHz", area.getRight() - 45.0f, area.getBottom() + 1.0f, 45.0f, 12.0f, juce::Justification::centredRight);
}

void MODTIONAudioProcessorEditor::drawWaveform(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    drawMODTIONGrid(g, area);
    juce::Path waveform, shadow;
    constexpr int pointCount = 180;
    for (int i = 0; i < pointCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(pointCount - 1);
        const float x = area.getX() + t * area.getWidth();
        const float envelope = 0.65f + 0.2f * std::sin(t * 9.0f);
        const float wave = std::sin(t * 35.0f) * envelope;
        const float y = area.getCentreY() - wave * area.getHeight() * 0.38f;
        if (i == 0) { waveform.startNewSubPath(x, y); shadow.startNewSubPath(x, y + 2.0f); }
        else { waveform.lineTo(x, y); shadow.lineTo(x, y + 2.0f); }
    }
    g.setColour(juce::Colour(0x6645c9b7));
    g.strokePath(shadow, juce::PathStrokeType(5.0f));
    g.setColour(juce::Colour(0xff45c9b7));
    g.strokePath(waveform, juce::PathStrokeType(1.8f));
    g.setColour(juce::Colour(0xffa9e5d9));
    g.fillEllipse(area.getCentreX() - 2.5f, area.getCentreY() - 2.5f, 5.0f, 5.0f);
}

void MODTIONAudioProcessorEditor::drawOscilloscope(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    drawMODTIONGrid(g, area, juce::Colour(0xff263b35));
    const float centreY = area.getCentreY();
    g.setColour(juce::Colour(0xff304c42));
    g.drawHorizontalLine(juce::roundToInt(centreY), area.getX(), area.getRight());

    juce::Path wave, secondWave;
    constexpr int pointCount = 220;
    for (int i = 0; i < pointCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(pointCount - 1);
        const float x = area.getX() + t * area.getWidth();
        const float signal = std::sin(t * 18.0f * juce::MathConstants<float>::pi) * std::exp(-t * 0.3f);
        const float y = centreY - signal * area.getHeight() * 0.38f;
        const float secondY = centreY + signal * area.getHeight() * 0.25f;
        if (i == 0) { wave.startNewSubPath(x, y); secondWave.startNewSubPath(x, secondY); }
        else { wave.lineTo(x, y); secondWave.lineTo(x, secondY); }
    }
    g.setColour(juce::Colour(0x55e6bd63));
    g.strokePath(wave, juce::PathStrokeType(5.0f));
    g.setColour(juce::Colour(0xffe6bd63));
    g.strokePath(wave, juce::PathStrokeType(1.8f));
    g.setColour(juce::Colour(0xff5eb9a6));
    g.strokePath(secondWave, juce::PathStrokeType(1.2f));
}

void MODTIONAudioProcessorEditor::drawModulation(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    drawMODTIONGrid(g, area);
    juce::Path modulation, secondary;
    constexpr int pointCount = 180;
    for (int i = 0; i < pointCount; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(pointCount - 1);
        const float x = area.getX() + t * area.getWidth();
        const float signal = std::sin(t * 6.0f * juce::MathConstants<float>::pi) * std::sin(t * 1.5f * juce::MathConstants<float>::pi);
        const float secondSignal = std::sin(t * 12.0f * juce::MathConstants<float>::pi) * 0.35f;
        const float y = area.getCentreY() - signal * area.getHeight() * 0.4f;
        const float secondY = area.getCentreY() - secondSignal * area.getHeight() * 0.4f;
        if (i == 0) { modulation.startNewSubPath(x, y); secondary.startNewSubPath(x, secondY); }
        else { modulation.lineTo(x, y); secondary.lineTo(x, secondY); }
    }
    g.setColour(juce::Colour(0x55c77ce0));
    g.strokePath(modulation, juce::PathStrokeType(5.0f));
    g.setColour(juce::Colour(0xffc77ce0));
    g.strokePath(modulation, juce::PathStrokeType(1.8f));
    g.setColour(juce::Colour(0xff65c4bd));
    g.strokePath(secondary, juce::PathStrokeType(1.0f));
}

void MODTIONAudioProcessorEditor::drawRouting(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    const juce::String names[] = { "INPUT", "DRIVE", "OUTPUT" };
    const float boxWidth = 82.0f, boxHeight = 35.0f, gap = 35.0f;
    const float totalWidth = boxWidth * 3.0f + gap * 2.0f;
    const float startX = area.getCentreX() - totalWidth * 0.5f;
    const float y = area.getCentreY() - boxHeight * 0.5f;

    for (int i = 0; i < 3; ++i)
    {
        const float x = startX + static_cast<float>(i) * (boxWidth + gap);
        const juce::Rectangle<float> box(x, y, boxWidth, boxHeight);
        g.setColour(juce::Colour(0xff3d2029));
        g.fillRoundedRectangle(box, 5.0f);
        g.setColour(juce::Colour(0xffc45b6c));
        g.drawRoundedRectangle(box, 5.0f, 1.2f);
        g.setColour(juce::Colour(0xfff0e2e5));
        g.setFont(juce::Font(9.0f, juce::Font::bold));
        g.drawText(names[i], box, juce::Justification::centred);

        if (i < 2)
        {
            const float lineStart = box.getRight() + 3.0f;
            const float lineEnd = box.getRight() + gap - 3.0f;
            g.setColour(juce::Colour(0xffd45d70));
            g.drawLine(lineStart, box.getCentreY(), lineEnd, box.getCentreY(), 2.0f);

            juce::Path arrow;
            arrow.startNewSubPath(lineEnd - 6.0f, box.getCentreY() - 4.0f);
            arrow.lineTo(lineEnd - 2.0f, box.getCentreY());
            arrow.lineTo(lineEnd - 6.0f, box.getCentreY() + 4.0f);
            g.strokePath(arrow, juce::PathStrokeType(1.5f));
        }
    }
}

void MODTIONAudioProcessorEditor::drawVU(juce::Graphics& g, const juce::Rectangle<float>& area)
{
    const float meterWidth = area.getWidth() * 0.85f;
    const float meterHeight = area.getHeight() - 2.0f;
    const float meterX = area.getX() + (area.getWidth() - meterWidth) * 0.5f;
    const float meterY = area.getY() + 1.0f;
    drawAnalogMeter(g, juce::Rectangle<float>(meterX, meterY, meterWidth, meterHeight), "", displayPeakMono);
}

// ============================================================
// RESIZED
// ============================================================

void MODTIONAudioProcessorEditor::resized()
{
    const float scale = uiScale;
    const auto scaled = [scale](float value) { return juce::roundToInt(value * scale); };

    titleLabel.setFont(juce::Font(scaled(36.0f), juce::Font::bold));
    manufacturerLabel.setFont(juce::Font(scaled(12.0f)));
    driveLabel.setFont(juce::Font(scaled(18.0f), juce::Font::bold));
    outputLabel.setFont(juce::Font(scaled(18.0f), juce::Font::bold));
    bypassLabel.setFont(juce::Font(scaled(11.0f), juce::Font::bold));

    auto setFontScaled = [&scaled](juce::Label& label) {
        label.setFont(juce::Font(scaled(14.0f), juce::Font::bold));
    };
    setFontScaled(modPitchLabel); setFontScaled(modRateLabel); setFontScaled(modDepthLabel);
    setFontScaled(modDriveLabel); setFontScaled(modToneLabel); setFontScaled(modMixLabel);
    setFontScaled(clsDriveLabel); setFontScaled(clsToneLabel); setFontScaled(clsBiasLabel);
    setFontScaled(clsBodyLabel); setFontScaled(clsMixLabel);

    titleLabel.setBounds(scaled(80.0f), scaled(25.0f), scaled(840.0f), scaled(48.0f));
    manufacturerLabel.setBounds(scaled(80.0f), scaled(73.0f), scaled(840.0f), scaled(24.0f));
    previousPageButton.setBounds(scaled(185.0f), scaled(230.0f), scaled(38.0f), scaled(48.0f));
    nextPageButton.setBounds(scaled(777.0f), scaled(230.0f), scaled(38.0f), scaled(48.0f));

    scale50Button.setBounds(scaled(650.0f), scaled(32.0f), scaled(42.0f), scaled(25.0f));
    scale60Button.setBounds(scaled(696.0f), scaled(32.0f), scaled(42.0f), scaled(25.0f));
    scale70Button.setBounds(scaled(742.0f), scaled(32.0f), scaled(42.0f), scaled(25.0f));
    scale80Button.setBounds(scaled(788.0f), scaled(32.0f), scaled(42.0f), scaled(25.0f));
    scale90Button.setBounds(scaled(834.0f), scaled(32.0f), scaled(42.0f), scaled(25.0f));
    scale100Button.setBounds(scaled(880.0f), scaled(32.0f), scaled(48.0f), scaled(25.0f));

    auto setScaledBounds = [&scaled](juce::Component& c, float x, float y, float w, float h) {
        c.setBounds(scaled(x), scaled(y), scaled(w), scaled(h));
    };

    auto setScaledTextBox = [&scaled](juce::Slider& s, float w, float h) {
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, scaled(w), scaled(h));
    };

    // ROW 1: MOD DIST (Y=380 to 500)
    setScaledBounds(modPitchLabel, 120, 380, 110, 20);
    setScaledBounds(modPitchSlider, 120, 400, 110, 100);
    setScaledTextBox(modPitchSlider, 70, 20);

    setScaledBounds(modRateLabel, 250, 380, 110, 20);
    setScaledBounds(modRateSlider, 250, 400, 110, 100);
    setScaledTextBox(modRateSlider, 70, 20);

    setScaledBounds(modDepthLabel, 380, 380, 110, 20);
    setScaledBounds(modDepthSlider, 380, 400, 110, 100);
    setScaledTextBox(modDepthSlider, 70, 20);

    setScaledBounds(modDriveLabel, 510, 380, 110, 20);
    setScaledBounds(modDriveSlider, 510, 400, 110, 100);
    setScaledTextBox(modDriveSlider, 70, 20);

    setScaledBounds(modToneLabel, 640, 380, 110, 20);
    setScaledBounds(modToneSlider, 640, 400, 110, 100);
    setScaledTextBox(modToneSlider, 70, 20);

    setScaledBounds(modMixLabel, 770, 380, 110, 20);
    setScaledBounds(modMixSlider, 770, 400, 110, 100);
    setScaledTextBox(modMixSlider, 70, 20);

    // ROW 2: CLASSIC DIST (Y=510 to 630)
    setScaledBounds(clsDriveLabel, 120, 510, 110, 20);
    setScaledBounds(clsDriveSlider, 120, 530, 110, 100);
    setScaledTextBox(clsDriveSlider, 70, 20);

    setScaledBounds(clsToneLabel, 250, 510, 110, 20);
    setScaledBounds(clsToneSlider, 250, 530, 110, 100);
    setScaledTextBox(clsToneSlider, 70, 20);

    setScaledBounds(clsBiasLabel, 380, 510, 110, 20);
    setScaledBounds(clsBiasSlider, 380, 530, 110, 100);
    setScaledTextBox(clsBiasSlider, 70, 20);

    setScaledBounds(clsBodyLabel, 510, 510, 110, 20);
    setScaledBounds(clsBodySlider, 510, 530, 110, 100);
    setScaledTextBox(clsBodySlider, 70, 20);

    setScaledBounds(clsMixLabel, 640, 510, 110, 20);
    setScaledBounds(clsMixSlider, 640, 530, 110, 100);
    setScaledTextBox(clsMixSlider, 70, 20);

    // ROW 3: LEGACY CONTROLS & GLOBAL BYPASS
    setScaledBounds(driveLabel, 230, 630, 130, 20);
    setScaledBounds(driveSlider, 230, 650, 130, 90);
    setScaledTextBox(driveSlider, 80, 20);

    setScaledBounds(outputLabel, 640, 630, 130, 20);
    setScaledBounds(outputSlider, 640, 650, 130, 90);
    setScaledTextBox(outputSlider, 80, 20);

    // Global Bypass Button
    setScaledBounds(bypassButton, 435, 640, 130, 76);
    setScaledBounds(bypassLabel, 415, 718, 170, 18);
}