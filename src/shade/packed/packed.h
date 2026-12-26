#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "shade/program/program.h"

#define PACKED_TEXT_MOST 65536
#define PACKED_LIST_MOST 65536
#define PACKED_WORDS_MOST 16777216
#define PACKED_DEPTH_MOST 32

namespace shade {

	void packed_text ( stock::pack_writer& out, const stock::text& from );

	bool packed_text_read ( stock::pack_reader& from, stock::text& out );

	bool packed_count_read ( stock::pack_reader& from, int32_t most, int32_t& out );

	void packed_numeric ( stock::pack_writer& out, const numeric& from );

	void packed_numeric_read ( stock::pack_reader& from, numeric& out );

	void packed_values ( stock::pack_writer& out, const stock::list < stage_value >& from );

	bool packed_values_read ( stock::pack_reader& from, stock::list < stage_value >& out );

	void packed_members ( stock::pack_writer& out, const stock::list < member >& from );

	bool packed_members_read ( stock::pack_reader& from, int32_t depth, stock::list < member >& out );

	void packed_resources ( stock::pack_writer& out, const stock::list < resource >& from );

	bool packed_resources_read ( stock::pack_reader& from, stock::list < resource >& out );

	void packed_write ( const result& from, stock::list < uint8_t >& out );

	bool packed_read ( const uint8_t* bytes, int32_t size, result& out );

}