// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "render_target.h"
#include <GL/gl.h>
#include <glm/glm.hpp>

class Framebuffer : public RenderTarget
{
	private:
		GLuint m_framebuffer_id;
		GLuint m_texture_id;
		GLuint m_depthbuffer_id;
		glm::uvec2 m_size;

	public:
		Framebuffer(void);
		~Framebuffer(void) override;
		Framebuffer(const Framebuffer&) = delete;
		Framebuffer& operator=(const Framebuffer&) = delete;

		void init(const glm::uvec2& size);
		void remove(void);
		GLuint id(void) const override;
		GLuint texture(void) const override;
		const glm::uvec2& size(void) const override;
		void bind(const GLenum mode) const override;
		void unbind(const GLenum mode) const override;
};

#endif
