// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FILE_SYSTEM_H
#define FILE_SYSTEM_H

#include <string>
#include <vector>
#include <set>

/** Provides path manipulation, directory listing, and file-type helpers. */
class FileSystem
{
	private:
		const std::string directory_separator = "/"; ///< Separator between path sections.
		const std::set<std::string> image_extensions = {"png", "jpg", "jpeg", "tga", "bmp"}; ///< Supported image extensions.
		const std::set<std::string> video_extensions = {"avi", "mkv", "mpg", "mp4"}; ///< Supported video extensions.
		const std::set<std::string> vector_extensions = {"svg"}; ///< Supported vector-graphic extensions.

		/** Lists files and directories according to the requested filters.
		 * @param dir Directory to inspect
		 * @param use_files Whether regular files should be included
		 * @param use_dirs Whether subdirectories should be included
		 * @param show_hidden Whether hidden entries should be included
		 * @return Matching entry names
		 */
		std::set<std::string> select_files(const std::string& dir, const bool use_files, const bool use_dirs, const bool show_hidden) const;

	public:
		/** Constructs a file-system helper. */
		FileSystem(void);
		/** Returns the process working directory.
		 * @return Current directory path
		 */
		std::string current_directory(void) const;
		/** Splits a path into its directory and filename components.
		 * @param path Path to split
		 * @return Path components in order
		 */
		std::vector<std::string> split_path(const std::string& path) const;
		/** Joins a range of path components using the platform separator.
		 * @param start Iterator to the first component
		 * @param end Iterator one past the last component
		 * @return Joined path
		 */
		std::string join_path(const std::vector<std::string>::const_iterator start, const std::vector<std::string>::const_iterator end) const;
		/** Lists regular files in a directory.
		 * @param dir Directory to inspect
		 * @param show_hidden Whether hidden files should be included
		 * @return Set of file names
		 */
		std::set<std::string> file_names(const std::string& dir, const bool show_hidden = false) const;
		/** Lists subdirectories in a directory.
		 * @param dir Directory to inspect
		 * @param show_hidden Whether hidden directories should be included
		 * @return Set of directory names
		 */
		std::set<std::string> directory_names(const std::string& dir, const bool show_hidden = false) const;
		/** Extracts a file extension from a path.
		 * @param name Path or filename
		 * @return Extension without the leading dot
		 */
		std::string extension(const std::string& name) const;
		/** Checks whether a path names a regular file.
		 * @param name Path to inspect
		 * @return True if the path is a regular file
		 */
		bool is_file(const std::string& name) const;
		/** Checks whether a path names a directory.
		 * @param name Path to inspect
		 * @return True if the path is a directory
		 */
		bool is_directory(const std::string& name) const;
		/** Checks whether an extension is a supported image format.
		 * @param ext Extension to test, without a leading dot
		 * @return True if the extension is supported
		 */
		bool is_image(const std::string& ext) const;
		/** Checks whether an extension is a supported video format.
		 * @param ext Extension to test, without a leading dot
		 * @return True if the extension is supported
		 */
		bool is_video(const std::string& ext) const;
		/** Checks whether an extension is a supported vector-graphic format.
		 * @param ext Extension to test, without a leading dot
		 * @return True if the extension is supported
		 */
		bool is_vector(const std::string& ext) const;
		/** Checks whether an extension is supported by any recognized media category.
		 * @param ext Extension to test, without a leading dot
		 * @return True if the extension is supported
		 */
		bool is_supported(const std::string& ext) const;
		/** Reads an entire file as text.
		 * @param path Path to the file
		 * @return File contents
		 */
		std::string read_file(const std::string& path) const;

		/** Returns the path to a temporary directory.
		 * @return Path to the temporary directory
		 */
		std::string temporary_directory(void) const;
};

#endif
