// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PROGRESS_BAR_H
#define PROGRESS_BAR_H

#include "panel.h"
#include "opengl/render_manager.h"

/** Interactive playback progress bar with optional image and timeline previews. */
class ProgressBar : public Panel
{
	private:
		float m_progress_max;                ///< Maximum value represented by the bar.
		float m_progress_pos;                ///< Current playback position represented by the cursor.
		float m_requested_position;          ///< Position requested by the latest interaction.
		RenderManager& m_renderer;           ///< Renderer used to create and draw bar elements.
		size_t m_background_renderable;      ///< Renderable identifier for the bar background.
		size_t m_cursor_renderable;          ///< Renderable identifier for the position cursor.
		size_t m_tooltip_text_renderable;     ///< Renderable identifier for tooltip text.
		size_t m_tooltip_image_renderable;    ///< Renderable identifier for the thumbnail tooltip.
		size_t m_background_shape_set;        ///< Shape set for the bar background.
		size_t m_cursor_shape_set;            ///< Shape set for the cursor.
		size_t m_tooltip_text_shape_set;      ///< Shape set for tooltip text.
		size_t m_tooltip_image_shape_set;     ///< Shape set for the thumbnail tooltip.
		size_t m_cursor_texture;              ///< Texture used by the cursor.
		size_t m_tooltip_texture;             ///< Texture used by tooltip content.
		size_t m_preview_texture;             ///< Texture containing the timeline preview volume, if available.
		size_t m_tooltip_second;               ///< Time component displayed alongside the tooltip value.
		float m_preview_slice;                ///< Current slice coordinate in the preview volume.
		glm::uvec3 m_preview_size;             ///< Dimensions of the preview volume.
		glm::vec2 m_progress_size;             ///< Dimensions of the progress bar.
		glm::vec2 m_cursor_size;               ///< Dimensions of the progress cursor.
		glm::vec2 m_tooltip_size;              ///< Dimensions of the tooltip.
		glm::vec2 m_tooltip_text_size;         ///< Dimensions of the tooltip text region.
		glm::vec2 m_tooltip_image_size;        ///< Dimensions of the tooltip image region.
		glm::mat4 m_background_transform;      ///< Transform applied to the bar background.
		glm::mat4 m_cursor_transform;           ///< Transform applied to the cursor.
		bool m_background_uses_texture;        ///< Whether the background is rendered with a texture.
		bool m_cursor_uses_texture;             ///< Whether the cursor is rendered with a texture.

		/** Initializes cursor geometry and dimensions.
		 * @param cursor_size Cursor dimensions
		 */
		void init_cursor(const glm::vec2& cursor_size);
		/** Initializes the tooltip text and image geometry. */
		void init_tooltip(void);
		/** Updates tooltip content for a playback position.
		 * @param position Playback position represented by the tooltip
		 */
		void update_tooltip(const float position);
		/** Recomputes the cursor transform from the current progress position. */
		void set_cursor_position(void);

	public:
		/** constructor.
		 * @param action the action ID reported when the progress bar is clicked.
		 * @param imagebar file name of the default progress bar texture.
		 * @param imagecursor file name of the progress bar cursor.
		 * @param max value reported at the end of the progress bar.
		 * @param pos current position of the progress bar cursor.
		 * @param preview Texture ID of an alternative bar texture, or 0 when unavailable
		 * @param preview_volume Texture ID of the timeline preview volume, or 0 when unavailable
		 * @param preview_size Dimensions of the timeline preview volume
		 */
		explicit ProgressBar(
			const action_t action,
			const std::string& imagebar,
			const std::string& imagecursor,
			const float max,
			const float pos,
			const size_t preview,
			const size_t preview_volume,
			const glm::uvec3& preview_size);
		/** Releases renderables, shape sets, and textures owned by the progress bar. */
		~ProgressBar(void) override;
		/** Sets the bar and its child geometry transforms.
		 * @param pose Transform matrix to apply
		 */
		void set_transform(const glm::mat4& pose) override;
		/** Sets the maximum value represented by the progress bar.
		 * @param max New maximum value
		 */
		void set_max(const float max);
		/** Sets the current progress position.
		 * @param pos New progress value
		 */
		void set_pos(const float pos);

		/** Returns the current progress position.
		 * @return Current progress value
		 */
		float position(void) const;
		/** Returns the position requested through user interaction.
		 * @return Requested progress value
		 */
		float requested_position(void) const;
		/** Updates tooltip and cursor state. */
		void update_state(void) override;
		/** Handles pointer interaction with the progress bar.
		 * @param isec Intersection result for this panel
		 * @param input Current UI input state
		 * @return Whether the interaction was handled
		 */
		bool update_on_interaction(const Panel::intersection_t isec, const UiInput& input) override;
		/** Draws the progress bar, cursor, and any active tooltip. */
		void draw(void) const override;
};

#endif
