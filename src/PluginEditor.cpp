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
            
            // Dark inner shadow to simulate depth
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

            // The hole background (very dark)
            g.setColour(juce::Colour(0xff050203));
            g.fillEllipse(
                centreX - radius + 2.0f,
                centreY - radius + 2.0f,
                (radius - 2.0f) * 2.0f,
                (radius - 2.0f) * 2.0f
            );
        }

        // 2. Multi-layered Metallic Bezel
        // Layer A: Outer Ring (Base)
        {
            const float rOuter = radius;
            
            juce::ColourGradient bezelGrad(
                juce::Colour(0xffdcdcdc), // Highlight
                centreX - rOuter,
                centreY - rOuter,
                juce::Colour(0xff4a4a4a), // Shadow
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

        // Layer B: Inner Chamfered Ring (Reflective)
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

            // Sharp highlight on the inner edge of the chamfer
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

            // A. The Cone Surface (Concave/Volumetric) - Drawn FIRST as base
            {
                // Stronger gradient for better volume perception
                juce::ColourGradient coneGrad(
                    juce::Colour(0xff050505), // Very dark center
                    centreX,
                    centreY,
                    juce::Colour(0xff252525), // Lighter rim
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

                // Subtle concentric ridges for texture (delicate)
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

            // B. Teal Backlight Glow - Drawn ON TOP of cone, but UNDER mesh/cap
            // This ensures it is visible but still looks like it's coming from within/behind the structure
            {
                const float glowRadius = coneRadius * 0.85f;
                
                juce::ColourGradient glowGrad(
                    juce::Colour(0xff00ffff).withAlpha(0.15f), // Core teal (low alpha for subtlety)
                    centreX,
                    centreY,
                    juce::Colour(0xff008080).withAlpha(0.0f), // Fade out
                    centreX + glowRadius,
                    centreY + glowRadius,
                    true // Radial
                );

                g.setGradientFill(glowGrad);
                g.fillEllipse(
                    centreX - glowRadius,
                    centreY - glowRadius,
                    glowRadius * 2.0f,
                    glowRadius * 2.0f
                );
            }

            // C. Realistic Metal Mesh Grille - Drawn ON TOP of glow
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

                // Less contrast, subtle metallic feel
                g.setColour(juce::Colour(0xffaaaaaa).withAlpha(0.15f));

                const float spacing = 3.0f;
                const float limit = coneRadius + 1.0f;

                // Vertical lines
                for (float x = centreX - limit; x <= centreX + limit; x += spacing)
                {
                    g.drawLine(x, centreY - limit, x, centreY + limit, 0.5f);
                }

                // Horizontal lines
                for (float y = centreY - limit; y <= centreY + limit; y += spacing)
                {
                    g.drawLine(centreX - limit, y, centreX + limit, y, 0.5f);
                }
            }

            // D. Central Dust Cap (Convex Dome) - Drawn LAST (topmost layer)
            {
                const float capRadius = coneRadius * 0.35f;

                // Shadow under the cap
                g.setColour(juce::Colours::black.withAlpha(0.6f));
                g.fillEllipse(
                    centreX - capRadius + 1.5f,
                    centreY - capRadius + 1.5f,
                    capRadius * 2.0f,
                    capRadius * 2.0f
                );

                // The Cap itself
                juce::ColourGradient capGrad(
                    juce::Colour(0xff333333), // Top highlight
                    centreX - capRadius,
                    centreY - capRadius,
                    juce::Colour(0xff020202), // Bottom shadow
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

                // Specular reflection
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

    // --------------------------------------------------------
    // END SPEAKER HELPER
    // --------------------------------------------------------

    void drawMODTIONGrid(
        juce::Graphics& g,
        const juce::Rectangle<float>& area,
        juce::Colour gridColour = juce::Colour(0xff26343a)
    )
    {
        g.setColour(gridColour.withAlpha(0.75f));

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

        // Outer metal housing.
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

        // Dark inset.
        const auto inset = panel.reduced(5.0f);

        g.setColour(juce::Colour(0xff21190e));
        g.fillRoundedRectangle(inset, 4.0f);

        // Vintage amber display glass.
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

        faceGradient.addColour(
            0.42,
            juce::Colour(0xffe9b957)
        );

        faceGradient.addColour(
            0.78,
            juce::Colour(0xffbd812f)
        );

        g.setGradientFill(faceGradient);
        g.fillRoundedRectangle(face, 3.0f);

        // Subtle glass reflection.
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

        g.fillRoundedRectangle(
            reflectionRect,
            3.0f
        );

        // --- ГЕОМЕТРИЯ ПРИБОРА (ИСПРАВЛЕНА ДЛЯ ВЫСОТЫ ~124px) ---

        // 1. Центр оси стрелки.
        // Коэффициент 0.70 обеспечивает гарантированный зазор >= 5 px
        // между нижней точкой головки оси и верхней границей надписи.
        const float centreX = panel.getCentreX();
        const float centreY = panel.getY() + panel.getHeight() * 0.70f;

        // 2. Расчёт безопасного радиуса.
        // Ограничение по ширине: половина ширины стекла минус отступ.
        const float maxRadiusByWidth = (face.getWidth() * 0.5f) - 6.0f;

        // Ограничение по высоте: расстояние от центра оси до верхнего края стекла.
        const float maxRadiusByHeight = centreY - face.getY() - 6.0f;

        const float radius = juce::jmin(maxRadiusByWidth, maxRadiusByHeight);

        const float startAngle = juce::MathConstants<float>::pi * 1.12f;
        const float endAngle   = juce::MathConstants<float>::pi * 1.88f;

        // Scale arc.
        juce::Path scaleArc;

        scaleArc.addCentredArc(
            centreX,
            centreY,
            radius,
            radius,
            0.0f,
            startAngle,
            endAngle,
            true
        );

        g.setColour(juce::Colour(0xff4a2b10));
        g.strokePath(
            scaleArc,
            juce::PathStrokeType(2.0f)
        );

        // Scale marks.
        constexpr int tickCount = 21;

        for (int i = 0; i < tickCount; ++i)
        {
            const float proportion =
                static_cast<float>(i) / static_cast<float>(tickCount - 1);

            const float angle =
                startAngle + proportion * (endAngle - startAngle);

            const bool major = (i % 5 == 0);

            const float innerRadius =
                radius - (major ? 14.0f : 8.0f);

            const float outerRadius = radius - 2.0f;

            const float x1 =
                centreX + std::cos(angle) * innerRadius;

            const float y1 =
                centreY + std::sin(angle) * innerRadius;

            const float x2 =
                centreX + std::cos(angle) * outerRadius;

            const float y2 =
                centreY + std::sin(angle) * outerRadius;

            g.setColour(juce::Colour(0xff39200b));

            g.drawLine(
                x1, y1, x2, y2,
                major ? 2.0f : 1.0f
            );
        }

        // Scale labels.
        g.setColour(juce::Colour(0xff42270e));
        g.setFont(juce::Font(9.0f, juce::Font::bold));

        const juce::String scaleLabels[] = {
            "-20", "-10", "-7", "-5", "-3", "0", "+3"
        };

        for (int i = 0; i < 7; ++i)
        {
            const float proportion =
                static_cast<float>(i) / 6.0f;

            const float angle =
                startAngle + proportion * (endAngle - startAngle);

            const float labelRadius = radius - 26.0f;

            const float labelX =
                centreX + std::cos(angle) * labelRadius;

            const float labelY =
                centreY + std::sin(angle) * labelRadius;

            g.drawText(
                scaleLabels[i],
                juce::Rectangle<float>(
                    labelX - 14.0f,
                    labelY - 6.0f,
                    28.0f,
                    12.0f
                ),
                juce::Justification::centred
            );
        }

        // Needle.
        const float safeLevel = juce::jlimit(0.0f, 1.0f, level);

        const float needleAngle =
            startAngle + safeLevel * (endAngle - startAngle);

        const float needleLength = radius - 18.0f;

        const float needleX =
            centreX + std::cos(needleAngle) * needleLength;

        const float needleY =
            centreY + std::sin(needleAngle) * needleLength;

        // Тень стрелки.
        g.setColour(juce::Colour(0x663b1c08));
        g.drawLine(
            centreX + 1.0f,
            centreY + 1.0f,
            needleX + 1.0f,
            needleY + 1.0f,
            3.0f
        );

        // Стрелка.
        g.setColour(juce::Colour(0xff54230b));
        g.drawLine(
            centreX,
            centreY,
            needleX,
            needleY,
            2.0f
        );

        // Needle pivot (ось).
        // Размер головки 12x12, центр в (centreX, centreY).
        // Нижняя точка головки: centreY + 6.
        g.setColour(juce::Colour(0xff4b2c14));
        g.fillEllipse(
            centreX - 6.0f,
            centreY - 6.0f,
            12.0f,
            12.0f
        );

        g.setColour(juce::Colour(0xffd6b36d));
        g.fillEllipse(
            centreX - 2.5f,
            centreY - 2.5f,
            5.0f,
            5.0f
        );

        // Верхняя надпись (канал).
        g.setColour(juce::Colour(0xff4a2a10));
        g.setFont(juce::Font(10.0f, juce::Font::bold));

        g.drawText(
            channel,
            panel.getX() + 5.0f,
            panel.getY() + 6.0f,
            panel.getWidth() - 10.0f,
            14.0f,
            juce::Justification::centred
        );

        // Нижняя надпись "MODTION / VU".
        // Размещена внутри янтарного стекла (face), с отступом 16px от нижнего края.
        // Верхняя граница прямоугольника текста: face.getBottom() - 16.
        g.setFont(juce::Font(7.5f, juce::Font::plain));

        g.drawText(
            "MODTION  /  VU",
            face.getX() + 5.0f,
            face.getBottom() - 16.0f,
            face.getWidth() - 10.0f,
            12.0f,
            juce::Justification::centred
        );

        // Small glass highlight.
        g.setColour(juce::Colour(0x55ffffff));

        g.drawLine(
            face.getX() + 8.0f,
            face.getY() + 4.0f,
            face.getRight() - 8.0f,
            face.getY() + 4.0f,
            1.0f
        );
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

    // 1. Geometry Calculation
    const float size = static_cast<float>(juce::jmin(width, height));
    const float centreX = static_cast<float>(x) + width * 0.5f;
    const float centreY = static_cast<float>(y) + height * 0.5f;

    // Radii definitions
    const float knobRadius = size * 0.38f;      // Main black body
    const float rimRadius  = size * 0.46f;      // Static chrome ring
    const float capRadius  = knobRadius * 0.35f;// Center cap (rotates with body)

    // 2. Safe handling of slider position
    // Guard against NaN / Inf, then clamp to [0, 1]
    float safeProportion = sliderPosProportional;
    if (!std::isfinite(safeProportion))
        safeProportion = 0.0f;

    const float clampedProportion = juce::jlimit(0.0f, 1.0f, safeProportion);

    // 3. Calculate Rotation Angle
    // Direct mapping of slider proportion to JUCE rotary angle range.
    // No additional angular compensation is applied.
    const float totalAngleRange = rotaryEndAngle - rotaryStartAngle;
    const float currentAngleRad =
        rotaryStartAngle + (clampedProportion * totalAngleRange);

    // 4. Draw Static Drop Shadow
    {
        const float shadowOffset = knobRadius * 0.15f;
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillEllipse(
            centreX - knobRadius + shadowOffset * 0.5f,
            centreY - knobRadius + shadowOffset,
            knobRadius * 2.0f,
            knobRadius * 2.0f
        );
    }

    // 5. Draw Static Chrome Rim (Housing)
    {
        juce::Path rimPath;
        // Add the outer ellipse to the path
        rimPath.addEllipse(
            centreX - rimRadius,
            centreY - rimRadius,
            rimRadius * 2.0f,
            rimRadius * 2.0f
        );

        // NOTE: In older JUCE versions, we subtracted the inner hole here.
        // In JUCE 8, subtractPath is removed.
        // Since the black knob body is drawn ON TOP of this rim in the next step,
        // we don't need to cut a hole in the path. We just fill the full outer circle.
        // The center will be covered by the knob body.

        juce::ColourGradient rimGrad(
            juce::Colour(0xffd0d0d0),
            centreX - rimRadius,
            centreY - rimRadius,
            juce::Colour(0xff505050),
            centreX + rimRadius,
            centreY + rimRadius,
            false
        );
        rimGrad.addColour(0.5, juce::Colour(0xff909090));

        g.setGradientFill(rimGrad);
        g.fillPath(rimPath);

        g.setColour(juce::Colour(0xff303030));
        g.strokePath(rimPath, juce::PathStrokeType(1.0f));
    }

    // 6. Draw Rotating Knob Body
    {
        // Use RAII ScopedSaveState to ensure graphics state is restored automatically
        juce::Graphics::ScopedSaveState scopedState(g);

        // Apply rotation transform around the center
        g.addTransform(juce::AffineTransform::rotation(currentAngleRad, centreX, centreY));

        // A. Main Black Body (Matte) — base color only, lighting is applied later in screen space
        {
            g.setColour(juce::Colour(0xff111111));
            g.fillEllipse(
                centreX - knobRadius,
                centreY - knobRadius,
                knobRadius * 2.0f,
                knobRadius * 2.0f
            );
        }

        // B. Knurling / Texture (Rotates with body)
        {
            const int numKnurls = 48;
            g.setColour(juce::Colour(0xff333333)); // Subtle grey grooves

            for (int i = 0; i < numKnurls; ++i)
            {
                float angle = juce::MathConstants<float>::twoPi * static_cast<float>(i) / static_cast<float>(numKnurls);

                float rInner = knobRadius * 0.85f;
                float rOuter = knobRadius * 0.98f;

                float x1 = centreX + std::cos(angle) * rInner;
                float y1 = centreY + std::sin(angle) * rInner;
                float x2 = centreX + std::cos(angle) * rOuter;
                float y2 = centreY + std::sin(angle) * rOuter;

                g.drawLine(x1, y1, x2, y2, 1.5f);
            }
        }

        // C. Silver Indicator Inlay (Rotates with body)
        {
            const float indWidth = 5.0f;
            const float indHeight = knobRadius * 0.45f;

            // Positioned at the "top" of the knob (local -Y)
            juce::ColourGradient indGrad(
                juce::Colour(0xffeeeeee),
                centreX - indWidth/2,
                centreY - knobRadius,
                juce::Colour(0xff888888),
                centreX + indWidth/2,
                centreY - knobRadius + indHeight,
                false
            );

            g.setGradientFill(indGrad);
            g.fillRoundedRectangle(
                centreX - indWidth/2,
                centreY - knobRadius + 2.0f, // Inset from edge
                indWidth,
                indHeight,
                1.0f
            );
        }

        // D. Center Cap (Rotates with body)
        {
            juce::ColourGradient capGrad(
                juce::Colour(0xff444444),
                centreX - capRadius,
                centreY - capRadius,
                juce::Colour(0xff111111),
                centreX + capRadius,
                centreY + capRadius,
                false
            );

            g.setGradientFill(capGrad);
            g.fillEllipse(
                centreX - capRadius,
                centreY - capRadius,
                capRadius * 2.0f,
                capRadius * 2.0f
            );

            // Screw slot (Rotates with body)
            g.setColour(juce::Colour(0xff050505));
            g.drawLine(
                centreX - capRadius * 0.6f,
                centreY,
                centreX + capRadius * 0.6f,
                centreY,
                1.5f
            );

            // Cap highlight
            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.drawEllipse(
                centreX - capRadius,
                centreY - capRadius,
                capRadius * 2.0f,
                capRadius * 2.0f,
                1.0f
            );
        }
    } // ScopedSaveState restores here — rotation is undone

    // 7. Draw Static Global Lighting (Screen-space, does NOT rotate with the knob)
    // This overlay simulates a fixed light source falling on the matte black body,
    // preserving the perception of a solid rotating object under stationary illumination.
    {
        juce::ColourGradient volumeGrad(
            juce::Colour(0xffffffff).withAlpha(0.05f),
            centreX,
            centreY - knobRadius,
            juce::Colour(0xff000000).withAlpha(0.25f),
            centreX,
            centreY + knobRadius,
            false
        );
        g.setGradientFill(volumeGrad);
        g.fillEllipse(
            centreX - knobRadius,
            centreY - knobRadius,
            knobRadius * 2.0f,
            knobRadius * 2.0f
        );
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

    g.setColour(juce::Colour(0xff050405));
    g.fillEllipse(buttonBounds.translated(0.0f, 6.0f));

    juce::ColourGradient housingGradient(
        juce::Colour(0xfff1eeee),
        buttonBounds.getX(),
        buttonBounds.getY(),
        juce::Colour(0xff555052),
        buttonBounds.getRight(),
        buttonBounds.getBottom(),
        false
    );

    housingGradient.addColour(0.45, juce::Colour(0xffaaa4a6));

    g.setGradientFill(housingGradient);
    g.fillEllipse(buttonBounds);

    g.setColour(juce::Colour(0xff292528));
    g.drawEllipse(buttonBounds, 2.0f);

    const auto innerBounds = buttonBounds.reduced(7.0f);

    g.setColour(juce::Colour(0xff292528));
    g.fillEllipse(innerBounds);

    const float surfaceInset =
        shouldDrawButtonAsDown ? 12.0f : 9.0f;

    const auto surfaceBounds = innerBounds.reduced(surfaceInset);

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

    g.setColour(
        shouldDrawButtonAsHighlighted
            ? juce::Colour(0xfffafafa)
            : juce::Colour(0x668f898c)
    );

    g.drawEllipse(surfaceBounds.reduced(1.5f), 1.5f);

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
    const float restoredScale = audioProcessor.getUiScale();

    uiScale = std::isfinite(restoredScale)
        ? juce::jlimit(0.5f, 1.0f, restoredScale)
        : 1.0f;

    const int restoredPage = audioProcessor.getDisplayPage();

    currentPage = static_cast<DisplayPage>(
        juce::jlimit(0, 5, restoredPage)
    );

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

    manufacturerLabel.setText(
        "HUNTERICE RECORDS",
        juce::dontSendNotification
    );

    manufacturerLabel.setJustificationType(juce::Justification::centred);
    manufacturerLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc2aeb2)
    );

    manufacturerLabel.setFont(juce::Font(12.0f));
    addAndMakeVisible(manufacturerLabel);

    driveLabel.setText("DRIVE", juce::dontSendNotification);
    driveLabel.setJustificationType(juce::Justification::centred);
    driveLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0)
    );
    addAndMakeVisible(driveLabel);

    outputLabel.setText("OUTPUT", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    outputLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffe7cbd0)
    );
    addAndMakeVisible(outputLabel);

    bypassLabel.setText(
        "MECHANICAL BYPASS",
        juce::dontSendNotification
    );

    bypassLabel.setJustificationType(juce::Justification::centred);
    bypassLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc9b9bd)
    );
    addAndMakeVisible(bypassLabel);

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

    driveSlider.setRange(0.0, 10.0, 0.01);
    outputSlider.setRange(0.0, 1.0, 0.001);

    driveSlider.setDoubleClickReturnValue(true, 0.0);
    outputSlider.setDoubleClickReturnValue(true, 1.0);

    const auto textColour = juce::Colour(0xfff1e5e8);
    const auto textBoxColour = juce::Colour(0xff160e11);
    const auto outlineColour = juce::Colour(0xff70434b);

    for (auto* slider : { &driveSlider, &outputSlider })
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

    bypassButton.setButtonText("");
    bypassButton.setLookAndFeel(&footswitchLookAndFeel);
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

    previousPageButton.setButtonText("<");
    nextPageButton.setButtonText(">");

    for (auto* button : { &previousPageButton, &nextPageButton })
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

    scale50Button.onClick = [this]() { setUiScale(0.5f); };
    scale60Button.onClick = [this]() { setUiScale(0.6f); };
    scale70Button.onClick = [this]() { setUiScale(0.7f); };
    scale80Button.onClick = [this]() { setUiScale(0.8f); };
    scale90Button.onClick = [this]() { setUiScale(0.9f); };
    scale100Button.onClick = [this]() { setUiScale(1.0f); };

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
    const double currentTimeMs = juce::Time::getMillisecondCounterHiRes();
    const double dt = (lastMeterUpdateMs > 0.0)
        ? (currentTimeMs - lastMeterUpdateMs)
        : 0.0;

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

    if (lastMeterUpdateMs == 0.0)
    {
        displayPeakMono = targetMono;
    }
    else
    {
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
// SCALE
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

// ============================================================
// DISPLAY PAGE NAVIGATION
// ============================================================

void MODTIONAudioProcessorEditor::changeDisplayPage(int direction)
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
// MAIN PAINT
// ============================================================

void MODTIONAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(backgroundColour);

    graphics.addTransform(
        juce::AffineTransform::scale(uiScale)
    );

    const bool pedalEnabled = !bypassButton.getToggleState();

    const juce::Rectangle<float> body(
        8.0f, 8.0f, 984.0f, 744.0f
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

    graphics.setGradientFill(bodyGradient);
    graphics.fillRoundedRectangle(body, 18.0f);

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
    graphics.drawRoundedRectangle(body, 18.0f, 3.0f);

    graphics.setColour(juce::Colour(0xff170c10));
    graphics.drawRoundedRectangle(body.reduced(7.0f), 14.0f, 2.0f);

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
        19.0f, 35.0f, 13.0f, 690.0f, 5.0f
    );

    graphics.fillRoundedRectangle(
        968.0f, 35.0f, 13.0f, 690.0f, 5.0f
    );

    for (int i = 0; i < 4; ++i)
    {
        const float screwY = 55.0f + static_cast<float>(i) * 215.0f;

        for (const float screwX : { 25.5f, 974.5f })
        {
            graphics.setColour(juce::Colour(0xff282326));

            graphics.fillEllipse(
                screwX - 4.0f,
                screwY - 4.0f,
                8.0f,
                8.0f
            );

            graphics.setColour(juce::Colour(0xffd2cacc));

            graphics.drawLine(
                screwX - 2.0f,
                screwY,
                screwX + 2.0f,
                screwY,
                0.8f
            );
        }
    }

    graphics.setColour(
        pedalEnabled
            ? neonRed
            : juce::Colour(0xff4b3438)
    );

    graphics.fillRoundedRectangle(
        80.0f, 111.0f, 840.0f, 2.0f, 1.0f
    );

    // --------------------------------------------------------
    // DRAW SPEAKERS
    // --------------------------------------------------------
    
    // Left Speaker
    // Coordinates based on task: x=43-177 (center ~110), y=190+67=257, diameter 134
    drawMODTIONSpeaker(graphics, 110.0f, 257.0f, 134.0f);

    // Right Speaker
    // Coordinates based on task: x=823-957 (center ~890), y=190+67=257, diameter 134
    drawMODTIONSpeaker(graphics, 890.0f, 257.0f, 134.0f);

    // --------------------------------------------------------
    // END DRAW SPEAKERS
    // --------------------------------------------------------

    drawDisplay(
        graphics,
        juce::Rectangle<float>(230.0f, 135.0f, 540.0f, 245.0f),
        pedalEnabled
    );

    graphics.setColour(juce::Colour(0xff210f15));

    graphics.fillRoundedRectangle(
        105.0f, 410.0f, 790.0f, 195.0f, 13.0f
    );

    graphics.setColour(juce::Colour(0xff81505a));

    graphics.drawRoundedRectangle(
        105.0f, 410.0f, 790.0f, 195.0f, 13.0f, 1.2f
    );

    if (pedalEnabled)
    {
        graphics.setColour(juce::Colour(0x66ff263d));

        graphics.drawRoundedRectangle(
            108.0f, 413.0f, 784.0f, 189.0f, 11.0f, 2.0f
        );

        graphics.setColour(juce::Colour(0xff9d2938));

        graphics.fillRect(
            135.0f, 400.0f, 730.0f, 2.0f
        );
    }

    graphics.setColour(juce::Colour(0xff190d11));

    graphics.fillRoundedRectangle(
        390.0f, 605.0f, 220.0f, 125.0f, 12.0f
    );

    graphics.setColour(juce::Colour(0xff70444d));

    graphics.drawRoundedRectangle(
        390.0f, 605.0f, 220.0f, 125.0f, 12.0f, 1.2f
    );

    graphics.setColour(juce::Colour(0xffc4aeb3));
    graphics.setFont(juce::Font(10.0f));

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
    g.fillRoundedRectangle(area, 12.0f);

    const auto innerFrame = area.reduced(7.0f);

    g.setColour(juce::Colour(0xff161014));
    g.fillRoundedRectangle(innerFrame, 8.0f);

    const auto screenArea = innerFrame.reduced(8.0f, 9.0f);

    juce::ColourGradient glassGradient(
        juce::Colour(0xff101b20),
        screenArea.getX(),
        screenArea.getY(),
        juce::Colour(0xff030608),
        screenArea.getRight(),
        screenArea.getBottom(),
        false
    );

    g.setGradientFill(glassGradient);
    g.fillRoundedRectangle(screenArea, 5.0f);

    if (!pedalEnabled)
    {
        g.setColour(juce::Colour(0xff050608));
        g.fillRoundedRectangle(screenArea, 5.0f);

        g.setColour(juce::Colour(0xff62565a));
        g.setFont(juce::Font(12.0f));

        g.drawText(
            "MODTION  /  POWER OFF",
            screenArea,
            juce::Justification::centred
        );

        return;
    }

    drawScreenGlow(
        g,
        screenArea,
        juce::Colour(0xff9a3547)
    );

    drawDisplayContent(g, screenArea);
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
            "VISUAL PREVIEW  /  NOT CONNECTED TO LIVE AUDIO",
            area.getX() + 16.0f,
            area.getBottom() - 17.0f,
            area.getWidth() - 32.0f,
            11.0f,
            juce::Justification::centredRight
        );
    }

    auto contentArea = area.reduced(18.0f, 35.0f);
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
// SPECTRUM PAGE
// ============================================================

