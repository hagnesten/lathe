#include "tests/links_tests/links_tests.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void tests::links_place ( world::world& in, world::entity which, stock::vector3d position, stock::quaternion rotation, float size ) {

	stock::vector3 scale = { size, size, size };

	stock::bytes_copy ( world::world_add ( in, which, in.types.position ), &position, 24 );
	stock::bytes_copy ( world::world_add ( in, which, in.types.rotation ), &rotation, 16 );
	stock::bytes_copy ( world::world_add ( in, which, in.types.scale ), &scale, 12 );

}

void tests::links_keep_ordered_children ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity parent = world::world_create ( game );
	world::entity kids [ 4 ] = { };
	const int32_t orders [ 4 ] = { 3, 1, 2, 1 };

	for ( int32_t i = 0; i < 4; i++ ) {

		kids [ i ] = world::world_create ( game );
		report.expect ( world::hierarchy_set_parent ( game, kids [ i ], parent, orders [ i ] ), "a child is attached" );

	}

	const world::entity* listed = nullptr;
	int32_t count = world::hierarchy_children ( game, parent, listed );

	report.expect ( count == 4 && listed [ 0 ] == kids [ 1 ] && listed [ 1 ] == kids [ 3 ] && listed [ 2 ] == kids [ 2 ] && listed [ 3 ] == kids [ 0 ], "children are listed by sibling index, then by id" );
	report.expect ( world::hierarchy_parent ( game, kids [ 2 ] ) == parent && world::hierarchy_order ( game, kids [ 2 ] ) == 2, "a child knows its parent and place" );
	report.expect ( world::hierarchy_set_parent ( game, kids [ 2 ], kids [ 0 ], 0 ), "a child moves to another parent" );
	count = world::hierarchy_children ( game, parent, listed );
	report.expect ( count == 3 && listed [ 2 ] == kids [ 0 ], "leaving its old list" );
	count = world::hierarchy_children ( game, kids [ 0 ], listed );
	report.expect ( count == 1 && listed [ 0 ] == kids [ 2 ], "for the new one" );
	report.expect ( world::hierarchy_set_parent ( game, kids [ 1 ], world::entity ( ), 0 ) && !world::hierarchy_parent ( game, kids [ 1 ] ).valid ( ) && !world::world_has ( game, kids [ 1 ], game.types.parent ), "detaching makes a root" );
	count = world::hierarchy_children ( game, parent, listed );
	report.same ( count, 2, "and shortens the list" );

}

void tests::links_refuse_loops_and_read_dead_as_none ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity a = world::world_create ( game );
	world::entity b = world::world_create ( game );
	world::entity c = world::world_create ( game );

	world::hierarchy_set_parent ( game, b, a, 0 );
	world::hierarchy_set_parent ( game, c, b, 0 );
	report.expect ( !world::hierarchy_set_parent ( game, a, c, 0 ) && !world::hierarchy_set_parent ( game, a, a, 0 ), "a parent cannot become its own descendant" );
	report.expect ( world::hierarchy_descends ( game, c, a ) && !world::hierarchy_descends ( game, a, c ), "descent is followed up the parents" );
	world::world_destroy ( game, b );
	report.expect ( !world::hierarchy_parent ( game, c ).valid ( ) && !world::world_link ( game, b ).valid ( ), "a link to a dead entity reads as none" );
	report.expect ( !world::hierarchy_set_parent ( game, c, b, 0 ), "and cannot be linked to" );

}

void tests::links_destroy_whole_trees ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity root = world::world_create ( game );
	world::entity keep = world::world_create ( game );
	world::entity at = root;

	for ( int32_t i = 0; i < 6; i++ ) {

		world::entity one = world::world_create ( game );
		world::entity two = world::world_create ( game );

		world::hierarchy_set_parent ( game, one, at, 0 );
		world::hierarchy_set_parent ( game, two, at, 1 );
		at = one;

	}

	world::hierarchy_set_parent ( game, root, keep, 0 );
	report.same ( world::hierarchy_destroy_tree ( game, root ), 13, "a tree of thirteen goes at once" );

	const world::entity* listed = nullptr;

	report.expect ( world::world_count ( game ) == 1 && world::hierarchy_children ( game, keep, listed ) == 0, "and leaves its parent's list" );
	report.same ( game.data.alive, 1, "with the child lists it held freed" );

}

