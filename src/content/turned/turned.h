#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"

#define TURNED_ENDING ".turned"
#define TURNED_HEADER "lathe turned 1"
#define TURNED_BYTES_MOST 65536
#define TURNED_COLOR ".png"
#define TURNED_NORMALS "_normal.png"
#define TURNED_DEPTH "_depth.png"
#define TURNED_MISSING 0x6D697373696E6721ull

namespace content {

	struct turned_row {

		stock::text clip;
		float yaw = 0.0f;
		int32_t frames = 1;

	};

	struct turned_sheet {

		stock::text model;
		stock::list < stock::text > clips;
		stock::list < float > yaws;
		float pitch = 0.0f;
		float rate = 12.0f;
		int32_t cell = 32;
		bool lit = true;
		stock::text palette;
		stock::text outline;
		uint64_t source = 0;
		uint64_t settings = 0;
		int32_t columns = 0;
		int32_t rows = 0;
		float pixels = 0.0f;
		float pivot [ 2 ] = { 0.5f, 0.0f };
		float near = 0.0f;
		float far = 0.0f;
		stock::list < turned_row > made;

	};

	bool turned_is ( const stock::text& path );

	stock::text turned_output ( const stock::text& path, const char* ending );

	void turned_settings_write ( const turned_sheet& from, stock::lines_writer& out );

	stock::text turned_text ( const turned_sheet& from );

	bool turned_parse ( const char* letters, int32_t size, turned_sheet& out, stock::text& why );

	bool turned_load ( const stock::text& file, turned_sheet& out, stock::text& why );

	bool turned_save ( const stock::text& file, const turned_sheet& from, stock::text& why );

	uint64_t turned_settings_hash ( const turned_sheet& from );

	uint64_t turned_file_hash ( const stock::text& file, uint64_t seed );

	uint64_t turned_source_hash ( const stock::text& root, const turned_sheet& from );

	bool turned_palette_file ( const turned_sheet& from );

	bool turned_stale ( const stock::text& root, const stock::text& path, const turned_sheet& from, stock::text& why );

	uint64_t turned_hex ( const char* letters, int32_t size );

}