// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "projection.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <glm/gtc/type_ptr.hpp>

static const glm::vec4 color_none(0.0f, 0.0f, 0.0f, 0.0f);
static const float radius = 10.0f;      // minimum distance to screen

Projection::Projection(void) :
	m_projection(PROJECTION_FLAT),
	m_tiling(TILE_MONO),
	m_angle(glm::pi<float>()),
	m_zoom(0.0f),
	m_aspect(1.0f),
	m_details(32),
	m_stretch(false),
	m_switch_eyes(false),
	m_mono(false)
{
}

void Projection::set_projection(const video_projection_t p)
{
	m_projection = p;
}

void Projection::set_tiling(const video_tiling_t t)
{
	m_tiling = t;
}

void Projection::set_angle(const float a)
{
	m_angle = a;
}

void Projection::set_zoom(const float z)
{
	m_zoom = z;
}

void Projection::set_aspect(const float a)
{
	m_aspect = a;
}

void Projection::set_stretch(const bool s)
{
	m_stretch = s;
}

void Projection::set_switch_eyes(const bool e)
{
	m_switch_eyes = e;
}

void Projection::set_mono(const bool m)
{
	m_mono = m;
}

Projection::video_projection_t Projection::projection(void) const
{
	return m_projection;
}

Projection::video_tiling_t Projection::tiling(void) const
{
	return m_tiling;
}

float Projection::angle(void) const
{
	return m_angle;
}

float Projection::zoom(void) const
{
	return m_zoom;
}

bool Projection::stretch(void) const
{
	return m_stretch;
}

bool Projection::follow_hmd(void) const
{
	return (m_projection == PROJECTION_SPHERE) ||
	       (m_projection == PROJECTION_FISHEYE) ||
	       (m_projection == PROJECTION_CUBE_MAP);
}

bool Projection::switch_eyes(void) const
{
	return m_switch_eyes;
}

bool Projection::mono(void) const
{
	return m_mono;
}

void Projection::map_cursor(glm::vec2& mouse) const
{
	switch (m_tiling)
	{
		case TILE_MONO:
		case TILE_CUBE_MAP_MONO:
			break;
		case TILE_LEFT_RIGHT:
		case TILE_CUBE_MAP_STEREO:

			if (mouse.x >= 0.5f)
			{
				mouse.x -= 0.5f;
			}
			break;
		case TILE_TOP_BOTTOM:

			if (mouse.y >= 0.5f)
			{
				mouse.y -= 0.5f;
			}
			break;
		default:
			break;
	}
}

