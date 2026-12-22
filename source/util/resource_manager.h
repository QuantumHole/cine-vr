// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESOURCES_H
#define RESOURCES_H

#include <map>
#include <string>
#include <vector>
#include <stdint.h>

/** Provides singleton access to resources embedded in the application. */
class ResourceManager
{
	private:
		static ResourceManager* m_instance;                       ///< Singleton instance, or null before initialization.
		std::map<std::string, std::vector<uint8_t> > m_resources; ///< Embedded resource data indexed by name.
		std::string m_temp_output_path;                           ///< path to a temporary directory for file storage.

		/** Initializes an empty resource manager. */
		ResourceManager(void);

		/** Adds a resource from a linker-provided byte range.
		 * @param name Resource name
		 * @param start Pointer to the first resource byte
		 * @param end Pointer one past the final resource byte
		 */
		void add(const std::string& name, const char* start, const char* end);

	public:
		/** Copy construction is disabled for this singleton.
		 * @param other Resource manager that would otherwise be copied
		 */
		ResourceManager(const ResourceManager& other) = delete;

		/** Copy assignment is disabled for this singleton.
		 * @param other Resource manager whose state would otherwise be assigned
		 * @return Reference to this manager (assignment is unavailable)
		 */
		ResourceManager& operator=(const ResourceManager& other) = delete;

		/** Releases the singleton's embedded resource storage. */
		~ResourceManager(void);

		/** Returns the singleton resource manager, initializing it on first access.
		 * @return Constant reference to the resource manager
		 */
		static const ResourceManager& instance(void);

		/** Returns the bytes for a named embedded resource.
		 * @param name Resource name
		 * @return Constant reference to the resource byte vector
		 */
		const std::vector<uint8_t>& get(const std::string& name) const;

		/** writes a resource file into a temporary directory and returns its abolute path.
		 * @param resource_name name of the resource file.
		 * @return absolute path of the temporary file.
		 */
		std::string write_resource_file(const std::string& resource_name) const;
};

#endif
