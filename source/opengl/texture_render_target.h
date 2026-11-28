// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TEXTURE_RENDER_TARGET_H
#define TEXTURE_RENDER_TARGET_H

#include "render_target.h"

class TextureRenderTarget : public RenderTarget
{
	private:
		GLuint m_framebuffer_id;
		GLuint m_texture_id;
		glm::uvec2 m_size;

	public:
		TextureRenderTarget(void);
		~TextureRenderTarget(void) override;
		TextureRenderTarget(const TextureRenderTarget&) = delete;
		TextureRenderTarget& operator=(const TextureRenderTarget&) = delete;

		bool attach_texture(const GLuint texture, const glm::uvec2& size);
		void remove(void);
		GLuint id(void) const override;
		GLuint texture(void) const override;
		const glm::uvec2& size(void) const override;
		void bind(const GLenum mode) const override;
		void unbind(const GLenum mode) const override;
};

#endif
