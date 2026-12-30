// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PANEL_H
#define PANEL_H

#include "action.h"
#include "opengl/texture.h"
#include "opengl/vertex.h"
#include "ui_input.h"
#include <vector>

class ShapeSet;

/** Base class for a textured or geometric panel that can receive UI interaction. */
class Panel
{
	private:
		size_t m_shape_set_id;  ///< Shape-set identifier used to render this panel.
		size_t m_texture_id;    ///< Texture identifier used by this panel.
		glm::mat4 m_pose;       ///< Panel position and orientation transform.
		glm::vec2 m_shape_size; ///< Dimensions of the panel geometry.

	protected:
		const action_t m_action; ///< Action reported when this panel is activated.

		/** Returns the current panel transform.
		 * @return Constant reference to the panel transform
		 */
		const glm::mat4& pose(void) const;

		/** Returns the shape set used by this panel.
		 * @return Mutable reference to the shape set
		 */
		ShapeSet& shape_set(void) const;

		/** Returns the shape-set identifier.
		 * @return Shape-set identifier
		 */
		size_t shape_set_id(void) const;

		/** Returns the texture identifier.
		 * @return Texture identifier
		 */
		size_t texture_id(void) const;

		/** Returns the panel texture.
		 * @return Constant reference to the texture
		 */
		const Texture& texture(void) const;

		/** Returns the panel texture dimensions.
		 * @return Constant reference to the texture dimensions in pixels
		 */
		const glm::uvec3 tex_size(void) const;

		/** Initializes panel geometry with a solid color.
		 * @param shape_size Panel dimensions
		 * @param color Fill color in RGBA components
		 */
		void init_shape(const glm::vec2& shape_size, const glm::vec4& color);

		/** Loads a panel texture from an image file.
		 * @param image_name Image resource name or path
		 */
		void init_texture(const std::string& image_name);

		/** Initializes an empty panel texture of the requested dimensions.
		 * @param tex_size Texture dimensions in pixels
		 */
		void init_texture(const glm::uvec2& tex_size);

	public:
		/** Result of testing a UI input ray against a panel. */
		typedef struct
		{
			action_t action_id; ///< Action associated with the panel.
			bool hit;           ///< Whether the input ray intersects the panel.
			glm::vec3 global;   ///< Intersection point in global coordinates.
			glm::vec2 local;    ///< Intersection point in local texture coordinates.
		}
		intersection_t;

		/** Constructs a panel associated with an action.
		 * @param action Action reported when the panel is activated
		 */
		explicit Panel(const action_t action);

		/** Releases geometry and texture resources owned by the panel. */
		virtual ~Panel(void);

		/** Initializes the panel's geometry and texture area.
		 * @param shape_size Panel dimensions
		 * @param color Fill color in RGBA components
		 * @param tex_size Texture dimensions in pixels
		 */
		void init_area(const glm::vec2& shape_size, const glm::vec4& color, const glm::uvec2& tex_size);

		/** Sets the panel's position and orientation.
		 * @param pose Transform matrix to apply
		 */
		virtual void set_transform(const glm::mat4& pose);

		/** Releases the panel's current render resources. */
		void clear(void);

		/** Renders text into the panel texture.
		 * @param text Text to render
		 */
		void text(const std::string& text) const;

		/** Draws the panel. */
		virtual void draw(void) const;

		/** Updates panel state before rendering or interaction. */
		virtual void update_state(void);

		/** Tests whether the input ray intersects the panel.
		 * @param input Current UI input state
		 * @return Intersection details, including whether a hit occurred
		 */
		virtual intersection_t intersection(const UiInput& input) const;

		/** Applies an interaction to the panel.
		 * @param isec Intersection result for this panel
		 * @param input Current UI input state
		 * @return Whether the interaction was handled
		 */
		virtual bool update_on_interaction(const intersection_t isec, const UiInput& input);
};

#endif
