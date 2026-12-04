// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef THUMBNAIL_STORE_H
#define THUMBNAIL_STORE_H

#include "thumbnail_generator.h"

#include <glm/glm.hpp>
#include <string>
#include <vector>

/** Packed timeline thumbnail image containing one vertical slice per sampled frame. */
struct ThumbnailVolume
{
	/** Initializes an empty volume with zero dimensions and duration. */
	ThumbnailVolume(void) :
		size(0, 0, 0),
		duration(0.0),
		pixels()
	{
	}
	/** Volume dimensions in pixels: slice width, thumbnail height, and slice count. */
	glm::uvec3 size;
	/** Duration of the source video in seconds. */
	float duration;
	/** RGB24 pixel data for all slices, stored consecutively. */
	std::vector<uint8_t> pixels;
};

/** Loads cached thumbnails for a video and schedules generation when a thumbnail is missing. */
class ThumbnailStore
{
	private:
		/** Path of the video whose thumbnails are accessed. */
		const std::string m_file_path;

	public:
		/** Creates a store interface for the specified video file.
		 * @param file_path Path to the video file associated with the thumbnails
		 */
		explicit ThumbnailStore(const std::string& file_path);

		/** Loads the cached thumbnail nearest to the requested timestamp.
		 * If no usable cached thumbnail exists, generation is scheduled asynchronously and an empty thumbnail is returned.
		 * @param timestamp Requested video timestamp in seconds
		 * @return Cached thumbnail, or an empty thumbnail when unavailable
		 */
		Thumbnail get_thumbnail(const float timestamp) const;
		/** Loads all cached thumbnail slices as a packed RGB24 timeline volume.
		 * @return Thumbnail volume, or an empty volume when no valid cached data exists
		 */
		ThumbnailVolume get_thumbnail_volume(void) const;
};

#endif
