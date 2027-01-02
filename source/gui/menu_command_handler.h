// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MENU_COMMAND_HANDLER_H
#define MENU_COMMAND_HANDLER_H

#include "action.h"
#include <string>

/** Interface for objects that execute commands selected through a menu. */
class MenuCommandHandler
{
	public:
		/** Destroys the command handler through its interface. */
		virtual ~MenuCommandHandler(void);
		/** Executes a menu action with its optional string and numeric arguments.
		 * @param action Action selected by the user
		 * @param argument Optional textual argument associated with the action
		 * @param value Optional numeric argument associated with the action
		 */
		virtual void execute_menu_command(const action_t action, const std::string& argument, const float value) = 0;
};

#endif
