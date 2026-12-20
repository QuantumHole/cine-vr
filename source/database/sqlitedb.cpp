// SPDX-FileCopyrightText: 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "sqlitedb.h"

#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <set>
#include <algorithm>
#include <functional>
#include <openssl/sha.h>
#include <glm/gtc/type_ptr.hpp>
#include <cstdio>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>
#include <jpeglib.h>

static constexpr size_t jpeg_segment_height = 256 * 128;

static size_t thumbnailByteSize(const size_t width, const size_t height, const size_t slices)
{
	if ((width == 0) || (height == 0) || (slices == 0) ||
	    (width > std::numeric_limits<size_t>::max() / 3) ||
	    (height > std::numeric_limits<size_t>::max() / (width * 3)) ||
	    (slices > std::numeric_limits<size_t>::max() / (width * height * 3)))
	{
		throw std::runtime_error("Invalid thumbnail dimensions");
	}

	return width * height * slices * 3;
}

static std::vector<uint8_t> compressJpegStack(
	const std::vector<uint8_t>& rgb,
	const size_t width,
	const size_t height)
{
	const size_t expectedSize = thumbnailByteSize(width, height, 1);

	if ((rgb.size() != expectedSize) || (width > jpeg_segment_height))
	{
		throw std::runtime_error("Invalid thumbnail data for JPEG encoding");
	}

	std::vector<uint8_t> result;
	for (size_t rowOffset = 0; rowOffset < height; rowOffset += jpeg_segment_height)
	{
		const size_t segmentHeight = std::min(jpeg_segment_height, height - rowOffset);
		jpeg_compress_struct compressor{};
		jpeg_error_mgr error{};
		compressor.err = jpeg_std_error(&error);
		jpeg_create_compress(&compressor);

		unsigned char* output = nullptr;
		unsigned long outputSize = 0;
		jpeg_mem_dest(&compressor, &output, &outputSize);
		compressor.image_width = static_cast<JDIMENSION>(width);
		compressor.image_height = static_cast<JDIMENSION>(segmentHeight);
		compressor.input_components = 3;
		compressor.in_color_space = JCS_RGB;
		jpeg_set_defaults(&compressor);
		jpeg_set_quality(&compressor, 85, TRUE);
		jpeg_start_compress(&compressor, TRUE);

		while (compressor.next_scanline < compressor.image_height)
		{
			const size_t sourceRow = rowOffset + compressor.next_scanline;
			JSAMPROW row = const_cast<JSAMPROW>(rgb.data() + sourceRow * width * 3);
			jpeg_write_scanlines(&compressor, &row, 1);
		}

		jpeg_finish_compress(&compressor);
		jpeg_destroy_compress(&compressor);

		if ((outputSize == 0) || (outputSize > std::numeric_limits<uint32_t>::max()))
		{
			free(output);
			throw std::runtime_error("JPEG segment is too large");
		}

		const uint32_t length = static_cast<uint32_t>(outputSize);
		result.push_back(static_cast<uint8_t>((length >> 24) & 0xff));
		result.push_back(static_cast<uint8_t>((length >> 16) & 0xff));
		result.push_back(static_cast<uint8_t>((length >> 8) & 0xff));
		result.push_back(static_cast<uint8_t>(length & 0xff));
		result.insert(result.end(), output, output + outputSize);
		free(output);
	}

	return result;
}

