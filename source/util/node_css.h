// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NODE_CSS_H
#define NODE_CSS_H

#include <string>
#include <map>
#include <vector>

/** Parsed CSS rule node containing a selector, declarations, and nested rules. */
class NodeCSS
{
	private:
		std::string m_selector; ///< Selector associated with this rule.
		std::map<std::string, std::string> m_attributes; ///< CSS declarations indexed by property name.
		std::vector<NodeCSS> m_children; ///< Nested rule nodes.

		/** Constructs a rule node from its selector and declaration text.
		 * @param name Rule selector
		 * @param attributes Declaration text associated with the selector
		 */
		explicit NodeCSS(const std::string& name, const std::string& attributes);

		/** Formats this node and its descendants with indentation.
		 * @param level Indentation depth
		 * @return Formatted rule text
		 */
		std::string print(const size_t level) const;
		/** Parses declarations into the attribute map.
		 * @param attrString CSS declaration text
		 */
		void parseAttributes(const std::string& attrString);
		/** Parses a rule from content, advancing the input iterator.
		 * @param content Complete stylesheet content
		 * @param start Iterator to the current parse position; advanced past consumed content
		 */
		void parse(const std::string& content, std::string::const_iterator& start);

	public:
		/** Constructs an empty CSS rule node. */
		explicit NodeCSS(void);
		/** Returns this rule's selector.
		 * @return Constant reference to the selector
		 */
		const std::string& selector(void) const;
		/** Returns this rule's declarations.
		 * @return Constant reference to the property-value map
		 */
		const std::map<std::string, std::string>& attributes(void) const;
		/** Returns nested rules.
		 * @return Constant reference to child rule nodes
		 */
		const std::vector<NodeCSS>& children(void) const;
		/** Parses stylesheet content into this node and its descendants.
		 * @param content CSS stylesheet text
		 */
		void parse(const std::string& content);
		/** Serializes this rule tree to text.
		 * @return Formatted CSS rule text
		 */
		std::string print(void) const;
};

#endif
