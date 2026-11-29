// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UI_INPUT_H
#define UI_INPUT_H

#include <glm/glm.hpp>

struct UiInput
{
	glm::vec3 ray_origin;
	glm::vec3 ray_direction;
	glm::vec2 axis;
	bool pressed;
	bool released;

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
