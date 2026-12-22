#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/usd/layer/layer.h"

#define CRATING_VERSION 8
#define CRATING_SECTIONS 6
#define CRATING_CHUNK 2113929216ll
#define CRATING_SQUEEZE_LEAST 16

namespace models {

	struct crating {

		const usd_layer* layer = nullptr;
		stock::list < uint8_t >* out = nullptr;
		stock::list < stock::text > tokens;
		stock::table < stock::text, int32_t > token_of;
		stock::list < int32_t > strings;
		stock::table < stock::text, int32_t > string_of;
		stock::list < stock::text > paths;
		stock::table < stock::text, int32_t > path_of;
		stock::list < int32_t > field_names;
		stock::list < uint64_t > field_values;
		stock::list < int32_t > sets;
		stock::list < int32_t > set_of;
		int64_t starts [ CRATING_SECTIONS + 1 ] = { };

	};

	void crating_put ( crating& state, uint64_t value, int32_t bytes );

	void crating_squeeze ( crating& state, const stock::list < uint8_t >& bytes );

	void crating_wholes ( crating& state, const stock::list < int32_t >& values );

	int32_t crating_token ( crating& state, const stock::text& word );

	int32_t crating_string ( crating& state, const stock::text& word );

	stock::text crating_above ( const stock::text& path );

	int32_t crating_path ( crating& state, const stock::text& path );

	int64_t crating_align ( crating& state );

	uint64_t crating_made ( usd_type type, uint32_t flags, uint64_t payload );

	usd_type crating_type ( const stock::text& name, const usd_value& value );

	uint32_t crating_word ( crating& state, usd_type type, const stock::text& word );

	uint64_t crating_bits ( double value, usd_type base );

	uint64_t crating_array ( crating& state, usd_type type, const usd_value& value );

	uint64_t crating_value ( crating& state, const stock::text& name, const usd_value& value );

	uint64_t crating_times ( crating& state, const stock::text& name, const usd_held& held );

	uint64_t crating_listing ( crating& state, const stock::text& name, const usd_listing& listing );

	void crating_field ( crating& state, const char* name, uint64_t value );

	void crating_names ( crating& state, const char* name, const stock::list < stock::text >& words );

	void crating_specs ( crating& state );

	void crating_tree ( crating& state );

	void crate_write ( const usd_layer& layer, stock::list < uint8_t >& out );

}