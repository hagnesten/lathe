#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct forming_bench {

		bodies_bench bodies;
		stock::text root;

		~forming_bench ( );

	};

	bool forming_bench_start ( forming_bench& bench );

	void forming_step_write ( const stock::text& root, const char* name, float height );

	world::entity forming_solid ( forming_bench& bench, double x, uint32_t shape, const char* model );

	void forming_name_model ( world::world& game, world::entity one, int32_t type, int32_t offset, const char* path );

	void forming_move_kind ( world::world& game, world::entity one, uint32_t kind, float up );

	void forming_near ( check& report, float got, float wanted, float within, const char* what );

	float forming_drop ( world::world& game, double x, lathe::vector3* normal );

	void forming_models_are_solid_where_they_are_drawn ( check& report );

	void forming_wraps_span_the_notch ( check& report );

	void forming_scales_and_mirrors_the_triangles ( check& report );

	void forming_balls_rest_in_the_notch_and_ride_it ( check& report );

	void forming_falling_models_use_their_hull ( check& report );

	void forming_falling_pieces_keep_their_notch ( check& report );

	void forming_changed_files_and_paths_are_followed ( check& report );

	void forming_outlines_only_real_edges ( check& report );

	void forming_reaches_navigation_and_flat_views ( check& report );

	void forming_editor_fits_models ( check& report );

	void forming_wrap_keeps_few_corners ( check& report );

	void forming_tests ( suite& into );

}