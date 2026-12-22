#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/formats/xml/xml.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/text/text.h"
#include "models/gathering/gathering.h"

#define COLLADA_IDS_MOST 1048576
#define COLLADA_NUMBERS_MOST 268435456

namespace models {

	struct collada_id {

		uint64_t hash = 0;
		int32_t node = XML_NO_NODE;

	};

	struct collada_source {

		int32_t node = XML_NO_NODE;
		int32_t width = 0;
		stock::list < float > numbers;

	};

	struct collada_file {

		stock::xml_document document;
		stock::text folder;
		stock::list < collada_id > ids;
		stock::list < int32_t > nodes;
		stock::matrix4 turn;
		stock::matrix4 turn_back;
		float unit = 1.0f;

	};

	bool collada_parse ( const uint8_t* bytes, int64_t size, collada_file& out, stock::text& why );

	int32_t collada_library ( const collada_file& file, const char* name, int32_t after = XML_NO_NODE );

	int32_t collada_child ( const collada_file& file, int32_t node, const char* name );

	int32_t collada_next ( const collada_file& file, int32_t node );

	bool collada_is ( const collada_file& file, int32_t node, const char* name );

	stock::text collada_word ( const collada_file& file, int32_t node, const char* attribute );

	stock::text collada_words ( const collada_file& file, int32_t node );

	int32_t collada_whole ( const collada_file& file, int32_t node, const char* attribute, int32_t fallback );

	float collada_real ( const collada_file& file, int32_t node, float fallback );

	int32_t collada_find ( const collada_file& file, const stock::text& named );

	int32_t collada_named ( const collada_file& file, int32_t node, const char* attribute );

	void collada_reals ( const collada_file& file, int32_t node, stock::list < float >& out );

	void collada_wholes ( const collada_file& file, int32_t node, stock::list < int32_t >& out );

	void collada_names ( const collada_file& file, int32_t node, stock::list < stock::text >& out );

	bool collada_numbers ( const collada_file& file, int32_t source, collada_source& out );

	bool collada_child_named ( const collada_file& file, int32_t reader );

	bool collada_source_names ( const collada_file& file, int32_t source, stock::list < stock::text >& out );

	int32_t collada_input ( const collada_file& file, int32_t holder, const char* meaning );

	stock::matrix4 collada_matrix ( const float* rows );

	stock::matrix4 collada_to_lathe ( const collada_file& file, const stock::matrix4& local );

}