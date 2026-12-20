// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TEXTURE_H
#define TEXTURE_H

#include <openvr/openvr.h>

#include <GL/gl.h>
#include <vector>
#include <glm/glm.hpp>

/** Owns and configures a 2D or 3D OpenGL texture. */
class Texture
{
	private:
		GLuint m_id;       ///< OpenGL texture identifier.
		GLuint m_slot;     ///< Texture unit used when binding this texture.
		GLenum m_target;   ///< OpenGL texture target.
		GLenum m_format;   ///< Pixel format used by the texture data.
		glm::uvec2 m_size; ///< Texture width and height in pixels.
		GLuint m_depth;    ///< Number of slices for a 3D texture.

		/** Creates the OpenGL texture object and selects its texture unit.
		 * @param slot Texture unit index
		 */
		void init(const GLuint slot);

	public:
		/** Constructs an uninitialized texture. */
		Texture(void);

		/** Returns the OpenGL texture identifier.
		 * @return Texture identifier
		 */
		GLuint id(void) const;

		/** Initializes a video texture target.
		 * @param size Texture dimensions in pixels
		 * @param slot Texture unit index
		 */
		void init_video_target(const glm::uvec2& size, const GLuint slot);

		/** Associates an externally created video texture with this object.
		 * @param id OpenGL texture identifier
		 * @param size Texture dimensions in pixels
		 */
		void set_video_target_id(const GLuint id, const glm::uvec2& size);

		/** Uploads three-dimensional texture data.
		 * @param data Pixel data for all volume slices
		 * @param size Texture width, height, and depth in pixels
		 * @param format OpenGL pixel format
		 * @param slot Texture unit index
		 */
		void init_data_3d(const std::vector<uint8_t>& data, const glm::uvec3& size, const GLenum format, const GLuint slot);

		/** Returns the texture unit assigned to this texture.
		 * @return Texture unit index
		 */
		GLuint slot(void) const;

		/** Returns the texture dimensions.
		 * @return Constant reference to the width and height in pixels
		 */
		const glm::uvec2& size(void) const;

		/** Uploads two-dimensional pixel data.
		 * @param data Pixel data to upload
		 * @param size Texture width and height in pixels
		 * @param format OpenGL pixel format
		 * @param slot Texture unit index
		 */
		void init_data(const std::vector<uint8_t>& data, const glm::uvec2& size, const GLenum format, const GLuint slot);

		/** Loads an image file into this texture.
		 * @param file_name Path to the image file
		 * @param slot Texture unit index
		 * @return Loaded image width and height in pixels
		 */
		glm::uvec2 init_image_file(const std::string& file_name, const GLuint slot);

		/** Allocates an empty texture with the requested dimensions.
		 * @param size Texture width and height in pixels
		 * @param slot Texture unit index
		 */
		void init_dim(const glm::uvec2 size, const GLuint slot);

		/** Loads texture data from an OpenVR render model.
		 * @param name OpenVR render-model name
		 * @param slot Texture unit index
		 */
		void init_openvr_model(const std::string& name, const GLuint slot);

		/** Binds this texture to its configured texture unit. */
		void bind(void) const;

		/** Unbinds this texture from its configured target. */
		void unbind(void) const;

		/** Deletes the OpenGL texture and clears its state. */
		void remove(void);
};

#endif
