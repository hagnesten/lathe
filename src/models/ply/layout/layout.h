#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PLY_LINE_MOST 4096
#define PLY_LINES_MOST 65536
#define PLY_WORD_MOST 64
#define PLY_TYPES 8

namespace models {

	enum class ply_form : int32_t {

		TEXT,
		LITTLE,
		BIG

	};

	struct ply_type {

		const char* name = nullptr;
		const char* other = nullptr;
		int32_t size = 0;
		bool real = false;
		bool below = false;

	};

	struct ply_property {

		stock::text name;
		int32_t type = 0;
		int32_t counted = -1;

	};

	struct ply_element {

		stock::text name;
		int64_t count = 0;
		int32_t least = 0;
		stock::list < ply_property > properties;

	};

	struct ply_file {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		ply_form form = ply_form::TEXT;
		stock::list < ply_element > elements;
		stock::list < stock::text > comments;

	};

	extern const ply_type ply_types [ PLY_TYPES ];

	bool ply_is ( const uint8_t* bytes, int64_t size );

	bool ply_open ( ply_file& file, const uint8_t* bytes, int64_t size, stock::text& why );

	bool ply_line ( ply_file& file, stock::text& out );

	stock::text ply_part ( const stock::text& line, int32_t& at );

	int32_t ply_type_named ( const stock::text& name );

	int32_t ply_find ( const ply_element& one, const char* name );

	bool ply_value ( ply_file& file, int32_t type, double& out );

	bool ply_whole ( ply_file& file, int32_t type, int64_t& out );

	bool ply_skip ( ply_file& file, const ply_element& one );

	double ply_most ( int32_t type );

}