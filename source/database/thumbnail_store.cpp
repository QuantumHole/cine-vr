// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnail_store.h"
#include "application.h"

#include <iostream>
#include <mutex>
#include <set>
#include <thread>
#include <stdexcept>
#include <string>
#include <limits>
#include <algorithm>

static std::mutex thumbnail_jobs_mutex;
static std::set<std::string> thumbnail_jobs;

static Thumbnail mix_frames(const Thumbnail& thumbstrip)
{
	Thumbnail timeline;

	if ((thumbstrip.width <= 0) ||
	    (thumbstrip.height <= 0) ||
	    (thumbstrip.stride <= 0) ||
		(thumbstrip.pixels.size() < thumbstrip.width * thumbstrip.height * 3))
	{
		return timeline;
	}

	const size_t numFrames = thumbstrip.pixels.size() / (thumbstrip.height * thumbstrip.stride);
	timeline.width = numFrames;
	timeline.height = thumbstrip.height;
	timeline.stride = timeline.width * 3;
	timeline.timestampMs = -1;
	timeline.pixels.resize(timeline.stride * timeline.height);

	for (size_t row = 0; row < static_cast<size_t>(thumbstrip.height) * numFrames; row++)
	{
		const size_t source_offset = row * thumbstrip.stride;

		const size_t target_x = row / thumbstrip.height;
		const size_t target_y = row % thumbstrip.height;
		const size_t targetOffset = (target_y * timeline.stride) + (target_x * 3);

		for (size_t channel = 0; channel < 3; channel++)
		{
			uint64_t sum = 0;
			for (size_t column = 0; column < thumbstrip.width; column++)
			{
				const size_t so = source_offset + column * 3 + channel;
				sum += thumbstrip.pixels[so];
			}

			timeline.pixels[targetOffset + channel] =
				static_cast<uint8_t>((sum + thumbstrip.width / 2) /	thumbstrip.width);
		}
	}

	return timeline;
}

static void generate_thumbnails(const std::string& video_file, size_t video_id)
{
	try
	{
		ThumbnailGenerator generator(video_file);
		const std::vector<Thumbnail> thumbnails = generator.generate();

		std::cout << "received " << thumbnails.size() << " thumbnails for " << video_file << std::endl;
		const SQLiteDB& database = Application::instance().database();

		if (video_id == 0)
		{
			video_id = database.store_video(video_file, static_cast<float>(generator.duration()));
		}

		// store the thumbnails as a single 3D volume
		// width and height are the same as the individual thumbnails
		// size of pixels is width * height * number of thumbnails * 3 (RGB)
		const SQLiteDB::format_t tn_format = SQLiteDB::FORMAT_RGB24;    // uncompressed 24bit RGB values
		Thumbnail thumbstrip;
		for (const Thumbnail& thumbnail : thumbnails)
		{
			thumbstrip.width = thumbnail.width;
			thumbstrip.height = thumbnail.height;
			thumbstrip.stride = thumbnail.width * 3;
			thumbstrip.pixels.insert(thumbstrip.pixels.end(), thumbnail.pixels.begin(), thumbnail.pixels.end());
		}
		database.store_thumbnail(
			video_id, -2.0f, tn_format,
			static_cast<size_t>(thumbstrip.width),
			static_cast<size_t>(thumbstrip.height),
			thumbnails.size(),
			thumbstrip.pixels);

		const Thumbnail timeline = mix_frames(thumbstrip);
		std::cout << "received timeline " << timeline.width << "x" << timeline.height << " for " << video_file << std::endl;
	}
	catch (const std::exception& error)
	{
		std::cerr << "Failed to generate thumbnails for " << video_file << ": " << error.what() << std::endl;
	}
	catch (...)
	{
		std::cerr << "Failed to generate thumbnails for " << video_file << std::endl;
	}

	std::lock_guard<std::mutex> lock(thumbnail_jobs_mutex);
	thumbnail_jobs.erase(video_file);
}

ThumbnailStore::ThumbnailStore(const std::string& file_path) :
	m_file_path(file_path)
{
}

Thumbnail ThumbnailStore::get_timeline(void) const
{
	Thumbnail thumbnail;

	try
	{
		const SQLiteDB& database = Application::instance().database();

		float duration = 0.0f;
		const size_t video_id = database.read_video(m_file_path, duration);

		if (video_id)
		{
			SQLiteDB::format_t format = SQLiteDB::FORMAT_RGB24;
			size_t width = 0;
			size_t height = 0;
			size_t slices = 0;
			std::vector<uint8_t> data;
			database.read_thumbnail(video_id, -2.0f, format, width, height, slices, data);

			if ((format == SQLiteDB::FORMAT_RGB24) && (width > 0) && (height > 0) && (slices > 0) &&
			    (width <= std::numeric_limits<size_t>::max() / 3))
			{
				const size_t stride = width * 3;
				if ((height <= std::numeric_limits<size_t>::max() / stride) &&
				    (slices <= std::numeric_limits<size_t>::max() / (stride * height)) &&
				    (data.size() == stride * height * slices))
				{
					Thumbnail thumbstrip;
					thumbstrip.width = width;
					thumbstrip.height = height;
					thumbstrip.stride = stride;
					thumbstrip.pixels = std::move(data);
					thumbnail = mix_frames(thumbstrip);
				}
			}
		}

		if (thumbnail.pixels.empty())
		{
			std::cout << m_file_path << ": No thumbnail found for video_id: " << video_id << ", generating..." << std::endl;
			std::lock_guard<std::mutex> lock(thumbnail_jobs_mutex);

			if (thumbnail_jobs.insert(m_file_path).second)
			{
				try
				{
					std::thread(generate_thumbnails, m_file_path, video_id).detach();
				}
				catch (...)
				{
					thumbnail_jobs.erase(m_file_path);
					throw;
				}
			}
		}
	}
	catch (const std::exception& error)
	{
		std::cerr << "Failed to load thumbnail for " << m_file_path << ": " << error.what() << std::endl;
	}
	catch (...)
	{
		std::cerr << "Failed to load thumbnail for " << m_file_path << std::endl;
	}

	return thumbnail;
}

ThumbnailVolume ThumbnailStore::get_thumbnail_volume(void) const
{
	ThumbnailVolume volume;
	float duration = 0.0f;
	const SQLiteDB& database = Application::instance().database();
	const size_t video_id = database.read_video(m_file_path, duration);

	if (!video_id)
	{
		return volume;
	}

	SQLiteDB::format_t format = SQLiteDB::FORMAT_RGB24;
	size_t width = 0;
	size_t height = 0;
	size_t slices = 0;
	std::vector<uint8_t> pixels;
	database.read_thumbnail(video_id, -2.0, format, width, height, slices, pixels);

	if ((format != SQLiteDB::FORMAT_RGB24) || (width == 0) || (height == 0) || (slices == 0) ||
	    (pixels.size() != width * height * slices * 3))
	{
		return volume;
	}

	volume.duration = duration;
	volume.size = glm::uvec3(
		static_cast<unsigned int>(width),
		static_cast<unsigned int>(height),
		static_cast<unsigned int>(slices));
	volume.pixels = pixels;

	return volume;
}
