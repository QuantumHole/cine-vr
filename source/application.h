// SPDX-FileCopyrightText: 2026, 2027 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPLICATION_H
#define APPLICATION_H

#define GL_GLEXT_PROTOTYPES

#include "opengl/framebuffer.h"
#include "util/openvr_interface.h"
#include "util/enum_iterator.h"
#include "opengl/render_manager.h"
#include "gui/controller.h"
#include "gui/menu.h"
#include "gui/projection.h"
#include "player/player.h"
#include "database/sqlitedb.h"
#include "opengl/gl_context.h"

/** Main application coordinating windowing, VR rendering, menus, and media playback. */
class Application : public MenuCommandHandler
{
	private:
		/** Identifies the kind of content currently displayed by the application. */
		typedef enum
		{
			SOURCE_NONE,     ///< No content is displayed.
			SOURCE_IMAGE,    ///< A raster image is displayed.
			SOURCE_VIDEO,    ///< A video is displayed.
			SOURCE_VECTOR    ///< A vector graphic is displayed.
		}
		source_t;

		/** Pointer to the single application instance, or null before it is created. */
		static Application* m_instance;
		/** Name used to identify the application and its database. */
		const std::string m_app_name;
		/** Persistent database containing application settings. */
		const SQLiteDB m_database;
		/** Whether the main application loop should continue running. */
		bool m_Running;
		/** OpenGL context used by the main application thread. */
		GLContext m_main_context;
		/** GLFW window used to host the application. */
		GLFWwindow* m_window;
		/** Functions and state for communicating with OpenVR. */
		OpenVRInterface m_vr;
		/** Identifier of the shader set currently used to render the scene. */
		size_t m_scene_shader;
		/** OpenGL texture identifier for the displayed image. */
		size_t m_image_texture;
		/** OpenGL texture identifier for the displayed video. */
		size_t m_video_texture;
		/** Identifier of the shape set used to render the scene. */
		size_t m_scene_shape_set;
		/** Identifier of the compound renderable used to render the scene. */
		size_t m_scene_renderable;
		/** Whether the scene resources have been initialized and are ready to render. */
		bool m_scene_ready;
		/** Controllers indexed by their OpenVR tracked-device identifiers. */
		std::map<vr::TrackedDeviceIndex_t, Controller> m_controller;
		/** Framebuffer objects used to render the individual eyes. */
		std::vector<Framebuffer> m_framebuffer;
		/** Menu that handles user interaction. */
		Menu m_menu;
		/** Projection settings used to display the current content. */
		Projection m_projection;
		/** Shape set for the currently displayed vector graphic, if any. */
		std::unique_ptr<ShapeSet> m_vector;
		/** Position used as the HMD's reference origin. */
		glm::vec3 m_hmd_reference_pos;
		/** Orientation used as the HMD's reference orientation. */
		glm::quat m_hmd_reference_rot;
		/** Path of the currently displayed file. */
		std::string m_current_file_name;
		/** Playback jump distance in seconds for forward and backward commands. */
		const float m_jump_step;
		/** Kind of content currently displayed. */
		source_t m_source;
		/** Media player used for video playback. */
		Player m_player;
		/** Current application window dimensions in pixels. */
		static glm::uvec2 m_window_size;

		/** Updates the cached window dimensions after a GLFW resize event.
		 * @param window GLFW window that generated the callback
		 * @param width New window width in pixels
		 * @param height New window height in pixels
		 */
		static void framebuffer_size_callback(GLFWwindow* window, int width, int height);

		/** Constructs the application and initializes its owned components. */
		Application(void);

		/** Copy construction is disabled because the application is a singleton.
		 * @param other Application instance that would otherwise be copied
		 */
		Application(const Application& other) = delete;

		/** Copy assignment is disabled because the application is a singleton.
		 * @param other Application instance whose state would otherwise be assigned
		 * @return Reference to this application (assignment is unavailable)
		 */
		Application& operator=(const Application& other) = delete;

		/** Loads the saved HMD reference position and orientation from the database. */
		void init_camera_pose(void);

		/** Sets the current HMD pose as the reference pose and saves it to the database. */
		void reset_reference(void);

		/** Resolves a path against the current working directory.
		 * @param relative Path to append to the current working directory
		 * @return Combined path
		 */
		std::string make_absolute(const std::string& relative);
		/** Finds the adjacent file in the current file's directory.
		 * @param step Direction of traversal: negative for the preceding file, positive for the next
		 * @return Path of the adjacent file, or the current path if no adjacent file is available
		 */
		std::string file_step(const int32_t step);

		/** Configures the scene shader for the requested eye and projection layout.
		 * @param shader Shader set to configure
		 * @param eye HMD eye for which the shader is being configured
		 */
		void setup_shader(const ShaderSet& shader, const vr::Hmd_Eye eye);
		/** Updates scene transforms using the supplied HMD pose.
		 * @param hmdPose Current HMD pose matrix
		 */
		void setup_hmd(const glm::mat4& hmdPose);

	public:
		/** Returns the singleton application instance, creating it on first access.
		 * @return Reference to the application instance
		 */
		static Application& instance(void);

		/** Releases the application instance and its owned resources. */
		~Application(void) override;

		/** Returns the configured application name.
		 * @return Application name
		 */
		const std::string& app_name(void) const;

		/** Initializes and runs the application loop.
		 * @return Process exit status
		 */
		int run(void);

		/** Requests that the application loop terminate. */
		void quit(void);

		/** Seeks backward by the configured jump step. */
		void player_backward(void);

		/** Seeks forward by the configured jump step. */
		void player_forward(void);

		/** Pauses media playback. */
		void player_pause(void);

		/** Toggles media playback between playing and paused states. */
		void player_play(void);

		/** Opens the preceding file in the current file's directory, when available. */
		void player_previous(void);

		/** Opens the next file in the current file's directory, when available. */
		void player_next(void);

		/** Opens the specified file for playback or display.
		 * @param file_name Path to the file to open
		 */
		void player_open_file(const std::string& file_name);

		/** Displays the desktop. */
		void show_desktop(void);

		/** Select a desktop window to display. */
		void desktop_window_selection(void);

		/** Returns the media player owned by the application.
		 * @return Mutable reference to the player
		 */
		Player& player(void);

		/** Returns the application database.
		 * @return Constant reference to the database
		 */
		const SQLiteDB& database(void) const;

		/** Returns the path of the currently opened file.
		 * @return Current file path, or an empty string if no file is open
		 */
		const std::string& current_file_name(void) const;

		/** Returns the projection settings used by the application.
		 * @return Mutable reference to the projection settings
		 */
		Projection& projection(void);

		/** Returns the shader set currently used by the scene.
		 * @return Mutable reference to the current shader set
		 */
		ShaderSet& shader(void);

		/** Applies the current projection settings to the scene and its render resources. */
		void update_projection(void);
		/** Executes an action dispatched by the user interface menu.
		 * @param action Action selected by the user
		 * @param argument Optional string argument associated with the action
		 * @param value Optional numeric value associated with the action
		 */
		void execute_menu_command(const action_t action, const std::string& argument, const float value) override;
};

#endif
