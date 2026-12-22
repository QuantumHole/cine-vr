// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "opengl/shape.h"
#include "render_model.h"

/** Draws an OpenVR Controller as an OpenGL model. */
class Controller
{
	private:
		/** Render model used for the controller body. */
		RenderModel m_body;

		/** Shape used to draw the controller's pointing ray or line. */
		Shape m_line;

		/** Creates the line geometry used to visualize controller pointing. */
		void init_line(void);

		/** Creates the point geometry used by the controller visualization. */
		void init_point(void);

	public:
		/** Constructs an uninitialized controller visualization. */
		explicit Controller(void);

		/** Copies the render model and geometry state from another controller.
		 * @param c Controller whose state is copied
		 */
		Controller(const Controller& c);

		/** Replaces this controller's state with another controller's state.
		 * @param c Controller whose state is assigned
		 * @return Reference to this controller
		 */
		Controller& operator=(const Controller& c);

		/** Initializes the controller body from an OpenVR render-model name.
		 * @param name OpenVR render-model name
		 */
		void init(const std::string& name);

		/** Sets the controller's world transform.
		 * @param pose Transform matrix to apply
		 */
		void set_transform(const glm::mat4& pose);

		/** Draws the controller model and its pointing geometry. */
		void draw(void) const;
};

#endif
