// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GL_CONTEXT_H
#define GL_CONTEXT_H

struct GLFWwindow;

/** Owns or references a GLFW window and manages its OpenGL context. */
class GLContext
{
	private:
		GLFWwindow* m_window; ///< GLFW window associated with the context.
		bool m_owned;         ///< Whether this object owns and must destroy the window.

	public:
		/** Constructs an empty context wrapper. */
		GLContext(void);

		/** Wraps an existing GLFW window.
		 * @param window GLFW window to wrap
		 * @param owned Whether this object owns the window
		 */
		explicit GLContext(GLFWwindow* window, const bool owned = false);

		/** Releases the window when it is owned by this object. */
		~GLContext(void);

		/** Copy construction is disabled to keep window ownership unique.
		 * @param other Context wrapper that would otherwise be copied
		 */
		GLContext(const GLContext& other) = delete;

		/** Copy assignment is disabled to keep window ownership unique.
		 * @param other Context wrapper whose state would otherwise be assigned
		 * @return Reference to this context (assignment is unavailable)
		 */
		GLContext& operator=(const GLContext& other) = delete;

		/** Replaces the wrapped GLFW window.
		 * @param window GLFW window to wrap
		 * @param owned Whether this object owns the window
		 */
		void set_window(GLFWwindow* window, const bool owned = false);

		/** Creates a GLFW window with a context shared with another context.
		 * @param share Context whose OpenGL resources are shared
		 * @param title Window title
		 * @return True if the window and context were created successfully
		 */
		bool create_shared(const GLContext& share, const char* title);

		/** Makes this context current on the calling thread. */
		void make_current(void) const;

		/** Releases the current context from the calling thread. */
		void release(void) const;

		/** Destroys the owned window and clears the wrapper. */
		void remove(void);

		/** Reports whether a GLFW window is attached.
		 * @return True if this wrapper refers to a window
		 */
		bool valid(void) const;

		/** Resolves an OpenGL function address through GLFW.
		 * @param context Opaque context pointer required by the loader callback
		 * @param name Name of the OpenGL function to resolve
		 * @return Function address, or null if unavailable
		 */
		static void* get_proc_address(const void* context, const char* name);
};

#endif
