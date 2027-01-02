// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UI_INPUT_H
#define UI_INPUT_H

#include <glm/glm.hpp>

/** Input state used to interact with a user-interface element. */
struct UiInput
{
	/** Origin of the pointer ray in the UI coordinate space. */
	glm::vec3 ray_origin;
	/** Direction of the pointer ray. */
	glm::vec3 ray_direction;
	/** Two-dimensional controller axis input. */
	glm::vec2 axis;
	/** Whether the primary interaction control is currently pressed. */
	bool pressed;
	/** Whether the primary interaction control was released. */
	bool released;

	/** Initializes an idle input state with a forward-facing pointer ray. */
	UiInput(void) :
		ray_origin(0.0f),
		ray_direction(0.0f, 0.0f, -1.0f),
		axis(0.0f),
		pressed(false),
		released(false)
	{
	}
};

#endif
