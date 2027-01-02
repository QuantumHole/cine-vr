// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#define GL_GLEXT_PROTOTYPES

#include "texture_render_target.h"

TextureRenderTarget::TextureRenderTarget(void) :
	m_framebuffer_id(0),
	m_texture_id(0),
	m_size(0, 0)
{
}

TextureRenderTarget::~TextureRenderTarget(void)
{
	remove();
}

bool TextureRenderTarget::attach_texture(const GLuint a_texture, const glm::uvec2& a_size)
{
	if (m_framebuffer_id == 0)
	{
		glGenFramebuffers(1, &m_framebuffer_id);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer_id);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, a_texture, 0);
	const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		return false;
	}

	m_texture_id = a_texture;
	m_size = a_size;
	return true;
}

void TextureRenderTarget::remove(void)
{
	if (m_framebuffer_id != 0)
	{
		glDeleteFramebuffers(1, &m_framebuffer_id);
		m_framebuffer_id = 0;
	}
	m_texture_id = 0;
	m_size = glm::uvec2(0, 0);
}

GLuint TextureRenderTarget::id(void) const
{
	return m_framebuffer_id;
}

GLuint TextureRenderTarget::texture(void) const
{
	return m_texture_id;
}

const glm::uvec2& TextureRenderTarget::size(void) const
{
	return m_size;
}

void TextureRenderTarget::bind(const GLenum mode) const
{
	glBindFramebuffer(mode, m_framebuffer_id);
}

void TextureRenderTarget::unbind(const GLenum mode) const
{
	glBindFramebuffer(mode, 0);
}