static std::vector<uint8_t> decompressJpegStack(
	const std::vector<uint8_t>& encoded,
	const size_t width,
	const size_t height)
{
	std::vector<uint8_t> rgb(thumbnailByteSize(width, height, 1));
	size_t offset = 0;

	for (size_t rowOffset = 0; rowOffset < height; rowOffset += jpeg_segment_height)
	{
		if (encoded.size() - offset < 4)
		{
			throw std::runtime_error("Truncated JPEG thumbnail length prefix");
		}

		const uint32_t segmentSize =
			(static_cast<uint32_t>(encoded[offset]) << 24) |
			(static_cast<uint32_t>(encoded[offset + 1]) << 16) |
			(static_cast<uint32_t>(encoded[offset + 2]) << 8) |
			static_cast<uint32_t>(encoded[offset + 3]);
		offset += 4;

		if ((segmentSize == 0) || (static_cast<size_t>(segmentSize) > encoded.size() - offset))
		{
			throw std::runtime_error("Invalid JPEG thumbnail segment length");
		}

		jpeg_decompress_struct decompressor{};
		jpeg_error_mgr error{};
		decompressor.err = jpeg_std_error(&error);
		jpeg_create_decompress(&decompressor);
		jpeg_mem_src(&decompressor,
		             const_cast<unsigned char*>(encoded.data() + offset),
		             static_cast<unsigned long>(segmentSize));

		if (jpeg_read_header(&decompressor, TRUE) != JPEG_HEADER_OK)
		{
			jpeg_destroy_decompress(&decompressor);
			throw std::runtime_error("Invalid JPEG thumbnail header");
		}

		const size_t segmentHeight = std::min(jpeg_segment_height, height - rowOffset);
		decompressor.out_color_space = JCS_RGB;
		jpeg_start_decompress(&decompressor);

		if ((decompressor.output_width != width) ||
		    (decompressor.output_height != segmentHeight) ||
		    (decompressor.output_components != 3))
		{
			jpeg_abort_decompress(&decompressor);
			jpeg_destroy_decompress(&decompressor);
			throw std::runtime_error("Unexpected JPEG thumbnail dimensions");
		}

		while (decompressor.output_scanline < decompressor.output_height)
		{
			const size_t destinationRow = rowOffset + decompressor.output_scanline;
			JSAMPROW row = rgb.data() + destinationRow * width * 3;
			jpeg_read_scanlines(&decompressor, &row, 1);
		}
		jpeg_finish_decompress(&decompressor);
		jpeg_destroy_decompress(&decompressor);
		offset += segmentSize;
	}

	if (offset != encoded.size())
	{
		throw std::runtime_error("Unexpected trailing JPEG thumbnail data");
	}
	return rgb;
}

SQLiteDB::SQLiteDB(const std::string& name) :
	m_db(nullptr)
{
	const struct passwd* pw = getpwuid(getuid());
	const std::string home_dir = pw->pw_dir;
	const std::string db_file = home_dir + "/.config/" + name + ".sqlite";

	int status = sqlite3_open(db_file.c_str(), &m_db);

	if (status)
	{
		throw std::runtime_error(std::string("Error open DB ") + sqlite3_errmsg(m_db));
	}

	update_database();
}

SQLiteDB::~SQLiteDB(void)
{
	if (m_db)
	{
		sqlite3_close(m_db);
		m_db = nullptr;
	}
}

std::string SQLiteDB::checksum_file(const std::string& path) const
{
	const size_t max_hash_length = 0x100000;    /* 1MiB */

	std::ifstream in_file(path, std::ios::in | std::ios::binary);

	in_file.seekg(0, std::ios::end);
	const size_t file_size = static_cast<size_t>(in_file.tellg());
	const size_t hash_length = std::min<size_t>(max_hash_length, file_size);
	const size_t file_offset = (file_size - hash_length) / 2;
	in_file.seekg(static_cast<std::streamsize>(file_offset), std::ios::beg);
	std::vector<char> buffer(hash_length);
	in_file.read(&buffer[0], static_cast<std::streamsize>(hash_length));
	in_file.close();

	std::vector<unsigned char> hash_bytes(SHA256_DIGEST_LENGTH);
	SHA256(reinterpret_cast<unsigned char*>(&buffer[0]), hash_length, &hash_bytes[0]);

	std::stringstream s;
	for (size_t i = 0; i < hash_bytes.size(); i++)
	{
		s << std::setw(2) << std::setfill('0') << std::hex << static_cast<unsigned int>(hash_bytes[i]);
	}

	std::string hash = s.str();

	return hash;
}

void SQLiteDB::run_command(const std::string& command) const
{
	char* messageError;
	const int status = sqlite3_exec(m_db, command.c_str(), nullptr, nullptr, &messageError);

	if (status != SQLITE_OK)
	{
		std::string message = messageError;
		sqlite3_free(messageError);
		throw std::runtime_error(std::string("Error executing command: ") + message);
	}
}

