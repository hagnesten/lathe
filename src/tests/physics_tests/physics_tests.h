#pragma once

#include "tests/suite/suite.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/space/space.h"

#define PHYSICS_STEP ( 1.0f / 60.0f )

namespace tests {

	physics::shape physics_sphere ( float radius );

	physics::shape physics_capsule ( float radius, float half_height );

	physics::shape physics_box ( float x, float y, float z );

	physics::pose physics_at ( float x, float y, float z );

	physics::pose physics_turned ( float x, float y, float z, stock::vector3 axis, float angle );

	bool physics_near ( float a, float b, float slack );

	bool physics_near ( stock::vector3 a, stock::vector3 b, float slack );

	void physics_cube_points ( float half, stock::list < stock::vector3 >& out );

	void physics_box_topology_is_closed ( check& report );

	void physics_hulls_build_cubes_and_drop_inner_points ( check& report );

	void physics_hulls_hold_corners_nearly_level_with_a_face ( check& report );

	void physics_hulls_refuse_degenerate_points ( check& report );

	void physics_hulls_of_round_clouds_hold_every_point ( check& report );

	void physics_prisms_and_pyramids_have_their_volume ( check& report );

	void physics_masses_follow_the_shapes ( check& report );

	void physics_distance_finds_gaps_and_overlaps ( check& report );

	void physics_tree_queries_match_brute_force ( check& report );

	void physics_every_shape_pair_is_apart_touching_or_deep ( check& report );

	void physics_resting_boxes_give_four_steady_points ( check& report );

	void physics_boxes_touch_as_their_hulls_do ( check& report );

	void physics_crossed_edges_give_one_point ( check& report );

	void physics_lying_capsules_give_two_points ( check& report );

	void physics_cores_inside_hulls_push_out_the_short_way ( check& report );

	void physics_rays_hit_every_shape ( check& report );

	void physics_shape_casts_stop_at_the_first_touch ( check& report );

	void physics_shapes_deep_in_boxes_overlap ( check& report );

	void physics_tests ( suite& into );

}