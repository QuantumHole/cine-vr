// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NODE_XML_H
#define NODE_XML_H

#include <string>
#include <map>
#include <vector>

/** Lightweight XML element tree with parsing and serialization helpers. */
class NodeXML
{
	private:
		std::string m_tag;                               ///< Element tag name.
		std::string m_content;                           ///< Text content of the element.
		std::map<std::string, std::string> m_attributes; ///< Element attributes indexed by name.
		std::vector<NodeXML> m_children;                 ///< Child elements in document order.

		/** Constructs a node with the specified tag name.
		 * @param name XML element tag
		 */
		explicit NodeXML(const std::string& name);

		/** Serializes this node and its descendants with indentation.
		 * @param level Indentation depth
		 * @return Formatted XML text
		 */
		std::string print(const size_t level) const;

		/** Converts a node from the underlying XML parser representation.
		 * @param node Opaque XML parser node pointer
		 * @return Converted element and its descendants
		 */
		static NodeXML fromXmlNode(const void* node);

	public:
		/** Constructs an empty XML node. */
		explicit NodeXML(void);

		/** Returns this element's tag name.
		 * @return Constant reference to the tag
		 */
		const std::string& tag(void) const;

		/** Returns this element's text content.
		 * @return Constant reference to the content
		 */
		const std::string& content(void) const;

		/** Returns this element's attributes.
		 * @return Constant reference to the attribute map
		 */
		const std::map<std::string, std::string>& attributes(void) const;

		/** Returns this element's child nodes.
		 * @return Constant reference to the child-node vector
		 */
		const std::vector<NodeXML>& children(void) const;

		/** Parses XML document text and assigns its root element to this node.
		 * @param text XML document text
		 */
		void parse(const std::string& text);

		/** Serializes this node tree to XML text.
		 * @return Formatted XML document text
		 */
		std::string print(void) const;
};

#endif
