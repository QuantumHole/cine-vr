// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef THUMBNAIL_GENERATOR_H
#define THUMBNAIL_GENERATOR_H

#include <cstdint>
#include <string>
#include <vector>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}

/** Video frame converted to the pixel format used by the thumbnail pipeline. */
struct Thumbnail
{
	int width = 0;                       ///< Image width in pixels.
	int height = 0;                      ///< Image height in pixels.
	int stride = 0;                      ///< Number of bytes in one image row.
	int64_t timestampMs = 0;             ///< Timestamp of the source frame in milliseconds from the video start.
	std::vector<uint8_t> pixels = {};    ///< Interleaved RGB24 pixel data, with stride bytes per row.
};

/** Decodes a video file and generates sampled, scaled RGB thumbnails from its frames. */
class ThumbnailGenerator
{
	public:
		/** Opens a video file and initializes its best video stream and decoder.
		 * @param file_path Path to the video file
		 */
		explicit ThumbnailGenerator(const std::string& file_path);

		/** Returns the duration of the selected video stream.
		 * @return Video duration in seconds
		 */
		double duration(void) const;

		/** Decodes the video and generates thumbnails at the selected time intervals.
		 * @return Generated thumbnails ordered by timestamp
		 */
		std::vector<Thumbnail> generate(void);

	private:
		/** Fixed height used for every generated thumbnail, in pixels. */
		const size_t m_thumbnail_height;
		/** Path of the video file being decoded. */
		const std::string m_file_path;
		/** Video duration in FFmpeg time-base units (microseconds). */
		int64_t m_duration;
		/** Interval between generated thumbnails, in microseconds. */
		int64_t m_stepsize;
		/** Thumbnails accumulated during decoding. */
		std::vector<Thumbnail> m_thumbnails;
		/** Presentation timestamp of the beginning of the selected stream. */
		int64_t m_start_pts;
		/** FFmpeg demuxer context opened for the video file. */
		AVFormatContext* m_file_format;
		/** Alias of the demuxer context used for video-stream operations. */
		AVFormatContext* m_stream_format;
		/** Presentation timestamp at which the next thumbnail should be sampled, in microseconds from stream start. */
		int64_t m_next_thumbnail_pts;
		/** FFmpeg packet buffer used to read encoded stream data. */
		AVPacket* m_packet;
		/** Index of the selected video stream in the demuxer context. */
		int m_video_stream_index;
		/** Selected video stream metadata. */
		AVStream* m_stream;
		/** FFmpeg decoder context for the selected video stream. */
		AVCodecContext* m_codec;
		/** FFmpeg frame buffer for decoded video frames. */
		AVFrame* m_frame;

		/** Copy construction is disabled because this object owns FFmpeg resources.
		 * @param other Generator whose resources would otherwise be copied
		 */
		ThumbnailGenerator(const ThumbnailGenerator& other) = delete;

		/** Copy assignment is disabled because this object owns FFmpeg resources.
		 * @param other Generator whose state would otherwise be assigned
		 * @return Reference to this generator (assignment is unavailable)
		 */
		ThumbnailGenerator& operator=(const ThumbnailGenerator& other) = delete;

		/** Determines the interval between thumbnails using a logarithmic duration-to-width mapping.
		 * The target timeline width ranges from the thumbnail height for a one-second video to
		 * 1000 samples for a four-hour video. All time values use microseconds.
		 * @param duration Total video duration in microseconds
		 * @return Interval between thumbnails in microseconds, or 0 for videos shorter than one second
		 */
		int64_t time_step(const int64_t duration) const;

		/** Checks the decoded frame timestamp and generates a thumbnail when its interval is due. */
		void process_frame(void);

		/** Scales a decoded frame to the thumbnail height and converts it to RGB24.
		 * @param frame Decoded frame to scale
		 * @param timestamp_ms Frame timestamp relative to the video start, in milliseconds
		 * @return Scaled thumbnail containing RGB24 pixels and the supplied timestamp
		 */
		Thumbnail scale_frame(const AVFrame* frame, int64_t timestamp_ms) const;

		/** Receives available decoded frames and passes each frame to the thumbnail sampler.
		 * @return FFmpeg status code: AVERROR(EAGAIN) when more packets are needed or AVERROR_EOF at end of stream
		 */
		int receiveFrames(void);
};

#endif