void MODTIONAudioProcessorEditor::drawSpectrum(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    drawMODTIONGrid(g, area);

    const float barWidth = area.getWidth() / 36.0f;

    for (int i = 0; i < 32; ++i)
    {
        const float position = static_cast<float>(i) / 31.0f;

        const float envelope =
            0.15f + 0.72f * std::exp(-position * 3.0f);

        const float variation =
            0.16f * std::abs(
                std::sin(static_cast<float>(i) * 1.71f)
            );

        const float barHeight = area.getHeight()
            * juce::jlimit(0.08f, 0.95f, envelope + variation);

        const float barX =
            area.getX() + static_cast<float>(i) * barWidth;

        const float barY = area.getBottom() - barHeight;

        const juce::Colour barColour =
            position < 0.33f
                ? juce::Colour(0xff47c6b0)
                : position < 0.68f
                    ? juce::Colour(0xffd5bd62)
                    : juce::Colour(0xffd75a70);

        g.setColour(barColour.withAlpha(0.18f));

        g.fillRoundedRectangle(
            barX - 1.0f,
            barY - 2.0f,
            barWidth,
            barHeight + 3.0f,
            2.0f
        );

        g.setColour(barColour);

        g.fillRoundedRectangle(
            barX + 1.0f,
            barY,
            barWidth - 2.0f,
            barHeight,
            1.5f
        );
    }

    g.setColour(juce::Colour(0xffaab7bf));
    g.setFont(juce::Font(8.0f));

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
    juce::Path shadow;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i) / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float envelope =
            0.65f + 0.2f * std::sin(t * 9.0f);

        const float wave =
            std::sin(t * 35.0f) * envelope;

        const float y =
            area.getCentreY() - wave * area.getHeight() * 0.38f;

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

    g.setColour(juce::Colour(0xffa9e5d9));
    g.fillEllipse(
        area.getCentreX() - 2.5f,
        area.getCentreY() - 2.5f,
        5.0f,
        5.0f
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
    drawMODTIONGrid(g, area, juce::Colour(0xff263b35));

    const float centreY = area.getCentreY();

    g.setColour(juce::Colour(0xff304c42));

    g.drawHorizontalLine(
        juce::roundToInt(centreY),
        area.getX(),
        area.getRight()
    );

    juce::Path wave;
    juce::Path secondWave;

    constexpr int pointCount = 220;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i) / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float signal =
            std::sin(t * 18.0f * juce::MathConstants<float>::pi)
            * std::exp(-t * 0.3f);

        const float y =
            centreY - signal * area.getHeight() * 0.38f;

        const float secondY =
            centreY + signal * area.getHeight() * 0.25f;

        if (i == 0)
        {
            wave.startNewSubPath(x, y);
            secondWave.startNewSubPath(x, secondY);
        }
        else
        {
            wave.lineTo(x, y);
            secondWave.lineTo(x, secondY);
        }
    }

    g.setColour(juce::Colour(0x55e6bd63));
    g.strokePath(wave, juce::PathStrokeType(5.0f));

    g.setColour(juce::Colour(0xffe6bd63));
    g.strokePath(wave, juce::PathStrokeType(1.8f));

    g.setColour(juce::Colour(0xff5eb9a6));
    g.strokePath(secondWave, juce::PathStrokeType(1.2f));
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
    juce::Path secondary;

    constexpr int pointCount = 180;

    for (int i = 0; i < pointCount; ++i)
    {
        const float t =
            static_cast<float>(i) / static_cast<float>(pointCount - 1);

        const float x = area.getX() + t * area.getWidth();

        const float signal =
            std::sin(t * 6.0f * juce::MathConstants<float>::pi)
            * std::sin(t * 1.5f * juce::MathConstants<float>::pi);

        const float secondSignal =
            std::sin(t * 12.0f * juce::MathConstants<float>::pi) * 0.35f;

        const float y =
            area.getCentreY() - signal * area.getHeight() * 0.4f;

        const float secondY =
            area.getCentreY() - secondSignal * area.getHeight() * 0.4f;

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
            startX + static_cast<float>(i) * (boxWidth + gap);

        const juce::Rectangle<float> box(
            x, y, boxWidth, boxHeight
        );

        g.setColour(juce::Colour(0xff3d2029));
        g.fillRoundedRectangle(box, 5.0f);

        g.setColour(juce::Colour(0xffc45b6c));
        g.drawRoundedRectangle(box, 5.0f, 1.2f);

        g.setColour(juce::Colour(0xfff0e2e5));
        g.setFont(juce::Font(9.0f, juce::Font::bold));

        g.drawText(
            names[i],
            box,
            juce::Justification::centred
        );

        if (i < 2)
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

            const float arrowX = lineEnd - 2.0f;
            const float arrowY = box.getCentreY();

            juce::Path arrow;
            arrow.startNewSubPath(arrowX - 4.0f, arrowY - 4.0f);
            arrow.lineTo(arrowX, arrowY);
            arrow.lineTo(arrowX - 4.0f, arrowY + 4.0f);

            g.strokePath(
                arrow,
                juce::PathStrokeType(1.5f)
            );
        }
    }
}

// ============================================================
// VU METER PAGE — SINGLE CENTRAL ANALOG METER
// ============================================================

void MODTIONAudioProcessorEditor::drawVU(
    juce::Graphics& g,
    const juce::Rectangle<float>& area
)
{
    const float meterWidth = area.getWidth() * 0.85f;
    const float meterHeight = area.getHeight() - 2.0f;

    const float meterX = area.getX() + (area.getWidth() - meterWidth) * 0.5f;
    const float meterY = area.getY() + 1.0f;

    const juce::Rectangle<float> centerMeter(
        meterX,
        meterY,
        meterWidth,
        meterHeight
    );

    drawAnalogMeter(g, centerMeter, "", displayPeakMono);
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

