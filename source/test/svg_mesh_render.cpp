// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#define GL_GLEXT_PROTOTYPES 1

#include "gui/graphics_svg.h"
#include "util/file_system.h"
#include <GL/gl.h>
#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <png.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <limits.h>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <set>

struct RenderVertex
{
	GLfloat position[3];
	GLfloat color[4];
};

class GLFWSession
{
	public:
		explicit GLFWSession(const int size) : m_window(nullptr)
		{
			if (glfwInit() != GLFW_TRUE)
			{
				throw std::runtime_error("GLFW initialization failed");
			}
			glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
			glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
			glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
			glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
			m_window = glfwCreateWindow(size, size, "svg mesh regression", nullptr, nullptr);

			if (m_window == nullptr)
			{
				glfwTerminate();
				throw std::runtime_error("unable to create hidden GLFW OpenGL window");
			}
			glfwMakeContextCurrent(m_window);
		}

		~GLFWSession()
		{
			if (m_window != nullptr)
			{
				glfwMakeContextCurrent(nullptr);
				glfwDestroyWindow(m_window);
			}
			glfwTerminate();
		}

		GLFWwindow* window() const
		{
			return m_window;
		}

		GLFWSession(const GLFWSession&) = delete;
		GLFWSession& operator=(const GLFWSession&) = delete;

	private:
		GLFWwindow* m_window;
};

struct GLResources
{
	GLResources() : program(0), vao(0), vbo(0), ebo(0)
	{
	}

	~GLResources()
	{
		glDeleteBuffers(1, &ebo);
		glDeleteBuffers(1, &vbo);
		glDeleteVertexArrays(1, &vao);
		glDeleteProgram(program);
	}

	GLuint program;
	GLuint vao;
	GLuint vbo;
	GLuint ebo;
};

struct RegressionBaseline
{
	std::size_t changedPixels;
	double meanAbsoluteRgb;
	double p95AbsoluteRgb;
};

struct RgbImage
{
	png_uint_32 width;
	png_uint_32 height;
	std::vector<png_byte> pixels;
};

static const std::map<std::string, RegressionBaseline> regressionBaselines = {
	{"images/angle.svg",              { 6876, 0.7026667, 0.0}},
	{"images/back.svg",               {11105, 1.1332424, 0.0}},
	{"images/backward.svg",           { 8230, 0.7827568, 0.0}},
	{"images/cube-mono.svg",          { 9036, 0.9415457, 0.0}},
	{"images/cube-stereo.svg",        {10041, 0.9503317, 0.0}},
	{"images/cylinder.svg",           {13726, 2.2686761, 0.0}},
	{"images/delete.svg",             { 7660, 0.7853453, 0.0}},
	{"images/desktop.svg",            {12455, 1.1099802, 0.0}},
	{"images/fisheye.svg",            {14719, 2.2107782, 0.0}},
	{"images/flat.svg",               { 9100, 0.7942695, 0.0}},
	{"images/force-mono.svg",         {12213, 1.4120251, 0.0}},
	{"images/forward.svg",            { 8154, 0.7527897, 0.0}},
	{"images/left-right.svg",         { 9071, 1.1395881, 0.0}},
	{"images/logo-cinevr.svg",        {12075, 1.3708041, 0.0}},
	{"images/mono.svg",               { 7000, 0.7135502, 0.0}},
	{"images/next.svg",               { 8620, 0.8155733, 0.0}},
	{"images/open.svg",               { 8902, 0.8472864, 0.0}},
	{"images/pause.svg",              { 8547, 0.7845169, 0.0}},
	{"images/play.svg",               { 6483, 0.6342391, 0.0}},
	{"images/power.svg",              {11788, 1.3463650, 0.0}},
	{"images/previous.svg",           { 8620, 0.7818029, 0.0}},
	{"images/progress-bar.svg",       { 1816, 0.1488897, 0.0}},
	{"images/progress-cursor.svg",    { 2315, 0.2171679, 0.0}},
	{"images/screen-calibration.svg", {33733, 7.5253243, 0.0}},
	{"images/select-audio.svg",       {12611, 1.0426477, 0.0}},
	{"images/select-subtitle.svg",    {15777, 1.2288395, 0.0}},
	{"images/settings.svg",           {25973, 4.7460823, 0.0}},
	{"images/sphere.svg",             { 8950, 1.1486025, 0.0}},
	{"images/stretch.svg",            {12099, 2.0001152, 0.0}},
	{"images/switch-eyes.svg",        {12526, 1.5526821, 0.0}},
	{"images/top-bottom.svg",         { 9058, 1.1375395, 0.0}},
	{"images/volume.svg",             {12760, 1.1969251, 0.0}},
	{"images/window.svg",             { 8523, 0.7779650, 0.0}},
	{"images/zoom.svg",               {17747, 1.9829049, 0.0}},
};

