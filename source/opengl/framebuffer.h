// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "render_target.h"
#include <GL/gl.h>
#include <glm/glm.hpp>

/** OpenGL framebuffer with color texture and depth attachment. */
class Framebuffer : public RenderTarget
{
	private:
		GLuint m_framebuffer_id; ///< OpenGL framebuffer identifier.
		GLuint m_texture_id;     ///< Color attachment texture identifier.
		GLuint m_depthbuffer_id; ///< Depth attachment renderbuffer identifier.
		glm::uvec2 m_size;       ///< Framebuffer dimensions in pixels.

	public:
		/** Constructs an uninitialized framebuffer. */
		Framebuffer(void);

		/** Releases framebuffer attachments and OpenGL objects. */
		~Framebuffer(void) override;

		/** Copy construction is disabled because this object owns OpenGL resources.
		 * @param other Framebuffer that would otherwise be copied
		 */
		Framebuffer(const Framebuffer& other) = delete;

		/** Copy assignment is disabled because this object owns OpenGL resources.
		 * @param other Framebuffer whose resources would otherwise be assigned
		 * @return Reference to this framebuffer (assignment is unavailable)
		 */
		Framebuffer& operator=(const Framebuffer& other) = delete;

		/** Creates or resizes the framebuffer attachments.
		 * @param pixels Framebuffer width and height in pixels
		 */
		void init(const glm::uvec2& pixels);

		/** Deletes the framebuffer and its attached OpenGL resources. */
		void remove(void);

		/** Returns the framebuffer object identifier.
		 * @return OpenGL framebuffer identifier
		 */
		GLuint id(void) const override;

		/** Returns the color attachment texture identifier.
		 * @return OpenGL texture identifier
		 */
		GLuint texture(void) const override;

		/** Returns the framebuffer dimensions.
		 * @return Constant reference to the width and height in pixels
		 */
		const glm::uvec2& size(void) const override;

		/** Binds the framebuffer for the requested target.
		 * @param mode OpenGL framebuffer target
		 */
		void bind(const GLenum mode) const override;

		/** Unbinds the framebuffer from the requested target.
		 * @param mode OpenGL framebuffer target
		 */
		void unbind(const GLenum mode) const override;
};

#endif
