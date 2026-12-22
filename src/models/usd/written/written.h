#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/usd/layer/layer.h"

#define WRITTEN_DEEP_MOST 128
#define WRITTEN_NUMBER_LETTERS 64
#define WRITTEN_HELD_MOST 4194304

namespace models {

	struct written_reading {

		usd_layer* layer = nullptr;
		stock::text why;
		int32_t at = 0;
		int32_t end = 0;

	};

	bool written_is ( const uint8_t* bytes, int64_t size );

	bool written_read ( usd_layer& layer, stock::text& why );

	bool written_fail ( written_reading& state, const char* what );

	char written_next ( written_reading& state );

	bool written_take ( written_reading& state, char letter );

	bool written_need ( written_reading& state, char letter );

	stock::text written_word ( written_reading& state );

	bool written_letters ( written_reading& state, stock::text& out );

	bool written_asset ( written_reading& state, stock::text& out );

	bool written_path ( written_reading& state, const stock::text& prim, stock::text& out );

	stock::text written_path_full ( const stock::text& prim, const stock::text& written );

	bool written_pass_block ( written_reading& state );

	bool written_value ( written_reading& state, const stock::text& prim, usd_value& out, int32_t depth );

	bool written_typed ( written_reading& state, const stock::text& prim, usd_type type, bool array, usd_value& out );

	bool written_times ( written_reading& state, const stock::text& prim, usd_type type, bool array, usd_held& out );

	int32_t written_spec ( written_reading& state, const stock::text& path, usd_form form );

	bool written_hold ( written_reading& state, usd_held& held, int32_t& at );

	bool written_put ( written_reading& state, int32_t spec, const char* name, usd_held& held );

	bool written_offset ( written_reading& state, double& offset, double& scale );

	bool written_items ( written_reading& state, const stock::text& prim, stock::list < usd_item >& out );

	bool written_listing ( written_reading& state, const stock::text& prim, int32_t spec, const char* name, const stock::text& change );

	bool written_selections ( written_reading& state, int32_t spec );

	bool written_layers ( written_reading& state, int32_t spec );

	bool written_meta ( written_reading& state, const stock::text& prim, int32_t spec );

	bool written_is_change ( const stock::text& word );

	bool written_property ( written_reading& state, const stock::text& prim, int32_t owner, const stock::text& first );

	bool written_variants ( written_reading& state, const stock::text& prim, int32_t depth );

	bool written_prim ( written_reading& state, const stock::text& above, const stock::text& kind, int32_t depth );

	bool written_body ( written_reading& state, const stock::text& prim, int32_t depth );

}