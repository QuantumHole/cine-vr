// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MENU_COMMAND_HANDLER_H
#define MENU_COMMAND_HANDLER_H

#include "action.h"
#include <string>

class MenuCommandHandler
{
	public:
		virtual ~MenuCommandHandler(void);
		virtual void execute_menu_command(const action_t action, const std::string& argument, const float value) = 0;
};

#endif
