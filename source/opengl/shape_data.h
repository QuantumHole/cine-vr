// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHAPE_DATA_H
#define SHAPE_DATA_H

#include "opengl/vertex.h"
#include <vector>

/** CPU-side vertex, index, and primitive data for one shape. */
struct ShapeData
{
	std::vector<Vertex> vertices; ///< Vertices defining the shape.
	std::vector<GLuint> indices; ///< Indices referencing the vertex array.
	GLenum type; ///< OpenGL primitive type used to interpret the indices.

	/** Constructs empty shape data using triangles as the default primitive type. */
	ShapeData(void) :
		vertices(),
		indices(),
		type(GL_TRIANGLES)
	{
	}

	/** Constructs shape data by copying vertex and index arrays.
	 * @param shape_vertices Vertices defining the shape
	 * @param shape_indices Indices referencing the vertices
	 * @param shape_type OpenGL primitive type
	 */
	ShapeData(const std::vector<Vertex>& shape_vertices,
	          const std::vector<GLuint>& shape_indices,
	          const GLenum shape_type) :
		vertices(shape_vertices),
		indices(shape_indices),
		type(shape_type)
	{
	}

	/** calculate bounding box containing all shapes.
	 * @return bounding box.
	 */
	const std::pair<glm::vec3, glm::vec3> bounding_box(void) const
	{
		if (vertices.empty() || indices.empty())
		{
			return std::pair<glm::vec3, glm::vec3>({0, 0, 0}, {0, 0, 0});
		}

		// only consider vertices that are referenced by indices.
		const glm::vec3& t = vertices[indices[0]].position();
		std::pair<glm::vec3, glm::vec3> bounds(t, t);
		for (size_t k = 1; k < indices.size(); k++)
		{
			const GLuint i = indices[k];
			const Vertex& v = vertices[i];
			const glm::vec3& p = v.position();
			bounds.first.x = std::min(bounds.first.x, p.x);
			bounds.first.y = std::min(bounds.first.y, p.y);
			bounds.first.z = std::min(bounds.first.z, p.z);
			bounds.second.x = std::max(bounds.second.x, p.x);
			bounds.second.y = std::max(bounds.second.y, p.y);
			bounds.second.z = std::max(bounds.second.z, p.z);
		}

		return bounds;
	}

	/** calculate the size of the bounding box containing all shapes.
	 * @return size of the bounding box.
	 */
	const glm::vec3 size(void) const
	{
		const std::pair<glm::vec3, glm::vec3> bb = bounding_box();
		return glm::vec3(
			fabsf(bb.second.x - bb.first.x),
			fabsf(bb.second.y - bb.first.y),
			fabsf(bb.second.z - bb.first.z));
	}
};

#endif
