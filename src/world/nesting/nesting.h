#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/patterns/patterns.h"
#include "world/world/world.h"

#define NESTING_EXTENSION ".scene"

namespace world {

	uint64_t nesting_key ( const stock::text& path );

	bool nesting_alike ( const stock::text& a, const stock::text& b );

	stock::text nesting_file ( const world& in, entity one );

	void nesting_files ( const world& in, uint32_t scene, stock::list < stock::text >& out );

	bool nesting_crown ( world& in, uint32_t scene, const stock::text& path );

	bool nesting_uncrown ( world& in, const stock::text& path );

	bool nesting_crowned ( const world& in, entity one, const stock::text& path );

	const pattern_entry* nesting_entry ( const pattern_library& library, const stock::text& path );

	bool nesting_reaches ( const pattern_library& library, const stock::text& from, const stock::text& path );

	int32_t nesting_follow ( world& in );

	bool nesting_films ( const world& in, entity one );

	void nesting_dim ( world& in, entity camera );

	bool nesting_under ( const world& in, entity one );

}