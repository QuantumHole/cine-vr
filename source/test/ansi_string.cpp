// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <sstream>
#include "ansi_string.h"

const std::string CSI = "\033[";

static const std::string to_string(const size_t a)
{
	std::stringstream s;

	s << a;
	return s.str();
}

static const std::string control_sequence(const size_t a = 0, const size_t b = 0, const size_t c = 0)
{
	std::string s = CSI;

	if (a || b || c)
	{
		s += to_string(a);
	}

	if (b || c)
	{
		s += ";" + to_string(b);
	}

	if (c)
	{
		s += ";" + to_string(c);
	}
	s += "m";
	return s;
}

const std::string ansi_string::CLEAR = "\033c";
const std::string ansi_string::RESET = control_sequence();
const std::string ansi_string::BOLD = control_sequence(0, 1);
const std::string ansi_string::FAINT = control_sequence(0, 2);
const std::string ansi_string::ITALIC = control_sequence(0, 3);
const std::string ansi_string::UNDERLINE = control_sequence(0, 4);
const std::string ansi_string::INVERSE = control_sequence(0, 7);
const std::string ansi_string::STRIKETHROUGH = control_sequence(0, 9);
const std::string ansi_string::BLINK = control_sequence(0, 5);

const std::string ansi_string::FOREGROUND_DARK_BLACK   = control_sequence(0, 30);
const std::string ansi_string::FOREGROUND_DARK_RED     = control_sequence(0, 31);
const std::string ansi_string::FOREGROUND_DARK_GREEN   = control_sequence(0, 32);
const std::string ansi_string::FOREGROUND_DARK_YELLOW  = control_sequence(0, 33);
const std::string ansi_string::FOREGROUND_DARK_BLUE    = control_sequence(0, 34);
const std::string ansi_string::FOREGROUND_DARK_MAGENTA = control_sequence(0, 35);
const std::string ansi_string::FOREGROUND_DARK_CYAN    = control_sequence(0, 36);
const std::string ansi_string::FOREGROUND_DARK_WHITE   = control_sequence(0, 37);

const std::string ansi_string::FOREGROUND_BRIGHT_BLACK   = control_sequence(0, 1, 30);
const std::string ansi_string::FOREGROUND_BRIGHT_RED     = control_sequence(0, 1, 31);
const std::string ansi_string::FOREGROUND_BRIGHT_GREEN   = control_sequence(0, 1, 32);
const std::string ansi_string::FOREGROUND_BRIGHT_YELLOW  = control_sequence(0, 1, 33);
const std::string ansi_string::FOREGROUND_BRIGHT_BLUE    = control_sequence(0, 1, 34);
const std::string ansi_string::FOREGROUND_BRIGHT_MAGENTA = control_sequence(0, 1, 35);
const std::string ansi_string::FOREGROUND_BRIGHT_CYAN    = control_sequence(0, 1, 36);
const std::string ansi_string::FOREGROUND_BRIGHT_WHITE   = control_sequence(0, 1, 37);

const std::string ansi_string::BACKGROUND_DARK_BLACK   = control_sequence(0, 40);
const std::string ansi_string::BACKGROUND_DARK_RED     = control_sequence(0, 41);
const std::string ansi_string::BACKGROUND_DARK_GREEN   = control_sequence(0, 42);
const std::string ansi_string::BACKGROUND_DARK_YELLOW  = control_sequence(0, 43);
const std::string ansi_string::BACKGROUND_DARK_BLUE    = control_sequence(0, 44);
const std::string ansi_string::BACKGROUND_DARK_MAGENTA = control_sequence(0, 45);
const std::string ansi_string::BACKGROUND_DARK_CYAN    = control_sequence(0, 46);
const std::string ansi_string::BACKGROUND_DARK_WHITE   = control_sequence(0, 47);

const std::string ansi_string::BACKGROUND_BRIGHT_BLACK   = control_sequence(0, 100);
const std::string ansi_string::BACKGROUND_BRIGHT_RED     = control_sequence(0, 101);
const std::string ansi_string::BACKGROUND_BRIGHT_GREEN   = control_sequence(0, 102);
const std::string ansi_string::BACKGROUND_BRIGHT_YELLOW  = control_sequence(0, 103);
const std::string ansi_string::BACKGROUND_BRIGHT_BLUE    = control_sequence(0, 104);
const std::string ansi_string::BACKGROUND_BRIGHT_MAGENTA = control_sequence(0, 105);
const std::string ansi_string::BACKGROUND_BRIGHT_CYAN    = control_sequence(0, 106);
const std::string ansi_string::BACKGROUND_BRIGHT_WHITE   = control_sequence(0, 107);

const std::string ansi_string::STYLE_SUCCESS = "\033[1;38;2;0;0;0;42m";
const std::string ansi_string::STYLE_WARNING = "\033[1;38;2;0;0;0;103m";
const std::string ansi_string::STYLE_ERROR = control_sequence(1, 37, 41);

/******************************************************************************/

static size_t utf8_width(const std::string& s)
{
	if (s.empty())
	{
		return 0;
	}
	size_t chars = 0;
	const char* c = &s[0];
	while (*c)
	{
		size_t byte = static_cast<size_t>(*c);
		size_t bits = 1;
		while (byte & 0x80)
		{
			bits++;
			byte <<= 1;
		}
		const size_t u = (static_cast<size_t>(*c) >> 7u) & 0x01;
		c += bits - u;
		chars++;
	}
	return chars;
}

/******************************************************************************/

static std::string string_erase(const std::string& text, const std::string& pattern)
{
	std::string s = text;
	size_t index = s.find(pattern);

	while (index != std::string::npos)
	{
		s.erase(index, pattern.size());
		index = s.find(pattern);
	}
	return s;
}

/******************************************************************************/

static std::string erase_controls(const std::string& text)
{
	std::string s = text;

	for (size_t index = s.find(CSI); index != std::string::npos; index = s.find(CSI))
	{
		const size_t end = s.find("m", index + 1);

		if (end == std::string::npos)
		{
			break;
		}
		s.erase(index, end + 1 - index);
	}
	return s;
}

/******************************************************************************/

static size_t string_width(const std::string& text)
{
	std::string s = string_erase(text, ansi_string::CLEAR);

	s = erase_controls(s);
	return utf8_width(s);
}

/******************************************************************************/

ansi_string::ansi_string(void)
{
}

/******************************************************************************/

ansi_string::ansi_string(const std::string& s) :
	std::string(s)
{
}

/******************************************************************************/

ansi_string::ansi_string(const char* s) :
	std::string(s)
{
}

/******************************************************************************/

size_t ansi_string::width(void) const
{
	return string_width(*this);
}

/******************************************************************************/
