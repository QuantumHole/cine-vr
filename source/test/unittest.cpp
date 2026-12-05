// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <iostream>
#include <sstream>
#include <vector>
#include "ansi_string.h"
#include "unittest.h"

typedef struct unittest_info_t
{
	std::string expression;
	std::string file;
	size_t line;
	bool status;

	unittest_info_t(void) :
		expression(""),
		file(""),
		line(0),
		status(false)
	{
	}
}
unittest_info_t;

static std::string unittest_name;
static std::vector<unittest_info_t> unittest_info;

static void unittest_print(const unittest_info_t& info)
{
	if (info.status)
	{
		std::cout << ansi_string::BOLD
		          << ansi_string::BACKGROUND_BRIGHT_GREEN
		          << " pass "
		          << ansi_string::RESET;
	}
	else
	{
		std::cout << ansi_string::BOLD
		          << ansi_string::BACKGROUND_DARK_RED
		          << " fail "
		          << ansi_string::RESET
		          << " "
		          << info.file
		          << "(" << info.line << ") ";
	}
	std::cout << " "
	          << info.expression
	          << std::endl;
}

static size_t unittest_num_fails(void)
{
	size_t fails = 0;

	for (size_t i = 0; i < unittest_info.size(); i++)
	{
		if (!unittest_info[i].status)
		{
			fails++;
		}
	}
	return fails;
}

void unittest_init(const std::string& name)
{
	unittest_name = name;
	unittest_info.clear();
}

int unittest_finish(void)
{
	const size_t fails = unittest_num_fails();

	if (fails)
	{
		for (size_t i = 0; i < unittest_info.size(); i++)
		{
			unittest_print(unittest_info[i]);
		}

		std::cout
		    << ansi_string::STYLE_ERROR
		    << " "
		    << fails << " / " << unittest_info.size()
		    << " TESTS FAILED FOR "
		    << unittest_name
		    << ansi_string::RESET
		    << std::endl;
		return -1;
	}
	std::cout
	    << ansi_string::STYLE_SUCCESS
	    << " ALL " << unittest_info.size() << " TESTS PASSED FOR "
	    << unittest_name << " "
	    << ansi_string::RESET
	    << std::endl;
	unittest_name = "";
	unittest_info.clear();

	return 0;
}

void unittest_check(const bool status, const std::string& expression, const std::string& file, const size_t line)
{
	if (unittest_name.empty())
	{
		throw std::runtime_error("unit test module name not defined");
	}

	unittest_info_t info;
	info.expression = expression;
	info.status = status;
	info.file = file;
	info.line = line;
	unittest_info.push_back(info);
}
