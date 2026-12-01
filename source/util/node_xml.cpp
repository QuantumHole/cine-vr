// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "node_xml.h"
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <climits>
#include <sstream>
#include <stdexcept>

NodeXML::NodeXML(void) :
	m_tag(""),
	m_content(""),
	m_attributes(),
	m_children()
{
}

NodeXML::NodeXML(const std::string& name) :
	m_tag(name),
	m_content(""),
	m_attributes(),
	m_children()
{
}

NodeXML NodeXML::fromXmlNode(const void* node)
{
	const xmlNode* source = static_cast<const xmlNode*>(node);
	NodeXML result(reinterpret_cast<const char*>(source->name));

	for (const xmlAttr* attribute = source->properties; attribute != NULL; attribute = attribute->next)
	{
		std::string name(reinterpret_cast<const char*>(attribute->name));

		if ((attribute->ns != NULL) && (attribute->ns->prefix != NULL))
		{
			name = std::string(reinterpret_cast<const char*>(attribute->ns->prefix)) + ":" + name;
		}
		xmlChar* value = xmlNodeListGetString(source->doc, attribute->children, 1);

		if (value != NULL)
		{
			result.m_attributes[name] = reinterpret_cast<const char*>(value);
			xmlFree(value);
		}
	}

	xmlChar* content = xmlNodeGetContent(const_cast<xmlNode*>(source));

	if (content != NULL)
	{
		result.m_content = reinterpret_cast<const char*>(content);
		xmlFree(content);
	}

	for (const xmlNode* child = source->children; child != NULL; child = child->next)
	{
		if (child->type == XML_ELEMENT_NODE)
		{
			result.m_children.push_back(fromXmlNode(child));
		}
	}
	return result;
}

std::string NodeXML::print(const size_t level) const
{
	std::stringstream s;
	std::string pad(level, '\t');

	s << pad << "tag: " << m_tag << std::endl;
	for (std::map<std::string, std::string>::const_iterator attr = m_attributes.begin(); attr != m_attributes.end(); ++attr)
	{
		s << pad << "\t" << attr->first << " = " << attr->second << std::endl;
	}

	if (!m_content.empty())
	{
		s << pad << "\t" << "content: " << m_content << std::endl;
	}
	for (std::vector<NodeXML>::const_iterator node = m_children.begin(); node != m_children.end(); ++node)
	{
		s << node->print(level + 1);
	}
	return s.str();
}

const std::string& NodeXML::tag(void) const
{
	return m_tag;
}

const std::string& NodeXML::content(void) const
{
	return m_content;
}

const std::map<std::string, std::string>& NodeXML::attributes(void) const
{
	return m_attributes;
}

const std::vector<NodeXML>& NodeXML::children(void) const
{
	return m_children;
}

void NodeXML::parse(const std::string& content)
{
	if (content.size() > static_cast<size_t>(INT_MAX))
	{
		throw std::runtime_error("XML document is too large");
	}
	xmlDocPtr document = xmlReadMemory(content.data(), static_cast<int>(content.size()), NULL, NULL,
	                                   XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);

	if (document == NULL)
	{
		throw std::runtime_error("invalid XML document");
	}
	const xmlNode* root = xmlDocGetRootElement(document);

	if (root == NULL)
	{
		xmlFreeDoc(document);
		throw std::runtime_error("XML document has no root element");
	}
	try
	{
		m_content.clear();
		m_attributes.clear();
		m_children.clear();
		m_children.push_back(fromXmlNode(root));
	}
	catch (...)
	{
		xmlFreeDoc(document);
		throw;
	}
	xmlFreeDoc(document);
}

std::string NodeXML::print(void) const
{
	return print(0);
}
