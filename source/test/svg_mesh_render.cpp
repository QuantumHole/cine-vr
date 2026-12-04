// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#define GL_GLEXT_PROTOTYPES 1

#include "gui/graphics_svg.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <png.h>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

struct RenderVertex
{
	GLfloat position[3];
	GLfloat color[4];
};

static void check_egl(const EGLBoolean success, const char* operation)
{
	if (success != EGL_TRUE)
	{
		throw std::runtime_error(std::string(operation) + " failed (EGL error " + std::to_string(eglGetError()) + ")");
	}
}

static GLuint compile_shader(const GLenum type, const char* source)
{
	const GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	GLint success = GL_FALSE;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (success != GL_TRUE)
	{
		GLint length = 0;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
		std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
		glGetShaderInfoLog(shader, length, nullptr, &log[0]);
		throw std::runtime_error("shader compilation failed: " + log);
	}
	return shader;
}

static GLuint create_program(void)
{
	static const char* vertexSource =
		"#version 330 core\n"
		"layout(location = 0) in vec3 position;\n"
		"layout(location = 1) in vec4 color;\n"
		"uniform float maxLayer;\n"
		"out vec4 vertexColor;\n"
		"void main() { gl_Position = vec4(position.xy, 0.95 - 1.9 * position.z / maxLayer, 1.0); vertexColor = color; }\n";
	static const char* fragmentSource =
		"#version 330 core\n"
		"in vec4 vertexColor;\n"
		"out vec4 fragmentColor;\n"
		"void main() { fragmentColor = vertexColor; }\n";
	const GLuint vertexShader = compile_shader(GL_VERTEX_SHADER, vertexSource);
	const GLuint fragmentShader = compile_shader(GL_FRAGMENT_SHADER, fragmentSource);
	const GLuint program = glCreateProgram();
	glAttachShader(program, vertexShader);
	glAttachShader(program, fragmentShader);
	glLinkProgram(program);
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);
	GLint success = GL_FALSE;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (success != GL_TRUE)
	{
		GLint length = 0;
		glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
		std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
		glGetProgramInfoLog(program, length, nullptr, &log[0]);
		throw std::runtime_error("shader link failed: " + log);
	}
	return program;
}

