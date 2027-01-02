// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RENDER_MANAGER_H
#define RENDER_MANAGER_H

#include "opengl/shape_set.h"
#include "opengl/shape_data.h"
#include "opengl/texture.h"
#include "opengl/shader_set.h"

class GLContext;

/** The RenderManager manages rendering all defined objects.
 * It is the single rendering instance for all OpenGL objects.
 */
class RenderManager
{
	private:
		/** Internal description of one drawable object or group. */
		struct renderable_t
		{
			bool is_group = false;             ///< Whether this renderable references child renderables.
			bool active = true;                ///< Whether this renderable is enabled for drawing.
			bool deleted = false;              ///< Whether this handle has been invalidated.
			bool draw_all = false;             ///< Whether all shapes in the shape set should be drawn.
			size_t shapeset = 0;               ///< Shape-set identifier used by this renderable.
			std::vector<size_t> textures = {}; ///< Texture identifiers bound while drawing.
			std::vector<size_t> children = {}; ///< Child renderable identifiers for a group.
			size_t shader = 0;                 ///< Shader-program identifier used to draw this renderable.
		};

		std::vector<std::unique_ptr<ShapeSet> > m_shapes;        ///< Shape sets owned by the manager.
		std::map<size_t, std::unique_ptr<Texture> > m_textures;  ///< Textures indexed by manager identifiers.
		std::map<size_t, std::unique_ptr<ShaderSet> > m_shaders; ///< Shader sets indexed by manager identifiers.
		std::vector<renderable_t> m_renderables;                 ///< Renderable handles and their draw configuration.
		size_t m_next_texture_id;                                ///< Next manager texture identifier to allocate.

		/** Singleton instance, or null before initialization. */
		static RenderManager* m_instance;

		/** Constructs the singleton render manager. */
		explicit RenderManager(void);

		/** Draws a renderable with a transform and opacity.
		 * @param id Renderable identifier
		 * @param transform Transform applied to the renderable
		 * @param opacity Opacity multiplier
		 */
		void draw_renderable(const size_t id, const glm::mat4& transform, const float opacity) const;

		/** Checks whether a renderable is referenced by any group.
		 * @param id Renderable identifier to check
		 * @return True if a group references the renderable
		 */
		bool is_referenced_by_group(const size_t id) const;

	public:
		/** request the instance of this class.
		 * @return reference to the single instance.
		 */
		static RenderManager& instance(void);

		/** Releases the singleton and its GPU resources using the owning context.
		 * @param context OpenGL context that must be current while resources are released
		 */
		static void destroy(const GLContext& context);

		/** create a new shape set.
		 * @return ID of the shape set. This is the index into the ShapeSet vector.
		 */
		size_t create_shape_set(void);

		/** uploads decoded CPU-side shapes into a manager-owned ShapeSet.
		 * @param shapes decoded shape batches.
		 * @return ShapeSet ID.
		 */
		size_t upload_shape_set(const std::vector<ShapeData>& shapes);

		/** retrieves the ShapeSet with the given ID.
		 * @param id ShapeSet ID.
		 * @return reference to the ShapeSet.
		 */
		ShapeSet& shape_set(const size_t id);

		/** create a new shape.
		 * @param set target set index.
		 * @param vertices vertices of the shape.
		 * @param indices definition of triangles from vertices.
		 * @param instances number of instances of this shape.
		 * @param type type of shapes to be constructed from vertices and indices.
		 * @return OpenGL ID of added shape.
		 */
		size_t add_shape(const size_t set,
		                 const std::vector<Vertex>& vertices,
		                 const std::vector<GLuint>& indices,
		                 const size_t instances = 1,
		                 const GLenum type = GL_TRIANGLES);

		/** create a manager-owned texture from pixel data.
		 * @param data image data for texture.
		 * @param size size of the texture in pixels.
		 * @param format texture data format.
		 * @param slot index of texture.
		 * @return OpenGL texture ID.
		 */
		size_t add_texture(const std::vector<uint8_t>& data,
		                   const glm::uvec2& size,
		                   const GLenum format,
		                   const GLuint slot);

		/** create an empty texture.
		 * @return texture ID.
		 */
		size_t create_texture(void);

		/** retrieve texture with given ID.
		 * @param id texture ID.
		 * @return texture.
		 */
		Texture& texture(const size_t id);

		/** retrieve constant texture with given ID.
		 * @param id texture ID.
		 * @return constant texture.
		 */
		const Texture& texture(const size_t id) const;

