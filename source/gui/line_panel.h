// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LINE_PANEL_H
#define LINE_PANEL_H

#include "action.h"
#include "opengl/shape.h"
#include "scroll_panel.h"
#include <vector>
#include <string>

/** Scrollable panel that displays selectable and optionally marked text rows. */
class LinePanel : public ScrollPanel
{
	private:
		/** Data associated with one rendered row in the panel. */
		typedef struct
		{
			size_t renderable;    ///< Renderable identifier for the row contents.
			std::string content;  ///< Text represented by the row.
		}
		line_entry_t;

		const std::string m_title;       ///< Text displayed in the panel title bar.
		std::vector<line_entry_t> m_lines; ///< Rows currently displayed by the panel.
		size_t m_active_line;            ///< Index of the currently selected row.
		size_t m_marked_line;            ///< Index of the row designated as marked.
		bool m_has_marked_line;          ///< Whether a marked row is currently present.
		Panel m_title_bar;               ///< Panel used to render the title bar.
		Shape m_selection_bar;           ///< Geometry highlighting the selected row.
		Shape m_marked_bar;              ///< Geometry highlighting the marked row.

		/** Initializes a horizontal bar with the specified color.
		 * @param bar Shape to initialize
		 * @param color Bar color in RGBA components
		 */
		void init_text_bar(Shape& bar, const glm::vec4& color);

	public:
		/** Height of each text row, in panel coordinates. */
		static const size_t line_height;
		/** Width of the text texture used by the panel, in pixels. */
		static const size_t texture_width;

		/** Creates a line panel for the specified menu action.
		 * @param action Action associated with interaction on this panel
		 * @param title Text displayed in the panel title bar
		 */
		explicit LinePanel(const action_t action, const std::string& title);
		/** Releases render resources owned by the line panel. */
		~LinePanel(void) override;

		/** Updates the panel and its child geometry transforms.
		 * @param pose New panel transform
		 */
		void set_transform(const glm::mat4& pose) override;

		/** Removes all rows and clears selection and marker state. */
		void clear_lines(void);
		/** Adds a row to the panel.
		 * @param renderable Renderable identifier for the row contents
		 * @param content Text value associated with the row
		 * @param marked Whether this row should be designated as marked
		 */
		void add_line(const size_t renderable, const std::string& content, const bool marked = false);
		/** Rebuilds the panel texture and row geometry from the current rows. */
		void render_lines(void);

		/** Returns the text associated with the current selection.
		 * @return Selected row content, or an empty string when no row is selected
		 */
		const std::string get_selection(void) const;

		/** Updates row selection in response to pointer/controller input.
		 * @param isec Intersection result for this panel
		 * @param input Current UI input state
		 * @return Whether the interaction was consumed
		 */
		bool update_on_interaction(const intersection_t isec, const UiInput& input) override;
		/** Draws the panel, its rows, and current selection indicators. */
		void draw(void) const override;
};

#endif
