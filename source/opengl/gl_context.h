// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GL_CONTEXT_H
#define GL_CONTEXT_H

struct GLFWwindow;

class GLContext
{
	private:
		GLFWwindow* m_window;
		bool m_owned;

	public:
		GLContext(void);
		explicit GLContext(GLFWwindow* window, const bool owned = false);
		~GLContext(void);
		GLContext(const GLContext&) = delete;
		GLContext& operator=(const GLContext&) = delete;

		void set_window(GLFWwindow* window, const bool owned = false);
		bool create_shared(const GLContext& share, const char* title);
		void make_current(void) const;
		void release(void) const;
		void remove(void);
		bool valid(void) const;

		static void* get_proc_address(void* context, const char* name);
};

#endif