sqlite3_stmt* SQLiteDB::prepare_statement(const std::string& statement, const size_t num_params) const
{
	sqlite3_stmt* stmt;
	int status = sqlite3_prepare_v2(m_db, statement.c_str(), static_cast<int>(statement.size()), &stmt, NULL);

	if (status != SQLITE_OK)
	{
		throw std::runtime_error("invalid SQL statement: " + statement);
	}

	if (sqlite3_bind_parameter_count(stmt) != static_cast<int>(num_params))
	{
		throw std::runtime_error("parameter count mismatch");
	}
	return stmt;
}

void SQLiteDB::run_statement(sqlite3_stmt* statement) const
{
	int status;

	do
	{
		status = sqlite3_step(statement);
	}
	while (status == SQLITE_BUSY);

	if (status != SQLITE_DONE)
	{
		throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
	}
	sqlite3_finalize(statement);
}

size_t SQLiteDB::database_version(void) const
{
	const std::string statement = "PRAGMA user_version";
	sqlite3_stmt* stmt = prepare_statement(statement, 0);
	size_t version = 0;
	bool done = false;

	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				version = static_cast<size_t>(sqlite3_column_int(stmt, 0));
				break;

			case SQLITE_DONE:
				done = true;
				break;

			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
	return version;
}

void SQLiteDB::update_database_v1(void) const
{
	const std::string table_camera = "CREATE TABLE IF NOT EXISTS camera("
	                                 "id          INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
	                                 "position_x  REAL NOT NULL,"
	                                 "position_y  REAL NOT NULL,"
	                                 "position_z  REAL NOT NULL,"
	                                 "rotation_x  REAL NOT NULL,"
	                                 "rotation_y  REAL NOT NULL,"
	                                 "rotation_z  REAL NOT NULL,"
	                                 "rotation_w  REAL NOT NULL,"
	                                 "cursor_size REAL NOT NULL"
	                                 ")";

	run_command(table_camera);

	const std::string table_video = "CREATE TABLE IF NOT EXISTS video("
	                                "id       INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL, "
	                                "hash     CHAR(64)        NOT NULL," // length of SHA256 hash *2 (bin->hex)
	                                "duration REAL            NOT NULL,"
	                                "name     TEXT            NOT NULL"
	                                " );";
	run_command(table_video);

	const std::string table_settings = "CREATE TABLE IF NOT EXISTS settings("
	                                   "video      INTEGER PRIMARY KEY AUTOINCREMENT NOT NULL,"
	                                   "projection INT  NOT NULL,"
	                                   "tiling     INT  NOT NULL,"
	                                   "stretch    BOOL NOT NULL,"
	                                   "angle      REAL NOT NULL,"
	                                   "zoom       REAL NOT NULL,"
	                                   "FOREIGN KEY(video) REFERENCES video(id)"
	                                   ")";
	run_command(table_settings);

	const std::string table_thumbnail = "CREATE TABLE IF NOT EXISTS thumbnail("
	                                    "video     INT  NOT NULL,"
	                                    "time      REAL NOT NULL,"
	                                    "format    INT  NOT NULL,"
	                                    "width     INT  NOT NULL,"
	                                    "height    INT  NOT NULL,"
	                                    "thumbnail BLOB NOT NULL,"
	                                    "FOREIGN KEY(video) REFERENCES video(id)"
	                                    ")";
	run_command(table_thumbnail);

	run_command("PRAGMA user_version = 1");
}

void SQLiteDB::update_database_v2(void) const
{
	const std::string add_slices = "ALTER TABLE thumbnail ADD COLUMN slices INTEGER NOT NULL DEFAULT 1";

	run_command(add_slices);

	run_command("PRAGMA user_version = 2");
}

void SQLiteDB::update_database_v3(void) const
{
	const std::string update_thumbnails =
		"WITH merged AS ("
		"	SELECT"
		"		t.video,"
		"		("
		"			SELECT x.width FROM thumbnail AS x"
		"			WHERE x.video = t.video AND x.time >= 0.0"
		"			ORDER BY x.time, x.rowid LIMIT 1"
		"		) AS width,"
		"		("
		"			SELECT x.height FROM thumbnail AS x"
		"			WHERE x.video = t.video AND x.time >= 0.0"
		"			ORDER BY x.time, x.rowid LIMIT 1"
		"		) AS height,"
		"		unhex(group_concat(hex(t.thumbnail), '' ORDER BY t.time, t.rowid)) AS thumbnail,"
		"		SUM(t.slices) AS slices"
		"	FROM thumbnail AS t"
		"	WHERE t.time >= 0.0"
		"	GROUP BY t.video"
		")"
		"INSERT OR REPLACE INTO thumbnail"
		"	(video, time, format, width, height, slices, thumbnail)"
		"SELECT video, -2.0, 0, width, height, slices, thumbnail"
		"FROM merged;"
		"DELETE FROM thumbnail"
		"WHERE time >= 0.0;";
	sqlite3_stmt* stmt = prepare_statement(update_thumbnails, 0);

	run_statement(stmt);

	run_command("PRAGMA user_version = 3");
}

