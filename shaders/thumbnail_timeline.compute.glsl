// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#version 430 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(binding = 0) uniform sampler3D thumbnail_volume;
layout(binding = 1, rgba8) writeonly uniform image2D timeline_image;

void main()
{
	ivec2 output_position = ivec2(gl_GlobalInvocationID.xy);
	ivec2 output_size = imageSize(timeline_image);
	ivec3 source_size = textureSize(thumbnail_volume, 0);

	if (any(greaterThanEqual(output_position, output_size)))
	{
		return;
	}

	vec3 sum = vec3(0.0);
	for (int column = 0; column < source_size.x; ++column)
	{
		ivec3 source_position = ivec3(column, output_position.y, output_position.x);
		sum += texelFetch(thumbnail_volume, source_position, 0).rgb;
	}

	vec3 average = sum / float(source_size.x);
	imageStore(timeline_image, output_position, vec4(average, 1.0));
}