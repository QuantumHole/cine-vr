// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHADER_H
#define SHADER_H

#include <GL/gl.h>
#include <glm/gtc/type_ptr.hpp>

#include <string>
#include <set>

/** Owns an OpenGL shader program and provides uniform and reflection helpers. */
class ShaderSet
{
	private:
		size_t m_program_id;  ///< OpenGL program identifier.
		float m_glsl_version; ///< GLSL version detected in the current context.

		/** Detects the GLSL version supported by the current context.
		 * @return GLSL version number
		 */
		float get_glsl_version(void) const;

		/** Checks and reports a shader-program log.
		 * @param program OpenGL program identifier
		 * @param operation Description of the operation being checked
		 */
		void check_program_log(const size_t program, const std::string& operation) const;

		/** Checks and reports a shader compilation log.
		 * @param shader OpenGL shader identifier
		 * @param operation Description of the operation being checked
		 */
		void check_shader_log(const size_t shader, const std::string& operation) const;

		/** Checks for an OpenGL error associated with an operation.
		 * @param operation Description of the operation being checked
		 */
		void check_error(const std::string& operation) const;

		/** Loads and compiles a shader from a file.
		 * @param fname Shader source filename
		 * @param shaderType OpenGL shader type
		 * @return Compiled OpenGL shader identifier
		 */
		size_t load_shader_from_file(const std::string& fname, const GLenum shaderType) const;

		/** Compiles a shader from source text.
		 * @param shaderType OpenGL shader type
		 * @param shaderSource Null-terminated shader source
		 * @return Compiled OpenGL shader identifier
		 */
		unsigned int compile_shader(unsigned int shaderType, const char* shaderSource);

	public:
		/** Constructs an empty shader program wrapper. */
		explicit ShaderSet(void);

		/** Deletes the owned OpenGL shader program. */
		~ShaderSet(void);

		/** Loads and links vertex and fragment shaders with an optional geometry shader.
		 * @param file_vertex Vertex shader source filename
		 * @param file_fragment Fragment shader source filename
		 * @param file_geometry Optional geometry shader source filename
		 * @return OpenGL program identifier
		 */
		size_t load_shaders(const std::string& file_vertex, const std::string& file_fragment, const std::string& file_geometry = "");

		/** Loads and links a compute shader.
		 * @param file_compute Compute shader source filename
		 * @return OpenGL program identifier
		 */
		size_t load_compute_shader(const std::string& file_compute);

		/** Makes this shader program active in the current OpenGL context. */
		void activate(void) const;

		/** Deactivates this shader program in the current OpenGL context. */
		void deactivate(void) const;

		/** Lists active uniform names in the linked program.
		 * @return Set of active uniform names
		 */
		std::set<std::string> get_uniforms(void) const;

		/** Lists active vertex attribute names in the linked program.
		 * @return Set of active attribute names
		 */
		std::set<std::string> get_attributes(void) const;

		/** Returns the OpenGL program identifier.
		 * @return Program identifier
		 */
		size_t id(void) const;

		/** Looks up the location of a uniform or attribute.
		 * @param name Uniform or attribute name
		 * @return OpenGL location, or -1 if it is not active
		 */
		GLint get_location(const std::string& name) const;

		/** Sets an integer uniform.
		 * @param name Uniform name
		 * @param val Integer value
		 */
		void set_uniform(const std::string& name, const int val) const;

		/** Sets a single-precision floating-point uniform.
		 * @param name Uniform name
		 * @param val Floating-point value
		 */
		void set_uniform(const std::string& name, const float val) const;

		/** Sets a double-precision floating-point uniform.
		 * @param name Uniform name
		 * @param val Double-precision value
		 */
		void set_uniform(const std::string& name, const double val) const;

		// void set_uniform(const std::string& name, const std::complex<float>& val) const;
		// void set_uniform(const std::string& name, const std::complex<double>& val) const;

		/** Sets a 4x4 matrix uniform.
		 * @param name Uniform name
		 * @param val Matrix value
		 */
		void set_uniform(const std::string& name, const glm::mat4& val) const;

		/** Sets a two-component vector uniform.
		 * @param name Uniform name
		 * @param val Vector value
		 */
		void set_uniform(const std::string& name, const glm::vec2& val) const;

		/** Sets a three-component vector uniform.
		 * @param name Uniform name
		 * @param val Vector value
		 */
		void set_uniform(const std::string& name, const glm::vec3& val) const;

		/** Sets a four-component vector uniform.
		 * @param name Uniform name
		 * @param val Vector value
		 */
		void set_uniform(const std::string& name, const glm::vec4& val) const;

		/** Sets a two-component floating-point uniform.
		 * @param name Uniform name
		 * @param val_1 First component
		 * @param val_2 Second component
		 */
		void set_uniform(const std::string& name, const float val_1, const float val_2) const;
};

#endif
