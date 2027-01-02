// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#define GL_GLEXT_PROTOTYPES

#include "gl_context.h"
#include <GLFW/glfw3.h>

GLContext::GLContext(void) :
	m_window(nullptr),
	m_owned(false)
{
}

GLContext::GLContext(GLFWwindow* window, const bool owned) :
	m_window(window),
	m_owned(owned)
{
}

GLContext::~GLContext(void)
{
	remove();
}

void GLContext::set_window(GLFWwindow* window, const bool owned)
{
	remove();
	m_window = window;
	m_owned = owned;
}

bool GLContext::create_shared(const GLContext& share, const char* title)
{
	remove();
	glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
	m_window = glfwCreateWindow(1, 1, title, nullptr, share.m_window);
	glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
	m_owned = m_window != nullptr;
	return m_owned;
}

void GLContext::make_current(void) const
{
	glfwMakeContextCurrent(m_window);
}

void GLContext::release(void) const
{
	glfwMakeContextCurrent(nullptr);
}

void GLContext::remove(void)
{
	if (m_window && m_owned)
	{
		glfwDestroyWindow(m_window);
	}
	m_window = nullptr;
	m_owned = false;
}

bool GLContext::valid(void) const
{
	return m_window != nullptr;
}

void* GLContext::get_proc_address(const void* context __attribute__((unused)), const char* name)
{
	return reinterpret_cast<void*>(glfwGetProcAddress(name));
}
