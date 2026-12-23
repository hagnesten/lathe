#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "physics/dynamics/space/space.h"
#include "physics/geometry/meshes/meshes.h"

#define TRIANGLES_SLIDE_SPEED 60.0f
#define TRIANGLES_SLIDE_TICKS 200

namespace tests {

	struct mesh_soup {

		stock::list < stock::vector3 > points;
		stock::list < int32_t > corners;

	};

	void triangles_quad ( mesh_soup& into, stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 d );

	void triangles_cube ( mesh_soup& into, float half );

	void triangles_field ( mesh_soup& into, int32_t along, int32_t across, float cell, float bump );

	void triangles_place ( physics::space& in, const mesh_soup& soup, const physics::pose& at );

	void triangles_know_which_edges_are_ridges ( check& report );

	void triangles_refuse_what_is_no_mesh ( check& report );

	void triangles_find_what_a_full_search_finds ( check& report );

	void triangles_slides_never_catch_on_seams ( check& report );

	void triangles_steps_and_walls_still_stop_bodies ( check& report );

	void triangles_bodies_rest_as_on_a_box ( check& report );

	void triangles_let_bodies_through_from_behind ( check& report );

	void triangles_tell_one_begin_and_one_end ( check& report );

	void triangles_answer_queries_as_the_box_does ( check& report );

	void triangles_walkers_cross_seams_at_full_speed ( check& report );

	void triangles_rewind_and_workers_give_the_same_bits ( check& report );

	physics::field_definition triangles_heights ( stock::list < float >& heights, int32_t columns, int32_t rows, float cell, float bump );

	void triangles_of_field ( const physics::field_definition& from, mesh_soup& into );

	void triangles_field_has_the_faces_of_its_triangles ( check& report );

	void triangles_field_moves_bodies_as_its_triangles_do ( check& report );

	void triangles_field_answers_questions_as_its_triangles_do ( check& report );

	void triangles_field_searches_look_at_little ( check& report );

	void triangles_tests ( suite& into );

}