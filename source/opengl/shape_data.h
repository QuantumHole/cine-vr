// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHAPE_DATA_H
#define SHAPE_DATA_H

#include "opengl/vertex.h"
#include <vector>

struct ShapeData
{
	std::vector<Vertex> vertices;
	std::vector<GLuint> indices;
	GLenum type;

	ShapeData(void) :
		vertices(),
		indices(),
		type(GL_TRIANGLES)
	{
	}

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
