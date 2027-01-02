// SPDX-FileCopyrightText: 2025-2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GRAPHICS_SVG_H
#define GRAPHICS_SVG_H

#include "opengl/shape_data.h"
#include <string>

/** Converts an SVG document into shape data suitable for rendering. */
class GraphicsSVG
{
	private:
		/** Shape data generated from the SVG document. */
		std::vector<ShapeData> m_shapes;

	public:
		/** Loads and converts shapes from an SVG file.
		 * @param file_name Path to the SVG document
		 */
		explicit GraphicsSVG(const std::string& file_name);

		/** Releases resources owned by the converted shapes. */
		~GraphicsSVG(void);

		/** Appends shape geometry to the converted SVG data.
		 * @param vertices Vertices used by the shape
		 * @param indices Indices defining the shape's primitives
		 * @param type OpenGL primitive type
		 */
		void add(const std::vector<Vertex>& vertices,
		         const std::vector<GLuint>& indices,
		         const GLenum type);

		/** Returns the converted shape data.
		 * @return Constant reference to the stored shapes
		 */
		const std::vector<ShapeData>& shapes(void) const;

		/** calculate the size of the bounding box containing all shapes.
		 * @return size of the bounding box.
		 */
		const glm::vec3 size(void) const;
};

#endif
