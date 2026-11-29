// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GRAPHICS_SVG_H
#define GRAPHICS_SVG_H

#include "opengl/shape_data.h"
#include <string>
#include <vector>

class GraphicsSVG
{
	private:
		std::vector<ShapeData> m_shapes;

	public:
		explicit GraphicsSVG(const std::string& file_name);
		~GraphicsSVG(void);
		void add(const std::vector<Vertex>& vertices,
		         const std::vector<GLuint>& indices,
		         const GLenum type);
		const std::vector<ShapeData>& shapes(void) const;
};

#endif
