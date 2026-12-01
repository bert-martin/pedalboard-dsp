#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class PedalLookAndFeel : public juce::LookAndFeel_V4
{
public:
	PedalLookAndFeel()
	{
		// Style the text boxes and ComboBox to match our dark pedal theme
		setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
		setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff141418));
		setColour(juce::Slider::TextBoxRight, juce::Colours::transparentBlack);

		setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff141418));
		setColour(juce::ComboBox::textColourId, juce::Colours::white);
		setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a3a45));
		setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffff6b35));
	}

	void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
		float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override
	{
		juce::ignoreUnused(slider);

		// Calculate square bounds centered inside the slider area
		const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(6.0f);
		const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
		const auto centreX = bounds.getCentreX();
		const auto centreY = bounds.getCentreY();

		// Current angle of the knob based on normalized value (0.0 to 1.0)
		const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

		// 1. Outer background track arc
		const float arcThickness = 3.5f;
		const float arcRadius = radius - arcThickness * 0.5f;

		juce::Path backgroundArc;
		backgroundArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
		g.setColour(juce::Colour(0xff2e2e38));
		g.strokePath(backgroundArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

		// 2. Active value arc (warm orange pedal accent)
		if (sliderPosProportional > 0.0f)
		{
			juce::Path valueArc;
			valueArc.addCentredArc(centreX, centreY, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
			g.setColour(juce::Colour(0xffff6b35));
			g.strokePath(valueArc, juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
		}

		// 3. Physical knob cap (slightly inset inside the arc)
		const float knobRadius = radius - 8.0f;
		const auto knobBounds = juce::Rectangle<float>(centreX - knobRadius, centreY - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

		// Subtle drop shadow
		g.setColour(juce::Colours::black.withAlpha(0.45f));
		g.fillEllipse(knobBounds.translated(0.0f, 2.5f));

		// Main knob body gradient
		juce::ColourGradient knobGradient(juce::Colour(0xff3a3a44), centreX, knobBounds.getY(),
			juce::Colour(0xff23232a), centreX, knobBounds.getBottom(), false);

		g.setGradientFill(knobGradient);
		g.fillEllipse(knobBounds);

		// Crisp rim highlight
		g.setColour(juce::Colours::white.withAlpha(0.12f));
		g.drawEllipse(knobBounds, 1.0f);

		// 4. Rotating pointer indicator line
		juce::Path pointer;
		const float pointerLength = knobRadius * 0.65f;
		const float pointerThickness = 2.5f;
		pointer.addRoundedRectangle(-pointerThickness * 0.5f, -knobRadius + 3.0f, pointerThickness, pointerLength, 1.0f);

		// Rotate and translate the pointer to the knob's center
		pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));

		g.setColour(juce::Colours::white);
		g.fillPath(pointer);
	}
};