// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VBO_H
#define VBO_H

#include <vector>
#include <openvr/openvr.h>

#include "vertex.h"

/** OpenGL vertex buffer object for vertex, model, or instance-transform data. */
class VBO
{
	private:
		GLuint m_id; ///< OpenGL buffer identifier.
		GLuint m_num_vertices; ///< Number of vertex records stored in the buffer.

	public:
		/** Constructs an uninitialized vertex buffer object. */
		VBO(void);

		/** Returns the OpenGL identifier.
		 * @return Buffer identifier
		 */
		GLuint id(void) const;
		/** Returns the number of vertex records in the buffer.
		 * @return Vertex count
		 */
		GLuint num_vertices(void) const;

		/** Creates the OpenGL buffer object. */
		void init(void);
		/** Uploads application vertex data to the buffer.
		 * @param vertices Vertices to upload
		 */
		void load_data(const std::vector<Vertex>& vertices);
		/** Uploads vertices from an OpenVR render model.
		 * @param model OpenVR model containing the vertex data
		 */
		void load_data(const vr::RenderModel_t& model);
		/** Uploads per-instance transform matrices to the buffer.
		 * @param transforms Transform matrices to upload
		 */
		void load_data(const std::vector<glm::mat4>& transforms) const;
		/** Binds this buffer as the current array buffer. */
		void bind(void) const;
		/** Unbinds the current array buffer. */
		void unbind(void) const;
		/** Deletes the OpenGL buffer object. */
		void remove();
};

#endif
