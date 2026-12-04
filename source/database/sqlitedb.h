// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SQLITEDB_H
#define SQLITEDB_H

#include <string>
#include <vector>
#include <sqlite3.h>
#include <glm/glm.hpp>

/** SQLite database interface for storing video metadata, thumbnails, and configuration. */
class SQLiteDB
{
	private:
		/** Handle for the open SQLite database connection. */
		sqlite3* m_db;

		/** Copy construction is disabled to keep ownership of the database connection unique.
		 * @param other Database object that would otherwise be copied
		 */
		SQLiteDB(const SQLiteDB& other);

		/** Copy assignment is disabled to keep ownership of the database connection unique.
		 * @param other Database object whose state would otherwise be assigned
		 * @return Reference to this database object (assignment is unavailable)
		 */
		SQLiteDB& operator=(const SQLiteDB& other);

		/** Executes an SQL command that does not require result rows.
		 * @param command SQL command to execute
		 */
		void run_command(const std::string& command) const;

		/** Reads the schema version recorded in the SQLite database.
		 * @return Current database schema version
		 */
		size_t database_version(void) const;

		/** Creates the initial database schema and records schema version 1. */
		void update_database_v1(void) const;

		/** Migrates schema version 1 by adding the thumbnail slice-count column. */
		void update_database_v2(void) const;

		/** Migrates schema version 2 by consolidating each video's thumbnails. */
		void update_database_v3(void) const;

		/** Migrates schema version 3 by adding eye-switching and monoscopic settings. */
		void update_database_v4(void) const;

		/** Migrates schema version 4 by creating the screen definitions table. */
		void update_database_v5(void) const;

		/** Applies all required schema migrations to bring the database up to date. */
		void update_database(void) const;

		/** Prepares an SQL statement and verifies its number of bind parameters.
		 * @param statement SQL statement to prepare
		 * @param num_params Expected number of bind parameters in the statement
		 * @return Prepared SQLite statement; ownership is transferred to the caller
		 */
		sqlite3_stmt* prepare_statement(const std::string& statement, const size_t num_params) const;

		/** Executes a prepared statement that is expected not to return result rows.
		 * @param statement Prepared SQLite statement to execute and finalize
		 */
		void run_statement(sqlite3_stmt* statement) const;

		/** Looks up a video record by its content hash.
		 * @param hash Content hash used to identify the video
		 * @return Matching video ID, or 0 if no record matches
		 */
		size_t get_video_id_from_hash(const std::string& hash) const;

		/** Looks up a video record by its stored filename.
		 * @param filename Filename to search for
		 * @return Matching video ID, or 0 if no record matches
		 */
		size_t get_video_id_from_name(const std::string& filename) const;

		/** Finds a video by filename, falling back to its content hash when needed.
		 * @param filename Path of the video file to identify
		 * @return Matching video ID, or 0 if no record matches
		 */
		size_t get_video_id(const std::string& filename) const;

		/** Calculates a SHA-256 checksum for identifying a file.
		 * The checksum uses a 1 MiB chunk centered within the file, or the entire file
		 * when it is smaller than 1 MiB.
		 * @param path Path of the source file
		 * @return Lowercase hexadecimal SHA-256 digest
		 */
		std::string checksum_file(const std::string& path) const;

	public:
		/** Encoding formats supported by thumbnail records. */
		typedef enum
		{
			FORMAT_RGB24,      ///< Uncompressed 24-bit RGB pixel data.
			FORMAT_JPEG,       ///< JPEG-compressed data, intended for regular thumbnails.
			FORMAT_PNG,        ///< PNG-compressed data, intended for timeline previews.
			FORMAT_WEBP        ///< WebP format identifier; encoding and decoding are not supported yet.
		}
		format_t;

		/** Opens or creates the application database and applies pending schema migrations.
		 * The database file is stored in the user's configuration directory.
		 * @param name Application name used to form the database filename
		 */
		explicit SQLiteDB(const std::string& name);

		/** Closes the database connection owned by this object. */
		~SQLiteDB(void);

		/** Reads the persisted camera pose and cursor size.
		 * @param position Receives the camera position
		 * @param rotation Receives the camera orientation
		 * @param cursor_size Receives the cursor size
		 */
		void read_camera(glm::vec3& position,
		                 glm::quat& rotation,
		                 float& cursor_size) const;

		/** Stores the camera pose and cursor size, replacing the existing values.
		 * @param position Camera position to store
		 * @param rotation Camera orientation to store
		 * @param cursor_size Cursor size to store
		 */
		void store_camera(const glm::vec3& position,
		                  const glm::quat& rotation,
		                  const float& cursor_size) const;