		/** create a set of vertex, fragment, and (optional) geometry shaders.
		 * @param file_vertex file name of vertex shader.
		 * @param file_fragment file name of fragment shader.
		 * @param file_geometry optional file name of geometry shader.
		 * @return ID of the shader program.
		 */
		size_t add_shaders(const std::string& file_vertex,
		                   const std::string& file_fragment,
		                   const std::string& file_geometry = "");

		/** create compute shader.
		 * @param file_compute file name of compute shader.
		 * @return ID of the shader program.
		 */
		size_t add_shader_compute(const std::string& file_compute);

		/** Gets a constant shader set by its identifier.
		 * @param id Shader program identifier
		 * @return Constant reference to the shader set
		 */
		const ShaderSet& shader(const size_t id) const;

		/** Gets a mutable shader set by its identifier.
		 * @param id Shader program identifier
		 * @return Mutable reference to the shader set
		 */
		ShaderSet& shader(const size_t id);

		/** create compound.
		 * Initially all created compounds are active for rendering.
		 * @param shape_id shape ID.
		 * @param textures vector of texture IDs. Some shaders may render shapes with multiple textures.
		 * @param shader_id shader ID.
		 * @return index of the created compound.
		 */
		size_t create_compound(const size_t shape_id,
		                       const std::vector<size_t>& textures,
		                       const size_t shader_id);

		/** Creates a renderable that draws a manager-owned shape set.
		 * @param shape_set_id Shape-set identifier to draw
		 * @param textures Texture identifiers bound while drawing
		 * @param shader_id Shader-program identifier
		 * @param draw_all Whether to draw all shapes in the set
		 * @return Identifier of the created renderable
		 */
		size_t create_shape_set_renderable(const size_t shape_set_id,
		                                   const std::vector<size_t>& textures,
		                                   const size_t shader_id,
		                                   const bool draw_all = true);

		/** Creates a renderable containing a single shape.
		 * @param vertices Shape vertices
		 * @param indices Shape element indices
		 * @param textures Texture identifiers bound while drawing
		 * @param shader_id Shader-program identifier
		 * @param instances Number of shape instances
		 * @param type OpenGL primitive type
		 * @param draw_all Whether to draw all shapes in its set
		 * @return Identifier of the created renderable
		 */
		size_t create_shape_renderable(const std::vector<Vertex>& vertices,
		                               const std::vector<GLuint>& indices,
		                               const std::vector<size_t>& textures,
		                               const size_t shader_id,
		                               const size_t instances = 1,
		                               const GLenum type = GL_TRIANGLES,
		                               const bool draw_all = true);

		/** Creates a renderable group; child renderables remain independently addressable.
		 * @param children Renderable identifiers to include in the group
		 * @param draw_all Whether all children should be drawn
		 * @return Identifier of the created group
		 */
		size_t create_group(const std::vector<size_t>& children, const bool draw_all = true);

		/** set activation state of compound.
		 * @param compound_id compound ID.
		 * @param active activation flag.
		 */
		void enable(const size_t compound_id,
		            const bool active);
		/** Replaces the texture bindings for a renderable.
		 * @param id Renderable identifier
		 * @param textures Texture identifiers to bind while drawing
		 */
		void set_textures(const size_t id, const std::vector<size_t>& textures);

		/** invalidate a renderable handle; manager-owned resources remain available.
		 * @param id renderable ID.
		 */
		void delete_compound(const size_t id);
		/** Invalidates a renderable handle while retaining manager-owned resources.
		 * @param id Renderable identifier to invalidate
		 */
		void delete_renderable(const size_t id);

		/** set the transformation matrix for an instance of an object.
		 * @param set shape set index.
		 * @param index shape index in shape set.
		 * @param matrix transformation matrix.
		 * @param a_instance instance ID.
		 */
		void set_transform(const size_t set,
		                   const size_t index,
		                   const glm::mat4& matrix,
		                   const size_t a_instance = 0);
		/** Sets the transform applied to every shape in a shape set.
		 * @param set Shape-set identifier
		 * @param matrix Transform matrix to apply
		 */
		void set_shape_set_transform(const size_t set, const glm::mat4& matrix);

		/** Releases all manager-owned OpenGL resources while the context is current. */
		void clear(void);

		/** Draws all active renderables. */
		void draw(void) const;

		/** Draws one renderable with its configured transform.
		 * @param id Renderable identifier
		 */
		void draw(const size_t id) const;

		/** Draws one renderable using an additional transform and opacity.
		 * @param id Renderable identifier
		 * @param transform Additional transform matrix
		 * @param opacity Opacity multiplier
		 */
		void draw(const size_t id, const glm::mat4& transform, const float opacity = 1.0f) const;
};

#endif
