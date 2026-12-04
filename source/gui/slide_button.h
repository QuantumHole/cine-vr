// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SLIDE_BUTTON_H
#define SLIDE_BUTTON_H

#include <chrono>
#include "opengl/shape.h"
#include "opengl/texture.h"
#include "action.h"
#include "simple_button.h"

/** Button that lets the user select a numeric value by sliding. */
class SlideButton : public SimpleButton
{
	public:
		/** Creates a slider button with a bounded value range.
		 * @param action Action reported when the value changes
		 * @param image_name Image resource name or path
		 * @param min Minimum allowed value
		 * @param max Maximum allowed value
		 * @param value Initial slider value
		 * @param step Optional increment used to quantize the value; 0 disables quantization
		 */
		explicit SlideButton(const action_t action, const std::string& image_name, const float min, const float max, const float value, const float step = 0.0f);
		/** Releases slider geometry. */
		~SlideButton(void) override;

		/** Returns the current slider value.
		 * @return Current value in the configured range
		 */
		float slide_value(void) const;
		/** Updates the slider value in response to pointer/controller input.
		 * @param isec Intersection result for this button
		 * @param input Current UI input state
		 * @return Whether the interaction was consumed
		 */
		bool update_on_interaction(const Panel::intersection_t isec, const UiInput& input) override;
		/** Draws the button and its slider bar. */
		void draw(void) const override;

	private:
		bool m_active; ///< Whether a drag is active or the slider bar is visible.
		const float m_slide_min; ///< Minimum slider value.
		const float m_slide_max; ///< Maximum slider value.
		const float m_slide_step; ///< Optional increment for slider values.
		float m_slide_pos; ///< Current slider value.
		float m_slide_reported; ///< Most recently reported slider value.
		float m_slide_last; ///< Slider value at the start of the current interaction.
		std::chrono::steady_clock::time_point m_last_report_time; ///< Time of the last value report.
		Shape m_slidebar; ///< Geometry of the slider bar.

		/** Initializes the slider bar geometry. */
		void init_slidebar(void);
};

#endif
