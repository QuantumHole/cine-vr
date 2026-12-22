// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHAPE_H
#define SHAPE_H

#include "vbo.h"
#include "ebo.h"
#include "vao.h"
#include <map>

/** Owns vertex/index buffers and draws one instanced OpenGL shape. */
class Shape
{
	private:
		VAO m_vao;           ///< Vertex array describing the shape buffers.
		VBO m_vbo;           ///< Vertex buffer containing shape vertices.
		EBO m_ebo;           ///< Element buffer containing shape indices.
		VBO m_vbo_instances; ///< Vertex buffer containing per-instance transforms.
		size_t m_instances;  ///< Number of instances to draw.
		GLenum m_shape_type; ///< OpenGL primitive type used to draw the indices.

		/** Initializes the OpenGL buffers and vertex-array bindings. */
		void init_buffers(void);

	public:
		/** Constructs an empty shape. */
		explicit Shape(void);

		/** Copies the buffers and instance state from another shape.
		 * @param other Shape to copy
		 */
		Shape(const Shape& other);

		/** Assigns another shape's buffers and instance state.
		 * @param other Shape to assign from
		 * @return Reference to this shape
		 */
		Shape& operator=(const Shape& other);

		/** Releases the shape's OpenGL buffers. */
		virtual ~Shape(void);

		/** Sets the number of instances drawn for this shape.
		 * @param inst Number of instances
		 */
		void set_instances(const size_t inst);

		/** Returns the current number of instances.
		 * @return Instance count
		 */
		size_t instances(void) const;

		/** Sets the transform of one instance.
		 * @param transform Transform matrix
		 * @param instance Instance index
		 */
		void set_transform(const glm::mat4& transform, const size_t instance = 0) const;

		/** Uploads shape vertices and indices to the OpenGL buffers.
		 * @param vertices Vertex data
		 * @param indices Element indices
		 * @param type OpenGL primitive type
		 */
		void init_vertices(
			const std::vector<Vertex>& vertices,
			const std::vector<GLuint>& indices,
			const GLenum type = GL_TRIANGLES);

		/** Loads shape geometry from an OpenVR render model.
		 * @param name OpenVR render-model name
		 */
		void init_openvr_model(const std::string& name);

		/** Draws the shape using the current instance count. */
		void draw(void) const;

		/** Deletes the shape's OpenGL resources and clears its state. */
		void remove(void);
};

#endif
