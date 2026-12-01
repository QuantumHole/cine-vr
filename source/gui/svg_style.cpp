// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "svg_style.h"
#include "util/node_css.h"
#include "util/node_xml.h"
#include "util/string_tools.h"
#include <algorithm>
#include <cctype>
#include <regex>
#include <sstream>

static bool is_css_identifier_char(const char ch)
{
	return (std::isalnum(static_cast<unsigned char>(ch)) != 0) || (ch == '_') || (ch == '-');
}

static bool matches_css_compound(const std::string& selector, const NodeXML& node, size_t& specificity)
{
	const std::string trimmed = trim(selector);
	const std::map<std::string, std::string>& attributes = node.attributes();

	if (trimmed.empty())
	{
		return false;
	}

	size_t position = 0;
	specificity = 0;

	if ((trimmed[position] == '*') || is_css_identifier_char(trimmed[position]))
	{
		if (trimmed[position] != '*')
		{
			const size_t start = position;
			while ((position < trimmed.size()) && is_css_identifier_char(trimmed[position]))
			{
				position++;
			}

			if (trimmed.substr(start, position - start) != node.tag())
			{
				return false;
			}
			specificity++;
		}
		else
		{
			position++;
		}
	}

	while (position < trimmed.size())
	{
		const char marker = trimmed[position++];

		if ((marker != '.') && (marker != '#'))
		{
			return false;
		}
		const size_t start = position;
		while ((position < trimmed.size()) && is_css_identifier_char(trimmed[position]))
		{
			position++;
		}

		if (start == position)
		{
			return false;
		}
		const std::string name = trimmed.substr(start, position - start);

		if (marker == '#')
		{
			const std::map<std::string, std::string>::const_iterator id = attributes.find("id");

			if ((id == attributes.end()) || (id->second != name))
			{
				return false;
			}
			specificity += 100;
		}
		else
		{
			const std::map<std::string, std::string>::const_iterator classes = attributes.find("class");

			if (classes == attributes.end())
			{
				return false;
			}
			std::istringstream classStream(classes->second);
			std::string className;
			bool found = false;
			while (classStream >> className)
			{
				found = found || (className == name);
			}

			if (!found)
			{
				return false;
			}
			specificity += 10;
		}
	}
	return true;
}

static bool matches_css_selector(const std::string& selector,
                                 const NodeXML& node,
                                 const std::vector<const NodeXML*>& ancestors)
{
	std::istringstream selectorStream(trim(selector));
	std::vector<std::string> components;
	std::string component;

	while (selectorStream >> component)
	{
		components.push_back(component);
	}

	if (components.empty())
	{
		return false;
	}

	size_t specificity = 0;

	if (!matches_css_compound(components.back(), node, specificity))
	{
		return false;
	}
	size_t ancestorPosition = ancestors.size();
	for (size_t selectorPosition = components.size() - 1; selectorPosition > 0; selectorPosition--)
	{
		bool found = false;
		while (ancestorPosition > 0)
		{
			if (matches_css_compound(components[selectorPosition - 1], *ancestors[--ancestorPosition], specificity))
			{
				found = true;
				break;
			}
		}

		if (!found)
		{
			return false;
		}
	}
	return true;
}

static size_t css_selector_specificity(const std::string& selector)
{
	size_t specificity = 0;
	std::istringstream selectorStream(trim(selector));
	std::string component;

	while (selectorStream >> component)
	{
		size_t position = 0;

		if (!component.empty() && (component[position] != '*') && (component[position] != '.') && (component[position] != '#'))
		{
			while ((position < component.size()) && is_css_identifier_char(component[position]))
			{
				position++;
			}
			specificity++;
		}
		while (position < component.size())
		{
			if (component[position] == '#')
			{
				specificity += 100;
			}
			else if (component[position] == '.')
			{
				specificity += 10;
			}
			position++;
			while ((position < component.size()) && is_css_identifier_char(component[position]))
			{
				position++;
			}
		}
	}
	return specificity;
}

