// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TEXTURE_RENDER_TARGET_H
#define TEXTURE_RENDER_TARGET_H

#include "render_target.h"

/** Framebuffer target that attaches an externally owned texture. */
class TextureRenderTarget : public RenderTarget
{
	private:
		GLuint m_framebuffer_id; ///< OpenGL framebuffer identifier.
		GLuint m_texture_id;     ///< Attached texture identifier.
		glm::uvec2 m_size;       ///< Target dimensions in pixels.

	public:
		/** Constructs an unattached texture render target. */
		TextureRenderTarget(void);

		/** Releases the framebuffer object owned by this target. */
		~TextureRenderTarget(void) override;

		/** Copy construction is disabled because this object owns an OpenGL framebuffer.
		 * @param other Target that would otherwise be copied
		 */
		TextureRenderTarget(const TextureRenderTarget& other) = delete;

		/** Copy assignment is disabled because this object owns an OpenGL framebuffer.
		 * @param other Target whose state would otherwise be assigned
		 * @return Reference to this target (assignment is unavailable)
		 */
		TextureRenderTarget& operator=(const TextureRenderTarget& other) = delete;

		/** Attaches an existing texture to this target.
		 * @param a_texture OpenGL texture identifier to attach
		 * @param a_size Texture dimensions in pixels
		 * @return True if the framebuffer is complete after attachment
		 */
		bool attach_texture(const GLuint a_texture, const glm::uvec2& a_size);

		/** Deletes the framebuffer and clears the attachment state. */
		void remove(void);

		/** Returns the framebuffer identifier.
		 * @return OpenGL framebuffer identifier
		 */
		GLuint id(void) const override;

		/** Returns the attached texture identifier.
		 * @return OpenGL texture identifier
		 */
		GLuint texture(void) const override;

		/** Returns the target dimensions.
		 * @return Constant reference to width and height in pixels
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
