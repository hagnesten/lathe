#pragma once

#include "stock/characters/collating/tailors/tailors.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define COLLATING_CODES_MOST 3
#define COLLATING_JOINED_FIELDS 4

namespace stock {

	struct collating_found {

		const uint32_t* weights = nullptr;
		int32_t count = 0;
		uint32_t made [ 2 ] = { };

	};

	uint32_t collating_first ( uint32_t weight );

	uint32_t collating_second ( uint32_t weight );

	uint32_t collating_third ( uint32_t weight );

	bool collating_is_han ( uint32_t code, bool& common );

	void collating_unlisted ( uint32_t code, collating_found& out );

	void collating_single ( uint32_t code, collating_found& out );

	bool collating_together ( const uint32_t* codes, int32_t count, collating_found& out );

	const collating_tailor* collating_language ( const char* code );

	bool collating_own ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, collating_found& out );

	bool collating_any ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, collating_found& out );

	uint32_t collating_reordered ( const collating_tailor* tailor, uint32_t weight );

	void collating_weights ( const collating_tailor* tailor, const uint32_t* codes, int32_t count, list < uint32_t >& out );

	int32_t collating_level ( const list < uint32_t >& a, const list < uint32_t >& b, uint32_t ( *level ) ( uint32_t weight ) );

	int32_t collating_compare ( const collating_tailor* tailor, const uint32_t* a, int32_t a_count, const uint32_t* b, int32_t b_count );

	int32_t text_order ( const text& a, const text& b, const char* language );

}