static const size_t imageSize = 900;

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
		glDeleteShader(shader);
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
	GLuint fragmentShader = 0;

	try
	{
		fragmentShader = compile_shader(GL_FRAGMENT_SHADER, fragmentSource);
	}
	catch (...)
	{
		glDeleteShader(vertexShader);
		throw;
	}
	const GLuint program = glCreateProgram();

	if (program == 0)
	{
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		throw std::runtime_error("unable to create shader program");
	}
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
		glDeleteProgram(program);
		throw std::runtime_error("shader link failed: " + log);
	}
	return program;
}

static RgbImage render_svg(GLFWwindow* window, const char* svgPath)
{
	glfwMakeContextCurrent(window);

	GraphicsSVG svg(svgPath);
	GLResources glResources;
	glResources.program = create_program();
	float maxLayer = 0.0f;
	for (const ShapeData& shape : svg.shapes())
	{
		for (const Vertex& vertex : shape.vertices)
		{
			maxLayer = std::max(maxLayer, vertex.position().z);
		}
	}
	maxLayer = std::max(maxLayer, 1e-6f);
	glGenVertexArrays(1, &glResources.vao);
	glGenBuffers(1, &glResources.vbo);
	glGenBuffers(1, &glResources.ebo);
	glBindVertexArray(glResources.vao);
	glBindBuffer(GL_ARRAY_BUFFER, glResources.vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glResources.ebo);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), nullptr);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(RenderVertex), reinterpret_cast<void*>(sizeof(RenderVertex::position)));
	glViewport(0, 0, imageSize, imageSize);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClearDepth(1.0);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glUseProgram(glResources.program);
	glUniform1f(glGetUniformLocation(glResources.program, "maxLayer"), maxLayer);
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
	std::vector<png_byte> rgba(imageSize * imageSize * 4);
	glReadPixels(0, 0, imageSize, imageSize, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
	std::vector<png_byte> rgb(imageSize * imageSize * 3);
	for (size_t y = 0; y < imageSize; ++y)
	{
		for (size_t x = 0; x < imageSize; ++x)
		{
			const std::size_t sourceIndex = ((imageSize - 1 - y) * imageSize + x) * 4;
			const std::size_t targetIndex = (y * imageSize + x) * 3;
			rgb[targetIndex] = rgba[sourceIndex];
			rgb[targetIndex + 1] = rgba[sourceIndex + 1];
			rgb[targetIndex + 2] = rgba[sourceIndex + 2];
		}
	}
	std::cout << "GL=" << glGetString(GL_VERSION)
	          << " shapes=" << svg.shapes().size()
	          << " triangles=" << triangles
	          << " emptyMeshes=" << emptyMeshes << std::endl;
	return {static_cast<png_uint_32>(imageSize), static_cast<png_uint_32>(imageSize), std::move(rgb)};
}

class TemporaryDirectory
{
	public:
		TemporaryDirectory() : m_path()
		{
			char pathTemplate[] = "/tmp/svg-mesh-regression-XXXXXX";
			char* path = mkdtemp(pathTemplate);

			if (path == nullptr)
			{
				throw std::runtime_error("unable to create temporary regression directory");
			}
			m_path = path;
		}

		~TemporaryDirectory()
		{
			std::remove((m_path + "/mesh.png").c_str());
			std::remove((m_path + "/reference.png").c_str());
			rmdir(m_path.c_str());
		}

		const std::string& path() const
		{
			return m_path;
		}

	private:
		std::string m_path;
};

static std::string shell_quote(const std::string& value)
{
	std::string quoted = "'";

	for (const char character : value)
	{
		if (character == '\'')
		{
			quoted += "'\\''";
		}
		else
		{
			quoted += character;
		}
	}
	quoted += "'";
	return quoted;
}

