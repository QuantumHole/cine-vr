// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVG_STYLE_H
#define SVG_STYLE_H

#include <map>
#include <string>
#include <vector>

class NodeXML;

/** Parses SVG style sheets and resolves cascaded declarations for XML nodes. */
class SVGStyleResolver
{
	private:
		/** Parsed CSS rule and its cascade metadata. */
		struct Rule
		{
			std::string selector = ""; ///< Selector matched against an XML node.
			std::map<std::string, std::string> declarations = {}; ///< Property values declared by the rule.
			std::map<std::string, bool> important = {}; ///< Whether each declaration is marked important.
			size_t specificity = 0; ///< Specificity used to order matching rules.
			size_t order = 0; ///< Source order used to break cascade ties.
		};

		std::vector<Rule> m_rules; ///< Rules parsed from added style sheets.

	public:
		/** Constructs an empty style resolver. */
		SVGStyleResolver(void);
		/** Parses and appends rules from a style-sheet string.
		 * @param content CSS style-sheet content
		 */
		void addStyleSheet(const std::string& content);
		/** Resolves the final style declarations matching a node and its ancestors.
		 * @param node XML node whose style is being resolved
		 * @param ancestors Ancestor nodes ordered from the root toward the node's parent
		 * @return Map of resolved CSS property names to values
		 */
		std::map<std::string, std::string> resolve(const NodeXML& node,
		                                           const std::vector<const NodeXML*>& ancestors) const;
};

#endif