static std::map<std::string, std::string> parse_inline_style(const std::string& content)
{
	std::map<std::string, std::string> result;
	std::stringstream declarations(content);
	std::string declaration;

	while (std::getline(declarations, declaration, ';'))
	{
		const size_t colon = declaration.find(':');

		if (colon != std::string::npos)
		{
			const std::string name = trim(declaration.substr(0, colon));

			if (!name.empty())
			{
				result[name] = trim(declaration.substr(colon + 1));
			}
		}
	}
	return result;
}

SVGStyleResolver::SVGStyleResolver(void)
	: m_rules()
{
}

void SVGStyleResolver::addStyleSheet(const std::string& content)
{
	const std::string withoutComments = std::regex_replace(content, std::regex(R"(/\*[\s\S]*?\*/)"), "");
	NodeCSS css;

	css.parse(withoutComments);
	size_t order = m_rules.size();
	for (std::vector<NodeCSS>::const_iterator node = css.children().begin(); node != css.children().end(); ++node)
	{
		std::stringstream selectors(node->selector());
		std::string selector;
		while (std::getline(selectors, selector, ','))
		{
			Rule rule;
			rule.selector = trim(selector);
			rule.declarations = node->attributes();
			rule.specificity = css_selector_specificity(rule.selector);
			rule.order = order++;
			for (std::map<std::string, std::string>::iterator declaration = rule.declarations.begin(); declaration != rule.declarations.end(); ++declaration)
			{
				const size_t position = declaration->second.find("!important");

				if (position != std::string::npos)
				{
					declaration->second = trim(declaration->second.substr(0, position));
					rule.important[declaration->first] = true;
				}
			}
			m_rules.push_back(rule);
		}
	}
}

std::map<std::string, std::string> SVGStyleResolver::resolve(const NodeXML& node,
                                                             const std::vector<const NodeXML*>& ancestors) const
{
	std::map<std::string, std::string> result;

	for (std::map<std::string, std::string>::const_iterator attribute = node.attributes().begin(); attribute != node.attributes().end(); ++attribute)
	{
		if ((attribute->first != "class") && (attribute->first != "style"))
		{
			result[attribute->first] = attribute->second;
		}
	}

	std::vector<const Rule*> matching;
	for (std::vector<Rule>::const_iterator rule = m_rules.begin(); rule != m_rules.end(); ++rule)
	{
		if (matches_css_selector(rule->selector, node, ancestors))
		{
			matching.push_back(&(*rule));
		}
	}
	std::stable_sort(matching.begin(), matching.end(), [](const Rule* left, const Rule* right)
	{
		if (left->specificity != right->specificity)
		{
			return left->specificity < right->specificity;
		}
		return left->order < right->order;
	});

	std::map<std::string, std::string> importantDeclarations;
	for (std::vector<const Rule*>::const_iterator rule = matching.begin(); rule != matching.end(); ++rule)
	{
		for (std::map<std::string, std::string>::const_iterator declaration = (*rule)->declarations.begin(); declaration != (*rule)->declarations.end(); ++declaration)
		{
			if ((*rule)->important.find(declaration->first) != (*rule)->important.end())
			{
				importantDeclarations[declaration->first] = declaration->second;
			}
			else
			{
				result[declaration->first] = declaration->second;
			}
		}
	}

	const std::map<std::string, std::string>::const_iterator inlineStyle = node.attributes().find("style");

	if (inlineStyle != node.attributes().end())
	{
		const std::map<std::string, std::string> declarations = parse_inline_style(inlineStyle->second);
		for (std::map<std::string, std::string>::const_iterator declaration = declarations.begin(); declaration != declarations.end(); ++declaration)
		{
			const size_t position = declaration->second.find("!important");

			if (position == std::string::npos)
			{
				result[declaration->first] = declaration->second;
			}
			else
			{
				importantDeclarations[declaration->first] = trim(declaration->second.substr(0, position));
			}
		}
	}
	for (std::map<std::string, std::string>::const_iterator declaration = importantDeclarations.begin(); declaration != importantDeclarations.end(); ++declaration)
	{
		result[declaration->first] = declaration->second;
	}
	return result;
}
