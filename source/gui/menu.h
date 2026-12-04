// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MENU_H
#define MENU_H

#include "line_panel.h"
#include "ui_input.h"
#include "menu_command_handler.h"
#include "font_renderer.h"
#include "database/thumbnail_generator.h"
#include <map>

/** Builds and manages the application's interactive menus and file browser. */
class Menu
{
	private:
		/** list of available menus. */
		typedef enum
		{
			MENU_NONE,             ///< no menu
			MENU_MAIN,             ///< main menu with player buttons
			MENU_TILING,           ///< tiling selection
			MENU_PROJECTION,       ///< projection selection
			MENU_SETTINGS,         ///< video settings menu
			MENU_FILE_MANAGER,     ///< file manager
			MENU_SELECT_AUDIO,     ///< audio track selection
			MENU_SELECT_SUBTITLE   ///< subtitle track selection
		}
		menu_t;

		std::map<action_t, Panel*> m_panel;  ///< Menu panels indexed by their actions.
		MenuCommandHandler& m_commands;     ///< Handler that executes selected menu commands.
		Shape m_points;                     ///< Geometry used to visualize menu interaction points.
		menu_t m_submenu;                   ///< Currently active submenu.
		glm::mat4 m_hmd_pose;               ///< Latest HMD pose used to position and orient the menu.
		action_t m_focus;                   ///< Action currently under pointer focus.
		bool m_debounce;                    ///< Prevents repeated activation from one input.
		bool m_playable;                    ///< Whether playback-specific controls should be shown.
		std::string m_current_directory;    ///< Directory currently displayed by the file browser.
		std::map<std::string, size_t> m_preview_textures; ///< Cached preview textures indexed by media path.
		/** Cached data for a timeline preview volume. */
		struct preview_volume_t
		{
			/** Initializes an empty preview volume record. */
			preview_volume_t(void) :
				texture(0),
				size(0, 0, 0),
				duration(0.0f)
			{
			}
			size_t texture;      ///< OpenGL texture identifier for the preview volume.
			glm::uvec3 size;     ///< Preview dimensions in pixels and slices.
			float duration;      ///< Duration of the associated media, in seconds.
		};
		std::map<std::string, preview_volume_t> m_preview_volumes; ///< Cached volumes indexed by media path.
		const std::string menu_graphics_extension; ///< Filename extension used for menu graphics.

		/** Creates panels for the supplied menu actions.
		 * @param actions Actions to add to the current menu
		 */
		void create_button_panel(const std::vector<action_t>& actions);
		/** Creates geometry used to display menu interaction points. */
		void create_points(void);
		/** Adds subdirectories of the current directory to a file-list panel.
		 * @param panel Panel that receives the directory rows
		 */
		void list_directories(LinePanel& panel) const;
		/** Adds files in the current directory to a file-list panel.
		 * @param panel Panel that receives the file rows
		 */
		void list_files(LinePanel& panel);
		/** Loads a cached video thumbnail.
		 * @param video_file Path of the video file
		 * @return Loaded thumbnail, or an empty thumbnail when unavailable
		 */
		Thumbnail load_thumbnail(const std::string& video_file) const;

		/** Creates the main playback menu. */
		void main_menu(void);
		/** Creates the video tiling selection menu. */
		void tiling_menu(void);
		/** Creates the projection selection menu. */
		void projection_menu(void);
		/** Creates the video settings menu. */
		void settings_menu(void);
		/** Creates the audio-track selection menu. */
		void select_audio_menu(void);
		/** Creates the subtitle-track selection menu. */
		void select_subtitle_menu(void);
		/** Creates the file-browser menu. */
		void file_menu(void);
		/** Dispatches the action associated with a menu button.
		 * @param action Action to dispatch
		 */
		void handle_button_action(const action_t action);

	public:
		/** Constructs a menu that forwards selected commands to a handler.
		 * @param commands Command handler receiving menu actions
		 */
		explicit Menu(MenuCommandHandler& commands);
		/** Releases panels and cached menu resources. */
		~Menu(void);

		/** Reports whether a menu page is currently active.
		 * @return True when a menu is active
		 */
		bool active(void) const;

		/** Initializes menu geometry and panels. */
		void init(void);
		/** Removes the current menu panels and resets menu state. */
		void clear(void);
		/** Sets whether playback-specific controls should be shown.
		 * @param playable Whether the current content can be played
		 */
		void set_playable(const bool playable);
		/** Processes menu input using the current HMD pose.
		 * @param hmd Current HMD transform
		 * @param input Current UI input state
		 */
		void process_input(const glm::mat4& hmd, const UiInput& input);
		/** Draws the active menu and its panels. */
		void draw(void) const;
};

#endif
