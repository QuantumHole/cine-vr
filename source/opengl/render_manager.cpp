// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "render_manager.h"
#include "shader_set.h"
#include "texture.h"
#include "opengl/gl_context.h"
#include "vertex.h"

#include <GL/gl.h>
#include <map>
#include <stdexcept>
#include <algorithm>
#include <memory>

RenderManager* RenderManager::m_instance = nullptr;

RenderManager::RenderManager(void) :
	m_shapes(),
	m_textures(),
	m_shaders(),
	m_renderables(),
	m_next_texture_id(1)
{
}

RenderManager& RenderManager::instance(void)
{
	if (m_instance == nullptr)
	{
		m_instance = new RenderManager();
	}
	return *m_instance;
}

void RenderManager::destroy(const GLContext& context)
{
	if (m_instance != nullptr)
	{
		context.make_current();
		m_instance->clear();
		delete m_instance;
		m_instance = nullptr;
	}
}
size_t RenderManager::create_shape_set(void)
{
	m_shapes.push_back(std::unique_ptr<ShapeSet>(new ShapeSet()));
	return m_shapes.size() - 1;
}

ShapeSet& RenderManager::shape_set(const size_t id)
{
	if ((id >= m_shapes.size()) || !m_shapes[id])
	{
		throw std::runtime_error("invalid shape set");
	}
	return *m_shapes[id];
}

size_t RenderManager::upload_shape_set(const std::vector<ShapeData>& shapes)
{
	const size_t set = create_shape_set();

	for (const ShapeData& shape : shapes)
	{
		add_shape(set, shape.vertices, shape.indices, 1, shape.type);
	}
	return set;
}

size_t RenderManager::add_shape(const size_t set,
                                const std::vector<Vertex>& vertices,
                                const std::vector<GLuint>& indices,
                                const size_t instances,
                                const GLenum type)
{
	return m_shapes.at(set)->add(vertices, indices, type, instances);
}

size_t RenderManager::add_texture(const std::vector<uint8_t>& data,
                                  const glm::uvec2& size,
                                  const GLenum format,
                                  const GLuint slot)
{
	std::unique_ptr<Texture> t(new Texture());

	t->init_data(data, size, format, slot);
	const size_t id = m_next_texture_id++;
	m_textures.insert(std::make_pair(id, std::move(t)));
	return id;
}

size_t RenderManager::create_texture(void)
{
	const size_t id = m_next_texture_id++;

	m_textures.insert(std::make_pair(id, std::unique_ptr<Texture>(new Texture())));
	return id;
}

Texture& RenderManager::texture(const size_t id)
{
	std::map<size_t, std::unique_ptr<Texture> >::iterator iter = m_textures.find(id);

	if (iter == m_textures.end())
	{
		throw std::runtime_error("invalid texture ID");
	}
	return *iter->second;
}

const Texture& RenderManager::texture(const size_t id) const
{
	std::map<size_t, std::unique_ptr<Texture> >::const_iterator iter = m_textures.find(id);

	if (iter == m_textures.end())
	{
		throw std::runtime_error("invalid texture ID");
	}
	return *iter->second;
}

size_t RenderManager::add_shaders(const std::string& file_vertex,
                                  const std::string& file_fragment,
                                  const std::string& file_geometry)
{
	std::unique_ptr<ShaderSet> s(new ShaderSet());

	s->load_shaders(file_vertex, file_fragment, file_geometry);
	s->set_uniform("render_transform", glm::mat4(1.0f));
	s->set_uniform("render_opacity", 1.0f);
	const size_t id = s->id();
	m_shaders[id] = std::move(s);
	return id;
}

size_t RenderManager::add_shader_compute(const std::string& file_compute)
{
	std::unique_ptr<ShaderSet> s(new ShaderSet());

	s->load_compute_shader(file_compute);
	const size_t id = s->id();
	m_shaders[id] = std::move(s);
	return id;
}

const ShaderSet& RenderManager::shader(const size_t id) const
{
	std::map<size_t, std::unique_ptr<ShaderSet> >::const_iterator iter = m_shaders.find(id);

	if (iter == m_shaders.end())
	{
		throw std::runtime_error("invalid shader ID");
	}
	return *(iter->second);
}

