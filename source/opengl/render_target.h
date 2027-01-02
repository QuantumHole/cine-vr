// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RENDER_TARGET_H
#define RENDER_TARGET_H

#include <GL/gl.h>
#include <glm/glm.hpp>

/** Interface for an OpenGL target that can be bound for rendering. */
class RenderTarget
{
	public:
		/** Destroys the render target through its interface. */
		virtual ~RenderTarget(void);
		/** Returns the OpenGL identifier of the render target.
		 * @return Target identifier
		 */
		virtual GLuint id(void) const = 0;
		/** Returns the color texture identifier attached to the target.
		 * @return Texture identifier
		 */
		virtual GLuint texture(void) const = 0;
		/** Returns the target dimensions.
		 * @return Constant reference to the target width and height in pixels
		 */
		virtual const glm::uvec2& size(void) const = 0;
		/** Binds the target for rendering.
		 * @param mode OpenGL target mode
		 */
		virtual void bind(const GLenum mode) const = 0;
		/** Unbinds the target.
		 * @param mode OpenGL target mode
		 */
		virtual void unbind(const GLenum mode) const = 0;
};

#endif
