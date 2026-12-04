// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SIMPLE_BUTTON_H
#define SIMPLE_BUTTON_H

#include "opengl/shape.h"
#include "opengl/render_manager.h"
#include "opengl/texture.h"
#include "action.h"
#include "panel.h"

/** Clickable panel that displays an image or custom graphic. */
class SimpleButton : public Panel
{
	protected:
		/** Default dimensions of the button graphic. */
		static const glm::vec2 m_button_size;
		/** Renderer used to create and draw the graphic. */
		RenderManager& m_renderer;
		/** Renderable identifier for the button graphic. */
		size_t m_renderable_id;
		/** Shape-set identifier for the button graphic. */
		size_t m_shape_set_id;
		/** Local transform applied to the button graphic. */
		glm::mat4 m_graphic_transform;
		/** Whether the button graphic uses a texture. */
		bool m_graphic_uses_texture;

		/** Updates the local transform of the button graphic.
		 * @param pose Transform matrix for the graphic
		 */
		void set_graphic_pose(const glm::mat4& pose);

	public:
		/** Creates a button with the specified action and image.
		 * @param action Action reported when the button is activated
		 * @param image_name Image resource name or path
		 */
		explicit SimpleButton(const action_t action, const std::string& image_name);
		/** Releases render resources owned by the button. */
		~SimpleButton(void) override;
		/** Sets the shape graphic displayed by the button.
		 * @param shape_set_id Shape-set identifier to render
		 * @param use_texture Whether the shape set should use its texture
		 * @param local_transform Transform applied relative to the button
		 */
		void set_graphic(const size_t shape_set_id,
		                 const bool use_texture = false,
		                 const glm::mat4& local_transform = glm::mat4(1.0f));
		/** Sets the button transform and updates its graphic transform.
		 * @param pose Transform matrix to apply
		 */
		void set_transform(const glm::mat4& pose) override;

		/** Handles activation of the button.
		 * @param isec Intersection result for this panel
		 * @param input Current UI input state
		 * @return Whether the interaction was handled
		 */
		virtual bool update_on_interaction(const Panel::intersection_t isec, const UiInput& input) override;
		/** Draws the button graphic. */
		virtual void draw(void) const override;
};

#endif
