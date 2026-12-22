#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/sha/sha.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define LEVELS_FOLDER "levels/"
#define LEVELS_SCENE ".scene"
#define LEVELS_NAME_MOST 64
#define LEVELS_PATH_MOST 200
#define LEVELS_FILES_MOST 1024
#define LEVELS_FILE_MOST 268435456ll
#define LEVELS_BYTES_MOST 2147483648ll
#define LEVELS_PIECE 16384
#define LEVELS_AHEAD 32
#define LEVELS_FETCHERS_MOST 4

namespace net {

	struct level_file {

		stock::text path;
		int64_t size = 0;
		uint8_t hash [ SHA256_SIZE ] = { };

	};

	struct level_pack {

		stock::text name;
		stock::list < level_file > files;
		uint8_t hash [ SHA256_SIZE ] = { };

	};

	struct level_place {

		int32_t file = 0;
		int64_t at = 0;

	};

	stock::text levels_scene ( const stock::text& name );

	bool levels_name_fine ( const stock::text& name );

	bool levels_path_fine ( const stock::text& name, const stock::text& path );

	bool levels_part_fine ( const char* part, int32_t size );

	int64_t levels_bytes ( const level_pack& of );

	bool levels_seal ( level_pack& of, stock::text& why );

	void levels_write ( const level_pack& of, stock::pack_writer& out );

	bool levels_read ( stock::pack_reader& in, level_pack& out );

	void levels_ask_write ( const level_place& where, stock::pack_writer& out );

	bool levels_ask_read ( stock::pack_reader& in, const level_pack& of, level_place& out );

	int32_t levels_piece_size ( const level_pack& of, const level_place& where );

	void levels_piece_write ( const level_place& where, const uint8_t* bytes, int32_t size, stock::pack_writer& out );

	bool levels_piece_read ( stock::pack_reader& in, const level_pack& of, level_place& where, stock::list < uint8_t >& out );

}