void SQLiteDB::update_database_v4(void) const
{
	const std::string add_switch = "ALTER TABLE settings ADD COLUMN switch_eyes BOOLEAN NOT NULL DEFAULT FALSE";

	run_command(add_switch);

	const std::string add_mono = "ALTER TABLE settings ADD COLUMN mono BOOLEAN NOT NULL DEFAULT FALSE";
	run_command(add_mono);

	run_command("PRAGMA user_version = 4");
}

void SQLiteDB::update_database_v5(void) const
{
	const std::string screen = "CREATE TABLE IF NOT EXISTS screen("
	                           "name        TEXT PRIMARY KEY NOT NULL,"
	                           "position_x  REAL NOT NULL,"
	                           "position_y  REAL NOT NULL,"
	                           "position_z  REAL NOT NULL,"
	                           "rotation_x  REAL NOT NULL,"
	                           "rotation_y  REAL NOT NULL,"
	                           "rotation_z  REAL NOT NULL,"
	                           "rotation_w  REAL NOT NULL,"
	                           "size_x      REAL NOT NULL,"
	                           "size_y      REAL NOT NULL)";

	run_command(screen);
	run_command("PRAGMA user_version = 5");
}

void SQLiteDB::update_database_v6(void) const
{
	const std::string delete_timeline = "DELETE FROM thumbnail WHERE ABS(time + 1.0) < 0.1";

	run_command(delete_timeline);

	const std::string delete_index = "DROP INDEX IF EXISTS idx_thumbnail";
	run_command(delete_index);

	const std::string drop_format = "ALTER TABLE thumbnail DROP COLUMN format";
	run_command(drop_format);

	const std::string drop_time = "ALTER TABLE thumbnail DROP COLUMN time";
	run_command(drop_time);

	run_command("PRAGMA user_version = 6");
}

