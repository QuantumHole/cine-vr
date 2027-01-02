// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <string>

extern void unittest_init(const std::string& name);
extern int unittest_finish(void);
extern void unittest_check(const bool status, const std::string& expression, const std::string& file, const size_t line);

#define CHECK(x) unittest_check((x), (#x), __FILE__, __LINE__)