void tests::transforms_combine_parents_first ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity root = world::world_create ( game );
	world::entity group = world::world_create ( game );
	world::entity child = world::world_create ( game );
	world::entity leaf = world::world_create ( game );
	stock::quaternion yaw = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::half_pi_float );

	links_place ( game, root, { 1.0e7, 0.0, 0.0 }, yaw, 2.0f );
	links_place ( game, child, { 1.0, 0.0, 0.0 }, stock::quaternion ( ), 1.0f );
	links_place ( game, leaf, { 0.0, 0.0, -0.5 }, stock::quaternion ( ), 3.0f );
	world::hierarchy_set_parent ( game, leaf, child, 0 );
	world::hierarchy_set_parent ( game, child, group, 0 );
	world::hierarchy_set_parent ( game, group, root, 0 );
	report.same ( world::transforms_update ( game ), 3, "every placed entity gets a world transform" );

	world::placed_transform at_root = world::transforms_read ( game, root );
	world::placed_transform at_child = world::transforms_read ( game, child );
	world::placed_transform at_leaf = world::transforms_read ( game, leaf );

	report.expect ( at_root.position == stock::vector3d { 1.0e7, 0.0, 0.0 } && at_root.scale.x == 2.0f, "a root is placed where it stands" );
	report.expect ( stock::near ( at_child.position, { 1.0e7, 0.0, -2.0 }, 1e-6 ), "a child is turned and scaled by its parent, through an unplaced group, kept precise far out" );
	report.expect ( stock::near ( at_leaf.position, { 1.0e7 - 1.0, 0.0, -2.0 }, 1e-6 ) && at_leaf.scale.x == 6.0f, "and its own child by both" );
	report.expect ( stock::near ( stock::rotate ( at_leaf.rotation, { 1.0f, 0.0f, 0.0f } ), { 0.0f, 0.0f, -1.0f }, 1e-6f ), "rotations combine down the tree" );

	uint64_t before = world::snapshot_hash ( game );

	links_place ( game, root, { 0.0, 0.0, 0.0 }, stock::quaternion ( ), 1.0f );
	world::transforms_update ( game );
	report.expect ( stock::near ( world::transforms_read ( game, child ).position, { 1.0, 0.0, 0.0 }, 1e-9 ), "moving a parent moves its children on the next update" );
	links_place ( game, root, { 1.0e7, 0.0, 0.0 }, yaw, 2.0f );
	report.expect ( world::snapshot_hash ( game ) == before, "world transforms are frame state and stay out of the hash" );

}

void tests::transforms_work_in_2d ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity parent = world::world_create ( game );
	world::entity child = world::world_create ( game );
	stock::vector2d at = { 5.0, 5.0 };
	stock::vector2d step = { 1.0, 0.0 };
	float quarter = stock::half_pi_float;
	stock::vector2 twice = { 2.0f, 2.0f };

	stock::bytes_copy ( world::world_add ( game, parent, game.types.position_2d ), &at, 16 );
	stock::bytes_copy ( world::world_add ( game, parent, game.types.rotation_2d ), &quarter, 4 );
	stock::bytes_copy ( world::world_add ( game, parent, game.types.scale_2d ), &twice, 8 );
	stock::bytes_copy ( world::world_add ( game, child, game.types.position_2d ), &step, 16 );
	world::hierarchy_set_parent ( game, child, parent, 0 );
	world::transforms_update ( game );
	report.expect ( stock::near ( world::transforms_read ( game, child ).position, { 5.0, 7.0, 0.0 }, 1e-6 ), "a 2D child is turned counter-clockwise and scaled by its parent" );
	report.expect ( world::transforms_read ( game, child ).scale.z == 1.0f && world::transforms_read ( game, child ).scale.x == 2.0f, "2D scale leaves depth alone" );

}

void tests::links_tests ( suite& into ) {

	into.add ( "links_keep_ordered_children", links_keep_ordered_children );
	into.add ( "links_refuse_loops_and_read_dead_as_none", links_refuse_loops_and_read_dead_as_none );
	into.add ( "links_destroy_whole_trees", links_destroy_whole_trees );
	into.add ( "transforms_combine_parents_first", transforms_combine_parents_first );
	into.add ( "transforms_work_in_2d", transforms_work_in_2d );

}