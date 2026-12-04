// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOGGLE_BUTTON_H
#define TOGGLE_BUTTON_H

#include "action.h"
#include "simple_button.h"

/** Button that switches between two persistent states. */
class ToggleButton : public SimpleButton
{
	public:
		/** Creates a toggle button with an initial state.
		 * @param action Action reported when the state changes
		 * @param image_name Image resource name or path
		 * @param value Initial active state
		 */
		explicit ToggleButton(const action_t action, const std::string& image_name, const bool value);
		/** Releases resources owned by the toggle button. */
		~ToggleButton(void) override;

		/** Toggles the state in response to pointer/controller input.
		 * @param isec Intersection result for this button
		 * @param input Current UI input state
		 * @return Whether the interaction was consumed
		 */
		bool update_on_interaction(const Panel::intersection_t isec, const UiInput& input) override;
		/** Draws the button in its current state. */
		void draw(void) const override;

	private:
		bool m_active; ///< Current active state of the button.
};

#endif