glm::vec2 Projection::unit_scale(void) const
{
	switch (projection())
	{
		case Projection::PROJECTION_FLAT:
			/* height of 1, distance 1, scale for 1 degree viewing angle */
			return glm::vec2(1.0f / atanf(0.5f * m_aspect), m_aspect / atanf(0.5f));
		case Projection::PROJECTION_CYLINDER:
			/* scale to 1 degree viewing angle */
			return glm::vec2(1.0f / m_angle, m_aspect / m_angle);
		case Projection::PROJECTION_SPHERE:
			return glm::vec2(1.0f / m_angle, 1.0f / glm::pi<float>());
		case Projection::PROJECTION_CUBE_MAP:
			return glm::vec2(2.0f / (3.0f * glm::pi<float>()), 2.0f / (3.0f * glm::pi<float>()));
		case Projection::PROJECTION_FISHEYE:
			return glm::vec2(1.0f / m_angle, 1.0f / m_angle);
		default:
			throw std::runtime_error("invalid projection");
	}
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_flat(void) const
{
	const float aspect = (m_stretch ? 1.0f : 0.5f) * m_aspect;
	const float screen_distance = radius + m_zoom;
	const float d2r = glm::pi<float>() / 180.0f;
	const float angle_x = std::min(std::max(0.25f * m_angle, 5.0f * d2r), 85.0f * d2r);
	const float x = tanf(angle_x) * radius;
	const float y = x / aspect;

	// 0---2
	// | //|
	// |// |
	// 1---3
	const std::vector<Vertex> vertdata =
	{
		Vertex(glm::vec3(-x,  y, -screen_distance), glm::vec3(0.0f, 0.0f, 1.0f), color_none, glm::vec2(0.0f, 0.0f)),
		Vertex(glm::vec3(-x, -y, -screen_distance), glm::vec3(0.0f, 0.0f, 1.0f), color_none, glm::vec2(0.0f, 1.0f)),
		Vertex(glm::vec3( x,  y, -screen_distance), glm::vec3(0.0f, 0.0f, 1.0f), color_none, glm::vec2(1.0f, 0.0f)),
		Vertex(glm::vec3( x, -y, -screen_distance), glm::vec3(0.0f, 0.0f, 1.0f), color_none, glm::vec2(1.0f, 1.0f))
	};

	const std::vector<GLuint> indices = {
		0, 1, 2,
		1, 3, 2
	};

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_cylinder(void) const
{
	const float aspect = (m_stretch ? 1.0f : 0.5f) * m_aspect;
	const float height = m_angle * radius / aspect;

	std::vector<Vertex> vertdata;

	for (size_t column = 0; column <= m_details; column++)
	{
		const float t = (static_cast<float>(column) / static_cast<float>(m_details));
		const float c = t - 0.5f;
		const float x = sinf(c * m_angle) * radius;
		const float y = height / 2;
		const float z = cosf(c * m_angle) * radius;

		vertdata.push_back(Vertex(glm::vec3(x,  y, -z - m_zoom), glm::vec3(-x, 0.0f, z), color_none, glm::vec2(t, 0)));
		vertdata.push_back(Vertex(glm::vec3(x, -y, -z - m_zoom), glm::vec3(-x, 0.0f, z), color_none, glm::vec2(t, 1)));
	}

	std::vector<GLuint> indices;
	for (size_t column = 0; column < m_details; column++)
	{
		// .   3_____n
		// 1  /|  _/ |  __m
		// | / |_/   |_/  |
		// |/  4_____n    |
		// 2              m
		indices.push_back(static_cast<GLuint>((column + 0) * 2 + 0));
		indices.push_back(static_cast<GLuint>((column + 0) * 2 + 1));
		indices.push_back(static_cast<GLuint>((column + 1) * 2 + 0));
		indices.push_back(static_cast<GLuint>((column + 0) * 2 + 1));
		indices.push_back(static_cast<GLuint>((column + 1) * 2 + 1));
		indices.push_back(static_cast<GLuint>((column + 1) * 2 + 0));
	}

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_sphere(void) const
{
	std::vector<Vertex> vertdata;

	for (size_t column = 0; column <= m_details; column++)
	{
		for (size_t row = 0; row <= m_details; row++)
		{
			const float tx = static_cast<float>(column) / static_cast<float>(m_details);
			const float ty = static_cast<float>(row) / static_cast<float>(m_details);
			const float cx = (tx - 0.5f);
			const float y_sin = sinf(ty * glm::pi<float>());                       // distance from vertical middle axis
			const float y_cos = cosf(ty * glm::pi<float>());                       // height from horizontal plane
			const float x = y_sin * sinf(cx * m_angle) * radius;
			const float y = y_cos * radius;
			const float z = y_sin * cosf(cx * m_angle) * radius;     // z-position of vertices (front/back)

			vertdata.push_back(Vertex(glm::vec3(x, y, -z - m_zoom), glm::vec3(-x, -y, z), color_none, glm::vec2(tx, ty)));
		}
	}

	std::vector<GLuint> indices;
	for (size_t column = 0; column < m_details; column++)
	{
		for (size_t row = 0; row < m_details; row++)
		{
			// 0---2
			// | //|
			// |// |
			// 1---3
			indices.push_back(static_cast<GLuint>((column + 0) * (m_details + 1) + row + 0));
			indices.push_back(static_cast<GLuint>((column + 0) * (m_details + 1) + row + 1));
			indices.push_back(static_cast<GLuint>((column + 1) * (m_details + 1) + row + 0));
			indices.push_back(static_cast<GLuint>((column + 0) * (m_details + 1) + row + 1));
			indices.push_back(static_cast<GLuint>((column + 1) * (m_details + 1) + row + 1));
			indices.push_back(static_cast<GLuint>((column + 1) * (m_details + 1) + row + 0));
		}
	}

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_fisheye(void) const
{
	const float eps = std::numeric_limits<float>::epsilon();
	const float focus = 2 * sinf(0.25f * m_angle);

	// define vertices for fisheye projection
	std::vector<Vertex> vertdata;

	for (size_t column = 0; column <= m_details; column++)
	{
		for (size_t row = 0; row <= m_details; row++)
		{
			// texture coordinates in [0, 1] range
			const float tx = static_cast<float>(column) / static_cast<float>(m_details);
			const float ty = static_cast<float>(row) / static_cast<float>(m_details);

			// projection image coordinates from image center in [-0.5, 0.5] range
			const float cx = tx - 0.5f;
			const float cy = ty - 0.5f;

			// note: projection angles from image center
			// r = 2 * f * sin(theta/2)
			// f = r / (2 * sin(theta/2))
			// . = 0.5 / (2 * sin(theta_max/2)))
			// . = 1 / (4 * sin(theta_max/2)))
			// theta = 2 * arcsin(r / (2*f))
			// .     = 2 * arcsin(r / (2*(1 / (4 * sin(theta_max/2)))))
			// .     = 2 * arcsin(r / (2 / (4 * sin(theta_max/2))))
			// .     = 2 * arcsin(r / (1 / (2 * sin(theta_max/2))))
			// .     = 2 * arcsin(r * 2 * sin(theta_max/2))
			//
			// x: left-right
			// y: up-down
			// z: forward-backward

			/* distances from image center at (0, 0, -radius) */
			const float cr = sqrtf(cx * cx + cy * cy); /* distance from texture center */
			const float angle_max = 2 * asinf(std::min(cr * focus, 1.0f));
			const float r = sinf(angle_max) * radius;
			const float z = cosf(angle_max) * radius;

			// cos(azi) = dx / dr
			// cos(azi) = x / r    ==>   x = r * cos(azi) = r * dx /dr
			// negative sign for right handed coordinate system
			const float x = ((cr < eps) ? 0.0f : (r * cx / cr));
			const float y = ((cr < eps) ? 0.0f : (-r * cy / cr));

			vertdata.push_back(Vertex(glm::vec3(x, y, -z - m_zoom), glm::vec3(-x / radius, -y / radius, z / radius), color_none, glm::vec2(tx, ty)));
		}
	}

	// define indices of triangles for fisheye projection
	std::vector<GLuint> indices;
	for (size_t column = 0; column < m_details; column++)
	{
		for (size_t row = 0; row < m_details; row++)
		{
			// 0---2
			// | //|
			// |// |
			// 1---3
			indices.push_back(static_cast<GLuint>(((column + 0) * (m_details + 1) + row) + 0));
			indices.push_back(static_cast<GLuint>(((column + 0) * (m_details + 1) + row) + 1));
			indices.push_back(static_cast<GLuint>(((column + 1) * (m_details + 1) + row) + 0));
			indices.push_back(static_cast<GLuint>(((column + 0) * (m_details + 1) + row) + 1));
			indices.push_back(static_cast<GLuint>(((column + 1) * (m_details + 1) + row) + 1));
			indices.push_back(static_cast<GLuint>(((column + 1) * (m_details + 1) + row) + 0));
		}
	}

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_cubemap_mono(void) const
{
	const float frac03 = 0.0f;
	const float frac13 = 1.0f / 3.0f;
	const float frac23 = 2.0f / 3.0f;
	const float frac33 = 1.0f;
	const float norm = 1.0f / sqrtf(3.0f);

	const std::vector<Vertex> vertdata =
	{
		// texture points
		// 00 - 04 - 08 - 12
		// | l  |  f  | r  |
		// 01 - 05 - 09 - 13
		// 02 - 06 - 10 - 14
		// | b  | bck | t  |
		// 03 - 07 - 11 - 15

		Vertex(glm::vec3(-radius,  radius,  radius), glm::vec3( norm, -norm, -norm), color_none, glm::vec2(frac03, 0.0f)),
		Vertex(glm::vec3(-radius, -radius,  radius), glm::vec3( norm,  norm, -norm), color_none, glm::vec2(frac03, 0.5f)),
		Vertex(glm::vec3( radius, -radius, -radius), glm::vec3(-norm,  norm,  norm), color_none, glm::vec2(frac03, 0.5f)),
		Vertex(glm::vec3(-radius, -radius, -radius), glm::vec3( norm,  norm,  norm), color_none, glm::vec2(frac03, 1.0f)),

		Vertex(glm::vec3(-radius,  radius, -radius), glm::vec3( norm, -norm,  norm), color_none, glm::vec2(frac13, 0.0f)),
		Vertex(glm::vec3(-radius, -radius, -radius), glm::vec3( norm,  norm,  norm), color_none, glm::vec2(frac13, 0.5f)),
		Vertex(glm::vec3( radius, -radius,  radius), glm::vec3(-norm,  norm, -norm), color_none, glm::vec2(frac13, 0.5f)),
		Vertex(glm::vec3(-radius, -radius,  radius), glm::vec3( norm,  norm, -norm), color_none, glm::vec2(frac13, 1.0f)),

		Vertex(glm::vec3( radius,  radius, -radius), glm::vec3(-norm, -norm,  norm), color_none, glm::vec2(frac23, 0.0f)),
		Vertex(glm::vec3( radius, -radius, -radius), glm::vec3(-norm,  norm,  norm), color_none, glm::vec2(frac23, 0.5f)),
		Vertex(glm::vec3( radius,  radius,  radius), glm::vec3(-norm, -norm, -norm), color_none, glm::vec2(frac23, 0.5f)),
		Vertex(glm::vec3(-radius,  radius,  radius), glm::vec3( norm, -norm, -norm), color_none, glm::vec2(frac23, 1.0f)),

		Vertex(glm::vec3( radius,  radius,  radius), glm::vec3(-norm, -norm, -norm), color_none, glm::vec2(frac33, 0.0f)),
		Vertex(glm::vec3( radius, -radius,  radius), glm::vec3(-norm,  norm, -norm), color_none, glm::vec2(frac33, 0.5f)),
		Vertex(glm::vec3( radius,  radius, -radius), glm::vec3(-norm, -norm,  norm), color_none, glm::vec2(frac33, 0.5f)),
		Vertex(glm::vec3(-radius,  radius, -radius), glm::vec3( norm, -norm,  norm), color_none, glm::vec2(frac33, 1.0f))
	};

	const std::vector<GLuint> indices = {
		0, 1, 4,
		1, 5, 4,
		4, 5, 8,
		5, 9, 8,
		8, 9, 12,
		9, 13, 12,
		2, 3, 6,
		3, 7, 6,
		6, 7, 10,
		7, 11, 10,
		10, 11, 14,
		11, 15, 14
	};

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection_cubemap_stereo(void) const
{
	const float frac03 = 0.0f;
	const float frac13 = 1.0f / 3.0f;
	const float frac23 = 2.0f / 3.0f;
	const float frac33 = 1.0f;
	const float norm = 1.0f / sqrtf(3.0f);

	const std::vector<Vertex> vertdata =
	{
		// texture points
		// 00 - 04 08 - 12
		// |  r  | |  t  |
		// 01 - 05 09 - 13
		// |  f  | | bck |
		// 02 - 06 10 - 14
		// |  l  | |  b  |
		// 03 - 07 11 - 15

		Vertex(glm::vec3( radius,  radius,  radius), glm::vec3(-norm, -norm, -norm), color_none, glm::vec2(0.0f, frac03)),
		Vertex(glm::vec3( radius,  radius, -radius), glm::vec3(-norm, -norm,  norm), color_none, glm::vec2(0.0f, frac13)),
		Vertex(glm::vec3(-radius,  radius, -radius), glm::vec3( norm, -norm,  norm), color_none, glm::vec2(0.0f, frac23)),
		Vertex(glm::vec3(-radius,  radius,  radius), glm::vec3( norm, -norm, -norm), color_none, glm::vec2(0.0f, frac33)),

		Vertex(glm::vec3( radius, -radius,  radius), glm::vec3(-norm,  norm, -norm), color_none, glm::vec2(0.5f, frac03)),
		Vertex(glm::vec3( radius, -radius, -radius), glm::vec3(-norm,  norm,  norm), color_none, glm::vec2(0.5f, frac13)),
		Vertex(glm::vec3(-radius, -radius, -radius), glm::vec3( norm,  norm,  norm), color_none, glm::vec2(0.5f, frac23)),
		Vertex(glm::vec3(-radius, -radius,  radius), glm::vec3( norm,  norm, -norm), color_none, glm::vec2(0.5f, frac33)),

		Vertex(glm::vec3( radius,  radius, -radius), glm::vec3(-norm, -norm,  norm), color_none, glm::vec2(0.5f, frac03)),
		Vertex(glm::vec3( radius,  radius,  radius), glm::vec3(-norm, -norm, -norm), color_none, glm::vec2(0.5f, frac13)),
		Vertex(glm::vec3( radius, -radius,  radius), glm::vec3(-norm,  norm, -norm), color_none, glm::vec2(0.5f, frac23)),
		Vertex(glm::vec3( radius, -radius, -radius), glm::vec3(-norm,  norm,  norm), color_none, glm::vec2(0.5f, frac33)),

		Vertex(glm::vec3(-radius,  radius, -radius), glm::vec3( norm, -norm,  norm), color_none, glm::vec2(1.0f, frac03)),
		Vertex(glm::vec3(-radius,  radius,  radius), glm::vec3( norm, -norm, -norm), color_none, glm::vec2(1.0f, frac13)),
		Vertex(glm::vec3(-radius, -radius,  radius), glm::vec3( norm,  norm, -norm), color_none, glm::vec2(1.0f, frac23)),
		Vertex(glm::vec3(-radius, -radius, -radius), glm::vec3( norm,  norm,  norm), color_none, glm::vec2(1.0f, frac33)),
	};

	const std::vector<GLuint> indices = {
		0, 1, 4,
		1, 5, 4,
		1, 2, 5,
		2, 6, 5,
		2, 3, 6,
		3, 7, 6,
		8, 9, 12,
		9, 13, 12,
		9, 10, 13,
		10, 14, 13,
		10, 11, 14,
		11, 15, 14
	};

	return std::pair<std::vector<Vertex>, std::vector<GLuint> >(vertdata, indices);
}

std::pair<std::vector<Vertex>, std::vector<GLuint> > Projection::setup_projection(void) const
{
	std::pair<std::vector<Vertex>, std::vector<GLuint> > vertdata;

	switch (projection())
	{
		case Projection::PROJECTION_FLAT:
			vertdata = setup_projection_flat();
			break;
		case Projection::PROJECTION_CYLINDER:
			vertdata = setup_projection_cylinder();
			break;
		case Projection::PROJECTION_SPHERE:
			vertdata = setup_projection_sphere();
			break;
		case Projection::PROJECTION_CUBE_MAP:

			if (tiling() == Projection::TILE_CUBE_MAP_MONO)
			{
				vertdata = setup_projection_cubemap_mono();
			}
			else if (tiling() == Projection::TILE_CUBE_MAP_STEREO)
			{
				vertdata = setup_projection_cubemap_stereo();
			}
			break;
		case Projection::PROJECTION_FISHEYE:
			vertdata = setup_projection_fisheye();
			break;
		default:
			throw std::runtime_error("invalid projection");
	}
	return vertdata;
}
