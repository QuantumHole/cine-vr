// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHAPE_SET_H
#define SHAPE_SET_H

#include <vector>
#include <memory>
#include <glm/glm.hpp>
#include "opengl/shape.h"

/** Owns an ordered collection of shapes that share a transform or draw pass. */
class ShapeSet
{
	private:
		/** Shapes in draw order; order is significant and must be preserved. */
		std::vector<std::unique_ptr<Shape> > m_shapes;

	public:
		/** Constructs an empty shape set. */
		explicit ShapeSet(void);
		/** Releases all shapes owned by the set. */
		virtual ~ShapeSet(void);

		/** add a Shape to this set.
		 * @param vertices vertices for the VBO.
		 * @param indices indices for the EBO.
		 * @param type type of elements. Supported values are GL_TRIANGLES, GL_LINES, GL_POINTS.
		 * @param instances number of instances of this shape. Defaults to 1.
		 * @return index of the new shape in this shape set.
		 */
		size_t add(const std::vector<Vertex>& vertices,
		           const std::vector<GLuint>& indices,
		           const GLenum type = GL_TRIANGLES,
		           const size_t instances = 1);
			/** Removes all shapes from the set. */
		void clear(void);
			/** Applies a transform to every shape in the set.
			 * @param pose Transform matrix to apply
			 */
		void set_transform(const glm::mat4& pose);
			/** Applies a transform to one shape instance.
			 * @param index Index of the shape in this set
			 * @param pose Transform matrix to apply
			 * @param instance Instance index within the shape
			 */
		void set_transform(const size_t index, const glm::mat4& pose, const size_t instance = 0);
			/** Draws all shapes in the set in insertion order. */
		void draw(void) const;
};

#endif
