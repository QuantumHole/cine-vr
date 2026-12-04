// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIST_ELEMENT_H
#define LIST_ELEMENT_H

#include "database/thumbnail_generator.h"
#include <stddef.h>
#include <string>

/** Creates renderable text and thumbnail elements for user-interface lists. */
class ListElement
{
	private:

	public:
		/** Constructs a list-element factory. */
		explicit ListElement(void);

		/** Creates a text label intended for a thumbnail.
		 * @param text Label text
		 * @param align_right Whether the label is aligned to the right edge
		 * @param top_half Whether the label is placed in the top half of the thumbnail
		 * @return Renderable identifier for the created label
		 */
		size_t create_thumbnail_label(const std::string& text, const bool align_right, const bool top_half) const;
		/** Creates a text element with the requested indentation.
		 * @param text Text to render
		 * @param indent_level Number of indentation levels
		 * @return Renderable identifier for the created text element
		 */
		size_t create_text_element(const std::string& text, const size_t indent_level) const;
		/** Creates a list row with optional thumbnail background and duration label.
		 * @param text Primary text shown in the row
		 * @param indent_level Number of indentation levels
		 * @param background Optional thumbnail used as the row background
		 * @param duration Optional duration string to display
		 * @param preview_texture Optional output for the preview texture identifier
		 * @return Renderable identifier for the created list element
		 */
		size_t create_list_element(
			const std::string& text,
			const size_t indent_level = 0,
			const Thumbnail* background = nullptr,
			const std::string& duration = "",
			size_t* preview_texture = nullptr) const;
};

#endif