ShaderSet& RenderManager::shader(const size_t id)
{
	std::map<size_t, std::unique_ptr<ShaderSet> >::iterator iter = m_shaders.find(id);

	if (iter == m_shaders.end())
	{
		throw std::runtime_error("invalid shader ID");
	}
	return *(iter->second);
}

size_t RenderManager::create_compound(const size_t shape_id,
                                      const std::vector<size_t>& textures,
                                      const size_t shader_id)
{
	return create_shape_set_renderable(shape_id, textures, shader_id);
}

size_t RenderManager::create_shape_set_renderable(const size_t shape_set_id,
                                                  const std::vector<size_t>& textures,
                                                  const size_t shader_id,
                                                  const bool draw_all)
{
	if ((shape_set_id >= m_shapes.size()) || (m_shapes[shape_set_id] == nullptr))
	{
		throw std::runtime_error("invalid shape set");
	}

	if (m_shaders.find(shader_id) == m_shaders.end())
	{
		throw std::runtime_error("invalid shader ID");
	}
	for (size_t texture_id : textures)
	{
		if (m_textures.find(texture_id) == m_textures.end())
		{
			throw std::runtime_error("invalid texture ID");
		}
	}
	renderable_t renderable = {false, true, false, draw_all, shape_set_id, textures, std::vector<size_t>(), shader_id};
	const size_t id = m_renderables.size();
	m_renderables.push_back(renderable);
	return id;
}

size_t RenderManager::create_shape_renderable(const std::vector<Vertex>& vertices,
                                              const std::vector<GLuint>& indices,
                                              const std::vector<size_t>& textures,
                                              const size_t shader_id,
                                              const size_t instances,
                                              const GLenum type,
                                              const bool draw_all)
{
	if (m_shaders.find(shader_id) == m_shaders.end())
	{
		throw std::runtime_error("invalid shader ID");
	}
	for (size_t texture_id : textures)
	{
		if (m_textures.find(texture_id) == m_textures.end())
		{
			throw std::runtime_error("invalid texture ID");
		}
	}
	const size_t shape_set_id = create_shape_set();
	add_shape(shape_set_id, vertices, indices, instances, type);
	return create_shape_set_renderable(shape_set_id, textures, shader_id, draw_all);
}

size_t RenderManager::create_group(const std::vector<size_t>& children, const bool draw_all)
{
	for (std::vector<size_t>::const_iterator child_iter = children.begin(); child_iter != children.end(); ++child_iter)
	{
		const size_t child = *child_iter;

		if ((child >= m_renderables.size()) || m_renderables[child].deleted)
		{
			throw std::runtime_error("invalid child renderable ID");
		}

		if (is_referenced_by_group(child) ||
		    (std::find(children.begin(), child_iter, child) != child_iter))
		{
			throw std::runtime_error("renderable already has a parent group");
		}
	}
	renderable_t group = {true, true, false, draw_all, 0, std::vector<size_t>(), children, 0};
	const size_t id = m_renderables.size();
	m_renderables.push_back(group);
	return id;
}

bool RenderManager::is_referenced_by_group(const size_t id) const
{
	for (const renderable_t& renderable : m_renderables)
	{
		if (!renderable.deleted && renderable.is_group &&
		    (std::find(renderable.children.begin(), renderable.children.end(), id) != renderable.children.end()))
		{
			return true;
		}
	}
	return false;
}

void RenderManager::delete_compound(const size_t id)
{
	delete_renderable(id);
}

void RenderManager::delete_renderable(const size_t id)
{
	if ((id >= m_renderables.size()) || m_renderables[id].deleted)
	{
		throw std::runtime_error("invalid renderable ID");
	}

	if (is_referenced_by_group(id))
	{
		throw std::runtime_error("renderable is still used by a group");
	}
	renderable_t& renderable = m_renderables[id];
	renderable.active = false;
	renderable.deleted = true;
}

void RenderManager::enable(const size_t compound_id, const bool active)
{
	if ((compound_id >= m_renderables.size()) || m_renderables[compound_id].deleted)
	{
		throw std::runtime_error("invalid renderable ID");
	}
	m_renderables[compound_id].active = active;
}

