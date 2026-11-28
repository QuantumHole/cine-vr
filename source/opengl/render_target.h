// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RENDER_TARGET_H
#define RENDER_TARGET_H

#include <GL/gl.h>
#include <glm/glm.hpp>

class RenderTarget
{
	public:
		virtual ~RenderTarget(void);
		virtual GLuint id(void) const = 0;
		virtual GLuint texture(void) const = 0;
		virtual const glm::uvec2& size(void) const = 0;
		virtual void bind(const GLenum mode) const = 0;
		virtual void unbind(const GLenum mode) const = 0;
};

#endif