void SQLiteDB::update_database_v7(void) const
{
	const std::string selectSql = "SELECT rowid, width, height, slices, thumbnail FROM thumbnail";
	const std::string updateSql = "UPDATE thumbnail SET thumbnail = ?1 WHERE rowid = ?2";
	sqlite3_stmt* selectStmt = prepare_statement(selectSql, 0);
	sqlite3_stmt* updateStmt = prepare_statement(updateSql, 2);
	bool done = false;

	while (!done)
	{
		const int status = sqlite3_step(selectStmt);
		switch (status)
		{
			case SQLITE_ROW:
			{
				const sqlite3_int64 rowid = sqlite3_column_int64(selectStmt, 0);
				const size_t width = static_cast<size_t>(sqlite3_column_int(selectStmt, 1));
				const size_t height = static_cast<size_t>(sqlite3_column_int(selectStmt, 2));
				const size_t slices = static_cast<size_t>(sqlite3_column_int(selectStmt, 3));
				const size_t byteSize = thumbnailByteSize(width, height, slices);
				const int blobSize = sqlite3_column_bytes(selectStmt, 4);
				const uint8_t* blob = static_cast<const uint8_t*>(sqlite3_column_blob(selectStmt, 4));

				if ((blobSize <= 0) || (blob == nullptr) || (static_cast<size_t>(blobSize) != byteSize))
				{
					throw std::runtime_error("Invalid raw thumbnail during database migration");
				}

				std::cout << "Compressing thumbnail for rowid " << rowid << " (" << width << "x" << height << "x" << slices << ")" << std::endl;
				const std::vector<uint8_t> raw(blob, blob + byteSize);
				const std::vector<uint8_t> encoded = compressJpegStack(raw, width, height * slices);

				if (encoded.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
				{
					throw std::runtime_error("Compressed thumbnail is too large for SQLite");
				}

				sqlite3_reset(updateStmt);
				sqlite3_clear_bindings(updateStmt);

				if ((sqlite3_bind_blob(updateStmt, 1, encoded.data(), static_cast<int>(encoded.size()), SQLITE_TRANSIENT) != SQLITE_OK) ||
				    (sqlite3_bind_int64(updateStmt, 2, rowid) != SQLITE_OK) ||
				    (sqlite3_step(updateStmt) != SQLITE_DONE))
				{
					throw std::runtime_error(sqlite3_errmsg(m_db));
				}
			}
			break;

			case SQLITE_DONE:
				done = true;
				break;

			case SQLITE_BUSY:
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(selectStmt);
	sqlite3_finalize(updateStmt);
	run_command("PRAGMA user_version = 7");
}

void SQLiteDB::update_database(void) const
{
	const size_t version = database_version();

	std::vector<std::function<void(void)> > updates = {
		[this]() {
			update_database_v1();
		},
		[this]() {
			update_database_v2();
		},
		[this]() {
			update_database_v3();
		},
		[this]() {
			update_database_v4();
		},
		[this]() {
			update_database_v5();
		},
		[this]() {
			update_database_v6();
		},
		[this]() {
			update_database_v7();
		}
	};

	if (version > updates.size())
	{
		throw std::runtime_error("Database version is newer than this application supports");
	}

	try
	{
		size_t i = 0;
		run_command("BEGIN EXCLUSIVE");

		while (i < updates.size())
		{
			if (version < i + 1)
			{
				std::cout << "Updating database to version " << (i + 1) << std::endl;
				updates[i]();
			}
			i++;
		}

		run_command("COMMIT");
	}
	catch (...)
	{
		sqlite3_exec(m_db, "ROLLBACK", nullptr, nullptr, nullptr);
		throw;
	}
}

size_t SQLiteDB::get_video_id_from_hash(const std::string& hash) const
{
	const std::string statement = "SELECT id FROM video WHERE hash = ?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if (sqlite3_bind_text(stmt, 1, hash.c_str(), static_cast<int>(hash.size()), SQLITE_STATIC) != SQLITE_OK)
	{
		throw std::runtime_error("failed binding parameter");
	}

	bool done = false;
	size_t video_id = 0;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				video_id = static_cast<size_t>(sqlite3_column_int(stmt, 0));
				break;

			case SQLITE_DONE:
				done = true;
				break;

			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
	return video_id;
}

size_t SQLiteDB::get_video_id_from_name(const std::string& filename) const
{
	const std::string statement = "SELECT id FROM video WHERE name = ?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if (sqlite3_bind_text(stmt, 1, filename.c_str(), static_cast<int>(filename.size()), SQLITE_STATIC) != SQLITE_OK)
	{
		throw std::runtime_error("failed binding parameter");
	}

	bool done = false;
	size_t video_id = 0;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				video_id = static_cast<size_t>(sqlite3_column_int(stmt, 0));
				break;

			case SQLITE_DONE:
				done = true;
				break;

			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
	return video_id;
}

size_t SQLiteDB::get_video_id(const std::string& filename) const
{
	size_t video_id = get_video_id_from_name(filename);

	if (video_id == 0)
	{
		const std::string hash = checksum_file(filename);
		video_id = get_video_id_from_hash(hash);
	}
	return video_id;
}

size_t SQLiteDB::read_video(const std::string& filename, float& duration) const
{
	size_t video_id = get_video_id(filename);

	if (video_id == 0)
	{
		duration = 0.0;
		return 0;
	}

	const std::string statement = "SELECT duration FROM video WHERE id = ?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if (sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK)
	{
		throw std::runtime_error("failed binding parameter");
	}

	bool done = false;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				duration = static_cast<float>(sqlite3_column_double(stmt, 0));
				break;

			case SQLITE_DONE:
				done = true;
				break;

			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
	return video_id;
}

size_t SQLiteDB::store_video(const std::string& file_name, const float duration) const
{
	size_t video_id = get_video_id_from_name(file_name);

	std::string hash;

	if (video_id == 0)
	{
		hash = checksum_file(file_name);
		video_id = get_video_id_from_hash(hash);
	}

	if (video_id == 0)
	{
		/* video not yet known */
		const std::string statement = "INSERT INTO video(hash,duration,name) values(?1, ?2, ?3)";
		sqlite3_stmt* stmt = prepare_statement(statement, 3);

		if ((sqlite3_bind_text(stmt, 1, hash.c_str(), static_cast<int>(hash.size()), SQLITE_STATIC) != SQLITE_OK) ||
		    (sqlite3_bind_double(stmt, 2, static_cast<double>(duration)) != SQLITE_OK) ||
		    (sqlite3_bind_text(stmt, 3, file_name.c_str(), static_cast<int>(file_name.size()), SQLITE_STATIC) != SQLITE_OK))
		{
			throw std::runtime_error("failed binding parameter");
		}

		run_statement(stmt);
		video_id = get_video_id_from_hash(hash);
	}
	else
	{
		const std::string statement = "UPDATE video SET duration=?2,name=?3 WHERE id=?1";
		sqlite3_stmt* stmt = prepare_statement(statement, 3);

		if ((sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK) ||
		    (sqlite3_bind_double(stmt, 2, static_cast<double>(duration)) != SQLITE_OK) ||
		    (sqlite3_bind_text(stmt, 3, file_name.c_str(), static_cast<int>(file_name.size()), SQLITE_STATIC) != SQLITE_OK))
		{
			throw std::runtime_error("failed binding parameter");
		}
		run_statement(stmt);
	}

	return video_id;
}

size_t SQLiteDB::store_window(const std::string& name) const
{
	size_t id = get_video_id_from_name(name);

	if (id == 0)
	{
		/* video not yet known */
		const std::string statement = "INSERT INTO video(hash,duration,name) values("", 0.0, ?1)";
		sqlite3_stmt* stmt = prepare_statement(statement, 1);

		if (sqlite3_bind_text(stmt, 1, name.c_str(), static_cast<int>(name.size()), SQLITE_STATIC) != SQLITE_OK)
		{
			throw std::runtime_error("failed binding parameter");
		}
		run_statement(stmt);
		id = get_video_id_from_name(name);
	}

	return id;
}

void SQLiteDB::read_settings(const size_t video_id,
                             size_t& projection,
                             size_t& tiling,
                             bool& stretch,
                             float& angle,
                             float& zoom,
                             bool& switch_eyes,
                             bool& mono) const
{
	projection = 0;
	tiling = 0;
	stretch = false;
	angle = 90.0f;   // default value of 0.0f shrinks video to an invisible point
	zoom = 0.0f;
	switch_eyes = false;
	mono = false;

	const std::string statement = "SELECT projection,tiling,stretch,angle,zoom,switch_eyes,mono FROM settings WHERE video = ?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if (sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK)
	{
		throw std::runtime_error("failed binding parameter");
	}

	bool done = false;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				projection  = static_cast<size_t>(sqlite3_column_int(stmt, 0));
				tiling      = static_cast<size_t>(sqlite3_column_int(stmt, 1));
				stretch     = static_cast<bool>(sqlite3_column_int(stmt, 2));
				angle       = static_cast<float>(sqlite3_column_double(stmt, 3));
				zoom        = static_cast<float>(sqlite3_column_double(stmt, 4));
				switch_eyes = static_cast<bool>(sqlite3_column_int(stmt, 5));
				mono        = static_cast<bool>(sqlite3_column_int(stmt, 6));
				break;
			case SQLITE_DONE:
				done = true;
				break;
			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
}

void SQLiteDB::store_settings(const size_t video_id,
                              const size_t projection,
                              const size_t tiling,
                              const bool stretch,
                              const float angle,
                              const float zoom,
                              const bool switch_eyes,
                              const bool mono) const
{
	const std::string statement = "INSERT OR REPLACE INTO "
	                              "settings (video, projection, tiling, stretch, angle, zoom, switch_eyes, mono) "
	                              "values(?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)";
	sqlite3_stmt* stmt = prepare_statement(statement, 8);

	if ((sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 2, static_cast<int>(projection)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 3, static_cast<int>(tiling)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 4, stretch) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 5, static_cast<double>(angle)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 6, static_cast<double>(zoom)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 7, switch_eyes) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 8, mono) != SQLITE_OK))
	{
		throw std::runtime_error("failed binding parameter");
	}

	run_statement(stmt);
}