void RenderManager::set_textures(const size_t id, const std::vector<size_t>& textures)
{
	if ((id >= m_renderables.size()) || m_renderables[id].deleted || m_renderables[id].is_group)
	{
		throw std::runtime_error("invalid renderable ID");
	}
	for (size_t texture_id : textures)
	{
		if (m_textures.find(texture_id) == m_textures.end())
		{
			throw std::runtime_error("invalid texture ID");
		}
	}
	m_renderables[id].textures = textures;
}

void RenderManager::set_transform(const size_t set,
                                  const size_t index,
                                  const glm::mat4& matrix,
                                  const size_t a_instance)
{
	if ((set >= m_shapes.size()) || (m_shapes[set] == nullptr))
	{
		throw std::runtime_error("invalid shape set");
	}

	m_shapes[set]->set_transform(index, matrix, a_instance);
}

void RenderManager::set_shape_set_transform(const size_t set, const glm::mat4& matrix)
{
	if ((set >= m_shapes.size()) || (m_shapes[set] == nullptr))
	{
		throw std::runtime_error("invalid shape set");
	}
	m_shapes[set]->set_transform(matrix);
}

void RenderManager::clear(void)
{
	m_shapes.clear();
	for (const std::pair<const size_t, std::unique_ptr<Texture> >& texture_entry : m_textures)
	{
		texture_entry.second->remove();
	}
	m_textures.clear();
	m_shaders.clear();
	m_renderables.clear();
}

void RenderManager::draw(void) const
{
	const glm::mat4 transform(1.0f);

	for (size_t id = 0; id < m_renderables.size(); ++id)
	{
		if (!is_referenced_by_group(id) && m_renderables[id].draw_all)
		{
			draw_renderable(id, transform, 1.0f);
		}
	}
}

void RenderManager::draw(const size_t id) const
{
	if ((id >= m_renderables.size()) || m_renderables[id].deleted)
	{
		throw std::runtime_error("invalid renderable ID");
	}
	draw(id, glm::mat4(1.0f), 1.0f);
}

void RenderManager::draw(const size_t id, const glm::mat4& transform, const float opacity) const
{
	if ((id >= m_renderables.size()) || m_renderables[id].deleted)
	{
		throw std::runtime_error("invalid renderable ID");
	}
	draw_renderable(id, transform, std::max(0.0f, std::min(opacity, 1.0f)));
}

void RenderManager::draw_renderable(const size_t id, const glm::mat4& transform, const float opacity) const
{
	const renderable_t& renderable = m_renderables[id];

	if (renderable.deleted || !renderable.active)
	{
		return;
	}

	if (renderable.is_group)
	{
		for (size_t child : renderable.children)
		{
			draw_renderable(child, transform, opacity);
		}
		return;
	}

	if ((renderable.shapeset >= m_shapes.size()) || (m_shapes[renderable.shapeset] == nullptr))
	{
		return;
	}
	std::map<size_t, std::unique_ptr<ShaderSet> >::const_iterator shader_iter = m_shaders.find(renderable.shader);

	if (shader_iter == m_shaders.end())
	{
		return;
	}
	shader_iter->second->activate();
	shader_iter->second->set_uniform("render_transform", transform);
	shader_iter->second->set_uniform("render_opacity", opacity);
	for (size_t texture_id : renderable.textures)
	{
		std::map<size_t, std::unique_ptr<Texture> >::const_iterator texture_iter = m_textures.find(texture_id);

		if (texture_iter == m_textures.end())
		{
			continue;
		}
		texture_iter->second->bind();
	}
	m_shapes[renderable.shapeset]->draw();
	for (size_t texture_id : renderable.textures)
	{
		std::map<size_t, std::unique_ptr<Texture> >::const_iterator texture_iter = m_textures.find(texture_id);

		if (texture_iter != m_textures.end())
		{
			texture_iter->second->unbind();
		}
	}
	shader_iter->second->set_uniform("render_transform", glm::mat4(1.0f));
	shader_iter->second->set_uniform("render_opacity", 1.0f);
	shader_iter->second->deactivate();
}
