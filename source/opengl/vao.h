// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VAO_H
#define VAO_H

#include <openvr/openvr.h>
#include "vbo.h"

/** OpenGL vertex array object describing vertex-buffer attribute bindings. */
class VAO
{
	private:
		GLuint m_id; ///< OpenGL vertex-array identifier.

	public:
		/** Constructs an uninitialized vertex array object. */
		VAO(void);

		/** Returns the OpenGL identifier.
		 * @return Vertex-array identifier
		 */
		GLuint id(void) const;
		/** Creates the OpenGL vertex array object. */
		void init(void);
		/** Binds a vertex-buffer attribute to this vertex array.
		 * @param vbo Vertex buffer containing the attribute data
		 * @param layout Attribute location index in the shader
		 * @param num_components Number of components per vertex attribute
		 * @param type OpenGL data type of each component
		 * @param stride Byte distance between consecutive attribute values
		 * @param offset Byte offset of the attribute within a vertex
		 */
		void link_attrib(const VBO& vbo,
		                 const GLuint layout,
		                 const GLuint num_components,
		                 const GLenum type,
		                 const GLsizei stride,
		                 const void* offset) const;
		/** Configures vertex attributes for an OpenVR render-model vertex layout.
		 * @param vbo Vertex buffer containing the model data
		 */
		void link_openvr_model(const VBO& vbo) const;
		/** Binds this vertex array object. */
		void bind(void) const;
		/** Unbinds the current vertex array object. */
		void unbind(void) const;
		/** Deletes the vertex array object. */
		void remove(void);
};

#endif