void SQLiteDB::read_thumbnail(const size_t video_id,
                              size_t& width,
                              size_t& height,
                              size_t& slices,
                              std::vector<uint8_t>& data) const
{
	const std::string statement = "SELECT width,height,slices,thumbnail FROM thumbnail WHERE video = ?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if ((sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK))
	{
		throw std::runtime_error("failed binding parameter");
	}

	width = 0;
	height = 0;
	slices = 0;
	data.clear();
	const uint8_t* ptr;
	size_t bytes = 0;
	bool done = false;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				width  = static_cast<size_t>(sqlite3_column_int(stmt, 0));
				height = static_cast<size_t>(sqlite3_column_int(stmt, 1));
				slices = static_cast<size_t>(sqlite3_column_int(stmt, 2));
				bytes  = static_cast<size_t>(sqlite3_column_bytes(stmt, 3));
				ptr    = static_cast<const uint8_t*>(sqlite3_column_blob(stmt, 3));

				if (bytes > 0)
				{
					if (ptr == nullptr)
					{
						throw std::runtime_error("failed reading thumbnail blob");
					}
					const std::vector<uint8_t> encoded(ptr, ptr + bytes);
					data = decompressJpegStack(encoded, width, height * slices);
				}
				break;
			case SQLITE_DONE:
				done = true;
				break;
			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
}

