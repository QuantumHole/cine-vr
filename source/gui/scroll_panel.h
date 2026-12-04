// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCROLL_PANEL_H
#define SCROLL_PANEL_H

#include "panel.h"

/** Panel that displays a scrollable window into a larger texture. */
class ScrollPanel : public Panel
{
	private:
		glm::uvec2 m_tex_offset; ///< Current texture offset of the visible window.
		glm::uvec2 m_tex_view;   ///< Dimensions of the visible texture window.

	protected:
		/** Returns the current texture offset.
		 * @return Constant reference to the offset in pixels
		 */
		const glm::uvec2& texture_offset(void) const;
		/** Resets the scroll offset to the start of the texture. */
		void reset_scroll(void);

	public:
		/** Creates a scroll panel associated with an action.
		 * @param action Action reported when the panel is activated
		 */
		explicit ScrollPanel(const action_t action);

		/** Sets the size of the visible texture window.
		 * @param view Window dimensions in pixels
		 */
		void set_view_size(const glm::uvec2& view);

		/** Draws the visible portion of the panel texture. */
		virtual void draw(void) const override;

		/** Updates scrolling based on pointer/controller interaction.
		 * @param isec Intersection result for this panel
		 * @param input Current UI input state
		 * @return Whether the interaction was consumed
		 */
		virtual bool update_on_interaction(const intersection_t isec, const UiInput& input) override;
};

#endif