		/** Reads the stored duration for a video identified by its filename or content hash.
		 * @param name Filename of the video to look up
		 * @param duration Receives the stored duration, or 0 when no record is found
		 * @return Matching video ID, or 0 if no record matches
		 */
		size_t read_video(const std::string& name,
		                  float& duration) const;

		/** Inserts or updates a video's filename, content hash, and duration.
		 * @param file_name Path of the video file
		 * @param duration Video duration in seconds
		 * @return ID of the inserted or updated video record
		 */
		size_t store_video(const std::string& file_name,
		                   const float duration) const;

		/** Finds or creates the database record associated with a window name.
		 * @param name Name used to identify the window record
		 * @return ID of the associated record
		 */
		size_t store_window(const std::string& name) const;

		/** Reads projection and display settings for a video.
		 * When no settings are stored, output arguments receive the default values.
		 * @param video_id ID of the video whose settings are requested
		 * @param projection Receives the projection type value
		 * @param tiling Receives the texture tiling type value
		 * @param stretch Receives whether the image is stretched to fill the projection
		 * @param angle Receives the projection angle in degrees
		 * @param zoom Receives the zoom level
		 * @param switch_eyes Receives whether the left and right eye images are switched
		 * @param mono Receives whether monoscopic display is forced
		 */
		void read_settings(const size_t video_id,
		                   size_t& projection,
		                   size_t& tiling,
		                   bool& stretch,
		                   float& angle,
		                   float& zoom,
		                   bool& switch_eyes,
		                   bool& mono) const;

		/** Stores or replaces projection and display settings for a video.
		 * @param video_id ID of the video associated with these settings
		 * @param projection Projection type value
		 * @param tiling Texture tiling type value
		 * @param stretch Whether the image is stretched to fill the projection
		 * @param angle Projection angle in degrees
		 * @param zoom Zoom level
		 * @param switch_eyes Whether the left and right eye images are switched
		 * @param mono Whether to force monoscopic display
		 */
		void store_settings(const size_t video_id,
		                    const size_t projection,
		                    const size_t tiling,
		                    const bool stretch,
		                    const float angle,
		                    const float zoom,
		                    const bool switch_eyes,
		                    const bool mono) const;

		/** Reads thumbnail data for a video at a timestamp, matching within 0.1 seconds.
		 * @param video_id ID of the video owning the thumbnail
		 * @param time Requested timestamp in seconds
		 * @param format Receives the thumbnail encoding format
		 * @param width Receives the thumbnail image width in pixels
		 * @param height Receives the thumbnail image height in pixels
		 * @param slices Receives the number of thumbnails represented in the image
		 * @param data Receives the encoded or raw thumbnail bytes
		 */
		void read_thumbnail(const size_t video_id,
		                    const float time,
		                    format_t& format,
		                    size_t& width,
		                    size_t& height,
		                    size_t& slices,
		                    std::vector<uint8_t>& data) const;

		/** Stores or replaces thumbnail data for a video at a timestamp.
		 * @param video_id ID of the video owning the thumbnail
		 * @param time Timestamp represented by the thumbnail, in seconds
		 * @param format Encoding format of the thumbnail data
		 * @param width Thumbnail image width in pixels
		 * @param height Thumbnail image height in pixels
		 * @param slices Number of thumbnails represented in the image
		 * @param data Encoded or raw thumbnail bytes
		 */
		void store_thumbnail(const size_t video_id,
		                     const float time,
		                     const format_t format,
		                     const size_t width,
		                     const size_t height,
		                     const size_t slices,
		                     const std::vector<uint8_t>& data) const;

		/** Loads a named screen definition from the database.
		 * If no matching definition exists, position and rotation are reset and size is set to (-1, -1).
		 * @param name Name identifying the screen definition
		 * @param position Receives the screen center position
		 * @param rotation Receives the screen orientation
		 * @param size Receives the screen width and height
		 */
		void load_screen(const std::string& name,
		                 glm::vec3& position,
		                 glm::quat& rotation,
		                 glm::vec2& size) const;

		/** Inserts or replaces a named screen definition.
		 * @param name Name identifying the screen definition
		 * @param position Center position of the screen
		 * @param rotation Orientation of the screen
		 * @param size Screen width and height
		 */
		void store_screen(const std::string& name,
		                  const glm::vec3& position,
		                  const glm::quat& rotation,
		                  const glm::vec2& size) const;
};

#endif
