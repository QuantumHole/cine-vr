// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RENDER_MODEL_H
#define RENDER_MODEL_H

#include <string>
#include <openvr/openvr.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "opengl/shape.h"
#include "opengl/texture.h"

/** Owns and draws an OpenVR render model with a world-space transform. */
class RenderModel
{
	private:
		Shape m_shape; ///< Geometry of the loaded render model.
		Texture m_tex; ///< Texture applied to the model geometry.
		glm::vec3 m_position; ///< Model position in world coordinates.
		glm::quat m_rotation; ///< Model orientation in world coordinates.

	public:
		/** Constructs an empty render model. */
		RenderModel(void);
		/** Copies the geometry, texture, and transform from another model.
		 * @param rm Model to copy
		 */
		RenderModel(const RenderModel& rm);
		/** Assigns another model's geometry, texture, and transform.
		 * @param rm Model to assign from
		 * @return Reference to this model
		 */
		RenderModel& operator=(const RenderModel& rm);
		/** Releases model geometry and texture resources. */
		~RenderModel(void);

		/** Loads geometry and texture data for an OpenVR render model.
		 * @param name OpenVR render-model name
		 */
		void init_openvr_model(const std::string& name);
		/** Releases the currently loaded model resources. */
		void cleanup(void);
		/** Draws the model using its current transform. */
		void draw(void) const;

		/** Sets the model transform from a matrix.
		 * @param matrix World transform matrix
		 */
		void set_transform(const glm::mat4& matrix);
		/** Sets the model transform from position and orientation.
		 * @param position Position in world coordinates
		 * @param rotation Orientation quaternion
		 */
		void set_transform(const glm::vec3& position, const glm::quat& rotation);
};

#endif
