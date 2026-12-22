#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/usd/layer/layer.h"

#define CRATE_HEAD 88
#define CRATE_SECTION 32
#define CRATE_SECTIONS_MOST 64
#define CRATE_ARRAY 0x80
#define CRATE_INLINE 0x40
#define CRATE_SQUEEZED 0x20
#define CRATE_OPEN_MOST 1073741824ll
#define CRATE_PATH_LETTERS_MOST 268435456ll
#define CRATE_VERSION_LEAST 4
#define CRATE_VERSION_LONG 7
#define CRATE_VERSION_OFFSETS 8
#define CRATE_VERSION_MOST 13

namespace models {

	struct crate_reading {

		const usd_layer* layer = nullptr;
		int64_t at = 0;
		int64_t end = 0;
		bool bad = false;

		uint64_t number ( int32_t bytes );

		int64_t count ( int64_t least );

	};

	bool crate_is ( const uint8_t* bytes, int64_t size );

	bool crate_read ( usd_layer& layer, stock::text& why );

	int32_t crate_index ( const usd_layer& layer, uint64_t packed );

	bool crate_section ( const usd_layer& layer, const char* name, crate_reading& out );

	bool crate_open ( crate_reading& from, int64_t size, int64_t most, stock::list < uint8_t >& out );

	bool crate_wholes ( crate_reading& from, int64_t count, int32_t bytes, stock::list < int64_t >& out );

	bool crate_tokens ( usd_layer& layer );

	bool crate_paths ( usd_layer& layer );

	bool crate_path_make ( usd_layer& layer, const stock::text& above, int64_t token, int64_t& letters, stock::text& out );

	bool crate_specs ( usd_layer& layer );

	stock::text crate_word ( const usd_layer& layer, uint64_t index, usd_type type );

	double crate_real ( uint64_t bits, usd_type base );

	bool crate_inline ( const usd_layer& layer, uint64_t packed, usd_type type, usd_value& out );

	bool crate_array ( const usd_layer& layer, uint64_t packed, usd_type type, usd_value& out );

	bool crate_value ( const usd_layer& layer, uint64_t packed, usd_value& out );

	bool crate_times ( const usd_layer& layer, uint64_t packed, stock::list < double >& times, stock::list < usd_field >& samples );

	bool crate_words ( const usd_layer& layer, crate_reading& from, usd_type type, usd_value& out );

	void crate_dictionary_pass ( crate_reading& from );

	bool crate_item ( const usd_layer& layer, crate_reading& from, usd_type type, usd_item& out );

	bool crate_listing ( const usd_layer& layer, uint64_t packed, usd_listing& out );

}