// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLAYER_H
#define PLAYER_H

#include "opengl/gl_context.h"
#include "opengl/texture_render_target.h"

#include <string>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <vector>

/** Controls mpv playback and renders video frames into an OpenGL texture. */
class Player
{
	public:
		/** Metadata for one audio or subtitle track. */
		struct track_t
		{
			int64_t id;           ///< mpv track identifier.
			std::string title;    ///< Track title, when available.
			std::string language; ///< Track language tag, when available.
			bool selected;        ///< Whether this track is currently selected.
		};

	private:
		TextureRenderTarget m_render_target; ///< Render target attached to the current video frame texture.
		size_t m_video_texture_id;           ///< RenderManager identifier of the video texture.
		GLuint m_video_textures[2];          ///< Double-buffered OpenGL video textures.
		glm::uvec2 m_texture_sizes[2];       ///< Dimensions of the double-buffered textures.
		int m_display_texture_index;         ///< Index of the texture currently displayed.
		int m_pending_texture_index;         ///< Index of the texture awaiting display.
		GLsync m_render_fence;               ///< Fence signaling completion of rendering.
		GLsync m_texture_read_fences[2];     ///< Fences signaling completion of texture reads.
		double m_playtime;                   ///< Current playback time in seconds.
		double m_duration;                   ///< Media duration in seconds.
		std::string m_title;                 ///< Current media title.
		glm::uvec2 m_size;                   ///< Current video frame dimensions.
		bool m_playing;                      ///< Whether playback is active.

		std::thread m_render_thread;         ///< Background video-rendering thread.
		std::atomic<bool> m_thread_running;  ///< Whether the rendering thread is running.
		std::atomic<bool> m_wakeup;          ///< Whether the rendering thread has been signaled.
		std::mutex m_wakeup_mutex;           ///< Synchronizes rendering-thread wakeups.
		std::condition_variable m_wakeup_cv; ///< Wait condition for rendering-thread wakeups.

		GLContext* m_main_context;           ///< Main-thread context shared with the renderer.
		GLContext m_render_context;          ///< OpenGL context used by the rendering thread.
		struct mpv_handle* m_context;        ///< mpv playback handle.
		struct mpv_render_context* m_render; ///< mpv OpenGL render context.
		bool m_initialized;                  ///< Whether mpv and its render context are initialized.

		/** Runs the background loop that renders video frames. */
		void render_thread(void);

		/** Entry point that starts the render loop for a player instance.
		 * @param player Player instance whose rendering thread is starting
		 */
		static void thread_starter(Player* player);

		/** Handles mpv event notifications.
		 * @param ctx Opaque pointer to the player instance
		 */
		static void on_mpv_events(void* ctx);

		/** Signals that mpv has new frame content to render.
		 * @param ctx Opaque pointer to the player instance
		 */
		static void on_render_update(void* ctx);

		/** Copy construction is disabled because the player owns thread and decoder state.
		 * @param other Player whose state would otherwise be copied
		 */
		Player(const Player& other);

		/** Copy assignment is disabled because the player owns thread and decoder state.
		 * @param other Player whose state would otherwise be assigned
		 * @return Reference to this player (assignment is unavailable)
		 */
		Player& operator=(const Player& other);

		/** Starts the background rendering thread. */
		void start_render_thread(void);

		/** Signals and joins the background rendering thread. */
		void stop_render_thread(void);

		/** Sets an mpv option.
		 * @param key Option name
		 * @param value Option value
		 */
		void set_option(const std::string& key, const std::string& value) const;

		/** Reads available tracks filtered by their mpv track type.
		 * @param type mpv track type, such as audio or subtitle
		 * @return Matching track metadata
		 */
		std::vector<track_t> tracks_by_type(const std::string& type) const;

	public:
		/** Constructs a player and initializes its playback/rendering state. */
		explicit Player(void);

		/** Stops playback and releases mpv, thread, and OpenGL resources. */
		~Player(void);

		/** Opens media and connects its video output to an OpenGL texture.
		 * @param file_name Path or URL of the media to open
		 * @param main_context Main OpenGL context shared with the render thread
		 * @param video_texture_id RenderManager texture identifier for video output
		 */
		void open_file(const std::string& file_name, GLContext& main_context, const size_t video_texture_id);

		/** Closes the current media and stops playback. */
		void close(void);

		/** Starts or resumes playback. */
		void play(void);

		/** Pauses playback. */
		void pause(void);

		/** Stops playback and resets the current media position. */
		void stop(void);

		/** Begins a video frame render/update cycle. */
		void begin_frame(void);

		/** Completes the current video frame render/update cycle. */
		void end_frame(void);

		/** Seeks relative to the current playback position.
		 * @param step Relative seek distance in seconds
		 */
		void jump(const float step);

		/** Sets playback volume.
		 * @param vol Volume value passed to mpv
		 */
		void set_volume(const float vol);

		/** Reports whether media is currently playing.
		 * @return True when playback is active
		 */
		bool is_playing(void) const;

		/** Returns the current media duration.
		 * @return Duration in seconds
		 */
		float duration(void) const;

		/** Returns the current media position.
		 * @return Playback time in seconds
		 */
		float playtime(void) const;

		/** Returns the current playback volume.
		 * @return Volume value reported by mpv
		 */
		float volume(void) const;

		/** Returns available audio tracks.
		 * @return Audio track metadata
		 */
		std::vector<track_t> audio_tracks(void) const;

		/** Returns available subtitle tracks.
		 * @return Subtitle track metadata
		 */
		std::vector<track_t> subtitle_tracks(void) const;

		/** Selects an audio track.
		 * @param id mpv identifier of the audio track
		 */
		void set_audio_track(const int64_t id);

		/** Selects or disables a subtitle track.
		 * @param id mpv identifier of the subtitle track; a negative value disables subtitles
		 */
		void set_subtitle_track(const int64_t id);

		/** Processes pending mpv events and updates player state. */
		void handle_events(void);

		/** Binds the video texture for sampling. */
		void bind(void) const;

		/** Unbinds the video texture. */
		void unbind(void) const;
};

#endif