static RgbImage read_rgb_png(const std::string& path)
{
	png_image image{};

	image.version = PNG_IMAGE_VERSION;

	if (png_image_begin_read_from_file(&image, path.c_str()) == 0)
	{
		const std::string message = image.message;
		png_image_free(&image);
		throw std::runtime_error("unable to read PNG " + path + ": " + message);
	}
	image.format = PNG_FORMAT_RGB;
	RgbImage result{image.width, image.height, std::vector<png_byte>(PNG_IMAGE_SIZE(image))};

	if (png_image_finish_read(&image, nullptr, result.pixels.data(), 0, nullptr) == 0)
	{
		const std::string message = image.message;
		png_image_free(&image);
		throw std::runtime_error("unable to decode PNG " + path + ": " + message);
	}
	png_image_free(&image);
	return result;
}

static double svg_view_box_aspect(const std::string& path)
{
	xmlDocPtr document = xmlReadFile(path.c_str(), nullptr, XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);

	if (document == nullptr)
	{
		throw std::runtime_error("unable to parse SVG " + path);
	}
	xmlNodePtr root = xmlDocGetRootElement(document);
	xmlChar* rawViewBox = root == nullptr ? nullptr : xmlGetProp(root, reinterpret_cast<const xmlChar*>("viewBox"));
	xmlFreeDoc(document);

	if (rawViewBox == nullptr)
	{
		throw std::runtime_error("SVG has no viewBox: " + path);
	}
	std::string viewBox(reinterpret_cast<const char*>(rawViewBox));
	xmlFree(rawViewBox);
	std::replace(viewBox.begin(), viewBox.end(), ',', ' ');
	std::istringstream values(viewBox);
	double x = 0.0;
	double y = 0.0;
	double width = 0.0;
	double height = 0.0;

	if (!(values >> x >> y >> width >> height) || (std::abs(height) <= std::numeric_limits<double>::epsilon()))
	{
		throw std::runtime_error("invalid SVG viewBox: " + path);
	}
	return std::abs(width / height);
}

static RgbImage make_reference_canvas(const std::string& path, const double aspect,
                                      const std::string& outputPath)
{
	const char* dimensionOption = aspect >= 1.0 ? "-w" : "-h";
	const std::string command = "rsvg-convert " + std::string(dimensionOption) + " " + std::to_string(imageSize) +
	                            " " + shell_quote(path) + " -o " + shell_quote(outputPath);

	if (std::system(command.c_str()) != 0)
	{
		throw std::runtime_error("rsvg-convert failed for " + path);
	}
	const RgbImage raster = read_rgb_png(outputPath);

	if ((raster.width > imageSize) || (raster.height > imageSize))
	{
		throw std::runtime_error("reference raster exceeds canvas for " + path);
	}
	RgbImage canvas{imageSize, imageSize, std::vector<png_byte>(imageSize * imageSize * 3, 0)};
	const size_t offsetX = (imageSize - raster.width) / 2;
	const size_t offsetY = (imageSize - raster.height) / 2;
	for (size_t row = 0; row < raster.height; ++row)
	{
		const std::size_t sourceOffset = row * raster.width * 3;
		const std::size_t targetOffset = ((row + offsetY) * imageSize + offsetX) * 3;
		std::copy_n(raster.pixels.begin() + static_cast<std::ptrdiff_t>(sourceOffset),
		            static_cast<std::size_t>(raster.width * 3),
		            canvas.pixels.begin() + static_cast<std::ptrdiff_t>(targetOffset));
	}
	return canvas;
}

