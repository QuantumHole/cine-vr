// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ANSI_STRING_H
#define ANSI_STRING_H

#include <map>
#include <string>

class ansi_string : public std::string
{
	public:
		static const std::string CLEAR;
		static const std::string RESET;
		static const std::string BOLD;
		static const std::string FAINT;
		static const std::string ITALIC;
		static const std::string UNDERLINE;
		static const std::string INVERSE;
		static const std::string STRIKETHROUGH;
		static const std::string BLINK;

		static const std::string FOREGROUND_DARK_BLACK;
		static const std::string FOREGROUND_DARK_RED;
		static const std::string FOREGROUND_DARK_GREEN;
		static const std::string FOREGROUND_DARK_YELLOW;
		static const std::string FOREGROUND_DARK_BLUE;
		static const std::string FOREGROUND_DARK_MAGENTA;
		static const std::string FOREGROUND_DARK_CYAN;
		static const std::string FOREGROUND_DARK_WHITE;

		static const std::string FOREGROUND_BRIGHT_BLACK;
		static const std::string FOREGROUND_BRIGHT_RED;
		static const std::string FOREGROUND_BRIGHT_GREEN;
		static const std::string FOREGROUND_BRIGHT_YELLOW;
		static const std::string FOREGROUND_BRIGHT_BLUE;
		static const std::string FOREGROUND_BRIGHT_MAGENTA;
		static const std::string FOREGROUND_BRIGHT_CYAN;
		static const std::string FOREGROUND_BRIGHT_WHITE;

		static const std::string BACKGROUND_DARK_BLACK;
		static const std::string BACKGROUND_DARK_RED;
		static const std::string BACKGROUND_DARK_GREEN;
		static const std::string BACKGROUND_DARK_YELLOW;
		static const std::string BACKGROUND_DARK_BLUE;
		static const std::string BACKGROUND_DARK_MAGENTA;
		static const std::string BACKGROUND_DARK_CYAN;
		static const std::string BACKGROUND_DARK_WHITE;

		static const std::string BACKGROUND_BRIGHT_BLACK;
		static const std::string BACKGROUND_BRIGHT_RED;
		static const std::string BACKGROUND_BRIGHT_GREEN;
		static const std::string BACKGROUND_BRIGHT_YELLOW;
		static const std::string BACKGROUND_BRIGHT_BLUE;
		static const std::string BACKGROUND_BRIGHT_MAGENTA;
		static const std::string BACKGROUND_BRIGHT_CYAN;
		static const std::string BACKGROUND_BRIGHT_WHITE;

		static const std::string STYLE_SUCCESS;
		static const std::string STYLE_WARNING;
		static const std::string STYLE_ERROR;

		explicit ansi_string(void);
		explicit ansi_string(const std::string& s);
		explicit ansi_string(const char* s);
		size_t width(void) const;
};

#endif
