// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "resource_manager.h"
#include "file_system.h"
#include <unistd.h>
#include <fstream>

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreserved-identifier"
#endif
#include "build/resources.inc"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

#include <stdexcept>

ResourceManager* ResourceManager::m_instance = nullptr;

ResourceManager::ResourceManager(void) :
	m_resources(),
	m_temp_output_path(FileSystem().temporary_directory())
{
#include "build/resources_map.inc"
}

ResourceManager::~ResourceManager(void)
{
	if (!m_temp_output_path.empty())
	{
		FileSystem fs;
		const std::set<std::string> temp_files = fs.file_names(m_temp_output_path, true);
		for (const std::string& name: temp_files)
		{
			unlink((m_temp_output_path + "/" + name).c_str());
		}

		rmdir(m_temp_output_path.c_str());
		m_temp_output_path.clear();
	}
}

const ResourceManager& ResourceManager::instance(void)
{
	if (m_instance == nullptr)
	{
		m_instance = new ResourceManager();
	}
	return *m_instance;
}

void ResourceManager::add(const std::string& name, const char* start, const char* end)
{
	const std::vector<uint8_t> data(start, end);

	m_resources.insert(std::pair<std::string, std::vector<uint8_t> >{name, data});
}

const std::vector<uint8_t>& ResourceManager::get(const std::string& name) const
{
	const std::map<std::string, std::vector<uint8_t> >::const_iterator iter = m_resources.find(name);

	if (iter == m_resources.end())
	{
		throw std::invalid_argument("Unknown resource: " + name);
	}
	return iter->second;
}

std::string ResourceManager::write_resource_file(const std::string& resource_name) const
{
	if (resource_name.empty())
	{
		return "";
	}

	FileSystem fs;

	if (m_temp_output_path.empty())
	{
		return "";
	}

	const std::vector<std::string> comps = fs.split_path(resource_name);
	std::vector<std::string> outs = fs.split_path(m_temp_output_path);
	outs.push_back(comps[comps.size() - 1]);
	const std::string output_path = fs.join_path(outs.begin(), outs.end());

	std::ofstream output(output_path.c_str(), std::ios::binary);

	if (!output.is_open())
	{
		throw std::runtime_error("Unable to create temporary resource: " + output_path);
	}

	const std::vector<uint8_t>& data = ResourceManager::instance().get(resource_name);
	output.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));

	if (!output)
	{
		throw std::runtime_error("Unable to write temporary resource: " + output_path);
	}

	return output_path;
}
