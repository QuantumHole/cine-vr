// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gui/svg_style.h"
#include "gui/svg_document.h"
#include "util/node_xml.h"
#include <iostream>
#include <stdexcept>

static void expect_property(const std::map<std::string, std::string>& properties,
                            const std::string& name,
                            const std::string& expected)
{
	const std::map<std::string, std::string>::const_iterator property = properties.find(name);

	if ((property == properties.end()) || (property->second != expected))
	{
		throw std::runtime_error("unexpected computed CSS property: " + name);
	}
}

int main(void)
{
	try
	{
		const SVGDocument emptyDocument;

		if (!emptyDocument.shapes.empty() || !emptyDocument.gradients.empty() || (emptyDocument.alignType != ALIGN_NONE))
		{
			throw std::runtime_error("SVG document defaults are invalid");
		}

		NodeXML document;
		document.parse(R"xml(<svg><style><![CDATA[
path { fill: red; stroke: blue; }
.prefab path { fill: blue; }
#target { fill: green; stroke: pink !important; }
path.mark { stroke: black !important; }
]]></style><g class="prefab">
<path id="target" class="mark" fill="orange" style="stroke: lime" />
<path id="inline" class="mark" fill="orange" style="fill: white; stroke: purple !important" />
<path class="mark" fill="yellow" />
</g></svg>)xml");

		const NodeXML& svg = document.children().at(0);
		const NodeXML& style = svg.children().at(0);
		const NodeXML& group = svg.children().at(1);
		SVGStyleResolver resolver;
		resolver.addStyleSheet(style.content());
		const std::vector<const NodeXML*> ancestors = {&svg, &group};

		const std::map<std::string, std::string> idProperties = resolver.resolve(group.children().at(0), ancestors);
		expect_property(idProperties, "fill", "green");
		expect_property(idProperties, "stroke", "pink");

		const std::map<std::string, std::string> inlineProperties = resolver.resolve(group.children().at(1), ancestors);
		expect_property(inlineProperties, "fill", "white");
		expect_property(inlineProperties, "stroke", "purple");

		const std::map<std::string, std::string> descendantProperties = resolver.resolve(group.children().at(2), ancestors);
		expect_property(descendantProperties, "fill", "blue");
	}
	catch (const std::exception& exception)
	{
		std::cerr << exception.what() << std::endl;
		return 1;
	}
	return 0;
}