void SQLiteDB::store_thumbnail(const size_t video_id,
                               const size_t width,
                               const size_t height,
                               const size_t slices,
                               const std::vector<uint8_t>& data) const
{
	if (data.size() > 1000000000)
	{
		throw std::runtime_error("thumbnails too big.");
	}
	const size_t expectedSize = thumbnailByteSize(width, height, slices);

	if (data.size() != expectedSize)
	{
		throw std::runtime_error("Invalid thumbnail pixel data size");
	}
	const std::vector<uint8_t> encoded = compressJpegStack(data, width, height * slices);

	if (encoded.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
	{
		throw std::runtime_error("Compressed thumbnail is too large for SQLite");
	}

	const std::string statement = "INSERT OR REPLACE INTO thumbnail (video, width, height, slices, thumbnail) values (?1, ?2, ?3, ?4, ?5)";
	sqlite3_stmt* stmt = prepare_statement(statement, 5);

	if ((sqlite3_bind_int(stmt, 1, static_cast<int>(video_id)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 2, static_cast<int>(width)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 3, static_cast<int>(height)) != SQLITE_OK) ||
	    (sqlite3_bind_int(stmt, 4, static_cast<int>(slices)) != SQLITE_OK) ||
	    (sqlite3_bind_blob(stmt, 5, encoded.data(), static_cast<int>(encoded.size()), SQLITE_TRANSIENT) != SQLITE_OK))
	{
		throw std::runtime_error("failed binding parameter");
	}

	run_statement(stmt);
}

void SQLiteDB::read_camera(glm::vec3& position,
                           glm::quat& rotation,
                           float& cursor_size) const
{
	position = glm::vec3(0.0, 0.0, 0.0);
	rotation = glm::quat(1.0, 0.0, 0.0, 1.0);
	cursor_size = 0.1f;

	const std::string statement = "SELECT position_x,position_y,position_z,"
	                              "rotation_x,rotation_y,rotation_z,rotation_w,"
	                              "cursor_size"
	                              " FROM camera";
	sqlite3_stmt* stmt = prepare_statement(statement, 0);

	position = glm::vec3(0.0, 0.0, 0.0);
	rotation = glm::quat(0.0, 0.0, 0.0, 0.0);

	bool done = false;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				position.x  = static_cast<float>(sqlite3_column_double(stmt, 0));
				position.y  = static_cast<float>(sqlite3_column_double(stmt, 1));
				position.z  = static_cast<float>(sqlite3_column_double(stmt, 2));
				rotation.x  = static_cast<float>(sqlite3_column_double(stmt, 3));
				rotation.y  = static_cast<float>(sqlite3_column_double(stmt, 4));
				rotation.z  = static_cast<float>(sqlite3_column_double(stmt, 5));
				rotation.w  = static_cast<float>(sqlite3_column_double(stmt, 6));
				cursor_size = static_cast<float>(sqlite3_column_double(stmt, 7));
				break;
			case SQLITE_DONE:
				done = true;
				break;
			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
}

void SQLiteDB::store_camera(const glm::vec3& position,
                            const glm::quat& rotation,
                            const float& cursor_size) const
{
	const std::string statement = "INSERT OR REPLACE INTO camera (id,position_x,position_y,position_z,"
	                              "rotation_x,rotation_y,rotation_z,rotation_w,"
	                              "cursor_size) "
	                              "values (1, ?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)";
	sqlite3_stmt* stmt = prepare_statement(statement, 8);

	if ((sqlite3_bind_double(stmt, 1, static_cast<double>(position.x)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 2, static_cast<double>(position.y)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 3, static_cast<double>(position.z)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 4, static_cast<double>(rotation.x)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 5, static_cast<double>(rotation.y)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 6, static_cast<double>(rotation.z)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 7, static_cast<double>(rotation.w)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 8, static_cast<double>(cursor_size)) != SQLITE_OK))
	{
		throw std::runtime_error("failed binding parameter");
	}
	run_statement(stmt);
}

void SQLiteDB::load_screen(const std::string& name,
                           glm::vec3& position,
                           glm::quat& rotation,
                           glm::vec2& size) const
{
	position = glm::vec3(0.0, 0.0, 0.0);
	rotation = glm::quat(1.0, 0.0, 0.0, 1.0);
	size = glm::vec2(-1.0, -1.0);

	const std::string statement = "SELECT position_x,position_y,position_z,"
	                              "rotation_x,rotation_y,rotation_z,rotation_w,"
	                              "size_x,size_y"
	                              " FROM screen WHERE name=?1";
	sqlite3_stmt* stmt = prepare_statement(statement, 1);

	if (sqlite3_bind_text(stmt, 1, name.c_str(), static_cast<int>(name.size()), SQLITE_STATIC) != SQLITE_OK)
	{
		throw std::runtime_error("failed binding parameter");
	}

	bool done = false;
	while (!done)
	{
		int status = sqlite3_step(stmt);
		switch (status)
		{
			case SQLITE_ROW:
				position.x  = static_cast<float>(sqlite3_column_double(stmt, 0));
				position.y  = static_cast<float>(sqlite3_column_double(stmt, 1));
				position.z  = static_cast<float>(sqlite3_column_double(stmt, 2));
				rotation.x  = static_cast<float>(sqlite3_column_double(stmt, 3));
				rotation.y  = static_cast<float>(sqlite3_column_double(stmt, 4));
				rotation.z  = static_cast<float>(sqlite3_column_double(stmt, 5));
				rotation.w  = static_cast<float>(sqlite3_column_double(stmt, 6));
				size.x      = static_cast<float>(sqlite3_column_double(stmt, 7));
				size.y      = static_cast<float>(sqlite3_column_double(stmt, 8));
				break;
			case SQLITE_DONE:
				done = true;
				break;
			case SQLITE_BUSY:
				// repeat query step
				break;

			default:
				throw std::runtime_error("invalid query result (" + std::to_string(__LINE__) + "): " + std::to_string(status));
		}
	}

	sqlite3_finalize(stmt);
}

void SQLiteDB::store_screen(const std::string& name,
                            const glm::vec3& position,
                            const glm::quat& rotation,
                            const glm::vec2& size) const
{
	const std::string statement = "INSERT OR REPLACE INTO screen (name,"
	                              "position_x,position_y,position_z,"
	                              "rotation_x,rotation_y,rotation_z,rotation_w,"
	                              "size_x,size_y) "
	                              "values (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10)";
	sqlite3_stmt* stmt = prepare_statement(statement, 10);

	if ((sqlite3_bind_text(stmt, 1, name.c_str(), static_cast<int>(name.size()), SQLITE_STATIC) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 2, static_cast<double>(position.x)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 3, static_cast<double>(position.y)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 4, static_cast<double>(position.z)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 5, static_cast<double>(rotation.x)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 6, static_cast<double>(rotation.y)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 7, static_cast<double>(rotation.z)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 8, static_cast<double>(rotation.w)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 9, static_cast<double>(size.x)) != SQLITE_OK) ||
	    (sqlite3_bind_double(stmt, 10, static_cast<double>(size.y)) != SQLITE_OK))
	{
		throw std::runtime_error("failed binding parameter");
	}

	run_statement(stmt);
}
