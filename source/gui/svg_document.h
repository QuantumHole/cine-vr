// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVG_DOCUMENT_H
#define SVG_DOCUMENT_H

#include <glm/glm.hpp>
#include <map>
#include <string>
#include <vector>

enum paint_type_t
{
	PAINT_NONE,
	PAINT_COLOR,
	PAINT_LINEAR_GRADIENT,
	PAINT_RADIAL_GRADIENT
};

enum spread_t
{
	SPREAD_PAD,
	SPREAD_REFLECT,
	SPREAD_REPEAT
};

enum line_join_t
{
	JOIN_MITER_SQUARE,
	JOIN_ROUND,
	JOIN_BEVEL_BUTT
};

enum paint_order_t
{
	ORDER_FILL,
	ORDER_MARKERS,
	ORDER_STROKE
};

enum unit_t
{
	UNITS_USER,
	UNITS_PX,
	UNITS_PT,
	UNITS_PC,
	UNITS_MM,
	UNITS_CM,
	UNITS_IN,
	UNITS_PERCENT,
	UNITS_EM,
	UNITS_EX
};

enum align_t
{
	ALIGN_NONE,
	ALIGN_MEET,
	ALIGN_SLICE
};

struct coordinate_t
{
	float value;
	unit_t units;
};

struct linear_gradient_t
{
	coordinate_t x1;
	coordinate_t y1;
	coordinate_t x2;
	coordinate_t y2;
};

struct radial_gradient_t
{
	coordinate_t cx;
	coordinate_t cy;
	coordinate_t r;
	coordinate_t fx;
	coordinate_t fy;
};

class Paint
{
	public:
		paint_type_t type;
		glm::mat4 xform;
		spread_t spread;
		glm::vec2 f;
		std::map<float, glm::vec4> stops;

		Paint(void) :
			type(PAINT_NONE),
			xform(1.0f),
			spread(SPREAD_PAD),
			f(0.0f, 0.0f),
			stops()
		{
		}
};

typedef std::vector<glm::vec2> path_t;

class ElementSVG
{
	public:
		std::string id;
		glm::mat4 xform;
		float opacity;
		float fontSize;
		bool visible;
		bool closed;
		std::vector<paint_order_t> paintOrder;
		std::vector<path_t> paths;
		Paint fill;
		std::string fillGradientName;
		bool fillAlternate;
		Paint stroke;
		std::string strokeGradientName;
		float strokeWidth;
		float strokeDashOffset;
		std::vector<float> strokeDashArray;
		line_join_t strokeLineJoin;
		line_join_t strokeLineCap;
		float miterLimit;

		ElementSVG(void) :
			id(""),
			xform(1.0f),
			opacity(1.0f),
			fontSize(0.0f),
			visible(true),
			closed(false),
			paintOrder({ORDER_FILL, ORDER_STROKE, ORDER_MARKERS}),
			paths(),
			fill(),
			fillGradientName(""),
			fillAlternate(false),
			stroke(),
			strokeGradientName(""),
			strokeWidth(1.0f),
			strokeDashOffset(0.0f),
			strokeDashArray(),
			strokeLineJoin(JOIN_MITER_SQUARE),
			strokeLineCap(JOIN_BEVEL_BUTT),
			miterLimit(4.0f)
		{
		}
};

class GradientSVG : public Paint
{
	public:
		std::string id;
		std::string ref;
		linear_gradient_t linear;
		radial_gradient_t radial;
		bool globalUnits;

		GradientSVG(void) :
			Paint(),
			id(""),
			ref(""),
			linear(),
			radial(),
			globalUnits(false)
		{
		}
};

class SVGDocument
{
	public:
		std::vector<ElementSVG> shapes;
		std::map<std::string, GradientSVG> gradients;
		glm::vec2 viewMin;
		glm::vec2 viewSize;
		float fontSize;
		float alignFracX;
		float alignFracY;
		align_t alignType;

		SVGDocument(void) :
			shapes(),
			gradients(),
			viewMin(0.0f, 0.0f),
			viewSize(0.0f, 0.0f),
			fontSize(0.0f),
			alignFracX(0.0f),
			alignFracY(0.0f),
			alignType(ALIGN_NONE)
		{
		}
};

#endif