static int run_regression_test(void)
{
	constexpr std::size_t changedPixelTolerance = 4050;
	constexpr double meanAbsoluteTolerance = 0.5;
	constexpr double p95Tolerance = 8.0;
	struct stat imagesStatus {};

	if ((stat("images", &imagesStatus) != 0) || !S_ISDIR(imagesStatus.st_mode))
	{
		throw std::runtime_error("Directory images/ was not found");
	}

	FileSystem fs;
	const std::string image_dir = "images";
	std::set<std::string> svgFiles = fs.file_names(image_dir, false);
	std::vector<std::string> failures;
	GLFWSession context(imageSize);

	TemporaryDirectory temporary;

	for (std::string svgName: svgFiles)
	{
		if (!fs.is_vector(fs.extension(svgName)))
		{
			continue;
		}

		std::map<std::string, RegressionBaseline>::const_iterator baselinePosition;
		for (baselinePosition = regressionBaselines.begin(); baselinePosition != regressionBaselines.end(); ++baselinePosition)
		{
			if (image_dir + "/" + svgName == baselinePosition->first)
			{
				break;
			}
		}

		if (baselinePosition == regressionBaselines.end())
		{
			failures.push_back(svgName + ": no matching regression baseline");
			continue;
		}

		try
		{
			const RgbImage actual = render_svg(context.window(), baselinePosition->first.c_str());

			const std::string referencePath = temporary.path() + "/reference.png";
			const RgbImage expected = make_reference_canvas(baselinePosition->first, svg_view_box_aspect(baselinePosition->first), referencePath);
			std::remove(referencePath.c_str());

			if ((actual.width != expected.width) || (actual.height != expected.height))
			{
				throw std::runtime_error("rendered and reference image dimensions differ");
			}
			std::vector<std::size_t> histogram(256, 0);
			std::uint64_t totalError = 0;
			std::size_t changedPixels = 0;
			const std::size_t pixelCount = imageSize * imageSize;
			for (std::size_t pixel = 0; pixel < pixelCount; ++pixel)
			{
				int maximumChannelError = 0;
				for (std::size_t channel = 0; channel < 3; ++channel)
				{
					const std::size_t index = pixel * 3 + channel;
					const int error = std::abs(static_cast<int>(expected.pixels[index]) - static_cast<int>(actual.pixels[index]));
					maximumChannelError = std::max(maximumChannelError, error);
					totalError += static_cast<std::uint64_t>(error);
					++histogram[static_cast<std::size_t>(error)];
				}

				if (maximumChannelError > 12)
				{
					++changedPixels;
				}
			}
			const std::size_t valueCount = pixelCount * 3;
			const double meanError = static_cast<double>(totalError) / static_cast<double>(valueCount);
			const double percentileRank = 0.95 * static_cast<double>(valueCount - 1);
			const std::size_t lowerRank = static_cast<std::size_t>(std::floor(percentileRank));
			const std::size_t upperRank = static_cast<std::size_t>(std::ceil(percentileRank));
			const std::function<double(const std::size_t)> percentileValue = [&histogram](const std::size_t rank)
																			 {
																				 std::size_t cumulative = 0;
																				 for (std::size_t value = 0; value < histogram.size(); ++value)
																				 {
																					 cumulative += histogram[value];

																					 if (cumulative > rank)
																					 {
																						 return static_cast<double>(value);
																					 }
																				 }
																				 return 255.0;
																			 };
			const double lowerValue = percentileValue(lowerRank);
			const double p95Error = lowerValue + (percentileValue(upperRank) - lowerValue) * (percentileRank - static_cast<double>(lowerRank));
			const RegressionBaseline& baseline = baselinePosition->second;
			const std::size_t changedLimit = baseline.changedPixels + changedPixelTolerance;
			const double meanLimit = baseline.meanAbsoluteRgb + meanAbsoluteTolerance;
			const double p95Limit = baseline.p95AbsoluteRgb + p95Tolerance;
			std::ostringstream report;
			report << baselinePosition->first << ": changed=" << changedPixels << '/' << changedLimit
			       << " mean=" << std::fixed << std::setprecision(4) << meanError << '/' << meanLimit
			       << " p95=" << std::setprecision(1) << p95Error << '/' << p95Limit;
			std::cout << report.str() << '\n';

			if ((changedPixels > changedLimit) || (meanError > meanLimit) || (p95Error > p95Limit))
			{
				failures.push_back(report.str());
			}
		}
		catch (const std::exception& error)
		{
			failures.push_back(baselinePosition->first + ": " + error.what());
		}
	}

	if (!failures.empty())
	{
		std::cerr << "SVG render regression failed:\n";
		for (const std::string& failure : failures)
		{
			std::cerr << "  " << failure << '\n';
		}
		return 1;
	}
	std::cout << "SVG render regression passed for " << svgFiles.size() << " images.\n";
	return 0;
}

int main(const int, char**)
{
	try
	{
		return run_regression_test();
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << std::endl;
		return 1;
	}
	return 0;
}
