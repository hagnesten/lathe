#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "physics/breaking/shards/shards.h"

namespace tests {

	void shards_tube ( float outer, float inner, float height, int32_t sides, physics::fill_surface& out );

	float shards_open ( const physics::shard_piece& piece );

	void shards_fill_a_box_exactly ( check& report );

	void shards_keep_the_hole_of_a_pipe ( check& report );

	void shards_crowd_where_it_is_hit ( check& report );

	void shards_cut_alike_from_the_same_seed ( check& report );

	void shards_say_why_they_cannot ( check& report );

	void shards_tests ( suite& into );

}