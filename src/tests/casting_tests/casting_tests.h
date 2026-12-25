#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct casting_bench {

		stock::text root;
		world::world game;
		world::entity one;

		~casting_bench ( );

	};

	bool casting_bench_start ( check& report, casting_bench& bench, const char* const* lines, int32_t width, int32_t height );

	bool casting_bench_save ( const casting_bench& bench, const char* const* lines, int32_t width, int32_t height );

	void casting_bench_set ( casting_bench& bench, const lathe::sprite_2d& look, const lathe::shadow_2d& shadow );

	bool casting_bench_outlines ( casting_bench& bench, stock::list < float >& points, stock::list < int32_t >& counts );

	float casting_area ( const stock::vector2* corners, int32_t count );

	bool casting_inside ( const stock::list < stock::vector2 >& corners, const stock::list < int32_t >& counts, stock::vector2 point );

	void casting_follows_the_sprite ( check& report );

	void casting_takes_every_island ( check& report );

	void casting_follows_the_frame ( check& report );

	void casting_flips_with_the_sprite ( check& report );

	void casting_source_picks_the_caster ( check& report );

	void casting_reads_a_changed_picture_again ( check& report );

	void casting_needs_a_picture ( check& report );

	void casting_tests ( suite& into );

}