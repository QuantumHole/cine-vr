// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVG_DOCUMENT_H
#define SVG_DOCUMENT_H

#include <glm/glm.hpp>
#include <map>
#include <string>
#include <vector>

/** Kinds of paint supported by an SVG element. */
enum paint_type_t
{
	PAINT_NONE,             ///< No paint is applied.
	PAINT_COLOR,            ///< A solid color is applied.
	PAINT_LINEAR_GRADIENT,  ///< A linear gradient is applied.
	PAINT_RADIAL_GRADIENT   ///< A radial gradient is applied.
};

/** Spread behavior used when a gradient extends beyond its defined range. */
enum spread_t
{
	SPREAD_PAD,      ///< Extend the nearest endpoint color.
	SPREAD_REFLECT,  ///< Reflect the gradient pattern at each boundary.
	SPREAD_REPEAT    ///< Repeat the gradient pattern at each boundary.
};

/** Stroke-join styles used for SVG paths. */
enum line_join_t
{
	JOIN_MITER_SQUARE,  ///< Miter join with a square-capped limit.
	JOIN_ROUND,         ///< Rounded join or cap.
	JOIN_BEVEL_BUTT     ///< Beveled join or butt cap.
};

/** Paint components and their order when drawing an SVG element. */
enum paint_order_t
{
	ORDER_FILL,     ///< Fill component.
	ORDER_MARKERS,  ///< Markers component.
	ORDER_STROKE    ///< Stroke component.
};

/** Units supported by SVG coordinates and lengths. */
enum unit_t
{
	UNITS_USER,     ///< User-space units.
	UNITS_PX,       ///< CSS pixels.
	UNITS_PT,       ///< Points.
	UNITS_PC,       ///< Picas.
	UNITS_MM,       ///< Millimeters.
	UNITS_CM,       ///< Centimeters.
	UNITS_IN,       ///< Inches.
	UNITS_PERCENT,  ///< Percentage of the relevant viewport dimension.
	UNITS_EM,       ///< Font-relative em units.
	UNITS_EX        ///< Font-relative x-height units.
};

/** Alignment behavior for fitting an SVG view box into its viewport. */
enum align_t
{
	ALIGN_NONE,   ///< Do not preserve the view-box aspect ratio.
	ALIGN_MEET,   ///< Preserve aspect ratio while fitting the full view box.
	ALIGN_SLICE   ///< Preserve aspect ratio while filling and potentially cropping the viewport.
};

/** Numeric coordinate together with the unit in which it is expressed. */
struct coordinate_t
{
	float value;  ///< Coordinate magnitude.
	unit_t units; ///< Unit associated with the magnitude.
};

/** Endpoints defining an SVG linear gradient. */
struct linear_gradient_t
{
	coordinate_t x1; ///< Horizontal coordinate of the gradient start.
	coordinate_t y1; ///< Vertical coordinate of the gradient start.
	coordinate_t x2; ///< Horizontal coordinate of the gradient end.
	coordinate_t y2; ///< Vertical coordinate of the gradient end.
};

/** Center, radius, and focal point defining an SVG radial gradient. */
struct radial_gradient_t
{
	coordinate_t cx; ///< Horizontal coordinate of the gradient center.
	coordinate_t cy; ///< Vertical coordinate of the gradient center.
	coordinate_t r;  ///< Gradient radius.
	coordinate_t fx; ///< Horizontal coordinate of the focal point.
	coordinate_t fy; ///< Vertical coordinate of the focal point.
};

/** Paint definition containing a solid color or gradient parameters. */
class Paint
{
	public:
		paint_type_t type;                  ///< Kind of paint represented by this object.
		glm::mat4 xform;                    ///< Transform applied to paint coordinates.
		spread_t spread;                    ///< Gradient spread behavior.
		glm::vec2 f;                        ///< Solid color as RGBA components.
		std::map<float, glm::vec4> stops;    ///< Gradient color stops keyed by normalized offset.

		/** Initializes an empty paint definition. */
		Paint(void) :
			type(PAINT_NONE),
			xform(1.0f),
			spread(SPREAD_PAD),
			f(0.0f, 0.0f),
			stops()
		{
		}
};

/** One SVG path represented as a sequence of two-dimensional points. */
typedef std::vector<glm::vec2> path_t;

/** Parsed SVG shape with transforms, paths, fill, and stroke properties. */
class ElementSVG
{
	public:
		std::string id; ///< SVG element identifier.
		glm::mat4 xform; ///< Transform applied to the element.
		float opacity; ///< Overall element opacity.
		float fontSize; ///< Font size inherited by text content.
		bool visible; ///< Whether the element is visible.
		bool closed; ///< Whether the path is closed.
		std::vector<paint_order_t> paintOrder; ///< Order in which fill, markers, and stroke are painted.
		std::vector<path_t> paths; ///< Geometric paths comprising the element.
		Paint fill; ///< Fill paint definition.
		std::string fillGradientName; ///< Referenced gradient identifier for the fill.
		bool fillAlternate; ///< Whether an alternate fill rule is used.
		Paint stroke; ///< Stroke paint definition.
		std::string strokeGradientName; ///< Referenced gradient identifier for the stroke.
		float strokeWidth; ///< Stroke width.
		float strokeDashOffset; ///< Offset into the stroke dash pattern.
		std::vector<float> strokeDashArray; ///< Repeating stroke dash and gap lengths.
		line_join_t strokeLineJoin; ///< Join style applied at path corners.
		line_join_t strokeLineCap; ///< Cap style applied at path endpoints.
		float miterLimit; ///< Maximum miter length relative to stroke width.

		/** Initializes an SVG element with default visibility and paint settings. */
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

/** SVG gradient definition, including its identifier, geometry, and coordinate mode. */
class GradientSVG : public Paint
{
	public:
		std::string id; ///< Gradient identifier.
		std::string ref; ///< Identifier of another gradient whose settings are inherited.
		linear_gradient_t linear; ///< Linear-gradient geometry.
		radial_gradient_t radial; ///< Radial-gradient geometry.
		bool globalUnits; ///< Whether gradient coordinates use global user space.

		/** Initializes an empty gradient definition. */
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

/** Parsed SVG document metadata, shapes, and gradient definitions. */
class SVGDocument
{
	public:
		std::vector<ElementSVG> shapes; ///< Parsed drawable elements.
		std::map<std::string, GradientSVG> gradients; ///< Gradients indexed by identifier.
		glm::vec2 viewMin; ///< Minimum coordinate of the document view box.
		glm::vec2 viewSize; ///< Width and height of the document view box.
		float fontSize; ///< Default font size for document text.
		float alignFracX; ///< Horizontal alignment fraction within the viewport.
		float alignFracY; ///< Vertical alignment fraction within the viewport.
		align_t alignType; ///< View-box aspect-ratio fitting mode.

		/** Initializes an empty SVG document with a zero-sized view box. */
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
