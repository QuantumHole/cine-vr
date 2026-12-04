// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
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
};

#endif
