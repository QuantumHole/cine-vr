// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VERTEX_H
#define VERTEX_H

#include <GL/gl.h>
#include <glm/glm.hpp>

/** Vertex data containing position, normal, color, and texture coordinates. */
class Vertex
{
	private:
		glm::vec3 m_position; ///< Position in object coordinates.
		glm::vec3 m_normal; ///< Surface normal.
		glm::vec4 m_color; ///< Vertex color in RGBA components.
		glm::vec2 m_tex_uv; ///< Texture coordinates.

	public:
		/** Constructs a vertex with default component values. */
		Vertex(void);
		/** Constructs a vertex from its component attributes.
		 * @param position Position in object coordinates
		 * @param normal Surface normal
		 * @param color Vertex color in RGBA components
		 * @param tex_uv Texture coordinates
		 */
		explicit Vertex(const glm::vec3& position, const glm::vec3& normal, const glm::vec4& color, const glm::vec2& tex_uv);
		/** Copies another vertex.
		 * @param other Vertex to copy
		 */
		Vertex(const Vertex& other);
		/** Assigns another vertex's attributes.
		 * @param other Vertex to assign from
		 * @return Reference to this vertex
		 */
		Vertex& operator=(const Vertex& other);

		/** Returns the packed vertex attributes as a contiguous float array.
		 * @return Pointer to the first component
		 */
		const GLfloat* data(void) const;
		/** Returns the vertex position.
		 * @return Constant reference to the position
		 */
		const glm::vec3& position(void) const;
		/** Returns the surface normal.
		 * @return Constant reference to the normal
		 */
		const glm::vec3& normal(void) const;
		/** Returns the vertex color.
		 * @return Constant reference to the RGBA color
		 */
		const glm::vec4& color(void) const;
		/** Returns the texture coordinates.
		 * @return Constant reference to the texture coordinates
		 */
		const glm::vec2& tex(void) const;
};

#endif
