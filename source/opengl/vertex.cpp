// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "vertex.h"

Vertex::Vertex(void) :
	m_position(),
	m_normal(),
	m_color(),
	m_tex_uv()
{
}

Vertex::Vertex(const glm::vec3& position,
               const glm::vec3& normal,
               const glm::vec4& color,
               const glm::vec2& tex_uv) :
	m_position(position),
	m_normal(normal),
	m_color(color),
	m_tex_uv(tex_uv)
{
}

Vertex::Vertex(const Vertex& other) :
	m_position(other.m_position),
	m_normal(other.m_normal),
	m_color(other.m_color),
	m_tex_uv(other.m_tex_uv)
{
}

Vertex& Vertex::operator=(const Vertex& other)
{
	m_position = other.m_position;
	m_normal = other.m_normal;
	m_color = other.m_color;
	m_tex_uv = other.m_tex_uv;
	return *this;
}

const GLfloat* Vertex::data(void) const
{
	return &m_position.x;
}

const glm::vec3& Vertex::position(void) const
{
	return m_position;
}

const glm::vec3& Vertex::normal(void) const
{
	return m_normal;
}

const glm::vec4& Vertex::color(void) const
{
	return m_color;
}

const glm::vec2& Vertex::tex(void) const
{
	return m_tex_uv;
}