static void write_png(const std::string& filename, const int width, const int height, const std::vector<png_byte>& rgba)
{
	FILE* file = std::fopen(filename.c_str(), "wb");
	if (file == nullptr)
	{
		throw std::runtime_error("unable to open output image: " + filename);
	}
	png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
	png_infop info = png_create_info_struct(png);
	if ((png == nullptr) || (info == nullptr))
	{
		std::fclose(file);
		throw std::runtime_error("unable to create PNG writer");
	}
	if (setjmp(png_jmpbuf(png)) != 0)
	{
		png_destroy_write_struct(&png, &info);
		std::fclose(file);
		throw std::runtime_error("failed to write PNG: " + filename);
	}
	png_init_io(png, file);
	png_set_IHDR(png, info, width, height, 8, PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
	             PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
	png_write_info(png, info);
	std::vector<png_bytep> rows(static_cast<std::size_t>(height));
	for (int y = 0; y < height; ++y)
	{
		rows[static_cast<std::size_t>(y)] = const_cast<png_bytep>(&rgba[static_cast<std::size_t>((height - 1 - y) * width * 4)]);
	}
	png_write_image(png, rows.data());
	png_write_end(png, nullptr);
	png_destroy_write_struct(&png, &info);
	std::fclose(file);
}

int main(const int argc, char** argv)
{
	if (argc != 4)
	{
		std::cerr << "Usage: svg_mesh_render input.svg output.png size\n";
		return 2;
	}
	try
	{
		const int size = std::stoi(argv[3]);
		if (size <= 0)
		{
			throw std::runtime_error("image size must be positive");
		}
		const EGLAttrib displayAttributes[] = {EGL_NONE};
		const EGLDisplay display = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, displayAttributes);
		EGLint major = 0;
		EGLint minor = 0;
		check_egl(eglInitialize(display, &major, &minor), "eglInitialize");
		check_egl(eglBindAPI(EGL_OPENGL_API), "eglBindAPI");
		const EGLint configAttributes[] = {
			EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
			EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
			EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
			EGL_DEPTH_SIZE, 24, EGL_NONE
		};
		EGLConfig config = nullptr;
		EGLint configCount = 0;
		check_egl(eglChooseConfig(display, configAttributes, &config, 1, &configCount), "eglChooseConfig");
		if (configCount == 0)
		{
			throw std::runtime_error("no EGL OpenGL pbuffer configuration");
		}
		const EGLint surfaceAttributes[] = {EGL_WIDTH, size, EGL_HEIGHT, size, EGL_NONE};
		const EGLSurface surface = eglCreatePbufferSurface(display, config, surfaceAttributes);
		if (surface == EGL_NO_SURFACE)
		{
			throw std::runtime_error("eglCreatePbufferSurface failed");
		}
		const EGLint contextAttributes[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 3, EGL_NONE};
		const EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
		if (context == EGL_NO_CONTEXT)
		{
			throw std::runtime_error("eglCreateContext failed");
		}
		check_egl(eglMakeCurrent(display, surface, surface, context), "eglMakeCurrent");

		GraphicsSVG svg(argv[1]);
		const GLuint program = create_program();
		float maxLayer = 0.0f;
		for (const ShapeData& shape : svg.shapes())
		{
			for (const Vertex& vertex : shape.vertices)
			{
				maxLayer = std::max(maxLayer, vertex.position().z);
			}
		}
		maxLayer = std::max(maxLayer, 1e-6f);
		GLuint vao = 0;
		GLuint vbo = 0;
		GLuint ebo = 0;
		glGenVertexArrays(1, &vao);
		glGenBuffers(1, &vbo);
		glGenBuffers(1, &ebo);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), nullptr);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), reinterpret_cast<void*>(sizeof(RenderVertex::position)));
		glViewport(0, 0, size, size);
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClearDepth(1.0);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glEnable(GL_CULL_FACE);
		glCullFace(GL_BACK);
		glFrontFace(GL_CCW);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glUseProgram(program);
		glUniform1f(glGetUniformLocation(program, "maxLayer"), maxLayer);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		std::size_t triangles = 0;
		std::size_t emptyMeshes = 0;
		for (std::size_t shapeIndex = 0; shapeIndex < svg.shapes().size(); ++shapeIndex)
		{
			const ShapeData& shape = svg.shapes()[shapeIndex];
			if (shape.indices.empty())
			{
				++emptyMeshes;
				std::cerr << "empty mesh " << shapeIndex << " vertices=" << shape.vertices.size();
				if (!shape.vertices.empty())
				{
					glm::vec3 minBounds(std::numeric_limits<float>::max());
					glm::vec3 maxBounds(std::numeric_limits<float>::lowest());
					for (const Vertex& vertex : shape.vertices)
					{
						minBounds = glm::min(minBounds, vertex.position());
						maxBounds = glm::max(maxBounds, vertex.position());
					}
					std::cerr << " bounds=" << std::setprecision(7)
					          << minBounds.x << ',' << minBounds.y << ".." << maxBounds.x << ',' << maxBounds.y << '\n';
				}
				else
				{
					std::cerr << '\n';
				}
			}
			std::vector<RenderVertex> vertices;
			vertices.reserve(shape.vertices.size());
			for (const Vertex& source : shape.vertices)
			{
				const glm::vec3& position = source.position();
				const glm::vec4& color = source.color();
				vertices.push_back({{position.x, position.y, position.z}, {color.r, color.g, color.b, color.a}});
			}
			triangles += shape.indices.size() / 3;
			glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(RenderVertex)), vertices.data(), GL_STREAM_DRAW);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(shape.indices.size() * sizeof(GLuint)), shape.indices.data(), GL_STREAM_DRAW);
			glDrawElements(shape.type, static_cast<GLsizei>(shape.indices.size()), GL_UNSIGNED_INT, nullptr);
		}
		glFinish();
		std::vector<png_byte> rgba(static_cast<std::size_t>(size * size * 4));
		glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
		write_png(argv[2], size, size, rgba);
		std::cout << "GL=" << glGetString(GL_VERSION) << " shapes=" << svg.shapes().size()
		          << " triangles=" << triangles << " emptyMeshes=" << emptyMeshes << '\n';
		glDeleteBuffers(1, &ebo);
		glDeleteBuffers(1, &vbo);
		glDeleteVertexArrays(1, &vao);
		glDeleteProgram(program);
		eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
		eglDestroyContext(display, context);
		eglDestroySurface(display, surface);
		eglTerminate(display);
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
	return 0;
}