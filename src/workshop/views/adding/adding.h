#pragma once

#include "workshop/shell/shell.h"

#define ADDING_ROWS 12
#define ADDING_LEAST_WIDTH 280.0f
#define ADDING_MARKS 49

namespace workshop {

	void views_adding ( shell& made );

	void views_adding_hits ( const shell& made, const world::world& in, const char* query, stock::list < adding_hit >& out );

	int32_t views_adding_near ( const world::world& in, uint64_t id, const stock::text& type );

	bool views_adding_held ( const shell& made, const world::world& in, int32_t type );

	const char* views_adding_group ( const stock::text& name );

	gui::glyph views_adding_glyph ( const stock::text& name );

	void views_adding_close ( shell& made );

	bool views_adding_before ( const stock::text& a, const stock::text& b );

}