// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVG_STYLE_H
#define SVG_STYLE_H

#include <map>
#include <string>
#include <vector>

class NodeXML;

class SVGStyleResolver
{
	private:
		struct Rule
		{
			std::string selector = "";
			std::map<std::string, std::string> declarations = {};
			std::map<std::string, bool> important = {};
			size_t specificity = 0;
			size_t order = 0;
		};

		std::vector<Rule> m_rules;

	public:
		SVGStyleResolver(void);
		void addStyleSheet(const std::string& content);
		std::map<std::string, std::string> resolve(const NodeXML& node,
		                                           const std::vector<const NodeXML*>& ancestors) const;
};

#endif
