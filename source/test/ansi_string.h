// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ANSI_STRING_H
#define ANSI_STRING_H

#include <map>
#include <string>

/** Represents a string with ANSI escape sequences for terminal formatting. */
class ansi_string : public std::string
{
	public:
		static const std::string CLEAR;                         ///< ANSI escape sequence to clear the terminal screen.
		static const std::string RESET;                         ///< ANSI escape sequence to reset the terminal.
		static const std::string BOLD;                          ///< ANSI escape sequence to set bold text.
		static const std::string FAINT;                         ///< ANSI escape sequence to set faint text.
		static const std::string ITALIC;                        ///< ANSI escape sequence to set italic text.
		static const std::string UNDERLINE;                     ///< ANSI escape sequence to set underline text.
		static const std::string INVERSE;                       ///< ANSI escape sequence to set inverse text.
		static const std::string STRIKETHROUGH;                 ///< ANSI escape sequence to set strikethrough text.
		static const std::string BLINK;                         ///< ANSI escape sequence to set blinking text.

		static const std::string FOREGROUND_DARK_BLACK;         ///< ANSI escape sequence to set dark black foreground color.
		static const std::string FOREGROUND_DARK_RED;           ///< ANSI escape sequence to set dark red foreground color.
		static const std::string FOREGROUND_DARK_GREEN;         ///< ANSI escape sequence to set dark green foreground color.
		static const std::string FOREGROUND_DARK_YELLOW;        ///< ANSI escape sequence to set dark yellow foreground color.
		static const std::string FOREGROUND_DARK_BLUE;          ///< ANSI escape sequence to set dark blue foreground color.
		static const std::string FOREGROUND_DARK_MAGENTA;       ///< ANSI escape sequence to set dark magenta foreground color.
		static const std::string FOREGROUND_DARK_CYAN;          ///< ANSI escape sequence to set dark cyan foreground color.
		static const std::string FOREGROUND_DARK_WHITE;         ///< ANSI escape sequence to set dark white foreground color.

		static const std::string FOREGROUND_BRIGHT_BLACK;        ///< ANSI escape sequence to set bright black foreground color.
		static const std::string FOREGROUND_BRIGHT_RED;          ///< ANSI escape sequence to set bright red foreground color.
		static const std::string FOREGROUND_BRIGHT_GREEN;        ///< ANSI escape sequence to set bright green foreground color.
		static const std::string FOREGROUND_BRIGHT_YELLOW;       ///< ANSI escape sequence to set bright yellow foreground color.
		static const std::string FOREGROUND_BRIGHT_BLUE;         ///< ANSI escape sequence to set bright blue foreground color.
		static const std::string FOREGROUND_BRIGHT_MAGENTA;      ///< ANSI escape sequence to set bright magenta foreground color.
		static const std::string FOREGROUND_BRIGHT_CYAN;         ///< ANSI escape sequence to set bright cyan foreground color.
		static const std::string FOREGROUND_BRIGHT_WHITE;        ///< ANSI escape sequence to set bright white foreground color;

		static const std::string BACKGROUND_DARK_BLACK;          ///< ANSI escape sequence to set dark black background color.
		static const std::string BACKGROUND_DARK_RED;            ///< ANSI escape sequence to set dark red background color.
		static const std::string BACKGROUND_DARK_GREEN;          ///< ANSI escape sequence to set dark green background color.
		static const std::string BACKGROUND_DARK_YELLOW;         ///< ANSI escape sequence to set dark yellow background color.
		static const std::string BACKGROUND_DARK_BLUE;           ///< ANSI escape sequence to set dark blue background color.
		static const std::string BACKGROUND_DARK_MAGENTA;        ///< ANSI escape sequence to set dark magenta background color.
		static const std::string BACKGROUND_DARK_CYAN;           ///< ANSI escape sequence to set dark cyan background color.
		static const std::string BACKGROUND_DARK_WHITE;          ///< ANSI escape sequence to set dark white background color.

		static const std::string BACKGROUND_BRIGHT_BLACK;        ///< ANSI escape sequence to set bright black background color.
		static const std::string BACKGROUND_BRIGHT_RED;          ///< ANSI escape sequence to set bright red background color.
		static const std::string BACKGROUND_BRIGHT_GREEN;        ///< ANSI escape sequence to set bright green background color.
		static const std::string BACKGROUND_BRIGHT_YELLOW;       ///< ANSI escape sequence to set bright yellow background color.
		static const std::string BACKGROUND_BRIGHT_BLUE;         ///< ANSI escape sequence to set bright blue background color.
		static const std::string BACKGROUND_BRIGHT_MAGENTA;      ///< ANSI escape sequence to set bright magenta background color.
		static const std::string BACKGROUND_BRIGHT_CYAN;         ///< ANSI escape sequence to set bright cyan background color.
		static const std::string BACKGROUND_BRIGHT_WHITE;        ///< ANSI escape sequence to set bright white background color.

		static const std::string STYLE_SUCCESS;                  ///< ANSI escape sequence to set success style.
		static const std::string STYLE_WARNING;                  ///< ANSI escape sequence to set warning style.
		static const std::string STYLE_ERROR;                    ///< ANSI escape sequence to set error style.

		/** Default constructor. */
		explicit ansi_string(void);

		/** Constructor from a std::string.
		 * @param s String to initialize the ansi_string with
		 */
		explicit ansi_string(const std::string& s);

		/** Constructor from a C-style string.
		 * @param s C-style string to initialize the ansi_string with
		 */
		explicit ansi_string(const char* s);

		/** Get the width of the string.
		 * @return Width of the string on screen, excluding ANSI escape sequences and control characters.
		 */
		size_t width(void) const;
};

#endif
